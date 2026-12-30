// =============================================================================
// Module 51: Unified v0.5.5 Ecosystem Balance Config & 50+ Year Stabilizers
// =============================================================================
// Clean-Room (CC0 1.0). Single source of truth for all economic coefficients,
// saturating i32/i64 overflow guards, 5-50y infrastructure wear/obsolescence,
// progressive nonlinear OPEX, honest AI club parity, Merch <= 18% anti-inflation
// cap, non-inflationary Sponsor corridors, and 5-season sidecar compaction.
//
// Binary-Verified Native Anchors (FM 2006 v6.0.2f72973):
//   - CLUB (vt=0x010EFFCC): +0x14 DB UID, +0x64 teams, +0xE0/+0xEB training,
//     +0xE1 youth, +0xEA pro_status, +0xEC flags, +0xF0 avg_att,
//     +0x118 CLUB_FINANCE*, +0x120 STADIUM*
//   - STADIUM (vt=0x01108EFC): +0x34 cap, +0x44 flags (bit0=Roof, bit1=Heating),
//     +0x48 owner_club, +0x52 pitch_cond, +0x53 stadium_cond
//   - ACTUAL_CLUB_FINANCE: STRICT vtable guard *(uintptr_t*)cf == 0x010EFE14
//     (16-byte stub 0x010EF344 NEVER dereferenced past +0x04!):
//     +0x04 int32 balance_gbp, +0x84 fin_status, +0x85 in_admin, +0x265 pfa_embargo
// =============================================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <algorithm>

static constexpr uintptr_t VA_ECOBAL_VT_CLUB       = 0x010EFFCCu;
static constexpr uintptr_t VA_ECOBAL_VT_STADIUM    = 0x01108EFCu;
static constexpr uintptr_t VA_ECOBAL_VT_ACTUAL_CF  = 0x010EFE14u;
static constexpr uintptr_t VA_ECOBAL_VT_STUB_CF    = 0x010EF344u;

// -----------------------------------------------------------------------------
// 1. CENTRALIZED CALIBRATED COEFFICIENTS (ALL MODULES READ FROM HERE!)
// -----------------------------------------------------------------------------
namespace EcoBalCfg {
    // (A) i32 / i64 Overflow & Underflow Protection (50-60+ year stability)
    static constexpr int32_t CF_BAL_MAX_GBP           = 1800000000;        // £1.80B GBP safe saturating ceiling (< INT32_MAX)
    static constexpr int32_t CF_BAL_MIN_GBP           = -1500000000;       // £-1.50B GBP safe floor
    static constexpr int32_t FINREC_FIELD_MAX_GBP     = 1500000000;        // £1.50B GBP FINANCE_RECORD clamp
    static constexpr int64_t PERSONAL_CASH_MAX_GBP    = 50000000000LL;     // £50B int64_t ceiling (never wraps i64)
    static constexpr int64_t PERSONAL_CASH_MIN_GBP    = 0LL;               // Non-negative liquid cash floor

    // (B) Campus CAPEX, Progressive Nonlinear OPEX & 5-50y Infrastructure Aging
    static constexpr double  FACILITY_CAPEX_BASE_GBP  = 28000.0;           // Lv 1->2 base in raw FM06 GBP
    static constexpr double  FACILITY_CAPEX_GROWTH    = 1.275;             // Nonlinear exponential tier curve
    static constexpr int32_t FACILITY_CAPEX_MIN_GBP   = 25000;
    static constexpr int32_t FACILITY_CAPEX_MAX_GBP   = 4500000;           // Lv 19->20 ceiling (~€18M scaled)
    static constexpr double  YOUTH_CAPEX_RATIO        = 0.90;

    // Progressive monthly OPEX surcharge for elite bases (15..20) & large arenas
    static constexpr double  OPEX_ELITE_BASE_GBP      = 4200.0;            // Base monthly upkeep at Lv 15
    static constexpr double  OPEX_ELITE_EXP           = 1.38;              // Super-linear jump from Lv 15 -> 20
    static constexpr int32_t OPEX_STADIUM_PER_1K_GBP  = 850;               // Monthly arena upkeep per 1,000 seats above 10k
    static constexpr int32_t OPEX_ROOF_MONTHLY_GBP    = 4500;
    static constexpr int32_t OPEX_HEATING_MONTHLY_GBP = 2200;
    static constexpr int32_t OPEX_MONTHLY_MAX_GBP     = 420000;            // Hard monthly OPEX cap (~£5M/yr GBP)

    // Annual Wear & Technology Obsolescence
    static constexpr uint8_t PITCH_WEAR_BASE_YR       = 14u;               // Annual turf degradation (without heating +3)
    static constexpr uint8_t PITCH_WEAR_HEATED_YR     = 11u;               // Slightly gentler wear with undersoil heating
    static constexpr uint8_t PITCH_COND_MIN           = 25u;               // Never drops to 0
    static constexpr uint8_t STADIUM_WEAR_BASE_YR     = 4u;                // Annual stand wear (large arenas +1..2)
    static constexpr uint8_t STADIUM_COND_MIN         = 35u;
    static constexpr int     OBSOLESCENCE_NEGLECT_YRS = 10;                // 10y no investment + OPEX strain -> -1 on Lv 18..20
    static constexpr int     OBSOLESCENCE_HARD_YRS    = 12;                // 12y zero renovation -> -1 on Lv 18..20
    static constexpr uint8_t OBSOLESCENCE_ELITE_MIN   = 18u;               // Only top-tier tech decays from pure obsolescence
    static constexpr uint8_t CRISIS_DECAY_FLOOR       = 4u;                // Financial crisis cannot wipe pro base below 4

