// =============================================================================
// Module 49: Dynamic Multi-Era Economy & Inflation Engine (exp/multi-era Ph. 2)
// =============================================================================
// 100% CC0 clean-room engine module.
//
// Scope & Zero-Regression Guarantees:
//   * Active ONLY when g_era.start_year < 2024 AND [MultiEra] DynamicEconomy=1.
//   * Returns strictly 1.00x for 2024/25 and 2026/27 profiles (and when
//     DynamicEconomy=0), preserving 100% byte-identical modern behavior.
//   * Smooth piecewise historical football-economy curve E(year) anchored to
//     2005 = 1.00x with 2020-2022 pandemic dampening and smooth asymptotic cap
//     at EconomyCapMult (default 3.5x).
//   * Lockstep scaling across ALL economic surfaces (revenues, TV/prizes,
//     transfer valuations, AI transfer bids, release clauses, new contract
//     wages, AI budgets, and optional Ecosystem modules) via idempotent
//     re-derivation from clean base rates (ZERO compounding drift on Save/Load).
//   * Strict int64_t intermediate math + safe clamp <= 2,000,000,000 (0 overflows).
//   * Zero edits to .dat files or .fm binary save format.
// =============================================================================
#pragma once
#define FM2006_ERA_ECONOMY_MOD_INCLUDED 1

#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>

static constexpr int32_t ERA_ECON_SAFE_I32_MAX = 2000000000;
static constexpr int32_t ERA_ECON_SAFE_I32_MIN = -2000000000;

struct EraEconomyConfig {
    bool   dynamic_economy;  // [MultiEra] DynamicEconomy=1 (default 1)
    double cap_mult;         // [MultiEra] EconomyCapMult=3.5 (clamped 1.0..6.0)
};

static EraEconomyConfig g_era_econ_cfg = {
    true, 3.5
};

static bool                      g_era_econ_inited          = false;
static uint16_t                  g_era_econ_last_sync_year  = 0u;
static std::atomic<uint32_t>     g_era_econ_sync_ticks{ 0u };

// Forward hook implemented in currency_scale_mod.h
static void currency_scale_refresh_active_live(const char* reason);

// =============================================================================
// 1. Pure Calibrated Football Inflation Curve E(year) (Anchored to 2005 = 1.00x)
// =============================================================================
// Historical calibration (smooth piecewise nodes):
//   2005..2008: pre-crisis gradual growth     1.00 -> 1.20
//   2009..2015: steady TV/commercial growth   1.28 -> 1.85
//   2016..2019: EPL TV boom + post-2017 jump  2.06 -> 2.80
//   2020..2022: pandemic plateau/dampening    2.72 -> 2.70 -> 2.78
//   2023..2026: post-COVID + modern rebound   2.92 -> 3.06 -> 3.18 -> 3.30
//   2027+     : smooth asymptotic approach    -> cap_mult (default 3.50)
static inline double era_economy_raw_index_2005(uint16_t year, double cap_mult) {
    if (cap_mult < 1.0) cap_mult = 1.0;
    if (cap_mult > 6.0) cap_mult = 6.0;
    if (year <= 1999u) return 0.70;

    // Historical pre-2005 inflation ramp (1999..2004 -> 2005 = 1.00x exact anchor!)
    if (year < 2005u) {
        static const double kPre2005[6] = {
            0.70, // 1999
            0.74, // 2000
            0.78, // 2001
            0.83, // 2002
            0.88, // 2003
            0.94  // 2004
        };
        return kPre2005[year - 1999u];
    }

    static const double kNodes[22] = {
        1.00, // 2005
        1.07, // 2006
        1.13, // 2007
        1.20, // 2008
        1.28, // 2009
        1.36, // 2010
        1.45, // 2011
        1.54, // 2012
        1.64, // 2013
        1.74, // 2014
        1.85, // 2015
        2.06, // 2016
        2.32, // 2017
        2.58, // 2018
        2.80, // 2019
        2.72, // 2020 (COVID-19 dampening)
        2.70, // 2021 (COVID-19 trough)
        2.78, // 2022 (early recovery)
        2.92, // 2023
        3.06, // 2024
        3.18, // 2025
        3.30  // 2026
    };

    double v = 1.0;
    if (year <= 2026u) {
        v = kNodes[year - 2005u];
    } else {
        double dt = static_cast<double>(year - 2026u);
        if (cap_mult <= 3.30) {
            v = cap_mult;
        } else {
            // Smooth asymptotic saturation: never exceeds cap_mult even at year 2100+
            v = 3.30 + (cap_mult - 3.30) * (1.0 - exp(-0.18 * dt));
        }
    }
    if (v < 1.0)      v = 1.0;
    if (v > cap_mult) v = cap_mult;
    return v;
}

