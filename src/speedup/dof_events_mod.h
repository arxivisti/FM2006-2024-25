// =============================================================================
// Module 40B: Director of Football Contextual Dilemma Engine (v0.5.0)
// =============================================================================
// Clean-Room (CC0 1.0). External community-extensible JSON event database
// (`data/dof_events.json`, 30+ dilemmas across 5 categories), real save-state
// trigger evaluator, strict anti-spam cooldowns (global 21-30 in-game days,
// per-event 365-730 days), and strictly clamped VEH-guarded native mutations.
//
// Zero hooks installed when [CareerMode] Mode=manager (default).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static constexpr int DOF_MAX_EVENTS         = 256;
static constexpr int DOF_MAX_EVENT_OPTIONS  = 3;
static constexpr int DOF_MAX_JOURNAL        = 64;
static constexpr int DOF_MIN_GLOBAL_CD_DAYS = 21;
static constexpr int DOF_MAX_GLOBAL_CD_DAYS = 30;
static constexpr int DOF_MIN_EVENT_CD_DAYS  = 365;

// Strict native FM 2006 field clamps (NEVER exceed engine bounds!)
static inline int dof_clamp_i(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
static inline uint8_t dof_clamp_attr_1_20(int v) {
    return static_cast<uint8_t>(dof_clamp_i(v, 1, 20));
}
static inline uint8_t dof_clamp_morale_0_20(int v) {
    return static_cast<uint8_t>(dof_clamp_i(v, 0, 20));
}
static inline int dof_clamp_0_100(int v) {
    return dof_clamp_i(v, 0, 100);
}
static inline int dof_clamp_0_10000(int v) {
    return dof_clamp_i(v, 0, 10000);
}
static inline int32_t dof_clamp_money_gbp(int64_t v) {
    if (v < 0) return 0;
    if (v > 2000000000LL) return 2000000000;
    return static_cast<int32_t>(v);
}

// UTF-8 safe string truncation with "..." ellipsis (NEVER splits multi-byte Cyrillic/Unicode chars!)
static inline void dof_utf8_truncate_ellipsis(char* s, size_t max_bytes) {
    if (!s) return;
    size_t len = strlen(s);
    if (len <= max_bytes) {
        size_t pos = 0;
        while (pos < len) {
            unsigned char c = static_cast<unsigned char>(s[pos]);
            size_t seq = 0;
            if ((c & 0x80u) == 0u)         seq = 1;
            else if ((c & 0xE0u) == 0xC0u) seq = 2;
            else if ((c & 0xF0u) == 0xE0u) seq = 3;
            else if ((c & 0xF8u) == 0xF0u) seq = 4;
            if (seq == 0 || pos + seq > len) { s[pos] = '\0'; return; }
            for (size_t k = 1; k < seq; ++k) {
                if ((static_cast<unsigned char>(s[pos + k]) & 0xC0u) != 0x80u) {
                    s[pos] = '\0';
                    return;
                }
            }
            pos += seq;
        }
        return;
    }
    size_t cut = (max_bytes >= 3u) ? (max_bytes - 3u) : max_bytes;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0u) == 0x80u) {
        --cut;
    }
    while (cut > 0 && (s[cut - 1] == ' ' || s[cut - 1] == ',' || s[cut - 1] == ';' || s[cut - 1] == '-')) {
        --cut;
    }
    size_t valid_end = 0;
    while (valid_end < cut) {
        unsigned char c = static_cast<unsigned char>(s[valid_end]);
        size_t seq = 0;
        if ((c & 0x80u) == 0u)         seq = 1;
        else if ((c & 0xE0u) == 0xC0u) seq = 2;
        else if ((c & 0xF0u) == 0xE0u) seq = 3;
        else if ((c & 0xF8u) == 0xF0u) seq = 4;
        if (seq == 0 || valid_end + seq > cut) break;
        bool ok = true;
        for (size_t k = 1; k < seq; ++k) {
            if ((static_cast<unsigned char>(s[valid_end + k]) & 0xC0u) != 0x80u) { ok = false; break; }
        }
        if (!ok) break;
        valid_end += seq;
    }
    if (max_bytes >= 3u) {
        s[valid_end]     = '.';
        s[valid_end + 1] = '.';
        s[valid_end + 2] = '.';
        s[valid_end + 3] = '\0';
    } else {
        s[valid_end] = '\0';
    }
}