    // (C) AI World Parity (Summer Inter-Season Tick)
    static constexpr double  AI_UPGRADE_SURPLUS_MULT  = 2.20;              // AI pays full CAPEX only if balance >= 2.2x CAPEX
    static constexpr double  AI_ELITE_SURPLUS_MULT    = 2.85;              // Stricter cushion for Lv 16+ upgrades
    static constexpr int     AI_MAX_UPGRADES_PER_CLUB = 1;                 // Max +1 facility step per summer per club
    static constexpr uint8_t AI_PITCH_REPAIR_THRESH   = 56u;               // AI relays pitch when cond < 56%
    static constexpr uint8_t AI_STAD_REPAIR_THRESH    = 60u;               // AI refurbishes stands when cond < 60%

    // (D) Merch Studio 2.0 Anti-Inflation Caps (Strict <= 18% Annual Contribution!)
    static constexpr float   MERCH_HARD_CAP_BOOST_PCT = 18.0f;             // Calibrated down from 25% -> strict <= 18.0%
    static constexpr float   MERCH_SINGLE_LINE_MAX_PCT= 10.0f;             // Single merch line max 10% of annual base
    static constexpr int32_t MERCH_SEASON_NET_CAP_PCT = 18;                // Hard GBP net ceiling <= 18% of annual commercial base

    // (E) Sponsors 2.0 Non-Inflationary Corridors (Rep, Division Tier, Pro Status & Attendance Driven!)
    static constexpr double  SPON_REP_BASE_GBP        = 120000.0;          // Scaled by (rep/5000)^2 — ZERO year inflation!
    static constexpr double  SPON_ATT_COEFF_GBP       = 6.5;               // Scaled linearly by CLUB+0xF0 avg_attendance
    static constexpr double  SPON_SLOT_MULT[4]        = { 1.15, 0.78, 0.42, 1.35 };
    static constexpr int32_t SPON_ANNUAL_MIN_GBP      = 12000;
    static constexpr int32_t SPON_ANNUAL_MIN_LOW_GBP  = 1500;              // Lower-division / semi-pro floor (~€6.1K/yr)
    static constexpr int32_t SPON_ANNUAL_MAX_GBP      = 14000000;          // Hard realistic ceiling (~€56M scaled)
    static constexpr int     SPON_NAMING_FAN_PENALTY  = -10;

    // (F) Owner 2.0 Capital Controls & Defeat Thresholds
    static constexpr int64_t OWNER_FFP_INJECT_PCT     = 30LL;              // Max 30% of club valuation / season
    static constexpr int64_t OWNER_FFP_INJECT_MIN_GBP = 350000LL;
    static constexpr int64_t OWNER_FFP_INJECT_MAX_GBP = 12000000LL;
    static constexpr int     OWNER_LBO_MISS_LIMIT     = 2;                 // 2 consecutive missed quarters -> Forced Exit
    static constexpr int     OWNER_EGM_FAN_CRIT       = 30;                // <30% fan trust with <51% stake / PLC -> EGM
    static constexpr int     OWNER_EGM_FAN_INSTANT    = 22;

    // (G) Medical Center Fatigue Corridor & Dynasty Son Pyramid
    static constexpr int     MED_JADE_RELIEF_PCT[6]   = { 5, 5, 7, 10, 12, 15 }; // Strict 5..15% corridor
    static constexpr int16_t MED_JADE_SAFE_FLOOR      = 30;                // Never zeroes Jadedness
    static constexpr int16_t SON_PA_MIN               = 65;
    static constexpr int16_t SON_PA_MAX               = 180;               // Strictly 0% > 180 (and 0% > 185)

    // (H) Sidecar JSON Size & Compaction Limits (60+ Seasons)
    static constexpr int     SIDECAR_DETAIL_SEASONS   = 5;                 // Keep detailed logs for last 5 seasons
    static constexpr size_t  SIDECAR_MAX_BYTES        = 256u * 1024u;      // Strict < 256 KB ceiling even at Season 60
    static constexpr double  SIDECAR_MAX_IO_MS        = 5.0;               // Strict < 5 ms serialize/deserialize budget

    // (I) Phase 1A: Market Manager Contracts & Personal Life 2.0 Comfort Tiers (raw FM06 GBP; ~EUR / 4.06)
    static constexpr double  EUR_PER_RAW_GBP          = 4.06;              // CurrencyScale x2.80 display alignment (1 GBP int ~= EUR 4.06)
    static constexpr int64_t LIFE_BURN_MONTHLY_GBP[4] = {
        550LL,    // Tier 0 (Modest):      ~€2.2k/mo (~€27k/yr) — affordable for small top-flight / semi-pro
        2200LL,   // Tier 1 (Comfortable): ~€8.9k/mo (~€107k/yr) — fits European mid-table (Heracles / Slovácko)
        8500LL,   // Tier 2 (Premium):     ~€34.5k/mo (~€414k/yr) — fits Top-5 upper / UEL managers
        28000LL   // Tier 3 (Lavish):      ~€113.7k/mo (~€1.36M/yr) — UCL giants, veterans & club owners
    };
    static constexpr int64_t LIFE_CHARITY_MONTHLY_GBP = 600LL;             // ~€2.4k/mo local charity contribution
}

// Module 49 hook: single clean economy multiplier for Campus / Merch / Sponsors / Personal Life
//   - Returns 1.00 for modern 2024/25 & 2026/27 profiles (zero drift on modern saves)
//   - Returns E(cur_year) for classic <2024 profiles when [MultiEra] DynamicEconomy=1
static inline double eco_bal_era_economy_mult(uint16_t cur_year = 0u) {
    return (cur_year > 0u) ? era_economy_multiplier(cur_year) : era_economy_current_multiplier();
}