static inline double era_economy_curve_pure(uint16_t start_year,
                                            uint16_t cur_year,
                                            bool     enabled,
                                            double   cap_mult) {
    // STRICT SCOPE GATE: 2024/25 & 2026/27 profiles (and DynamicEconomy=0) stay 1.00x!
    if (!enabled || start_year >= 2024u) return 1.0;
    if (cap_mult < 1.0) cap_mult = 1.0;
    if (cap_mult > 6.0) cap_mult = 6.0;
    if (cur_year <= start_year) return 1.0;

    double base = era_economy_raw_index_2005(start_year, cap_mult);
    double cur  = era_economy_raw_index_2005(cur_year, cap_mult);
    double mult = (base > 0.0) ? (cur / base) : 1.0;
    if (mult < 1.0)      mult = 1.0;
    if (mult > cap_mult) mult = cap_mult;
    return mult;
}

// =============================================================================
// 2. Safe int64_t Scaling Helpers (0 Signed 32-Bit Overflow Guarantee)
// =============================================================================
static inline int32_t era_economy_scale_i32_safe_pure(int32_t base_val, double mult) {
    if (base_val == 0 || mult <= 0.0) return 0;
    double scaled = static_cast<double>(base_val) * mult;
    if (scaled >= static_cast<double>(ERA_ECON_SAFE_I32_MAX)) return ERA_ECON_SAFE_I32_MAX;
    if (scaled <= static_cast<double>(ERA_ECON_SAFE_I32_MIN)) return ERA_ECON_SAFE_I32_MIN;
    int64_t v64 = (scaled >= 0.0) ? static_cast<int64_t>(scaled + 0.5)
                                  : static_cast<int64_t>(scaled - 0.5);
    if (v64 > static_cast<int64_t>(ERA_ECON_SAFE_I32_MAX)) return ERA_ECON_SAFE_I32_MAX;
    if (v64 < static_cast<int64_t>(ERA_ECON_SAFE_I32_MIN)) return ERA_ECON_SAFE_I32_MIN;
    return static_cast<int32_t>(v64);
}

static inline int64_t era_economy_scale_i64_safe_pure(int64_t base_val, double mult) {
    if (base_val == 0 || mult <= 0.0) return 0;
    double scaled = static_cast<double>(base_val) * mult;
    if (scaled >= static_cast<double>(ERA_ECON_SAFE_I32_MAX)) return static_cast<int64_t>(ERA_ECON_SAFE_I32_MAX);
    if (scaled <= static_cast<double>(ERA_ECON_SAFE_I32_MIN)) return static_cast<int64_t>(ERA_ECON_SAFE_I32_MIN);
    int64_t v64 = (scaled >= 0.0) ? static_cast<int64_t>(scaled + 0.5)
                                  : static_cast<int64_t>(scaled - 0.5);
    if (v64 > static_cast<int64_t>(ERA_ECON_SAFE_I32_MAX)) return static_cast<int64_t>(ERA_ECON_SAFE_I32_MAX);
    if (v64 < static_cast<int64_t>(ERA_ECON_SAFE_I32_MIN)) return static_cast<int64_t>(ERA_ECON_SAFE_I32_MIN);
    return v64;
}

// Gentle real-terms broadcast/commercial lift fraction for FinanceSync during classic multi-decade saves
// (0.00 in 2005 -> ramps smoothly up to 0.35 as E(year) approaches EconomyCapMult, keeping clubs solvent!)
static inline double era_economy_bridge_fraction_pure(double econ_mult) {
    if (econ_mult <= 1.05) return 0.0;
    double t = (econ_mult - 1.05) / 2.45;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return 0.35 * t;
}

// =============================================================================
// 3. Single Exposed Multiplier API for Engine & Ecosystem Modules
// =============================================================================
static inline bool era_economy_is_active_for_current_era() {
    return (g_era_econ_cfg.dynamic_economy && era_start_year() < 2024u);
}

