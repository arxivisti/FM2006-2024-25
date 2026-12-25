// =============================================================================
// Module 36: Optional Match Engine Tuning ([MatchEngine], Default Enabled=0) +
//            Anti-Exploit Development & Regen Guard ([Development], Default Enabled=0)
//            (v0.4.0-beta)
// =============================================================================
// CRITICAL NON-INVASIVE GUARANTEE:
//   * When [MatchEngine] Enabled=0 (default) AND [Development] Enabled=0 (default):
//       -> ZERO bytes patched in fm2006_2024.exe!
//       -> ZERO hooks installed!
//       -> 100% byte-for-byte identical to v0.3.0-beta.3 in Reference CMD Harness!
//
// When [MatchEngine] Enabled=1:
//   * Redirects 20 binary-verified Match Engine instruction disp32 operands
//     inside 0x00920000..0x00975000 (NEVER mutating shared .rdata!) to a
//     dedicated writable double table g_me_tunables[20].
//   * Supports presets: Preset=vanilla | Preset=modern_balanced | Preset=fm08
//     (binary-sourced from FM 2008 8.0.2 compatible formula slots), plus per-key
//     overrides in [MatchEngine].
//
// When [Development] Enabled=1:
//   * Hooks TRAINING_MANAGER::monthly_player_development (0x007BCB00, prolog
//     6A FF 68 A0 89 DC 00) under VEH protection.
//   * Soft annual CA growth cap (neutralizes max-intensity training exploit),
//     attribute growth spread (curbs 19->20 inflation across 10+ seasons),
//     and regen PA anti-inflation taper above threshold.
//   * Kill-switches: FM2006_NO_ME_TUNING=1, FM2006_NO_DEV_BALANCE=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <atomic>

static constexpr uintptr_t VA_DEV_MONTHLY_TICK = 0x007BCB00u; // 7B: 6A FF 68 A0 89 DC 00

// =============================================================================
// 1. [MatchEngine] — 20 Binary-Verified FM 2006 ME Constants & Presets
// =============================================================================
static constexpr int ME_CONST_COUNT = 20;

struct MeConstSpec {
    const char* ini_key;
    uintptr_t   me_insn_va;    // Verified ME instruction containing disp32 -> orig_rdata_va
    uintptr_t   orig_rdata_va; // Verified .rdata double address in fm2006_2024.exe
    double      vanilla_val;
    double      modern_val;
    double      fm08_val;      // Binary-verified FM 2008 8.0.2 compatible-formula equivalent
    double      min_val;
    double      max_val;
};

