#pragma once
/*
 * dynamic_league_rep.h -- Module 18: Bidirectional Dynamic League Reputation
 * Target: Football Manager 2006 v6.0.2f72973 (< 6.0.3)
 *
 * Smooth, realistic two-way (progress & regress) dynamic league standard (NATION+0xE7)
 * and top-division competition reputation (COMP+0x70) across ALL 6 confederations
 * (UEFA, CONMEBOL, AFC, CAF, CONCACAF, OFC), with hard confederation caps, hysteresis,
 * Tier-1 soft floor, and REGENERATION_MANAGER wonderkid-factory protection.
 *
 * VERIFIED fm.exe 6.0.2f72973 ADDRESSES & OFFSETS:
 *   - 0x00B63AA0 : EUR_SEEDING::update_coefficients(__thiscall, uint8_t init_flag)
 *   - 0x00B65123 : call 0x00B63AA0 inside EUR_SEEDING::init (New Game baseline, flag=1)
 *   - 0x00B6904B : call 0x00B63AA0 inside EUR_SEEDING::annual_update (June 15 rollover, flag=0)
 *   - 0x00B5FC70 : EUR_SEEDING::load(__thiscall, stream*)  [7B: 6A FF 68 B0 04 DF 00]
 *   - 0x00B5FDA0 : EUR_SEEDING::save(__thiscall, stream*)  [7B: 6A FF 68 B0 04 DF 00]
 *   - 0x0077C1CD : REGENERATION_MANAGER factor load        [9B: D9 44 24 24 B9 00 C0 4E 01]
 *   - NATION + 0xB0  : SI_STRING 3-letter nation code
 *   - NATION + 0xC8  : CONTINENT* (UID 1=CAF, 2=AFC, 3=UEFA, 4=CONCACAF, 5=OFC, 6=CONMEBOL)
 *   - NATION + 0xE4  : int8_t state_of_development  (NEVER MODIFIED!)
 *   - NATION + 0xE7  : int8_t league_standard 1..20 (natively saved @ 0x00A4A7F3 / loaded @ 0x00A49F58)
 *   - NATION + 0xE9  : int8_t economic_factor 1..20 (NEVER MODIFIED!)
 *   - NATION + 0x10C : int32_t active_players
 *   - NATION + 0x148 : 5-year UEFA coefficient array (natively saved @ 0x00A4A474)
 *   - COMP   + 0x58  : NATION*
 *   - COMP   + 0x70  : int16_t rep 1..20 (natively saved @ 0x00A8B343 / loaded @ 0x00A8C202)
 *   - COMP   + 0x73  : uint8_t comp_type (0=domestic league)
 *   - COMP   + 0x74  : uint8_t comp_level (1=top domestic division)
 *   - COMP_HISTORY + 0x1C=COMP*, +0x20=i16 year, +0x24=winner TEAM*, +0x28=runner_up, +0x2C=3rd
 *
 * STRICT SAFETY RULES:
 *   - NEVER touches NATION+0xE4 (dev), NATION+0xE9 (econ), Module 17, training, or CLUB_FINANCE.
 *   - ZERO GCC inline-asm / ZERO %P modifier (pure C++ + PIC stub in g_tramp_page).
 *   - When [DynamicLeagueRep] enabled=0 (or env FM2006_NO_DYNLEAGUE=1), zero hooks are
 *     installed and runtime behavior is 100% identical to pre-Module-18 builds.
 */

// Hook sites verified in both fm.exe and fm2006_2024.exe (v6.0.2f72973)
static constexpr uintptr_t VA_DYNREP_EUR_LOAD       = 0x00B5FC70; // 7B: 6A FF 68 B0 04 DF 00
static constexpr uintptr_t VA_DYNREP_EUR_SAVE       = 0x00B5FDA0; // 7B: 6A FF 68 B0 04 DF 00
static constexpr uintptr_t VA_DYNREP_CALL_NG        = 0x00B65123; // 5B: E8 78 E9 FF FF (call 0x00B63AA0)
static constexpr uintptr_t VA_DYNREP_CALL_ANN       = 0x00B6904B; // 5B: E8 50 AA FF FF (call 0x00B63AA0)
static constexpr uintptr_t VA_DYNREP_REGEN_FACT     = 0x0077C1CD; // 9B: D9 44 24 24 B9 00 C0 4E 01
static constexpr uintptr_t VA_DYNREP_REGEN_FACT_RET = 0x0077C1D6;

// Confederation enum matching server_db.dat CONTINENT RID (and UID - 1)
enum DynRepConfed : uint8_t {
    DYNCONF_CAF      = 0, // Continent UID 1 (cap 12)
    DYNCONF_AFC      = 1, // Continent UID 2 (cap 14; also Australia uid=1435)
    DYNCONF_UEFA     = 2, // Continent UID 3 (cap 20; 19 normal, 20 after 2+ yr in Top 2)
    DYNCONF_CONCACAF = 3, // Continent UID 4 (cap 14)
    DYNCONF_OFC      = 4, // Continent UID 5 (cap 6; excludes Australia uid=1435)
    DYNCONF_CONMEBOL = 5, // Continent UID 6 (cap 17)
    DYNCONF_UNKNOWN  = 255
};

static constexpr uint32_t DYNREP_UID_AUSTRALIA = 1435u;
static constexpr uint32_t DYNREP_UID_ENG       = 765u;
static constexpr uint32_t DYNREP_UID_ESP       = 796u;
static constexpr uint32_t DYNREP_UID_GER       = 771u;
static constexpr uint32_t DYNREP_UID_ITA       = 776u;
static constexpr uint32_t DYNREP_UID_FRA       = 769u;

static constexpr float   DYNREP_REGEN_MIN_FACTOR = 4.0f;
static constexpr int     DYNREP_MAX_NATIONS      = 256;
static constexpr int     DYNREP_HIST_WIN         = 5;
static constexpr int     DYNREP_MAX_CUPS         = 16;
static constexpr int     DYNREP_SIDECAR_SLOTS    = 8;
static constexpr uint32_t DYNREP_STATE_MAGIC     = 0x444C5231u; // 'DLR1'
static constexpr uint32_t DYNREP_STATE_VERSION   = 1u;

struct DynLeagueRepConfig {
    bool    enabled;
    int32_t max_step_per_season;  // default 1 (1..3)
    int32_t up_streak_required;   // default 1 (1..5)
    int32_t down_streak_required; // default 2 (1..5)
    int32_t tier1_min_lstd;       // default 13 (0 = free fall, 1..18 = soft floor)
    bool    enable_regen_guard;   // default true
    bool    enable_non_uefa;      // default true
    bool    log_changes;          // default true
};

static DynLeagueRepConfig g_dynrep_cfg = {
    true, 1, 1, 2, 13, true, true, true
};

struct DynRepNationState {
    uint32_t nat_uid;
    uint8_t  confed;
    uint8_t  up_streak;
    uint8_t  down_streak;
    uint8_t  top2_streak;
    uint8_t  score_cnt;
    uint8_t  score_head;
    int8_t   base_lstd;                // Starting league_standard (1..20) at New Game; 0 = unknown
    uint8_t  pad;
    float    scores[DYNREP_HIST_WIN]; // 5-season rolling score buffer for Non-UEFA
};

struct DynRepCupLastYear {
    uint32_t comp_uid;
    int16_t  last_scored_year;
    uint16_t pad;
};

struct DynRepSessionState {
    uint64_t          fingerprint;
    uint16_t          last_uefa_year;
    uint16_t          last_non_uefa_year;
    uint16_t          nation_count;
    uint16_t          cup_count;
    DynRepNationState nations[DYNREP_MAX_NATIONS];
    DynRepCupLastYear cups[DYNREP_MAX_CUPS];
};

static DynRepSessionState g_dynrep_state = {};
static bool               g_dynrep_hooks_ok = false;

using EurLoadSaveFn = bool (__thiscall*)(void* eur_seed, void* stream);
static EurLoadSaveFn g_orig_dynrep_eur_load = nullptr;
static EurLoadSaveFn g_orig_dynrep_eur_save = nullptr;

// ============================================================================
// Pure Unit-Testable Decision Engine
// ============================================================================

static const char* dynrep_confed_name(uint8_t conf) {
    switch (conf) {
        case DYNCONF_CAF:      return "CAF";
        case DYNCONF_AFC:      return "AFC";
        case DYNCONF_UEFA:     return "UEFA";
        case DYNCONF_CONCACAF: return "CONCACAF";
        case DYNCONF_OFC:      return "OFC";
        case DYNCONF_CONMEBOL: return "CONMEBOL";
        default:               return "UNK";
    }
}

static uint8_t dynrep_confed_from_cont_uid(uint32_t cont_uid, uint32_t nat_uid) {
    if (nat_uid == DYNREP_UID_AUSTRALIA) return DYNCONF_AFC; // Australia plays in AFC CL
    switch (cont_uid) {
        case 1u: return DYNCONF_CAF;
        case 2u: return DYNCONF_AFC;
        case 3u: return DYNCONF_UEFA;
        case 4u: return DYNCONF_CONCACAF;
        case 5u: return DYNCONF_OFC;
        case 6u: return DYNCONF_CONMEBOL;
        default: return DYNCONF_UNKNOWN;
    }
}

static int8_t dynrep_confed_cap(uint8_t conf) {
    switch (conf) {
        case DYNCONF_UEFA:     return 20; // Top 1-2 = 19, 20 after 2+ consecutive seasons in Top 2
        case DYNCONF_CONMEBOL: return 17; // Brazil / Argentina ceiling
        case DYNCONF_AFC:      return 14; // Japan / Korea / Saudi ceiling
        case DYNCONF_CONCACAF: return 14; // Mexico / USA ceiling
        case DYNCONF_CAF:      return 12; // Egypt / Morocco / Tunisia / RSA ceiling
        case DYNCONF_OFC:      return 6;  // Oceania hard ceiling (never reaches European mid-tiers)
        default:               return 10;
    }
}

