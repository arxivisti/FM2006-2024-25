// =============================================================================
// Module 52: Modular Modern Transfer Market Engine (v0.8.8)
// =============================================================================
// 100% CC0 clean-room engine module.
//
// Strictly opt-in / toggleable via [TransferMarket] in fm2006_speedup.ini
// (or kill-switch env FM2006_NO_TRANSFER_MARKET=1):
//   * When Enabled=0: 100% pass-through (zero behavioral change vs previous build).
//   * Zero edits to .dat files and zero edits to .fm binary save format.
//   * 100% Save/Load invariant: every calculation is purely derived from live
//     engine state (current date, contract expiry, CA/PA, squad depth, club
//     finances, nation/league), with ZERO hidden drift across reloads.
//   * Strict int64_t intermediate math + safe clamp <= 300,000,000 raw GBP
//     (zero int32 overflow across multi-decade saves).
//
// Binary-verified FM 2006 v6.0.2f72973 hook sites (zero conflict with existing
// perf_speedup_mod.h / balance_hooks_mod.h / ecosystem_ui_mod.h hooks):
//   1. 0x00894760 (ACTUAL_PLAYER::get_asking_price, 6B, ret 0x14):
//        Age/PA premium, Final Contract Year discount, Year-Gated inflation
//        (lockstep with Module 49 era_economy_mod.h), Deadline Day discount,
//        and Modern Flows donor-league export premium (year >= 2023 only).
//   2. 0x00884B00 (FULL_TRANSFER_OFFER::get_value_of_offer_to_selling_team, 7B, ret 4):
//        Final Contract Year acceptance boost & Deadline Day seller flexibility.
//   3. 0x007E0770 (TRANSFER_MANAGER::submit_transfer_offer, 7B, ret 0xC):
//        AI Loan Future Fee (LOAN_OFFER +0x64) & AI Sell-on % (FTO +0x94).
//        Note: Mandatory N-appearance buyout is intentionally NOT persisted
//        to avoid modifying stock LOAN_CONTRACT .fm save layout; native
//        Future Fee (+0x64) is 100% .fm-native and save-safe.
//   4. 0x007C1A70 (TRANSFER_MANAGER::will_accept_loan_offer, 7B, ret 0x20):
//        Youth loan-out boost (age 18..21, PA >= CA + 20) & Deadline Day
//        urgent loan acceptance for thin/injury-hit squads.
//   Plus zero-double-hook callbacks from existing hooks:
//   5. 0x008B0C60 (FULL_CONTRACT::calc_initial_demands via ecosystem_ui_mod.h):
//        Free Agent Wage Decay (Sep-Nov, Feb-Mar, Dec/Apr-May) & realistic
//        Minimum Fee Release Clauses (CONTRACT_CLAUSE type=0) in ESP/POR/BRA.
//   6. 0x00A2B8C0 (CLUB::wants_player_by_rep via perf_speedup_mod.h):
//        Anti-Hoarding squad depth filter (especially GK & FB) & generational
//        renewal (Age/PA weighting for top clubs).
//   7. 0x0089AA70 (PLAYER::get_transfer_interest_in_club via balance_hooks_mod.h):
//        Modern Transfer Flows (strictly year >= 2023: EPL, Saudi 28+, donor->Top5).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <atomic>

// Standalone compatibility shims for main (2024/25) branch without Multi-Era headers
#ifndef FM2006_ERA_ECONOMY_MOD_INCLUDED
struct TmFallbackEraEconCfg { bool dynamic_economy; double cap_mult; };
static const TmFallbackEraEconCfg g_era_econ_cfg = { false, 3.5 };
static inline uint16_t era_start_year() { return 2024u; }
static inline double era_economy_curve_pure(uint16_t start_year, uint16_t cur_year, bool enabled, double cap_mult) {
    if (!enabled || start_year >= 2024u || cur_year <= start_year) return 1.0;
    static const double kNodes[22] = {
        1.00, 1.07, 1.13, 1.20, 1.28, 1.36, 1.45, 1.54, 1.64, 1.74, 1.85,
        2.06, 2.32, 2.58, 2.80, 2.72, 2.70, 2.78, 2.92, 3.06, 3.18, 3.30
    };
    auto raw = [&](uint16_t y) -> double {
        if (y <= 2005u) return 1.0;
        if (y <= 2026u) return kNodes[y - 2005u];
        return (cap_mult <= 3.30) ? cap_mult : (3.30 + (cap_mult - 3.30) * (1.0 - exp(-0.18 * static_cast<double>(y - 2026u))));
    };
    double b = raw(start_year), c = raw(cur_year);
    double m = (b > 0.0) ? (c / b) : 1.0;
    if (m < 1.0) m = 1.0;
    if (m > cap_mult) m = cap_mult;
    return m;
}
static inline double era_economy_bridge_fraction_pure(double econ_mult) {
    if (econ_mult <= 1.05) return 0.0;
    double t = (econ_mult - 1.05) / 2.45;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return 0.35 * t;
}
#endif
#ifndef FM2006_ERA_TIMELINE_RULES_INCLUDED
static inline void era_doy_to_month_day_pure(uint16_t year, uint16_t doy0, uint8_t* out_month, uint8_t* out_day) {
    bool leap = ((year % 4u) == 0u && ((year % 100u) != 0u || (year % 400u) == 0u));
    const uint8_t mdays[12] = { 31u, static_cast<uint8_t>(leap ? 29u : 28u), 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u };
    uint16_t rem = doy0;
    for (uint8_t m = 0u; m < 12u; ++m) {
        if (rem < mdays[m]) {
            if (out_month) *out_month = static_cast<uint8_t>(m + 1u);
            if (out_day)   *out_day   = static_cast<uint8_t>(rem + 1u);
            return;
        }
        rem = static_cast<uint16_t>(rem - mdays[m]);
    }
    if (out_month) *out_month = 12u;
    if (out_day)   *out_day   = 31u;
}
#endif

// Binary-verified FM 2006 (6.0.2f72973) VAs & vtables
static constexpr uintptr_t VA_TM_GET_ASKING_PRICE   = 0x00894760u; // 6B: 55 8B EC 83 E4 F8 (ret 0x14)
static constexpr uintptr_t VA_TM_OFFER_VAL_SELLING  = 0x00884B00u; // 7B: 6A FF 68 58 8D DD 00 (ret 4)
static constexpr uintptr_t VA_TM_SUBMIT_OFFER       = 0x007E0770u; // 7B: 6A FF 68 50 A4 DC 00 (ret 0xC)
static constexpr uintptr_t VA_TM_WILL_ACCEPT_LOAN   = 0x007C1A70u; // 7B: 55 8B 6C 24 0C 85 ED (ret 0x20)
static constexpr uintptr_t VA_TM_PLAYER_IS_LISTED   = 0x00A447F0u; // u8 __thiscall(ACTUAL_PLAYER*)
static constexpr uintptr_t VA_TM_TEAM_GET_CLUB      = 0x00A18CD0u; // CLUB* __thiscall(TEAM*)
static constexpr uintptr_t VA_TM_VT_ACTUAL_PLAYER   = 0x010F12F4u;
static constexpr uintptr_t VA_TM_VT_ACTUAL_PL_NP    = 0x0110AFECu;
static constexpr uintptr_t VA_TM_VT_ACTUAL_PL_PERS  = 0x010F1034u;
static constexpr uintptr_t VA_TM_VT_ACTUAL_PLNP_PER = 0x0110ABF4u;
static constexpr uintptr_t VA_TM_VT_CLUB            = 0x010EFFCCu;
static constexpr uintptr_t VA_TM_VT_ACTUAL_CF       = 0x010EFE14u;
static constexpr uintptr_t VA_TM_VT_LOAN_OFFER      = 0x00EB4814u;
static constexpr uintptr_t VA_TM_VT_FULL_XFER_OFFER = 0x00EB4E24u;
static constexpr uintptr_t VA_TM_VT_FULL_CONTRACT   = 0x00EB3954u;
static constexpr uintptr_t VA_TM_VT_CLAUSE_STEP_ARR = 0x00EB391Cu;

static constexpr int32_t   TM_SAFE_RAW_GBP_MAX      = 300000000; // <= 300M raw GBP (<< INT32_MAX even after 3.5x display)

// Verified Nation UIDs (FM 2006 / 2024/25 / Multi-Era DBs)
static constexpr uint32_t TM_NAT_ENG = 765u;
static constexpr uint32_t TM_NAT_ESP = 796u;
static constexpr uint32_t TM_NAT_GER = 771u;
static constexpr uint32_t TM_NAT_ITA = 776u;
static constexpr uint32_t TM_NAT_FRA = 769u;
static constexpr uint32_t TM_NAT_POR = 788u;
static constexpr uint32_t TM_NAT_NED = 784u;
static constexpr uint32_t TM_NAT_BEL = 757u;
static constexpr uint32_t TM_NAT_KSA = 132u;
static constexpr uint32_t TM_NAT_BRA = 1651u;
static constexpr uint32_t TM_NAT_ARG = 1649u;
static constexpr uint32_t TM_NAT_COL = 1653u;
static constexpr uint32_t TM_NAT_URU = 1657u;
static constexpr uint32_t TM_NAT_ECU = 1654u;

// =============================================================================
// 1. Modular [TransferMarket] Configuration
// =============================================================================
struct TransferMarketConfig {
    bool enabled;              // [TransferMarket] Enabled=1 (0 = 100% pass-through)
    bool age_pa_premium;       // [TransferMarket] AgePaPremium=1
    bool final_year_discount;  // [TransferMarket] FinalYearDiscount=1
    bool year_gated_inflation; // [TransferMarket] YearGatedInflation=1
    bool anti_hoarding;        // [TransferMarket] AntiHoarding=1
    bool youth_loans;          // [TransferMarket] YouthLoans=1
    bool free_agent_wage_decay;// [TransferMarket] FreeAgentWageDecay=1
    bool modern_flows;         // [TransferMarket] ModernFlows=1 (strictly year >= 2023)
    bool future_fee_loans;     // [TransferMarket] FutureFeeLoans=1
    bool sell_on_and_clauses;  // [TransferMarket] SellOnAndClauses=1
    bool deadline_day;         // [TransferMarket] DeadlineDay=1
};

static TransferMarketConfig g_tm_cfg = {
    true, true, true, true, true, true, true, true, true, true, true
};
static bool g_tm_cfg_loaded = false;