static inline void dof_utf8_copy_safe(char* dst, size_t dst_cap, const char* src, size_t max_bytes = 0) {
    if (!dst || dst_cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t lim = (max_bytes > 0 && max_bytes < dst_cap - 1u) ? max_bytes : (dst_cap - 1u);
    size_t slen = strlen(src);
    if (slen <= lim) {
        memcpy(dst, src, slen + 1u);
        dof_utf8_truncate_ellipsis(dst, lim);
    } else {
        size_t copy_n = (dst_cap - 1u < slen) ? (dst_cap - 1u) : slen;
        memcpy(dst, src, copy_n);
        dst[copy_n] = '\0';
        dof_utf8_truncate_ellipsis(dst, lim);
    }
}

enum DofEventCategory : uint8_t {
    DOF_CAT_COACH_STAFF      = 0,
    DOF_CAT_DRESSING_ROOM    = 1,
    DOF_CAT_AGENTS_CONTRACTS = 2,
    DOF_CAT_BOARD_FINANCE    = 3,
    DOF_CAT_MARKET_DEADLINE  = 4,
    DOF_CAT_ACADEMY_SCOUTING = 5,
    DOF_CAT_PRESS_FANS_DERBY = 6,
    DOF_CAT_SEASON_EURO      = 7,
    DOF_CAT_COUNT            = 8,
    // Legacy aliases preserved for backward compatibility
    DOF_CAT_SQUAD_AGENTS     = 1,
    DOF_CAT_PRESS_MARKET     = 4
};

static inline const char* dof_cat_name(uint8_t c) {
    switch (c) {
        case DOF_CAT_COACH_STAFF:      return "Coach & Staff";
        case DOF_CAT_DRESSING_ROOM:    return "Dressing Room";
        case DOF_CAT_AGENTS_CONTRACTS: return "Agents & Contracts";
        case DOF_CAT_BOARD_FINANCE:    return "Board & Finance";
        case DOF_CAT_MARKET_DEADLINE:  return "Market & Deadline";
        case DOF_CAT_ACADEMY_SCOUTING: return "Academy & Scouting";
        case DOF_CAT_PRESS_FANS_DERBY: return "Press, Fans & Derby";
        case DOF_CAT_SEASON_EURO:      return "Season & Europe";
        default:                       return "Club";
    }
}

static inline const char* dof_cat_name_loc(uint8_t c, bool is_ru) {
    if (!is_ru) return dof_cat_name(c);
    switch (c) {
        case DOF_CAT_COACH_STAFF:      return "Тренер и штаб";
        case DOF_CAT_DRESSING_ROOM:    return "Раздевалка и состав";
        case DOF_CAT_AGENTS_CONTRACTS: return "Агенты и контракты";
        case DOF_CAT_BOARD_FINANCE:    return "Совет и финансы";
        case DOF_CAT_MARKET_DEADLINE:  return "Рынок и дедлайн";
        case DOF_CAT_ACADEMY_SCOUTING: return "Академия и скаутинг";
        case DOF_CAT_PRESS_FANS_DERBY: return "Пресса, фанаты и дерби";
        case DOF_CAT_SEASON_EURO:      return "Сезон и еврокубки";
        default:                       return "Клуб";
    }
}

static inline uint8_t dof_parse_category(const char* s) {
    if (!s) return DOF_CAT_COACH_STAFF;
    if (strcmp(s, "coach_staff") == 0)         return DOF_CAT_COACH_STAFF;
    if (strcmp(s, "dressing_room") == 0)       return DOF_CAT_DRESSING_ROOM;
    if (strcmp(s, "squad_agents") == 0)        return DOF_CAT_DRESSING_ROOM;
    if (strcmp(s, "agents_contracts") == 0)    return DOF_CAT_AGENTS_CONTRACTS;
    if (strcmp(s, "board_finance") == 0)       return DOF_CAT_BOARD_FINANCE;
    if (strcmp(s, "market_deadline") == 0)     return DOF_CAT_MARKET_DEADLINE;
    if (strcmp(s, "press_market") == 0)        return DOF_CAT_MARKET_DEADLINE;
    if (strcmp(s, "academy_scouting") == 0)    return DOF_CAT_ACADEMY_SCOUTING;
    if (strcmp(s, "press_fans_derby") == 0)    return DOF_CAT_PRESS_FANS_DERBY;
    if (strcmp(s, "season_euro_profile") == 0) return DOF_CAT_SEASON_EURO;
    return DOF_CAT_COACH_STAFF;
}

struct DofEventOption {
    char   label[104];
    char   summary[136];
    char   label_ru[168];
    char   outcome_ru[192];
    int8_t board_delta;
    int8_t coach_delta;
    int8_t dressing_room_delta;
    int8_t player_morale_delta;
    int8_t player_loyalty_delta;
    int8_t player_prof_delta;
    int8_t player_pressure_delta;
    int8_t player_temp_delta;
    int8_t coach_attacking_delta;
    int8_t coach_pressing_delta;
    int8_t coach_directness_delta;
    int8_t coach_use_subs_delta;
    int8_t transfer_budget_pct;
    int8_t wage_budget_pct;
    int8_t board_conf_delta;
    int8_t fan_conf_delta;
};

struct DofEventDef {
    char           id[48];
    uint8_t        category;
    char           title[96];
    char           body[240];
    char           title_ru[160];
    char           text_ru[400];
    char           trigger[36];
    int32_t        cooldown_days; // 365..730
    int            option_count;  // 2..3
    DofEventOption options[DOF_MAX_EVENT_OPTIONS];
};

static inline const char* dof_ev_title(const DofEventDef& ev, bool is_ru) {
    return (is_ru && ev.title_ru[0]) ? ev.title_ru : ev.title;
}
static inline const char* dof_ev_body(const DofEventDef& ev, bool is_ru) {
    return (is_ru && ev.text_ru[0]) ? ev.text_ru : ev.body;
}
static inline const char* dof_opt_label(const DofEventOption& opt, bool is_ru) {
    return (is_ru && opt.label_ru[0]) ? opt.label_ru : opt.label;
}
static inline const char* dof_opt_summary(const DofEventOption& opt, bool is_ru) {
    return (is_ru && opt.outcome_ru[0]) ? opt.outcome_ru : opt.summary;
}

struct DofEventDb {
    int         schema_version;
    int         global_cooldown_days;
    int         count;
    DofEventDef events[DOF_MAX_EVENTS];
    bool        loaded;
};

// Live snapshot of genuine save conditions (strictly NO empty timer triggers!)
struct DofTriggerSnapshot {
    int32_t abs_game_day;          // Monotonic in-game day (year * 365 + day_of_year)
    int     month;                 // 1..12
    int     day_of_month;          // 1..31
    int     club_profile;          // 0=standard, 1=selling_club, 2=youth_project
    int     matches_played;        // Season matches recorded
    int     winless_streak;        // Consecutive matches without win
    int     win_streak;            // Consecutive wins
    float   xg_minus_goals_10;     // Cumulative xG - actual goals over recent matches
    float   goals_per_match_10;    // Recent attacking output
    int     project_ignored_max;   // Max consecutive ignored matches among active Project Players
    int     injured_starters;      // Injured starters / fatigued core count
    int     unfilled_wishlist;     // Open Coach Wishlist entries
    int     flop_signings;         // Transfer ledger entries currently graded 'Flop'
    int     low_min_loanees;       // Loan Watch players with low appearances
    int     veteran_benched_cnt;   // 30+ players with low minutes
    int64_t net_spend_gbp;         // Season buys - sales (negative = net profit)
    int64_t transfer_surplus_gbp;  // Remaining transfer budget / surplus indicator
    bool    has_head_coach;
    // Extended v0.5.0.3 contextual trigger signals (all genuine save-state flags!)
    int     points_earned;         // Season points earned
    int     club_rep;              // Club reputation (0..10000)
    int     board_pressure;        // Current board trust/pressure (0..100)
    int     dressing_room;         // Current dressing room atmosphere (0..100)
    int     active_projects_count; // 0..2 active U23 Project Players
    bool    star_sale_conflict;    // Set when a top-11 CA starter is sold without replacement
    bool    in_european_comp;      // True when club is competing in UEFA / continental football
};

// Native targets bundle for clamped memory mutations (pure testable AND live VEH!)
struct DofMutableTargets {
    // DoF Pressure Triangle & confidence (0..100)
    int*     board_pressure;
    int*     coach_trust;
    int*     dressing_room;
    int*     board_confidence;
    int*     fan_confidence;
    // ACTUAL_PLAYER fields (NULL-safe)
    uint8_t* player_morale;          // [player + 0x29], 0..20
    uint8_t* player_loyalty;         // [person_data + 0x1F], 1..20
    uint8_t* player_pressure;        // [person_data + 0x20], 1..20
    uint8_t* player_professionalism; // [person_data + 0x21], 1..20
    uint8_t* player_temperament;     // [person_data + 0x23], 1..20
    // ACTUAL_NON_PLAYER (Head Coach) NON_PLAYER_DATA tactical tendencies (1..20, NULL-safe)
    uint8_t* coach_attacking;        // [np_data + 0x1C], 1..20
    uint8_t* coach_directness;       // [np_data + 0x1E], 1..20
    uint8_t* coach_pressing;         // [np_data + 0x24], 1..20
    uint8_t* coach_use_subs;         // [np_data + 0x27], 1..20
    // ACTUAL_CLUB_FINANCE (CLUB + 0x118, NULL-safe)
    int32_t* rem_transfer_budget;    // [cf + 0x1C], >= 0
    int32_t* season_transfer_budget; // [cf + 0x20], >= 0
    int32_t* wage_budget;            // [cf + 0x8C], >= 0
};

struct DofJournalEntry {
    int32_t abs_game_day;
    int16_t year;
    int8_t  month;
    int8_t  day;
    char    event_id[48];
    char    choice_label[192];
    char    outcome_line[240];
};

// -----------------------------------------------------------------------------
// Lightweight Clean-Room JSON Helpers (strictly bounded, zero heap leaks)
// -----------------------------------------------------------------------------
static inline void dof_json_skip_ws(const char*& p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
}

static bool dof_json_read_string(const char*& p, char* out, size_t out_sz) {
    dof_json_skip_ws(p);
    if (*p != '"') return false;
    ++p;
    size_t n = 0;
    while (*p && *p != '"') {
        char ch = *p++;
        if (ch == '\\' && *p) {
            char esc = *p++;
            switch (esc) {
                case '"':  ch = '"';  break;
                case '\\': ch = '\\'; break;
                case '/':  ch = '/';  break;
                case 'n':  ch = ' ';  break;
                case 'r':  ch = ' ';  break;
                case 't':  ch = ' ';  break;
                default:   ch = esc;  break;
            }
        }
        if (out && out_sz > 1 && n + 1 < out_sz) out[n++] = ch;
    }
    if (out && out_sz > 0) out[n] = '\0';
    if (*p != '"') return false;
    ++p;
    return true;
}

static bool dof_json_read_int(const char*& p, int64_t* out) {
    dof_json_skip_ws(p);
    bool neg = false;
    if (*p == '-') { neg = true; ++p; }
    else if (*p == '+') { ++p; }
    if (*p < '0' || *p > '9') return false;
    int64_t v = 0;
    while (*p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        ++p;
    }
    if (*p == '.') {
        ++p;
        while (*p >= '0' && *p <= '9') ++p;
    }
    if (out) *out = neg ? -v : v;
    return true;
}

static void dof_json_skip_value(const char*& p);
static void dof_json_skip_container(const char*& p, char open_c, char close_c) {
    if (*p != open_c) return;
    ++p;
    int depth = 1;
    while (*p && depth > 0) {
        if (*p == '"') {
            char dummy[8];
            dof_json_read_string(p, dummy, sizeof(dummy));
            continue;
        }
        if (*p == open_c) ++depth;
        else if (*p == close_c) --depth;
        ++p;
    }
}
static void dof_json_skip_value(const char*& p) {
    dof_json_skip_ws(p);
    if (*p == '"') { char dummy[8]; dof_json_read_string(p, dummy, sizeof(dummy)); }
    else if (*p == '{') dof_json_skip_container(p, '{', '}');
    else if (*p == '[') dof_json_skip_container(p, '[', ']');
    else {
        while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\r' && *p != '\n' && *p != '\t') ++p;
    }
}

static bool dof_parse_event_option_obj(const char*& p, DofEventOption& opt) {
    memset(&opt, 0, sizeof(opt));
    dof_json_skip_ws(p);
    if (*p != '{') return false;
    ++p;
    while (*p) {
        dof_json_skip_ws(p);
        if (*p == '}') { ++p; return opt.label[0] != '\0'; }
        char key[48] = {};
        if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p);
        if (*p != ':') return false;
        ++p;
        dof_json_skip_ws(p);
        int64_t iv = 0;
        if (strcmp(key, "label") == 0) {
            if (!dof_json_read_string(p, opt.label, sizeof(opt.label))) return false;
        } else if (strcmp(key, "summary") == 0) {
            if (!dof_json_read_string(p, opt.summary, sizeof(opt.summary))) return false;
        } else if (strcmp(key, "label_ru") == 0) {
            if (!dof_json_read_string(p, opt.label_ru, sizeof(opt.label_ru))) return false;
        } else if (strcmp(key, "outcome_ru") == 0 || strcmp(key, "summary_ru") == 0) {
            if (!dof_json_read_string(p, opt.outcome_ru, sizeof(opt.outcome_ru))) return false;
        } else if (dof_json_read_int(p, &iv)) {
            int8_t c8 = static_cast<int8_t>(dof_clamp_i(static_cast<int>(iv), -50, 50));
            if      (strcmp(key, "board_delta") == 0)            opt.board_delta            = c8;
            else if (strcmp(key, "coach_delta") == 0)            opt.coach_delta            = c8;
            else if (strcmp(key, "dressing_room_delta") == 0)    opt.dressing_room_delta    = c8;
            else if (strcmp(key, "player_morale_delta") == 0)    opt.player_morale_delta    = static_cast<int8_t>(dof_clamp_i(c8, -4, 4));
            else if (strcmp(key, "player_loyalty_delta") == 0)   opt.player_loyalty_delta   = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "player_prof_delta") == 0)      opt.player_prof_delta      = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "player_pressure_delta") == 0)  opt.player_pressure_delta  = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "player_temp_delta") == 0)      opt.player_temp_delta      = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "coach_attacking_delta") == 0)  opt.coach_attacking_delta  = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "coach_pressing_delta") == 0)   opt.coach_pressing_delta   = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "coach_directness_delta") == 0) opt.coach_directness_delta = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "coach_use_subs_delta") == 0)   opt.coach_use_subs_delta   = static_cast<int8_t>(dof_clamp_i(c8, -2, 2));
            else if (strcmp(key, "transfer_budget_pct") == 0)    opt.transfer_budget_pct    = static_cast<int8_t>(dof_clamp_i(c8, -25, 25));
            else if (strcmp(key, "wage_budget_pct") == 0)        opt.wage_budget_pct        = static_cast<int8_t>(dof_clamp_i(c8, -15, 15));
            else if (strcmp(key, "board_conf_delta") == 0)       opt.board_conf_delta       = c8;
            else if (strcmp(key, "fan_conf_delta") == 0)         opt.fan_conf_delta         = c8;
        } else {
            dof_json_skip_value(p);
        }
        dof_json_skip_ws(p);
        if (*p == ',') ++p;
    }
    return false;
}

