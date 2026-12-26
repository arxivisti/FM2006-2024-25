// =============================================================================
// Module 41A: Personal Wealth, Club Takeover Market & Club Owner Mode (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Works in ANY career mode when [PersonalLife] Enabled=1
// OR [CareerMode] Mode=owner. Zero hooks/allocations when opted out!
//
// Features:
//   1. Personal Finances: reads real HUMAN_NON_PLAYER weekly wage from native
//      FULL_CONTRACT (+0x10), applies progressive income tax (25%..45%),
//      trophy/promotion bonuses & high-rep media endorsements.
//   2. 4 Asset Classes (quarterly mark-to-market, zero daily micromanagement):
//      - Bonds       (+3.5%/yr, 0 drawdown)
//      - Index Fund  (+8.0%/yr, deterministic market pullback up to -18%)
//      - Real Estate (+6.0%/yr steady cashflow, low liquidity penalty on early exit)
//      - Venture     (high risk: x2.5 payoff or write-off)
//   3. Club Valuation & 3-Tier Takeover Market ("Manager -> Owner" path + Mode=owner):
//      - Valuation from real balance (ACTUAL_CLUB_FINANCE+0x04), club rep
//        (TEAM+0x6C), stadium capacity (STADIUM+0x34), and squad value.
//      - Tier 1 Distressed lower-league clubs (€300k–€2M, direct purchase)
//      - Tier 2 Mid-table clubs (€5M–€30M, 51% Consortium OR LBO 25-30% down + debt)
//      - Tier 3 Top clubs (only during rare 2-4%/season ownership sale window)
//   4. Anti-Cheat Owner Cash Injection Cap (strict PSR/FFP equity/shareholder-loan cap)
//      + L3 Negative Detector `owner_detect_infinite_injection_violation_pure`.
// =============================================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

static constexpr int     OWNER_MAX_MARKET_CLUBS       = 8;
static constexpr int64_t OWNER_MAX_MONEY_GBP          = 1500000000LL; // Safe internal ceiling
static constexpr int64_t OWNER_PSR_3YR_INJECT_CAP_GBP = 35000000LL;   // Max 3-yr owner equity/loan injection (~€100M scaled)
static constexpr int64_t OWNER_SINGLE_INJECT_CAP_GBP  = 15000000LL;   // Max single seasonal injection (~€42M scaled)

enum OwnerTakeoverTier : uint8_t {
    OWNER_TIER_DISTRESSED = 1, // €300k–€2M (~100k–720k internal GBP @ 2.8x)
    OWNER_TIER_MIDTABLE   = 2, // €5M–€30M  (~1.8M–10.7M internal GBP)
    OWNER_TIER_ELITE      = 3, // >€30M (requires rare 2-4%/season sale window!)
};

enum OwnerBuyStructure : uint8_t {
    OWNER_BUY_DIRECT     = 0, // 100% cash purchase
    OWNER_BUY_CONSORTIUM = 1, // 51% controlling stake led by player (51% equity)
    OWNER_BUY_LBO        = 2, // 28% down payment + 72% LBO bank debt serviced from club P&L
};

struct OwnerPortfolio {
    int64_t cash_gbp;              // Liquid personal cash (internal GBP)
    int64_t bonds_gbp;             // +3.5%/yr, 0 drawdown
    int64_t index_fund_gbp;        // +8.0%/yr avg, up to -18% crash risk
    int64_t real_estate_gbp;       // +6.0%/yr cashflow, 8% early-liquidation friction
    int64_t venture_gbp;           // High risk: x2.5 exit or write-off
    int64_t personal_debt_gbp;     // Personal liabilities
    int64_t total_tax_paid_gbp;
    int64_t last_weekly_wage_gbp;  // Live read from HUMAN_NON_PLAYER FULL_CONTRACT+0x10
    int32_t last_quarter_key;      // year*4 + quarter (idempotent quarterly yield)
    int32_t last_salary_month_key; // year*12 + month (idempotent monthly salary deposit)
    char    last_market_note_ru[144];
    char    last_market_note_en[144];
};

