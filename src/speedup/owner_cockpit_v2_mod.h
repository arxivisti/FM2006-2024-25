// =============================================================================
// Module 46: Club Owner 2.0 + Native Financial Cockpit (FM 2006 v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Binary-verified against FM 2006 (6.0.2f72973):
//   - ACTUAL_CLUB_FINANCE (STRICT vtable guard: *(u32*)cf == 0x010EFE14;
//     16-byte stub 0x010EF344 NEVER dereferenced past +0x04!):
//     +0x04 balance, +0x0C sugar_daddy, +0x1C rem_tb, +0x20 season_tb,
//     +0x24 rev_pct (0..100), +0x84 fin_status, +0x85 admin, +0x88 wage_bud,
//     +0x90 cur_wages, +0x265 pfa_embargo.
//   - FINANCE_RECORD[4] (CF+0xB4 ThisMonth, +0x118 LastMonth, +0x17C ThisSeason,
//     +0x1E0 LastSeason): 11 Income (+0x34..+0x5C) & 12 Expense (+0x04..+0x30).
//   - Native Valuation & Capacity Calls (STRICT 0x010EFE14 + VEH guarded):
//     0x008AC550 (CF vt[49 +0xC4], arg0=0) & 0x008AB710 (CF vt[50 +0xC8], arg0=0).
//   - Native Loans (CLUB+0x11C CLUB_LOAN*: +0x04 amt, +0x0C doy, +0x0E yr, +0x10 type)
//     & Active Sponsors (FINANCE_MGR 0x0132A1F8 +0x1C SPONSOR*[]).
//   - Board/Fan Confidence ([TEAM+0xF0] CLUB_MANAGER_CONFIDENCE vt=0x010A7404:
//     +0x24 board_10k, +0x3C fan_10k), Club PLC (CLUB+0xEC bit 0), CLUB+0x14 DB UID.
//   - All persistence stored atomically in <save>.fm.ecosystem.json keyed strictly
//     by CLUB+0x14 DB UID (ZERO .fm format modifications, ZERO raw hex/filenames in UI).
// =============================================================================
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <algorithm>

static constexpr uintptr_t VA_O2_VT_CLUB           = 0x010EFFCCu;
static constexpr uintptr_t VA_O2_VT_STADIUM        = 0x01108EFCu;
static constexpr uintptr_t VA_O2_VT_ACTUAL_CF      = 0x010EFE14u;
static constexpr uintptr_t VA_O2_VT_STUB_CF        = 0x010EF344u;
static constexpr uintptr_t VA_O2_VT_MGR_CONF       = 0x010A7404u;
static constexpr uintptr_t VA_O2_FINANCE_MGR       = 0x0132A1F8u; // +0x1C -> StepArray* of SPONSOR*
static constexpr uintptr_t VA_O2_CLUB_VAL_CAP_FN   = 0x008AC550u; // int32 (__thiscall*)(void* cf, int32 arg0=0)
static constexpr uintptr_t VA_O2_CLUB_WAGE_CAP_FN  = 0x008AB710u; // int32 (__thiscall*)(void* cf, int32 arg0=0)

static constexpr int OWNER2_MAX_SPONSORS    = 8;
static constexpr int OWNER2_MAX_FEEDERS     = 2;
static constexpr int OWNER2_MAX_FEEDER_CAND = 8;
static constexpr int OWNER2_MAX_MARKET      = 10;
static constexpr int OWNER2_MAX_DEALS       = 12;

static constexpr uint32_t kO2IncOffs[11] = {
    0x34u, 0x38u, 0x3Cu, 0x40u, 0x44u, 0x48u, 0x4Cu, 0x50u, 0x54u, 0x58u, 0x5Cu
};
static constexpr uint32_t kO2ExpOffs[12] = {
    0x04u, 0x08u, 0x0Cu, 0x10u, 0x14u, 0x18u, 0x1Cu, 0x20u, 0x24u, 0x28u, 0x2Cu, 0x30u
};

static inline const char* o2_inc_label(int idx, bool ru) {
    static const char* kRu[11] = {
        "Билеты", "Доходы в день матча", "Прочее", "Призовые",
        "Абонементы", "Проценты", "Инвестиции", "Телевидение",
        "Продажа атрибутики", "Продажа игроков", "Спонсоры"
    };
    static const char* kEn[11] = {
        "Gate Receipts", "Match Day Income", "Other", "Prize Money",
        "Season Tickets", "Interest", "Investments", "TV Revenue",
        "Merchandising", "Players Sold", "Sponsorship"
    };
    if (idx < 0 || idx >= 11) return "";
    return ru ? kRu[idx] : kEn[idx];
}

static inline const char* o2_exp_label(int idx, bool ru) {
    static const char* kRu[12] = {
        "Прочее", "Проценты по кредитам", "Штрафы", "Содержание стадиона",
        "Зарплаты", "Дивиденды", "Бонусы", "Подъёмные",
        "Расходы в день матча", "Покупка игроков", "Налоги", "Продление контрактов"
    };
    static const char* kEn[12] = {
        "Other", "Interest Paid", "Fines", "Ground Maintenance",
        "Wages", "Dividends", "Bonuses", "Signing On Fees",
        "Match Day Expenses", "Players Bought", "Tax", "Contract Renewals"
    };
    if (idx < 0 || idx >= 12) return "";
    return ru ? kRu[idx] : kEn[idx];
}

static inline const char* o2_loan_type_name(uint8_t t, bool ru) {
    switch (t) {
        case 0u: return ru ? "Банковский кредит" : "Bank Loan";
        case 1u: return ru ? "Заём президента"  : "Chairman's Loan";
        case 2u: return ru ? "Заём города": "Council Loan";
        case 3u: return ru ? "Клубный долг"      : "Club Debt";
        default: return ru ? "Кредит"   : "Loan";
    }
}

static inline const char* o2_sponsor_type_name(int32_t t, bool ru) {
    switch (t) {
        case 0:  return ru ? "Спонсор на форме" : "Kit Sponsor";
        case 1:  return ru ? "Генеральный спонсор": "General Sponsor";
        case 2:  return ru ? "Спонсор стадиона"  : "Stadium Sponsor";
        default: return ru ? "Коммерческий партнёр": "Commercial Partner";
    }
}

// =============================================================================
// 1. DATA STRUCTURES (100% REAL ENGINE SNAPSHOT + PERSISTENT OWNER 2.0 STATE)
// =============================================================================
struct Owner2FinPeriod {
    int32_t inc[11];
    int32_t exp[12];
    int64_t total_inc;
    int64_t total_exp;
    int64_t net;
    int64_t operating_inc; // Excludes Players Sold (+0x58)
};

struct Owner2SponsorRow {
    int32_t type;
    int32_t annual_amt_gbp;
    uint16_t exp_doy;
    uint16_t exp_year;
    uint8_t  flags;
};

struct Owner2LoanInfo {
    bool     present;
    int32_t  amount_gbp;
    uint16_t end_doy;
    uint16_t end_year;
    uint8_t  type;
};

struct Owner2CockpitSnapshot {
    bool     valid;
    bool     finance_valid;    // TRUE ONLY when *(u32*)cf == 0x010EFE14!
    bool     finance_is_stub;  // TRUE when *(u32*)cf == 0x010EF344!
    int32_t  club_uid;         // STRICT CLUB+0x14 DB UID!
    char     club_name[80];
    int16_t  club_rep;         // TEAM[0]+0x6C
    bool     is_plc;           // CLUB+0xEC bit 0
    int32_t  stadium_cap;      // STADIUM+0x34
    int64_t  squad_value_gbp;

    // Live ACTUAL_CLUB_FINANCE fields
    int32_t  balance_gbp;      // +0x04
    uint8_t  sugar_daddy;      // +0x0C
    int32_t  rem_tb_gbp;       // +0x1C
    int32_t  season_tb_gbp;    // +0x20
    int32_t  rev_pct;          // +0x24 (0..100)
    int8_t   fin_status;       // +0x84
    bool     in_admin;         // +0x85
    int32_t  wage_budget_gbp;  // +0x88 (weekly)
    int32_t  cur_wages_gbp;    // +0x90 (weekly)
    bool     pfa_embargo;      // +0x265

    // 4-Period P&L from FINANCE_RECORD[4]
    Owner2FinPeriod periods[4]; // 0=ThisMonth, 1=LastMonth, 2=ThisSeason, 3=LastSeason

    // Loans & Sponsors
    Owner2LoanInfo   club_loan;
    int              sponsor_count;
    Owner2SponsorRow sponsors[OWNER2_MAX_SPONSORS];
    int64_t          total_sponsor_annual_gbp;

    // Native Valuation Engine (0x008AC550 & 0x008AB710 + Asset Book Value)
    int32_t  native_tb_cap_gbp;     // Direct 0x008AC550(cf, 0)
    int32_t  native_wage_cap_gbp;   // Direct 0x008AB710(cf, 0)
    bool     native_val_called;
    int64_t  club_valuation_gbp;

    // 12-Month Cashflow Forecast & FFP/PSR Risk
    int64_t  campus_opex_monthly_gbp;
    int64_t  lbo_service_annual_gbp;
    int64_t  feeder_fees_annual_gbp;
    int64_t  forecast_12m_delta_gbp;
    int64_t  forecast_12m_balance_gbp;
    float    wage_to_turnover_pct;
    uint8_t  ffp_risk_level;   // 0=Safe, 1=Watch, 2=High Risk

    // Confidence & Date
    int      board_conf_100;   // [team+0xF0]+0x24 / 100
    int      fan_conf_100;     // [team+0xF0]+0x3C / 100
    int32_t  cur_abs_day;
    int16_t  cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;
};

struct Owner2FeederPartner {
    bool     active;
    int32_t  partner_club_uid; // CLUB+0x14 DB UID!
    char     partner_name[64];
    int16_t  partner_rep;
    int32_t  annual_fee_gbp;
    int32_t  signed_abs_day;
    int16_t  last_fee_year;
};

struct Owner2DealRecord {
    int32_t  club_uid;         // CLUB+0x14 DB UID!
    char     club_name[56];
    uint8_t  action_type;      // 1=Bought, 2=Sold, 3=Forced Exit, 4=EGM Ousted
    uint8_t  equity_pct;
    int64_t  amount_gbp;
    int64_t  profit_gbp;
    int16_t  year;
};

struct Owner2MarketClub {
    int32_t  club_uid;         // CLUB+0x14 DB UID!
    char     club_name[64];
    int16_t  club_rep;
    int32_t  balance_gbp;
    int32_t  stadium_cap;
    int64_t  valuation_gbp;
    uint8_t  tier;             // 1=Distressed, 2=Mid, 3=Elite
    bool     has_actual_cf;
    bool     is_current;
};

struct Owner2FeederCandidate {
    int32_t  club_uid;         // CLUB+0x14 DB UID!
    char     club_name[64];
    int16_t  club_rep;
    int32_t  annual_fee_gbp;
    bool     already_partner;
};

// Persistent Owner 2.0 State stored in <save>.fm.ecosystem.json keyed strictly by CLUB+0x14!
struct Owner2SaveState {
    bool     initialized;
    bool     owns_club;
    int32_t  club_uid;             // Owned club's CLUB+0x14 DB UID
    char     club_name[64];
    int64_t  personal_cash_gbp;    // Liquid personal cash
    uint8_t  equity_pct;           // 25..100%
    int64_t  acquisition_cost_gbp; // Cost basis for realized P&L on sale
    int64_t  lbo_debt_gbp;         // Remaining LBO acquisition debt
    int32_t  last_lbo_qkey;        // year*4 + q (idempotent quarterly LBO service)
    int      lbo_missed_quarters;  // 2 consecutive missed quarters -> Forced Sale / Default!
    int64_t  annual_injected_gbp;  // Current season owner injections (FFP/PSR cap!)
    int16_t  last_inject_year;
    int      ffp_penalty_risk;     // 0..100%
    int      egm_revolt_risk;      // 0..100%
    int      egm_low_months;       // Consecutive months under minority/PLC critical fan trust
    int32_t  last_egm_mkey;
    bool     egm_ousted;           // Defeat condition #2: Minority EGM Ouster!
    bool     forced_default_exit;  // Defeat condition #1: Administration / LBO Default!
    int      feeder_count;
    Owner2FeederPartner feeders[OWNER2_MAX_FEEDERS];
    int      deal_count;
    Owner2DealRecord    deals[OWNER2_MAX_DEALS];
    int32_t  deals_archived;             // Compacted >5y deal count (50+ yr sidecar guard!)
    int64_t  deals_profit_archived_gbp;  // Compacted >5y cumulative deal profit (i64)
};

struct Owner2Runtime {
    Owner2SaveState       state;
    Owner2CockpitSnapshot cockpit;
    bool                  hub_open;      // Dedicated 4-tab Owner 2.0 screen open inside Eco window!
    uint8_t               active_tab;    // 0=Ownership, 1=Financial Cockpit, 2=Strategy/Feeders, 3=Portfolio/Market
    uint8_t               pnl_period;    // 0=ThisMonth, 1=LastMonth, 2=ThisSeason, 3=LastSeason
    int                   feeder_cand_count;
    Owner2FeederCandidate feeder_cands[OWNER2_MAX_FEEDER_CAND];
    int                   market_count;
    Owner2MarketClub      market[OWNER2_MAX_MARKET];
    char                  last_msg_ru[180];
    char                  last_msg_en[180];
    bool                  sell_confirm_armed;
    DWORD                 sell_confirm_until_ms;