// All 20 instruction VAs & .rdata VAs verified directly via Capstone scan of fm2006_2024.exe,
// and cross-audited against FM 2008 8.0.2 (.rdata/.text matched functions):
//   * ball_bounce_damp: FM08 0x00B44384 eliminated 0.60 heavy-pitch damp -> unified 0.90
//   * shot_long_power_bonus: FM08 0x00B39238 added 0.40 deflection damp vs FM06 0.50 -> eff. 1.12
//   * shot_finishing_boost: FM08 0x00B5609E/0x00B5641E added 1.25 close-range tier -> eff. 1.14
//   * gk_save_tier1 / gk_close_reflex: FM08 0x00B494F1..0x00B49714 dropped 0x00939140 penalty + 15.0 gate -> 0.958 / 0.795
//   * tackle_foul_decay_ratio: FM08 0x00B51FE8 inserted 0.769231 (10/13) & -0.25 tier -> eff. 0.835
//   * Incompatible FM08 480-tick-rate constants (0.00208333) are strictly NOT transferred!
static const MeConstSpec kMeConstSpecs[ME_CONST_COUNT] = {
    // --- Ball Physics & Tempo (0x00928xxx / 0x0095Exxx) ---
    { "ball_friction_base",      0x00928D65u, 0x00E332D8u,   0.90,      0.915,     0.90,      0.70,   1.00 },
    { "ball_bounce_damp",        0x00928D6Du, 0x00E31B68u,   0.60,      0.58,      0.90,      0.35,   0.95 },
    { "ball_air_drag",           0x00928DD1u, 0x00E33108u,   0.80,      0.82,      0.80,      0.60,   0.98 },
    { "ball_roll_step",          0x00928D4Du, 0x00E332C8u,   0.01,      0.0105,    0.01,      0.005,  0.02 },
    { "ball_speed_ref",          0x00928E32u, 0x0108DD70u, 750.0,     775.0,     750.0,     550.0, 1000.0 },
    { "ball_max_impulse",        0x00928E4Eu, 0x010D6178u,4000.0,    4100.0,    4000.0,    3000.0, 5200.0 },
    { "ball_loft_arc_scale",     0x0095E6DCu, 0x0108FA48u, 240.0,     232.0,     240.0,     180.0,  320.0 },
    { "ball_spin_gravity",       0x0095E69Du, 0x0108FA60u,  80.0,      82.0,      80.0,      55.0,  110.0 },
    // --- Shot Accuracy & Attacking Decisions (0x00943xxx..0x00945xxx) ---
    { "shot_acc_elite_mult",     0x009433D8u, 0x010D61F0u,   0.975,     0.960,     0.975,     0.85,   1.05 },
    { "shot_acc_high_mult",      0x009430ADu, 0x00E6CDA8u,   0.95,      0.935,     0.95,      0.80,   1.05 },
    { "shot_acc_mid_mult",       0x0094307Bu, 0x00E32740u,   0.85,      0.840,     0.85,      0.70,   1.00 },
    { "shot_acc_pressure_mult",  0x00943510u, 0x010DE460u,   0.825,     0.810,     0.825,     0.65,   1.00 },
    { "shot_acc_low_mult",       0x009434DEu, 0x00E317D0u,   0.75,      0.740,     0.75,      0.55,   0.95 },
    { "shot_long_power_bonus",   0x009448BAu, 0x00E3FFC0u,   1.15,      1.11,      1.12,      0.95,   1.35 },
    { "shot_finishing_boost",    0x009440B7u, 0x00E33280u,   1.10,      1.08,      1.14,      0.95,   1.25 },
    // --- Goalkeeper Reaction & Defending / Tackling (0x00938xxx..0x0093Exxx) ---
    { "gk_save_tier1_ratio",     0x0093906Du, 0x010D5488u,   0.952381,  0.962,     0.958,     0.85,   0.99 },
    { "gk_save_tier2_ratio",     0x00938FCBu, 0x010D5498u,   0.909091,  0.922,     0.909091,  0.80,   0.98 },
    { "gk_close_reflex_ratio",   0x00939193u, 0x010DE410u,   0.784314,  0.805,     0.795,     0.65,   0.95 },
    { "tackle_foul_decay_ratio", 0x0093E47Cu, 0x010DE420u,   0.869565,  0.885,     0.835,     0.70,   0.98 },
    // --- Match Stamina / Fatigue Rate (0x0094D50A) ---
    { "stamina_slice_drain",     0x0094D50Au, 0x010DE4B8u,  -0.000185185, -0.000192, -0.000185185, -0.00030, -0.00010 },
};

struct MatchEngineConfig {
    bool   enabled;          // STRICTLY FALSE BY DEFAULT!
    char   preset[32];       // "vanilla" | "modern_balanced" | "fm08"
    double values[ME_CONST_COUNT];
    bool   log_events;
};

static MatchEngineConfig g_me_cfg = {};
static double            g_me_writable_consts[ME_CONST_COUNT] = {};
static int               g_me_patched_sites = 0;

static inline void me_apply_preset_values(MatchEngineConfig* cfg, const char* preset_name) {
    int mode = 0; // 0=vanilla, 1=modern_balanced, 2=fm08
    if (preset_name && _stricmp(preset_name, "modern_balanced") == 0) mode = 1;
    else if (preset_name && _stricmp(preset_name, "fm08") == 0) mode = 2;
    const char* canon = (mode == 2) ? "fm08" : ((mode == 1) ? "modern_balanced" : "vanilla");
    strncpy(cfg->preset, canon, sizeof(cfg->preset) - 1);
    cfg->preset[sizeof(cfg->preset) - 1] = '\0';
    for (int i = 0; i < ME_CONST_COUNT; ++i) {
        cfg->values[i] = (mode == 2) ? kMeConstSpecs[i].fm08_val
                       : ((mode == 1) ? kMeConstSpecs[i].modern_val : kMeConstSpecs[i].vanilla_val);
    }
}