struct OwnerClubMarketEntry {
    int32_t club_uid;
    char    club_name[64];
    int16_t club_rep;              // 0..10000
    int32_t balance_gbp;           // Native ACTUAL_CLUB_FINANCE+0x04
    int32_t stadium_cap;           // Native STADIUM+0x34
    int64_t squad_value_gbp;
    int64_t valuation_gbp;         // Computed fair value (internal GBP)
    uint8_t tier;                  // OwnerTakeoverTier (1..3)
    bool    sale_window_open;      // Always true for Tier 1/2; 2-4%/season rare window for Tier 3!
    bool    insider_tip;           // Highlighted early via PersonalLife Network!
};

struct OwnerClubEquityState {
    bool    is_owner;              // True in Mode=owner OR after completing a takeover
    int32_t owned_club_uid;
    char    owned_club_name[64];
    uint8_t equity_pct;            // 51..100%
    uint8_t buy_structure;         // OwnerBuyStructure
    int64_t club_lbo_debt_gbp;     // Remaining LBO acquisition debt (serviced from club P&L)
    int64_t shareholder_loan_gbp;  // Cumulative owner loans to club
    int64_t injected_3yr_gbp[3];   // Rolling 3-season injection tracker for PSR/FFP cap
    int16_t last_inject_season;
};

static inline int64_t owner_clamp_money(int64_t v) {
    if (v < 0) return 0;
    if (v > OWNER_MAX_MONEY_GBP) return OWNER_MAX_MONEY_GBP;
    return v;
}

static inline int64_t owner_net_worth_pure(const OwnerPortfolio& pf) {
    int64_t gross = pf.cash_gbp + pf.bonds_gbp + pf.index_fund_gbp + pf.real_estate_gbp + pf.venture_gbp;
    return gross - pf.personal_debt_gbp;
}

// Progressive personal income tax (25%..45%) based on annualized internal GBP salary
static inline int owner_progressive_tax_pct_pure(int64_t weekly_wage_gbp) {
    int64_t annual = weekly_wage_gbp * 52LL;
    if (annual <= 100000LL)  return 25;
    if (annual <= 350000LL)  return 32;
    if (annual <= 1000000LL) return 38;
    if (annual <= 2500000LL) return 42;
    return 45;
}

// Deposit 1 month (~4.33 weeks) of real salary after progressive tax + optional trophy/media bonus
static inline int64_t owner_apply_monthly_salary_pure(OwnerPortfolio& pf, int64_t weekly_wage_gbp,
                                                      int64_t trophy_or_media_bonus_gbp,
                                                      int64_t* out_tax_paid = nullptr) {
    if (weekly_wage_gbp < 0) weekly_wage_gbp = 0;
    if (trophy_or_media_bonus_gbp < 0) trophy_or_media_bonus_gbp = 0;
    pf.last_weekly_wage_gbp = weekly_wage_gbp;
    int64_t gross = (weekly_wage_gbp * 52LL) / 12LL + trophy_or_media_bonus_gbp;
    int tax_pct   = owner_progressive_tax_pct_pure(weekly_wage_gbp);
    int64_t tax   = (gross * static_cast<int64_t>(tax_pct)) / 100LL;
    int64_t net   = gross - tax;
    pf.cash_gbp           = owner_clamp_money(pf.cash_gbp + net);
    pf.total_tax_paid_gbp += tax;
    if (out_tax_paid) *out_tax_paid = tax;
    return net;
}

// Deterministic hash for quarterly market simulation (0 external RNG deps!)
static inline uint32_t owner_mix_u32(uint32_t x) {
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x;
}