    // UI Hitboxes
    D2D1_RECT_F rc_close;
    D2D1_RECT_F rc_tabs[4];
    D2D1_RECT_F rc_pnl_btn[4];
    // Tab 1 levers
    D2D1_RECT_F rc_btn_inject_sm;
    D2D1_RECT_F rc_btn_inject_lg;
    D2D1_RECT_F rc_btn_div_sm;
    D2D1_RECT_F rc_btn_div_lg;
    D2D1_RECT_F rc_btn_sell_eq10;
    D2D1_RECT_F rc_btn_buy_eq10;
    D2D1_RECT_F rc_btn_repay_lbo;
    D2D1_RECT_F rc_btn_sack_hc;
    // Tab 3 budget & feeder levers
    D2D1_RECT_F rc_btn_tb_minus;
    D2D1_RECT_F rc_btn_tb_plus;
    D2D1_RECT_F rc_btn_wb_minus;
    D2D1_RECT_F rc_btn_wb_plus;
    D2D1_RECT_F rc_btn_rev_minus;
    D2D1_RECT_F rc_btn_rev_plus;
    D2D1_RECT_F rc_btn_feeder_drop[OWNER2_MAX_FEEDERS];
    D2D1_RECT_F rc_btn_feeder_sign[6];
    // Tab 4 portfolio & club flip
    D2D1_RECT_F rc_btn_sell_club;
    D2D1_RECT_F rc_btn_mkt_cash[6];
    D2D1_RECT_F rc_btn_mkt_cons[6];
    D2D1_RECT_F rc_btn_mkt_lbo[6];
};

static Owner2Runtime g_o2 = {};

// =============================================================================
// 2. PURE FINANCIAL COCKPIT READER & DYNAMIC VALUATION ENGINE
// =============================================================================
static inline bool o2_is_actual_cf_strict(const void* cf_ptr) {
    if (!cf_ptr) return false;
    return (*reinterpret_cast<const uintptr_t*>(cf_ptr) == VA_O2_VT_ACTUAL_CF);
}

// Safely posts an accounting line item to ALL 3 native ACTUAL_CLUB_FINANCE ledgers:
//   running ledger (CF+0x28..+0x80), FINANCE_RECORD[ThisMonth (+0xB4)] & [ThisSeason (+0x17C)]!
static inline void o2_post_finrec_delta_pure(uint8_t* cf_ptr, uint32_t field_off, int64_t delta_gbp) {
    eco_bal_post_finrec_delta_pure(cf_ptr, field_off, delta_gbp);
}

static inline void o2_read_finance_record_pure(const uint8_t* rec, Owner2FinPeriod& out) {
    memset(&out, 0, sizeof(out));
    if (!rec) return;
    for (int i = 0; i < 11; ++i) {
        int32_t v = *reinterpret_cast<const int32_t*>(rec + kO2IncOffs[i]);
        if (v < -1000000000 || v > 1500000000) v = 0;
        out.inc[i] = v;
        out.total_inc += v;
        if (i != 6 && i != 9) out.operating_inc += v; // Exclude +0x4C Owner Investments & +0x58 Players Sold from FFP operating turnover!
    }
    for (int i = 0; i < 12; ++i) {
        int32_t v = *reinterpret_cast<const int32_t*>(rec + kO2ExpOffs[i]);
        if (v < -1000000000 || v > 1500000000) v = 0;
        out.exp[i] = v;
        out.total_exp += v;
    }
    out.net = out.total_inc - out.total_exp;
}

static inline int64_t o2_compute_club_valuation_pure(
    int32_t balance_gbp, int16_t club_rep, int32_t stadium_cap, int64_t squad_value_gbp,
    int32_t loan_debt_gbp, int32_t native_tb_cap_gbp, int32_t native_wage_cap_gbp) {
    if (club_rep < 500) club_rep = 500;
    if (club_rep > 10000) club_rep = 10000;
    if (stadium_cap < 500) stadium_cap = 500;
    if (stadium_cap > 150000) stadium_cap = 150000;
    if (squad_value_gbp < 0) squad_value_gbp = 0;
    if (loan_debt_gbp < 0) loan_debt_gbp = 0;

    // Combine native engine financial capacity signals (0x008AC550 / 0x008AB710) with tangible book assets!
    double r = static_cast<double>(club_rep) / 10000.0;
    double r4 = r * r * r * r;
    int64_t brand_val = static_cast<int64_t>(r4 * 62000000.0 + r * 350000.0);
    int64_t stad_val  = static_cast<int64_t>(stadium_cap) * static_cast<int64_t>(75 + static_cast<int>(r * 240.0));
    int64_t nat_cap_val = 0;
    if (native_tb_cap_gbp > 0 && native_tb_cap_gbp < 500000000) {
        nat_cap_val += static_cast<int64_t>(native_tb_cap_gbp) * 2LL;
    }
    if (native_wage_cap_gbp > 0 && native_wage_cap_gbp < 20000000) {
        nat_cap_val += static_cast<int64_t>(native_wage_cap_gbp) * 52LL; // 1 year native wage capacity
    }
    int64_t raw = brand_val + stad_val + (squad_value_gbp * 45LL) / 100LL
                + (balance_gbp * 75LL) / 100LL + (nat_cap_val * 35LL) / 100LL
                - (static_cast<int64_t>(loan_debt_gbp) * 85LL) / 100LL;
    if (raw < 120000LL) raw = 120000LL;
    if (raw > 750000000LL) raw = 750000000LL;
    return raw;
}

static inline int64_t o2_compute_owner_net_worth_pure(const Owner2SaveState& st, int64_t club_valuation_gbp) {
    int64_t stake_val = st.owns_club ? ((club_valuation_gbp * static_cast<int64_t>(st.equity_pct)) / 100LL) : 0LL;
    return st.personal_cash_gbp + stake_val - st.lbo_debt_gbp;
}

static inline int64_t o2_annual_ffp_inject_cap_pure(int64_t club_valuation_gbp) {
    int64_t cap = (club_valuation_gbp * EcoBalCfg::OWNER_FFP_INJECT_PCT) / 100LL;
    if (cap < EcoBalCfg::OWNER_FFP_INJECT_MIN_GBP) cap = EcoBalCfg::OWNER_FFP_INJECT_MIN_GBP;
    if (cap > EcoBalCfg::OWNER_FFP_INJECT_MAX_GBP) cap = EcoBalCfg::OWNER_FFP_INJECT_MAX_GBP;
    return cap;
}

static inline int32_t o2_safe_club_reserve_gbp_pure(int16_t club_rep) {
    return eco_bal_safe_reserve_gbp_pure(club_rep);
}

static inline int32_t o2_feeder_annual_fee_gbp_pure(int16_t partner_rep) {
    int32_t fee = 20000 + std::max(0, static_cast<int>(partner_rep) - 1000) * 32;
    fee = (fee / 5000) * 5000;
    return (fee < 25000) ? 25000 : ((fee > 220000) ? 220000 : fee);
}

// Pure Cockpit Snapshot Reader (shared 1:1 between live VEH sync & unit tests!)
static inline bool o2_read_cockpit_snapshot_pure(
    const uint8_t* club, const uint8_t* first_team, const uint8_t* stad_override,
    const uint8_t* const* sponsor_ptrs, int sponsor_total,
    int64_t squad_value_gbp, int64_t campus_opex_mo_gbp,
    int64_t lbo_debt_gbp, int64_t feeder_annual_gbp,
    int32_t cur_abs_day, bool allow_native_val_calls,
    Owner2CockpitSnapshot& out) {
    memset(&out, 0, sizeof(out));
    if (!club || *reinterpret_cast<const uintptr_t*>(club) != VA_O2_VT_CLUB) return false;
    int32_t uid = *reinterpret_cast<const int32_t*>(club + 0x14u); // STRICT CLUB+0x14 DB UID!
    if (uid <= 0) return false;

    out.valid       = true;
    out.club_uid    = uid;
    out.cur_abs_day = cur_abs_day;
    campus2_abs_day_to_ymd_pure(cur_abs_day, &out.cur_year, &out.cur_month, &out.cur_day);
    dof_read_club_name_utf8(club, uid, out.club_name, sizeof(out.club_name));
    out.is_plc          = (club[0xECu] & 0x01u) != 0u;
    out.squad_value_gbp = squad_value_gbp;

    // Team rep & live confidence
    out.club_rep       = 4500;
    out.board_conf_100 = 70;
    out.fan_conf_100   = 70;
    if (first_team) {
        int16_t rep = *reinterpret_cast<const int16_t*>(first_team + 0x6Cu);
        if (rep >= 1 && rep <= 10000) out.club_rep = rep;
        const uint8_t* mconf = *reinterpret_cast<const uint8_t* const*>(first_team + 0xF0u);
        if (dof_is_heap_ptr(mconf) && *reinterpret_cast<const uintptr_t*>(mconf) == VA_O2_VT_MGR_CONF) {
            int16_t b10k = *reinterpret_cast<const int16_t*>(mconf + 0x24u);
            int16_t f10k = *reinterpret_cast<const int16_t*>(mconf + 0x3Cu);
            if (b10k >= 0 && b10k <= 10000) out.board_conf_100 = b10k / 100;
            if (f10k >= 0 && f10k <= 10000) out.fan_conf_100   = f10k / 100;
        }
    }

    // Stadium capacity
    const uint8_t* stad = stad_override ? stad_override : *reinterpret_cast<const uint8_t* const*>(club + 0x120u);
    if (stad && *reinterpret_cast<const uintptr_t*>(stad) == VA_O2_VT_STADIUM) {
        int32_t cap = *reinterpret_cast<const int32_t*>(stad + 0x34u);
        out.stadium_cap = (cap >= 500 && cap <= 200000) ? cap : 8000;
    } else {
        out.stadium_cap = 8000;
    }

    // Native Club Loan (CLUB+0x11C)
    const uint8_t* loan = *reinterpret_cast<const uint8_t* const*>(club + 0x11Cu);
    if (loan) {
        int32_t amt = *reinterpret_cast<const int32_t*>(loan + 0x04u);
        if (amt > 0 && amt < 1500000000) {
            out.club_loan.present    = true;
            out.club_loan.amount_gbp = amt;
            out.club_loan.end_doy    = *reinterpret_cast<const uint16_t*>(loan + 0x0Cu);
            out.club_loan.end_year   = *reinterpret_cast<const uint16_t*>(loan + 0x0Eu);
            out.club_loan.type       = loan[0x10u];
        }
    }

    // Native Active Sponsors (FINANCE_MGR 0x0132A1F8 +0x1C SPONSOR*[])
    if (sponsor_ptrs && sponsor_total > 0) {
        for (int i = 0; i < sponsor_total && out.sponsor_count < OWNER2_MAX_SPONSORS; ++i) {
            const uint8_t* sp = sponsor_ptrs[i];
            if (!sp) continue;
            const void* sp_club = *reinterpret_cast<const void* const*>(sp);
            if (sp_club != club) continue;
            int32_t amt = *reinterpret_cast<const int32_t*>(sp + 0x08u);
            if (amt <= 0 || amt > 1000000000) continue;
            uint16_t exp_yr = *reinterpret_cast<const uint16_t*>(sp + 0x12u);
            if (out.cur_year >= 2000 && exp_yr >= 1990u && exp_yr < static_cast<uint16_t>(out.cur_year)) continue; // Skip expired (matches 0x006D067E)
            auto& row = out.sponsors[out.sponsor_count++];
            row.type           = *reinterpret_cast<const int32_t*>(sp + 0x04u);
            row.annual_amt_gbp = amt;
            row.exp_doy        = *reinterpret_cast<const uint16_t*>(sp + 0x10u);
            row.exp_year       = exp_yr;
            row.flags          = sp[0x14u];
            out.total_sponsor_annual_gbp += amt;
        }
    }

    // CRITICAL VTABLE GUARD: STRICT *(u32*)cf == 0x010EFE14 before reading ANY field > +0x04!
    const uint8_t* cf = *reinterpret_cast<const uint8_t* const*>(club + 0x118u);
    if (cf) {
        uintptr_t cf_vt = *reinterpret_cast<const uintptr_t*>(cf);
        if (cf_vt == VA_O2_VT_ACTUAL_CF) {
            out.finance_valid   = true;
            out.finance_is_stub = false;
            out.balance_gbp     = *reinterpret_cast<const int32_t*>(cf + 0x04u);
            out.sugar_daddy     = cf[0x0Cu];
            out.rem_tb_gbp      = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
            out.season_tb_gbp   = *reinterpret_cast<const int32_t*>(cf + 0x20u);
            int32_t rp          = *reinterpret_cast<const int32_t*>(cf + 0x24u);
            out.rev_pct         = (rp >= 0 && rp <= 100) ? rp : 50;
            out.fin_status      = static_cast<int8_t>(cf[0x84u]);
            out.in_admin        = (cf[0x85u] != 0u);
            out.wage_budget_gbp = *reinterpret_cast<const int32_t*>(cf + 0x88u);
            out.cur_wages_gbp   = *reinterpret_cast<const int32_t*>(cf + 0x90u);
            out.pfa_embargo     = (cf[0x265u] != 0u);

            // 4-Period P&L from FINANCE_RECORD[4]
            o2_read_finance_record_pure(cf + 0xB4u,  out.periods[0]); // ThisMonth
            o2_read_finance_record_pure(cf + 0x118u, out.periods[1]); // LastMonth
            o2_read_finance_record_pure(cf + 0x17Cu, out.periods[2]); // ThisSeason
            o2_read_finance_record_pure(cf + 0x1E0u, out.periods[3]); // LastSeason

            if (allow_native_val_calls) {
                using CfCapFn = int32_t (__thiscall*)(const void*, int32_t);
                out.native_tb_cap_gbp   = reinterpret_cast<CfCapFn>(VA_O2_CLUB_VAL_CAP_FN)(cf, 0);
                out.native_wage_cap_gbp = reinterpret_cast<CfCapFn>(VA_O2_CLUB_WAGE_CAP_FN)(cf, 0);
                out.native_val_called   = true;
            }
        } else if (cf_vt == VA_O2_VT_STUB_CF) {
            out.finance_valid   = false;
            out.finance_is_stub = true;
            out.balance_gbp     = *reinterpret_cast<const int32_t*>(cf + 0x04u); // Safe +0x04 ONLY!
        }
    }

    // Dynamic Valuation & 12-Month Cashflow Projection (incorporating Wages + P&L + Campus OPEX + LBO + Feeders!)
    out.club_valuation_gbp = o2_compute_club_valuation_pure(
        out.balance_gbp, out.club_rep, out.stadium_cap, out.squad_value_gbp,
        out.club_loan.present ? out.club_loan.amount_gbp : 0,
        out.native_tb_cap_gbp, out.native_wage_cap_gbp);

    out.campus_opex_monthly_gbp = campus_opex_mo_gbp;
    out.lbo_service_annual_gbp  = (lbo_debt_gbp > 0) ? ((lbo_debt_gbp * 12LL) / 100LL) : 0LL; // 12% yr debt service
    out.feeder_fees_annual_gbp  = feeder_annual_gbp;

    // Estimate annualized operating cashflow from LastSeason/ThisSeason or current wages + sponsor/matchday baseline
    int64_t ann_wages = static_cast<int64_t>(std::max(0, out.cur_wages_gbp)) * 52LL;
    int64_t baseline_op_inc = out.total_sponsor_annual_gbp + static_cast<int64_t>(out.stadium_cap) * 45LL
                            + static_cast<int64_t>(out.club_rep) * 180LL;
    int64_t ref_op_inc = out.periods[3].operating_inc;
    if (ref_op_inc < 50000LL) ref_op_inc = out.periods[2].operating_inc;
    if (ref_op_inc < std::max<int64_t>(50000LL, baseline_op_inc / 4LL)) {
        // Early pre-season fallback when full-season operating turnover has not yet accrued
        ref_op_inc = baseline_op_inc;
    }
    int64_t base_op_net = 0;
    if (out.periods[3].total_inc > 0 || out.periods[3].total_exp > 0) {
        base_op_net = out.periods[3].net;
    } else if (out.periods[1].total_inc > 0 || out.periods[1].total_exp > 0) {
        base_op_net = out.periods[1].net * 12LL;
    } else {
        base_op_net = ref_op_inc - ann_wages - (ann_wages / 5LL);
    }
    out.forecast_12m_delta_gbp   = base_op_net - (campus_opex_mo_gbp * 12LL) - out.lbo_service_annual_gbp - feeder_annual_gbp;
    out.forecast_12m_balance_gbp = static_cast<int64_t>(out.balance_gbp) + out.forecast_12m_delta_gbp;

    // FFP / PSR Wage-to-Turnover %
    int64_t ref_wages = (out.periods[3].exp[4] > 0) ? out.periods[3].exp[4] : ann_wages;
    if (ref_op_inc > 0) {
        double pct = (static_cast<double>(ref_wages) * 100.0) / static_cast<double>(ref_op_inc);
        if (pct < 0.0) pct = 0.0;
        if (pct > 300.0) pct = 300.0;
        out.wage_to_turnover_pct = static_cast<float>(pct);
    }
    out.ffp_risk_level = (out.wage_to_turnover_pct >= 85.0f || out.forecast_12m_balance_gbp < -500000LL || out.in_admin || out.pfa_embargo) ? 2u
                       : ((out.wage_to_turnover_pct >= 68.0f || out.forecast_12m_balance_gbp < 0LL) ? 1u : 0u);
    return true;
}

