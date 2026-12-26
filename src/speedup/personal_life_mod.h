// =============================================================================
// Module 41B: Adult Career Personal Life System — Zero Sims Gimmicks (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [PersonalLife] Enabled=1 (0 overhead
// when disabled). Focuses exclusively on 4 grounded career-impacting axes:
//   1. Family & Relocation Friction: Single / Partner / Family + Home Nation.
//      Frequent cross-border moves (<24 months) raise family_strain (0..100),
//      applying a negotiation/focus penalty until vacation or relocation package.
//      Rare 10+ season milestone: Academy Son / Youth Prodigy legacy event!
//   2. Burnout & Health (0..100): builds from losing runs, relegation fights,
//      board conflicts & workload; relieved by delegation & off-season rest.
//      At burnout >= 90 -> mandatory 14-day medical leave (Assistant manages
//      matches!) and temporary motivation penalty.
//   3. Lifestyle Tier (4 abstract tiers: Modest / Comfort / Premium / Tycoon):
//      fixed monthly burn rate out of personal cash. Higher tier boosts top
//      agent & investor negotiation weight, but drains savings rapidly if sacked!
//   4. Public Image & Network: Local City Charity Foundation (bolsters fan &
//      board patience) + Insider Network (early intel on distressed clubs).
// =============================================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "owner_takeover_mod.h"

enum PersonalFamilyStatus : uint8_t {
    PL_FAM_SINGLE  = 0,
    PL_FAM_PARTNER = 1,
    PL_FAM_FAMILY  = 2,
};

enum PersonalLifestyleTier : uint8_t {
    PL_LIFE_MODEST  = 0, // £2k/mo   (~€5.6k/mo scaled), neg bonus +0
    PL_LIFE_COMFORT = 1, // £8k/mo   (~€22k/mo scaled),  neg bonus +2
    PL_LIFE_PREMIUM = 2, // £26k/mo  (~€73k/mo scaled),  neg bonus +5
    PL_LIFE_TYCOON  = 3, // £85k/mo  (~€238k/mo scaled), neg bonus +9
};

struct PersonalLifeState {
    uint8_t family_status;             // PersonalFamilyStatus (0..2)
    int32_t home_nation_uid;           // Native NATION UID of manager's home country
    int32_t current_nation_uid;        // Active club's NATION UID
    int32_t last_relocation_abs_day;   // In-game day of last cross-border move
    int     family_strain;             // 0..100 (>45 imposes focus/negotiation friction)
    bool    relocation_pkg_active;     // Cleared on next move; halves relocation strain

    int     burnout;                   // 0..100 (>=90 triggers 14-day medical leave!)
    int     medical_leave_days_left;   // 0..14 (while >0, Assistant runs matchday!)
    int     motivation_penalty;        // 0..3 temporary motivation hit post-burnout
    int     delegation_level;          // 0=Hands-On, 1=Balanced, 2=Delegated to Staff

    uint8_t lifestyle_tier;            // PersonalLifestyleTier (0..3)
    bool    unemployed;                // True when manager has no active club contract

    bool    charity_foundation_active; // City charity foundation (boosts fan & board patience!)
    int64_t charity_donated_gbp;
    int     network_level;             // 0..100 (>=50 unlocks insider distressed-club alerts)
    int     seasons_in_career;         // Tracks 10+ seasons for Academy Son milestone
    bool    academy_son_triggered;
    char    academy_son_name[64];
    int32_t last_month_key;            // Idempotent monthly tick guard
};

static inline const char* pl_family_name(uint8_t f, bool is_ru) {
    if (is_ru) {
        switch (f) {
            case PL_FAM_PARTNER: return "Партнёр";
            case PL_FAM_FAMILY:  return "Семья (дети)";
            default:             return "Один";
        }
    }
    switch (f) {
        case PL_FAM_PARTNER: return "Partner";
        case PL_FAM_FAMILY:  return "Family (Kids)";
        default:             return "Single";
    }
}

static inline const char* pl_lifestyle_name(uint8_t t, bool is_ru) {
    if (is_ru) {
        switch (t) {
            case PL_LIFE_COMFORT: return "Комфорт";
            case PL_LIFE_PREMIUM: return "Премиум";
            case PL_LIFE_TYCOON:  return "Магнат";
            default:              return "Скромный";
        }
    }
    switch (t) {
        case PL_LIFE_COMFORT: return "Comfort";
        case PL_LIFE_PREMIUM: return "Premium";
        case PL_LIFE_TYCOON:  return "Tycoon";
        default:              return "Modest";
    }
}