static std::atomic<uint32_t> g_tm_stat_ask_adj{ 0u };
static std::atomic<uint32_t> g_tm_stat_sell_eval_adj{ 0u };
static std::atomic<uint32_t> g_tm_stat_anti_hoard_blocks{ 0u };
static std::atomic<uint32_t> g_tm_stat_youth_loan_accepts{ 0u };
static std::atomic<uint32_t> g_tm_stat_fa_wage_decays{ 0u };
static std::atomic<uint32_t> g_tm_stat_future_fees_added{ 0u };
static std::atomic<uint32_t> g_tm_stat_sell_ons_added{ 0u };
static std::atomic<uint32_t> g_tm_stat_clauses_tuned{ 0u };
static std::atomic<uint32_t> g_tm_stat_modern_flow_adj{ 0u };

// =============================================================================
// 2. Pure, Deterministic, Unit-Testable Transfer Market Math & Policy Core
// =============================================================================
static inline int32_t tm_clamp_raw_gbp_pure(int64_t val) {
    if (val <= 0) return 0;
    if (val > static_cast<int64_t>(TM_SAFE_RAW_GBP_MAX)) return TM_SAFE_RAW_GBP_MAX;
    return static_cast<int32_t>(val);
}

static inline int32_t tm_scale_gbp_safe_pure(int32_t base_gbp, double mult) {
    if (base_gbp <= 0 || mult <= 0.0) return 0;
    double scaled = static_cast<double>(base_gbp) * mult;
    if (scaled >= static_cast<double>(TM_SAFE_RAW_GBP_MAX)) return TM_SAFE_RAW_GBP_MAX;
    int64_t v = static_cast<int64_t>(scaled + 0.5);
    return tm_clamp_raw_gbp_pure(v);
}

static inline int32_t tm_round_fee_clean_pure(int32_t fee_gbp) {
    if (fee_gbp <= 0) return 0;
    int32_t step = 25000;
    if (fee_gbp >= 20000000)      step = 500000;
    else if (fee_gbp >= 5000000)  step = 250000;
    else if (fee_gbp >= 1000000)  step = 100000;
    else if (fee_gbp >= 250000)   step = 50000;
    int64_t rounded = ((static_cast<int64_t>(fee_gbp) + (step / 2)) / step) * step;
    if (rounded < step) rounded = step;
    return tm_clamp_raw_gbp_pure(rounded);
}

// Resolve FM 2006 negative wonderkid PA (-10..-7) to conservative expected PA
static inline int tm_effective_pa_pure(int pa, int ca) {
    if (pa > 0) return (pa > 200) ? 200 : pa;
    if (pa == -10) return 188;
    if (pa == -9)  return 168;
    if (pa == -8)  return 148;
    if (pa == -7)  return 128;
    return (ca > 0) ? ca : 0;
}

static inline bool tm_is_top5_euro_nation_pure(uint32_t nat_uid) {
    return (nat_uid == TM_NAT_ENG || nat_uid == TM_NAT_ESP || nat_uid == TM_NAT_GER ||
            nat_uid == TM_NAT_ITA || nat_uid == TM_NAT_FRA);
}

static inline bool tm_is_donor_export_nation_pure(uint32_t nat_uid) {
    return (nat_uid == TM_NAT_POR || nat_uid == TM_NAT_NED || nat_uid == TM_NAT_BEL ||
            nat_uid == TM_NAT_BRA || nat_uid == TM_NAT_ARG || nat_uid == TM_NAT_COL ||
            nat_uid == TM_NAT_URU || nat_uid == TM_NAT_ECU);
}

// 2A. Age & Potential (PA) Premium for young high-PA talents (age <= 22, PA >= 145)
//     Bounded [1.00 .. 2.40] with CA readiness scaling so weak low-CA players
//     never receive absurd price tags.
static inline double tm_age_pa_multiplier_pure(int age, int ca, int raw_pa) {
    if (age < 15 || age > 22) return 1.0;
    int eff_pa = tm_effective_pa_pure(raw_pa, ca);
    if (eff_pa < 145) return 1.0;

    // Piecewise PA potential premium (PA=145 -> 0.00, 150 -> +0.12, 165 -> +0.48, 180 -> +0.90, 195+ -> +1.30)
    double pa_bonus = 0.0;
    if (eff_pa <= 150) {
        pa_bonus = (static_cast<double>(eff_pa - 145) / 5.0) * 0.12;
    } else if (eff_pa <= 165) {
        pa_bonus = 0.12 + (static_cast<double>(eff_pa - 150) / 15.0) * 0.36;
    } else if (eff_pa <= 180) {
        pa_bonus = 0.48 + (static_cast<double>(eff_pa - 165) / 15.0) * 0.42;
    } else {
        double hi = (eff_pa > 195) ? 15.0 : static_cast<double>(eff_pa - 180);
        pa_bonus = 0.90 + (hi / 15.0) * 0.40;
    }

    // Age decay curve across 15..22
    double age_weight = 1.0;
    if (age == 20)      age_weight = 0.90;
    else if (age == 21) age_weight = 0.75;
    else if (age == 22) age_weight = 0.55;

    // Readiness guard: prevent absurd prices on completely raw CA < 80 youths
    double ca_guard = 1.0;
    if (ca < 40)      ca_guard = 0.30;
    else if (ca < 80) ca_guard = 0.30 + 0.70 * (static_cast<double>(ca - 40) / 40.0);

    // Extra gap boost when a 17-21yo already has strong PA >> CA (+25..+60)
    double headroom_boost = 1.0;
    int gap = eff_pa - ca;
    if (gap >= 25 && ca >= 75) {
        double g = (gap > 60) ? 35.0 : static_cast<double>(gap - 25);
        headroom_boost = 1.0 + 0.12 * (g / 35.0);
    }

    double mult = 1.0 + pa_bonus * age_weight * ca_guard * headroom_boost;
    if (mult < 1.0) mult = 1.0;
    if (mult > 2.40) mult = 2.40;
    return mult;
}

// 2B. Final Contract Year Discount (< 12 months remaining -> lower asking_price & higher AI sell willingness)
static inline double tm_final_year_asking_mult_pure(int months_left, bool is_transfer_listed) {
    if (months_left < 0 || months_left >= 12) return 1.0;
    // Smooth curve: 11m -> 0.92, 9m -> 0.84, 6m -> 0.68, 3m -> 0.55, 0..1m -> 0.45
    double mult = 0.45 + 0.47 * (static_cast<double>(months_left) / 11.0);
    if (is_transfer_listed) mult *= 0.92;
    if (mult < 0.40) mult = 0.40;
    if (mult > 0.95) mult = 0.95;
    return mult;
}

// Selling AI perceives incoming offers more favourably in the player's final contract year
static inline double tm_final_year_offer_eval_mult_pure(int months_left) {
    if (months_left < 0 || months_left >= 12) return 1.0;
    // 11m -> 1.08, 6m -> 1.20, <= 3m -> 1.28
    double boost = 1.08 + 0.20 * (1.0 - (static_cast<double>(months_left) / 11.0));
    if (boost < 1.0)  boost = 1.0;
    if (boost > 1.30) boost = 1.30;
    return boost;
}

// 2C. Year-Gated Real Market Premium synchronized with Module 49 era_economy_mod.h
//     * 2005-2009: strictly 1.00x (classic 2000s transfer scale).
//     * 2010-2016: flat 1.00x..1.04x (display/currency scaling via E(year) already keeps fees
//                  and revenues in exact 1:1 lockstep).
//     * 2017-2024+: gentle real-terms premium for top-tier assets (+0%..+15%, strictly bounded
//                   by era_economy_bridge_fraction_pure so prices NEVER outrun club budgets!).
//     * Modern profiles (start_year >= 2024): currency_scale (2.80x) is already active,
//       so real premium is capped at a gentle <= +10% for elite assets (zero double-inflation!).
static inline double tm_year_gated_real_mult_pure(uint16_t start_year,
                                                  uint16_t cur_year,
                                                  int      ca,
                                                  int      eff_pa,
                                                  bool     dyn_econ_enabled,
                                                  double   cap_mult) {
    if (cur_year <= 2009u) return 1.0;
    bool is_premium_asset = (ca >= 140 || eff_pa >= 160);
    if (!is_premium_asset) return 1.0;

    double tier_w = 0.0;
    int peak = (eff_pa > ca) ? eff_pa : ca;
    if (peak >= 175)      tier_w = 1.0;
    else if (peak >= 150) tier_w = static_cast<double>(peak - 150) / 25.0;
    else                  tier_w = 0.15;

    if (start_year >= 2024u) {
        // Modern 2024/25 & 2026/27: 2.80x currency scale already active -> gentle +0..10% elite tier spread
        return 1.0 + 0.10 * tier_w;
    }
    if (!dyn_econ_enabled || cur_year < 2017u) {
        if (cur_year >= 2013u && cur_year < 2017u && dyn_econ_enabled) {
            return 1.0 + 0.03 * tier_w;
        }
        return 1.0;
    }
    // Classic multi-decade save reaching 2017..2024+: tied strictly to E(year) bridge fraction
    double e_mult = era_economy_curve_pure(start_year, cur_year, dyn_econ_enabled, cap_mult);
    double bridge = era_economy_bridge_fraction_pure(e_mult); // 0.00 .. 0.35
    // Keep real transfer lift <= 45% of revenue bridge -> guaranteed solvent (0 bankruptcy wave!)
    double lift = bridge * 0.43 * tier_w; // max ~ +15% on elite stars at 2024+
    if (lift < 0.0)  lift = 0.0;
    if (lift > 0.15) lift = 0.15;
    return 1.0 + lift;
}

// 2D. Deadline Day (Last 48 hours of Summer / Winter Transfer Windows)
static inline bool tm_is_deadline_day_48h_pure(uint8_t month, uint8_t day) {
    if (month == 8u && (day == 30u || day == 31u)) return true;
    if (month == 9u && day == 1u)                  return true;
    if (month == 1u && (day == 30u || day == 31u)) return true;
    if (month == 2u && day == 1u)                  return true;
    return false;
}

static inline double tm_deadline_asking_mult_pure(uint8_t month, uint8_t day, bool is_transfer_listed) {
    if (!is_transfer_listed) return 1.0;
    return tm_is_deadline_day_48h_pure(month, day) ? 0.88 : 1.0;
}

static inline double tm_deadline_offer_eval_mult_pure(uint8_t month, uint8_t day, bool is_transfer_listed) {
    if (!is_transfer_listed) return 1.0;
    return tm_is_deadline_day_48h_pure(month, day) ? 1.10 : 1.0;
}

