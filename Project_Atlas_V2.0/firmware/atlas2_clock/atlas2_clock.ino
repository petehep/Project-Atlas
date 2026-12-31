// =====================================================================
// Project Atlas V2.0 — Master Flightline Clock — ESP32-S3 LED driver
// ---------------------------------------------------------------------
// Receives newline-delimited JSON frames over WiFi (TCP) from the
// operator console and renders a flightline display on a 64x32 HUB75
// LED matrix (4x P4 32x16 panels in a 2x2 grid).
//
// Reuses the V1.0 3x5 bitmap font (fonts.py -> font3x5.h) so the
// on-panel typography matches the original Atlas display.
//
// Board:  "ESP32S3 Dev Module"  (USB CDC On Boot: enabled)
// Panels: 4x P4 32x16, serpentine chain, 2 rows x 2 cols = 64x32
// =====================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <ESP32-HUB75-VirtualMatrixPanel_T.hpp>
#include "font3x5.h"

// ---- Panel configuration -----------------------------------------------
#define PANEL_RES_X 64   // pixels per panel (width)
#define PANEL_RES_Y 32   // pixels per panel (height)
// BRING-UP STAGES (one-line switch):
//   Stage 1: single panel     -> PANEL_COLS=1, PANEL_ROWS=1  (64x32)
//   Stage 2: row of 2 panels  -> PANEL_COLS=2, PANEL_ROWS=1  (128x32)
//   Stage 3: full 2x2 grid    -> PANEL_COLS=2, PANEL_ROWS=2  (128x64)
#define PANEL_ROWS  2    // panels tall
#define PANEL_COLS  2    // panels wide
// Custom virtual->DMA mapping for the Atlas 2x2 grid. Physical chain order
// (front view): TR -> BR -> BL -> TL, all panels mounted upright. None of
// the built-in CHAIN_* types matches this, so we provide our own ScanPolicy.
struct Atlas2x2Mapping : ScanPolicyTraits<1, 1> {
    constexpr VirtualCoords map(VirtualCoords c, const PanelGeometry& g) const noexcept {
        const int col = c.x / g.panel_res_x;   // 0 = left half, 1 = right half
        const int row = c.y / g.panel_res_y;   // 0 = top, 1 = bottom
        const int idx = (col == 1) ? row : (3 - row);  // physical chain index: TR=0, BR=1, BL=2, TL=3
        // A panel at chain index idx displays the LAST 64 px shifted through
        // it, i.e. DMA pixels (3-idx)*64 .. (3-idx)*64+63.
        const int off = (3 - idx) * g.panel_res_x;
        return VirtualCoords{
            static_cast<int16_t>(off + (c.x % g.panel_res_x)),
            static_cast<int16_t>(c.y % g.panel_res_y)};
    }
};

// ---- Network ------------------------------------------------------------
#define AP_SSID  "ATLAS2-CLOCK"   // WiFi network the ESP32 broadcasts
#define AP_PASS  "flightline"     // must be >= 8 chars
#define TCP_PORT 4001

// ---- Display ------------------------------------------------------------
#define DISP_W (PANEL_RES_X * PANEL_COLS)
#define DISP_H (PANEL_RES_Y * PANEL_ROWS)
#define BRIGHTNESS 128          // 0-255 (full config; 5V/40A supply now fitted)
#define NO_SIGNAL_MS 30000      // show "NO SIGNAL" this long after the last frame
                                // (30 s for bring-up testing; production console
                                // streams frames continuously so 3 s is fine)

using VirtualDisplay = VirtualMatrixPanel_T<CHAIN_NONE, Atlas2x2Mapping>;  // TwoScan = 1/16-scan (confirmed)
MatrixPanel_I2S_DMA *dma = nullptr;
VirtualDisplay *gfx = nullptr;

// ---- Colour helper ------------------------------------------------------
// ---- Debug trace (enabled via serial commands dbg1/dbg0) ------------------
bool dbgTrace = false;

