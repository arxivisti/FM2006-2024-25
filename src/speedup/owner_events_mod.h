// =============================================================================
// Module 41C: v0.5.5 Ecosystem Bilingual Events Catalog (data/owner_events.json)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly lazy-loaded (0 disk reads when all v0.5.5
// modules are disabled!). Parses & audits 48 unique balanced RU/EN dilemmas
// covering Campus, Merch/Fans, Owner/Takeover, and Personal Life.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static constexpr int ECO_MAX_EVENTS        = 64;
static constexpr int ECO_MAX_EVENT_OPTIONS = 3;

enum EcoEventCategory : uint8_t {
    ECO_EV_CAT_CAMPUS        = 0,
    ECO_EV_CAT_MERCH_FANS    = 1,
    ECO_EV_CAT_OWNER_DEALS   = 2,
    ECO_EV_CAT_PERSONAL_LIFE = 3,
    ECO_EV_CAT_COUNT         = 4,
};

struct EcoEventOption {
    char label_ru[144];
    char label_en[112];
    int  cash_delta_k;   // Internal GBP thousands, strictly clamped [-600..+600]
    int  board_delta;    // [-15..+15]
    int  fan_delta;      // [-15..+15]
    int  burnout_delta;  // [-15..+15] (negative = recovery!)
    int  strain_delta;   // [-15..+15] (negative = healing!)
};

struct EcoEventDef {
    char    id[48];
    uint8_t category;
    char    trigger[32];
    int     min_cooldown_days;
    char    title_ru[128];
    char    title_en[96];
    char    body_ru[300];
    char    body_en[240];
    int     option_count;
    EcoEventOption options[ECO_MAX_EVENT_OPTIONS];
};

struct EcoEventDb {
    bool        loaded;
    int         count;
    EcoEventDef events[ECO_MAX_EVENTS];
};

struct EcoEventAuditReport {
    int total_events;
    int unique_ids;
    int empty_ru;
    int empty_en;
    int free_lunch_violations;
    int out_of_bounds_deltas;
    int cat_counts[ECO_EV_CAT_COUNT];
};

static inline uint8_t eco_parse_event_category(const char* s) {
    if (!s) return ECO_EV_CAT_CAMPUS;
    if (_stricmp(s, "merch_fans")    == 0) return ECO_EV_CAT_MERCH_FANS;
    if (_stricmp(s, "owner_deals")   == 0) return ECO_EV_CAT_OWNER_DEALS;
    if (_stricmp(s, "personal_life") == 0) return ECO_EV_CAT_PERSONAL_LIFE;
    return ECO_EV_CAT_CAMPUS;
}

