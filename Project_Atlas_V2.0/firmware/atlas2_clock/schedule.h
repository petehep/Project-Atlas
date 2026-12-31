// =====================================================================
// schedule.h — heat schedule persistence (Phase A, ATLAS2-PLAN-002 §6.4)
// ---------------------------------------------------------------------
// Heat list CRUD persisted as JSON in SPIFFS (/schedule.json). Written only
// on mutations (flash wear negligible). (SPIFFS, not LittleFS: the board's
// default 16 MB partition scheme ships a spiffs partition.)
// =====================================================================
#pragma once
#include <Arduino.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <vector>
#include "engine.h"

namespace atlas {

class Schedule {
public:
    bool begin() {
        if (!SPIFFS.begin(true)) return false;
        return load();
    }

    bool load() {
        File f = SPIFFS.open("/schedule.json", "r");
        if (!f) { heats_.clear(); nextId_ = 1; return true; }
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, f);
        f.close();
        if (err) { heats_.clear(); nextId_ = 1; return false; }
        heats_.clear();
        nextId_ = doc["next_id"] | 1;
        for (JsonObject o : doc["heats"].as<JsonArray>()) {
            Heat h;
            h.id          = o["id"] | 0;
            strncpy(h.round,  o["round"]  | "--", sizeof(h.round) - 1);
            strncpy(h.heat,   o["heat"]   | "--", sizeof(h.heat) - 1);
            strncpy(h.group,  o["group"]  | "-",  sizeof(h.group) - 1);
            strncpy(h.dir,    o["dir"]    | "-",  sizeof(h.dir) - 1);
            h.track_open   = (int64_t)(o["track_open"]  | 0LL);
            h.track_close  = (int64_t)(o["track_close"] | 0LL);
            h.heat_end     = (int64_t)(o["heat_end"]    | 0LL);
            strncpy(h.status,  o["status"] | "READY", sizeof(h.status) - 1);
            h.status[sizeof(h.status) - 1] = 0;
            heats_.push_back(h);
        }
        return true;
    }

    bool save() {
        JsonDocument doc;
        JsonArray arr = doc["heats"].to<JsonArray>();
        for (const Heat& h : heats_) {
            JsonObject o = arr.add<JsonObject>();
            o["id"] = h.id;
            o["round"] = h.round; o["heat"] = h.heat;
            o["group"] = h.group; o["dir"] = h.dir;
            o["track_open"]  = h.track_open;
            o["track_close"] = h.track_close;
            o["heat_end"]    = h.heat_end;
            o["status"]      = h.status;
        }
        doc["next_id"] = nextId_;
        File f = SPIFFS.open("/schedule.json", "w");
        if (!f) return false;
        bool ok = (serializeJson(doc, f) > 0);
        f.close();
        return ok;
    }

    size_t count() const { return heats_.size(); }
    Heat* data() { return heats_.empty() ? nullptr : &heats_[0]; }
    const std::vector<Heat>& heats() const { return heats_; }

    Heat* find(int32_t id) {
        for (Heat& h : heats_) if (h.id == id) return &h;
        return nullptr;
    }

    int32_t add(const Heat& h) {
        Heat n = h;
        n.id = nextId_++;
        if (n.status[0] == 0) strcpy(n.status, "READY");
        heats_.push_back(n);
        save();
        return n.id;
    }

    bool update(const Heat& h) {
        Heat* p = find(h.id);
        if (!p) return false;
        *p = h;
        return save();
    }

    bool remove(int32_t id) {
        for (size_t i = 0; i < heats_.size(); i++) {
            if (heats_[i].id == id) { heats_.erase(heats_.begin() + i); return save(); }
        }
        return false;
    }

    void clear() { heats_.clear(); nextId_ = 1; save(); }

    bool setStatus(int32_t id, const char* status) {
        Heat* p = find(id);
        if (!p) return false;
        strncpy(p->status, status, sizeof(p->status) - 1);
        p->status[sizeof(p->status) - 1] = 0;
        return save();
    }

    // JSON status array helper (used by get_status replies)
    void appendStatusJson(JsonArray arr) const {
        for (const Heat& h : heats_) {
            JsonObject o = arr.add<JsonObject>();
            o["id"] = h.id;
            o["round"] = h.round; o["heat"] = h.heat;
            o["group"] = h.group; o["dir"] = h.dir;
            o["track_open"]  = h.track_open;
            o["track_close"] = h.track_close;
            o["heat_end"]    = h.heat_end;
            o["status"]      = h.status;
        }
    }

private:
    std::vector<Heat> heats_;
    int32_t nextId_ = 1;
};

} // namespace atlas