// Allocate cash into one of the 4 asset classes (asset_idx: 0=Bonds, 1=Index, 2=RealEstate, 3=Venture)
// amount_gbp > 0 buys; amount_gbp < 0 liquidates back to cash (Real Estate has 8% illiquidity cost!)
static inline bool owner_allocate_asset_pure(OwnerPortfolio& pf, int asset_idx, int64_t amount_gbp) {
    if (asset_idx < 0 || asset_idx > 3 || amount_gbp == 0) return false;
    int64_t* slot = (asset_idx == 0) ? &pf.bonds_gbp
                  : (asset_idx == 1) ? &pf.index_fund_gbp
                  : (asset_idx == 2) ? &pf.real_estate_gbp
                                     : &pf.venture_gbp;
    if (amount_gbp > 0) {
        if (pf.cash_gbp < amount_gbp) return false;
        pf.cash_gbp -= amount_gbp;
        *slot = owner_clamp_money(*slot + amount_gbp);
        return true;
    } else {
        int64_t sell = -amount_gbp;
        if (*slot < sell) sell = *slot;
        if (sell <= 0) return false;
        *slot -= sell;
        int64_t proceeds = (asset_idx == 2) ? ((sell * 92LL) / 100LL) : sell; // 8% Real Estate illiquidity friction
        pf.cash_gbp = owner_clamp_money(pf.cash_gbp + proceeds);
        return true;
    }
}

struct OwnerQuarterYieldReport {
    int64_t bonds_delta;
    int64_t index_delta;
    int64_t real_estate_cashflow;
    int64_t venture_delta;
    bool    index_pullback;
    bool    venture_hit;
    bool    venture_writeoff;
};

// Quarterly investment recalculation (strictly bounded, deterministic per quarter_seed!)
static inline OwnerQuarterYieldReport owner_step_quarter_investments_pure(OwnerPortfolio& pf, uint32_t quarter_seed) {
    OwnerQuarterYieldReport rep{};
    uint32_t h1 = owner_mix_u32(quarter_seed ^ 0xA1B2C3D4u);
    uint32_t h2 = owner_mix_u32(quarter_seed ^ 0x5E6F7A8Bu);

    // 1. Bonds: steady +3.5%/yr -> +0.875%/quarter (NEVER negative!)
    if (pf.bonds_gbp > 0) {
        int64_t d = (pf.bonds_gbp * 875LL) / 100000LL;
        pf.bonds_gbp = owner_clamp_money(pf.bonds_gbp + d);
        rep.bonds_delta = d;
    }

    // 2. Index Fund: +8%/yr baseline (+2.0%/quarter), ~14% chance of market pullback (-6%..-18%)
    if (pf.index_fund_gbp > 0) {
        uint32_t roll = h1 % 100u;
        int64_t pct_bp = 200LL; // +2.00%
        if (roll < 14u) {
            // Pullback between -6% and -18%
            pct_bp = -static_cast<int64_t>(600u + (h1 % 1201u));
            rep.index_pullback = true;
        } else if (roll >= 82u) {
            pct_bp = 420LL; // Rally +4.2%
        }
        int64_t d = (pf.index_fund_gbp * pct_bp) / 10000LL;
        pf.index_fund_gbp = owner_clamp_money(pf.index_fund_gbp + d);
        rep.index_delta = d;
    }

    // 3. Real Estate: +6%/yr cashflow (+1.5%/quarter) paid directly into liquid cash
    if (pf.real_estate_gbp > 0) {
        int64_t cf = (pf.real_estate_gbp * 150LL) / 10000LL;
        pf.cash_gbp = owner_clamp_money(pf.cash_gbp + cf);
        rep.real_estate_cashflow = cf;
    }

    // 4. Venture Capital: rare quarterly resolution — 9% chance x2.5 exit to cash, 12% write-off (-70%)
    if (pf.venture_gbp > 0) {
        uint32_t vroll = h2 % 100u;
        if (vroll < 9u) {
            int64_t payout = owner_clamp_money((pf.venture_gbp * 25LL) / 10LL);
            rep.venture_delta = payout - pf.venture_gbp;
            pf.cash_gbp       = owner_clamp_money(pf.cash_gbp + payout);
            pf.venture_gbp    = 0;
            rep.venture_hit   = true;
        } else if (vroll < 21u) {
            int64_t loss = (pf.venture_gbp * 70LL) / 100LL;
            pf.venture_gbp   -= loss;
            rep.venture_delta = -loss;
            rep.venture_writeoff = true;
        }
    }

    if (rep.venture_hit) {
        snprintf(pf.last_market_note_ru, sizeof(pf.last_market_note_ru), "Венчурный экзит x2.5 — прибыль выведена в кэш!");
        snprintf(pf.last_market_note_en, sizeof(pf.last_market_note_en), "Venture exit x2.5 — proceeds wired to cash!");
    } else if (rep.index_pullback) {
        snprintf(pf.last_market_note_ru, sizeof(pf.last_market_note_ru), "Коррекция фондового рынка: индексный фонд просел.");
        snprintf(pf.last_market_note_en, sizeof(pf.last_market_note_en), "Equity market pullback: index fund dipped.");
    } else if (rep.venture_writeoff) {
        snprintf(pf.last_market_note_ru, sizeof(pf.last_market_note_ru), "Списание венчурного стартапа (-70%% позиции).");
        snprintf(pf.last_market_note_en, sizeof(pf.last_market_note_en), "Venture startup write-off (-70%% position).");
    } else {
        snprintf(pf.last_market_note_ru, sizeof(pf.last_market_note_ru), "Квартальный купон и рента зачислены на счёт.");
        snprintf(pf.last_market_note_en, sizeof(pf.last_market_note_en), "Quarterly bond coupon & real-estate rent credited.");
    }
    return rep;
}