// =============================================================================
// 3. OWNER 2.0 ECONOMIC LEVERS, DEFEAT CONDITIONS (LBO DEFAULT / EGM REVOLT),
//    CLUB FLIP (SELL/BUY) & VIRTUAL FEEDER NETWORK
// =============================================================================
static inline void o2_init_default_state_for_club_pure(
    Owner2SaveState& st, int32_t club_uid, const char* club_name, int64_t club_val_gbp, bool is_plc) {
    memset(&st, 0, sizeof(st));
    st.initialized          = true;
    st.owns_club            = true;
    st.club_uid             = club_uid;
    snprintf(st.club_name, sizeof(st.club_name), "%s", (club_name && club_name[0]) ? club_name : "Club");
    st.equity_pct           = is_plc ? 55u : 75u; // PLC starts closer to minority scrutiny; private starts at 75%!
    // Realistic personal liquid reserve proportional to owning this club (~22% of club valuation, min £450k)
    int64_t cash            = (club_val_gbp * 22LL) / 100LL;
    if (cash < 450000LL) cash = 450000LL;
    if (cash > 35000000LL) cash = 35000000LL;
    st.personal_cash_gbp    = cash;
    st.acquisition_cost_gbp = (club_val_gbp * static_cast<int64_t>(st.equity_pct)) / 100LL;
    st.lbo_debt_gbp         = 0LL;
}