static bool dynrep_is_tier1_starter(uint32_t nat_uid) {
    return (nat_uid == DYNREP_UID_ENG || nat_uid == DYNREP_UID_ESP ||
            nat_uid == DYNREP_UID_GER || nat_uid == DYNREP_UID_ITA ||
            nat_uid == DYNREP_UID_FRA);
}

// UEFA 5-year coefficient rank (1-based) -> target lstd
// Matches exact bracket table:
//   1-2: 19 (20 if 2+ consecutive seasons in Top 2)
//   3-4: 18
//   5  : 17 (within 16-17)
//   6-8: 15 (rank 6) / 14 (rank 7-8)
//   9-12: 13 (rank 9-10) / 12 (rank 11-12)
//   13-18: 11 (rank 13-15) / 10 (rank 16-18)
//   19-25: 9 (rank 19-22) / 8 (rank 23-25)
//   26-35: 7 (rank 26-30) / 6 (rank 31-35)
//   36-45: 5 (rank 36-40) / 4 (rank 41-45)
//   >45  : 3 (rank 46-50) / 2 (rank >50)
static int8_t dynrep_uefa_target_lstd(int rank_1based, uint8_t top2_streak_after_update) {
    if (rank_1based <= 2)  return (top2_streak_after_update >= 2u) ? 20 : 19;
    if (rank_1based <= 4)  return 18;
    if (rank_1based == 5)  return 17;
    if (rank_1based == 6)  return 15;
    if (rank_1based <= 8)  return 14;
    if (rank_1based <= 10) return 13;
    if (rank_1based <= 12) return 12;
    if (rank_1based <= 15) return 11;
    if (rank_1based <= 18) return 10;
    if (rank_1based <= 22) return 9;
    if (rank_1based <= 25) return 8;
    if (rank_1based <= 30) return 7;
    if (rank_1based <= 35) return 6;
    if (rank_1based <= 40) return 5;
    if (rank_1based <= 45) return 4;
    if (rank_1based <= 50) return 3;
    if (rank_1based <= 52) return 2;
    return 1; // Ranks 53-55 (microstates with ~0-2 pts) stay at lstd=1 until climbing into top 52
}

// Non-UEFA 5-season rolling score (top3_club_rep + continental_cup_bonus) -> target lstd,
// strictly clamped to [1, dynrep_confed_cap(conf)].
// Calibrated directly to 2024/25 server_db.dat across all 5 non-UEFA confederations:
//   raw = round((rolling_score - 2200.0) / 420.0) + 1
static int8_t dynrep_non_uefa_target_lstd(uint8_t conf, float rolling_score) {
    int8_t cap = dynrep_confed_cap(conf);
    if (rolling_score <= 2200.0f) return 1;
    double raw = ((static_cast<double>(rolling_score) - 2200.0) / 420.0) + 1.0;
    int32_t t = static_cast<int32_t>(raw + 0.5);
    if (t < 1) t = 1;
    if (t > static_cast<int32_t>(cap)) t = static_cast<int32_t>(cap);
    return static_cast<int8_t>(t);
}

// Continental competition bonus weights for non-UEFA club competitions
// Returns {tier, confed} via tier (1=primary, 2=secondary, 3=tertiary/supercup, 0=none)
static int dynrep_cont_cup_tier(uint32_t comp_uid) {
    switch (comp_uid) {
        // Primary continental club tournaments
        case 102415u:  // Copa Libertadores (CONMEBOL)
        case 127286u:  // AFC Champions League (AFC)
        case 127299u:  // CAF Champions League (CAF)
        case 1301417u: // CONCACAF Champions Cup (CONCACAF)
        case 145510u:  // N.A. Champions League (CONCACAF)
        case 127285u:  // OFC Champions League (OFC)
            return 1;
        // Secondary continental club tournaments
        case 317567u:  // Copa Sudamericana (CONMEBOL)
        case 102417u:  // South American Confederation Cup (CONMEBOL)
        case 1001959u: // AFC Cup / Asian Confederation Cup (AFC)
        case 131244u:  // CAF Confederation / African Cup (CAF)
            return 2;
        // Tertiary / continental supercups
        case 1001960u: // AFC President's Cup (AFC)
        case 102418u:  // Recopa Sudamericana (CONMEBOL)
        case 131273u:  // CAF Super Cup (CAF)
        case 127287u:  // Asian Super Cup (AFC)
            return 3;
        default:
            return 0;
    }
}

static float dynrep_cont_cup_points(int tier, int place_1based) {
    if (tier == 1) {
        if (place_1based == 1) return 1200.0f;
        if (place_1based == 2) return 700.0f;
        if (place_1based == 3) return 350.0f;
    } else if (tier == 2) {
        if (place_1based == 1) return 600.0f;
        if (place_1based == 2) return 350.0f;
        if (place_1based == 3) return 150.0f;
    } else if (tier == 3) {
        if (place_1based == 1) return 200.0f;
    }
    return 0.0f;
}

static float dynrep_push_rolling_score(DynRepNationState* st, float season_score) {
    if (!st) return season_score;
    if (st->score_cnt < DYNREP_HIST_WIN) {
        st->scores[st->score_cnt++] = season_score;
        st->score_head = static_cast<uint8_t>(st->score_cnt % DYNREP_HIST_WIN);
    } else {
        st->scores[st->score_head] = season_score;
        st->score_head = static_cast<uint8_t>((st->score_head + 1u) % DYNREP_HIST_WIN);
    }
    double sum = 0.0;
    for (uint8_t i = 0; i < st->score_cnt; ++i) sum += static_cast<double>(st->scores[i]);
    return static_cast<float>(sum / static_cast<double>(st->score_cnt));
}

// Exact float formula of REGENERATION_MANAGER @ 0x0077C144:
//   factor = clamp((active_players / 450.0) * (10.0 / lstd), 1.0, 10.0)
static float dynrep_compute_regen_factor(int32_t active_players, int8_t lstd) {
    if (active_players <= 0) return 1.0f;
    double denom = (lstd > 0) ? static_cast<double>(lstd) : 2.0;
    double f = (static_cast<double>(active_players) / 450.0) * (10.0 / denom);
    if (f < 1.0) f = 1.0;
    if (f > 10.0) f = 10.0;
    return static_cast<float>(f);
}

// Regen Wonderkid-Factory Guard:
//   Activates ONLY when current raw_lstd has genuinely grown above the nation's starting
//   baseline_lstd (baseline_lstd > 0 && raw_lstd > baseline_lstd).
//   At starting lstd (or after regressing back to/below baseline), leaves orig_factor untouched
//   so inactive mid/top nations (FRA, UKR, SCO, CZE, COL, etc.) are never throttled at baseline.
//   When raw_lstd > baseline_lstd AND raw_f < 4.0, clamps effective_lstd to floor(active_players / 180)
//   (min 1) and guarantees factor >= 4.0. Automatically lifts when active_players grows or lstd drops back!
static bool dynrep_eval_regen_guard(int8_t raw_lstd, int8_t baseline_lstd,
                                    int32_t active_players, float orig_factor,
                                    int8_t* out_eff_lstd, float* out_factor) {
    int8_t safe_lstd = raw_lstd;
    if (safe_lstd < 1) safe_lstd = 1;
    if (safe_lstd > 20) safe_lstd = 20;

    if (baseline_lstd <= 0 || safe_lstd <= baseline_lstd) {
        if (out_eff_lstd) *out_eff_lstd = safe_lstd;
        if (out_factor)   *out_factor   = orig_factor;
        return false; // never throttle at or below starting lstd
    }

    float raw_f = dynrep_compute_regen_factor(active_players, safe_lstd);
    if (raw_f >= DYNREP_REGEN_MIN_FACTOR) {
        if (out_eff_lstd) *out_eff_lstd = safe_lstd;
        if (out_factor) {
            // Also fix fm.exe's integer truncation (active_players / 450) if it falsely pushed orig_factor < 4.0
            *out_factor = (orig_factor < DYNREP_REGEN_MIN_FACTOR) ? raw_f : orig_factor;
        }
        return false; // unguarded / automatically released!
    }

    int32_t max_eff = (active_players > 0) ? (active_players / 180) : 1;
    if (max_eff < 1) max_eff = 1;
    if (max_eff > static_cast<int32_t>(safe_lstd)) max_eff = static_cast<int32_t>(safe_lstd);
    int8_t eff_lstd = static_cast<int8_t>(max_eff);

    float guarded_f = dynrep_compute_regen_factor(active_players, eff_lstd);
    if (guarded_f < DYNREP_REGEN_MIN_FACTOR) guarded_f = DYNREP_REGEN_MIN_FACTOR;

    if (out_eff_lstd) *out_eff_lstd = eff_lstd;
    if (out_factor) *out_factor = guarded_f;
    return true;
}

struct DynRepStepResult {
    int8_t  old_lstd;
    int8_t  new_lstd;
    int16_t old_comp_rep;
    int16_t new_comp_rep;
    int8_t  target_lstd;
    int8_t  cap_lstd;
    uint8_t applied_streak;
    int8_t  direction; // +1 = UP, -1 = DOWN, 0 = UNCHANGED
};