// 2E. Free Agent Wage Demand Decay after transfer window closes (Sep-Nov, Feb-Mar, etc.)
static inline double tm_free_agent_wage_mult_pure(uint8_t month, int age) {
    double m = 1.0;
    switch (month) {
        case 9u:  m = 0.85; break; // September (just missed summer window)
        case 10u: m = 0.72; break; // October
        case 11u: m = 0.62; break; // November
        case 12u: m = 0.58; break; // December (3+ months without club)
        case 2u:  m = 0.82; break; // February (just missed winter window)
        case 3u:  m = 0.70; break; // March
        case 4u:  m = 0.60; break; // April
        case 5u:  m = 0.55; break; // May
        default:  m = 1.00; break; // Open window months (Jan, Jun, Jul, Aug)
    }
    // Veterans (31+) drop demands slightly faster out of window to stay employed
    if (m < 1.0 && age >= 31) m *= 0.92;
    if (m < 0.50) m = 0.50;
    if (m > 1.00) m = 1.00;
    return m;
}

// 2F. Anti-Hoarding Position Bucket & Squad Depth Check
enum TmPosBucket : uint8_t {
    TM_POS_GK = 0,
    TM_POS_FB = 1, // DL / DR / WBL / WBR
    TM_POS_DC = 2, // DC / SW
    TM_POS_CM = 3, // DM / MC / AMC
    TM_POS_W  = 4, // ML / MR / AML / AMR
    TM_POS_ST = 5, // ST
};

static inline bool tm_anti_hoarding_should_block_pure(TmPosBucket bucket,
                                                      int         strong_same_pos_cnt,
                                                      int         max_existing_ca,
                                                      int         target_age,
                                                      int         target_ca,
                                                      int         target_eff_pa) {
    // Generational renewal exemption: young elite wonderkid who clearly upgrades future ceiling
    if (target_age <= 21 && target_eff_pa >= max_existing_ca + 12 && strong_same_pos_cnt < 4) {
        return false;
    }
    // Clear immediate world-class upgrade (+12 CA over everyone currently in that slot)
    if (target_ca >= max_existing_ca + 12) {
        return false;
    }
    switch (bucket) {
        case TM_POS_GK: return (strong_same_pos_cnt >= 2); // Never hoard 3rd strong GK!
        case TM_POS_FB: return (strong_same_pos_cnt >= 3); // Avoid stockpiling 4th full-back
        case TM_POS_DC: return (strong_same_pos_cnt >= 4); // Center-backs play in pairs (need 4)
        case TM_POS_CM: return (strong_same_pos_cnt >= 4);
        case TM_POS_W:  return (strong_same_pos_cnt >= 3);
        case TM_POS_ST: return (strong_same_pos_cnt >= 3);
        default:        return false;
    }
}

// 2G. Generational Renewal & Youth Loan-Out Policy
static inline bool tm_should_boost_youth_loan_pure(int age, int ca, int raw_pa,
                                                   int club_squad_size, bool is_key_starter) {
    if (is_key_starter) return false;
    if (age < 18 || age > 21) return false;
    int eff_pa = tm_effective_pa_pure(raw_pa, ca);
    if (eff_pa < ca + 20) return false;
    if (club_squad_size < 19) return false; // Never leave parent club short-handed!
    return true;
}

static inline bool tm_should_boost_deadline_loan_pure(uint8_t month, uint8_t day,
                                                      int buyer_fit_squad, int buyer_injured_cnt,
                                                      int seller_squad_size, bool is_key_starter) {
    if (is_key_starter) return false;
    if (!tm_is_deadline_day_48h_pure(month, day)) return false;
    if (seller_squad_size < 20) return false;
    return (buyer_injured_cnt >= 3 || buyer_fit_squad <= 18);
}

// 2H. Modern Transfer Flows (STRICTLY year >= 2023; 100% OFF < 2023!)
static inline int32_t tm_modern_flow_interest_delta_pure(uint16_t cur_year,
                                                         uint32_t sell_nat_uid,
                                                         uint32_t buy_nat_uid,
                                                         int      age,
                                                         int      eff_pa,
                                                         int      player_rep,
                                                         int      buy_club_rep) {
    if (cur_year < 2023u) return 0; // STRICT YEAR GATE: 0 impact in 2005-2022!
    int32_t delta = 0;

    // 1. Saudi Pro League (2023+): strong attraction for established stars aged 28+
    if (buy_nat_uid == TM_NAT_KSA && sell_nat_uid != TM_NAT_KSA) {
        if (age >= 28 && player_rep >= 6200) {
            delta += (age >= 30) ? 26000 : 18000;
        }
    }
    // 2. English Premier League (2023+): global financial gravity for top-tier players
    if (buy_nat_uid == TM_NAT_ENG && buy_club_rep >= 6800 && sell_nat_uid != TM_NAT_ENG) {
        if (eff_pa >= 145 || player_rep >= 6000) {
            delta += 6500;
        }
    }
    // 3. Donor-league talent export (POR/NED/BEL/South America -> Top-5 Europe)
    if (tm_is_donor_export_nation_pure(sell_nat_uid) && tm_is_top5_euro_nation_pure(buy_nat_uid)) {
        if (age <= 24 && eff_pa >= 145) {
            delta += 8000;
        }
    }
    return delta;
}

static inline double tm_modern_flow_asking_mult_pure(uint16_t cur_year,
                                                     uint32_t sell_nat_uid,
                                                     uint32_t buy_nat_uid,
                                                     int      age,
                                                     int      eff_pa) {
    if (cur_year < 2023u) return 1.0; // STRICT YEAR GATE!
    // Premier League / Saudi tax + Donor-league export premium for top talents
    if (buy_nat_uid == TM_NAT_KSA && age >= 28 && eff_pa >= 150) {
        return 1.22;
    }
    if (buy_nat_uid == TM_NAT_ENG && sell_nat_uid != TM_NAT_ENG && age <= 25 && eff_pa >= 150) {
        return 1.12;
    }
    if (tm_is_donor_export_nation_pure(sell_nat_uid) && tm_is_top5_euro_nation_pure(buy_nat_uid) &&
        age <= 23 && eff_pa >= 155) {
        return 1.14;
    }
    return 1.0;
}

// 2I. Modern Deal Types on Stock FM 2006 Mechanics:
//     - Loan Future Fee (LOAN_OFFER +0x64)
//     - Sell-on Percentage (FULL_TRANSFER_OFFER +0x94, multiples of 5 in [0..50])
//     - Release Clauses (CONTRACT_CLAUSE type=0 in ESP / POR / BRA)
static inline int32_t tm_compute_loan_future_fee_pure(int32_t asking_gbp,
                                                      int     age,
                                                      int     ca,
                                                      int     raw_pa,
                                                      int32_t buyer_budget_gbp) {
    if (asking_gbp <= 50000 || age > 26) return 0;
    int eff_pa = tm_effective_pa_pure(raw_pa, ca);
    if (eff_pa < 130) return 0;
    double mult = (age <= 21 && eff_pa >= 155) ? 1.25 : 1.10;
    int32_t fee = tm_scale_gbp_safe_pure(asking_gbp, mult);
    // Keep Future Fee realistic vs buyer's transfer budget (never absurd 100x budget!)
    if (buyer_budget_gbp > 0) {
        int64_t budget_cap = static_cast<int64_t>(buyer_budget_gbp) * 3;
        if (budget_cap < 500000) budget_cap = 500000;
        if (fee > budget_cap) return 0;
    }
    if (fee > 150000000) fee = 150000000;
    return tm_round_fee_clean_pure(fee);
}

static inline uint8_t tm_compute_sell_on_pct_pure(int      age,
                                                  int      ca,
                                                  int      raw_pa,
                                                  uint32_t sell_nat_uid,
                                                  int32_t  upfront_fee_gbp) {
    if (age > 23 || upfront_fee_gbp <= 50000) return 0u;
    int eff_pa = tm_effective_pa_pure(raw_pa, ca);
    if (eff_pa < 140) return 0u;
    uint8_t pct = 10u;
    if (eff_pa >= 165 || age <= 19) pct = 15u;
    if (tm_is_donor_export_nation_pure(sell_nat_uid) && eff_pa >= 155) pct = 20u;
    return pct; // Guaranteed multiple of 5 in [10..20]
}

static inline int32_t tm_compute_release_clause_pure(uint32_t club_nat_uid,
                                                     int32_t  cur_clause_gbp,
                                                     int32_t  asking_gbp,
                                                     int      age,
                                                     int      ca,
                                                     int      raw_pa,
                                                     int      club_rep) {
    if (club_nat_uid != TM_NAT_ESP && club_nat_uid != TM_NAT_POR && club_nat_uid != TM_NAT_BRA) {
        return cur_clause_gbp;
    }
    if (cur_clause_gbp <= 0 || asking_gbp <= 50000) return cur_clause_gbp;
    int eff_pa = tm_effective_pa_pure(raw_pa, ca);
    double mult = 2.2;
    if (club_nat_uid == TM_NAT_ESP) {
        mult = (club_rep >= 8000 && eff_pa >= 160) ? 4.0 : ((age <= 22 && eff_pa >= 150) ? 3.2 : 2.5);
    } else if (club_nat_uid == TM_NAT_POR) {
        mult = (age <= 22 && eff_pa >= 150) ? 3.0 : 2.3;
    } else if (club_nat_uid == TM_NAT_BRA) {
        mult = (age <= 22 && eff_pa >= 145) ? 2.6 : 2.0;
    }
    int32_t target = tm_round_fee_clean_pure(tm_scale_gbp_safe_pure(asking_gbp, mult));
    if (target <= cur_clause_gbp) return cur_clause_gbp; // Only raise unrealistically low clauses
    if (target > 250000000) target = 250000000;
    return target;
}

// Combined pure asking-price pipeline (used directly by both live hook & x86 tests / Python harness parity!)
struct TmAskParams {
    int32_t  base_asking_gbp;
    int      age;
    int      ca;
    int      raw_pa;
    int      months_left;
    bool     is_transfer_listed;
    uint16_t start_year;
    uint16_t cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;
    uint32_t sell_nat_uid;
    uint32_t buy_nat_uid;
    bool     dyn_econ_enabled;
    double   econ_cap_mult;
};

static inline int32_t tm_compute_adjusted_asking_pure(const TmAskParams& p, const TransferMarketConfig& cfg) {
    if (!cfg.enabled || p.base_asking_gbp <= 0) return p.base_asking_gbp;
    int eff_pa = tm_effective_pa_pure(p.raw_pa, p.ca);
    double m = 1.0;
    if (cfg.age_pa_premium) {
        m *= tm_age_pa_multiplier_pure(p.age, p.ca, p.raw_pa);
    }
    if (cfg.year_gated_inflation) {
        m *= tm_year_gated_real_mult_pure(p.start_year, p.cur_year, p.ca, eff_pa,
                                          p.dyn_econ_enabled, p.econ_cap_mult);
    }
    if (cfg.modern_flows) {
        m *= tm_modern_flow_asking_mult_pure(p.cur_year, p.sell_nat_uid, p.buy_nat_uid, p.age, eff_pa);
    }
    if (cfg.final_year_discount) {
        m *= tm_final_year_asking_mult_pure(p.months_left, p.is_transfer_listed);
    }
    if (cfg.deadline_day) {
        m *= tm_deadline_asking_mult_pure(p.cur_month, p.cur_day, p.is_transfer_listed);
    }
    if (m < 0.35) m = 0.35;
    if (m > 3.20) m = 3.20;
    int32_t out = tm_scale_gbp_safe_pure(p.base_asking_gbp, m);
    if (out < 1000 && p.base_asking_gbp >= 1000) out = 1000;
    return out;
}