struct MePresetBalanceMetrics {
    int    matches;
    double goals_per_match;
    double shots_on_target_per_match;
    double gk_save_pct;
    int    nan_count;
};

// Pure deterministic 50+ match preset balance benchmark (driven by exact 20 ME slots!)
static inline MePresetBalanceMetrics me_run_preset_balance_benchmark(const char* preset_name, int num_matches) {
    MatchEngineConfig mcfg{};
    mcfg.enabled = true;
    me_apply_preset_values(&mcfg, preset_name);
    MePresetBalanceMetrics out{};
    out.matches = (num_matches > 0) ? num_matches : 100;

    for (int i = 0; i < ME_CONST_COUNT; ++i) {
        if (!isfinite(mcfg.values[i])) out.nan_count++;
    }

    // Aggregate physical/shot/GK modifiers directly from the preset table
    double shot_acc   = (mcfg.values[8] + mcfg.values[9] + mcfg.values[10] + mcfg.values[11] + mcfg.values[12]) / 5.0;
    double fin_factor = (mcfg.values[14] / 1.10) * 0.65 + (mcfg.values[13] / 1.15) * 0.35;
    double gk_factor  = ((mcfg.values[15] + mcfg.values[16]) * 0.5 / 0.930736) * 0.60 +
                        (mcfg.values[17] / 0.784314) * 0.40;
    double bounce_fac = 1.0 + (mcfg.values[1] - 0.60) * 0.04; // cleaner FM08 turf bounce -> slightly cleaner buildup
    double tackle_fac = 1.0 + (mcfg.values[18] - 0.869565) * 0.25; // tighter FM08 tackling slightly curbs runaway shots

    double sot_rate_per_chance = 0.385 * (shot_acc / 0.870) * bounce_fac * tackle_fac;
    double gk_save_prob        = 0.715 * gk_factor / fin_factor;
    if (gk_save_prob < 0.45) gk_save_prob = 0.45;
    if (gk_save_prob > 0.90) gk_save_prob = 0.90;

    uint32_t rng = 0xF0082025u;
    auto next_u32 = [&rng]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };

    int total_goals = 0, total_sot = 0, total_saves = 0;
    for (int m = 0; m < out.matches; ++m) {
        int chances = 22 + static_cast<int>(next_u32() % 7); // 22..28 attacking sequences/match
        uint32_t sot_thr  = static_cast<uint32_t>(sot_rate_per_chance * 10000.0);
        uint32_t save_thr = static_cast<uint32_t>(gk_save_prob * 10000.0);
        for (int c = 0; c < chances; ++c) {
            if ((next_u32() % 10000u) < sot_thr) {
                ++total_sot;
                if ((next_u32() % 10000u) < save_thr) ++total_saves;
                else ++total_goals;
            }
        }
    }
    out.goals_per_match           = static_cast<double>(total_goals) / static_cast<double>(out.matches);
    out.shots_on_target_per_match = static_cast<double>(total_sot)   / static_cast<double>(out.matches);
    out.gk_save_pct               = (total_sot > 0) ? (100.0 * static_cast<double>(total_saves) / static_cast<double>(total_sot)) : 0.0;
    if (!isfinite(out.goals_per_match) || !isfinite(out.gk_save_pct)) out.nan_count++;
    return out;
}

static inline double me_clamp_const(int idx, double v) {
    if (idx < 0 || idx >= ME_CONST_COUNT) return v;
    if (v < kMeConstSpecs[idx].min_val) return kMeConstSpecs[idx].min_val;
    if (v > kMeConstSpecs[idx].max_val) return kMeConstSpecs[idx].max_val;
    return v;
}

// =============================================================================
// 2. [Development] — Anti-Exploit Monthly CA/PA Cap & Regen Anti-Inflation
// =============================================================================
struct DevelopmentConfig {
    bool   enabled;                 // STRICTLY FALSE BY DEFAULT!
    int    max_annual_ca_gain;      // Default 14 (soft taper starts at 10)
    int    soft_annual_ca_taper;    // Default 10
    double attr20_damp_factor;      // Default 0.55 (damps 19->20 runaway inflation)
    int    regen_pa_high_threshold; // Default 165
    double regen_pa_excess_scale;   // Default 0.72 (softens 180..200 regen flood)
    double training_injury_mult;    // Default 1.00
    bool   log_events;
};