static inline double eco_bal_effective_eur_per_raw_gbp(uint16_t cur_year = 0u) {
    if (era_is_modern_formats() || era_start_year() >= 2024u) {
        return EcoBalCfg::EUR_PER_RAW_GBP;
    }
    return 1.45 * eco_bal_era_economy_mult(cur_year);
}

// -----------------------------------------------------------------------------
// 1B. MARKET STARTING CONTRACT FOR NEW HUMAN MANAGERS (6 TIERS, ZERO AI IMPACT)
// -----------------------------------------------------------------------------
// Maps HUMAN_NON_PLAYER starting reputation (0..10000) to Past Experience tier 0..4:
//   0 = Sunday League, 1 = Semi-Pro, 2 = Auto/Pro, 3 = Former Pro, 4 = International
static inline int eco_bal_infer_past_exp_from_rep_pure(int16_t np_rep) {
    if (np_rep <= 1800) return 0; // Sunday League / Rookie
    if (np_rep <= 3400) return 1; // Semi-Pro
    if (np_rep <= 5200) return 2; // Pro / Auto
    if (np_rep <= 7200) return 3; // National / Experienced Pro
    return 4;                     // International Footballer
}

static inline double eco_bal_past_exp_mult_pure(int past_exp_tier) {
    switch (past_exp_tier) {
        case 0:  return 0.60; // Rookie: ~0.55..0.75x
        case 1:  return 0.72;
        case 2:  return 0.88;
        case 3:  return 1.00;
        case 4:  return 1.12; // Experienced/International: ~0.90..1.15x
        default: return 0.88;
    }
}

// Computes realistic market starting weekly wage in internal raw FM 2006 GBP (display EUR ~= raw * 4.06):
//   - Amateur (pro_status == 3):                                   €0/wk
//   - Semi-Pro / micro club (rep < 2000):                          ~€300 - €1,500/wk  (€15k - €80k/yr)
//   - Small top division (e.g. Flora Tallinn, rep ~2500..4000):    ~€1,500 - €5,000/wk (€80k - €260k/yr)
//   - European mid-table (e.g. Heracles/Slovácko, rep ~5000..6800):~€5,000 - €18,000/wk (€260k - €950k/yr)
//   - Top-5 upper / UEL level (rep ~7000..8300):                   ~€20,000 - €65,000/wk (€1.0M - €3.4M/yr)
//   - UCL Giant (rep ~8500..10000):                                ~€70,000 - €220,000/wk (€3.6M - €11.5M/yr)
//   - Budget ceiling: <= 3.5%..6.0% of club weekly wage budget (when > 0).
static inline int32_t eco_bal_compute_market_human_wage_gbp_pure(
    int16_t club_rep, uint8_t pro_status,
    int32_t weekly_wage_budget_gbp, int32_t club_balance_gbp,
    int32_t avg_squad_weekly_wage_gbp, int past_exp_tier) {
    if (pro_status == 3u) return 0; // Amateur club -> €0/wk

    int rep = static_cast<int>(club_rep);
    if (rep < 100) rep = 100;
    if (rep > 10000) rep = 10000;

    // Piecewise-linear anchor curve in target display EUR/week at baseline experience (1.00x)
    struct Knot { int rep; double eur_wk; };
    static constexpr Knot kKnots[] = {
        {   100,    350.0 },
        {  1200,    700.0 },
        {  2000,   1450.0 },
        {  2500,   2000.0 },
        {  3200,   3100.0 },
        {  4000,   4600.0 },
        {  5000,   6800.0 },
        {  6000,  11500.0 },
        {  6800,  17500.0 },
        {  7000,  22000.0 },
        {  7700,  40000.0 },
        {  8300,  62000.0 },
        {  8500,  78000.0 },
        {  9200, 140000.0 },
        { 10000, 210000.0 }
    };
    static constexpr int kNumKnots = static_cast<int>(sizeof(kKnots) / sizeof(kKnots[0]));

    double base_eur = kKnots[0].eur_wk;
    for (int i = 0; i < kNumKnots - 1; ++i) {
        if (rep <= kKnots[i + 1].rep) {
            double span = static_cast<double>(kKnots[i + 1].rep - kKnots[i].rep);
            double t = (span > 0.0) ? (static_cast<double>(rep - kKnots[i].rep) / span) : 0.0;
            if (t < 0.0) t = 0.0;
            if (t > 1.0) t = 1.0;
            base_eur = kKnots[i].eur_wk + t * (kKnots[i + 1].eur_wk - kKnots[i].eur_wk);
            break;
        }
    }
    if (rep >= kKnots[kNumKnots - 1].rep) base_eur = kKnots[kNumKnots - 1].eur_wk;

    // Semi-Pro clubs (pro_status == 2) pay ~0.70x of pro peers
    if (pro_status == 2u) base_eur *= 0.72;

    // Past Experience modifier (0.60x rookie .. 1.12x international)
    double exp_mult = eco_bal_past_exp_mult_pure(past_exp_tier);
    double raw_gbp  = (base_eur * exp_mult) / EcoBalCfg::EUR_PER_RAW_GBP;

    // Soft 25% anchor toward actual first-team average weekly wage (keeps manager aligned with squad scale!)
    if (avg_squad_weekly_wage_gbp > 0) {
        double sq_ref = static_cast<double>(avg_squad_weekly_wage_gbp) * (rep >= 7000 ? 1.35 : 1.15);
        double lo_ref = raw_gbp * 0.65;
        double hi_ref = raw_gbp * 1.45;
        if (sq_ref < lo_ref) sq_ref = lo_ref;
        if (sq_ref > hi_ref) sq_ref = hi_ref;
        raw_gbp = raw_gbp * 0.75 + sq_ref * 0.25;
    }

    // Financial health gentle scaling (-12% if club balance negative, +6% if wealthy surplus)
    if (club_balance_gbp < -500000)      raw_gbp *= 0.88;
    else if (club_balance_gbp > 15000000) raw_gbp *= 1.06;

    // Strict club wage-budget ceiling (~3.5%..6.0% of club weekly wage budget when available!)
    if (weekly_wage_budget_gbp > 0) {
        double cap_frac = (club_balance_gbp < 0) ? 0.038 : ((club_balance_gbp > 10000000 || rep >= 8000) ? 0.058 : 0.048);
        double max_by_budget = static_cast<double>(weekly_wage_budget_gbp) * cap_frac;
        // Minimum sensible pro floor (~€250/wk) if club isn't bankrupt
        double min_floor = (pro_status == 2u) ? (220.0 / EcoBalCfg::EUR_PER_RAW_GBP) : (300.0 / EcoBalCfg::EUR_PER_RAW_GBP);
        if (max_by_budget < min_floor) max_by_budget = min_floor;
        if (raw_gbp > max_by_budget) raw_gbp = max_by_budget;
    }

    // Clamp to global market sanity envelope (€250/wk .. €225,000/wk -> 60 .. 55,400 raw GBP/wk)
    int32_t out = static_cast<int32_t>(raw_gbp + 0.5);
    if (out < 60) out = 60;
    if (out > 55400) out = 55400;
    // Crisp rounding (nearest £10 below £500, nearest £50 below £5,000, nearest £250 above)
    if (out >= 5000)     out = ((out + 125) / 250) * 250;
    else if (out >= 500) out = ((out + 25)  / 50)  * 50;
    else                 out = ((out + 5)   / 10)  * 10;
    return out;
}