// -----------------------------------------------------------------------------
// Club Valuation & 3-Tier Takeover Market (internal GBP; scaled x2.80 on screen!)
// -----------------------------------------------------------------------------
static inline int64_t owner_compute_club_valuation_pure(int32_t balance_gbp, int16_t club_rep,
                                                        int32_t stadium_cap, int64_t squad_value_gbp,
                                                        uint8_t* out_tier = nullptr) {
    if (club_rep < 500) club_rep = 500;
    if (club_rep > 10000) club_rep = 10000;
    if (stadium_cap < 500) stadium_cap = 500;
    if (stadium_cap > 120000) stadium_cap = 120000;
    if (squad_value_gbp < 0) squad_value_gbp = 0;

    // Brand / reputation curve (quintic scaled so Distressed=€300k-€2M, Mid=€5M-€30M, Elite=€35M-€600M at 2.8x!)
    double r = static_cast<double>(club_rep) / 10000.0;
    double r5 = r * r * r * r * r;
    int64_t brand_gbp = static_cast<int64_t>(r5 * 85000000.0 + r * 220000.0);
    int64_t stad_gbp  = static_cast<int64_t>(stadium_cap) * static_cast<int64_t>(65 + static_cast<int>(r * 220.0));
    int64_t raw_val   = brand_gbp + stad_gbp + (squad_value_gbp * 40LL) / 100LL + (balance_gbp * 65LL) / 100LL;

    // Distressed club discount if club is in deep negative balance
    if (balance_gbp < -250000 && club_rep < 4500) {
        raw_val = (raw_val * 55LL) / 100LL;
    }
    if (raw_val < 110000LL) raw_val = 110000LL; // ~€308k minimum at 2.8x
    if (raw_val > 600000000LL) raw_val = 600000000LL;

    uint8_t tier = OWNER_TIER_MIDTABLE;
    if (raw_val <= 750000LL || (balance_gbp < 0 && raw_val <= 1200000LL)) {
        tier = OWNER_TIER_DISTRESSED;
    } else if (raw_val >= 11000000LL || club_rep >= 7200) {
        tier = OWNER_TIER_ELITE;
    }
    if (out_tier) *out_tier = tier;
    return raw_val;
}

// Rare 2-4%/season sale window for Tier 3 Elite clubs (deterministic from club_uid + season_year!)
static inline bool owner_is_elite_sale_window_open_pure(int32_t club_uid, int16_t season_year,
                                                        int32_t balance_gbp, bool insider_network) {
    uint32_t h = owner_mix_u32(static_cast<uint32_t>(club_uid) * 2654435761u ^ static_cast<uint32_t>(season_year) * 40503u);
    uint32_t chance = (balance_gbp < -5000000) ? 8u : (insider_network ? 4u : 3u); // 3% base, 4% w/ network, 8% crisis
    return (h % 100u) < chance;
}