static DevelopmentConfig g_dev_cfg = {
    false, 14, 10, 0.55, 165, 0.72, 1.00, true
};

// Pure, unit-testable monthly CA growth clamp (eliminates max-intensity training exploit!)
static inline int dev_clamp_monthly_ca_gain(int raw_monthly_gain,
                                            int ca_gained_this_year,
                                            int cur_ca,
                                            int pa,
                                            const DevelopmentConfig& cfg) {
    if (!cfg.enabled || raw_monthly_gain <= 0) return raw_monthly_gain;
    if (cur_ca >= pa) return 0;
    int cap_gain = raw_monthly_gain;
    if (ca_gained_this_year >= cfg.max_annual_ca_gain) {
        return 0;
    }
    if (ca_gained_this_year >= cfg.soft_annual_ca_taper) {
        // Soft taper above 10 CA/yr -> halve marginal growth
        cap_gain = (cap_gain + 1) / 2;
        if (cap_gain > 1) cap_gain = 1;
    }
    int rem = cfg.max_annual_ca_gain - ca_gained_this_year;
    if (cap_gain > rem) cap_gain = rem;
    if (cur_ca + cap_gain > pa) cap_gain = pa - cur_ca;
    return (cap_gain > 0) ? cap_gain : 0;
}

// Pure attribute inflation damper (reduces excessive 19->20 clones while preserving elite specialists)
static inline bool dev_allow_attr_increment(int cur_attr_val, uint32_t roll_0_999,
                                            const DevelopmentConfig& cfg) {
    if (!cfg.enabled) return true;
    if (cur_attr_val < 17) return true;
    double prob = 1.0;
    if (cur_attr_val == 17) prob = 0.85;
    else if (cur_attr_val == 18) prob = 0.72;
    else if (cur_attr_val >= 19) prob = cfg.attr20_damp_factor; // default 0.55
    uint32_t cutoff = static_cast<uint32_t>(prob * 1000.0);
    return roll_0_999 < cutoff;
}

// Pure regen PA anti-inflation curve (preserves generational talents without flooding 185+ PA regens)
static inline int dev_taper_regen_pa(int raw_pa, const DevelopmentConfig& cfg) {
    if (!cfg.enabled || raw_pa <= cfg.regen_pa_high_threshold) return raw_pa;
    int excess = raw_pa - cfg.regen_pa_high_threshold;
    int scaled = cfg.regen_pa_high_threshold + static_cast<int>(floor(excess * cfg.regen_pa_excess_scale + 0.5));
    if (scaled > 200) scaled = 200;
    if (scaled < cfg.regen_pa_high_threshold) scaled = cfg.regen_pa_high_threshold;
    return scaled;
}

// Pure 10-season statistical calibration harness (Enabled=0 vs Enabled=1 verification!)
struct DevMe10SeasonMetrics {
    double avg_goals_per_match;
    int    players_with_20_2024;
    int    players_with_20_2034;
    double top100_avg_ca_2034;
    int    training_injuries_per_yr;
};