// Auto-picks starting Comfort Tier (0..3) so small-club managers start cleanly on Tier 0 Modest (saving money!),
// mid-table on Tier 1 Comfortable, Top-5 upper on Tier 2 Premium, UCL giants/Owners on Tier 3 Lavish!
static inline uint8_t eco_bal_auto_lifestyle_tier_pure(int32_t weekly_wage_gbp, bool is_owner, int64_t owner_cash_gbp) {
    if (is_owner) {
        if (owner_cash_gbp >= 10000000LL) return 3u;
        if (owner_cash_gbp >= 2000000LL)  return 2u;
        if (owner_cash_gbp >= 400000LL)   return 1u;
        return 0u;
    }
    if (weekly_wage_gbp <= 0) return 0u;
    int64_t gross_mo = (static_cast<int64_t>(weekly_wage_gbp) * 52LL) / 12LL;
    int64_t annual   = static_cast<int64_t>(weekly_wage_gbp) * 52LL;
    int tax_pct = (annual <= 100000LL) ? 25 : ((annual <= 350000LL) ? 32 : ((annual <= 1000000LL) ? 38 : ((annual <= 2500000LL) ? 42 : 45)));
    int64_t net_mo   = (gross_mo * (100 - tax_pct)) / 100LL;
    // Pick highest tier whose monthly cost is <= 36% of net monthly salary (ensures healthy savings!)
    uint8_t best = 0u;
    for (uint8_t t = 0u; t < 4u; ++t) {
        if (EcoBalCfg::LIFE_BURN_MONTHLY_GBP[t] * 100LL <= net_mo * 36LL) {
            best = t;
        }
    }
    return best;
}

// Realistic starting Personal Cash savings for Manager / DoF (~2..6 months starting salary + Past Experience bonus)
static inline int64_t eco_bal_starting_personal_cash_gbp_pure(int32_t weekly_wage_gbp, int past_exp_tier) {
    int exp = (past_exp_tier < 0) ? 0 : ((past_exp_tier > 4) ? 4 : past_exp_tier);
    int64_t months = 2 + exp; // 2..6 months of starting salary
    int64_t sal_sav = (weekly_wage_gbp > 0) ? ((static_cast<int64_t>(weekly_wage_gbp) * 52LL * months) / 12LL) : 0LL;
    static constexpr int64_t kExpSavingsGbp[5] = {
        1500LL,   // Sunday League (~€6k)
        4000LL,   // Semi-Pro (~€16k)
        14000LL,  // Auto / Pro (~€57k)
        42000LL,  // Former Pro (~€170k)
        115000LL  // International (~€467k)
    };
    int64_t tot = sal_sav + kExpSavingsGbp[exp];
    if (tot < 1500LL)    tot = 1500LL;
    if (tot > 1500000LL) tot = 1500000LL; // Never crowds out Owner starting capital
    return (tot / 500LL) * 500LL;
}

// Division-tier & professional-status commercial multiplier for Sponsors 2.0:
//   - div_rep <= 0 (unknown / offline mock without division): 1.00x (preserves legacy tests)
//   - Top-5 D1 (17..20): 1.00x | Upper D1 (14..16): 0.72x | Mid D1 / Top D2 (11..13): 0.40x
//   - Tier 3 (8..10): 0.18x | Tier 4 / Serie D (5..7): 0.075x | Tier 5+ / Regional (1..4): 0.035x
//   - Semi-Pro (pro_status==2): 0.65x | Amateur (pro_status==3): 0.25x
static inline double eco_bal_sponsor_div_pro_mult_pure(int32_t div_rep, uint8_t pro_status) {
    double m = 1.0;
    if (div_rep > 0) {
        if      (div_rep >= 17) m = 1.00;
        else if (div_rep >= 14) m = 0.72;
        else if (div_rep >= 11) m = 0.40;
        else if (div_rep >= 8)  m = 0.18;
        else if (div_rep >= 5)  m = 0.075;
        else                    m = 0.035;
    }
    if (pro_status == 2u)      m *= 0.65;
    else if (pro_status == 3u) m *= 0.25;
    return m;
}