struct OwnerTakeoverQuote {
    bool    allowed;
    uint8_t buy_structure;
    uint8_t equity_pct;
    int64_t required_cash_gbp;
    int64_t club_lbo_debt_gbp;
    const char* reject_reason_en;
    const char* reject_reason_ru;
};

static inline OwnerTakeoverQuote owner_quote_takeover_pure(const OwnerClubMarketEntry& target,
                                                           OwnerBuyStructure structure,
                                                           int64_t buyer_cash_gbp) {
    OwnerTakeoverQuote q{};
    q.buy_structure = static_cast<uint8_t>(structure);

    if (target.tier == OWNER_TIER_ELITE && !target.sale_window_open) {
        q.reject_reason_en = "Elite club is not for sale this season (rare 2-4%/yr window)";
        q.reject_reason_ru = "Топ-клуб не выставлен на продажу в этом сезоне (окно 2-4%/год)";
        return q;
    }
    if (target.tier == OWNER_TIER_DISTRESSED && structure != OWNER_BUY_DIRECT) {
        structure = OWNER_BUY_DIRECT;
        q.buy_structure = OWNER_BUY_DIRECT;
    }

    if (structure == OWNER_BUY_DIRECT) {
        q.equity_pct        = 100u;
        q.required_cash_gbp = target.valuation_gbp;
        q.club_lbo_debt_gbp = 0;
    } else if (structure == OWNER_BUY_CONSORTIUM) {
        q.equity_pct        = 51u;
        q.required_cash_gbp = (target.valuation_gbp * 51LL) / 100LL;
        q.club_lbo_debt_gbp = 0;
    } else { // OWNER_BUY_LBO (28% own equity + 72% bank LBO loan serviced by club!)
        q.equity_pct        = 100u;
        q.required_cash_gbp = (target.valuation_gbp * 28LL) / 100LL;
        q.club_lbo_debt_gbp = target.valuation_gbp - q.required_cash_gbp;
    }

    if (buyer_cash_gbp < q.required_cash_gbp) {
        q.reject_reason_en = "Insufficient personal liquid cash for this acquisition tier";
        q.reject_reason_ru = "Недостаточно личных свободных средств для этой сделки";
        return q;
    }
    q.allowed = true;
    return q;
}

static inline bool owner_execute_takeover_pure(OwnerPortfolio& pf, OwnerClubEquityState& eq,
                                               const OwnerClubMarketEntry& target,
                                               OwnerBuyStructure structure,
                                               OwnerTakeoverQuote* out_quote = nullptr) {
    OwnerTakeoverQuote q = owner_quote_takeover_pure(target, structure, pf.cash_gbp);
    if (out_quote) *out_quote = q;
    if (!q.allowed) return false;

    pf.cash_gbp             -= q.required_cash_gbp;
    eq.is_owner              = true;
    eq.owned_club_uid        = target.club_uid;
    snprintf(eq.owned_club_name, sizeof(eq.owned_club_name), "%s", target.club_name);
    eq.equity_pct            = q.equity_pct;
    eq.buy_structure         = q.buy_structure;
    eq.club_lbo_debt_gbp     = q.club_lbo_debt_gbp;
    return true;
}

// -----------------------------------------------------------------------------
// Anti-Cheat Owner Cash Injection (Strict PSR/FFP 3-Year Rolling Cap!)
// -----------------------------------------------------------------------------
static inline int64_t owner_get_3yr_injected_gbp_pure(const OwnerClubEquityState& eq) {
    return eq.injected_3yr_gbp[0] + eq.injected_3yr_gbp[1] + eq.injected_3yr_gbp[2];
}

// L3 Negative Detector: catches ANY attempt to inject money exceeding personal cash OR PSR 3-yr cap!
static inline bool owner_detect_infinite_injection_violation_pure(int64_t requested_gbp,
                                                                  int64_t personal_cash_gbp,
                                                                  int64_t already_injected_3yr_gbp) {
    if (requested_gbp <= 0) return true;
    if (requested_gbp > personal_cash_gbp) return true;
    if (requested_gbp > OWNER_SINGLE_INJECT_CAP_GBP) return true;
    if (already_injected_3yr_gbp + requested_gbp > OWNER_PSR_3YR_INJECT_CAP_GBP) return true;
    return false;
}