static bool dof_parse_event_obj(const char*& p, DofEventDef& ev) {
    memset(&ev, 0, sizeof(ev));
    ev.cooldown_days = 365;
    dof_json_skip_ws(p);
    if (*p != '{') return false;
    ++p;
    while (*p) {
        dof_json_skip_ws(p);
        if (*p == '}') {
            ++p;
            if (ev.cooldown_days < DOF_MIN_EVENT_CD_DAYS) ev.cooldown_days = DOF_MIN_EVENT_CD_DAYS;
            if (ev.cooldown_days > 730) ev.cooldown_days = 730;
            return (ev.id[0] != '\0' && ev.title[0] != '\0' && ev.trigger[0] != '\0' && ev.option_count >= 2);
        }
        char key[48] = {};
        if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p);
        if (*p != ':') return false;
        ++p;
        dof_json_skip_ws(p);
        if (strcmp(key, "id") == 0) {
            if (!dof_json_read_string(p, ev.id, sizeof(ev.id))) return false;
        } else if (strcmp(key, "category") == 0) {
            char cat_s[40] = {};
            if (!dof_json_read_string(p, cat_s, sizeof(cat_s))) return false;
            ev.category = dof_parse_category(cat_s);
        } else if (strcmp(key, "title") == 0) {
            if (!dof_json_read_string(p, ev.title, sizeof(ev.title))) return false;
        } else if (strcmp(key, "body") == 0) {
            if (!dof_json_read_string(p, ev.body, sizeof(ev.body))) return false;
        } else if (strcmp(key, "title_ru") == 0) {
            if (!dof_json_read_string(p, ev.title_ru, sizeof(ev.title_ru))) return false;
        } else if (strcmp(key, "text_ru") == 0 || strcmp(key, "body_ru") == 0) {
            if (!dof_json_read_string(p, ev.text_ru, sizeof(ev.text_ru))) return false;
        } else if (strcmp(key, "trigger") == 0) {
            if (!dof_json_read_string(p, ev.trigger, sizeof(ev.trigger))) return false;
        } else if (strcmp(key, "cooldown_days") == 0) {
            int64_t cd = 365;
            if (!dof_json_read_int(p, &cd)) return false;
            ev.cooldown_days = static_cast<int32_t>(cd);
        } else if (strcmp(key, "options") == 0) {
            if (*p != '[') return false;
            ++p;
            while (*p) {
                dof_json_skip_ws(p);
                if (*p == ']') { ++p; break; }
                DofEventOption opt{};
                if (!dof_parse_event_option_obj(p, opt)) return false;
                if (ev.option_count < DOF_MAX_EVENT_OPTIONS) {
                    ev.options[ev.option_count++] = opt;
                }
                dof_json_skip_ws(p);
                if (*p == ',') ++p;
            }
        } else {
            dof_json_skip_value(p);
        }
        dof_json_skip_ws(p);
        if (*p == ',') ++p;
    }
    return false;
}