// Pure single-nation seasonal step function (shared by live engine & offline unit tests/simulations)
static DynRepStepResult dynrep_evaluate_season_step(
    uint32_t nat_uid, uint8_t conf, int8_t cur_lstd, int16_t cur_comp_rep,
    bool is_uefa, int uefa_rank_1based, float non_uefa_rolling_score,
    DynRepNationState* st, const DynLeagueRepConfig& cfg) {

    DynRepStepResult res = {};
    res.old_lstd     = cur_lstd;
    res.new_lstd     = cur_lstd;
    res.old_comp_rep = cur_comp_rep;
    res.new_comp_rep = cur_comp_rep;
    res.cap_lstd     = dynrep_confed_cap(conf);

    if (!cfg.enabled || !st) return res;
    if (!is_uefa && !cfg.enable_non_uefa) return res;

    int8_t target = cur_lstd;
    if (is_uefa) {
        if (uefa_rank_1based <= 2) {
            // Preserve starting lstd=20 nations (e.g. ENG) staying in Top 2 on Season 1
            if (cur_lstd >= 20 && st->top2_streak == 0u) st->top2_streak = 1u;
            if (st->top2_streak < 250u) ++st->top2_streak;
        } else {
            st->top2_streak = 0u;
        }
        target = dynrep_uefa_target_lstd(uefa_rank_1based, st->top2_streak);
    } else {
        target = dynrep_non_uefa_target_lstd(conf, non_uefa_rolling_score);
    }

    // Enforce hard confederation ceiling and floor (including optional Tier-1 soft floor)
    int8_t floor_lstd = 1;
    if (cfg.tier1_min_lstd > 0 && dynrep_is_tier1_starter(nat_uid)) {
        int32_t fl = cfg.tier1_min_lstd;
        if (fl > 20) fl = 20;
        floor_lstd = static_cast<int8_t>(fl);
    }
    if (target > res.cap_lstd) target = res.cap_lstd;
    if (target < floor_lstd)   target = floor_lstd;
    res.target_lstd = target;

    int32_t max_step = cfg.max_step_per_season;
    if (max_step < 1) max_step = 1;
    if (max_step > 3) max_step = 3;
    int32_t up_req   = (cfg.up_streak_required   >= 1) ? cfg.up_streak_required   : 1;
    int32_t down_req = (cfg.down_streak_required >= 1) ? cfg.down_streak_required : 1;

    int8_t delta = 0;
    if (target > cur_lstd) {
        st->down_streak = 0u;
        if (st->up_streak < 250u) ++st->up_streak;
        if (static_cast<int32_t>(st->up_streak) >= up_req) {
            int32_t diff = static_cast<int32_t>(target) - static_cast<int32_t>(cur_lstd);
            if (diff > max_step) diff = max_step;
            int32_t next_l = static_cast<int32_t>(cur_lstd) + diff;
            if (next_l > static_cast<int32_t>(res.cap_lstd)) next_l = static_cast<int32_t>(res.cap_lstd);
            delta = static_cast<int8_t>(next_l - static_cast<int32_t>(cur_lstd));
            res.applied_streak = st->up_streak;
        }
    } else if (target < cur_lstd) {
        st->up_streak = 0u;
        if (st->down_streak < 250u) ++st->down_streak;
        if (static_cast<int32_t>(st->down_streak) >= down_req) {
            int32_t diff = static_cast<int32_t>(cur_lstd) - static_cast<int32_t>(target);
            if (diff > max_step) diff = max_step;
            int32_t next_l = static_cast<int32_t>(cur_lstd) - diff;
            if (next_l < static_cast<int32_t>(floor_lstd)) next_l = static_cast<int32_t>(floor_lstd);
            delta = static_cast<int8_t>(next_l - static_cast<int32_t>(cur_lstd));
            res.applied_streak = st->down_streak;
        }
    } else {
        st->up_streak   = 0u;
        st->down_streak = 0u;
    }

    if (delta != 0) {
        res.new_lstd  = static_cast<int8_t>(cur_lstd + delta);
        res.direction = (delta > 0) ? 1 : -1;
        if (cur_comp_rep >= 0) {
            int32_t base_cr = (cur_comp_rep == 0 && delta > 0) ? 1 : static_cast<int32_t>(cur_comp_rep);
            int32_t next_cr = base_cr + static_cast<int32_t>(delta);
            if (next_cr < 1) next_cr = 1;
            if (next_cr > static_cast<int32_t>(res.cap_lstd)) next_cr = static_cast<int32_t>(res.cap_lstd);
            if (next_cr > 20) next_cr = 20;
            res.new_comp_rep = static_cast<int16_t>(next_cr);
        }
    }
    return res;
}

// ============================================================================
// Session State Management, Sidecar Persistence & Logging
// ============================================================================

static DynRepNationState* dynrep_get_or_add_nation(uint32_t nat_uid, uint8_t conf) {
    for (uint16_t i = 0; i < g_dynrep_state.nation_count; ++i) {
        if (g_dynrep_state.nations[i].nat_uid == nat_uid) {
            g_dynrep_state.nations[i].confed = conf;
            return &g_dynrep_state.nations[i];
        }
    }
    if (g_dynrep_state.nation_count >= DYNREP_MAX_NATIONS) return nullptr;
    DynRepNationState* st = &g_dynrep_state.nations[g_dynrep_state.nation_count++];
    memset(st, 0, sizeof(*st));
    st->nat_uid = nat_uid;
    st->confed  = conf;
    return st;
}

static int8_t dynrep_lookup_base_lstd(uint32_t nat_uid) {
    for (uint16_t i = 0; i < g_dynrep_state.nation_count; ++i) {
        if (g_dynrep_state.nations[i].nat_uid == nat_uid) {
            return g_dynrep_state.nations[i].base_lstd;
        }
    }
    return 0;
}

static uint8_t dynrep_get_nation_confed_ram(void* nat, uint32_t nat_uid);

static void dynrep_capture_all_base_lstds(bool overwrite_existing) {
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(nat_db->arr) || !is_plausible_ptr(nat_db->arr->data)) {
        return;
    }
    int32_t ncnt = nat_db->arr->count;
    for (int32_t i = 0; i < ncnt && i < 512; ++i) {
        void* nat = nat_db->arr->data[i];
        if (!is_plausible_ptr(nat)) continue;
        int32_t nuid_s = safe_get_uid(nat);
        if (nuid_s <= 0) continue;
        uint32_t nuid = static_cast<uint32_t>(nuid_s);
        int8_t cur_lstd = *reinterpret_cast<const int8_t*>(reinterpret_cast<const uint8_t*>(nat) + 0xE7);
        if (cur_lstd < 1 || cur_lstd > 20) continue;
        uint8_t conf = dynrep_get_nation_confed_ram(nat, nuid);
        if (conf == DYNCONF_UNKNOWN) continue;
        DynRepNationState* st = dynrep_get_or_add_nation(nuid, conf);
        if (st && (overwrite_existing || st->base_lstd <= 0)) {
            st->base_lstd = cur_lstd;
        }
    }
}

static bool dynrep_cup_year_already_scored(uint32_t comp_uid, int16_t hist_year) {
    for (uint16_t i = 0; i < g_dynrep_state.cup_count; ++i) {
        if (g_dynrep_state.cups[i].comp_uid == comp_uid) {
            return hist_year <= g_dynrep_state.cups[i].last_scored_year;
        }
    }
    return false;
}

static void dynrep_mark_cup_year_scored(uint32_t comp_uid, int16_t hist_year) {
    for (uint16_t i = 0; i < g_dynrep_state.cup_count; ++i) {
        if (g_dynrep_state.cups[i].comp_uid == comp_uid) {
            if (hist_year > g_dynrep_state.cups[i].last_scored_year) {
                g_dynrep_state.cups[i].last_scored_year = hist_year;
            }
            return;
        }
    }
    if (g_dynrep_state.cup_count < DYNREP_MAX_CUPS) {
        g_dynrep_state.cups[g_dynrep_state.cup_count].comp_uid         = comp_uid;
        g_dynrep_state.cups[g_dynrep_state.cup_count].last_scored_year = hist_year;
        ++g_dynrep_state.cup_count;
    }
}

static void dynrep_build_game_path(const char* filename, char* out, size_t cap) {
    if (g_exe_dir[0]) {
        snprintf(out, cap, "%s\\%s", g_exe_dir, filename);
        return;
    }
    char mod[MAX_PATH] = {};
    DWORD n = GetModuleFileNameA(nullptr, mod, MAX_PATH);
    if (n > 0 && n < MAX_PATH - 48) {
        char* slash = strrchr(mod, '\\');
        if (slash) {
            *(slash + 1) = '\0';
            snprintf(out, cap, "%s%s", mod, filename);
            return;
        }
    }
    snprintf(out, cap, "%s", filename);
}

static void dynrep_append_log_line(const char* line) {
    if (!g_dynrep_cfg.log_changes || !line) return;
    char path[MAX_PATH] = {};
    dynrep_build_game_path("dynamic_league_rep.log", path, sizeof(path));
    FILE* f = fopen(path, "ab");
    if (!f) return;
    fputs(line, f);
    fputs("\r\n", f);
    fclose(f);
}

#pragma pack(push, 1)
struct DynRepSidecarFile {
    uint32_t           magic;
    uint32_t           version;
    uint32_t           slot_count;
    uint32_t           mru_slot;
    DynRepSessionState slots[DYNREP_SIDECAR_SLOTS];
};
#pragma pack(pop)