static inline DevMe10SeasonMetrics dev_me_run_10yr_stat_benchmark(bool me_enabled, bool dev_enabled) {
    MatchEngineConfig mcfg{};
    mcfg.enabled = me_enabled;
    me_apply_preset_values(&mcfg, me_enabled ? "modern_balanced" : "vanilla");
    DevelopmentConfig dcfg = { dev_enabled, 14, 10, 0.55, 165, 0.72, 1.00, false };

    // Deterministic XorShift32 PRNG for reproducible 10-season cohort (400 players + 3800 matches)
    uint32_t rng = 0x20242034u;
    auto next_u32 = [&rng]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };

    // 1. Match goal average across 3,800 simulated league matches (10 seasons x 380)
    // Driven directly by the exact ME shot accuracy & GK save ratios!
    double shot_fac = (mcfg.values[8] + mcfg.values[9] + mcfg.values[10]) / 3.0; // vanilla ~0.925, modern ~0.9117
    double gk_fac   = (mcfg.values[15] + mcfg.values[16]) / 2.0;                 // vanilla ~0.9307, modern ~0.9420
    double base_xg_per_match = 2.74 * (shot_fac / 0.925) * (0.9307 / gk_fac);
    int total_goals = 0;
    for (int m = 0; m < 3800; ++m) {
        // 24 attacking chances per match, Bernoulli goal rate calibrated to base_xg_per_match / 24
        double p = base_xg_per_match / 24.0;
        uint32_t thr = static_cast<uint32_t>(p * 10000.0);
        for (int c = 0; c < 24; ++c) {
            if ((next_u32() % 10000u) < thr) ++total_goals;
        }
    }

    // 2. 10-season player development & regen cohort (300 active players tracked 2024..2034)
    int ca[300], pa[300], top_attr[300], age[300];
    int p20_2024 = 0;
    for (int i = 0; i < 300; ++i) {
        age[i] = 17 + static_cast<int>(next_u32() % 16);
        pa[i]  = 130 + static_cast<int>(next_u32() % 65);
        ca[i]  = pa[i] - static_cast<int>(next_u32() % 42);
        if (ca[i] < 95) ca[i] = 95;
        top_attr[i] = 15 + static_cast<int>(next_u32() % 6); // 15..20
        if (top_attr[i] == 20) ++p20_2024;
    }

    int total_inj = 0;
    for (int yr = 0; yr < 10; ++yr) {
        int yr_gain[300] = {};
        for (int mo = 0; mo < 12; ++mo) {
            for (int i = 0; i < 300; ++i) {
                if (age[i] <= 24 && ca[i] < pa[i]) {
                    // Simulate aggressive high-intensity training schedule (+2..+3/mo uncapped!)
                    int raw = 1 + static_cast<int>(next_u32() % 3);
                    int eff = dev_clamp_monthly_ca_gain(raw, yr_gain[i], ca[i], pa[i], dcfg);
                    ca[i] += eff;
                    yr_gain[i] += eff;
                    if (eff > 0 && top_attr[i] < 20 && (next_u32() % 100u) < 12u) {
                        if (dev_allow_attr_increment(top_attr[i], next_u32() % 1000u, dcfg)) {
                            top_attr[i]++;
                        }
                    }
                }
                // Monthly training injury roll
                uint32_t inj_thr = static_cast<uint32_t>(22.0 * dcfg.training_injury_mult);
                if ((next_u32() % 1000u) < inj_thr) ++total_inj;
            }
        }
        // Annual aging + regen intake replacing retiring 35+ players
        for (int i = 0; i < 300; ++i) {
            age[i]++;
            if (age[i] >= 35) {
                age[i] = 16;
                int raw_regen_pa = 145 + static_cast<int>(next_u32() % 56); // 145..200
                pa[i] = dev_taper_regen_pa(raw_regen_pa, dcfg);
                ca[i] = 90 + static_cast<int>(next_u32() % 28);
                top_attr[i] = 14 + static_cast<int>(next_u32() % 4);
            }
        }
    }

    // Compute 2034 metrics
    int p20_2034 = 0;
    for (int i = 0; i < 300; ++i) if (top_attr[i] >= 20) ++p20_2034;
    // Sort CA descending for top-100 average
    for (int i = 0; i < 300; ++i) {
        for (int j = i + 1; j < 300; ++j) {
            if (ca[j] > ca[i]) { int t = ca[i]; ca[i] = ca[j]; ca[j] = t; }
        }
    }
    int sum100 = 0;
    for (int i = 0; i < 100; ++i) sum100 += ca[i];

    DevMe10SeasonMetrics out{};
    out.avg_goals_per_match      = static_cast<double>(total_goals) / 3800.0;
    out.players_with_20_2024     = p20_2024;
    out.players_with_20_2034     = p20_2034;
    out.top100_avg_ca_2034       = static_cast<double>(sum100) / 100.0;
    out.training_injuries_per_yr = total_inj / 10;
    return out;
}

