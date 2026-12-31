// =====================================================================
// timeservice.h — GPS time service (Phase A, ATLAS2-PLAN-002 §6.2)
// ---------------------------------------------------------------------
// Parses NMEA $GPRMC (time+date+valid) and $GPGGA (fix quality) from the
// GPS UART at 9600 baud. Provides epoch seconds, a local-time string with
// a fixed TZ offset, a manual setTime() fallback (indoor use), and crystal
// drift continuation between fixes.
// =====================================================================
#pragma once
#include <Arduino.h>

namespace atlas {

class TimeService {
public:
    void begin(int rxPin, int txPin) {
        gps_.begin(9600, SERIAL_8N1, rxPin, txPin);
    }

    // Feed + parse whatever the GPS has sent. Call every loop().
    void update() {
        while (gps_.available()) {
            char c = (char)gps_.read();
            if (c == '\n' || c == '\r') {
                if (lineLen_ > 0) {
                    line_[lineLen_] = 0;
                    parse(line_);
                    lineLen_ = 0;
                }
            } else if (lineLen_ < (int)sizeof(line_) - 1) {
                line_[lineLen_++] = c;
            }
        }
        // Keep the drift estimate fresh even when no bytes arrive.
        (void)millis();
    }

    bool hasFix() const { return fix_; }
    bool hasTime() const { return timeValid_; }

    // Epoch seconds now (GPS + crystal drift, or manual set_time).
    int64_t now() const {
        if (!timeValid_) return 0;
        return epochAtFix_ + (int64_t)((millis() - fixMillis_) / 1000ULL);
    }

    void setTime(int64_t epoch) {   // manual fallback (indoor use)
        epochAtFix_ = epoch;
        fixMillis_  = millis();
        timeValid_  = true;
        manual_     = true;
    }

    void setTzOffset(int32_t seconds) { tzOffset_ = seconds; }
    int32_t tzOffset() const { return tzOffset_; }

    // Local "HH:MM:SS" per the configured TZ offset.
    void localTimeHMS(char out[9]) const {
        if (!timeValid_) { strcpy(out, "--:--:--"); return; }
        int64_t t = now() + tzOffset_;
        int64_t s = t % 86400;
        if (s < 0) s += 86400;
        int64_t h = s / 3600, m = (s / 60) % 60, sec = s % 60;
        out[0] = '0' + (char)(h / 10);  out[1] = '0' + (char)(h % 10);  out[2] = ':';
        out[3] = '0' + (char)(m / 10);  out[4] = '0' + (char)(m % 10);  out[5] = ':';
        out[6] = '0' + (char)(sec / 10); out[7] = '0' + (char)(sec % 10); out[8] = 0;
    }

private:
    void parse(const char* line) {
        // $GPRMC,hhmmss.ss,A,lat,N,lon,E,spd,cog,ddmmyy,...
        if (strncmp(line, "$GPRMC", 6) == 0) {
            char buf[16];
            char valid = 0;
            int hh = 0, mm = 0, ss = 0, dd = 0, mo = 0, yy = 0;
            if (sscanf(line, "$GPRMC,%15[^,],%c", buf, &valid) >= 2 && (valid == 'A')) {
                if (sscanf(buf, "%2d%2d%2d", &hh, &mm, &ss) == 3) {
                    // fields 2..8: lat,N,lon,E,spd,cog — then date is field 9
                    const char* p = strchr(line, ',');
                    for (int f = 1; f < 9 && p; f++) p = strchr(p + 1, ',');
                    if (p && sscanf(p + 1, "%2d%2d%2d", &dd, &mo, &yy) == 3) {
                        int year = 2000 + yy;
                        int64_t epoch = epochFromYmdHms(year, mo, dd, hh, mm, ss);
                        if (epoch > 0) commit(epoch);
                    }
                }
            }
        }
        // $GPGGA,hhmmss,lat,N,lon,E,fixQ,...
        else if (strncmp(line, "$GPGGA", 6) == 0) {
            const char* p = strchr(line, ',');
            for (int f = 1; f < 6 && p; f++) p = strchr(p + 1, ',');
            int q = 0;
            if (p && sscanf(p + 1, "%d", &q) == 1) {
                fix_ = (q > 0);
                if (!fix_) timeValid_ = false;   // lost fix → require a new one
            }
        }
    }

    void commit(int64_t epoch) {
        // Only accept GPS time while we (still) have a fix.
        if (!fix_ && !manual_) return;
        epochAtFix_ = epoch;
        fixMillis_  = millis();
        timeValid_  = true;
    }

    // days-from-civil (Howard Hinnant's algorithm)
    static int64_t daysFromCivil(int y, int m, int d) {
        y -= m <= 2;
        int era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = (unsigned)(y - era * 400);
        unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + (int)doe - 719468;
    }

    static int64_t epochFromYmdHms(int y, int m, int d, int hh, int mm, int ss) {
        return daysFromCivil(y, m, d) * 86400 + hh * 3600 + mm * 60 + ss;
    }

    HardwareSerial gps_{1};   // Serial1
    char    line_[128] = {0};
    int     lineLen_ = 0;
    bool    fix_ = false;
    bool    timeValid_ = false;
    bool    manual_ = false;
    int64_t epochAtFix_ = 0;
    uint32_t fixMillis_ = 0;
    int32_t tzOffset_ = 0;
};

} // namespace atlas
