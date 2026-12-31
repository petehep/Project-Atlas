// =====================================================================
// engine.h — Atlas V2.0 onboard heat engine (Phase A, ATLAS2-PLAN-002 §6.3)
// ---------------------------------------------------------------------
// 1:1 port of src/core/engine.py. Platform-free (no Arduino types) so it
// can be compiled on the PC with g++ for the equivalence test harness.
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>

namespace atlas {

struct Heat {
    int32_t  id = 0;
    char     round[8]  = "--";
    char     heat[8]   = "--";
    char     group[4]  = "-";
    char     dir[4]    = "-";      // "L", "R" or "-"
    int64_t  track_open  = 0;      // epoch seconds
    int64_t  track_close = 0;
    int64_t  heat_end    = 0;
    char     status[16] = "READY"; // READY / ACTIVE / COMPLETED / CANCELLED
};

struct EngineState {
    bool     armed = false;
    char     round[8]  = "--";
    char     heat[8]   = "--";
    char     group[4]  = "-";
    char     arrow     = '-';       // '<' '>' '-'
    char     label[20] = "WAITING";
    char     timer[8]  = "--:--";
    uint8_t  r = 0x44, g = 0x44, b = 0x44;   // timer/label colour (8-bit RGB)
};

class Engine {
public:
    // Advance the state machine one second. `heats[0..count)` is the schedule
    // array (mutable: the engine marks heats ACTIVE/COMPLETED exactly like
    // engine.py updates the database). Returns the display state to render.
    EngineState tick(int64_t now, Heat* heats, size_t count) {
        Heat* active = findStatus(heats, count, "ACTIVE");

        if (!active) {
            Heat* next = nextPending(heats, count, now);
            if (!next) {
                EngineState s;
                s.armed = false;                 // no heats at all
                setLabel(s, "WAITING", 0x44, 0x44, 0x44);
                strcpy(s.timer, "--:--");
                return s;
            }
            if ((next->track_open - now) <= 900) {
                setStatus(next, "ACTIVE");       // auto-activate within 15 min
                active = next;
            } else {
                EngineState s;                   // preview: what is coming up
                s.armed = true;
                setIdentity(s, *next);
                setLabel(s, "WAITING", 0x44, 0x44, 0x44);
                strcpy(s.timer, "--:--");
                return s;
            }
        }

        // ACTIVE heat — phase by the clock (engine.py Phase 2)
        EngineState s;
        s.armed = true;
        setIdentity(s, *active);

        if (now < active->track_open) {
            setLabel(s, "TRACK OPENS IN", 0xFF, 0xFF, 0x00);       // yellow
            formatSeconds(s.timer, active->track_open - now);
        } else if (now < active->track_close) {
            setLabel(s, "ENTER NOW", 0x00, 0xFF, 0x00);            // green
            formatSeconds(s.timer, active->track_close - now);
        } else if (now < active->heat_end) {
            setLabel(s, "HEAT TIME REMAINING", 0xFF, 0x00, 0x00);  // red
            formatSeconds(s.timer, active->heat_end - now);
        } else {
            setStatus(active, "COMPLETED");   // time's up
            s.armed = false;
            setLabel(s, "WAITING", 0x44, 0x44, 0x44);
            strcpy(s.timer, "--:--");
        }
        return s;
    }

private:
    static bool is(const Heat& h, const char* st) {
        return strcmp(h.status, st) == 0;
    }
    static Heat* findStatus(Heat* heats, size_t count, const char* st) {
        for (size_t i = 0; i < count; i++)
            if (is(heats[i], st)) return &heats[i];
        return nullptr;
    }
    static void setStatus(Heat* h, const char* st) {
        strncpy(h->status, st, sizeof(h->status) - 1);
        h->status[sizeof(h->status) - 1] = 0;
    }
    // Earliest READY heat whose window hasn't closed yet.
    static Heat* nextPending(Heat* heats, size_t count, int64_t now) {
        Heat* best = nullptr;
        for (size_t i = 0; i < count; i++) {
            Heat& h = heats[i];
            if (!is(h, "READY") || h.track_close <= now) continue;
            if (!best || h.track_open < best->track_open) best = &h;
        }
        return best;
    }
    static void setIdentity(EngineState& s, const Heat& h) {
        strncpy(s.round, h.round, sizeof(s.round) - 1);
        strncpy(s.heat,  h.heat,  sizeof(s.heat) - 1);
        strncpy(s.group, h.group, sizeof(s.group) - 1);
        s.round[sizeof(s.round) - 1] = 0;
        s.heat[sizeof(s.heat) - 1]   = 0;
        s.group[sizeof(s.group) - 1] = 0;
        s.arrow = (h.dir[0] == 'L' || h.dir[0] == 'l') ? '<'
                : (h.dir[0] == 'R' || h.dir[0] == 'r') ? '>' : '-';
    }
    static void setLabel(EngineState& s, const char* label,
                         uint8_t r, uint8_t g, uint8_t b) {
        strncpy(s.label, label, sizeof(s.label) - 1);
        s.label[sizeof(s.label) - 1] = 0;
        s.r = r; s.g = g; s.b = b;
    }
    static void formatSeconds(char out[8], int64_t seconds) {
        if (seconds < 0) seconds = 0;
        int64_t mins = seconds / 60;
        int64_t secs = seconds % 60;
        if (mins > 99) mins = 99;   // keep MM:SS shape
        out[0] = '0' + (char)((mins / 10) % 10);
        out[1] = '0' + (char)(mins % 10);
        out[2] = ':';
        out[3] = '0' + (char)((secs / 10) % 10);
        out[4] = '0' + (char)(secs % 10);
        out[5] = 0;
    }
};

} // namespace atlas