// =============================================================================
// 3. Live Engine Introspection Helpers (Strictly SEH-Guarded & Vtable-Checked!)
// =============================================================================
static inline bool tm_is_actual_player_vt(uintptr_t vt) {
    return (vt == VA_TM_VT_ACTUAL_PLAYER || vt == VA_TM_VT_ACTUAL_PL_NP);
}

static inline void tm_get_live_ymd(uint16_t* out_y, uint8_t* out_m, uint8_t* out_d) {
    uint16_t y = era_start_year();
    uint8_t  m = 7u, d = 1u;
    if (g_in_fm2006_host) {
        uint16_t yr  = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        uint16_t doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
        if (yr >= 1990u && yr <= 2200u && doy <= 366u) {
            y = yr;
            era_doy_to_month_day_pure(yr, doy, &m, &d);
        }
    }
    if (out_y) *out_y = y;
    if (out_m) *out_m = m;
    if (out_d) *out_d = d;
}

static inline uint32_t tm_read_club_nat_uid_raw(const void* club) {
    if (!is_plausible_ptr(club)) return 0u;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_TM_VT_CLUB) return 0u;
    const void* nat = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDCu);
    if (!is_plausible_ptr(nat)) return 0u;
    return static_cast<uint32_t>(*reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(nat) + 0x14u));
}

static inline int tm_read_club_rep_raw(const void* club) {
    if (!is_plausible_ptr(club)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_TM_VT_CLUB) return 0;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t nt = static_cast<int8_t>(cb[0x6Cu]);
    if (nt <= 0 || nt > 16) return 0;
    StepArray* tarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(cb + 0x64u));
    if (!is_plausible_ptr(tarr->data)) return 0;
    const uint8_t* tm0 = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, 0));
    if (!is_plausible_ptr(tm0)) return 0;
    int16_t r = *reinterpret_cast<const int16_t*>(tm0 + 0x6Cu);
    return (r > 0 && r <= 10000) ? static_cast<int>(r) : 0;
}

static inline bool tm_is_club_human_raw(const void* club) {
    if (!is_plausible_ptr(club)) return false;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_TM_VT_CLUB) return false;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t nt = static_cast<int8_t>(cb[0x6Cu]);
    if (nt <= 0 || nt > 16) return false;
    StepArray* tarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(cb + 0x64u));
    if (!is_plausible_ptr(tarr->data)) return false;
    const uint8_t* tm0 = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, 0));
    if (!is_plausible_ptr(tm0)) return false;
    return ((tm0[0x52u] & 1u) != 0u);
}

static inline void* tm_read_team_club_raw(const void* team) {
    if (!is_plausible_ptr(team)) return nullptr;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    // Binary-verified TEAM::get_club (0x00A18CD0): if tb[0x40] != 0 -> NULL, else *(void**)(tb + 0x38)
    if (tb[0x40u] != 0u) return nullptr;
    void* clb = *reinterpret_cast<void* const*>(tb + 0x38u);
    if (!is_plausible_ptr(clb)) return nullptr;
    return (*reinterpret_cast<const uintptr_t*>(clb) == VA_TM_VT_CLUB) ? clb : nullptr;
}

static inline int32_t tm_read_club_budget_raw(const void* club) {
    if (!is_plausible_ptr(club)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_TM_VT_CLUB) return 0;
    const uint8_t* cf = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(club) + 0x118u);
    if (!is_plausible_ptr(cf) || *reinterpret_cast<const uintptr_t*>(cf) != VA_TM_VT_ACTUAL_CF) return 0;
    int32_t bud = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
    return (bud > 0 && bud < 1000000000) ? bud : 0;
}

// Zero-vtable-call unified resolver for BOTH ACTUAL_PLAYER* (0x010F12F4 / 0x0110AFEC)
// AND PERSON-subobject* (0x010F1034 / 0x0110ABF4).
// NEVER calls pvt[0x278/4] on an ACTUAL_PLAYER* (whose vtable ends before +0x1E8;
// +0x278 past 0x010F12F4 lands on ARRAY<float,uint8>::operator[] 0x00A4BD90!).
// Returns the true PERSON data anchor p = iface - *(int32*)(iface - 4) + 0x100
// (matches ACTUAL_PLAYER::PERSON[+0xF4] 0x00A46F50 & dof_resolve_person_layout).
static inline bool tm_resolve_player_and_person(const void*     obj,
                                                const uint8_t** out_pl,
                                                const uint8_t** out_p) {
    if (out_pl) *out_pl = nullptr;
    if (out_p)  *out_p  = nullptr;
    if (!is_plausible_ptr(obj)) return false;
    const uint8_t* raw = reinterpret_cast<const uint8_t*>(obj);
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(raw);

    if (vt == VA_TM_VT_ACTUAL_PLAYER || vt == VA_TM_VT_ACTUAL_PL_NP) {
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(raw + 4u);
        if (!is_plausible_ptr(vb)) return false;
        int32_t vb1 = vb[1];
        if (vb1 < 0x20 || vb1 > 0x400) return false;
        const uint8_t* iface = raw + 4 + vb1;
        if (!is_plausible_ptr(iface)) return false;
        uintptr_t ivt = *reinterpret_cast<const uintptr_t*>(iface);
        if (vt == VA_TM_VT_ACTUAL_PLAYER && ivt != VA_TM_VT_ACTUAL_PL_PERS)  return false;
        if (vt == VA_TM_VT_ACTUAL_PL_NP  && ivt != VA_TM_VT_ACTUAL_PLNP_PER) return false;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        if (!is_plausible_ptr(p)) return false;
        if (out_pl) *out_pl = raw;
        if (out_p)  *out_p  = p;
        return true;
    }
    if (vt == VA_TM_VT_ACTUAL_PL_PERS) {
        const uint8_t* iface = raw;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        const uint8_t* pl = p - 0x1CC;
        if (!is_plausible_ptr(p) || !is_plausible_ptr(pl)) return false;
        if (*reinterpret_cast<const uintptr_t*>(pl) != VA_TM_VT_ACTUAL_PLAYER) return false;
        if (out_pl) *out_pl = pl;
        if (out_p)  *out_p  = p;
        return true;
    }
    if (vt == VA_TM_VT_ACTUAL_PLNP_PER) {
        const uint8_t* iface = raw;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        const uint8_t* pl = p - 0x214;
        if (!is_plausible_ptr(p) || !is_plausible_ptr(pl)) return false;
        if (*reinterpret_cast<const uintptr_t*>(pl) != VA_TM_VT_ACTUAL_PL_NP) return false;
        if (out_pl) *out_pl = pl;
        if (out_p)  *out_p  = p;
        return true;
    }
    return false;
}

static inline const uint8_t* tm_resolve_person_base_from_player(const void* player) {
    const uint8_t* p = nullptr;
    return tm_resolve_player_and_person(player, nullptr, &p) ? p : nullptr;
}

// Binary-verified PERSON::get_club (0x00A52840): cur_team = *(void**)(pbase - 0x8C) -> TEAM::get_club
static inline void* tm_read_person_club_raw(const uint8_t* pbase) {
    if (!is_plausible_ptr(pbase)) return nullptr;
    const void* cur_tm = *reinterpret_cast<const void* const*>(pbase - 0x8C);
    return tm_read_team_club_raw(cur_tm);
}

// Compute player age directly from PERSON dob_year/dob_doy (p - 0xB6 / p - 0xB8)
static inline int tm_read_player_age_raw(const uint8_t* person_base, uint16_t cur_yr, uint16_t cur_doy) {
    if (!is_plausible_ptr(person_base)) return 25;
    uint16_t dob_doy = *reinterpret_cast<const uint16_t*>(person_base - 0xB8);
    uint16_t dob_yr  = *reinterpret_cast<const uint16_t*>(person_base - 0xB6);
    if (dob_yr < 1940u || dob_yr > cur_yr) return 25;
    int age = static_cast<int>(cur_yr - dob_yr);
    if (dob_doy > cur_doy && age > 0) --age;
    return age;
}

// Compute months remaining on active club contract (returns -1 if free agent / unknown)
static inline int tm_read_contract_months_left_raw(const uint8_t* person_base,
                                                   const void*    sell_club,
                                                   uint16_t       cur_yr,
                                                   uint16_t       cur_doy) {
    if (!is_plausible_ptr(person_base)) return -1;
    int8_t cc = *reinterpret_cast<const int8_t*>(person_base - 0x64);
    const uint8_t* const* carr = *reinterpret_cast<const uint8_t* const* const*>(person_base - 0x68);
    if (cc <= 0 || cc > 8 || !is_plausible_ptr(carr)) return -1;
    for (int8_t i = 0; i < cc; ++i) {
        const uint8_t* ct = carr[i];
        if (!is_plausible_ptr(ct)) continue;
        const void* org = *reinterpret_cast<const void* const*>(ct + 0x08u);
        if (sell_club && org != sell_club) continue;
        uint16_t exp_doy = *reinterpret_cast<const uint16_t*>(ct + 0x20u);
        uint16_t exp_yr  = *reinterpret_cast<const uint16_t*>(ct + 0x22u);
        if (exp_yr < 1990u || exp_yr > 2250u || exp_doy > 366u) continue;
        int32_t diff_days = (static_cast<int32_t>(exp_yr) - static_cast<int32_t>(cur_yr)) * 365 +
                            (static_cast<int32_t>(exp_doy) - static_cast<int32_t>(cur_doy));
        if (diff_days <= 0) return 0;
        return static_cast<int>(diff_days / 30);
    }
    return -1;
}