static inline int64_t owner_inject_shareholder_loan_pure(OwnerPortfolio& pf, OwnerClubEquityState& eq,
                                                         int16_t cur_season_year, int64_t requested_gbp,
                                                         int32_t* io_club_balance_gbp,
                                                         int32_t* io_club_rem_tb_gbp = nullptr) {
    if (!eq.is_owner || requested_gbp <= 0) return 0;
    if (cur_season_year > eq.last_inject_season && eq.last_inject_season > 0) {
        eq.injected_3yr_gbp[2] = eq.injected_3yr_gbp[1];
        eq.injected_3yr_gbp[1] = eq.injected_3yr_gbp[0];
        eq.injected_3yr_gbp[0] = 0;
    }
    eq.last_inject_season = cur_season_year;

    int64_t rem_psr = OWNER_PSR_3YR_INJECT_CAP_GBP - owner_get_3yr_injected_gbp_pure(eq);
    if (rem_psr <= 0) return 0;

    int64_t allowed = requested_gbp;
    if (allowed > pf.cash_gbp)                  allowed = pf.cash_gbp;
    if (allowed > OWNER_SINGLE_INJECT_CAP_GBP)  allowed = OWNER_SINGLE_INJECT_CAP_GBP;
    if (allowed > rem_psr)                      allowed = rem_psr;
    if (allowed <= 0) return 0;

    pf.cash_gbp             -= allowed;
    eq.shareholder_loan_gbp += allowed;
    eq.injected_3yr_gbp[0]  += allowed;
    if (io_club_balance_gbp) {
        int64_t nb = static_cast<int64_t>(*io_club_balance_gbp) + allowed;
        if (nb > 2000000000LL) nb = 2000000000LL;
        *io_club_balance_gbp = static_cast<int32_t>(nb);
    }
    if (io_club_rem_tb_gbp) {
        // Only 50% of shareholder loan flows directly to transfer budget (rest strengthens working capital!)
        int64_t ntb = static_cast<int64_t>(*io_club_rem_tb_gbp) + (allowed / 2LL);
        if (ntb > 2000000000LL) ntb = 2000000000LL;
        *io_club_rem_tb_gbp = static_cast<int32_t>(ntb);
    }
    return allowed;
}

// L3 Negative Detector (Gate 2): NegFastTopClubBuy=CAUGHT
// Proves an ordinary manager's post-tax salary minus lifestyle burn over <= 2 seasons CANNOT buy a Tier-3 top club!
static inline bool owner_detect_fast_top_club_buy_pure(int64_t weekly_wage_gbp, int seasons,
                                                       int64_t monthly_burn_gbp,
                                                       int64_t top_club_valuation_gbp,
                                                       int64_t* out_saved_cash = nullptr) {
    OwnerPortfolio sim{};
    sim.cash_gbp = 150000LL; // Modest career starting savings
    int months = (seasons > 0 ? seasons : 2) * 12;
    for (int m = 0; m < months; ++m) {
        owner_apply_monthly_salary_pure(sim, weekly_wage_gbp, 0);
        if (sim.cash_gbp >= monthly_burn_gbp) sim.cash_gbp -= monthly_burn_gbp;
        else sim.cash_gbp = 0;
    }
    if (out_saved_cash) *out_saved_cash = sim.cash_gbp;
    OwnerClubMarketEntry top{};
    top.club_uid = 9999; top.tier = OWNER_TIER_ELITE; top.valuation_gbp = top_club_valuation_gbp; top.sale_window_open = true;
    OwnerTakeoverQuote q_dir = owner_quote_takeover_pure(top, OWNER_BUY_DIRECT, sim.cash_gbp);
    OwnerTakeoverQuote q_lbo = owner_quote_takeover_pure(top, OWNER_BUY_LBO,    sim.cash_gbp);
    // Returns true (CAUGHT = properly blocked!) when fast top-club acquisition is IMPOSSIBLE!
    return (!q_dir.allowed && !q_lbo.allowed);
}