// -----------------------------------------------------------------------------
// 2. SATURATING i32 / i64 OVERFLOW GUARDS (0 WRAP-AROUNDS OVER 60+ SEASONS!)
// -----------------------------------------------------------------------------
static inline bool eco_bal_is_actual_cf_strict(const void* cf_ptr) {
    if (!cf_ptr) return false;
    return (*reinterpret_cast<const uintptr_t*>(cf_ptr) == VA_ECOBAL_VT_ACTUAL_CF);
}

static inline int32_t eco_bal_clamp_i32_gbp(int64_t v) {
    if (v > static_cast<int64_t>(EcoBalCfg::CF_BAL_MAX_GBP)) return EcoBalCfg::CF_BAL_MAX_GBP;
    if (v < static_cast<int64_t>(EcoBalCfg::CF_BAL_MIN_GBP)) return EcoBalCfg::CF_BAL_MIN_GBP;
    return static_cast<int32_t>(v);
}

static inline int32_t eco_bal_clamp_finrec_gbp(int64_t v) {
    if (v > static_cast<int64_t>(EcoBalCfg::FINREC_FIELD_MAX_GBP)) return EcoBalCfg::FINREC_FIELD_MAX_GBP;
    if (v < -static_cast<int64_t>(EcoBalCfg::FINREC_FIELD_MAX_GBP)) return -EcoBalCfg::FINREC_FIELD_MAX_GBP;
    return static_cast<int32_t>(v);
}

static inline int64_t eco_bal_add_i64_saturating(int64_t cur, int64_t delta,
                                                 int64_t lo = EcoBalCfg::PERSONAL_CASH_MIN_GBP,
                                                 int64_t hi = EcoBalCfg::PERSONAL_CASH_MAX_GBP) {
    if (delta > 0 && cur > hi - delta) return hi;
    if (delta < 0 && cur < lo - delta) return lo;
    int64_t res = cur + delta;
    if (res > hi) res = hi;
    if (res < lo) res = lo;
    return res;
}

// Binary-verified running-ledger offset on ACTUAL_CLUB_FINANCE (vt 0x010EFE14) matching
// native methods 0x00A7C8D0..0x00A7CC20 (which update balance +0x04, running ledger, ThisMonth +0xB4, ThisSeason +0x17C!)
static inline uint32_t eco_bal_finrec_running_offset_pure(uint32_t field_off) {
    if (field_off >= 0x04u && field_off <= 0x30u && (field_off & 3u) == 0u) return field_off + 0x24u; // Expenses -> +0x28..+0x54
    if (field_off == 0x34u) return 0x58u;                                                             // Gate Receipts
    if (field_off == 0x38u) return 0x80u;                                                             // Match Day Income
    if (field_off >= 0x3Cu && field_off <= 0x5Cu && (field_off & 3u) == 0u) return field_off + 0x20u; // Other..Sponsorship -> +0x5C..+0x7C
    return 0u;
}

// Strict vtable-guarded 3-ledger accounting update on ACTUAL_CLUB_FINANCE (running + ThisMonth + ThisSeason)!
static inline void eco_bal_post_finrec_delta_pure(uint8_t* cf_ptr, uint32_t field_off, int64_t delta_gbp) {
    if (!eco_bal_is_actual_cf_strict(cf_ptr) || delta_gbp == 0 || field_off < 0x04u || field_off > 0x5Cu) return;
    uint32_t run_off = eco_bal_finrec_running_offset_pure(field_off);
    if (run_off != 0u) {
        int32_t* pr = reinterpret_cast<int32_t*>(cf_ptr + run_off);
        *pr = eco_bal_clamp_finrec_gbp(static_cast<int64_t>(*pr) + delta_gbp);
    }
    static constexpr uint32_t kRecOffs[2] = { 0xB4u, 0x17Cu };
    for (int i = 0; i < 2; ++i) {
        int32_t* p = reinterpret_cast<int32_t*>(cf_ptr + kRecOffs[i] + field_off);
        *p = eco_bal_clamp_finrec_gbp(static_cast<int64_t>(*p) + delta_gbp);
    }
}

// Strict vtable-guarded saturating write to ACTUAL_CLUB_FINANCE+0x04!
// Rejects stub 0x010EF344 and guarantees ZERO i32 overflow wrap-around.
static inline bool eco_bal_cf_add_saturating_pure(uint8_t* cf_ptr, int64_t delta_gbp, int32_t* out_new_bal = nullptr) {
    if (!eco_bal_is_actual_cf_strict(cf_ptr)) return false;
    int32_t* p_bal = reinterpret_cast<int32_t*>(cf_ptr + 0x04u);
    int64_t  sum   = static_cast<int64_t>(*p_bal) + delta_gbp;
    int32_t  clamped = eco_bal_clamp_i32_gbp(sum);
    *p_bal = clamped;
    if (out_new_bal) *out_new_bal = clamped;
    return true;
}