// Computes a deterministic 64-bit career fingerprint from EUR_SEEDING nation coeffs + year
static uint64_t dynrep_compute_career_fingerprint(void* eur_seed) {
    uint64_t h = 0xCBF29CE484222325ULL;
    auto mix = [&](uint64_t v) {
        h ^= v;
        h *= 0x100000001B3ULL;
    };
    if (is_plausible_ptr(eur_seed)) {
        const uint8_t* base = reinterpret_cast<const uint8_t*>(eur_seed);
        void* const* data   = *reinterpret_cast<void* const* const*>(base + 0x4C);
        int16_t      cnt    = *reinterpret_cast<const int16_t*>(base + 0x50);
        if (is_plausible_ptr(data) && cnt > 0 && cnt <= 128) {
            for (int16_t i = 0; i < cnt; ++i) {
                const uint8_t* ent = reinterpret_cast<const uint8_t*>(data[i]);
                if (!is_plausible_ptr(ent)) continue;
                void* nat = *reinterpret_cast<void* const*>(ent + 0x00);
                int32_t uid = is_plausible_ptr(nat) ? safe_get_uid(nat) : 0;
                if (uid == 765 || uid == 796 || uid == 771 || uid == 776 || uid == 769 || uid == 800) {
                    float tot = *reinterpret_cast<const float*>(ent + 0x10);
                    int32_t milli = static_cast<int32_t>(tot * 100.0f + 0.5f);
                    mix(static_cast<uint64_t>(static_cast<uint32_t>(uid)) << 32 |
                        static_cast<uint64_t>(static_cast<uint32_t>(milli)));
                }
            }
        }
    }
    uint16_t yr = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    mix(static_cast<uint64_t>(yr));
    return h;
}

static void dynrep_save_sidecar(uint64_t fp) {
    if (!g_dynrep_cfg.enabled || !g_in_fm2006_host) return;
    g_dynrep_state.fingerprint = fp;

    char path[MAX_PATH] = {};
    char tmp[MAX_PATH]  = {};
    dynrep_build_game_path("dynamic_league_rep_state.dat", path, sizeof(path));
    dynrep_build_game_path("dynamic_league_rep_state.tmp", tmp, sizeof(tmp));

    DynRepSidecarFile* sf = reinterpret_cast<DynRepSidecarFile*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DynRepSidecarFile)));
    if (!sf) return;

    FILE* rf = fopen(path, "rb");
    if (rf) {
        size_t got = fread(sf, 1, sizeof(DynRepSidecarFile), rf);
        fclose(rf);
        if (got != sizeof(DynRepSidecarFile) || sf->magic != DYNREP_STATE_MAGIC || sf->version != DYNREP_STATE_VERSION) {
            memset(sf, 0, sizeof(DynRepSidecarFile));
        }
    }

    sf->magic   = DYNREP_STATE_MAGIC;
    sf->version = DYNREP_STATE_VERSION;
    if (sf->slot_count > DYNREP_SIDECAR_SLOTS) sf->slot_count = DYNREP_SIDECAR_SLOTS;

    uint32_t target_slot = DYNREP_SIDECAR_SLOTS;
    for (uint32_t i = 0; i < sf->slot_count; ++i) {
        if (sf->slots[i].fingerprint == fp) {
            target_slot = i;
            break;
        }
    }
    if (target_slot == DYNREP_SIDECAR_SLOTS) {
        if (sf->slot_count < DYNREP_SIDECAR_SLOTS) {
            target_slot = sf->slot_count++;
        } else {
            target_slot = (sf->mru_slot + 1u) % DYNREP_SIDECAR_SLOTS;
        }
    }
    sf->slots[target_slot] = g_dynrep_state;
    sf->mru_slot = target_slot;

    FILE* wf = fopen(tmp, "wb");
    if (wf) {
        bool ok = (fwrite(sf, 1, sizeof(DynRepSidecarFile), wf) == sizeof(DynRepSidecarFile));
        fclose(wf);
        if (ok) {
            MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
        } else {
            DeleteFileA(tmp);
        }
    }
    HeapFree(GetProcessHeap(), 0, sf);
}

static bool dynrep_load_sidecar(uint64_t fp) {
    char path[MAX_PATH] = {};
    dynrep_build_game_path("dynamic_league_rep_state.dat", path, sizeof(path));
    FILE* rf = fopen(path, "rb");
    if (!rf) return false;

    DynRepSidecarFile* sf = reinterpret_cast<DynRepSidecarFile*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(DynRepSidecarFile)));
    if (!sf) { fclose(rf); return false; }

    size_t got = fread(sf, 1, sizeof(DynRepSidecarFile), rf);
    fclose(rf);

    bool found = false;
    if (got == sizeof(DynRepSidecarFile) && sf->magic == DYNREP_STATE_MAGIC && sf->version == DYNREP_STATE_VERSION) {
        uint32_t n = (sf->slot_count <= DYNREP_SIDECAR_SLOTS) ? sf->slot_count : DYNREP_SIDECAR_SLOTS;
        for (uint32_t i = 0; i < n; ++i) {
            if (sf->slots[i].fingerprint == fp) {
                g_dynrep_state = sf->slots[i];
                if (g_dynrep_state.nation_count > DYNREP_MAX_NATIONS) g_dynrep_state.nation_count = DYNREP_MAX_NATIONS;
                if (g_dynrep_state.cup_count > DYNREP_MAX_CUPS) g_dynrep_state.cup_count = DYNREP_MAX_CUPS;
                found = true;
                break;
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, sf);
    return found;
}

// ============================================================================
// Live FM 2006 RAM Helpers (VEH-Guarded)
// ============================================================================

static void dynrep_get_nation_code(void* nat, uint32_t nat_uid, char* out, size_t cap) {
    const char* custom = lookup_custom_3let_code(nat_uid);
    if (custom && custom[0]) {
        snprintf(out, cap, "%s", custom);
        return;
    }
    char buf[16] = {};
    if (is_plausible_ptr(nat)) {
        extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(nat) + 0xB0, buf, sizeof(buf));
    }
    if (buf[0] != '\0') {
        snprintf(out, cap, "%.3s", buf);
    } else {
        snprintf(out, cap, "N%u", static_cast<unsigned>(nat_uid));
    }
}

static uint8_t dynrep_get_nation_confed_ram(void* nat, uint32_t nat_uid) {
    if (nat_uid == DYNREP_UID_AUSTRALIA) return DYNCONF_AFC;
    const WorldLeagueEntry* wl = find_wl_by_nat(nat_uid);
    if (wl && wl->cont_rid <= 5u) return wl->cont_rid;
    if (is_plausible_ptr(nat)) {
        void* cont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xC8);
        if (is_plausible_ptr(cont)) {
            int32_t cuid = safe_get_uid(cont);
            if (cuid >= 1 && cuid <= 6) {
                return dynrep_confed_from_cont_uid(static_cast<uint32_t>(cuid), nat_uid);
            }
        }
    }
    return DYNCONF_UNKNOWN;
}

static void* dynrep_find_top_domestic_comp(void* nat, uint32_t nat_uid) {
    const WorldLeagueEntry* wl = find_wl_by_nat(nat_uid);
    if (wl && wl->d1_uid != 0u) {
        void* c = find_comp_by_uid(wl->d1_uid);
        if (is_plausible_ptr(c)) return c;
    }
    // Fallback: scan COMP_DB for highest-rep level-1 domestic league of this nation
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(comp_db) || !is_plausible_ptr(comp_db->arr)) return nullptr;
    StepArray* arr = comp_db->arr;
    if (!is_plausible_ptr(arr->data) || arr->count <= 0 || arr->count > 50000) return nullptr;
    void* best = nullptr;
    int16_t best_rep = -1;
    for (int32_t i = 0; i < arr->count; ++i) {
        void* c = arr->data[i];
        if (!is_plausible_ptr(c)) continue;
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(c);
        if (*reinterpret_cast<void* const*>(cb + 0x58) != nat) continue;
        if (cb[0x73] != 0u) continue; // domestic league type
        if (fm_read_comp_div_level_0based(c) != 0u) continue; // top division level (active COMP_ACTIVE +0xB8 / inactive COMP +0x74)
        int16_t rep = *reinterpret_cast<const int16_t*>(cb + 0x70);
        if (!best || rep > best_rep) {
            best = c;
            best_rep = rep;
        }
    }
    return best;
}

struct Top3Bucket {
    uint32_t nat_uid;
    int16_t  top[3];
    uint8_t  cnt;
    float    cup_bonus;
};

static int dynrep_find_or_add_bucket(Top3Bucket* arr, int* count, int max_n, uint32_t nat_uid) {
    for (int i = 0; i < *count; ++i) {
        if (arr[i].nat_uid == nat_uid) return i;
    }
    if (*count >= max_n) return -1;
    int idx = (*count)++;
    memset(&arr[idx], 0, sizeof(Top3Bucket));
    arr[idx].nat_uid = nat_uid;
    return idx;
}

static void dynrep_insert_top3(Top3Bucket* b, int16_t rep) {
    if (rep <= 0 || rep > 10000) return;
    if (b->cnt < 3u) {
        b->top[b->cnt++] = rep;
        // sort descending
        for (int i = b->cnt - 1; i > 0; --i) {
            if (b->top[i] > b->top[i - 1]) {
                int16_t t = b->top[i]; b->top[i] = b->top[i - 1]; b->top[i - 1] = t;
            }
        }
    } else if (rep > b->top[2]) {
        b->top[2] = rep;
        if (b->top[2] > b->top[1]) { int16_t t = b->top[1]; b->top[1] = b->top[2]; b->top[2] = t; }
        if (b->top[1] > b->top[0]) { int16_t t = b->top[0]; b->top[0] = b->top[1]; b->top[1] = t; }
    }
}