static inline double era_economy_multiplier(uint16_t cur_year) {
    return era_economy_curve_pure(era_start_year(), cur_year,
                                  g_era_econ_cfg.dynamic_economy,
                                  g_era_econ_cfg.cap_mult);
}

static inline uint16_t era_economy_read_live_year() {
    uint16_t sy = era_start_year();
    if (!g_in_fm2006_host) return sy;
    uint16_t cur = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    if (cur < sy || cur > 2200u) return sy;
    return cur;
}

static inline double era_economy_current_multiplier() {
    return era_economy_multiplier(era_economy_read_live_year());
}

// Effective active currency display/input multiplier unifying modern (2024/25+) and classic (<2024):
//   - Modern profiles (start_year >= 2024): base_modern_mult (e.g. 2.80x) — 100% unchanged!
//   - Classic profiles (start_year < 2024): E(cur_year) if DynamicEconomy=1, else 1.00x!
static inline double era_economy_effective_currency_mult_pure(uint16_t start_year,
                                                              uint16_t cur_year,
                                                              bool     modern_formats,
                                                              double   modern_curr_mult,
                                                              bool     curr_scale_enabled,
                                                              bool     dyn_econ_enabled,
                                                              double   cap_mult) {
    if (modern_formats || start_year >= 2024u) {
        return (curr_scale_enabled && modern_curr_mult > 0.0) ? modern_curr_mult : 1.0;
    }
    return era_economy_curve_pure(start_year, cur_year, dyn_econ_enabled, cap_mult);
}

// =============================================================================
// 4. INI Loader & Live Profile/Year Refresh Hooks
// =============================================================================
static void era_economy_load_ini() {
    if (g_era_econ_inited) return;
    g_era_econ_inited = true;

    if (GetEnvironmentVariableA("FM2006_NO_DYNAMIC_ECONOMY", nullptr, 0) > 0) {
        g_era_econ_cfg.dynamic_economy = false;
        log_newgame_diag("EraEconomy (Module 49): disabled by FM2006_NO_DYNAMIC_ECONOMY");
        return;
    }

    char ini_path[MAX_PATH] = {};
    if (GetModuleFileNameA(nullptr, ini_path, MAX_PATH) > 0) {
        char* slash = strrchr(ini_path, '\\');
        if (slash) strcpy(slash + 1, "fm2006_speedup.ini");
        else strcpy(ini_path, "fm2006_speedup.ini");
        g_era_econ_cfg.dynamic_economy =
            (GetPrivateProfileIntA("MultiEra", "DynamicEconomy", 1, ini_path) != 0);
        char cbuf[64] = {};
        GetPrivateProfileStringA("MultiEra", "EconomyCapMult", "3.5", cbuf, sizeof(cbuf), ini_path);
        double cap = atof(cbuf);
        if (cap < 1.0 || cap > 6.0) cap = 3.5;
        g_era_econ_cfg.cap_mult = cap;
    }
    log_newgame_diag("EraEconomy (Module 49): initialized (DynamicEconomy=%d EconomyCapMult=%.2fx start_year=%u)",
                     g_era_econ_cfg.dynamic_economy ? 1 : 0,
                     g_era_econ_cfg.cap_mult,
                     static_cast<unsigned>(era_start_year()));
}

static void era_economy_on_profile_changed_live() {
    g_era_econ_last_sync_year = 0u;
    if (!g_in_fm2006_host) return;
    currency_scale_refresh_active_live("era_profile_switch");
    g_era_econ_sync_ticks.fetch_add(1u, std::memory_order_relaxed);
}

static void era_economy_on_year_tick_live(uint16_t cur_year) {
    if (!g_in_fm2006_host || era_start_year() >= 2024u) return;
    if (cur_year < era_start_year() || cur_year > 2200u) return;
    if (cur_year == g_era_econ_last_sync_year) return;
    g_era_econ_last_sync_year = cur_year;
    currency_scale_refresh_active_live("era_year_tick");
    g_era_econ_sync_ticks.fetch_add(1u, std::memory_order_relaxed);
    log_newgame_diag("ERA_ECONOMY_TICK: era=%s cur_year=%u E(year)=%.3fx (DynamicEconomy=%d cap=%.2fx)",
                     g_era.profile_id, static_cast<unsigned>(cur_year),
                     era_economy_multiplier(cur_year),
                     g_era_econ_cfg.dynamic_economy ? 1 : 0,
                     g_era_econ_cfg.cap_mult);
}