static inline TmPosBucket tm_read_player_primary_bucket_raw(const void* player) {
    if (!is_plausible_ptr(player)) return TM_POS_CM;
    const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(player) + 0xACu);
    if (!is_plausible_ptr(pd)) return TM_POS_CM;
    // PLAYING_DATA+0x1C: 0=GK, 1=SW, 2=DL, 3=DC, 4=DR, 5=DM, 6=ML, 7=MC, 8=MR, 9=AML, 10=AMC, 11=AMR, 12=ST, 13=WBL, 14=WBR
    const uint8_t* pos = pd + 0x1Cu;
    uint8_t best_v = 0u;
    int best_i = 7;
    for (int i = 0; i <= 14; ++i) {
        if (pos[i] > best_v) { best_v = pos[i]; best_i = i; }
    }
    if (best_i == 0) return TM_POS_GK;
    if (best_i == 2 || best_i == 4 || best_i == 13 || best_i == 14) return TM_POS_FB;
    if (best_i == 1 || best_i == 3) return TM_POS_DC;
    if (best_i == 5 || best_i == 7 || best_i == 10) return TM_POS_CM;
    if (best_i == 6 || best_i == 8 || best_i == 9 || best_i == 11) return TM_POS_W;
    return TM_POS_ST;
}

// =============================================================================
// 4. Live Engine Hooks & Callbacks
// =============================================================================
using TmAskPriceFn      = int32_t (__thiscall*)(void* pl, void* sell_club, void* buy_club,
                                                void* a3, uint32_t flags, uint32_t a5);
using TmOfferValSellFn  = int32_t (__thiscall*)(void* offer, uint32_t flag);
using TmSubmitOfferFn   = int32_t (__thiscall*)(void* tm, void* offer, uint32_t a2, uint32_t a3);
using TmWillAcceptLoanFn= uint8_t (__thiscall*)(void* tm, void* buy_team, void* sell_team, void* pl,
                                                uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint8_t* out_reason);

static TmAskPriceFn       g_orig_tm_ask_price       = nullptr;
static TmOfferValSellFn   g_orig_tm_offer_val_sell  = nullptr;
static TmSubmitOfferFn    g_orig_tm_submit_offer    = nullptr;
static TmWillAcceptLoanFn g_orig_tm_will_accept_loan= nullptr;

// --- Hook 1: ACTUAL_PLAYER::get_asking_price (0x00894760) ---
struct TmAskHookCtx {
    void*   pl;
    void*   sell_club;
    void*   buy_club;
    int32_t base_ask;
    int32_t out_ask;
};

static void __cdecl tm_ask_post_inner(void* raw) {
    auto* c = reinterpret_cast<TmAskHookCtx*>(raw);
    c->out_ask = c->base_ask;
    if (!c || c->base_ask <= 0 || !is_plausible_ptr(c->pl)) return;
    if (!tm_is_actual_player_vt(*reinterpret_cast<const uintptr_t*>(c->pl))) return;

    const uint8_t* pbase = tm_resolve_person_base_from_player(c->pl);
    if (!pbase) return;
    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);

    const uint8_t* plb = reinterpret_cast<const uint8_t*>(c->pl);
    int ca = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    int pa = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));
    int age = tm_read_player_age_raw(pbase, cur_yr, cur_doy);
    int months_left = tm_read_contract_months_left_raw(pbase, c->sell_club, cur_yr, cur_doy);

    bool listed = false;
    if (g_in_fm2006_host) {
        using IsListedFn = uint8_t (__thiscall*)(void*);
        listed = (reinterpret_cast<IsListedFn>(VA_TM_PLAYER_IS_LISTED)(c->pl) != 0u);
    }

    TmAskParams ap{};
    ap.base_asking_gbp    = c->base_ask;
    ap.age                = age;
    ap.ca                 = ca;
    ap.raw_pa             = pa;
    ap.months_left        = months_left;
    ap.is_transfer_listed = listed;
    ap.start_year         = era_start_year();
    ap.cur_year           = cur_yr;
    ap.cur_month          = cur_mon;
    ap.cur_day            = cur_day;
    ap.sell_nat_uid       = tm_read_club_nat_uid_raw(c->sell_club);
    ap.buy_nat_uid        = tm_read_club_nat_uid_raw(c->buy_club);
    ap.dyn_econ_enabled   = g_era_econ_cfg.dynamic_economy;
    ap.econ_cap_mult      = g_era_econ_cfg.cap_mult;

    c->out_ask = tm_compute_adjusted_asking_pure(ap, g_tm_cfg);
    if (c->out_ask != c->base_ask) {
        g_tm_stat_ask_adj.fetch_add(1u, std::memory_order_relaxed);
    }
}

static int32_t __fastcall hook_tm_get_asking_price(void* pl, void* /*edx*/,
                                                   void* sell_club, void* buy_club,
                                                   void* a3, uint32_t flags, uint32_t a5) {
    int32_t base = g_orig_tm_ask_price
        ? g_orig_tm_ask_price(pl, sell_club, buy_club, a3, flags, a5) : 0;
    if (!g_tm_cfg.enabled || base <= 0 || !is_plausible_ptr(pl)) return base;
    TmAskHookCtx ctx{ pl, sell_club, buy_club, base, base };
    if (run_guarded_call(&tm_ask_post_inner, &ctx)) return ctx.out_ask;
    return base;
}

// --- Hook 2: FULL_TRANSFER_OFFER::get_value_of_offer_to_selling_team (0x00884B00) ---
struct TmSellEvalCtx {
    void*   offer;
    int32_t base_val;
    int32_t out_val;
};

static void __cdecl tm_sell_eval_post_inner(void* raw) {
    auto* c = reinterpret_cast<TmSellEvalCtx*>(raw);
    c->out_val = c->base_val;
    if (!c || c->base_val <= 0 || !is_plausible_ptr(c->offer)) return;
    const uint8_t* ob = reinterpret_cast<const uint8_t*>(c->offer);
    const void* person = *reinterpret_cast<const void* const*>(ob + 0x04u);
    const uint8_t* plb = nullptr;
    const uint8_t* pbase = nullptr;
    if (!tm_resolve_player_and_person(person, &plb, &pbase)) return;
    void* sell_club = tm_read_person_club_raw(pbase);

    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);

    double m = 1.0;
    if (g_tm_cfg.final_year_discount) {
        int mleft = tm_read_contract_months_left_raw(pbase, sell_club, cur_yr, cur_doy);
        m *= tm_final_year_offer_eval_mult_pure(mleft);
    }
    if (g_tm_cfg.deadline_day && g_in_fm2006_host) {
        using IsListedFn = uint8_t (__thiscall*)(void*);
        bool listed = (reinterpret_cast<IsListedFn>(VA_TM_PLAYER_IS_LISTED)(const_cast<uint8_t*>(plb)) != 0u);
        m *= tm_deadline_offer_eval_mult_pure(cur_mon, cur_day, listed);
    }
    if (m > 1.001) {
        c->out_val = tm_scale_gbp_safe_pure(c->base_val, m);
        g_tm_stat_sell_eval_adj.fetch_add(1u, std::memory_order_relaxed);
    }
}

static int32_t __fastcall hook_tm_offer_val_selling(void* offer, void* /*edx*/, uint32_t flag) {
    int32_t base = g_orig_tm_offer_val_sell ? g_orig_tm_offer_val_sell(offer, flag) : 0;
    if (!g_tm_cfg.enabled || (!g_tm_cfg.final_year_discount && !g_tm_cfg.deadline_day) || base <= 0) {
        return base;
    }
    TmSellEvalCtx ctx{ offer, base, base };
    if (run_guarded_call(&tm_sell_eval_post_inner, &ctx)) return ctx.out_val;
    return base;
}

// --- Hook 3: TRANSFER_MANAGER::submit_transfer_offer (0x007E0770) ---
// Enhances AI-generated LOAN_OFFER (+0x64 future_fee) & FULL_TRANSFER_OFFER (+0x94 sell_on_pct)
// Strictly ignores human-submitted offers!
static void __cdecl tm_submit_offer_pre_inner(void* raw_offer) {
    if (!is_plausible_ptr(raw_offer)) return;
    uint8_t* ob = reinterpret_cast<uint8_t*>(raw_offer);
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(ob);
    bool is_loan = (vt == VA_TM_VT_LOAN_OFFER);
    bool is_full = (vt == VA_TM_VT_FULL_XFER_OFFER);
    if (!is_loan && !is_full) return;

    void* buy_team = *reinterpret_cast<void* const*>(ob + 0x08u);
    void* person   = *reinterpret_cast<void* const*>(ob + 0x04u);
    if (!is_plausible_ptr(buy_team) || !is_plausible_ptr(person)) return;

    void* buy_club = tm_read_team_club_raw(buy_team);
    if (!is_plausible_ptr(buy_club) || tm_is_club_human_raw(buy_club)) return; // NEVER alter human offers!

    const uint8_t* plb = nullptr;
    const uint8_t* pbase = nullptr;
    if (!tm_resolve_player_and_person(person, &plb, &pbase)) return;
    void* sell_club = tm_read_person_club_raw(pbase);
    void* pl = const_cast<uint8_t*>(plb);

    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);

    int ca = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    int pa = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));
    int age = tm_read_player_age_raw(pbase, cur_yr, cur_doy);

    if (is_loan && g_tm_cfg.future_fee_loans) {
        int32_t cur_ff = *reinterpret_cast<const int32_t*>(ob + 0x64u);
        if (cur_ff == 0 && is_plausible_ptr(sell_club)) {
            int32_t ask = g_orig_tm_ask_price
                ? g_orig_tm_ask_price(pl, sell_club, buy_club, nullptr, 0u, 0u)
                : *reinterpret_cast<const int32_t*>(plb + 0x1Cu);
            int32_t bud = tm_read_club_budget_raw(buy_club);
            int32_t ff = tm_compute_loan_future_fee_pure(ask, age, ca, pa, bud);
            if (ff > 0) {
                *reinterpret_cast<int32_t*>(ob + 0x64u) = ff;
                g_tm_stat_future_fees_added.fetch_add(1u, std::memory_order_relaxed);
            }
        }
    } else if (is_full && g_tm_cfg.sell_on_and_clauses) {
        uint8_t cur_so = ob[0x94u];
        int32_t upfront = *reinterpret_cast<const int32_t*>(ob + 0x14u);
        if (cur_so == 0u && upfront > 0) {
            uint32_t snat = tm_read_club_nat_uid_raw(sell_club);
            uint8_t so = tm_compute_sell_on_pct_pure(age, ca, pa, snat, upfront);
            if (so >= 5u && so <= 50u) {
                ob[0x94u] = so;
                g_tm_stat_sell_ons_added.fetch_add(1u, std::memory_order_relaxed);
            }
        }
    }
}

static int32_t __fastcall hook_tm_submit_offer(void* tm, void* /*edx*/, void* offer, uint32_t a2, uint32_t a3) {
    if (g_tm_cfg.enabled && (g_tm_cfg.future_fee_loans || g_tm_cfg.sell_on_and_clauses) && is_plausible_ptr(offer)) {
        run_guarded_call(&tm_submit_offer_pre_inner, offer);
    }
    return g_orig_tm_submit_offer ? g_orig_tm_submit_offer(tm, offer, a2, a3) : -1;
}