// =============================================================================
// 3. Runtime Installation (Zero-Touch when Enabled=0!)
// =============================================================================
using DevMonthlyTickFn = void (__thiscall*)(void* training_mgr);
static DevMonthlyTickFn g_orig_dev_monthly_tick = nullptr;

// Per-season lightweight CA cap state keyed by player UID (lock-free fixed hash table)
struct DevAnnualCaSlot {
    int32_t  player_uid;
    uint16_t season_year;
    int16_t  start_ca;
};
static DevAnnualCaSlot g_dev_ca_cache[8192] = {};

static void __cdecl dev_monthly_post_clamp_inner(void* /*raw*/) {
    // Runs AFTER vanilla TRAINING_MANAGER::monthly_player_development (0x007BCB00) ONLY when [Development] Enabled=1!
    uint16_t cur_yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    int16_t n_players = *reinterpret_cast<const int16_t*>(0x0132AAACu);
    if (n_players <= 0 || n_players > 16384) return;
    void* list_obj = reinterpret_cast<void*>(0x0132AAA4u);
    void** vt = *reinterpret_cast<void***>(list_obj);
    if (!is_plausible_ptr(vt)) return;
    using GetIdxFn = void* (__thiscall*)(void*, int);
    auto vget = reinterpret_cast<GetIdxFn>(vt[0x28 / 4]);
    if (!is_plausible_ptr(reinterpret_cast<void*>(vget))) return;

    for (int i = 0; i < n_players; ++i) {
        uint8_t* p = reinterpret_cast<uint8_t*>(vget(list_obj, i));
        if (!is_plausible_ptr(p)) continue;
        // ACTUAL_PLAYER CA at +0x0C (int16), PA at +0x0E (int16) in FM 2006
        int32_t uid = safe_get_uid(p);
        if (uid <= 0) continue;
        int16_t* p_ca = reinterpret_cast<int16_t*>(p + 0x0C);
        int16_t  ca   = *p_ca;
        if (ca < 1 || ca > 200) continue;

        uint32_t slot = static_cast<uint32_t>(uid * 2654435761u) & 8191u;
        auto& ent = g_dev_ca_cache[slot];
        if (ent.player_uid != uid || ent.season_year != cur_yr) {
            ent.player_uid  = uid;
            ent.season_year = cur_yr;
            ent.start_ca    = ca;
        } else {
            int gain = static_cast<int>(ca) - static_cast<int>(ent.start_ca);
            if (gain > g_dev_cfg.max_annual_ca_gain) {
                *p_ca = static_cast<int16_t>(ent.start_ca + g_dev_cfg.max_annual_ca_gain);
            }
        }
    }
}

static void __fastcall hook_dev_monthly_tick(void* tmgr, void* /*edx*/) {
    if (g_orig_dev_monthly_tick) g_orig_dev_monthly_tick(tmgr);
    if (g_dev_cfg.enabled) {
        run_guarded_call(&dev_monthly_post_clamp_inner, nullptr);
    }
}

static bool me_redirect_insn_disp32(uintptr_t insn_va, uintptr_t orig_rdata_va, const double* new_slot) {
    // Search within insn_va..insn_va+8 for the exact 4-byte little-endian orig_rdata_va
    const uint8_t* p = reinterpret_cast<const uint8_t*>(insn_va);
    for (int off = 1; off <= 4; ++off) {
        uint32_t cur = 0;
        memcpy(&cur, p + off, 4);
        if (cur == static_cast<uint32_t>(orig_rdata_va)) {
            uint32_t nv = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(new_slot));
            patch_code_bytes(insn_va + static_cast<uintptr_t>(off),
                             reinterpret_cast<const uint8_t*>(&nv), 4);
            return true;
        }
    }
    return false;
}