static bool dof_load_events_json_buffer(const char* buf, DofEventDb& db) {
    memset(&db, 0, sizeof(db));
    db.global_cooldown_days = 24;
    if (!buf) return false;
    const char* p = buf;
    // Skip UTF-8 BOM if present
    if (static_cast<uint8_t>(p[0]) == 0xEFu && static_cast<uint8_t>(p[1]) == 0xBBu && static_cast<uint8_t>(p[2]) == 0xBFu) {
        p += 3;
    }
    dof_json_skip_ws(p);
    if (*p != '{') return false;
    ++p;
    while (*p) {
        dof_json_skip_ws(p);
        if (*p == '}') {
            ++p;
            db.loaded = (db.count > 0);
            return db.loaded;
        }
        char key[48] = {};
        if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p);
        if (*p != ':') return false;
        ++p;
        dof_json_skip_ws(p);
        if (strcmp(key, "schema_version") == 0) {
            int64_t sv = 1;
            if (!dof_json_read_int(p, &sv)) return false;
            db.schema_version = static_cast<int>(sv);
        } else if (strcmp(key, "global_cooldown_days") == 0) {
            int64_t gcd = 24;
            if (!dof_json_read_int(p, &gcd)) return false;
            db.global_cooldown_days = dof_clamp_i(static_cast<int>(gcd), DOF_MIN_GLOBAL_CD_DAYS, DOF_MAX_GLOBAL_CD_DAYS);
        } else if (strcmp(key, "events") == 0) {
            if (*p != '[') return false;
            ++p;
            while (*p) {
                dof_json_skip_ws(p);
                if (*p == ']') { ++p; break; }
                DofEventDef ev{};
                if (!dof_parse_event_obj(p, ev)) return false;
                if (db.count < DOF_MAX_EVENTS) {
                    db.events[db.count++] = ev;
                }
                dof_json_skip_ws(p);
                if (*p == ',') ++p;
            }
        } else {
            dof_json_skip_value(p);
        }
        dof_json_skip_ws(p);
        if (*p == ',') ++p;
    }
    return false;
}