uint16_t hex565(const char* hex) {
  if (!hex || !*hex) return 0;
  if (*hex == '#') hex++;
  long v = strtol(hex, nullptr, 16);
  return gfx->color565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

// ---- 3x5 text drawing ---------------------------------------------------
void drawChar3x5(int x, int y, char c, uint16_t color, int scale) {
  const uint8_t* g = glyph3x5(c);
  for (int col = 0; col < 3; col++) {
    for (int row = 0; row < 5; row++) {
      if (g[col] & (1 << row)) {
        gfx->fillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void drawText3x5(int x, int y, const char* s, uint16_t color, int scale = 1) {
  while (*s) { drawChar3x5(x, y, *s++, color, scale); x += 4 * scale; }
}

void drawTextCentered3x5(int y, const char* s, uint16_t color, int scale = 1) {
  int w = (int)strlen(s) * 4 * scale;
  int x = (DISP_W - w) / 2;
  if (x < 0) x = 0;
  drawText3x5(x, y, s, color, scale);
}

// ---- Frame state --------------------------------------------------------
struct FrameState {
  bool valid = false;
  char localTime[9] = "--:--:--";
  char roundNo[4] = "--";
  char heatNo[4] = "--";
  char group[3] = "-";
  char arrow = '-';
  char label[20] = "";
  char timer[6] = "--:--";
  uint16_t timerColor = 0;
  uint16_t bandColor = 0;
  bool armed = false;
};
FrameState st;

// Keep labels short enough to fit 64 cols at 4px/char (<= 16 chars).
const char* shortLabel(const char* l) {
  if (!strcmp(l, "TRACK OPENS IN"))     return "OPEN IN";
  if (!strcmp(l, "ENTER NOW"))          return "ENTER";
  if (!strcmp(l, "HEAT TIME REMAINING")) return "HEAT ENDS";
  if (!strcmp(l, "WAITING"))            return "WAIT";
  return l;
}

// ---- Rendering ----------------------------------------------------------
void render() {
  gfx->fillScreen(0);
  uint16_t cyan   = gfx->color565(0, 255, 255);
  uint16_t yellow = gfx->color565(255, 255, 0);
  uint16_t grey   = gfx->color565(128, 128, 128);

  // Row 1: local time (cyan)
  drawTextCentered3x5(0, st.localTime, cyan);

  if (!st.valid) { gfx->flipDMABuffer(); return; }

  if (!st.armed) {
    drawTextCentered3x5(13, "WAITING", grey);
  } else {
    // Row 2: heat identity "RD1 HT3 GPA <-" (yellow)
    char heat[24];
    snprintf(heat, sizeof(heat), "RD%s HT%s GP%s %c",
             st.roundNo, st.heatNo, st.group, st.arrow);
    drawTextCentered3x5(7, heat, yellow);

    // Row 3: phase label (phase colour)
    drawTextCentered3x5(14, shortLabel(st.label), st.timerColor);

    // Row 4: primary timer (phase colour, double size)
    drawTextCentered3x5(21, st.timer, st.timerColor, 2);
  }

  // Status band (bottom 2 rows)
  gfx->fillRect(0, DISP_H - 2, DISP_W, 2, st.bandColor);
  gfx->flipDMABuffer();
}

void renderNoSignal() {
  gfx->fillScreen(0);
  drawTextCentered3x5(0, "--:--:--", gfx->color565(0, 255, 255));
  drawTextCentered3x5(13, "NO SIGNAL", gfx->color565(255, 0, 0));
  gfx->fillRect(0, DISP_H - 2, DISP_W, 2, gfx->color565(80, 0, 0));
  gfx->flipDMABuffer();
}

// ---- Boot self-test (validates panel wiring / chain mapping) ------------
void selfTest() {
  // Phase 1 — solid-colour diagnostic (2s each). If these show clean solid
  // colours, the scan rate, driver and data lines are all correct. If they
  // show bands or wrong colours, it's a scan/address/wiring problem.
  gfx->fillScreen(gfx->color565(255, 0, 0));      // RED
  gfx->flipDMABuffer(); delay(2000);
  gfx->fillScreen(gfx->color565(0, 255, 0));      // GREEN
  gfx->flipDMABuffer(); delay(2000);
  gfx->fillScreen(gfx->color565(0, 0, 255));      // BLUE
  gfx->flipDMABuffer(); delay(2000);
  gfx->fillScreen(gfx->color565(255, 255, 255));  // WHITE
  gfx->flipDMABuffer(); delay(2000);

  // Phase 2 — mapping validation (virtual coords via gfx). If the custom
  // mapping is right: YELLOW dot at the display's top-left corner, CYAN at
  // top-right, MAGENTA at bottom-left, ORANGE at bottom-right, and "ATLAS"
  // reads normally (upright) across the centre of all four panels.
  gfx->fillScreen(0);
  gfx->fillRect(0, 0, 2, 2, gfx->color565(255, 255, 0));                    // TL YELLOW
  gfx->fillRect(DISP_W - 2, 0, 2, 2, gfx->color565(0, 255, 255));           // TR CYAN
  gfx->fillRect(0, DISP_H - 2, 2, 2, gfx->color565(255, 0, 255));           // BL MAGENTA
  gfx->fillRect(DISP_W - 2, DISP_H - 2, 2, 2, gfx->color565(255, 128, 0));  // BR ORANGE
  drawTextCentered3x5(27, "ATLAS", gfx->color565(0, 255, 0), 2);
  gfx->flipDMABuffer();
  delay(6000);
  gfx->fillScreen(0);
  gfx->flipDMABuffer();
}

// ---- Network ------------------------------------------------------------
WiFiServer server(TCP_PORT);
WiFiClient client;
unsigned long lastFrameMs = 0;

void startAP() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);               // disable modem sleep: with softAP it can
                                      // wedge the TCP listener while the AP
                                      // otherwise looks healthy (observed 30/12)
  WiFi.softAP(AP_SSID, AP_PASS, 6);   // channel 6 — ch.1 was congested at the
                                      // operator PC and caused association flaps
  Serial.print("[OK] AP: ");
  Serial.println(WiFi.softAPIP());
  server.begin();
  Serial.print("[OK] TCP listening on port ");
  Serial.println(TCP_PORT);
}

void handleLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* type = doc["type"] | "";

  if (strcmp(type, "frame") == 0) {
    st.valid = true;
    if (dbgTrace && Serial) Serial.printf("[DBG] frame@%lu\n", (unsigned long)millis());
    strncpy(st.localTime, doc["local_time"] | "--:--:--", sizeof(st.localTime) - 1);
    strncpy(st.roundNo,  doc["round"]  | "--", sizeof(st.roundNo) - 1);
    strncpy(st.heatNo,   doc["heat"]   | "--", sizeof(st.heatNo) - 1);
    strncpy(st.group,    doc["group"]  | "-",  sizeof(st.group) - 1);
    const char* dir = doc["dir"] | "-";
    st.arrow = (dir[0] == 'L' || dir[0] == 'l') ? '<'
             : (dir[0] == 'R' || dir[0] == 'r') ? '>' : '-';
    strncpy(st.label, doc["label"] | "", sizeof(st.label) - 1);
    strncpy(st.timer, doc["timer"] | "--:--", sizeof(st.timer) - 1);
    st.timerColor = hex565(doc["timer_color"] | "#888888");
    st.bandColor  = hex565(doc["band_color"]  | "#333333");
    st.armed      = doc["armed"] | false;
    lastFrameMs   = millis();
    if (gfx) render();
  }
  else if (strcmp(type, "brightness") == 0) {
    int v = doc["value"] | 100;
    if (dma) dma->setBrightness8(constrain(map(v, 0, 100, 0, 255), 0, 255));
  }
  else if (strcmp(type, "clear") == 0) {
    st.valid = false;
    if (dbgTrace && Serial) Serial.printf("[DBG] clear@%lu\n", (unsigned long)millis());
    if (gfx) { gfx->fillScreen(0); gfx->flipDMABuffer(); }
  }
  else if (dbgTrace && Serial) {
    Serial.printf("[DBG] unknown type '%s'@%lu\n", type, (unsigned long)millis());
  }
}

// ---- Setup / loop -------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("[Atlas V2.0] boot");

  // Start the WiFi AP FIRST so the board is always reachable from the
  // operator console — even if HUB75 init below hangs or fails. This also
  // gives us a diagnosable "is the board alive?" signal without a monitor.
  startAP();

  auto mxconfig = VirtualDisplay::makeDMAConfig(
      PANEL_RES_X, PANEL_RES_Y, PANEL_ROWS, PANEL_COLS);
  mxconfig.double_buff = true;   // match About Time (double buffering)
  mxconfig.clkphase = false;
  mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_15M;      // 16 MHz actual: quality/stability compromise.
                                                  // 20M (22.8MHz) is too fast for the 4-panel chain
                                                  // -> bottom panels shifted/smeared. 10M = stable
                                                  // but more shimmer. See STATE.md §5.
  mxconfig.min_refresh_rate = 50;                 // allow trans=2 -> 6 effective colour bits
                                                  // @ ~83 Hz (matches the "perfect" 2-panel stage)
  mxconfig.driver = HUB75_I2S_CFG::FM6124;        // retry FM6124 register init (REG1/REG2) to
                                                  // kill the pre-charge ghosting on pixels
                                                  // adjacent to lit ones (6124EJ chips)
  // No mxconfig.driver (default SHIFTREG) — matches the stable About Time
  // build. Setting driver=FM6124 runs the FM6124 register init, whose
  // chip-level brightness registers fight the library's own bitplane
  // brightness dimming and cause shimmering / half-on pixels.
  mxconfig.gpio.d = 10;  // D = GPIO10 (HUB75 pin 12), same as About Time. Wiring confirmed 30/12.

  Serial.println("[INFO] HUB75 init...");
  dma = new MatrixPanel_I2S_DMA(mxconfig);
  if (!dma->begin()) {
    Serial.println("[FAIL] HUB75 init (display off, network still up)");
    return;  // keep running: AP + TCP stay available, gfx is guarded below
  }
  dma->setBrightness8(BRIGHTNESS);
  dma->setLatBlanking(8);
  dma->clearScreen();

  gfx = new VirtualDisplay(*dma, mxconfig);
  Serial.println("[OK] HUB75 ready (64x32, 2x2)");
  Serial.printf("[CFG] w=%u h=%u chain=%u dbuf=%d\n",
                mxconfig.mx_width, mxconfig.mx_height, mxconfig.chain_length,
                (int)mxconfig.double_buff);

  // Debug: report the virtual->DMA mapping for the four corners.
  auto cTL = gfx->getCoords(0, 0);
  auto cTR = gfx->getCoords(DISP_W - 1, 0);
  auto cBL = gfx->getCoords(0, DISP_H - 1);
  auto cBR = gfx->getCoords(DISP_W - 1, DISP_H - 1);
  Serial.printf("[MAP] TL(0,0)->(%d,%d)  TR(%d,0)->(%d,%d)  BL(0,%d)->(%d,%d)  BR(%d,%d)->(%d,%d)\n",
                cTL.x, cTL.y, DISP_W - 1, cTR.x, cTR.y, DISP_H - 1, cBL.x, cBL.y,
                DISP_W - 1, DISP_H - 1, cBR.x, cBR.y);

  selfTest();
  if (gfx) renderNoSignal();  // idle screen until the first frame arrives
  Serial.println("[OK] self-test done");
}

void loop() {
  // NOTE: no loop-top millis() capture — the NO_SIGNAL check below must use a
  // timestamp taken AFTER frames are processed. Capturing before frame
  // processing made `now < lastFrameMs`, whose unsigned subtraction wrapped to
  // ~4.29e9 and fired the NO SIGNAL screen every single frame (fixed 31/12).
  // Diagnostic path: also accept JSON frames over USB serial (same protocol
  // as the TCP console) so frames can be injected without WiFi. A bare "?"
  // line dumps one [MAP]/[STAT] debug report (on-demand only — unattended
  // serial printing can block the CDC TX and stall the loop, which used to
  // wedge the TCP server).
  while (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    if (line == "?") {
      auto cTL = gfx->getCoords(0, 0);
      auto cTR = gfx->getCoords(DISP_W - 1, 0);
      auto cBL = gfx->getCoords(0, DISP_H - 1);
      auto cBR = gfx->getCoords(DISP_W - 1, DISP_H - 1);
      Serial.printf("[MAP] TL(0,0)->(%d,%d)  TR(%d,0)->(%d,%d)  BL(0,%d)->(%d,%d)  BR(%d,%d)->(%d,%d)\n",
                    cTL.x, cTL.y, DISP_W - 1, cTR.x, cTR.y, DISP_H - 1, cBL.x, cBL.y,
                    DISP_W - 1, DISP_H - 1, cBR.x, cBR.y);
      Serial.printf("[STAT] clk=%u depth=%u trans=%d refresh=%dHz\n",
                    (unsigned)dma->getCfg().i2sspeed,
                    dma->getCfg().getPixelColorDepthBits(),
                    dma->get_lsbMsbTransitionBit(),
                    dma->calculated_refresh_rate);
      continue;
    }
    if (line == "dbg1") { dbgTrace = true; Serial.println("[DBG] trace on"); continue; }
    if (line == "dbg0") { dbgTrace = false; Serial.println("[DBG] trace off"); continue; }
    handleLine(line);
  }

  // Safe accept pattern (Arduino core 3.x): take the new client FIRST, then
  // retire the old one — stopping a client that shares the server PCB can
  // otherwise kill the listen socket (observed 30/12: port 4001 stopped
  // accepting after a handful of connections).
  WiFiClient newClient = server.available();
  if (newClient) {
    if (client) client.stop();
    client = newClient;
    if (dbgTrace && Serial) Serial.printf("[DBG] connect@%lu\n", (unsigned long)millis());
  }

  if (client && client.connected()) {
    while (client.available()) {
      String line = client.readStringUntil('\n');
      line.trim();
      if (line.length() > 0) handleLine(line);
    }
  }

  // Listener watchdog: refresh the TCP listen socket periodically. The core's
  // WiFiServer can wedge its listen PCB while everything else keeps working
  // (ICMP/ARP fine, app loop fine) — a stop/begin cycle restores it.
  static unsigned long lastSrvRefresh = 0;
  if (millis() - lastSrvRefresh > 60000) {
    lastSrvRefresh = millis();
    server.stop();
    server.begin();
  }

  unsigned long now = millis();  // captured AFTER frame processing (see note at
                                 // the top of loop()) so now >= lastFrameMs
  if (gfx && st.valid && (now - lastFrameMs > NO_SIGNAL_MS)) {
    st.valid = false;
    if (dbgTrace && Serial) Serial.printf("[DBG] nosignal@%lu (age=%lu)\n",
                                (unsigned long)millis(),
                                (unsigned long)(millis() - lastFrameMs));
    renderNoSignal();
  }

  delay(5);
}