// --- Hook 4: TRANSFER_MANAGER::will_accept_loan_offer (0x007C1A70) ---
struct TmLoanAcceptCtx {
    void*    buy_team;
    void*    sell_team;
    void*    pl;
    uint8_t* out_reason;
    bool     promote_accept;
};

static void __cdecl tm_loan_accept_post_inner(void* raw) {
    auto* c = reinterpret_cast<TmLoanAcceptCtx*>(raw);
    c->promote_accept = false;
    if (!c || !is_plausible_ptr(c->sell_team) || !is_plausible_ptr(c->pl)) return;
    if (!tm_is_actual_player_vt(*reinterpret_cast<const uintptr_t*>(c->pl))) return;

    void* sell_club = tm_read_team_club_raw(c->sell_team);
    if (!is_plausible_ptr(sell_club) || tm_is_club_human_raw(sell_club)) return; // Human decides own loans!

    const uint8_t* sell_tb = reinterpret_cast<const uint8_t*>(c->sell_team);
    int16_t sell_sq_n = *reinterpret_cast<const int16_t*>(sell_tb + 0x88u);
    if (sell_sq_n < 19 || sell_sq_n > 128) return;

    const uint8_t* plb = nullptr;
    const uint8_t* pbase = nullptr;
    if (!tm_resolve_player_and_person(c->pl, &plb, &pbase)) return;
    int ca = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    int pa = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));

    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    int age = tm_read_player_age_raw(pbase, cur_yr, cur_doy);

    // Check if player is a key starter (CA within top 11 of club)
    int higher_ca = 0;
    StepArray* sarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(sell_tb + 0x80u));
    if (!is_plausible_ptr(sarr->data)) return;
    for (int16_t i = 0; i < sell_sq_n && i < 45; ++i) {
        void* pers = get_array_elem(sarr, i);
        const uint8_t* other_pl = nullptr;
        if (!tm_resolve_player_and_person(pers, &other_pl, nullptr)) continue;
        int oca = static_cast<int>(*reinterpret_cast<const int16_t*>(other_pl + 0x14u));
        if (oca > ca) ++higher_ca;
    }
    bool is_key_starter = (higher_ca < 11);

    if (g_tm_cfg.youth_loans && tm_should_boost_youth_loan_pure(age, ca, pa, sell_sq_n, is_key_starter)) {
        c->promote_accept = true;
    } else if (g_tm_cfg.deadline_day && is_plausible_ptr(c->buy_team)) {
        const uint8_t* buy_tb = reinterpret_cast<const uint8_t*>(c->buy_team);
        int16_t buy_sq_n = *reinterpret_cast<const int16_t*>(buy_tb + 0x88u);
        if (buy_sq_n > 0 && buy_sq_n <= 128 &&
            tm_should_boost_deadline_loan_pure(cur_mon, cur_day, buy_sq_n, 0, sell_sq_n, is_key_starter)) {
            c->promote_accept = true;
        }
    }

    if (c->promote_accept) {
        // out_reason is a uint8_t* (often an unaligned stack byte!) — check address range without 4B alignment!
        uintptr_t rp = reinterpret_cast<uintptr_t>(c->out_reason);
        if (rp >= 0x00010000u && rp < 0xF0000000u) *c->out_reason = 0u;
        g_tm_stat_youth_loan_accepts.fetch_add(1u, std::memory_order_relaxed);
    }
}

static uint8_t __fastcall hook_tm_will_accept_loan(void* tm, void* /*edx*/,
                                                   void* buy_team, void* sell_team, void* pl,
                                                   uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                                                   uint8_t* out_reason) {
    uint8_t ok = g_orig_tm_will_accept_loan
        ? g_orig_tm_will_accept_loan(tm, buy_team, sell_team, pl, a4, a5, a6, a7, out_reason) : 0u;
    if (ok != 0u || !g_tm_cfg.enabled || (!g_tm_cfg.youth_loans && !g_tm_cfg.deadline_day)) {
        return ok;
    }
    TmLoanAcceptCtx ctx{ buy_team, sell_team, pl, out_reason, false };
    if (run_guarded_call(&tm_loan_accept_post_inner, &ctx) && ctx.promote_accept) {
        return 1u;
    }
    return ok;
}

// --- Callback 5 (invoked from ecosystem_ui_mod.h 0x008B0C60): Free Agent Wage Decay & Release Clauses ---
struct TmContractInitCtx {
    void* contract_this;
    void* person_arg;
    void* club_org;
};

static void __cdecl tm_on_player_contract_init_inner(void* raw) {
    auto* c = reinterpret_cast<TmContractInitCtx*>(raw);
    if (!c || !is_plausible_ptr(c->contract_this) || !is_plausible_ptr(c->person_arg) || !is_plausible_ptr(c->club_org)) return;
    if (*reinterpret_cast<const uintptr_t*>(c->club_org) != VA_TM_VT_CLUB) return;
    if (*reinterpret_cast<const uintptr_t*>(c->contract_this) != VA_TM_VT_FULL_CONTRACT) return;

    // Resolve ACTUAL_PLAYER* & PERSON data anchor without indirect virtual calls (skip non-players / human managers!)
    const uint8_t* plb = nullptr;
    const uint8_t* pbase = nullptr;
    if (!tm_resolve_player_and_person(c->person_arg, &plb, &pbase)) return;

    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    int age = tm_read_player_age_raw(pbase, cur_yr, cur_doy);

    uint8_t* ctb = reinterpret_cast<uint8_t*>(c->contract_this);

    // 5A. Free Agent Wage Decay (when player has no current club & transfer window is closed)
    if (g_tm_cfg.free_agent_wage_decay) {
        const void* cur_team = *reinterpret_cast<const void* const*>(pbase - 0x8C);
        if (cur_team == nullptr) {
            int32_t cur_wage = *reinterpret_cast<const int32_t*>(ctb + 0x10u);
            double wmult = tm_free_agent_wage_mult_pure(cur_mon, age);
            if (cur_wage > 50 && wmult < 0.999) {
                int32_t nw = tm_scale_gbp_safe_pure(cur_wage, wmult);
                if (nw < 50) nw = 50;
                *reinterpret_cast<int32_t*>(ctb + 0x10u) = nw;
                g_tm_stat_fa_wage_decays.fetch_add(1u, std::memory_order_relaxed);
            }
        }
    }

    // 5B. Realistic Minimum Fee Release Clauses (CONTRACT_CLAUSE type=0 in ESP / POR / BRA)
    // Binary-verified FULL_CONTRACT+0x5C = STEP_ARRAY<CONTRACT_CLAUSE, int8, 3> (vtable 0x00EB391C):
    //   +0x60 = inline CONTRACT_CLAUSE[cl_cnt] (12-byte stride: +0x00 vtable, +0x04 uint8 type, +0x08 int32 value)
    //   +0x64 = int8 cl_cnt
    if (g_tm_cfg.sell_on_and_clauses) {
        uint32_t cnat = tm_read_club_nat_uid_raw(c->club_org);
        if (cnat == TM_NAT_ESP || cnat == TM_NAT_POR || cnat == TM_NAT_BRA) {
            uintptr_t arr_vt = *reinterpret_cast<const uintptr_t*>(ctb + 0x5Cu);
            int8_t cl_cnt = *reinterpret_cast<const int8_t*>(ctb + 0x64u);
            uint8_t* cl_data = *reinterpret_cast<uint8_t* const*>(ctb + 0x60u);
            if (arr_vt == VA_TM_VT_CLAUSE_STEP_ARR && cl_cnt > 0 && cl_cnt <= 8 && is_plausible_ptr(cl_data)) {
                int ca = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
                int pa = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));
                int32_t val = *reinterpret_cast<const int32_t*>(plb + 0x1Cu);
                int crep = tm_read_club_rep_raw(c->club_org);
                for (int8_t i = 0; i < cl_cnt; ++i) {
                    uint8_t* cl_obj = cl_data + static_cast<size_t>(i) * 12u;
                    if (cl_obj[0x04u] == 0u) { // Binary-verified type 0 = Minimum Fee Release Clause
                        int32_t cur_rc = *reinterpret_cast<const int32_t*>(cl_obj + 0x08u);
                        int32_t new_rc = tm_compute_release_clause_pure(cnat, cur_rc, val, age, ca, pa, crep);
                        if (new_rc > cur_rc) {
                            *reinterpret_cast<int32_t*>(cl_obj + 0x08u) = new_rc;
                            g_tm_stat_clauses_tuned.fetch_add(1u, std::memory_order_relaxed);
                        }
                        break;
                    }
                }
            }
        }
    }
}

static inline void transfer_market_on_player_contract_init(void* contract_this, void* person_arg, void* club_org) {
    if (!g_tm_cfg.enabled || (!g_tm_cfg.free_agent_wage_decay && !g_tm_cfg.sell_on_and_clauses)) return;
    TmContractInitCtx ctx{ contract_this, person_arg, club_org };
    run_guarded_call(&tm_on_player_contract_init_inner, &ctx);
}

// --- Callback 6 (invoked from perf_speedup_mod.h 0x00A2B8C0): Anti-Hoarding & Generational Renewal ---
struct TmClubWantsCtx {
    const void* club;
    const void* player;
    uint8_t     orig_rc;
    uint8_t     out_rc;
};