static void dynrep_collect_top3_club_reps(Top3Bucket* buckets, int* bcnt, int max_b) {
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return;
    StepArray* arr = team_db->arr;
    if (!is_plausible_ptr(arr->data) || arr->count <= 0 || arr->count > 500000) return;

    for (int32_t i = 0; i < arr->count; ++i) {
        void* team = get_array_elem(arr, i);
        if (!is_plausible_ptr(team)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
        if (tb[0x40] != 0u) continue;                                   // skip national teams
        if (*reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue; // first teams only
        int16_t rep = *reinterpret_cast<const int16_t*>(tb + 0x6C);
        if (rep < 100 || rep > 10000) continue;

        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
        if (!is_plausible_ptr(nat)) continue;
        int32_t nuid = safe_get_uid(nat);
        if (nuid <= 0) continue;

        // Skip archived [EXT] clubs (verified CLUB FM_STRING offsets +0x20/+0x30 via read_club_best_name)
        char cname[64] = {};
        read_club_best_name(club, cname, sizeof(cname));
        if (cname[0] && is_ext_club_name_utf8(cname)) continue;

        int bi = dynrep_find_or_add_bucket(buckets, bcnt, max_b, static_cast<uint32_t>(nuid));
        if (bi >= 0) dynrep_insert_top3(&buckets[bi], rep);
    }
}

static void dynrep_collect_cont_cup_bonuses(Top3Bucket* buckets, int* bcnt, int max_b,
                                            uint16_t min_yr, uint16_t max_yr, bool mark_scored) {
    DbTable* ch_db = *reinterpret_cast<DbTable**>(VA_COMP_HISTORY_DB_PTR);
    if (!is_plausible_ptr(ch_db) || !is_plausible_ptr(ch_db->arr)) return;
    StepArray* arr = ch_db->arr;
    if (!is_plausible_ptr(arr->data) || arr->count <= 0 || arr->count > 2000000) return;

    struct SeenCupYr { uint32_t cuid; int16_t yr; };
    SeenCupYr newly_scored[32];
    int n_new = 0;

    for (int32_t i = 0; i < arr->count; ++i) {
        void* h = arr->data[i];
        if (!is_plausible_ptr(h)) continue;
        const uint8_t* hb = reinterpret_cast<const uint8_t*>(h);
        int16_t hyr = *reinterpret_cast<const int16_t*>(hb + 0x20);
        if (hyr < static_cast<int16_t>(min_yr) || hyr > static_cast<int16_t>(max_yr)) continue;

        void* comp = *reinterpret_cast<void* const*>(hb + 0x1C);
        if (!is_plausible_ptr(comp)) continue;
        int32_t cuid_s = safe_get_uid(comp);
        if (cuid_s <= 0) continue;
        uint32_t cuid = static_cast<uint32_t>(cuid_s);
        int tier = dynrep_cont_cup_tier(cuid);
        if (tier <= 0) continue;
        if (mark_scored && dynrep_cup_year_already_scored(cuid, hyr)) continue;

        static const size_t kTeamOffs[3] = { 0x24u, 0x28u, 0x2Cu };
        for (int p = 0; p < 3; ++p) {
            float pts = dynrep_cont_cup_points(tier, p + 1);
            if (pts <= 0.0f) continue;
            void* tm = *reinterpret_cast<void* const*>(hb + kTeamOffs[p]);
            if (!is_plausible_ptr(tm)) continue;
            const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
            if (tb[0x40] != 0u) continue;
            void* club = *reinterpret_cast<void* const*>(tb + 0x38);
            if (!is_plausible_ptr(club)) continue;
            void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
            if (!is_plausible_ptr(nat)) continue;
            int32_t nuid = safe_get_uid(nat);
            if (nuid <= 0) continue;
            int bi = dynrep_find_or_add_bucket(buckets, bcnt, max_b, static_cast<uint32_t>(nuid));
            if (bi >= 0) {
                buckets[bi].cup_bonus += pts;
                if (buckets[bi].cup_bonus > 2000.0f) buckets[bi].cup_bonus = 2000.0f;
            }
        }
        if (mark_scored && n_new < 32) {
            newly_scored[n_new].cuid = cuid;
            newly_scored[n_new].yr   = hyr;
            ++n_new;
        }
    }
    if (mark_scored) {
        for (int i = 0; i < n_new; ++i) {
            dynrep_mark_cup_year_scored(newly_scored[i].cuid, newly_scored[i].yr);
        }
    }
}

static void dynrep_seed_non_uefa_baseline(uint16_t cur_year) {
    Top3Bucket* buckets = reinterpret_cast<Top3Bucket*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, DYNREP_MAX_NATIONS * sizeof(Top3Bucket)));
    if (!buckets) return;
    int bcnt = 0;
    dynrep_collect_top3_club_reps(buckets, &bcnt, DYNREP_MAX_NATIONS);

    // Pull up to last 5 historical years of continental cup wins to warm rolling average
    uint16_t min_yr = (cur_year > 5u) ? static_cast<uint16_t>(cur_year - 5u) : 2020u;
    uint16_t max_yr = (cur_year > 0u) ? static_cast<uint16_t>(cur_year - 1u) : cur_year;
    if (max_yr >= min_yr) {
        dynrep_collect_cont_cup_bonuses(buckets, &bcnt, DYNREP_MAX_NATIONS, min_yr, max_yr, true);
    }

    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (is_plausible_ptr(nat_db) && is_plausible_ptr(nat_db->arr) && is_plausible_ptr(nat_db->arr->data)) {
        int32_t ncnt = nat_db->arr->count;
        for (int32_t i = 0; i < ncnt && i < 512; ++i) {
            void* nat = nat_db->arr->data[i];
            if (!is_plausible_ptr(nat)) continue;
            int32_t nuid_s = safe_get_uid(nat);
            if (nuid_s <= 0) continue;
            uint32_t nuid = static_cast<uint32_t>(nuid_s);
            uint8_t conf = dynrep_get_nation_confed_ram(nat, nuid);
            if (conf == DYNCONF_UEFA || conf == DYNCONF_UNKNOWN) continue;

            float base_score = 1500.0f;
            for (int b = 0; b < bcnt; ++b) {
                if (buckets[b].nat_uid == nuid && buckets[b].cnt > 0u) {
                    float avg3 = static_cast<float>(buckets[b].top[0] + buckets[b].top[1] + buckets[b].top[2]) /
                                 static_cast<float>(buckets[b].cnt);
                    // Spread historical 5-yr cup bonus across the 5-yr baseline window
                    base_score = avg3 + (buckets[b].cup_bonus / 5.0f);
                    break;
                }
            }
            DynRepNationState* st = dynrep_get_or_add_nation(nuid, conf);
            if (st && st->score_cnt == 0u) {
                dynrep_push_rolling_score(st, base_score);
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, buckets);
}

struct UefaRankItem {
    void*    nat;
    uint32_t nat_uid;
    float    tot_5yr;
    float    prev_5yr;
};

static int __cdecl cmp_uefa_rank_item(const void* a, const void* b) {
    const auto* x = reinterpret_cast<const UefaRankItem*>(a);
    const auto* y = reinterpret_cast<const UefaRankItem*>(b);
    if (x->tot_5yr > y->tot_5yr) return -1;
    if (x->tot_5yr < y->tot_5yr) return 1;
    if (x->prev_5yr > y->prev_5yr) return -1;
    if (x->prev_5yr < y->prev_5yr) return 1;
    if (x->nat_uid < y->nat_uid) return -1;
    if (x->nat_uid > y->nat_uid) return 1;
    return 0;
}

static void __cdecl dynrep_on_new_game_inner(void* eur_seed) {
    memset(&g_dynrep_state, 0, sizeof(g_dynrep_state));
    uint16_t yr = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    g_dynrep_state.last_uefa_year     = yr;
    g_dynrep_state.last_non_uefa_year = yr;
    dynrep_capture_all_base_lstds(true);
    dynrep_seed_non_uefa_baseline(yr);
    uint64_t fp = dynrep_compute_career_fingerprint(eur_seed);
    g_dynrep_state.fingerprint = fp;
    log_newgame_diag("DynamicLeagueRep: New Game baseline initialized (year=%u nations=%u)",
                     static_cast<unsigned>(yr), static_cast<unsigned>(g_dynrep_state.nation_count));
}

static void __cdecl dynrep_on_annual_rollover_inner(void* eur_seed) {
    if (!g_dynrep_cfg.enabled) return;
    uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    if (year < era_season2_year() || year > 2500u) return;

    int uefa_changed = 0;
    int non_uefa_changed = 0;

    // ------------------------------------------------------------------------
    // Contour 1: UEFA (ranked by live 5-year UEFA coefficients in EUR_SEEDING)
    // ------------------------------------------------------------------------
    if (year > g_dynrep_state.last_uefa_year && is_plausible_ptr(eur_seed)) {
        const uint8_t* base = reinterpret_cast<const uint8_t*>(eur_seed);
        void* const* data   = *reinterpret_cast<void* const* const*>(base + 0x4C);
        int16_t      cnt    = *reinterpret_cast<const int16_t*>(base + 0x50);
        if (is_plausible_ptr(data) && cnt > 0 && cnt <= 128) {
            UefaRankItem items[128];
            int n = 0;
            for (int16_t i = 0; i < cnt && n < 128; ++i) {
                const uint8_t* ent = reinterpret_cast<const uint8_t*>(data[i]);
                if (!is_plausible_ptr(ent)) continue;
                void* nat = *reinterpret_cast<void* const*>(ent + 0x00);
                if (!is_plausible_ptr(nat)) continue;
                int32_t uid_s = safe_get_uid(nat);
                if (uid_s <= 0) continue;
                float tot  = *reinterpret_cast<const float*>(ent + 0x10);
                float prev = *reinterpret_cast<const float*>(ent + 0x1C);
                if (!(tot >= 0.0f && tot <= 500.0f)) tot = 0.0f;
                if (!(prev >= 0.0f && prev <= 500.0f)) prev = 0.0f;
                items[n].nat      = nat;
                items[n].nat_uid  = static_cast<uint32_t>(uid_s);
                items[n].tot_5yr  = tot;
                items[n].prev_5yr = prev;
                ++n;
            }
            if (n > 1) qsort(items, static_cast<size_t>(n), sizeof(UefaRankItem), cmp_uefa_rank_item);

            for (int i = 0; i < n; ++i) {
                int rank = i + 1;
                uint8_t* nb = reinterpret_cast<uint8_t*>(items[i].nat);
                int8_t cur_lstd = *reinterpret_cast<const int8_t*>(nb + 0xE7);
                if (cur_lstd < 1 || cur_lstd > 20) continue;

                void* d1 = dynrep_find_top_domestic_comp(items[i].nat, items[i].nat_uid);
                int16_t cur_cr = is_plausible_ptr(d1)
                    ? *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(d1) + 0x70)
                    : -1;

                DynRepNationState* st = dynrep_get_or_add_nation(items[i].nat_uid, DYNCONF_UEFA);
                if (!st) continue;
                if (st->base_lstd <= 0) st->base_lstd = cur_lstd;

                DynRepStepResult r = dynrep_evaluate_season_step(
                    items[i].nat_uid, DYNCONF_UEFA, cur_lstd, cur_cr,
                    true, rank, 0.0f, st, g_dynrep_cfg);

                if (r.direction != 0) {
                    // Apply strictly to NATION+0xE7 and COMP+0x70 (NEVER +0xE4 or +0xE9!)
                    *reinterpret_cast<int8_t*>(nb + 0xE7) = r.new_lstd;
                    if (is_plausible_ptr(d1) && r.new_comp_rep >= 1) {
                        *reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(d1) + 0x70) = r.new_comp_rep;
                    }
                    ++uefa_changed;

                    int32_t act_pl = *reinterpret_cast<const int32_t*>(nb + 0x10C);
                    int8_t eff_l = r.new_lstd;
                    float eff_f = dynrep_compute_regen_factor(act_pl, r.new_lstd);
                    bool guarded = g_dynrep_cfg.enable_regen_guard &&
                                   dynrep_eval_regen_guard(r.new_lstd, st->base_lstd, act_pl, eff_f, &eff_l, &eff_f);
                    char code[16] = {};
                    dynrep_get_nation_code(items[i].nat, items[i].nat_uid, code, sizeof(code));
                    char line[256] = {};
                    if (guarded) {
                        snprintf(line, sizeof(line),
                            "[%u] UEFA %s [%s] RANK_OR_SCORE=rank:%d(%.2f) streak=%u lstd: %d->%d (cap=%d) comp_rep: %d->%d active_players=%ld factor=%.2f [regen_guard eff_lstd=%d]",
                            static_cast<unsigned>(year), code, r.direction > 0 ? "UP" : "DOWN",
                            rank, static_cast<double>(items[i].tot_5yr), static_cast<unsigned>(r.applied_streak),
                            static_cast<int>(r.old_lstd), static_cast<int>(r.new_lstd), static_cast<int>(r.cap_lstd),
                            static_cast<int>(r.old_comp_rep), static_cast<int>(r.new_comp_rep),
                            static_cast<long>(act_pl), static_cast<double>(eff_f), static_cast<int>(eff_l));
                    } else {
                        snprintf(line, sizeof(line),
                            "[%u] UEFA %s [%s] RANK_OR_SCORE=rank:%d(%.2f) streak=%u lstd: %d->%d (cap=%d) comp_rep: %d->%d active_players=%ld factor=%.2f",
                            static_cast<unsigned>(year), code, r.direction > 0 ? "UP" : "DOWN",
                            rank, static_cast<double>(items[i].tot_5yr), static_cast<unsigned>(r.applied_streak),
                            static_cast<int>(r.old_lstd), static_cast<int>(r.new_lstd), static_cast<int>(r.cap_lstd),
                            static_cast<int>(r.old_comp_rep), static_cast<int>(r.new_comp_rep),
                            static_cast<long>(act_pl), static_cast<double>(eff_f));
                    }
                    dynrep_append_log_line(line);
                }
            }
            g_dynrep_state.last_uefa_year = year;
        }
    }

    // ------------------------------------------------------------------------
    // Contour 2: Non-UEFA (CONMEBOL, AFC, CONCACAF, CAF, OFC)
    //   5-season rolling average of (top3_club_rep + continental_cup_bonus)
    //   with hard confederation caps: CONMEBOL 17, AFC 14, CONCACAF 14, CAF 12, OFC 6
    // ------------------------------------------------------------------------
    if (g_dynrep_cfg.enable_non_uefa && year > g_dynrep_state.last_non_uefa_year) {
        Top3Bucket* buckets = reinterpret_cast<Top3Bucket*>(
            HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, DYNREP_MAX_NATIONS * sizeof(Top3Bucket)));
        if (buckets) {
            int bcnt = 0;
            dynrep_collect_top3_club_reps(buckets, &bcnt, DYNREP_MAX_NATIONS);
            dynrep_collect_cont_cup_bonuses(buckets, &bcnt, DYNREP_MAX_NATIONS,
                                            static_cast<uint16_t>(year - 1u), year, true);

            DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
            if (is_plausible_ptr(nat_db) && is_plausible_ptr(nat_db->arr) && is_plausible_ptr(nat_db->arr->data)) {
                int32_t ncnt = nat_db->arr->count;
                for (int32_t i = 0; i < ncnt && i < 512; ++i) {
                    void* nat = nat_db->arr->data[i];
                    if (!is_plausible_ptr(nat)) continue;
                    int32_t nuid_s = safe_get_uid(nat);
                    if (nuid_s <= 0) continue;
                    uint32_t nuid = static_cast<uint32_t>(nuid_s);
                    uint8_t conf = dynrep_get_nation_confed_ram(nat, nuid);
                    if (conf == DYNCONF_UEFA || conf == DYNCONF_UNKNOWN) continue;

                    uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
                    int8_t cur_lstd = *reinterpret_cast<const int8_t*>(nb + 0xE7);
                    if (cur_lstd < 1 || cur_lstd > 20) continue;

                    float season_score = 0.0f;
                    bool has_clubs = false;
                    for (int b = 0; b < bcnt; ++b) {
                        if (buckets[b].nat_uid == nuid && buckets[b].cnt > 0u) {
                            float avg3 = static_cast<float>(buckets[b].top[0] + buckets[b].top[1] + buckets[b].top[2]) /
                                         static_cast<float>(buckets[b].cnt);
                            season_score = avg3 + buckets[b].cup_bonus;
                            has_clubs = true;
                            break;
                        }
                    }
                    if (!has_clubs) continue;

                    DynRepNationState* st = dynrep_get_or_add_nation(nuid, conf);
                    if (!st) continue;
                    if (st->base_lstd <= 0) st->base_lstd = cur_lstd;
                    float rolling = dynrep_push_rolling_score(st, season_score);

                    void* d1 = dynrep_find_top_domestic_comp(nat, nuid);
                    int16_t cur_cr = is_plausible_ptr(d1)
                        ? *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(d1) + 0x70)
                        : -1;

                    DynRepStepResult r = dynrep_evaluate_season_step(
                        nuid, conf, cur_lstd, cur_cr,
                        false, 0, rolling, st, g_dynrep_cfg);

                    if (r.direction != 0) {
                        *reinterpret_cast<int8_t*>(nb + 0xE7) = r.new_lstd;
                        if (is_plausible_ptr(d1) && r.new_comp_rep >= 1) {
                            *reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(d1) + 0x70) = r.new_comp_rep;
                        }
                        ++non_uefa_changed;

                        int32_t act_pl = *reinterpret_cast<const int32_t*>(nb + 0x10C);
                        int8_t eff_l = r.new_lstd;
                        float eff_f = dynrep_compute_regen_factor(act_pl, r.new_lstd);
                        bool guarded = g_dynrep_cfg.enable_regen_guard &&
                                       dynrep_eval_regen_guard(r.new_lstd, st->base_lstd, act_pl, eff_f, &eff_l, &eff_f);
                        char code[16] = {};
                        dynrep_get_nation_code(nat, nuid, code, sizeof(code));
                        char line[256] = {};
                        if (guarded) {
                            snprintf(line, sizeof(line),
                                "[%u] %s %s [%s] RANK_OR_SCORE=score:%.0f streak=%u lstd: %d->%d (cap=%d) comp_rep: %d->%d active_players=%ld factor=%.2f [regen_guard eff_lstd=%d]",
                                static_cast<unsigned>(year), dynrep_confed_name(conf), code,
                                r.direction > 0 ? "UP" : "DOWN",
                                static_cast<double>(rolling), static_cast<unsigned>(r.applied_streak),
                                static_cast<int>(r.old_lstd), static_cast<int>(r.new_lstd), static_cast<int>(r.cap_lstd),
                                static_cast<int>(r.old_comp_rep), static_cast<int>(r.new_comp_rep),
                                static_cast<long>(act_pl), static_cast<double>(eff_f), static_cast<int>(eff_l));
                        } else {
                            snprintf(line, sizeof(line),
                                "[%u] %s %s [%s] RANK_OR_SCORE=score:%.0f streak=%u lstd: %d->%d (cap=%d) comp_rep: %d->%d active_players=%ld factor=%.2f",
                                static_cast<unsigned>(year), dynrep_confed_name(conf), code,
                                r.direction > 0 ? "UP" : "DOWN",
                                static_cast<double>(rolling), static_cast<unsigned>(r.applied_streak),
                                static_cast<int>(r.old_lstd), static_cast<int>(r.new_lstd), static_cast<int>(r.cap_lstd),
                                static_cast<int>(r.old_comp_rep), static_cast<int>(r.new_comp_rep),
                                static_cast<long>(act_pl), static_cast<double>(eff_f));
                        }
                        dynrep_append_log_line(line);
                    }
                }
            }
            HeapFree(GetProcessHeap(), 0, buckets);
            g_dynrep_state.last_non_uefa_year = year;
        }
    }

    uint64_t fp = dynrep_compute_career_fingerprint(eur_seed);
    dynrep_save_sidecar(fp);
    log_newgame_diag("DynamicLeagueRep rollover year=%u: uefa_changed=%d non_uefa_changed=%d",
                     static_cast<unsigned>(year), uefa_changed, non_uefa_changed);
}