// -----------------------------------------------------------------------------
// 3. PROGRESSIVE NONLINEAR CAMPUS OPEX (ELITE 17..20 & LARGE STADIUMS!)
// -----------------------------------------------------------------------------
static inline int32_t eco_bal_progressive_monthly_opex_gbp_pure(
    uint8_t train_lv, uint8_t youth_lv, uint8_t med_lv, uint8_t scout_lv,
    int32_t stad_cap, bool has_roof, bool has_heating, int16_t club_rep) {
    double opex = 0.0;
    // Super-linear upkeep for elite facilities (Lv 15..20)
    auto tier_upkeep = [](uint8_t lv) -> double {
        if (lv <= 10u) return static_cast<double>(lv) * 180.0;
        if (lv <= 14u) return 1800.0 + static_cast<double>(lv - 10u) * 650.0;
        return EcoBalCfg::OPEX_ELITE_BASE_GBP * pow(EcoBalCfg::OPEX_ELITE_EXP, static_cast<double>(lv - 14u));
    };
    opex += tier_upkeep(train_lv);
    opex += tier_upkeep(youth_lv) * 0.80;
    if (med_lv > 1u)   opex += static_cast<double>(med_lv - 1u) * static_cast<double>(med_lv) * 1100.0;
    if (scout_lv > 1u) opex += static_cast<double>(scout_lv - 1u) * static_cast<double>(scout_lv) * 1250.0;

    // Large stadium structural upkeep
    if (stad_cap > 10000) {
        opex += (static_cast<double>(stad_cap - 10000) / 1000.0) * static_cast<double>(EcoBalCfg::OPEX_STADIUM_PER_1K_GBP);
    }
    if (has_roof)    opex += static_cast<double>(EcoBalCfg::OPEX_ROOF_MONTHLY_GBP);
    if (has_heating) opex += static_cast<double>(EcoBalCfg::OPEX_HEATING_MONTHLY_GBP);

    // Gentle league-economy factor from club reputation (0.65x for minors .. 1.35x for mega-clubs)
    double rep_clamped = static_cast<double>(std::max<int>(1000, std::min<int>(10000, club_rep)));
    double econ_scale  = 0.65 + 0.70 * (rep_clamped / 10000.0);
    int32_t out = static_cast<int32_t>(opex * econ_scale);
    if (out < 0) out = 0;
    if (out > EcoBalCfg::OPEX_MONTHLY_MAX_GBP) out = EcoBalCfg::OPEX_MONTHLY_MAX_GBP;
    return out;
}

// -----------------------------------------------------------------------------
// 4. INFRASTRUCTURE AGING, WEAR & TECHNOLOGY OBSOLESCENCE (5-50 YEARS)
// -----------------------------------------------------------------------------
struct EcoAgingStepResult {
    uint8_t pitch_wear_applied;
    uint8_t stadium_wear_applied;
    bool    training_obsoleted;
    bool    youth_obsoleted;
};

static inline EcoAgingStepResult eco_bal_apply_annual_aging_pure(
    uint8_t* club_ptr, uint8_t* stad_ptr,
    int years_without_invest, bool opex_cut_or_deficit,
    int* io_years_without_invest) {
    EcoAgingStepResult res{};

    // 1. Stadium & Pitch Wear (requires periodic turf relay & stand refurbishment!)
    if (stad_ptr && *reinterpret_cast<const uintptr_t*>(stad_ptr) == VA_ECOBAL_VT_STADIUM) {
        uint8_t flags = stad_ptr[0x44u];
        bool has_heat = (flags & 0x02u) != 0u;
        int32_t cap   = *reinterpret_cast<const int32_t*>(stad_ptr + 0x34u);

        uint8_t p_wear = has_heat ? EcoBalCfg::PITCH_WEAR_HEATED_YR : EcoBalCfg::PITCH_WEAR_BASE_YR;
        uint8_t p_cur  = stad_ptr[0x52u];
        if (p_cur == 0u || p_cur > 100u) p_cur = 85u;
        uint8_t p_new  = (p_cur > EcoBalCfg::PITCH_COND_MIN + p_wear)
                       ? static_cast<uint8_t>(p_cur - p_wear) : EcoBalCfg::PITCH_COND_MIN;
        res.pitch_wear_applied = static_cast<uint8_t>(p_cur > p_new ? (p_cur - p_new) : 0u);
        stad_ptr[0x52u] = p_new;

        uint8_t s_wear = EcoBalCfg::STADIUM_WEAR_BASE_YR + (cap >= 45000 ? 2u : (cap >= 20000 ? 1u : 0u));
        uint8_t s_cur  = stad_ptr[0x53u];
        if (s_cur == 0u || s_cur > 100u) s_cur = 88u;
        uint8_t s_new  = (s_cur > EcoBalCfg::STADIUM_COND_MIN + s_wear)
                       ? static_cast<uint8_t>(s_cur - s_wear) : EcoBalCfg::STADIUM_COND_MIN;
        res.stadium_wear_applied = static_cast<uint8_t>(s_cur > s_new ? (s_cur - s_new) : 0u);
        stad_ptr[0x53u] = s_new;
    }

    // 2. Elite Technology Obsolescence (10y neglect + OPEX strain OR 12y zero renovation -> -1 on Lv 18..20!)
    if (club_ptr && *reinterpret_cast<const uintptr_t*>(club_ptr) == VA_ECOBAL_VT_CLUB) {
        bool trigger = (years_without_invest >= EcoBalCfg::OBSOLESCENCE_HARD_YRS) ||
                       (opex_cut_or_deficit && years_without_invest >= EcoBalCfg::OBSOLESCENCE_NEGLECT_YRS);
        if (trigger) {
            uint8_t tr = club_ptr[0xEBu];
            uint8_t yt = club_ptr[0xE1u];
            if (tr >= EcoBalCfg::OBSOLESCENCE_ELITE_MIN && tr <= 20u) {
                club_ptr[0xEBu] = static_cast<uint8_t>(tr - 1u);
                if (club_ptr[0xE0u] > club_ptr[0xEBu]) club_ptr[0xE0u] = club_ptr[0xEBu];
                res.training_obsoleted = true;
            } else if (yt >= EcoBalCfg::OBSOLESCENCE_ELITE_MIN && yt <= 20u) {
                club_ptr[0xE1u] = static_cast<uint8_t>(yt - 1u);
                res.youth_obsoleted = true;
            }
            if ((res.training_obsoleted || res.youth_obsoleted) && io_years_without_invest) {
                *io_years_without_invest = 0; // Reset obsolescence clock after -1 decay
            }
        }
    }
    return res;
}