static inline void o2_record_deal_pure(Owner2SaveState& st, int32_t uid, const char* name,
                                       uint8_t act, uint8_t eq_pct, int64_t amt, int64_t profit, int16_t yr) {
    int idx = (st.deal_count < OWNER2_MAX_DEALS) ? st.deal_count++ : (OWNER2_MAX_DEALS - 1);
    if (st.deal_count == OWNER2_MAX_DEALS && idx == OWNER2_MAX_DEALS - 1) {
        st.deals_archived++;
        st.deals_profit_archived_gbp = eco_bal_add_i64_saturating(
            st.deals_profit_archived_gbp, st.deals[0].profit_gbp,
            -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
        memmove(&st.deals[0], &st.deals[1], sizeof(Owner2DealRecord) * (OWNER2_MAX_DEALS - 1));
    }
    auto& d = st.deals[idx];
    memset(&d, 0, sizeof(d));
    d.club_uid    = uid;
    snprintf(d.club_name, sizeof(d.club_name), "%s", name ? name : "Club");
    d.action_type = act;
    d.equity_pct  = eq_pct;
    d.amount_gbp  = amt;
    d.profit_gbp  = profit;
    d.year        = yr;
}

// 5-Season Sidecar Compaction: folds deals older than 5 seasons into compact archive counters!
static inline int o2_compact_deals_history_pure(Owner2SaveState& st, int16_t cur_year) {
    if (st.deal_count <= 0 || cur_year <= 2000) return 0;
    int16_t cutoff = static_cast<int16_t>(cur_year - EcoBalCfg::SIDECAR_DETAIL_SEASONS);
    int kept = 0, folded = 0;
    for (int i = 0; i < st.deal_count && i < OWNER2_MAX_DEALS; ++i) {
        if (st.deals[i].year > 0 && st.deals[i].year < cutoff) {
            st.deals_archived++;
            st.deals_profit_archived_gbp = eco_bal_add_i64_saturating(
                st.deals_profit_archived_gbp, st.deals[i].profit_gbp,
                -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
            ++folded;
        } else {
            if (kept != i) st.deals[kept] = st.deals[i];
            ++kept;
        }
    }
    for (int i = kept; i < OWNER2_MAX_DEALS; ++i) memset(&st.deals[i], 0, sizeof(Owner2DealRecord));
    st.deal_count = kept;
    return folded;
}

// Protection from Sport-Result Sacking: TRUE strictly when majority owner (>=51%) and not in default/EGM!
static inline bool o2_has_sport_sacking_immunity_pure(const Owner2SaveState& st, const Owner2CockpitSnapshot& ck) {
    return st.owns_club && st.equity_pct >= 51u && !ck.in_admin && !st.forced_default_exit && !st.egm_ousted;
}

// Compute live Minority EGM Risk (0..100%)
static inline int o2_compute_egm_risk_pure(const Owner2SaveState& st, const Owner2CockpitSnapshot& ck) {
    if (!st.owns_club) return 0;
    bool vulnerable = (st.equity_pct < 51u) || ck.is_plc;
    if (!vulnerable) return 0;
    int base = (st.equity_pct < 51u) ? (51 - static_cast<int>(st.equity_pct)) * 2 : 12;
    if (ck.fan_conf_100 < 55) base += (55 - ck.fan_conf_100) * 2;
    if (ck.balance_gbp < 0)   base += 15;
    if (st.egm_low_months > 0) base += st.egm_low_months * 18;
    return (base < 0) ? 0 : ((base > 100) ? 100 : base);
}

// Lever 1: Capital Injection (Personal Cash -> CF+0x04, strictly capped by Annual FFP/PSR limit!)
static inline int64_t o2_inject_capital_pure(
    Owner2SaveState& st, const Owner2CockpitSnapshot& ck, uint8_t* cf_ptr,
    int64_t req_gbp, char* msg_ru, size_t cru, char* msg_en, size_t cen) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    if (!st.owns_club || !o2_is_actual_cf_strict(cf_ptr)) {
        setm("Финансы клуба недоступны.", "Club finances are not available.");
        return 0;
    }
    if (req_gbp <= 0 || st.personal_cash_gbp < req_gbp) {
        setm("У вас недостаточно личных средств.", "You do not have enough personal cash.");
        return 0;
    }
    if (ck.cur_year > st.last_inject_year) {
        st.last_inject_year    = ck.cur_year;
        st.annual_injected_gbp = 0;
    }
    int64_t cap = o2_annual_ffp_inject_cap_pure(ck.club_valuation_gbp);
    int64_t rem = cap - st.annual_injected_gbp;
    if (rem <= 0) {
        setm("В этом сезоне больше вкладывать нельзя.", "You cannot invest any more this season.");
        return 0;
    }
    int64_t amt = (req_gbp > rem) ? rem : req_gbp;
    st.personal_cash_gbp   = eco_bal_add_i64_saturating(st.personal_cash_gbp, -amt);
    st.annual_injected_gbp += amt;

    eco_bal_cf_add_saturating_pure(cf_ptr, amt);
    o2_post_finrec_delta_pure(cf_ptr, 0x4Cu, amt); // Native Investments (+0x4C) in ThisMonth & ThisSeason!

    // Excessive injection (>70% annual cap) raises FFP scrutiny risk!
    int pct_used = static_cast<int>((st.annual_injected_gbp * 100LL) / std::max<int64_t>(1, cap));
    if (pct_used >= 70) {
        st.ffp_penalty_risk = std::min(100, st.ffp_penalty_risk + 22);
        setm("Деньги переведены клубу. Крупные вложения повышают риск финансовых санкций.",
             "The money has been paid in. Large investments raise the risk of financial penalties.");
    } else {
        setm("Деньги переведены на счёт клуба.",
             "The money has been paid into the club's account.");
    }
    return amt;
}

// Lever 2: Pay Dividend (CF+0x04 -> Personal Cash * equity_pct; hurts Fan Confidence if aggressive/in red!)
static inline int64_t o2_pay_dividend_pure(
    Owner2SaveState& st, const Owner2CockpitSnapshot& ck, uint8_t* cf_ptr, uint8_t* mconf_ptr,
    int64_t gross_div_gbp, int* out_fan_delta = nullptr,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    if (out_fan_delta) *out_fan_delta = 0;
    if (!st.owns_club || !o2_is_actual_cf_strict(cf_ptr) || gross_div_gbp <= 0) {
        setm("Выплатить дивиденды нельзя.", "A dividend cannot be paid.");
        return 0;
    }
    if (ck.in_admin || ck.pfa_embargo) {
        setm("Дивиденды запрещены, пока клуб под внешним управлением или эмбарго.",
             "Dividends are not allowed while the club is in administration or under an embargo.");
        return 0;
    }
    int32_t* p_bal = reinterpret_cast<int32_t*>(cf_ptr + 0x04u);
    if (*p_bal < gross_div_gbp) {
        setm("На счету клуба недостаточно средств.", "The club does not have enough money.");
        return 0;
    }
    int32_t safe_floor = o2_safe_club_reserve_gbp_pure(ck.club_rep);
    bool aggressive = (ck.periods[2].net < 0) || (gross_div_gbp > (*p_bal / 6)) || ((*p_bal - gross_div_gbp) < safe_floor);

    eco_bal_cf_add_saturating_pure(cf_ptr, -gross_div_gbp);
    o2_post_finrec_delta_pure(cf_ptr, 0x18u, gross_div_gbp); // Native Dividends (+0x18) in ThisMonth & ThisSeason!
    int64_t owner_share = (gross_div_gbp * static_cast<int64_t>(st.equity_pct)) / 100LL;
    st.personal_cash_gbp = eco_bal_add_i64_saturating(st.personal_cash_gbp, owner_share);

    int fan_drop = aggressive ? -16 : -4;
    if (out_fan_delta) *out_fan_delta = fan_drop;
    if (mconf_ptr && *reinterpret_cast<const uintptr_t*>(mconf_ptr) == VA_O2_VT_MGR_CONF) {
        int16_t* p_fan = reinterpret_cast<int16_t*>(mconf_ptr + 0x3Cu);
        int nv = static_cast<int>(*p_fan) + fan_drop * 100;
        *p_fan = static_cast<int16_t>(nv < 0 ? 0 : (nv > 10000 ? 10000 : nv));
    }
    if (aggressive) {
        st.egm_revolt_risk = std::min(100, st.egm_revolt_risk + 18);
        setm("Дивиденды выплачены. Болельщики возмущены.",
             "The dividend has been paid. The supporters are furious.");
    } else {
        setm("Дивиденды выплачены.",
             "The dividend has been paid.");
    }
    return owner_share;
}

// Lever 3: Sell (-delta_pct) or Buyback (+delta_pct) Equity (5%..20% steps!)
static inline bool o2_trade_equity_pure(
    Owner2SaveState& st, const Owner2CockpitSnapshot& ck, uint8_t* cf_ptr, int delta_pct,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    if (!st.owns_club || delta_pct == 0 || !o2_is_actual_cf_strict(cf_ptr)) return false;
    int new_eq = static_cast<int>(st.equity_pct) + delta_pct;
    if (delta_pct < 0) {
        // Dilute / issue shares to external investors -> proceeds injected into club cash!
        if (new_eq < 25) {
            setm("Долю нельзя снизить меньше 25%. Продайте её целиком.",
                 "Your shareholding cannot fall below 25%. Sell all of it instead.");
            return false;
        }
        int64_t proceeds = (ck.club_valuation_gbp * static_cast<int64_t>(-delta_pct) * 95LL) / 10000LL;
        eco_bal_cf_add_saturating_pure(cf_ptr, proceeds);
        o2_post_finrec_delta_pure(cf_ptr, 0x4Cu, proceeds); // Native Investments (+0x4C)
        st.equity_pct = static_cast<uint8_t>(new_eq);
        if (st.equity_pct < 51u) {
            setm("Акции проданы. Контрольного пакета у вас больше нет.",
                 "The shares have been sold. You no longer control the club.");
        } else {
            setm("Акции проданы, деньги поступили на счёт клуба.",
                 "The shares have been sold and the club has received the money.");
        }
        return true;
    } else {
        // Buyback shares using Owner Personal Cash (5% control premium)
        if (new_eq > 100) new_eq = 100;
        int actual_d = new_eq - static_cast<int>(st.equity_pct);
        if (actual_d <= 0) { setm("Вы уже владеете всеми акциями клуба.", "You already own all of the shares."); return false; }
        int64_t cost = (ck.club_valuation_gbp * static_cast<int64_t>(actual_d) * 105LL) / 10000LL;
        if (st.personal_cash_gbp < cost) {
            setm("У вас недостаточно личных средств.", "You do not have enough personal cash.");
            return false;
        }
        st.personal_cash_gbp    -= cost;
        st.acquisition_cost_gbp += cost;
        st.equity_pct            = static_cast<uint8_t>(new_eq);
        setm("Акции куплены, ваша доля выросла.",
             "The shares have been bought and your shareholding has grown.");
        return true;
    }
}

// Direct Owner Control of Club Transfer Budget (+0x1C/+0x20), Wage Budget (+0x88), Rev % (+0x24)
static inline bool o2_adjust_club_budgets_pure(
    const Owner2SaveState& st, uint8_t* cf_ptr, int tb_step_sign, int wb_step_sign, int rev_step_sign) {
    if (!st.owns_club || !o2_is_actual_cf_strict(cf_ptr)) return false;
    int32_t bal = *reinterpret_cast<const int32_t*>(cf_ptr + 0x04u);
    if (tb_step_sign != 0) {
        int32_t* p_rtb = reinterpret_cast<int32_t*>(cf_ptr + 0x1Cu);
        int32_t* p_stb = reinterpret_cast<int32_t*>(cf_ptr + 0x20u);
        int32_t step = std::max(25000, std::abs(bal) / 10);
        int64_t nt = static_cast<int64_t>(*p_rtb) + static_cast<int64_t>(tb_step_sign) * step;
        int64_t max_tb = std::max<int64_t>(0, static_cast<int64_t>(bal) * 85LL / 100LL);
        if (nt < 0) nt = 0;
        if (tb_step_sign > 0 && nt > max_tb) nt = max_tb;
        int32_t diff = static_cast<int32_t>(nt) - *p_rtb;
        *p_rtb += diff;
        *p_stb = std::max(0, *p_stb + diff);
        return true;
    }
    if (wb_step_sign != 0) {
        int32_t* p_wb = reinterpret_cast<int32_t*>(cf_ptr + 0x88u);
        int32_t step = std::max(1000, (*p_wb) / 10);
        int64_t nw = static_cast<int64_t>(*p_wb) + static_cast<int64_t>(wb_step_sign) * step;
        if (nw < 2000) nw = 2000;
        if (nw > 5000000) nw = 5000000;
        *p_wb = static_cast<int32_t>(nw);
        return true;
    }
    if (rev_step_sign != 0) {
        int32_t* p_rp = reinterpret_cast<int32_t*>(cf_ptr + 0x24u);
        int32_t nr = *p_rp + rev_step_sign * 10;
        if (nr < 10) nr = 10;
        if (nr > 100) nr = 100;
        *p_rp = nr;
        return true;
    }
    return false;
}

// Defeat Conditions & Periodic LBO/Feeder Servicing Tick (strictly idempotent by GAME_DATE!)
static inline void o2_tick_defeat_and_service_pure(
    Owner2SaveState& st, const Owner2CockpitSnapshot& ck, uint8_t* cf_ptr,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    if (!st.owns_club) return;
    bool cf_ok = o2_is_actual_cf_strict(cf_ptr);
    int32_t* p_bal = cf_ok ? reinterpret_cast<int32_t*>(cf_ptr + 0x04u) : nullptr;

    // 1. Quarterly LBO Debt Service (2% interest + 3% principal/quarter = 5% of remaining LBO debt!)
    int32_t qkey = static_cast<int32_t>(ck.cur_year) * 4 + ((ck.cur_month - 1) / 3);
    if (st.last_lbo_qkey == 0) {
        st.last_lbo_qkey = qkey;
    } else if (qkey > st.last_lbo_qkey && st.lbo_debt_gbp > 0) {
        st.last_lbo_qkey = qkey;
        int64_t interest  = (st.lbo_debt_gbp * 2LL) / 100LL;
        int64_t principal = std::min(st.lbo_debt_gbp, std::max<int64_t>(25000LL, (st.lbo_debt_gbp * 3LL) / 100LL));
        int64_t due       = interest + principal;
        if (p_bal && *p_bal >= due) {
            eco_bal_cf_add_saturating_pure(cf_ptr, -due);
            o2_post_finrec_delta_pure(cf_ptr, 0x08u, interest);  // Native Debt Interest (+0x08)
            o2_post_finrec_delta_pure(cf_ptr, 0x04u, principal); // Native Other Expenses (+0x04)
            st.lbo_debt_gbp -= principal;
            st.lbo_missed_quarters = 0;
        } else if (st.personal_cash_gbp >= due) {
            st.personal_cash_gbp = eco_bal_add_i64_saturating(st.personal_cash_gbp, -due);
            st.lbo_debt_gbp      -= principal;
            st.lbo_missed_quarters = 0;
        } else {
            st.lbo_missed_quarters++;
            if (msg_ru && cru) snprintf(msg_ru, cru, "Платёж по долгу пропущен (%d из 2). Кредиторы грозят забрать клуб.", st.lbo_missed_quarters);
            if (msg_en && cen) snprintf(msg_en, cen, "A debt payment has been missed (%d of 2). The creditors may take the club.", st.lbo_missed_quarters);
        }
    }

    // Defeat Condition #1: Administration (CF+0x85) OR 2 consecutive missed LBO quarters -> Forced Creditor Exit!
    if (ck.in_admin || st.lbo_missed_quarters >= EcoBalCfg::OWNER_LBO_MISS_LIMIT) {
        int64_t rescue = std::max<int64_t>(0LL, (ck.club_valuation_gbp * static_cast<int64_t>(st.equity_pct) * 30LL) / 10000LL - st.lbo_debt_gbp);
        int64_t loss   = rescue - st.acquisition_cost_gbp;
        o2_record_deal_pure(st, st.club_uid, st.club_name, 3u, st.equity_pct, rescue, loss, ck.cur_year);
        st.personal_cash_gbp = eco_bal_add_i64_saturating(st.personal_cash_gbp, rescue);
        st.lbo_debt_gbp       = 0;
        st.owns_club          = false;
        st.forced_default_exit = true;
        if (msg_ru && cru) snprintf(msg_ru, cru, "Кредиторы забрали вашу долю в клубе.");
        if (msg_en && cen) snprintf(msg_en, cen, "The creditors have taken your shares in the club.");
        return;
    }

    // 2. Defeat Condition #2: Minority Shareholder EGM Revolt (equity < 51% OR PLC + critical Fan Confidence!)
    st.egm_revolt_risk = o2_compute_egm_risk_pure(st, ck);
    int32_t mkey = static_cast<int32_t>(ck.cur_year) * 12 + static_cast<int32_t>(ck.cur_month);
    if (st.last_egm_mkey == 0) {
        st.last_egm_mkey = mkey;
    } else if (mkey > st.last_egm_mkey) {
        st.last_egm_mkey = mkey;
        bool vuln = (st.equity_pct < 51u) || ck.is_plc;
        if (vuln && ck.fan_conf_100 < EcoBalCfg::OWNER_EGM_FAN_CRIT) {
            st.egm_low_months++;
            if (ck.fan_conf_100 < EcoBalCfg::OWNER_EGM_FAN_INSTANT || st.egm_low_months >= 2) {
                int64_t buyout = std::max<int64_t>(0LL, (ck.club_valuation_gbp * static_cast<int64_t>(st.equity_pct) * 80LL) / 10000LL - st.lbo_debt_gbp);
                o2_record_deal_pure(st, st.club_uid, st.club_name, 4u, st.equity_pct, buyout, buyout - st.acquisition_cost_gbp, ck.cur_year);
                st.personal_cash_gbp = eco_bal_add_i64_saturating(st.personal_cash_gbp, buyout);
                st.lbo_debt_gbp       = 0;
                st.owns_club          = false;
                st.egm_ousted         = true;
                if (msg_ru && cru) snprintf(msg_ru, cru, "Собрание акционеров сместило вас и выкупило вашу долю.");
                if (msg_en && cen) snprintf(msg_en, cen, "The shareholders have voted you out and bought your shares.");
                return;
            }
        } else {
            st.egm_low_months = 0;
        }
    }

    // 3. Annual Feeder Partner Fees (deducted once per season year under 0x010EFE14 guard!)
    if (p_bal) {
        for (int i = 0; i < st.feeder_count && i < OWNER2_MAX_FEEDERS; ++i) {
            auto& f = st.feeders[i];
            if (!f.active) continue;
            if (f.last_fee_year == 0) f.last_fee_year = ck.cur_year;
            else if (ck.cur_year > f.last_fee_year) {
                f.last_fee_year = ck.cur_year;
                eco_bal_cf_add_saturating_pure(cf_ptr, -static_cast<int64_t>(f.annual_fee_gbp));
                o2_post_finrec_delta_pure(cf_ptr, 0x04u, f.annual_fee_gbp); // Native Other Expenses (+0x04)
            }
        }
    }
}

// Club Flip: Sell Current Club Stake (records realized profit in Personal Cash + Deal History!)
static inline int64_t o2_sell_current_club_pure(
    Owner2SaveState& st, const Owner2CockpitSnapshot& ck,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    if (!st.owns_club) return 0;
    int64_t gross = (ck.club_valuation_gbp * static_cast<int64_t>(st.equity_pct) * 97LL) / 10000LL; // 3% M&A fee
    int64_t net   = gross - st.lbo_debt_gbp;
    if (net < 0) net = 0;
    int64_t profit = net - st.acquisition_cost_gbp;
    o2_record_deal_pure(st, st.club_uid, st.club_name, 2u, st.equity_pct, net, profit, ck.cur_year);
    st.personal_cash_gbp = eco_bal_add_i64_saturating(st.personal_cash_gbp, net);
    st.lbo_debt_gbp       = 0;
    st.owns_club          = false;
    st.equity_pct         = 0;
    if (msg_ru && cru) snprintf(msg_ru, cru, "Клуб %s продан. Новый клуб можно выбрать на этой странице.", st.club_name);
    if (msg_en && cen) snprintf(msg_en, cen, "%s has been sold. You can choose a new club on this page.", st.club_name);
    return net;
}

// Club Flip: Buy a New Club from g_CLUB_DB (0=100% Cash, 1=51% Consortium, 2=LBO 30% Cash + 70% Debt)
static inline bool o2_buy_club_pure(
    Owner2SaveState& st, const Owner2MarketClub& target, uint8_t structure, int16_t cur_year,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    if (st.owns_club) {
        setm("Сначала продайте свою долю в нынешнем клубе.", "Sell your current shareholding first.");
        return false;
    }
    uint8_t eq = 100u;
    int64_t req_cash = target.valuation_gbp;
    int64_t lbo_debt = 0;
    if (structure == 1u) {
        eq       = 51u;
        req_cash = (target.valuation_gbp * 51LL) / 100LL;
    } else if (structure == 2u) {
        eq       = 100u;
        req_cash = (target.valuation_gbp * 30LL) / 100LL;
        lbo_debt = target.valuation_gbp - req_cash;
    }
    if (st.personal_cash_gbp < req_cash) {
        setm("У вас недостаточно личных средств.", "You do not have enough personal cash.");
        return false;
    }
    st.personal_cash_gbp    -= req_cash;
    st.owns_club             = true;
    st.club_uid              = target.club_uid;
    snprintf(st.club_name, sizeof(st.club_name), "%s", target.club_name);
    st.equity_pct            = eq;
    st.acquisition_cost_gbp  = req_cash;
    st.lbo_debt_gbp          = lbo_debt;
    st.lbo_missed_quarters   = 0;
    st.egm_ousted            = false;
    st.forced_default_exit   = false;
    st.feeder_count          = 0;
    memset(st.feeders, 0, sizeof(st.feeders));
    o2_record_deal_pure(st, target.club_uid, target.club_name, 1u, eq, req_cash, 0, cur_year);
    if (msg_ru && cru) snprintf(msg_ru, cru, "Вы купили %u%% акций клуба %s.", static_cast<unsigned>(eq), target.club_name);
    if (msg_en && cen) snprintf(msg_en, cen, "You have bought %u%% of %s.", static_cast<unsigned>(eq), target.club_name);
    return true;
}

// Virtual Feeder Network: Sign / Terminate Partner (up to 2 real clubs from g_CLUB_DB!)
static inline bool o2_sign_feeder_pure(
    Owner2SaveState& st, const Owner2FeederCandidate& cand, uint8_t* cf_ptr, int32_t cur_abs_day, int16_t cur_year,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    if (!st.owns_club || !o2_is_actual_cf_strict(cf_ptr)) { setm("Финансы клуба недоступны.", "Club finances are not available."); return false; }
    if (st.feeder_count >= OWNER2_MAX_FEEDERS) {
        setm("У клуба уже есть два фарм-клуба.", "The club already has two feeder clubs.");
        return false;
    }
    for (int i = 0; i < st.feeder_count; ++i) {
        if (st.feeders[i].active && st.feeders[i].partner_club_uid == cand.club_uid) {
            setm("Этот клуб уже ваш партнёр.", "This club is already a partner.");
            return false;
        }
    }
    int32_t* p_bal = reinterpret_cast<int32_t*>(cf_ptr + 0x04u);
    if (*p_bal < cand.annual_fee_gbp) {
        setm("На счету клуба недостаточно средств.", "The club cannot afford the annual fee.");
        return false;
    }
    eco_bal_cf_add_saturating_pure(cf_ptr, -static_cast<int64_t>(cand.annual_fee_gbp));
    o2_post_finrec_delta_pure(cf_ptr, 0x04u, cand.annual_fee_gbp); // Native Other Expenses (+0x04)
    auto& f = st.feeders[st.feeder_count++];
    memset(&f, 0, sizeof(f));
    f.active           = true;
    f.partner_club_uid = cand.club_uid;
    snprintf(f.partner_name, sizeof(f.partner_name), "%s", cand.club_name);
    f.partner_rep      = cand.club_rep;
    f.annual_fee_gbp   = cand.annual_fee_gbp;
    f.signed_abs_day   = cur_abs_day;
    f.last_fee_year    = cur_year;
    if (msg_ru && cru) snprintf(msg_ru, cru, "Соглашение подписано. Клуб %s стал вашим фарм-клубом.", cand.club_name);
    if (msg_en && cen) snprintf(msg_en, cen, "The agreement has been signed. %s are now a feeder club.", cand.club_name);
    return true;
}

static inline bool o2_drop_feeder_pure(Owner2SaveState& st, int idx) {
    if (idx < 0 || idx >= st.feeder_count) return false;
    for (int i = idx; i + 1 < st.feeder_count; ++i) st.feeders[i] = st.feeders[i + 1];
    st.feeder_count--;
    memset(&st.feeders[st.feeder_count], 0, sizeof(Owner2FeederPartner));
    return true;
}

// =============================================================================
// 4. UNIFIED SIDECAR PERSISTENCE EXTENSION (<save>.fm.ecosystem.json)
//    Serializes Save-Lock + Campus 2.0 + Owner 2.0 (STRICT CLUB+0x14 DB UID!)
// =============================================================================
static inline bool o2_serialize_unified_ecosystem_json_pure(
    const Dof2SaveLockConfig& lock_cfg, const Campus2Store& c2_store, const Owner2SaveState& o2,
    char* buf, size_t cap, size_t* out_len) {
    size_t base_len = 0;
    if (!campus2_serialize_ecosystem_json_pure(lock_cfg, c2_store, buf, cap, &base_len)) return false;
    if (!o2.initialized) { if (out_len) *out_len = base_len; return true; }

    // Replace trailing "\n}\n" with ",\n  \"owner2\": {...}\n}\n"
    char* tail = strrchr(buf, '}');
    if (!tail) return false;
    size_t pos = static_cast<size_t>(tail - buf);
    while (pos > 0 && (buf[pos - 1] == '\n' || buf[pos - 1] == '\r' || buf[pos - 1] == ' ')) --pos;

    auto app = [&](const char* fmt, ...) -> bool {
        if (pos + 4 >= cap) return false;
        va_list ap; va_start(ap, fmt);
        int n = vsnprintf(buf + pos, cap - pos, fmt, ap);
        va_end(ap);
        if (n < 0 || pos + static_cast<size_t>(n) >= cap) return false;
        pos += static_cast<size_t>(n);
        return true;
    };

    char esc_club[128] = {};
    dof_json_escape(o2.club_name, esc_club, sizeof(esc_club));
    if (!app(",\n  \"owner2\": {\n"
             "    \"owns\":%d,\"uid\":%d,\"club\":\"%s\",\"cash\":%lld,\"eq\":%u,\"acq\":%lld,"
             "\"lbo\":%lld,\"lbo_q\":%d,\"lbo_miss\":%d,\"inj\":%lld,\"inj_yr\":%d,"
             "\"ffp\":%d,\"egm\":%d,\"egm_m\":%d,\"oust\":%d,\"def\":%d,\"darc\":%d,\"dprf\":%lld,\n"
             "    \"feeders\":[",
             o2.owns_club ? 1 : 0, o2.club_uid, esc_club,
             static_cast<long long>(o2.personal_cash_gbp), static_cast<unsigned>(o2.equity_pct),
             static_cast<long long>(o2.acquisition_cost_gbp), static_cast<long long>(o2.lbo_debt_gbp),
             o2.last_lbo_qkey, o2.lbo_missed_quarters,
             static_cast<long long>(o2.annual_injected_gbp), static_cast<int>(o2.last_inject_year),
             o2.ffp_penalty_risk, o2.egm_revolt_risk, o2.egm_low_months,
             o2.egm_ousted ? 1 : 0, o2.forced_default_exit ? 1 : 0,
             o2.deals_archived, static_cast<long long>(o2.deals_profit_archived_gbp))) return false;

    for (int i = 0; i < o2.feeder_count && i < OWNER2_MAX_FEEDERS; ++i) {
        const auto& f = o2.feeders[i];
        char ef[120] = {}; dof_json_escape(f.partner_name, ef, sizeof(ef));
        if (!app("%s{\"uid\":%d,\"nm\":\"%s\",\"rep\":%d,\"fee\":%d,\"sd\":%d,\"fy\":%d}",
                 i ? "," : "", f.partner_club_uid, ef, static_cast<int>(f.partner_rep),
                 f.annual_fee_gbp, f.signed_abs_day, static_cast<int>(f.last_fee_year))) return false;
    }
    if (!app("],\n    \"deals\":[")) return false;
    for (int i = 0; i < o2.deal_count && i < OWNER2_MAX_DEALS; ++i) {
        const auto& d = o2.deals[i];
        char ed[120] = {}; dof_json_escape(d.club_name, ed, sizeof(ed));
        if (!app("%s{\"uid\":%d,\"nm\":\"%s\",\"act\":%u,\"eq\":%u,\"amt\":%lld,\"prf\":%lld,\"yr\":%d}",
                 i ? "," : "", d.club_uid, ed, static_cast<unsigned>(d.action_type),
                 static_cast<unsigned>(d.equity_pct), static_cast<long long>(d.amount_gbp),
                 static_cast<long long>(d.profit_gbp), static_cast<int>(d.year))) return false;
    }
    if (!app("]\n  }\n}\n")) return false;
    if (out_len) *out_len = pos;
    return true;
}

static inline void o2_parse_owner2_json_pure(const char* json, Owner2SaveState& out) {
    memset(&out, 0, sizeof(out));
    if (!json) return;
    const char* p = strstr(json, "\"owner2\"");
    if (!p) return;
    p = strchr(p, '{');
    if (!p) return;
    int depth = 0;
    const char* q = p;
    while (*q) {
        if (*q == '{') ++depth;
        else if (*q == '}') { if (--depth == 0) break; }
        ++q;
    }
    if (depth != 0) return;

    auto rd_i64 = [](const char* a, const char* b, const char* k, int64_t def) -> int64_t {
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return def;
        f += strlen(pat);
        while (f < b && (*f == ' ' || *f == '\t')) ++f;
        return _strtoi64(f, nullptr, 10);
    };
    auto rd_str = [](const char* a, const char* b, const char* k, char* dst, size_t cap) {
        if (!dst || !cap) return;
        dst[0] = '\0';
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":\"", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return;
        f += strlen(pat);
        size_t o = 0;
        while (f < b && *f && *f != '"' && o + 1 < cap) {
            if (*f == '\\' && f + 1 < b) ++f;
            dst[o++] = *f++;
        }
        dst[o] = '\0';
    };

    out.initialized          = true;
    out.owns_club            = (rd_i64(p, q, "owns", 1) != 0);
    out.club_uid             = static_cast<int32_t>(rd_i64(p, q, "uid", 0));
    rd_str(p, q, "club", out.club_name, sizeof(out.club_name));
    out.personal_cash_gbp    = rd_i64(p, q, "cash", 500000);
    out.equity_pct           = static_cast<uint8_t>(std::max<int64_t>(0, std::min<int64_t>(100, rd_i64(p, q, "eq", 75))));
    out.acquisition_cost_gbp = rd_i64(p, q, "acq", 0);
    out.lbo_debt_gbp         = rd_i64(p, q, "lbo", 0);
    out.last_lbo_qkey        = static_cast<int32_t>(rd_i64(p, q, "lbo_q", 0));
    out.lbo_missed_quarters  = static_cast<int>(rd_i64(p, q, "lbo_miss", 0));
    out.annual_injected_gbp  = rd_i64(p, q, "inj", 0);
    out.last_inject_year     = static_cast<int16_t>(rd_i64(p, q, "inj_yr", 0));
    out.ffp_penalty_risk     = static_cast<int>(rd_i64(p, q, "ffp", 0));
    out.egm_revolt_risk      = static_cast<int>(rd_i64(p, q, "egm", 0));
    out.egm_low_months       = static_cast<int>(rd_i64(p, q, "egm_m", 0));
    out.egm_ousted           = (rd_i64(p, q, "oust", 0) != 0);
    out.forced_default_exit  = (rd_i64(p, q, "def", 0) != 0);
    out.deals_archived       = static_cast<int32_t>(rd_i64(p, q, "darc", 0));
    out.deals_profit_archived_gbp = rd_i64(p, q, "dprf", 0);

    const char* fp = strstr(p, "\"feeders\"");
    if (fp && fp < q) {
        const char* fb = strchr(fp, '[');
        const char* fe = fb ? strchr(fb, ']') : nullptr;
        const char* cur = fb;
        while (cur && fe && cur < fe && out.feeder_count < OWNER2_MAX_FEEDERS) {
            const char* o0 = strchr(cur, '{');
            if (!o0 || o0 >= fe) break;
            const char* o1 = strchr(o0, '}');
            if (!o1 || o1 >= fe) break;
            auto& f = out.feeders[out.feeder_count++];
            f.active           = true;
            f.partner_club_uid = static_cast<int32_t>(rd_i64(o0, o1, "uid", 0));
            rd_str(o0, o1, "nm", f.partner_name, sizeof(f.partner_name));
            f.partner_rep      = static_cast<int16_t>(rd_i64(o0, o1, "rep", 2000));
            f.annual_fee_gbp   = static_cast<int32_t>(rd_i64(o0, o1, "fee", 40000));
            f.signed_abs_day   = static_cast<int32_t>(rd_i64(o0, o1, "sd", 0));
            f.last_fee_year    = static_cast<int16_t>(rd_i64(o0, o1, "fy", 0));
            cur = o1 + 1;
        }
    }
    const char* dp = strstr(p, "\"deals\"");
    if (dp && dp < q) {
        const char* db = strchr(dp, '[');
        const char* de = db ? strchr(db, ']') : nullptr;
        const char* cur = db;
        while (cur && de && cur < de && out.deal_count < OWNER2_MAX_DEALS) {
            const char* o0 = strchr(cur, '{');
            if (!o0 || o0 >= de) break;
            const char* o1 = strchr(o0, '}');
            if (!o1 || o1 >= de) break;
            auto& d = out.deals[out.deal_count++];
            d.club_uid    = static_cast<int32_t>(rd_i64(o0, o1, "uid", 0));
            rd_str(o0, o1, "nm", d.club_name, sizeof(d.club_name));
            d.action_type = static_cast<uint8_t>(rd_i64(o0, o1, "act", 1));
            d.equity_pct  = static_cast<uint8_t>(rd_i64(o0, o1, "eq", 100));
            d.amount_gbp  = rd_i64(o0, o1, "amt", 0);
            d.profit_gbp  = rd_i64(o0, o1, "prf", 0);
            d.year        = static_cast<int16_t>(rd_i64(o0, o1, "yr", static_cast<int64_t>(era_start_year())));
            cur = o1 + 1;
        }
    }
}

static inline bool o2_save_unified_sidecar_atomic_w(
    const wchar_t* sidecar_path, const Dof2SaveLockConfig& lock_cfg,
    const Campus2Store& c2_store, const Owner2SaveState& o2) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    static char s_ubuf[49152];
    size_t len = 0;
    if (!o2_serialize_unified_ecosystem_json_pure(lock_cfg, c2_store, o2, s_ubuf, sizeof(s_ubuf), &len)) return false;

    wchar_t tmp_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", sidecar_path);
    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, s_ubuf, static_cast<DWORD>(len), &wr, nullptr) && (wr == static_cast<DWORD>(len));
    if (ok) FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp_path); return false; }
    if (!MoveFileExW(tmp_path, sidecar_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static inline bool o2_load_unified_sidecar_safe_w(
    const wchar_t* sidecar_path, Campus2Store& c2_store, Owner2SaveState& o2) {
    memset(&c2_store, 0, sizeof(c2_store));
    memset(&o2, 0, sizeof(o2));
    if (!sidecar_path || !sidecar_path[0]) return false;
    HANDLE h = CreateFileW(sidecar_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    static char s_rbuf[49152];
    DWORD rd = 0;
    BOOL ok = ReadFile(h, s_rbuf, sizeof(s_rbuf) - 1, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return false;
    s_rbuf[rd] = '\0';
    campus2_parse_campus_clubs_json_pure(s_rbuf, c2_store);
    o2_parse_owner2_json_pure(s_rbuf, o2);
    return true;
}

// =============================================================================
// 5. CLUB OWNERSHIP SCREEN: OVERVIEW, FINANCES, BUDGETS & FEEDER CLUBS, CLUB MARKET
// =============================================================================
static inline const char* sp2_slot_name(uint8_t slot, bool ru);          // merch_sponsors_v2_mod.h

// Contracts signed on the Sponsors page carry their own contract type; the game's own ones keep theirs.
static inline const char* o2_sponsor_row_name(const Owner2SponsorRow& s, bool ru) {
    const bool signed_here = (s.flags == 1u && s.exp_doy == 0u);
    return signed_here ? sp2_slot_name(static_cast<uint8_t>(s.type), ru) : o2_sponsor_type_name(s.type, ru);
}

static void o2_paint_overview(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym,
                              const char* hc_name, bool hc_present, float hc_stars) {
    const auto& st = g_o2.state;
    const auto& ck = g_o2.cockpit;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.54f), rx = mid + 4.f;
    char v[96], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, m, sizeof(m)); return m; };
    auto loss  = [&](int64_t g) { return g < 0 ? u.c->bad : u.c->value; };

    // Shareholding
    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Владение" : "Ownership");
    if (st.owns_club) {
        y = fmui_prop(u, c.left, mid, y, ru ? "Клуб" : "Club", st.club_name[0] ? st.club_name : ck.club_name);
        snprintf(v, sizeof(v), "%u%% (%s)", static_cast<unsigned>(st.equity_pct), money((ck.club_valuation_gbp * static_cast<int64_t>(st.equity_pct)) / 100LL, FM_SHORT));
        y = fmui_prop(u, c.left, mid, y, ru ? "Ваша доля" : "Shareholding", v);
        y = fmui_prop(u, c.left, mid, y, ru ? "Форма собственности" : "Company", ck.is_plc ? (ru ? "Публичная компания" : "Public limited") : (ru ? "Частная компания" : "Private"));
        const bool immune = o2_has_sport_sacking_immunity_pure(st, ck);
        y = fmui_prop(u, c.left, mid, y, ru ? "Ваше положение" : "Your Position",
                      immune ? (ru ? "Контрольный пакет" : "In control") : (ru ? "Акционеры могут вас сместить" : "Shareholders can vote you out"), immune ? u.c->value : u.c->alert);
        int64_t left = std::max<int64_t>(0, o2_annual_ffp_inject_cap_pure(ck.club_valuation_gbp) - st.annual_injected_gbp);
        y = fmui_prop(u, c.left, mid, y, ru ? "Можно вложить в этом сезоне" : "Investment Allowed This Season", money(left, FM_SHORT));
    } else {
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, c.left, mid, y, st.forced_default_exit ? (ru ? "Кредиторы забрали вашу долю в клубе." : "The creditors have taken your shares.")
                                   : st.egm_ousted ? (ru ? "Акционеры сместили вас и выкупили вашу долю." : "The shareholders have voted you out.")
                                                   : (ru ? "У вас нет клуба." : "You do not own a club."), u.c->alert);
        y += FMUI_ROW;
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, c.left, mid, y, ru ? "Новый клуб можно купить на рынке клубов." : "A new club can be bought on the Club Market page.", u.c->text);
        y += FMUI_ROW;
    }
    y = fmui_prop(u, c.left, mid, y, ru ? "Личные средства" : "Personal Cash", money(st.personal_cash_gbp, FM_SHORT));
    y = fmui_prop(u, c.left, mid, y, ru ? "Долг за покупку клуба" : "Takeover Debt", st.lbo_debt_gbp > 0 ? money(st.lbo_debt_gbp, FM_SHORT) : (ru ? "Нет" : "None"));
    int64_t net_w = o2_compute_owner_net_worth_pure(st, ck.club_valuation_gbp);
    y = fmui_prop(u, c.left, mid, y, ru ? "Личное состояние" : "Net Worth", money(net_w, FM_LOSS), loss(net_w));

    // Risks: a full bar is bad news, so it is amber and then red
    y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ru ? "Риски" : "Risks");
    int def_risk = ck.in_admin ? 100 : (st.lbo_missed_quarters * 45 + (ck.balance_gbp < 0 ? 25 : 0) + (st.ffp_penalty_risk / 3));
    const char* rl[3] = { ru ? "Бунт акционеров" : "Shareholder Revolt", ru ? "Банкротство" : "Insolvency", ru ? "Финансовые санкции" : "Financial Penalties" };
    const char* rh[3] = { ru ? "При доле меньше 51% или в публичной компании акционеры могут сместить вас, если болельщики недовольны" : "With under 51% or in a public company the shareholders can vote you out when supporters are unhappy",
                          ru ? "Два пропущенных платежа подряд, и клуб заберут кредиторы" : "Two missed payments in a row and the creditors take the club",
                          ru ? "Растёт, если вкладывать в клуб слишком много за один сезон" : "Rises when too much is invested in one season" };
    const int rv[3] = { o2_compute_egm_risk_pure(st, ck), def_risk > 100 ? 100 : def_risk, st.ffp_penalty_risk };
    for (int i = 0; i < 3; ++i) {
        if (fmui_hot(u, fmui_rc(c.left, y, mid, y + FMUI_ROW))) u.tip = rh[i];
        snprintf(v, sizeof(v), "%d%%", rv[i]);
        y = fmui_prop_bar(u, c.left, mid, y, rl[i], v, rv[i] / 100.f, rv[i] >= 55 ? u.c->alert : u.c->warn, 0.42f, 48.f);
    }
    snprintf(v, sizeof(v), "%d%%", ck.fan_conf_100);
    y = fmui_prop_bar(u, c.left, mid, y, ru ? "Доверие болельщиков" : "Supporters' Confidence", v, ck.fan_conf_100 / 100.f, ck.fan_conf_100 < 40 ? u.c->warn : u.c->bar, 0.42f, 48.f);

    // Decisions
    y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ru ? "Решения владельца" : "Owner's Decisions");
    int64_t inj_sm = std::max<int64_t>(50000LL,  std::min<int64_t>(250000LL,  st.personal_cash_gbp / 5));
    int64_t inj_lg = std::max<int64_t>(125000LL, std::min<int64_t>(1000000LL, st.personal_cash_gbp / 2));
    int64_t div_sm = std::max<int64_t>(25000LL,  ck.balance_gbp / 12);
    int64_t div_lg = std::max<int64_t>(75000LL,  ck.balance_gbp / 4);
    const float bw = std::min(150.f, floorf((mid - c.left) * 0.27f));
    auto lever = [&](const char* label, const char* b1, D2D1_RECT_F* r1, const char* b2, D2D1_RECT_F* r2, bool on, const char* h1, const char* h2) {
        fmui_row_bg(u, c.left, mid, y, false, false, 26.f);
        fmui_cell(u, c.left, mid - 2.f * bw - 8.f, y, label, u.c->text, FA_L, FX_NONE, on ? 1.f : 0.45f, 26.f);
        *r2 = fmui_rc(mid - bw - 2.f, y + 2.f, mid - 2.f, y + 25.f);
        fmui_button(u, *r2, b2, on);
        if (r1) { *r1 = fmui_rc(mid - 2.f * bw - 6.f, y + 2.f, mid - bw - 6.f, y + 25.f); fmui_button(u, *r1, b1, on); if (on && fmui_hot(u, *r1)) u.tip = h1; }
        if (on && fmui_hot(u, *r2)) u.tip = h2;
        y += 26.f;
    };
    char b1[40], b2[40];
    fmui_money(inj_sm, rate, sym, FM_SHORT, ru, b1, sizeof(b1)); fmui_money(inj_lg, rate, sym, FM_SHORT, ru, b2, sizeof(b2));
    const char* hi = ru ? "Деньги поступят на счёт клуба" : "The money goes to the club's account";
    lever(ru ? "Вложить личные средства" : "Invest Personal Cash", b1, &g_o2.rc_btn_inject_sm, b2, &g_o2.rc_btn_inject_lg, st.owns_club, hi, hi);
    fmui_money(div_sm, rate, sym, FM_SHORT, ru, b1, sizeof(b1)); fmui_money(div_lg, rate, sym, FM_SHORT, ru, b2, sizeof(b2));
    lever(ru ? "Выплатить дивиденды" : "Pay a Dividend", b1, &g_o2.rc_btn_div_sm, b2, &g_o2.rc_btn_div_lg, st.owns_club,
          ru ? "Вы получите часть по размеру своей доли" : "You receive a part equal to your shareholding", ru ? "Болельщикам это не понравится" : "Supporters will not like it");
    lever(ru ? "Изменить долю" : "Change Shareholding", ru ? "Продать 10%" : "Sell 10%", &g_o2.rc_btn_sell_eq10, ru ? "Купить 10%" : "Buy 10%", &g_o2.rc_btn_buy_eq10, st.owns_club,
          ru ? "Деньги от продажи получит клуб" : "The club receives the money", ru ? "Покупка за личные средства" : "Paid for with personal cash");
    lever(ru ? "Погасить долг за клуб" : "Repay Takeover Debt", nullptr, nullptr, ru ? "Четверть долга" : "Repay a Quarter", &g_o2.rc_btn_repay_lbo, st.lbo_debt_gbp > 0,
          nullptr, ru ? "Из личных средств" : "From personal cash");
    fmui_fill_rows(u, c.left, mid, y, bot);

    // Club summary
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Клуб" : "Club Summary");
    y = fmui_prop(u, rx, c.right, y, ru ? "Стоимость клуба" : "Club Value", money(ck.club_valuation_gbp, FM_SHORT));
    y = fmui_prop(u, rx, c.right, y, ru ? "Баланс" : "Balance", money(ck.balance_gbp, FM_LOSS), loss(ck.balance_gbp));
    y = fmui_prop(u, rx, c.right, y, ru ? "Баланс через год" : "Balance in 12 Months", money(ck.forecast_12m_balance_gbp, FM_LOSS), loss(ck.forecast_12m_balance_gbp));
    y = fmui_prop(u, rx, c.right, y, ru ? "Трансферный бюджет" : "Transfer Budget", money(ck.rem_tb_gbp, FM_SHORT));
    snprintf(v, sizeof(v), "%d%%", ck.rev_pct);
    y = fmui_prop(u, rx, c.right, y, ru ? "Доля продаж в бюджет" : "Transfer Revenue Available", v);
    y = fmui_prop(u, rx, c.right, y, ru ? "Зарплатный бюджет" : "Wage Budget", money(ck.wage_budget_gbp, FM_WEEK));
    y = fmui_prop(u, rx, c.right, y, ru ? "Текущие зарплаты" : "Current Wage", money(ck.cur_wages_gbp, FM_WEEK), ck.cur_wages_gbp > ck.wage_budget_gbp ? u.c->bad : u.c->value);
    snprintf(v, sizeof(v), "%.0f%%", ck.wage_to_turnover_pct);
    y = fmui_prop(u, rx, c.right, y, ru ? "Зарплаты к доходам" : "Wages to Turnover", v, ck.ffp_risk_level == 2u ? u.c->alert : (ck.ffp_risk_level == 1u ? u.c->warn : u.c->value));
    y = fmui_prop(u, rx, c.right, y, ru ? "Кредиты" : "Loans", ck.club_loan.present ? money(ck.club_loan.amount_gbp, FM_SHORT) : (ru ? "Нет" : "None"));
    snprintf(v, sizeof(v), "%s (%d)", money(ck.total_sponsor_annual_gbp, FM_YEAR), ck.sponsor_count);
    y = fmui_prop(u, rx, c.right, y, ru ? "Спонсоры" : "Sponsors", v);

    // Head coach
    y = fmui_heading(u, rx, c.right, y + FMUI_GAP, ru ? "Главный тренер" : "Head Coach");
    fmui_row_bg(u, rx, c.right, y);
    if (hc_present && hc_name && hc_name[0]) {
        int hs = static_cast<int>(hc_stars * 2.f + 0.5f);
        float sw = fmui_stars_width(hs);
        fmui_cell(u, rx, c.right - sw - 8.f, y, hc_name, u.c->value, FA_L, FX_DATA);
        fmui_stars(u, c.right - sw - 4.f, y + 9.f, hs);
        y = fmui_prop(u, rx, c.right, y + FMUI_ROW, ru ? "Состав, тактика и замены" : "Team, Tactics and Substitutions", ru ? "Решает тренер" : "Decided by the coach");
        const char* b = ru ? "Уволить тренера" : "Dismiss Head Coach";
        float w = fmui_button_width(u, b) + 14.f;
        g_o2.rc_btn_sack_hc = fmui_rc(c.right - w, y + 4.f, c.right, y + 27.f);
        fmui_button(u, g_o2.rc_btn_sack_hc, b);
        y += 30.f;
    } else {
        fmui_cell(u, rx, c.right, y, ru ? "Должность свободна. Наймите тренера на экране «Персонал»." : "The post is vacant. Hire a coach on the Staff screen.", u.c->alert);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static void o2_paint_finances(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const auto& st = g_o2.state;
    const auto& ck = g_o2.cockpit;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H, w = c.right - c.left;
    const uint8_t sel = g_o2.pnl_period % 4u;
    char v[96], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, m, sizeof(m)); return m; };
    auto loss  = [&](int64_t g) { return g < 0 ? u.c->bad : u.c->value; };
    const char* per[4] = { ru ? "Этот месяц" : "This Month", ru ? "Прошлый месяц" : "Last Month", ru ? "Этот сезон" : "This Season", ru ? "Прошлый сезон" : "Last Season" };

    // Income and expenditure, four periods each. A click on a heading marks the period.
    const float half = floorf((w - 4.f) * 0.5f);
    float y_end = c.top;
    for (int side = 0; side < 2; ++side) {
        const float x0 = c.left + side * (half + 4.f), x1 = side ? c.right : c.left + half;
        const float lab = floorf((x1 - x0) * 0.29f), cw = (x1 - x0 - lab) / 4.f;
        fmui_heading(u, x0, x1, c.top, nullptr);
        fmui_text(u, side ? (ru ? "Расходы" : "Expenditure") : (ru ? "Доходы" : "Income"), fmui_rc(x0 + 4.f, c.top + 1.f, x0 + lab, c.top + 21.f), FF_13, u.c->text);
        for (int p = 0; p < 4; ++p) {
            D2D1_RECT_F r = fmui_rc(x0 + lab + p * cw, c.top, x0 + lab + (p + 1) * cw, c.top + 19.f);
            if (side == 0) { g_o2.rc_pnl_btn[p] = r; fmui_hit(u, r, per[p]); }
            const bool hot = side == 0 && fmui_hot(u, r);
            fmui_text(u, per[p], fmui_rc(r.left, r.top + 1.f, r.right - 4.f, r.top + 21.f), FF_12, (p == sel || hot) ? u.c->value : u.c->text, FA_R);
        }
        float y = c.top + 20.f;
        auto line = [&](const char* label, const int64_t val[4], bool total) {
            fmui_row_bg(u, x0, x1, y, total);
            fmui_cell(u, x0, x0 + lab, y, label, total ? u.c->value : u.c->text);
            for (int p = 0; p < 4; ++p)
                fmui_cell(u, x0 + lab + p * cw, x0 + lab + (p + 1) * cw, y, money(val[p], FM_FULL | FM_LOSS),
                          val[p] < 0 ? u.c->bad : ((total || p == sel) ? u.c->value : u.c->text), FA_R, FX_NONE, val[p] == 0 ? 0.45f : 1.f);
            y += FMUI_ROW;
        };
        const int n = side ? 12 : 11;
        int64_t q[4];
        for (int i = 0; i < n; ++i) {
            for (int p = 0; p < 4; ++p) q[p] = side ? ck.periods[p].exp[i] : ck.periods[p].inc[i];
            line(side ? o2_exp_label(i, ru) : o2_inc_label(i, ru), q, false);
        }
        for (int p = 0; p < 4; ++p) q[p] = side ? ck.periods[p].total_exp : ck.periods[p].total_inc;
        line(ru ? "Итого" : "Total", q, true);
        if (!side) {
            for (int p = 0; p < 4; ++p) q[p] = ck.periods[p].net;
            line(ru ? "Прибыль/(убыток)" : "Profit/(Loss)", q, true);
        }
        y_end = y;
    }

    // Club value, loans and sponsors
    const float tw = floorf((w - 8.f) / 3.f), y0 = y_end + FMUI_GAP;
    float x0 = c.left, x1 = x0 + tw;
    float y = fmui_heading(u, x0, x1, y0, ru ? "Стоимость клуба" : "Club Value");
    auto put = [&](const char* l, const char* val, uint32_t rgb = 0xFFFFFFFFu) { if (y + FMUI_ROW <= bot + 0.5f) y = fmui_prop(u, x0, x1, y, l, val, rgb); };
    put(ru ? "Оценка" : "Valuation", money(ck.club_valuation_gbp, FM_SHORT));
    put(ru ? "Стоимость состава" : "Squad Value", money(ck.squad_value_gbp, FM_SHORT));
    put(ru ? "Баланс" : "Balance", money(ck.balance_gbp, FM_LOSS), loss(ck.balance_gbp));
    put(ru ? "Баланс через год" : "Balance in 12 Months", money(ck.forecast_12m_balance_gbp, FM_LOSS), loss(ck.forecast_12m_balance_gbp));
    put(ru ? "Текущие зарплаты" : "Current Wage", money(ck.cur_wages_gbp, FM_WEEK));
    snprintf(v, sizeof(v), "%.0f%%", ck.wage_to_turnover_pct);
    put(ru ? "Зарплаты к доходам" : "Wages to Turnover", v, ck.ffp_risk_level == 2u ? u.c->alert : (ck.ffp_risk_level == 1u ? u.c->warn : u.c->value));
    put(ru ? "Содержание кампуса" : "Campus Upkeep", money(ck.campus_opex_monthly_gbp, FM_MONTH));
    fmui_fill_rows(u, x0, x1, y, bot);

    x0 = x1 + 4.f; x1 = x0 + tw;
    y = fmui_heading(u, x0, x1, y0, ru ? "Кредиты" : "Loans");
    if (ck.club_loan.present) {
        put(o2_loan_type_name(ck.club_loan.type, ru), money(ck.club_loan.amount_gbp, FM_SHORT));
        snprintf(v, sizeof(v), "%u", static_cast<unsigned>(ck.club_loan.end_year));
        put(ru ? "Погашение" : "Repaid By", v);
    }
    if (st.lbo_debt_gbp > 0) {
        put(ru ? "Долг за покупку клуба" : "Takeover Debt", money(st.lbo_debt_gbp, FM_SHORT));
        snprintf(v, sizeof(v), ru ? "%d из 2" : "%d of 2", st.lbo_missed_quarters);
        put(ru ? "Пропущено платежей" : "Missed Payments", v, st.lbo_missed_quarters ? u.c->alert : u.c->value);
    }
    if (!ck.club_loan.present && st.lbo_debt_gbp <= 0) { fmui_none(u, x0, x1, y, ru ? "Нет" : "None"); y += FMUI_ROW; }
    if (ck.in_admin || ck.pfa_embargo)
        put(ru ? "Положение" : "Status", ck.in_admin ? (ru ? "Внешнее управление" : "In administration") : (ru ? "Финансовое эмбарго" : "Under embargo"), u.c->alert);
    fmui_fill_rows(u, x0, x1, y, bot);

    x0 = x1 + 4.f; x1 = c.right;
    y = fmui_heading(u, x0, x1, y0, ru ? "Спонсоры" : "Sponsors");
    if (ck.sponsor_count == 0) { fmui_none(u, x0, x1, y, ru ? "Нет" : "None"); y += FMUI_ROW; }
    for (int i = 0; i < ck.sponsor_count; ++i) {
        const auto& s = ck.sponsors[i];
        snprintf(v, sizeof(v), ru ? "%s, до %u" : "%s until %u", money(s.annual_amt_gbp, FM_YEAR), static_cast<unsigned>(s.exp_year));
        put(o2_sponsor_row_name(s, ru), v);
    }
    fmui_fill_rows(u, x0, x1, y, bot);
}