static void __cdecl dynrep_on_eur_load_inner(void* eur_seed) {
    uint16_t yr  = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    uint16_t doy = *reinterpret_cast<const uint16_t*>(VA_GAME_DAY_OF_YEAR_U16);
    uint64_t fp  = dynrep_compute_career_fingerprint(eur_seed);
    if (dynrep_load_sidecar(fp)) {
        dynrep_capture_all_base_lstds(false);
        log_newgame_diag("DynamicLeagueRep: restored streak/5yr state from sidecar (year=%u fp=%016llX nations=%u)",
                         static_cast<unsigned>(yr), static_cast<unsigned long long>(fp),
                         static_cast<unsigned>(g_dynrep_state.nation_count));
        return;
    }
    // Sidecar not found (e.g. save moved or first load with Module 18 enabled):
    // Note: NATION+0xE7 and COMP+0x70 are already restored natively from the .fm file!
    // Deterministically reconstruct 5-yr Non-UEFA rolling score buffer from live RAM + COMP_HISTORY_DB.
    memset(&g_dynrep_state, 0, sizeof(g_dynrep_state));
    uint16_t done_yr = (doy >= 165u) ? yr : (yr > 0u ? static_cast<uint16_t>(yr - 1u) : yr);
    g_dynrep_state.last_uefa_year     = done_yr;
    g_dynrep_state.last_non_uefa_year = done_yr;
    g_dynrep_state.fingerprint        = fp;
    dynrep_capture_all_base_lstds(true);
    dynrep_seed_non_uefa_baseline(yr);
    log_newgame_diag("DynamicLeagueRep: reconstructed 5yr state on save load (year=%u doy=%u done_yr=%u nations=%u)",
                     static_cast<unsigned>(yr), static_cast<unsigned>(doy),
                     static_cast<unsigned>(done_yr), static_cast<unsigned>(g_dynrep_state.nation_count));
}