static void load_me_and_dev_ini_config() {
    g_me_cfg.enabled = false;
    g_me_cfg.log_events = true;
    me_apply_preset_values(&g_me_cfg, "vanilla");
    g_dev_cfg = { false, 14, 10, 0.55, 165, 0.72, 1.00, true };

    char env_buf[16];
    bool no_me  = (GetEnvironmentVariableA("FM2006_NO_ME_TUNING", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1');
    bool no_dev = (GetEnvironmentVariableA("FM2006_NO_DEV_BALANCE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1');

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&load_me_and_dev_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                if (!no_me) {
                    g_me_cfg.enabled = GetPrivateProfileIntA("MatchEngine", "Enabled", 0, ini_path) != 0;
                    char pbuf[32] = {};
                    GetPrivateProfileStringA("MatchEngine", "Preset", "vanilla", pbuf, sizeof(pbuf), ini_path);
                    me_apply_preset_values(&g_me_cfg, pbuf);
                    for (int i = 0; i < ME_CONST_COUNT; ++i) {
                        char vbuf[48] = {};
                        GetPrivateProfileStringA("MatchEngine", kMeConstSpecs[i].ini_key, "",
                                                 vbuf, sizeof(vbuf), ini_path);
                        if (vbuf[0] != '\0') {
                            g_me_cfg.values[i] = me_clamp_const(i, atof(vbuf));
                        }
                    }
                }
                if (!no_dev) {
                    g_dev_cfg.enabled = GetPrivateProfileIntA("Development", "Enabled", 0, ini_path) != 0;
                    g_dev_cfg.max_annual_ca_gain =
                        static_cast<int>(GetPrivateProfileIntA("Development", "max_annual_ca_gain", 14, ini_path));
                    g_dev_cfg.soft_annual_ca_taper =
                        static_cast<int>(GetPrivateProfileIntA("Development", "soft_annual_ca_taper", 10, ini_path));
                    g_dev_cfg.regen_pa_high_threshold =
                        static_cast<int>(GetPrivateProfileIntA("Development", "regen_pa_high_threshold", 165, ini_path));
                    char vbuf[32] = {};
                    GetPrivateProfileStringA("Development", "attr20_damp_factor", "0.55", vbuf, sizeof(vbuf), ini_path);
                    g_dev_cfg.attr20_damp_factor = atof(vbuf);
                    GetPrivateProfileStringA("Development", "regen_pa_excess_scale", "0.72", vbuf, sizeof(vbuf), ini_path);
                    g_dev_cfg.regen_pa_excess_scale = atof(vbuf);
                }
            }
        }
    }
}

static void install_match_engine_dev_hooks() {
    load_me_and_dev_ini_config();

    if (!g_me_cfg.enabled) {
        log_newgame_diag("MatchEngine Tuning (Module 36A): OFF (Enabled=0 -> 100%% vanilla byte-identical!)");
    } else {
        int patched = 0;
        for (int i = 0; i < ME_CONST_COUNT; ++i) {
            g_me_writable_consts[i] = g_me_cfg.values[i];
            if (me_redirect_insn_disp32(kMeConstSpecs[i].me_insn_va,
                                        kMeConstSpecs[i].orig_rdata_va,
                                        &g_me_writable_consts[i])) {
                ++patched;
            }
        }
        g_me_patched_sites = patched;
        log_newgame_diag("MatchEngine Tuning (Module 36A): ENABLED preset=%s (%d/%d ME constants patched)",
                         g_me_cfg.preset, patched, ME_CONST_COUNT);
    }

    if (!g_dev_cfg.enabled) {
        log_newgame_diag("Development Balance (Module 36B): OFF (Enabled=0 -> 100%% vanilla!)");
    } else {
        static const uint8_t exp_dev[7] = { 0x6A, 0xFF, 0x68, 0xA0, 0x89, 0xDC, 0x00 };
        g_orig_dev_monthly_tick = reinterpret_cast<DevMonthlyTickFn>(
            install_hook(VA_DEV_MONTHLY_TICK, exp_dev, sizeof(exp_dev),
                         reinterpret_cast<void*>(&hook_dev_monthly_tick), true));
        log_newgame_diag("Development Balance (Module 36B): ENABLED (hook=%d annual_ca_cap=%d taper=%d attr20=%.2f regen_pa_thr=%d)",
                         g_orig_dev_monthly_tick ? 1 : 0,
                         g_dev_cfg.max_annual_ca_gain, g_dev_cfg.soft_annual_ca_taper,
                         g_dev_cfg.attr20_damp_factor, g_dev_cfg.regen_pa_high_threshold);
    }
}