static void o2_paint_budgets(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const auto& st = g_o2.state;
    const auto& ck = g_o2.cockpit;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H, w = c.right - c.left;
    char v[96];

    float y = fmui_heading(u, c.left, c.right, c.top, ru ? "Бюджеты" : "Budgets");
    auto step = [&](const char* label, const char* val, D2D1_RECT_F& rm, D2D1_RECT_F& rp) {
        fmui_row_bg(u, c.left, c.right, y, false, false, 26.f);
        const float xb = c.left + floorf(w * 0.62f), bw = 96.f;
        fmui_cell(u, c.left, c.left + floorf(w * 0.34f), y, label, u.c->text, FA_L, FX_NONE, 1.f, 26.f);
        fmui_cell(u, c.left + floorf(w * 0.34f), xb, y, val, u.c->value, FA_L, FX_NONE, 1.f, 26.f);
        rm = fmui_rc(xb, y + 2.f, xb + bw, y + 25.f);
        rp = fmui_rc(xb + bw + 4.f, y + 2.f, xb + 2.f * bw + 4.f, y + 25.f);
        fmui_button(u, rm, ru ? "Меньше" : "Less", st.owns_club);
        fmui_button(u, rp, ru ? "Больше" : "More", st.owns_club);
        y += 26.f;
    };
    fmui_money(ck.rem_tb_gbp, rate, sym, FM_SHORT, ru, v, sizeof(v));
    step(ru ? "Трансферный бюджет" : "Transfer Budget", v, g_o2.rc_btn_tb_minus, g_o2.rc_btn_tb_plus);
    char a[32], b[32];
    fmui_money(ck.wage_budget_gbp, rate, sym, FM_WEEK, ru, a, sizeof(a)); fmui_money(ck.cur_wages_gbp, rate, sym, FM_WEEK, ru, b, sizeof(b));
    snprintf(v, sizeof(v), ru ? "%s (сейчас %s)" : "%s (currently %s)", a, b);
    step(ru ? "Зарплатный бюджет" : "Wage Budget", v, g_o2.rc_btn_wb_minus, g_o2.rc_btn_wb_plus);
    snprintf(v, sizeof(v), "%d%%", ck.rev_pct);
    step(ru ? "Доля продаж в бюджет" : "Transfer Revenue Available", v, g_o2.rc_btn_rev_minus, g_o2.rc_btn_rev_plus);

    const float cx[5] = { c.left, c.left + floorf(w * 0.40f), c.left + floorf(w * 0.56f), c.right - 124.f, c.right };
    const char* h1[4] = { ru ? "Фарм-клуб" : "Feeder Club", ru ? "Репутация" : "Reputation", ru ? "Взнос" : "Annual Fee", "" };
    y = fmui_columns(u, cx, h1, "llr ", 4, y + FMUI_GAP);
    auto club = [&](const char* name, int16_t rep, int32_t fee, D2D1_RECT_F& r, const char* act, bool on) {
        fmui_row_bg(u, c.left, c.right, y, false, false, 25.f);
        fmui_cell(u, cx[0], cx[1], y, name, u.c->text, FA_L, FX_DATA, 1.f, 25.f);
        fmui_stars(u, cx[1] + 4.f, y + 12.f, static_cast<int>((rep + 500) / 1000));
        fmui_money(fee, rate, sym, FM_YEAR, ru, v, sizeof(v));
        fmui_cell(u, cx[2], cx[3], y, v, u.c->value, FA_R, FX_NONE, 1.f, 25.f);
        r = fmui_rc(cx[3] + 4.f, y + 1.f, c.right - 2.f, y + 24.f);
        fmui_button(u, r, act, on);
        y += 25.f;
    };
    if (st.feeder_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Соглашений с другими клубами нет" : "No agreements with other clubs"); y += FMUI_ROW; }
    for (int i = 0; i < st.feeder_count && i < OWNER2_MAX_FEEDERS; ++i)
        club(st.feeders[i].partner_name, st.feeders[i].partner_rep, st.feeders[i].annual_fee_gbp, g_o2.rc_btn_feeder_drop[i], ru ? "Расторгнуть" : "End Agreement", true);

    const char* h2[4] = { ru ? "Возможные партнёры" : "Possible Partners", ru ? "Репутация" : "Reputation", ru ? "Взнос" : "Annual Fee", "" };
    y = fmui_columns(u, cx, h2, "llr ", 4, y + FMUI_GAP);
    if (g_o2.feeder_cand_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Подходящих клубов сейчас нет" : "No suitable clubs at the moment"); y += FMUI_ROW; }
    for (int i = 0; i < g_o2.feeder_cand_count && i < 6 && y + 25.f <= bot; ++i) {
        const auto& f = g_o2.feeder_cands[i];
        club(f.club_name, f.club_rep, f.annual_fee_gbp, g_o2.rc_btn_feeder_sign[i], f.already_partner ? (ru ? "Партнёр" : "Partner") : (ru ? "Подписать" : "Sign Agreement"),
             st.owns_club && !f.already_partner && st.feeder_count < OWNER2_MAX_FEEDERS);
    }
    fmui_fill_rows(u, c.left, c.right, y, bot);
}

static void o2_paint_market(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const auto& st = g_o2.state;
    const auto& ck = g_o2.cockpit;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H, w = c.right - c.left;
    char v[96], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, m, sizeof(m)); return m; };
    auto loss  = [&](int64_t g) { return g < 0 ? u.c->bad : u.c->value; };

    // Clubs for sale
    const float bw = 76.f, xb = c.right - 3.f * bw - 10.f;
    const float cx[6] = { c.left, c.left + floorf(w * 0.27f), c.left + floorf(w * 0.40f), c.left + floorf(w * 0.50f), c.left + floorf(w * 0.61f), xb };
    const char* h[5] = { ru ? "Клубы на продажу" : "Clubs for Sale", ru ? "Репутация" : "Reputation", ru ? "Стадион" : "Stadium", ru ? "Баланс" : "Balance", ru ? "Цена" : "Price" };
    float y = c.top;
    fmui_heading(u, c.left, c.right, y, nullptr);
    y = fmui_columns(u, cx, h, "llrrr", 5, y, false);
    const char* bl[3] = { ru ? "Целиком" : "Outright", ru ? "51%" : "51%", ru ? "В кредит" : "On Credit" };
    const char* bh[3] = { ru ? "Купить весь клуб за личные средства" : "Buy the whole club with personal cash",
                          ru ? "Купить 51% вместе с другими инвесторами" : "Buy 51% together with other investors",
                          ru ? "Заплатить 30%, остальное взять в долг" : "Pay 30% now and borrow the rest" };
    if (g_o2.market_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Сейчас клубов на продажу нет" : "No clubs are for sale at the moment"); y += FMUI_ROW; }
    for (int i = 0; i < g_o2.market_count && i < 6; ++i) {
        const auto& q = g_o2.market[i];
        fmui_row_bg(u, c.left, c.right, y, false, false, 25.f);
        fmui_cell(u, cx[0], cx[1], y, q.club_name, u.c->text, FA_L, FX_DATA, 1.f, 25.f);
        fmui_stars(u, cx[1] + 4.f, y + 12.f, static_cast<int>((q.club_rep + 500) / 1000));
        snprintf(v, sizeof(v), "%d", q.stadium_cap);
        fmui_cell(u, cx[2], cx[3], y, v, u.c->text, FA_R, FX_NONE, 1.f, 25.f);
        fmui_cell(u, cx[3], cx[4], y, money(q.balance_gbp, FM_LOSS), q.balance_gbp < 0 ? u.c->bad : u.c->text, FA_R, FX_NONE, 1.f, 25.f);
        fmui_cell(u, cx[4], cx[5], y, money(q.valuation_gbp, FM_SHORT), u.c->value, FA_R, FX_NONE, 1.f, 25.f);
        D2D1_RECT_F* r[3] = { &g_o2.rc_btn_mkt_cash[i], &g_o2.rc_btn_mkt_cons[i], &g_o2.rc_btn_mkt_lbo[i] };
        for (int k = 0; k < 3; ++k) {
            *r[k] = fmui_rc(xb + 4.f + k * (bw + 2.f), y + 1.f, xb + 4.f + k * (bw + 2.f) + bw, y + 24.f);
            fmui_button(u, *r[k], bl[k], !st.owns_club);
            if (fmui_hot(u, *r[k])) u.tip = st.owns_club ? (ru ? "Сначала продайте свою долю в нынешнем клубе" : "Sell your current shareholding first") : bh[k];
        }
        y += 25.f;
    }

    // Personal finances and past deals
    y += FMUI_GAP;
    const float mid = c.left + floorf(w * 0.36f), rx = mid + 4.f;
    float yl = fmui_heading(u, c.left, mid, y, ru ? "Личные финансы" : "Personal Finances");
    yl = fmui_prop(u, c.left, mid, yl, ru ? "Личные средства" : "Personal Cash", money(st.personal_cash_gbp, FM_SHORT));
    int64_t net_w = o2_compute_owner_net_worth_pure(st, ck.club_valuation_gbp);
    yl = fmui_prop(u, c.left, mid, yl, ru ? "Личное состояние" : "Net Worth", money(net_w, FM_LOSS), loss(net_w));
    yl = fmui_prop(u, c.left, mid, yl, ru ? "Клуб" : "Club", st.owns_club ? st.club_name : (ru ? "Нет" : "None"));
    if (st.owns_club) {
        snprintf(v, sizeof(v), "%u%%", static_cast<unsigned>(st.equity_pct));
        yl = fmui_prop(u, c.left, mid, yl, ru ? "Ваша доля" : "Shareholding", v);
        if (st.lbo_debt_gbp > 0) yl = fmui_prop(u, c.left, mid, yl, ru ? "Долг за покупку клуба" : "Takeover Debt", money(st.lbo_debt_gbp, FM_SHORT));
        int64_t est_exit = std::max<int64_t>(0, (ck.club_valuation_gbp * static_cast<int64_t>(st.equity_pct) * 97LL) / 10000LL - st.lbo_debt_gbp);
        yl = fmui_prop(u, c.left, mid, yl, ru ? "Выручка от продажи" : "Sale Would Bring", money(est_exit, FM_SHORT));
        const char* b = g_o2.sell_confirm_armed ? (ru ? "Подтвердить продажу" : "Confirm Sale") : (ru ? "Продать долю" : "Sell Shareholding");
        float sw = fmui_button_width(u, ru ? "Подтвердить продажу" : "Sell Shareholding") + 14.f;
        g_o2.rc_btn_sell_club = fmui_rc(mid - sw, yl + 4.f, mid, yl + 27.f);
        fmui_button(u, g_o2.rc_btn_sell_club, b, true, g_o2.sell_confirm_armed ? u.c->alert : 0xFFFFFFFFu);
        yl += 30.f;
    }
    fmui_fill_rows(u, c.left, mid, yl, bot);

    const float dw = c.right - rx;
    const float dx[7] = { rx, rx + floorf(dw * 0.09f), rx + floorf(dw * 0.30f), rx + floorf(dw * 0.57f), rx + floorf(dw * 0.67f), rx + floorf(dw * 0.83f), c.right };
    const char* dh[6] = { ru ? "Год" : "Year", ru ? "Сделка" : "Deal", ru ? "Клуб" : "Club", ru ? "Доля" : "Share", ru ? "Сумма" : "Amount", ru ? "Прибыль" : "Profit" };
    y = fmui_columns(u, dx, dh, "lllrrr", 6, y);
    if (st.deal_count == 0) { fmui_none(u, rx, c.right, y, ru ? "Сделок ещё не было" : "No deals yet"); y += FMUI_ROW; }
    for (int i = st.deal_count - 1; i >= 0 && y + FMUI_ROW <= bot + 0.5f; --i) {
        const auto& d = st.deals[i];
        fmui_row_bg(u, rx, c.right, y);
        snprintf(v, sizeof(v), "%d", static_cast<int>(d.year));
        fmui_cell(u, dx[0], dx[1], y, v, u.c->text);
        fmui_cell(u, dx[1], dx[2], y, d.action_type == 1u ? (ru ? "Покупка" : "Bought") : d.action_type == 2u ? (ru ? "Продажа" : "Sold")
                                    : d.action_type == 3u ? (ru ? "Забрали кредиторы" : "Lost to creditors") : (ru ? "Выкуп акционерами" : "Voted out"), u.c->text);
        fmui_cell(u, dx[2], dx[3], y, d.club_name, u.c->text, FA_L, FX_DATA);
        snprintf(v, sizeof(v), "%u%%", static_cast<unsigned>(d.equity_pct));
        fmui_cell(u, dx[3], dx[4], y, v, u.c->text, FA_R);
        fmui_cell(u, dx[4], dx[5], y, money(d.amount_gbp, FM_SHORT), u.c->value, FA_R);
        fmui_cell(u, dx[5], dx[6], y, d.action_type == 1u ? "-" : money(d.profit_gbp, FM_LOSS), loss(d.profit_gbp), FA_R);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static inline void o2_paint_docked_owner_hub(
    ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru, double mrate, const char* msym,
    const char* hc_name, bool hc_present, float hc_stars) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const D2D1_RECT_F none = fmui_rc(0.f, 0.f, 0.f, 0.f);
    g_o2.rc_btn_inject_sm = g_o2.rc_btn_inject_lg = g_o2.rc_btn_div_sm = g_o2.rc_btn_div_lg = none;
    g_o2.rc_btn_sell_eq10 = g_o2.rc_btn_buy_eq10 = g_o2.rc_btn_repay_lbo = g_o2.rc_btn_sack_hc = none;
    g_o2.rc_btn_tb_minus = g_o2.rc_btn_tb_plus = g_o2.rc_btn_wb_minus = g_o2.rc_btn_wb_plus = none;
    g_o2.rc_btn_rev_minus = g_o2.rc_btn_rev_plus = g_o2.rc_btn_sell_club = none;
    for (int i = 0; i < 4; ++i) g_o2.rc_pnl_btn[i] = none;
    for (int i = 0; i < OWNER2_MAX_FEEDERS; ++i) g_o2.rc_btn_feeder_drop[i] = none;
    for (int i = 0; i < 6; ++i) g_o2.rc_btn_feeder_sign[i] = g_o2.rc_btn_mkt_cash[i] = g_o2.rc_btn_mkt_cons[i] = g_o2.rc_btn_mkt_lbo[i] = none;

    const char* names[4] = { ru ? "Обзор" : "Overview", ru ? "Финансы" : "Finances", ru ? "Бюджеты и фарм-клубы" : "Budgets & Feeder Clubs", ru ? "Рынок клубов" : "Club Market" };
    const uint8_t tab = g_o2.active_tab & 3u;
    char title[96];
    snprintf(title, sizeof(title), "%s - %s", ru ? "Владение клубом" : "Club Ownership", names[tab]);
    D2D1_RECT_F c = fmui_screen(u, title);
    fmui_back(u, &g_o2.rc_close);
    fmui_tabs(u, names, 4, tab, g_o2.rc_tabs);
    if (tab == 0u)      o2_paint_overview(u, c, mrate, msym, hc_name, hc_present, hc_stars);
    else if (tab == 1u) o2_paint_finances(u, c, mrate, msym);
    else if (tab == 2u) o2_paint_budgets(u, c, mrate, msym);
    else                o2_paint_market(u, c, mrate, msym);
    fmui_status(u, ru ? g_o2.last_msg_ru : g_o2.last_msg_en);
    fmui_end(u);
}