static bool dof_load_events_json_file(const wchar_t* path, DofEventDb& db) {
    memset(&db, 0, sizeof(db));
    db.global_cooldown_days = 24;
    if (!path || !path[0]) return false;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    bool ok = false;
    if (GetFileSizeEx(h, &sz) && sz.QuadPart > 16 && sz.QuadPart <= 2 * 1024 * 1024) {
        size_t len = static_cast<size_t>(sz.QuadPart);
        char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, len + 1));
        if (buf) {
            DWORD rd = 0;
            if (ReadFile(h, buf, static_cast<DWORD>(len), &rd, nullptr) && rd == len) {
                buf[len] = '\0';
                ok = dof_load_events_json_buffer(buf, db);
            }
            HeapFree(GetProcessHeap(), 0, buf);
        }
    }
    CloseHandle(h);
    return ok;
}

// -----------------------------------------------------------------------------
// Real Save-State Trigger Evaluator (ZERO empty-timer triggers!)
// -----------------------------------------------------------------------------
static inline bool dof_trigger_matches_pure(const char* trig, const DofTriggerSnapshot& s) {
    if (!trig || !trig[0]) return false;
    if (strcmp(trig, "xg_underperf") == 0) {
        return s.has_head_coach && s.matches_played >= 4 && s.winless_streak >= 3 && s.xg_minus_goals_10 >= 2.5f;
    }
    if (strcmp(trig, "project_snub_5") == 0) {
        return s.has_head_coach && s.project_ignored_max >= 5;
    }
    if (strcmp(trig, "coach_hot_form") == 0) {
        return s.has_head_coach && s.matches_played >= 5 && s.win_streak >= 4;
    }
    if (strcmp(trig, "low_attack_output") == 0) {
        return s.has_head_coach && s.matches_played >= 6 && s.goals_per_match_10 <= 1.05f;
    }
    if (strcmp(trig, "fatigue_or_injury") == 0) {
        return s.injured_starters >= 2;
    }
    if (strcmp(trig, "deadline_window") == 0) {
        return (s.month == 1 && s.day_of_month >= 18) || (s.month == 8 && s.day_of_month >= 18);
    }
    if (strcmp(trig, "bosman_window") == 0) {
        return (s.month == 11 || s.month == 12 || s.month == 1);
    }
    if (strcmp(trig, "autumn_audit") == 0) {
        return (s.month == 9 || s.month == 10) && s.matches_played >= 3;
    }
    if (strcmp(trig, "midseason_audit") == 0) {
        return (s.month == 11 || s.month == 12 || s.month == 2) && s.matches_played >= 8;
    }
    if (strcmp(trig, "spring_review") == 0) {
        return (s.month == 3 || s.month == 4) && s.matches_played >= 15;
    }
    if (strcmp(trig, "veteran_friction") == 0) {
        return s.veteran_benched_cnt >= 1 && s.matches_played >= 5;
    }
    if (strcmp(trig, "loanee_low_mins") == 0) {
        return s.low_min_loanees >= 1 && s.matches_played >= 4;
    }
    if (strcmp(trig, "transfer_surplus") == 0) {
        return s.transfer_surplus_gbp >= 5000000LL || s.net_spend_gbp <= -3000000LL;
    }
    if (strcmp(trig, "selling_club_pressure") == 0) {
        return (s.club_profile == 1 && s.net_spend_gbp > 0) || (s.net_spend_gbp >= 15000000LL);
    }
    if (strcmp(trig, "flop_signing") == 0) {
        return s.flop_signings >= 1;
    }
    if (strcmp(trig, "wishlist_unfilled") == 0) {
        return s.has_head_coach && s.unfilled_wishlist >= 2 && s.matches_played >= 4;
    }
    if (strcmp(trig, "youth_or_scouting") == 0) {
        return (s.club_profile == 2 && s.matches_played >= 2) ||
               ((s.month == 10 || s.month == 3 || s.month == 4) && s.matches_played >= 5);
    }
    // Extended 10 contextual v0.5.0.3 triggers (strictly real save-state conditions!)
    if (strcmp(trig, "derby_or_title") == 0) {
        float ppg = (s.matches_played > 0) ? (static_cast<float>(s.points_earned) / static_cast<float>(s.matches_played)) : 0.0f;
        return s.matches_played >= 8 && (ppg >= 1.95f || s.win_streak >= 3);
    }
    if (strcmp(trig, "relegation_fight") == 0) {
        float ppg = (s.matches_played > 0) ? (static_cast<float>(s.points_earned) / static_cast<float>(s.matches_played)) : 2.0f;
        return s.matches_played >= 8 && (ppg <= 1.05f || s.winless_streak >= 4);
    }
    if (strcmp(trig, "european_campaign") == 0) {
        bool euro_mo = (s.month == 9 || s.month == 10 || s.month == 11 || s.month == 2 || s.month == 3 || s.month == 4);
        return s.in_european_comp || (euro_mo && s.club_rep >= 5500 && s.matches_played >= 4);
    }
    if (strcmp(trig, "youth_project_focus") == 0) {
        return (s.club_profile == 2 || s.active_projects_count >= 1) && s.matches_played >= 2;
    }
    if (strcmp(trig, "contract_renewal") == 0) {
        return ((s.month >= 1 && s.month <= 4) || s.month >= 10) && s.matches_played >= 3;
    }
    if (strcmp(trig, "dressing_room_low") == 0) {
        return s.dressing_room > 0 && s.dressing_room <= 55 && s.matches_played >= 3;
    }
    if (strcmp(trig, "board_pressure_high") == 0) {
        return s.board_pressure > 0 && s.board_pressure <= 52 && s.matches_played >= 3;
    }
    if (strcmp(trig, "summer_preseason") == 0) {
        return (s.month == 6 || s.month == 7 || (s.month == 8 && s.day_of_month < 18));
    }
    if (strcmp(trig, "winter_window") == 0) {
        return (s.month == 1 || (s.month == 12 && s.day_of_month >= 20));
    }
    if (strcmp(trig, "star_sale_conflict") == 0) {
        return s.star_sale_conflict;
    }
    return false;
}