static inline int64_t pl_lifestyle_monthly_burn_gbp_pure(uint8_t tier) {
    switch (tier) {
        case PL_LIFE_COMFORT: return 8000LL;
        case PL_LIFE_PREMIUM: return 26000LL;
        case PL_LIFE_TYCOON:  return 85000LL;
        default:              return 2000LL;
    }
}

static inline int pl_lifestyle_negotiation_bonus_pure(uint8_t tier) {
    switch (tier) {
        case PL_LIFE_COMFORT: return 2;
        case PL_LIFE_PREMIUM: return 5;
        case PL_LIFE_TYCOON:  return 9;
        default:              return 0;
    }
}

static inline void pl_init_default(PersonalLifeState& st, int32_t home_nat_uid = 0) {
    memset(&st, 0, sizeof(st));
    st.family_status      = PL_FAM_PARTNER;
    st.home_nation_uid    = home_nat_uid;
    st.current_nation_uid = home_nat_uid;
    st.burnout            = 12;
    st.delegation_level   = 1;
    st.lifestyle_tier     = PL_LIFE_MODEST;
    st.network_level      = 20;
}

// 1. Cross-border Relocation Friction (<24 months = 730 days raises family_strain!)
static inline int pl_record_relocation_pure(PersonalLifeState& st, int32_t new_nation_uid, int32_t abs_game_day) {
    if (new_nation_uid <= 0) return 0;
    if (st.home_nation_uid <= 0) {
        st.home_nation_uid    = new_nation_uid;
        st.current_nation_uid = new_nation_uid;
        st.last_relocation_abs_day = abs_game_day;
        return 0;
    }
    if (new_nation_uid == st.current_nation_uid) return 0;

    int32_t days_since = (st.last_relocation_abs_day > 0) ? (abs_game_day - st.last_relocation_abs_day) : 9999;
    int base_hit = (new_nation_uid == st.home_nation_uid) ? 6 : 18;
    if (days_since < 730) base_hit += 20; // Frequent move (<24 months)!
    if (st.family_status == PL_FAM_FAMILY)       base_hit = (base_hit * 145) / 100;
    else if (st.family_status == PL_FAM_SINGLE)  base_hit = (base_hit * 45)  / 100;
    if (st.relocation_pkg_active) {
        base_hit /= 2;
        st.relocation_pkg_active = false;
    }

    st.current_nation_uid      = new_nation_uid;
    st.last_relocation_abs_day = abs_game_day;
    st.family_strain += base_hit;
    if (st.family_strain > 100) st.family_strain = 100;
    return base_hit;
}

// Effective negotiation weight combining Lifestyle prestige, Network, and Family/Burnout penalties
static inline int pl_effective_negotiation_score_pure(const PersonalLifeState& st) {
    int score = pl_lifestyle_negotiation_bonus_pure(st.lifestyle_tier) + (st.network_level / 20);
    if (st.family_strain >= 45) score -= (st.family_strain - 35) / 10;
    if (st.burnout >= 70)       score -= (st.burnout - 60) / 10;
    if (st.medical_leave_days_left > 0) score -= 6;
    return score;
}

// 2. Burnout & Health Engine (0..100; >= 90 -> mandatory 14-day medical leave!)
struct PersonalBurnoutStepResult {
    int  delta;
    bool triggered_medical_leave;
};

static inline PersonalBurnoutStepResult pl_step_burnout_pure(PersonalLifeState& st,
                                                             int winless_streak,
                                                             bool relegation_fight,
                                                             bool board_or_squad_conflict,
                                                             bool is_offseason_rest) {
    PersonalBurnoutStepResult res{};
    int d = 0;
    if (is_offseason_rest) {
        d -= (st.delegation_level >= 2) ? 24 : 16;
    } else {
        d += (st.delegation_level == 0) ? 6 : ((st.delegation_level == 1) ? 2 : -3);
        if (winless_streak >= 3)    d += winless_streak * 2;
        if (relegation_fight)       d += 7;
        if (board_or_squad_conflict)d += 6;
        if (st.family_strain >= 60) d += 4;
    }
    st.burnout += d;
    if (st.burnout < 0)   st.burnout = 0;
    if (st.burnout > 100) st.burnout = 100;
    res.delta = d;

    if (st.burnout >= 90 && st.medical_leave_days_left == 0) {
        st.medical_leave_days_left = 14;
        st.motivation_penalty      = 3;
        res.triggered_medical_leave = true;
    }
    return res;
}