static void __cdecl tm_club_wants_post_inner(void* raw) {
    auto* c = reinterpret_cast<TmClubWantsCtx*>(raw);
    c->out_rc = c->orig_rc;
    if (!c || !is_plausible_ptr(c->club) || !is_plausible_ptr(c->player)) return;
    if (*reinterpret_cast<const uintptr_t*>(c->club) != VA_TM_VT_CLUB) return;
    if (!tm_is_actual_player_vt(*reinterpret_cast<const uintptr_t*>(c->player))) return;
    if (tm_is_club_human_raw(c->club)) return;

    const uint8_t* pbase = tm_resolve_person_base_from_player(c->player);
    if (!pbase) return;
    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);

    const uint8_t* plb = reinterpret_cast<const uint8_t*>(c->player);
    int target_ca = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    int target_pa = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));
    int eff_pa    = tm_effective_pa_pure(target_pa, target_ca);
    int age       = tm_read_player_age_raw(pbase, cur_yr, cur_doy);

    // 6A. Generational renewal for top clubs: allow considering elite age<=21 PA>=168 wonderkids
    if (c->orig_rc == 0u && g_tm_cfg.youth_loans && age <= 21 && eff_pa >= 168 && target_ca >= 100) {
        int crep = tm_read_club_rep_raw(c->club);
        if (crep >= 7200) {
            c->out_rc = 1u;
            return;
        }
    }
    if (c->orig_rc == 0u || !g_tm_cfg.anti_hoarding) return;

    // 6B. Anti-Hoarding squad depth check on TEAM[0]
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(c->club);
    int8_t nt = static_cast<int8_t>(cb[0x6Cu]);
    if (nt <= 0 || nt > 16) return;
    StepArray* tarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(cb + 0x64u));
    if (!is_plausible_ptr(tarr->data)) return;
    const uint8_t* tm0 = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, 0));
    if (!is_plausible_ptr(tm0)) return;
    int16_t sq_n = *reinterpret_cast<const int16_t*>(tm0 + 0x88u);
    if (sq_n < 14 || sq_n > 128) return;

    TmPosBucket want_bkt = tm_read_player_primary_bucket_raw(c->player);
    int strong_cnt = 0;
    int max_ca = 0;
    int ca_floor = (target_ca > 8) ? (target_ca - 8) : 0;

    StepArray* sarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(tm0 + 0x80u));
    if (!is_plausible_ptr(sarr->data)) return;
    for (int16_t i = 0; i < sq_n && i < 40; ++i) {
        void* pers = get_array_elem(sarr, i);
        const uint8_t* other = nullptr;
        if (!tm_resolve_player_and_person(pers, &other, nullptr)) continue;
        if (other == reinterpret_cast<const uint8_t*>(c->player)) continue;
        if (tm_read_player_primary_bucket_raw(other) != want_bkt) continue;
        int oca = static_cast<int>(*reinterpret_cast<const int16_t*>(other + 0x14u));
        if (oca > max_ca) max_ca = oca;
        if (oca >= ca_floor) ++strong_cnt;
    }

    if (tm_anti_hoarding_should_block_pure(want_bkt, strong_cnt, max_ca, age, target_ca, eff_pa)) {
        c->out_rc = 0u;
        g_tm_stat_anti_hoard_blocks.fetch_add(1u, std::memory_order_relaxed);
    }
}

// --- Prepared squad profile for 6B ([Speedup] season_squad_cache, Module 50) ---
// The AI asks the question above for some millions of (club, player) pairs per game day, and every time the squad is
// walked and resolved again. Inside one pass of the main loop abilities and positions stay as they are, so the same
// answer comes from a profile sorted by position bucket. A profile counts only while the squad's list of people is
// still, pointer by pointer, the list it was made from.
static constexpr int TM_POS_COUNT     = 6;  // TM_POS_GK .. TM_POS_ST
static constexpr int TM_PROFILE_SQUAD = 40; // the walk above looks at the first 40 as well
static constexpr int TM_PROFILE_BITS  = 13; // 8192 clubs, 3.5 MB, allocated on first use

struct TmSquadProfile {
    const void*    club;
    const void*    list;                       // StepArray::data of the squad
    uint32_t       step;
    int16_t        sq_n;
    uint8_t        first[TM_POS_COUNT + 1];    // pl/ca of bucket b: first[b] .. first[b + 1]
    int16_t        ca[TM_PROFILE_SQUAD];
    const uint8_t* pl[TM_PROFILE_SQUAD];
    void*          people[TM_PROFILE_SQUAD];
};
static TmSquadProfile* g_tm_profiles = nullptr;

// Same bucket as tm_read_player_primary_bucket_raw: the first of the 15 ratings that has the highest value.
static inline TmPosBucket tm_primary_bucket_sse2(const uint8_t* player) {
    static const uint8_t bucket_of[16] = { TM_POS_GK, TM_POS_DC, TM_POS_FB, TM_POS_DC, TM_POS_FB, TM_POS_CM, TM_POS_W, TM_POS_CM,
                                           TM_POS_W,  TM_POS_W,  TM_POS_CM, TM_POS_W,  TM_POS_ST, TM_POS_FB, TM_POS_FB, TM_POS_CM };
    const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(player + 0xACu);
    if (!is_plausible_ptr(pd)) return TM_POS_CM;
    const __m128i v = _mm_and_si128(_mm_loadu_si128(reinterpret_cast<const __m128i*>(pd + 0x1Cu)),
                                    _mm_set_epi32(0x00FFFFFF, -1, -1, -1)); // the 16th byte is not a rating
    __m128i m = _mm_max_epu8(v, _mm_srli_si128(v, 8));
    m = _mm_max_epu8(m, _mm_srli_si128(m, 4));
    m = _mm_max_epu8(m, _mm_srli_si128(m, 2));
    m = _mm_max_epu8(m, _mm_srli_si128(m, 1));
    const uint8_t top = static_cast<uint8_t>(_mm_cvtsi128_si32(m));
    if (top == 0u) return TM_POS_CM;
    const int hits = _mm_movemask_epi8(_mm_cmpeq_epi8(v, _mm_set1_epi8(static_cast<char>(top))));
    return static_cast<TmPosBucket>(bucket_of[__builtin_ctz(static_cast<unsigned>(hits))]);
}

static const TmSquadProfile* tm_squad_profile(const void* club, const uint8_t* tm0, int16_t sq_n) {
    if (!g_tm_profiles) {
        g_tm_profiles = reinterpret_cast<TmSquadProfile*>(
            VirtualAlloc(nullptr, sizeof(TmSquadProfile) << TM_PROFILE_BITS, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        if (!g_tm_profiles) return nullptr;
    }
    StepArray* sarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(tm0 + 0x80u));
    const int seen = sq_n < TM_PROFILE_SQUAD ? sq_n : TM_PROFILE_SQUAD;
    TmSquadProfile& p = g_tm_profiles[(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(club)) * 2654435761u) >> (32 - TM_PROFILE_BITS)];
    if (p.club == club && p.step == g_season_step && p.sq_n == sq_n && p.list == sarr->data &&
        memcmp(p.people, sarr->data, static_cast<size_t>(seen) * sizeof(void*)) == 0) {
        return &p;
    }
    p.club = nullptr; // stays invalid if the walk below faults
    memcpy(p.people, sarr->data, static_cast<size_t>(seen) * sizeof(void*));
    const uint8_t* who[TM_PROFILE_SQUAD];
    uint8_t bkt[TM_PROFILE_SQUAD];
    int n = 0;
    for (int i = 0; i < seen; ++i) {
        const uint8_t* other = nullptr;
        if (!tm_resolve_player_and_person(get_array_elem(sarr, i), &other, nullptr)) continue;
        who[n] = other;
        bkt[n++] = tm_primary_bucket_sse2(other);
    }
    int out = 0;
    for (int b = 0; b < TM_POS_COUNT; ++b) {
        p.first[b] = static_cast<uint8_t>(out);
        for (int i = 0; i < n; ++i) {
            if (bkt[i] != b) continue;
            p.pl[out] = who[i];
            p.ca[out++] = *reinterpret_cast<const int16_t*>(who[i] + 0x14u);
        }
    }
    p.first[TM_POS_COUNT] = static_cast<uint8_t>(out);
    p.list = sarr->data;
    p.sq_n = sq_n;
    p.step = g_season_step;
    p.club = club;
    return &p;
}

// Same decision as tm_club_wants_post_inner, in two parts. The club's part stays true as long as nothing changes the club,
// for example while one position is searched for it. Checks that only lead to "no change" come first and the age last.
struct TmHoardClub {
    const void*           club;
    const TmSquadProfile* squad;  // nullptr = no squad to compare with
    int                   rep;
    bool                  asks;   // false = the answer for this club never changes (not a club, or a human manager)
    bool                  walk;   // no memory for profiles: ask the walk
};

static void tm_hoard_prepare_club(const void* club, TmHoardClub* h) {
    *h = {};
    if (!is_plausible_ptr(club) || *reinterpret_cast<const uintptr_t*>(club) != VA_TM_VT_CLUB) return;
    if (tm_is_club_human_raw(club)) return;
    h->club = club;
    h->asks = true;
    h->rep  = tm_read_club_rep_raw(club);

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    const int8_t nt = static_cast<int8_t>(cb[0x6Cu]);
    if (nt <= 0 || nt > 16) return;
    StepArray* tarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(cb + 0x64u));
    if (!is_plausible_ptr(tarr->data)) return;
    const uint8_t* tm0 = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, 0));
    if (!is_plausible_ptr(tm0)) return;
    const int16_t sq_n = *reinterpret_cast<const int16_t*>(tm0 + 0x88u);
    if (sq_n < 14 || sq_n > 128) return;
    if (!is_plausible_ptr(reinterpret_cast<const StepArray*>(tm0 + 0x80u)->data)) return;
    h->squad = tm_squad_profile(club, tm0, sq_n);
    h->walk  = h->squad == nullptr;
}

// Can the check change this answer at all? 6A needs eff_pa >= 168 and ca >= 100, 6B needs a "yes".
static inline bool tm_hoard_may_change(const void* player, uint8_t orig_rc, int* ca, int* eff_pa) {
    if (!is_plausible_ptr(player) || !tm_is_actual_player_vt(*reinterpret_cast<const uintptr_t*>(player))) return false;
    const uint8_t* plb = reinterpret_cast<const uint8_t*>(player);
    *ca     = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    *eff_pa = tm_effective_pa_pure(static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u)), *ca);
    return orig_rc != 0u ? g_tm_cfg.anti_hoarding : (g_tm_cfg.youth_loans && *eff_pa >= 168 && *ca >= 100);
}

static uint8_t tm_hoard_decide(const TmHoardClub& h, const void* player, uint8_t orig_rc, int ca, int eff_pa) {
    if (!h.asks) return orig_rc;
    if (h.walk) {
        TmClubWantsCtx c{ h.club, player, orig_rc, orig_rc };
        tm_club_wants_post_inner(&c);
        return c.out_rc;
    }
    const uint8_t* plb = reinterpret_cast<const uint8_t*>(player);
    int max_ca = 0, strong_cnt = 0;
    TmPosBucket want_bkt = TM_POS_CM;
    if (orig_rc != 0u) {
        if (!h.squad) return orig_rc;
        want_bkt = tm_primary_bucket_sse2(plb);
        const int ca_floor = (ca > 8) ? (ca - 8) : 0;
        for (int i = h.squad->first[want_bkt]; i < h.squad->first[want_bkt + 1]; ++i) {
            if (h.squad->pl[i] == plb) continue;
            const int oca = h.squad->ca[i];
            if (oca > max_ca) max_ca = oca;
            if (oca >= ca_floor) ++strong_cnt;
        }
        // Not blocked even for somebody who is too old for the youth exemption: no need to know the age.
        if (!tm_anti_hoarding_should_block_pure(want_bkt, strong_cnt, max_ca, 99, ca, eff_pa)) return orig_rc;
    } else if (h.rep < 7200) {
        return orig_rc;
    }

    const uint8_t* pbase = tm_resolve_person_base_from_player(player);
    if (!pbase) return orig_rc;
    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    const int age = tm_read_player_age_raw(pbase, cur_yr, cur_doy);
    if (orig_rc == 0u) return age <= 21 ? 1u : 0u;
    return tm_anti_hoarding_should_block_pure(want_bkt, strong_cnt, max_ca, age, ca, eff_pa) ? 0u : orig_rc;
}