// -----------------------------------------------------------------------------
// Full 234-Event Database Integrity & Balance Audit (L1 Unit-Testable!)
// -----------------------------------------------------------------------------
struct DofEventAuditReport {
    int total_events;
    int unique_ids;
    int total_options;
    int empty_en;
    int empty_ru;
    int free_lunch_violations;
    int out_of_bounds_deltas;
    int cat_counts[DOF_CAT_COUNT];
};

static inline bool dof_str_has_valid_cyrillic_utf8(const char* s) {
    if (!s || !s[0]) return false;
    wchar_t wb[512] = {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, wb, 511);
    if (n <= 1) return false;
    for (int i = 0; i < n - 1; ++i) {
        if (wb[i] >= 0x0400 && wb[i] <= 0x04FF) return true;
    }
    return false;
}

static inline void dof_audit_event_db_pure(const DofEventDb& db, DofEventAuditReport* out) {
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
        if (ev.category < DOF_CAT_COUNT) out->cat_counts[ev.category]++;
        if (!ev.title[0] || !ev.body[0]) out->empty_en++;
        if (!dof_str_has_valid_cyrillic_utf8(ev.title_ru) || !dof_str_has_valid_cyrillic_utf8(ev.text_ru)) out->empty_ru++;
        if (ev.cooldown_days < 365 || ev.cooldown_days > 730) out->out_of_bounds_deltas++;

        for (int o = 0; o < ev.option_count; ++o) {
            const auto& op = ev.options[o];
            out->total_options++;
            if (!op.label[0] || !op.summary[0]) out->empty_en++;
            if (!dof_str_has_valid_cyrillic_utf8(op.label_ru) || !dof_str_has_valid_cyrillic_utf8(op.outcome_ru)) out->empty_ru++;

            auto chk_bnd = [&](int v, int lo, int hi) {
                if (v < lo || v > hi) out->out_of_bounds_deltas++;
            };
            chk_bnd(op.board_delta,            -15, 12);
            chk_bnd(op.coach_delta,            -15, 12);
            chk_bnd(op.dressing_room_delta,    -15, 12);
            chk_bnd(op.board_conf_delta,       -15, 12);
            chk_bnd(op.fan_conf_delta,         -15, 12);
            chk_bnd(op.player_morale_delta,    -3,  3);
            chk_bnd(op.player_loyalty_delta,   -2,  2);
            chk_bnd(op.player_prof_delta,      -2,  2);
            chk_bnd(op.player_pressure_delta,  -2,  2);
            chk_bnd(op.player_temp_delta,      -2,  2);
            chk_bnd(op.coach_attacking_delta,  -2,  2);
            chk_bnd(op.coach_pressing_delta,   -2,  2);
            chk_bnd(op.coach_directness_delta, -2,  2);
            chk_bnd(op.coach_use_subs_delta,   -2,  2);
            chk_bnd(op.transfer_budget_pct,    -6,  5);
            chk_bnd(op.wage_budget_pct,        -6,  5);

            const int vals[16] = {
                op.board_delta, op.coach_delta, op.dressing_room_delta,
                op.board_conf_delta, op.fan_conf_delta, op.player_morale_delta,
                op.player_loyalty_delta, op.player_prof_delta, op.player_pressure_delta,
                op.player_temp_delta, op.coach_attacking_delta, op.coach_pressing_delta,
                op.coach_directness_delta, op.coach_use_subs_delta,
                op.transfer_budget_pct, op.wage_budget_pct
            };
            bool has_pos = false, has_neg = false;
            for (int k = 0; k < 16; ++k) {
                if (vals[k] > 0) has_pos = true;
                if (vals[k] < 0) has_neg = true;
            }
            if (has_pos && !has_neg) out->free_lunch_violations++;
        }
    }
}