static void __cdecl dynrep_on_eur_save_inner(void* eur_seed) {
    uint64_t fp = dynrep_compute_career_fingerprint(eur_seed);
    dynrep_save_sidecar(fp);
    // Also trigger annual season_audit flush for uncompressed .fm saves (when Compress Save Games is OFF)
    maybe_flush_annual_season_audit_on_save();
}

// ============================================================================
// Detours & REGENERATION_MANAGER Guard Callback
// ============================================================================

// Binary-verified FM 2006 6.0.2f72973 layout:
//   - EUR_SEEDING + 0x48 : ARRAY<EUR_COEFF_ENTRY*, int16_t> (count at +0x50, vt[+0x28] = operator[])
//   - EUR_COEFF_ENTRY+0x00 : NATION*
//   - NATION + 0x148     : ARRAY<float, uint8_t> (vtable 0x010F1544, data at +0x04, count at +0x08,
//                          vt[+0x00] = 0x00A4BAB0 add(float), vt[+0x28] = 0x00A4BD90 operator[])
//   - EUR_SEEDING::update_coefficients (0x00B63B50..0x00B63B74) unconditionally indexes [0..4] (5 slots);
//     any UEFA nation whose DB/runtime coeff array has count < 5 (e.g. newly activated GIB/KOS/MNE) triggers
//     5x "Warning: array access out of bounds" at 0x00B63B66 -> 0x00A4BDB3 on init & annual rollover!
static constexpr uintptr_t VA_DYNREP_FLOAT_ARR_VTBL = 0x010F1544u;
static constexpr uint8_t   DYNREP_MIN_COEFF_SLOTS   = 6u;

static inline int dynrep_pad_coeff_array_pure(uint8_t* arr_bytes,
                                              uint8_t  min_slots,
                                              bool (*push_zero_fn)(void*)) {
    if (!arr_bytes || !push_zero_fn || min_slots == 0u || min_slots > 16u) return 0;
    int added = 0;
    for (int guard = 0; guard < 16; ++guard) {
        uint8_t cnt = arr_bytes[8];
        if (cnt >= min_slots) break;
        if (!push_zero_fn(arr_bytes)) break;
        if (arr_bytes[8] <= cnt) break; // safety against non-advancing mock/callback
        ++added;
    }
    return added;
}

static bool dynrep_native_float_arr_push_zero(void* arr) {
    if (!is_plausible_ptr(arr)) return false;
    void** vt = *reinterpret_cast<void***>(arr);
    if (!is_plausible_ptr(vt)) return false;
    uintptr_t fn_add = reinterpret_cast<uintptr_t>(vt[0]);
    if (fn_add < 0x00401000u || fn_add > 0x01000000u) return false;
    using ArrFloatAddFn = uint8_t (__thiscall*)(void*, float);
    reinterpret_cast<ArrFloatAddFn>(fn_add)(arr, 0.0f);
    return true;
}

static int dynrep_ensure_nation_coeff_array_min6_live(void* nat) {
    if (!is_plausible_ptr(nat)) return 0;
    uint8_t* arr = reinterpret_cast<uint8_t*>(nat) + 0x148u;
    void** vt = *reinterpret_cast<void***>(arr);
    if (!is_plausible_ptr(vt)) return 0;
    uintptr_t fn_add = reinterpret_cast<uintptr_t>(vt[0]);
    if (fn_add < 0x00401000u || fn_add > 0x01000000u) return 0;
    if (arr[8] >= DYNREP_MIN_COEFF_SLOTS) return 0;
    return dynrep_pad_coeff_array_pure(arr, DYNREP_MIN_COEFF_SLOTS, &dynrep_native_float_arr_push_zero);
}

static void __cdecl dynrep_pad_eur_seeding_coeff_arrays_inner(void* eur_seed) {
    if (!is_plausible_ptr(eur_seed)) return;
    uint8_t* eb = reinterpret_cast<uint8_t*>(eur_seed);
    int16_t cnt = *reinterpret_cast<const int16_t*>(eb + 0x50u);
    if (cnt <= 0 || cnt > 128) return;
    void* arr_obj = eb + 0x48u;
    void** vt = *reinterpret_cast<void***>(arr_obj);
    if (!is_plausible_ptr(vt)) return;
    uintptr_t fn_get = reinterpret_cast<uintptr_t>(vt[0x28 / 4]);
    if (fn_get < 0x00401000u || fn_get > 0x01000000u) return;
    using GetEntryFn = void* (__thiscall*)(void*, int32_t);
    auto get_entry = reinterpret_cast<GetEntryFn>(fn_get);

    int padded_nations = 0;
    int padded_slots   = 0;
    for (int16_t i = 0; i < cnt; ++i) {
        void* entry = get_entry(arr_obj, static_cast<int32_t>(i));
        if (!is_plausible_ptr(entry)) continue;
        void* nat = *reinterpret_cast<void* const*>(entry);
        int added = dynrep_ensure_nation_coeff_array_min6_live(nat);
        if (added > 0) {
            ++padded_nations;
            padded_slots += added;
        }
    }
    if (padded_nations > 0) {
        log_newgame_diag("DYNREP_COEFF_ARRAY_PAD: padded %d UEFA nation(s) (+%d float slots -> >=6) before eur_upd_coeff (0 OOB)",
                         padded_nations, padded_slots);
    }
}

static void __fastcall hook_dynrep_eur_upd_ng(void* eur_seed, void* /*edx*/, uint8_t flag) {
    run_guarded_call(&dynrep_pad_eur_seeding_coeff_arrays_inner, eur_seed);
    reinterpret_cast<EurUpdCoeffFn>(VA_EUR_UPD_COEFF)(eur_seed, flag);
    inactive_sim_reset_session_state();
    if (g_dynrep_cfg.enabled) {
        run_guarded_call(&dynrep_on_new_game_inner, eur_seed);
    }
}

static void __fastcall hook_dynrep_eur_upd_ann(void* eur_seed, void* /*edx*/, uint8_t flag) {
    run_guarded_call(&dynrep_pad_eur_seeding_coeff_arrays_inner, eur_seed);
    reinterpret_cast<EurUpdCoeffFn>(VA_EUR_UPD_COEFF)(eur_seed, flag);
    if (flag == 0u) {
        // Module 32 (v0.3.0): Simulate inactive leagues & cups strictly BEFORE EUR_SEEDING::alloc_ucl!
        if (g_ils_cfg.enabled) {
            uint16_t yr = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
            inactive_sim_on_season_rollover(yr, dynrep_compute_career_fingerprint(eur_seed));
        }
        if (g_dynrep_cfg.enabled) {
            run_guarded_call(&dynrep_on_annual_rollover_inner, eur_seed);
        }
    }
}

static bool __fastcall hook_dynrep_eur_load(void* eur_seed, void* /*edx*/, void* stream) {
    bool ok = g_orig_dynrep_eur_load ? g_orig_dynrep_eur_load(eur_seed, stream) : false;
    if (ok) {
        inactive_sim_reset_session_state();
        if (g_dynrep_cfg.enabled) {
            run_guarded_call(&dynrep_on_eur_load_inner, eur_seed);
        }
    }
    return ok;
}

static bool __fastcall hook_dynrep_eur_save(void* eur_seed, void* /*edx*/, void* stream) {
    bool ok = g_orig_dynrep_eur_save ? g_orig_dynrep_eur_save(eur_seed, stream) : false;
    if (ok && g_dynrep_cfg.enabled) {
        run_guarded_call(&dynrep_on_eur_save_inner, eur_seed);
    }
    return ok;
}