static inline void pl_take_vacation_or_reloc_pkg_pure(PersonalLifeState& st, OwnerPortfolio& pf, bool is_reloc_pkg) {
    if (is_reloc_pkg) {
        int64_t cost = 12000LL;
        if (pf.cash_gbp >= cost) {
            pf.cash_gbp -= cost;
            st.relocation_pkg_active = true;
            st.family_strain = (st.family_strain > 22) ? (st.family_strain - 22) : 0;
        }
    } else {
        st.burnout       = (st.burnout > 18) ? (st.burnout - 18) : 0;
        st.family_strain = (st.family_strain > 16) ? (st.family_strain - 16) : 0;
    }
}

// 3. Monthly Lifestyle Burn Rate + Charity Foundation + Network Growth + 10-Season Academy Son
struct PersonalMonthlyReport {
    int64_t burn_paid_gbp;
    int64_t debt_added_gbp;
    int     fan_patience_bonus;
    int     board_patience_bonus;
    bool    academy_son_born;
};

static inline PersonalMonthlyReport pl_step_month_pure(PersonalLifeState& st, OwnerPortfolio& pf,
                                                       bool has_active_contract, int month,
                                                       int winless_streak, bool relegation_fight,
                                                       bool conflict_active, const char* manager_surname = nullptr) {
    PersonalMonthlyReport rep{};
    st.unemployed = !has_active_contract;

    int64_t burn = pl_lifestyle_monthly_burn_gbp_pure(st.lifestyle_tier);
    if (st.charity_foundation_active) {
        burn += 4500LL; // Ongoing city charity contribution
        st.charity_donated_gbp += 4500LL;
        rep.fan_patience_bonus   = 2;
        rep.board_patience_bonus = 1;
    }

    if (pf.cash_gbp >= burn) {
        pf.cash_gbp -= burn;
        rep.burn_paid_gbp = burn;
    } else {
        int64_t shortfall = burn - pf.cash_gbp;
        rep.burn_paid_gbp = pf.cash_gbp;
        pf.cash_gbp       = 0;
        pf.personal_debt_gbp = owner_clamp_money(pf.personal_debt_gbp + shortfall);
        rep.debt_added_gbp = shortfall;
    }

    // Gradual family strain natural healing if settled in same country
    if (st.family_strain > 0 && !relegation_fight) {
        st.family_strain = (st.family_strain > 3) ? (st.family_strain - 3) : 0;
    }
    if (st.medical_leave_days_left > 0) {
        st.medical_leave_days_left = 0;
        st.burnout = (st.burnout > 30) ? (st.burnout - 30) : 0;
        if (st.motivation_penalty > 0) st.motivation_penalty--;
    }

    bool offseason = (month == 6 || month == 7);
    pl_step_burnout_pure(st, winless_streak, relegation_fight, conflict_active, offseason);

    // Network slowly grows when active & high lifestyle/charity
    if (has_active_contract && st.network_level < 100) {
        int ng = 1 + (st.lifestyle_tier >= PL_LIFE_PREMIUM ? 1 : 0) + (st.charity_foundation_active ? 1 : 0);
        st.network_level = (st.network_level + ng > 100) ? 100 : (st.network_level + ng);
    }

    // Rare 10+ Season Legacy Milestone: Manager's Academy Son / Youth Graduate!
    if (month == 6) {
        st.seasons_in_career++;
        if (st.seasons_in_career >= 10 && !st.academy_son_triggered && st.family_status == PL_FAM_FAMILY) {
            st.academy_son_triggered = true;
            rep.academy_son_born     = true;
            snprintf(st.academy_son_name, sizeof(st.academy_son_name), "%s Jr.",
                     (manager_surname && manager_surname[0]) ? manager_surname : "Academy Prodigy");
        }
    }
    return rep;
}