static inline bool eco_json_extract_str(const char* start, const char* end, const char* key, char* out, size_t out_sz) {
    if (!start || !end || !key || !out || out_sz == 0) return false;
    out[0] = '\0';
    char pat[80];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    size_t plen = strlen(pat);
    const char* p = start;
    while (p + plen < end) {
        if (memcmp(p, pat, plen) == 0) {
            const char* q = p + plen;
            while (q < end && (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n' || *q == ':')) ++q;
            if (q < end && *q == '"') {
                ++q;
                size_t w = 0;
                while (q < end && *q != '"' && w + 1 < out_sz) {
                    if (*q == '\\' && q + 1 < end) {
                        ++q;
                        if (*q == 'n') out[w++] = ' ';
                        else out[w++] = *q;
                    } else {
                        out[w++] = *q;
                    }
                    ++q;
                }
                out[w] = '\0';
                return true;
            }
        }
        ++p;
    }
    return false;
}

static inline int eco_json_extract_int(const char* start, const char* end, const char* key, int def_val = 0) {
    if (!start || !end || !key) return def_val;
    char pat[80];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    size_t plen = strlen(pat);
    const char* p = start;
    while (p + plen < end) {
        if (memcmp(p, pat, plen) == 0) {
            const char* q = p + plen;
            while (q < end && (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n' || *q == ':')) ++q;
            if (q < end && (*q == '-' || (*q >= '0' && *q <= '9'))) {
                return static_cast<int>(strtol(q, nullptr, 10));
            }
        }
        ++p;
    }
    return def_val;
}

static inline const char* eco_json_find_matching(const char* open_p, const char* lim, char op_ch, char cl_ch) {
    if (!open_p || open_p >= lim || *open_p != op_ch) return nullptr;
    int depth = 0;
    bool in_str = false;
    for (const char* p = open_p; p < lim; ++p) {
        if (*p == '"' && (p == open_p || p[-1] != '\\')) in_str = !in_str;
        if (in_str) continue;
        if (*p == op_ch) ++depth;
        else if (*p == cl_ch) {
            --depth;
            if (depth == 0) return p;
        }
    }
    return nullptr;
}

static inline bool eco_parse_events_json_buffer(const char* buf, size_t len, EcoEventDb& db) {
    memset(&db, 0, sizeof(db));
    if (!buf || len < 16) return false;
    const char* lim = buf + len;
    const char* ev_key = strstr(buf, "\"events\"");
    if (!ev_key || ev_key >= lim) return false;
    const char* arr_open = strchr(ev_key, '[');
    if (!arr_open || arr_open >= lim) return false;
    const char* arr_close = eco_json_find_matching(arr_open, lim, '[', ']');
    if (!arr_close) return false;

    const char* p = arr_open + 1;
    while (p < arr_close && db.count < ECO_MAX_EVENTS) {
        while (p < arr_close && *p != '{') ++p;
        if (p >= arr_close) break;
        const char* obj_end = eco_json_find_matching(p, arr_close, '{', '}');
        if (!obj_end) break;

        EcoEventDef& ev = db.events[db.count];
        memset(&ev, 0, sizeof(ev));
        eco_json_extract_str(p, obj_end, "id", ev.id, sizeof(ev.id));
        char cat_s[32] = {};
        eco_json_extract_str(p, obj_end, "category", cat_s, sizeof(cat_s));
        ev.category = eco_parse_event_category(cat_s);
        eco_json_extract_str(p, obj_end, "trigger", ev.trigger, sizeof(ev.trigger));
        ev.min_cooldown_days = eco_json_extract_int(p, obj_end, "min_cooldown_days", 45);
        eco_json_extract_str(p, obj_end, "title_ru", ev.title_ru, sizeof(ev.title_ru));
        eco_json_extract_str(p, obj_end, "title_en", ev.title_en, sizeof(ev.title_en));
        eco_json_extract_str(p, obj_end, "body_ru",  ev.body_ru,  sizeof(ev.body_ru));
        eco_json_extract_str(p, obj_end, "body_en",  ev.body_en,  sizeof(ev.body_en));

        const char* opt_k = nullptr;
        for (const char* s = p; s + 9 < obj_end; ++s) {
            if (memcmp(s, "\"options\"", 9) == 0) { opt_k = s; break; }
        }
        if (opt_k) {
            const char* oa = strchr(opt_k, '[');
            const char* oc = (oa && oa < obj_end) ? eco_json_find_matching(oa, obj_end, '[', ']') : nullptr;
            if (oa && oc) {
                const char* q = oa + 1;
                while (q < oc && ev.option_count < ECO_MAX_EVENT_OPTIONS) {
                    while (q < oc && *q != '{') ++q;
                    if (q >= oc) break;
                    const char* oe = eco_json_find_matching(q, oc, '{', '}');
                    if (!oe) break;
                    auto& op = ev.options[ev.option_count++];
                    eco_json_extract_str(q, oe, "label_ru", op.label_ru, sizeof(op.label_ru));
                    eco_json_extract_str(q, oe, "label_en", op.label_en, sizeof(op.label_en));
                    op.cash_delta_k  = eco_json_extract_int(q, oe, "cash_delta_k",  0);
                    op.board_delta   = eco_json_extract_int(q, oe, "board_delta",   0);
                    op.fan_delta     = eco_json_extract_int(q, oe, "fan_delta",     0);
                    op.burnout_delta = eco_json_extract_int(q, oe, "burnout_delta", 0);
                    op.strain_delta  = eco_json_extract_int(q, oe, "strain_delta",  0);
                    q = oe + 1;
                }
            }
        }
        if (ev.id[0] && ev.option_count >= 2) db.count++;
        p = obj_end + 1;
    }
    db.loaded = (db.count > 0);
    return db.loaded;
}

static bool eco_load_events_json_file(const wchar_t* path, EcoEventDb& db) {
    memset(&db, 0, sizeof(db));
    if (!path || !path[0]) return false;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    bool ok = false;
    if (GetFileSizeEx(h, &sz) && sz.QuadPart > 16 && sz.QuadPart < 2 * 1024 * 1024) {
        size_t n = static_cast<size_t>(sz.QuadPart);
        char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, n + 2));
        if (buf) {
            DWORD rd = 0;
            if (ReadFile(h, buf, static_cast<DWORD>(n), &rd, nullptr) && rd == n) {
                buf[n] = '\0';
                ok = eco_parse_events_json_buffer(buf, n, db);
            }
            HeapFree(GetProcessHeap(), 0, buf);
        }
    }
    CloseHandle(h);
    return ok;
}

// Strict Balance & Hygiene Auditor (verified by run_x86_tests.exe #121!)
static inline void eco_audit_event_db_pure(const EcoEventDb& db, EcoEventAuditReport* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->total_events = db.count;
    for (int i = 0; i < db.count; ++i) {
        const auto& ev = db.events[i];
        bool dup = false;
        for (int j = 0; j < i; ++j) {
            if (strcmp(db.events[j].id, ev.id) == 0) { dup = true; break; }
        }
        if (!dup && ev.id[0]) out->unique_ids++;
        if (ev.category < ECO_EV_CAT_COUNT) out->cat_counts[ev.category]++;

        if (!ev.title_ru[0] || !ev.body_ru[0]) out->empty_ru++;
        if (!ev.title_en[0] || !ev.body_en[0]) out->empty_en++;

        for (int o = 0; o < ev.option_count; ++o) {
            const auto& op = ev.options[o];
            if (!op.label_ru[0]) out->empty_ru++;
            if (!op.label_en[0]) out->empty_en++;
            if (op.cash_delta_k < -600 || op.cash_delta_k > 600 ||
                op.board_delta < -15 || op.board_delta > 15 ||
                op.fan_delta < -15 || op.fan_delta > 15 ||
                op.burnout_delta < -15 || op.burnout_delta > 15 ||
                op.strain_delta < -15 || op.strain_delta > 15) {
                out->out_of_bounds_deltas++;
            }
            bool has_pos = (op.cash_delta_k > 0 || op.board_delta > 0 || op.fan_delta > 0 || op.burnout_delta < 0 || op.strain_delta < 0);
            bool has_neg = (op.cash_delta_k < 0 || op.board_delta < 0 || op.fan_delta < 0 || op.burnout_delta > 0 || op.strain_delta > 0);
            if (!(has_pos && has_neg)) out->free_lunch_violations++;
        }
    }
}