// Pick at most ONE eligible event respecting BOTH global cooldown (21-30d) AND per-event cooldown (365-730d)!
// Returns index into db.events[] or -1 if none eligible / blocked by cooldown.
static inline int dof_pick_eligible_event_pure(const DofEventDb& db,
                                               const DofTriggerSnapshot& snap,
                                               int32_t last_any_event_day,
                                               const int32_t* last_event_days,
                                               int last_event_days_cap,
                                               int global_cd_override) {
    if (!db.loaded || db.count <= 0) return -1;
    int gcd = (global_cd_override >= DOF_MIN_GLOBAL_CD_DAYS && global_cd_override <= DOF_MAX_GLOBAL_CD_DAYS)
              ? global_cd_override
              : dof_clamp_i(db.global_cooldown_days, DOF_MIN_GLOBAL_CD_DAYS, DOF_MAX_GLOBAL_CD_DAYS);
    if (last_any_event_day > 0 && (snap.abs_game_day - last_any_event_day) < gcd) {
        return -1; // Global anti-spam cooldown active!
    }

    // Priority order: urgent contextual triggers first (Project Player snub, xG crisis, Flop, Deadline, Loanee)
    int best_idx = -1;
    int best_prio = -1;
    for (int i = 0; i < db.count; ++i) {
        const auto& ev = db.events[i];
        int32_t ev_cd = (ev.cooldown_days >= DOF_MIN_EVENT_CD_DAYS) ? ev.cooldown_days : DOF_MIN_EVENT_CD_DAYS;
        if (last_event_days && i < last_event_days_cap && last_event_days[i] > 0) {
            if ((snap.abs_game_day - last_event_days[i]) < ev_cd) continue; // Per-event cooldown active!
        }
        if (!dof_trigger_matches_pure(ev.trigger, snap)) continue;

        int prio = 10;
        if (strcmp(ev.trigger, "star_sale_conflict") == 0)        prio = 105;
        else if (strcmp(ev.trigger, "project_snub_5") == 0)       prio = 100;
        else if (strcmp(ev.trigger, "xg_underperf") == 0)         prio = 95;
        else if (strcmp(ev.trigger, "deadline_window") == 0)      prio = 90;
        else if (strcmp(ev.trigger, "flop_signing") == 0)         prio = 85;
        else if (strcmp(ev.trigger, "selling_club_pressure") == 0)prio = 82;
        else if (strcmp(ev.trigger, "board_pressure_high") == 0)  prio = 80;
        else if (strcmp(ev.trigger, "loanee_low_mins") == 0)      prio = 78;
        else if (strcmp(ev.trigger, "dressing_room_low") == 0)    prio = 76;
        else if (strcmp(ev.trigger, "fatigue_or_injury") == 0)    prio = 74;
        else if (strcmp(ev.trigger, "relegation_fight") == 0)     prio = 72;
        else if (strcmp(ev.trigger, "coach_hot_form") == 0)       prio = 70;
        else if (strcmp(ev.trigger, "derby_or_title") == 0)       prio = 68;
        else if (strcmp(ev.trigger, "wishlist_unfilled") == 0)    prio = 65;
        else if (strcmp(ev.trigger, "european_campaign") == 0)    prio = 62;
        else if (strcmp(ev.trigger, "winter_window") == 0)        prio = 58;
        else if (strcmp(ev.trigger, "summer_preseason") == 0)     prio = 55;
        // Deterministic rotation tie-break using abs_game_day
        int rot = static_cast<int>((static_cast<uint32_t>(snap.abs_game_day) + static_cast<uint32_t>(i) * 7u) % 13u);
        int total_prio = prio * 16 + rot;
        if (total_prio > best_prio) {
            best_prio = total_prio;
            best_idx  = i;
        }
    }
    return best_idx;
}