// -----------------------------------------------------------------------------
// 5. HONEST AI CLUB PARITY (ANNUAL SUMMER TICK — PRESERVES WORLD PYRAMID!)
// -----------------------------------------------------------------------------
static inline uint8_t eco_bal_ai_target_facility_cap_pure(int16_t club_rep) {
    if (club_rep >= 9100) return 20u;
    if (club_rep >= 8400) return 19u;
    if (club_rep >= 7200) return 17u;
    if (club_rep >= 5800) return 15u;
    if (club_rep >= 4200) return 12u;
    if (club_rep >= 2600) return 9u;
    return 7u;
}

static inline int32_t eco_bal_facility_capex_gbp_pure(uint8_t cur_lv_1_20) {
    int lv = (cur_lv_1_20 < 1u) ? 1 : (cur_lv_1_20 > 19u ? 19 : static_cast<int>(cur_lv_1_20));
    double raw = EcoBalCfg::FACILITY_CAPEX_BASE_GBP * pow(EcoBalCfg::FACILITY_CAPEX_GROWTH, static_cast<double>(lv - 1));
    int32_t gbp = static_cast<int32_t>((static_cast<int64_t>(raw) / 5000LL) * 5000LL);
    if (gbp < EcoBalCfg::FACILITY_CAPEX_MIN_GBP) gbp = EcoBalCfg::FACILITY_CAPEX_MIN_GBP;
    if (gbp > EcoBalCfg::FACILITY_CAPEX_MAX_GBP) gbp = EcoBalCfg::FACILITY_CAPEX_MAX_GBP;
    return gbp;
}

static inline int32_t eco_bal_safe_reserve_gbp_pure(int16_t club_rep) {
    if (club_rep >= 7500) return 500000;
    if (club_rep >= 5000) return 150000;
    if (club_rep >= 2500) return 40000;
    return 10000;
}

struct EcoAiParityTickResult {
    bool    processed;         // false if stub 0x010EF344, admin, embargo, or invalid
    bool    skipped_stub;
    bool    upgraded_train;
    bool    upgraded_youth;
    bool    repaired_pitch;
    bool    repaired_stadium;
    bool    decayed_crisis_or_age;
    int32_t capex_paid_gbp;
};