struct DynRepGuardCtx {
    void*   nat;
    int32_t act_players;
    float*  p_factor;
};

static void __cdecl dynrep_apply_regen_guard_inner(void* raw_arg) {
    DynRepGuardCtx* c = reinterpret_cast<DynRepGuardCtx*>(raw_arg);
    int32_t nuid_s = safe_get_uid(c->nat);
    if (nuid_s <= 0) return;
    int8_t base_lstd = dynrep_lookup_base_lstd(static_cast<uint32_t>(nuid_s));
    int8_t raw_lstd  = *reinterpret_cast<const int8_t*>(reinterpret_cast<const uint8_t*>(c->nat) + 0xE7);
    int8_t eff_lstd  = raw_lstd;
    float  new_f     = *c->p_factor;
    if (dynrep_eval_regen_guard(raw_lstd, base_lstd, c->act_players, *c->p_factor, &eff_lstd, &new_f)) {
        *c->p_factor = new_f;
    }
}

extern "C" void __cdecl dynrep_apply_regen_guard_c(void* nat_ebp, int32_t active_players_ebx, float* p_factor) {
    if (!g_dynrep_cfg.enabled || !g_dynrep_cfg.enable_regen_guard) return;
    if (!is_plausible_ptr(nat_ebp) || !is_plausible_ptr(p_factor)) return;
    DynRepGuardCtx ctx = { nat_ebp, active_players_ebx, p_factor };
    run_guarded_call(&dynrep_apply_regen_guard_inner, &ctx);
}

// ============================================================================
// INI Loader & Hook Installer
// ============================================================================

static void load_dynamic_league_rep_ini() {
    g_dynrep_cfg.enabled              = true;
    g_dynrep_cfg.max_step_per_season  = 1;
    g_dynrep_cfg.up_streak_required   = 1;
    g_dynrep_cfg.down_streak_required = 2;
    g_dynrep_cfg.tier1_min_lstd       = 13;
    g_dynrep_cfg.enable_regen_guard   = true;
    g_dynrep_cfg.enable_non_uefa      = true;
    g_dynrep_cfg.log_changes          = true;

    if (env_flag_enabled("FM2006_NO_DYNLEAGUE")) {
        g_dynrep_cfg.enabled = false;
        return;
    }

    char ini_path[MAX_PATH] = {};
    dynrep_build_game_path("fm2006_speedup.ini", ini_path, sizeof(ini_path));

    g_dynrep_cfg.enabled = (GetPrivateProfileIntA("DynamicLeagueRep", "enabled", 1, ini_path) != 0);

    int max_step = GetPrivateProfileIntA("DynamicLeagueRep", "max_step_per_season", 1, ini_path);
    if (max_step < 1) max_step = 1;
    if (max_step > 3) max_step = 3;
    g_dynrep_cfg.max_step_per_season = max_step;

    int up_req = GetPrivateProfileIntA("DynamicLeagueRep", "up_streak_required", 1, ini_path);
    if (up_req < 1) up_req = 1;
    if (up_req > 5) up_req = 5;
    g_dynrep_cfg.up_streak_required = up_req;

    int dn_req = GetPrivateProfileIntA("DynamicLeagueRep", "down_streak_required", 2, ini_path);
    if (dn_req < 1) dn_req = 1;
    if (dn_req > 5) dn_req = 5;
    g_dynrep_cfg.down_streak_required = dn_req;

    int t1_min = GetPrivateProfileIntA("DynamicLeagueRep", "tier1_min_lstd", 13, ini_path);
    if (t1_min < 0) t1_min = 0;
    if (t1_min > 18) t1_min = 18;
    g_dynrep_cfg.tier1_min_lstd = t1_min;

    g_dynrep_cfg.enable_regen_guard = (GetPrivateProfileIntA("DynamicLeagueRep", "enable_regen_guard", 1, ini_path) != 0);
    g_dynrep_cfg.enable_non_uefa    = (GetPrivateProfileIntA("DynamicLeagueRep", "enable_non_uefa", 1, ini_path) != 0);
    g_dynrep_cfg.log_changes        = (GetPrivateProfileIntA("DynamicLeagueRep", "log_changes", 1, ini_path) != 0);
}

static void install_dynamic_league_rep_hooks() {
    load_dynamic_league_rep_ini();
    if (!g_dynrep_cfg.enabled && !g_ils_cfg.enabled) {
        log_newgame_diag("DynamicLeagueRep (Module 18) disabled by config/env (zero hooks installed)");
        return;
    }

    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return;
    }

    // 1. Hook EUR_SEEDING::init call to 0x00B63AA0 (New Game baseline)
    static const uint8_t exp_call_ng[5]  = { 0xE8, 0x78, 0xE9, 0xFF, 0xFF };
    bool ok_ng = patch_site_with_op(VA_DYNREP_CALL_NG, 0xE8, exp_call_ng, sizeof(exp_call_ng),
                                    reinterpret_cast<const uint8_t*>(&hook_dynrep_eur_upd_ng));

    // 2. Hook EUR_SEEDING::annual_update call to 0x00B63AA0 (June 15 seasonal rollover)
    static const uint8_t exp_call_ann[5] = { 0xE8, 0x50, 0xAA, 0xFF, 0xFF };
    bool ok_ann = patch_site_with_op(VA_DYNREP_CALL_ANN, 0xE8, exp_call_ann, sizeof(exp_call_ann),
                                     reinterpret_cast<const uint8_t*>(&hook_dynrep_eur_upd_ann));

    // 3. Hook EUR_SEEDING::load & EUR_SEEDING::save for streak/5yr state persistence
    static const uint8_t exp_eur_ls[7]   = { 0x6A, 0xFF, 0x68, 0xB0, 0x04, 0xDF, 0x00 };
    g_orig_dynrep_eur_load = reinterpret_cast<EurLoadSaveFn>(
        install_hook(VA_DYNREP_EUR_LOAD, exp_eur_ls, sizeof(exp_eur_ls),
                     reinterpret_cast<void*>(&hook_dynrep_eur_load), true));
    bool ok_load = (g_orig_dynrep_eur_load != nullptr);
    bool ok_save = true;
    if (g_dynrep_cfg.enabled) {
        g_orig_dynrep_eur_save = reinterpret_cast<EurLoadSaveFn>(
            install_hook(VA_DYNREP_EUR_SAVE, exp_eur_ls, sizeof(exp_eur_ls),
                         reinterpret_cast<void*>(&hook_dynrep_eur_save), true));
        ok_save = (g_orig_dynrep_eur_save != nullptr);
    }

    // 4. Optional REGENERATION_MANAGER @ 0x0077C1CD wonderkid-factory guard
    bool ok_regen = (!g_dynrep_cfg.enabled || !g_dynrep_cfg.enable_regen_guard);
    if (g_dynrep_cfg.enabled && g_dynrep_cfg.enable_regen_guard && g_tramp_used + 48 <= TRAMP_PAGE_SIZE) {
        static const uint8_t exp_rf[9] = { 0xD9, 0x44, 0x24, 0x24, 0xB9, 0x00, 0xC0, 0x4E, 0x01 };
        uint8_t* stub = g_tramp_page + g_tramp_used;
        size_t o = 0;
        stub[o++] = 0x60;                                                 // pushad
        stub[o++] = 0x8D; stub[o++] = 0x44; stub[o++] = 0x24; stub[o++] = 0x44; // lea eax, [esp+0x44] (&factor)
        stub[o++] = 0x50;                                                 // push eax
        stub[o++] = 0x53;                                                 // push ebx (active_players)
        stub[o++] = 0x55;                                                 // push ebp (NATION*)
        stub[o++] = 0xE8;                                                 // call dynrep_apply_regen_guard_c
        int32_t rel_call = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(&dynrep_apply_regen_guard_c) - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_call, 4); o += 4;
        stub[o++] = 0x83; stub[o++] = 0xC4; stub[o++] = 0x0C;             // add esp, 12
        stub[o++] = 0x61;                                                 // popad
        memcpy(stub + o, exp_rf, sizeof(exp_rf)); o += sizeof(exp_rf);    // fld [esp+0x24]; mov ecx, 0x014EC000
        stub[o++] = 0xE9;                                                 // jmp 0x0077C1D6
        int32_t rel_ret = static_cast<int32_t>(
            VA_DYNREP_REGEN_FACT_RET - (reinterpret_cast<uintptr_t>(stub) + o + 4));
        memcpy(stub + o, &rel_ret, 4); o += 4;
        g_tramp_used = (g_tramp_used + o + 15) & ~size_t(15);
        ok_regen = patch_site_with_op(VA_DYNREP_REGEN_FACT, 0xE9, exp_rf, sizeof(exp_rf), stub);
    }

    g_dynrep_hooks_ok = (ok_ng && ok_ann && ok_load && ok_save && ok_regen);
    log_newgame_diag(
        "DynamicLeagueRep (Module 18) installed: ng=%d ann=%d load=%d save=%d regen=%d | step=%d up=%d dn=%d t1min=%d non_uefa=%d log=%d",
        ok_ng ? 1 : 0, ok_ann ? 1 : 0, ok_load ? 1 : 0, ok_save ? 1 : 0, ok_regen ? 1 : 0,
        g_dynrep_cfg.max_step_per_season, g_dynrep_cfg.up_streak_required,
        g_dynrep_cfg.down_streak_required, g_dynrep_cfg.tier1_min_lstd,
        g_dynrep_cfg.enable_non_uefa ? 1 : 0, g_dynrep_cfg.log_changes ? 1 : 0);
}