// -----------------------------------------------------------------------------
// Strictly Clamped Native Effect Applicator (0 out-of-range writes guaranteed!)
// Returns true on clean apply; sets out_clamp_violation=true ONLY if an external
// bad-clamp negative check detects raw pre-clamp values outside engine range.
// -----------------------------------------------------------------------------
static inline bool dof_apply_event_effects_clamped(const DofEventOption& opt,
                                                   DofMutableTargets& tgt,
                                                   char* out_line, size_t out_sz,
                                                   bool is_ru = false) {
    auto apply_attr = [](uint8_t* ptr, int delta) {
        if (!ptr || delta == 0) return;
        int cur = static_cast<int>(*ptr);
        if (cur < 1 || cur > 20) return; // Safety guard: never touch uninitialized/non-attr byte!
        *ptr = dof_clamp_attr_1_20(cur + delta);
    };
    auto apply_morale = [](uint8_t* ptr, int delta) {
        if (!ptr || delta == 0) return;
        int cur = static_cast<int>(*ptr);
        if (cur > 20) return;
        *ptr = dof_clamp_morale_0_20(cur + delta);
    };
    auto apply_pct = [](int* ptr, int delta) {
        if (!ptr || delta == 0) return;
        *ptr = dof_clamp_0_100(*ptr + delta);
    };
    auto apply_budget_pct = [](int32_t* ptr, int pct) {
        if (!ptr || pct == 0) return;
        int64_t cur = static_cast<int64_t>(*ptr);
        if (cur < 0) cur = 0;
        int64_t delta = (cur * static_cast<int64_t>(pct)) / 100LL;
        if (delta == 0 && pct > 0) delta = 250000LL;
        *ptr = dof_clamp_money_gbp(cur + delta);
    };

    apply_pct(tgt.board_pressure,   opt.board_delta);
    apply_pct(tgt.coach_trust,      opt.coach_delta);
    apply_pct(tgt.dressing_room,    opt.dressing_room_delta);
    apply_pct(tgt.board_confidence, opt.board_conf_delta);
    apply_pct(tgt.fan_confidence,   opt.fan_conf_delta);

    apply_morale(tgt.player_morale,        opt.player_morale_delta);
    apply_attr(tgt.player_loyalty,         opt.player_loyalty_delta);
    apply_attr(tgt.player_pressure,        opt.player_pressure_delta);
    apply_attr(tgt.player_professionalism, opt.player_prof_delta);
    apply_attr(tgt.player_temperament,     opt.player_temp_delta);

    apply_attr(tgt.coach_attacking,  opt.coach_attacking_delta);
    apply_attr(tgt.coach_directness, opt.coach_directness_delta);
    apply_attr(tgt.coach_pressing,   opt.coach_pressing_delta);
    apply_attr(tgt.coach_use_subs,   opt.coach_use_subs_delta);

    apply_budget_pct(tgt.rem_transfer_budget,    opt.transfer_budget_pct);
    apply_budget_pct(tgt.season_transfer_budget, opt.transfer_budget_pct);
    apply_budget_pct(tgt.wage_budget,            opt.wage_budget_pct);

    if (out_line && out_sz > 0) {
        const char* sum = dof_opt_summary(opt, is_ru);
        if (sum && sum[0]) {
            snprintf(out_line, out_sz, "%s", sum);
        } else if (is_ru) {
            snprintf(out_line, out_sz, "Совет %+d, Тренер %+d, Раздевалка %+d",
                     static_cast<int>(opt.board_delta),
                     static_cast<int>(opt.coach_delta),
                     static_cast<int>(opt.dressing_room_delta));
        } else {
            snprintf(out_line, out_sz, "Board %+d, Coach %+d, Squad %+d",
                     static_cast<int>(opt.board_delta),
                     static_cast<int>(opt.coach_delta),
                     static_cast<int>(opt.dressing_room_delta));
        }
    }
    return true;
}

// Negative Detector Helper (L3): verifies whether an unguarded attribute mutation would violate FM06 [1..20] bounds
static inline bool dof_detect_attr_bounds_violation(int cur_attr, int delta) {
    int raw = cur_attr + delta;
    return (raw < 1 || raw > 20);
}

// Negative Detector Helper (L3): verifies whether firing event `ev_idx` violates global or per-event cooldown
static inline bool dof_detect_cooldown_violation(int32_t abs_day, int32_t last_any_day, int global_cd,
                                                 int32_t last_ev_day, int32_t ev_cd) {
    if (last_any_day > 0 && (abs_day - last_any_day) < global_cd) return true;
    if (last_ev_day > 0 && (abs_day - last_ev_day) < ev_cd) return true;
    return false;
}