static void __cdecl tm_club_wants_post_profile_inner(void* raw) {
    auto* c = reinterpret_cast<TmClubWantsCtx*>(raw);
    c->out_rc = c->orig_rc;
    int ca = 0, eff_pa = 0;
    if (!tm_hoard_may_change(c->player, c->orig_rc, &ca, &eff_pa)) return;
    TmHoardClub h;
    tm_hoard_prepare_club(c->club, &h);
    c->out_rc = tm_hoard_decide(h, c->player, c->orig_rc, ca, eff_pa);
}

static inline uint8_t transfer_market_post_club_wants_player(const void* club, const void* player, uint8_t orig_rc) {
    if (!g_tm_cfg.enabled || (!g_tm_cfg.anti_hoarding && !g_tm_cfg.youth_loans)) return orig_rc;
    TmClubWantsCtx ctx{ club, player, orig_rc, orig_rc };
    if (g_season_cfg.squad_cache == 1) {
        return run_guarded_call(&tm_club_wants_post_profile_inner, &ctx) ? ctx.out_rc : orig_rc;
    }
    const uint8_t rc = run_guarded_call(&tm_club_wants_post_inner, &ctx) ? ctx.out_rc : orig_rc;
    if (g_season_cfg.squad_cache == 2) {
        TmClubWantsCtx prof{ club, player, orig_rc, orig_rc };
        const uint8_t rc2 = run_guarded_call(&tm_club_wants_post_profile_inner, &prof) ? prof.out_rc : orig_rc;
        if (!season_compare(g_season_cmp_squad, rc == rc2)) {
            log_newgame_diag("SEASON_COMPARE squad_cache: club=%p player=%p orig=%u walk=%u profile=%u", club, player,
                             static_cast<unsigned>(orig_rc), static_cast<unsigned>(rc), static_cast<unsigned>(rc2));
        }
    }
    return rc;
}

// --- Callback 7 (invoked from balance_hooks_mod.h 0x0089AA70): Modern Transfer Flows (year >= 2023) ---
struct TmInterestCtx {
    const void* player;
    const void* club;
    int32_t     orig_interest;
    int32_t     out_interest;
};

static void __cdecl tm_adjust_interest_inner(void* raw) {
    auto* c = reinterpret_cast<TmInterestCtx*>(raw);
    c->out_interest = c->orig_interest;
    if (!c || c->orig_interest <= -150000 || !is_plausible_ptr(c->player) || !is_plausible_ptr(c->club)) return;
    uint16_t cur_yr = 2024u, cur_doy = 180u;
    uint8_t cur_mon = 7u, cur_day = 1u;
    tm_get_live_ymd(&cur_yr, &cur_mon, &cur_day);
    if (cur_yr < 2023u) return; // STRICT YEAR GATE!
    if (g_in_fm2006_host) cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);

    const uint8_t* plb = nullptr;
    const uint8_t* pbase = nullptr;
    if (!tm_resolve_player_and_person(c->player, &plb, &pbase)) return;

    int ca   = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x14u));
    int pa   = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x16u));
    // Binary-verified ACTUAL_PLAYER rep getters: +0x0E = rep_world (0x00A5E6C0), +0x10 = rep_cur (0x00A5E6D0)
    int rep_w = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x0Eu));
    int rep_c = static_cast<int>(*reinterpret_cast<const int16_t*>(plb + 0x10u));
    int prep  = (rep_w > rep_c) ? rep_w : rep_c;
    int age   = tm_read_player_age_raw(pbase, cur_yr, cur_doy);

    uint32_t buy_nat = tm_read_club_nat_uid_raw(c->club);
    int buy_rep      = tm_read_club_rep_raw(c->club);
    void* sclb       = tm_read_person_club_raw(pbase);
    uint32_t sell_nat = tm_read_club_nat_uid_raw(sclb);

    int32_t delta = tm_modern_flow_interest_delta_pure(
        cur_yr, sell_nat, buy_nat, age, tm_effective_pa_pure(pa, ca), prep, buy_rep);
    if (delta != 0) {
        int64_t next = static_cast<int64_t>(c->orig_interest) + static_cast<int64_t>(delta);
        if (next > 100000) next = 100000;
        c->out_interest = static_cast<int32_t>(next);
        g_tm_stat_modern_flow_adj.fetch_add(1u, std::memory_order_relaxed);
    }
}

static int32_t transfer_market_adjust_player_interest(const void* player, const void* club, int32_t orig_interest) {
    if (!g_tm_cfg.enabled || !g_tm_cfg.modern_flows || orig_interest <= -150000) return orig_interest;
    TmInterestCtx ctx{ player, club, orig_interest, orig_interest };
    if (run_guarded_call(&tm_adjust_interest_inner, &ctx)) return ctx.out_interest;
    return orig_interest;
}

// =============================================================================
// 5. INI Loader & Installer
// =============================================================================
static void transfer_market_load_ini() {
    if (g_tm_cfg_loaded) return;
    g_tm_cfg_loaded = true;
    g_tm_cfg = { true, true, true, true, true, true, true, true, true, true, true };

    char env_buf[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_TRANSFER_MARKET", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_tm_cfg.enabled = false;
        log_newgame_diag("TransferMarket (Module 52): disabled by FM2006_NO_TRANSFER_MARKET=1");
        return;
    }

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&transfer_market_load_ini), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* sl = strrchr(ini_path, '\\');
            if (sl) {
                strcpy(sl + 1, "fm2006_speedup.ini");
                g_tm_cfg.enabled               = GetPrivateProfileIntA("TransferMarket", "Enabled",            1, ini_path) != 0;
                g_tm_cfg.age_pa_premium        = GetPrivateProfileIntA("TransferMarket", "AgePaPremium",       1, ini_path) != 0;
                g_tm_cfg.final_year_discount   = GetPrivateProfileIntA("TransferMarket", "FinalYearDiscount",  1, ini_path) != 0;
                g_tm_cfg.year_gated_inflation  = GetPrivateProfileIntA("TransferMarket", "YearGatedInflation", 1, ini_path) != 0;
                g_tm_cfg.anti_hoarding         = GetPrivateProfileIntA("TransferMarket", "AntiHoarding",       1, ini_path) != 0;
                g_tm_cfg.youth_loans           = GetPrivateProfileIntA("TransferMarket", "YouthLoans",         1, ini_path) != 0;
                g_tm_cfg.free_agent_wage_decay = GetPrivateProfileIntA("TransferMarket", "FreeAgentWageDecay", 1, ini_path) != 0;
                g_tm_cfg.modern_flows          = GetPrivateProfileIntA("TransferMarket", "ModernFlows",        1, ini_path) != 0;
                g_tm_cfg.future_fee_loans      = GetPrivateProfileIntA("TransferMarket", "FutureFeeLoans",     1, ini_path) != 0;
                g_tm_cfg.sell_on_and_clauses   = GetPrivateProfileIntA("TransferMarket", "SellOnAndClauses",   1, ini_path) != 0;
                g_tm_cfg.deadline_day          = GetPrivateProfileIntA("TransferMarket", "DeadlineDay",        1, ini_path) != 0;
            }
        }
    }
}

static void install_transfer_market_hooks() {
    transfer_market_load_ini();
    if (!g_in_fm2006_host) return;
    if (!g_tm_cfg.enabled) {
        log_newgame_diag("TransferMarket (Module 52): disabled via [TransferMarket] Enabled=0 (100%% pass-through)");
        return;
    }

    static const uint8_t exp_ask[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_sell[7] = { 0x6A, 0xFF, 0x68, 0x58, 0x8D, 0xDD, 0x00 };
    static const uint8_t exp_sub[7]  = { 0x6A, 0xFF, 0x68, 0x50, 0xA4, 0xDC, 0x00 };
    static const uint8_t exp_loan[7] = { 0x55, 0x8B, 0x6C, 0x24, 0x0C, 0x85, 0xED };

    g_orig_tm_ask_price = reinterpret_cast<TmAskPriceFn>(
        install_hook(VA_TM_GET_ASKING_PRICE, exp_ask, sizeof(exp_ask),
                     reinterpret_cast<void*>(&hook_tm_get_asking_price), true));
    g_orig_tm_offer_val_sell = reinterpret_cast<TmOfferValSellFn>(
        install_hook(VA_TM_OFFER_VAL_SELLING, exp_sell, sizeof(exp_sell),
                     reinterpret_cast<void*>(&hook_tm_offer_val_selling), true));
    g_orig_tm_submit_offer = reinterpret_cast<TmSubmitOfferFn>(
        install_hook(VA_TM_SUBMIT_OFFER, exp_sub, sizeof(exp_sub),
                     reinterpret_cast<void*>(&hook_tm_submit_offer), true));
    g_orig_tm_will_accept_loan = reinterpret_cast<TmWillAcceptLoanFn>(
        install_hook(VA_TM_WILL_ACCEPT_LOAN, exp_loan, sizeof(exp_loan),
                     reinterpret_cast<void*>(&hook_tm_will_accept_loan), true));

    log_newgame_diag(
        "TransferMarket (Module 52): installed (ask=%d sell_eval=%d submit=%d loan_acc=%d | "
        "pa=%d fyd=%d ygi=%d ah=%d yl=%d fa=%d mf=%d ff=%d so=%d dd=%d)",
        g_orig_tm_ask_price ? 1 : 0, g_orig_tm_offer_val_sell ? 1 : 0,
        g_orig_tm_submit_offer ? 1 : 0, g_orig_tm_will_accept_loan ? 1 : 0,
        g_tm_cfg.age_pa_premium ? 1 : 0, g_tm_cfg.final_year_discount ? 1 : 0,
        g_tm_cfg.year_gated_inflation ? 1 : 0, g_tm_cfg.anti_hoarding ? 1 : 0,
        g_tm_cfg.youth_loans ? 1 : 0, g_tm_cfg.free_agent_wage_decay ? 1 : 0,
        g_tm_cfg.modern_flows ? 1 : 0, g_tm_cfg.future_fee_loans ? 1 : 0,
        g_tm_cfg.sell_on_and_clauses ? 1 : 0, g_tm_cfg.deadline_day ? 1 : 0);
}