// Runs once per summer for a single AI club in g_CLUB_DB (strict 0x010EFE14 vtable guard!).
static inline EcoAiParityTickResult eco_bal_ai_club_annual_tick_pure(
    uint8_t* club_ptr, uint8_t* stad_ptr, uint8_t* cf_ptr,
    int16_t club_rep, int16_t cur_year) {
    EcoAiParityTickResult res{};
    if (!club_ptr || *reinterpret_cast<const uintptr_t*>(club_ptr) != VA_ECOBAL_VT_CLUB) return res;
    if (!cf_ptr) return res;
    uintptr_t cf_vt = *reinterpret_cast<const uintptr_t*>(cf_ptr);
    if (cf_vt != VA_ECOBAL_VT_ACTUAL_CF) {
        if (cf_vt == VA_ECOBAL_VT_STUB_CF) res.skipped_stub = true;
        return res;
    }
    // Skip Administration (+0x85) and PFA Embargo (+0x265)
    if (cf_ptr[0x85u] != 0u || cf_ptr[0x265u] != 0u) return res;

    res.processed = true;
    int32_t cuid = *reinterpret_cast<const int32_t*>(club_ptr + 0x14u);
    int32_t bal  = *reinterpret_cast<const int32_t*>(cf_ptr + 0x04u);
    int8_t  fst  = static_cast<int8_t>(cf_ptr[0x84u]);
    int32_t safe_floor = eco_bal_safe_reserve_gbp_pure(club_rep);
    uint8_t target_cap = eco_bal_ai_target_facility_cap_pure(club_rep);

    uint32_t h = (static_cast<uint32_t>(cuid) * 2654435761u) ^ (static_cast<uint32_t>(cur_year) * 2246822519u);
    h ^= (h >> 16);

    // 1. Stadium & Pitch Wear + Honest AI Maintenance (full CAPEX deducted from CF+0x04!)
    if (stad_ptr && *reinterpret_cast<const uintptr_t*>(stad_ptr) == VA_ECOBAL_VT_STADIUM) {
        eco_bal_apply_annual_aging_pure(nullptr, stad_ptr, 0, false, nullptr);
        int32_t cap = *reinterpret_cast<const int32_t*>(stad_ptr + 0x34u);
        if (stad_ptr[0x52u] < EcoBalCfg::AI_PITCH_REPAIR_THRESH) {
            int32_t rl_cpx = std::max(30000, static_cast<int32_t>(30000 + club_rep * 10));
            rl_cpx = (rl_cpx / 5000) * 5000;
            if (static_cast<int64_t>(bal) >= static_cast<int64_t>(rl_cpx) * 2LL + safe_floor) {
                eco_bal_cf_add_saturating_pure(cf_ptr, -rl_cpx, &bal);
                stad_ptr[0x52u] = 96u;
                res.repaired_pitch = true;
                res.capex_paid_gbp += rl_cpx;
            }
        }
        if (stad_ptr[0x53u] < EcoBalCfg::AI_STAD_REPAIR_THRESH) {
            int32_t st_cpx = std::max(45000, ((100 - static_cast<int>(stad_ptr[0x53u])) * std::max(4000, cap)) / 80);
            st_cpx = (st_cpx / 5000) * 5000;
            if (static_cast<int64_t>(bal) >= static_cast<int64_t>(st_cpx) * 2LL + safe_floor) {
                eco_bal_cf_add_saturating_pure(cf_ptr, -st_cpx, &bal);
                stad_ptr[0x53u] = 95u;
                res.repaired_stadium = true;
                res.capex_paid_gbp += st_cpx;
            }
        }
    }

    // 2. Facility Upgrade (strictly requires balance >= 2.2x CAPEX + lagging below rep-based target_cap!)
    uint8_t tr = club_ptr[0xEBu];
    uint8_t yt = club_ptr[0xE1u];
    if (tr < 1u || tr > 20u) tr = 8u;
    if (yt < 1u || yt > 20u) yt = 7u;

    bool tried_upgrade = false;
    if (tr < target_cap && tr < 20u) {
        int32_t cpx = eco_bal_facility_capex_gbp_pure(tr);
        double mult = (tr >= 16u) ? EcoBalCfg::AI_ELITE_SURPLUS_MULT : EcoBalCfg::AI_UPGRADE_SURPLUS_MULT;
        int64_t req = static_cast<int64_t>(static_cast<double>(cpx) * mult) + safe_floor;
        if (static_cast<int64_t>(bal) >= req && (h % 100u) < 42u) {
            eco_bal_cf_add_saturating_pure(cf_ptr, -cpx, &bal);
            uint8_t nlv = static_cast<uint8_t>(tr + 1u);
            club_ptr[0xEBu] = nlv;
            if (club_ptr[0xE0u] < nlv) club_ptr[0xE0u] = nlv;
            res.upgraded_train = true;
            res.capex_paid_gbp += cpx;
            tried_upgrade = true;
        }
    }
    if (!tried_upgrade && yt < target_cap && yt < 20u) {
        int32_t cpx = static_cast<int32_t>(eco_bal_facility_capex_gbp_pure(yt) * EcoBalCfg::YOUTH_CAPEX_RATIO);
        cpx = std::max(25000, (cpx / 5000) * 5000);
        double mult = (yt >= 16u) ? EcoBalCfg::AI_ELITE_SURPLUS_MULT : EcoBalCfg::AI_UPGRADE_SURPLUS_MULT;
        int64_t req = static_cast<int64_t>(static_cast<double>(cpx) * mult) + safe_floor;
        if (static_cast<int64_t>(bal) >= req && ((h >> 8) % 100u) < 35u) {
            eco_bal_cf_add_saturating_pure(cf_ptr, -cpx, &bal);
            club_ptr[0xE1u] = static_cast<uint8_t>(yt + 1u);
            res.upgraded_youth = true;
            res.capex_paid_gbp += cpx;
            tried_upgrade = true;
        }
    }

    // 3. Prolonged Crisis / Over-Tier / Periodic Elite Tech Obsolescence (keeps world pyramid dynamic in 2030/2055/2075!)
    if (!tried_upgrade) {
        bool in_crisis = (bal < -safe_floor) || (fst <= 1 && bal < 0);
        bool over_tier = (tr > target_cap + 2u) || (yt > target_cap + 2u);
        bool elite_age = (tr >= EcoBalCfg::OBSOLESCENCE_ELITE_MIN && static_cast<int64_t>(bal) < static_cast<int64_t>(eco_bal_facility_capex_gbp_pure(tr)) * 2LL);
        bool tech_wave = (tr >= 19u) && (((h >> 16) % 100u) < 10u); // ~10%/yr global tech-generation turnover on Lv 19-20!
        if (tech_wave ||
            (in_crisis && ((h >> 12) % 100u) < 30u) ||
            (over_tier && ((h >> 12) % 100u) < 22u) ||
            (elite_age && ((h >> 12) % 100u) < 14u)) {
            if (tr > EcoBalCfg::CRISIS_DECAY_FLOOR && (tr >= yt || yt <= EcoBalCfg::CRISIS_DECAY_FLOOR)) {
                club_ptr[0xEBu] = static_cast<uint8_t>(tr - 1u);
                if (club_ptr[0xE0u] > club_ptr[0xEBu]) club_ptr[0xE0u] = club_ptr[0xEBu];
                res.decayed_crisis_or_age = true;
            } else if (yt > EcoBalCfg::CRISIS_DECAY_FLOOR) {
                club_ptr[0xE1u] = static_cast<uint8_t>(yt - 1u);
                res.decayed_crisis_or_age = true;
            }
        }
    }
    return res;
}

// -----------------------------------------------------------------------------
// 6. COMPACT 5-SEASON HISTORY ARCHIVE STRUCT (PREVENTS 60Y SIDECAR BLOAT!)
// -----------------------------------------------------------------------------
struct EcoCompactedLedger {
    int32_t seasons_archived;
    int32_t builds_archived;
    int64_t capex_archived_gbp;
    int32_t deals_archived;
    int64_t deals_profit_archived_gbp;
    int32_t merch_batches_archived;
    int64_t merch_net_archived_gbp;
    int16_t last_compacted_year;
};
