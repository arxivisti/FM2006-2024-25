// =============================================================================
// Module 43: Club Merch Studio & Hard P&L / PSR-FFP Balance Engine (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [MerchStudio] Enabled=1 (or Mode=owner).
//
// Features:
//   1. 3 Kit Production Models (contract signed every 2-3 seasons):
//      - Global Giant      (high annual fix, 12% royalty)
//      - Boutique Designer (medium fix, 28% royalty, +brand image)
//      - In-House Studio   (0 fix, upfront batch print cost, 100% margin —
//                           STRICTLY requires Museum & Megastore on Campus!)
//   2. Vector Direct2D Kit Customizer (Home / Away / Third: pattern, collar,
//      accent RGB) + Limited Seasonal/Trophy Drops (Retro, Champions Capsule,
//      Derby Pack).
//   3. Real Inventory Risk: pre-season batch ordering -> unsold overstock on
//      poor season liquidated at -50% clearance; trophy surge triggers Sold Out!
//   4. Live Squad Top-5 Sellers: ranks actual club squad players by rep/CA/role.
//   5. Pricing vs Fan Loyalty Elasticity (price gouging penalizes fan trust!).
//   6. Hard Monthly P&L & 3-Year Rolling PSR/FFP Engine -> applies ONLY clamped
//      net_delta to native ACTUAL_CLUB_FINANCE (+0x04), with relegation/no-Europe
//      commercial shock (-35%..-50%) while OPEX & LBO debt service remain fixed!
// =============================================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "club_campus_mod.h"

static constexpr int     MERCH_TOP_SELLERS           = 5;
static constexpr int32_t PNL_MAX_MONTHLY_GAIN_GBP    = 6000000;  // Anti-inflation monthly net ceiling
static constexpr int32_t PNL_MAX_MONTHLY_LOSS_GBP    = -8000000; // Safe floor against integer underflow
static constexpr int64_t PSR_3YR_MAX_LOSS_SMALL_GBP  = 6000000LL;
static constexpr int64_t PSR_3YR_MAX_LOSS_ELITE_GBP  = 35000000LL; // ~€100M scaled 3-yr PSR ceiling

enum MerchProdModel : uint8_t {
    MERCH_MODEL_GIANT    = 0, // Big fixed fee, 12% retail royalty
    MERCH_MODEL_BOUTIQUE = 1, // Medium fixed fee, 28% royalty, +image
    MERCH_MODEL_INHOUSE  = 2, // 0 fix, 100% margin, upfront batch cost (REQUIRES Megastore!)
};

enum MerchKitPattern : uint8_t {
    KIT_PAT_SOLID      = 0, // Classic minimal
    KIT_PAT_STRIPES    = 1, // Vertical stripes
    KIT_PAT_HOOPS      = 2, // Horizontal hoops
    KIT_PAT_SASH       = 3, // Diagonal sash
    KIT_PAT_GRADIENT   = 4, // Subtle vertical gradient
    KIT_PAT_RETRO_TRIM = 5, // Retro trim & collar accent
    KIT_PAT_COUNT      = 6,
};

enum MerchKitCollar : uint8_t {
    KIT_COL_CREW  = 0,
    KIT_COL_VNECK = 1,
    KIT_COL_POLO  = 2,
};

enum MerchPriceTier : uint8_t {
    MERCH_PRICE_FAN_FRIENDLY = 0, // -15% price, +fan loyalty, +18% volume
    MERCH_PRICE_FAIR         = 1, // Standard market price
    MERCH_PRICE_PREMIUM      = 2, // +18% price, -1 fan loyalty/mo, -12% volume
    MERCH_PRICE_GOUGING      = 3, // +35% price, -4 fan loyalty/mo, -28% volume & attendance drag!
};

enum MerchDropKind : uint8_t {
    MERCH_DROP_NONE      = 0,
    MERCH_DROP_RETRO     = 1,
    MERCH_DROP_CHAMPIONS = 2,
    MERCH_DROP_DERBY     = 3,
};

struct MerchKitDesign {
    uint8_t  pattern;       // MerchKitPattern (0..4)
    uint8_t  collar;        // MerchKitCollar (0..2)
    uint32_t primary_rgb;   // 0xRRGGBB
    uint32_t secondary_rgb; // 0xRRGGBB
    uint32_t accent_rgb;    // 0xRRGGBB
};

struct MerchTopSeller {
    int32_t person_uid;
    char    name[56];
    char    pos_tag[12];
    int16_t ca_or_rep;
    int32_t est_shirts_sold;
};

struct MerchStudioState {
    uint8_t        model;              // MerchProdModel (0..2)
    int16_t        contract_until_yr;  // 2-3 season lock
    int32_t        annual_fixed_gbp;
    uint8_t        price_tier;         // MerchPriceTier (0..3)
    uint8_t        active_kit_slot;    // 0=Home, 1=Away, 2=Third
    MerchKitDesign kits[3];

    int32_t        season_batch_ordered; // Pre-season ordered units (inventory risk!)
    int32_t        season_units_sold;
    int32_t        season_overstock;
    bool           season_sold_out;
    uint8_t        active_drop;        // MerchDropKind
    int32_t        drop_revenue_gbp;
    int32_t        last_season_net_gbp;

    int            top_seller_count;
    MerchTopSeller top_sellers[MERCH_TOP_SELLERS];
};

struct ClubPnlPsrState {
    int64_t last_month_campus_rev_gbp;
    int64_t last_month_merch_rev_gbp;
    int64_t last_month_opex_gbp;
    int64_t last_month_debt_svc_gbp;
    int64_t last_month_tax_gbp;
    int32_t last_month_net_delta_gbp;  // Exact clamped delta applied to ACTUAL_CLUB_FINANCE+0x04!

    int64_t psr_season_net_gbp[3];     // Rolling 3-season P&L net (negative = loss)
    int16_t psr_cur_season_yr;
    uint8_t psr_status;                // 0=Compliant, 1=Warning, 2=Breach/Sanction
    int32_t psr_fine_applied_gbp;
    bool    psr_transfer_embargo;
    int32_t last_pnl_month_key;
};

static inline const char* merch_model_name(uint8_t m, bool is_ru) {
    if (is_ru) {
        switch (m) {
            case MERCH_MODEL_BOUTIQUE: return "Дизайнерский бренд (28% роялти)";
            case MERCH_MODEL_INHOUSE:  return "Своё производство (100% маржа)";
            default:                   return "Глобальный гигант (12% роялти)";
        }
    }
    switch (m) {
        case MERCH_MODEL_BOUTIQUE: return "Boutique Designer (28% Royalty)";
        case MERCH_MODEL_INHOUSE:  return "In-House Studio (100% Margin)";
        default:                   return "Global Giant (12% Royalty)";
    }
}

static inline const char* merch_price_name(uint8_t p, bool is_ru) {
    if (is_ru) {
        switch (p) {
            case MERCH_PRICE_FAN_FRIENDLY: return "Для фанатов (-15%)";
            case MERCH_PRICE_PREMIUM:      return "Премиум (+18%)";
            case MERCH_PRICE_GOUGING:      return "Завышенные (+35%)";
            default:                       return "Рыночные";
        }
    }
    switch (p) {
        case MERCH_PRICE_FAN_FRIENDLY: return "Fan-Friendly (-15%)";
        case MERCH_PRICE_PREMIUM:      return "Premium (+18%)";
        case MERCH_PRICE_GOUGING:      return "Price Gouging (+35%)";
        default:                       return "Fair Market";
    }
}

static inline void merch_init_default_pure(MerchStudioState& ms, int16_t cur_yr, int16_t club_rep) {
    memset(&ms, 0, sizeof(ms));
    ms.model             = MERCH_MODEL_GIANT;
    ms.contract_until_yr = static_cast<int16_t>(cur_yr + 2);
    ms.annual_fixed_gbp  = (club_rep >= 7500) ? 3500000 : ((club_rep >= 4500) ? 750000 : 120000);
    ms.price_tier        = MERCH_PRICE_FAIR;
    ms.season_batch_ordered = (club_rep >= 7500) ? 140000 : ((club_rep >= 4500) ? 35000 : 6000);

    // Classic balanced default kits (Home / Away / Third)
    ms.kits[0] = { KIT_PAT_STRIPES, KIT_COL_VNECK, 0x1D4E89u, 0xF2F5F9u, 0xE7C65Au };
    ms.kits[1] = { KIT_PAT_SASH,    KIT_COL_CREW,  0xECEFF4u, 0x162438u, 0xC83E4Du };
    ms.kits[2] = { KIT_PAT_SOLID,   KIT_COL_POLO,  0x1A222Du, 0x2E8B57u, 0xE7C65Au };
}

// L3 Negative Detector (Gate 2): NegInHouseWithoutMegastore=CAUGHT
static inline bool merch_detect_inhouse_without_megastore_pure(const ClubCampusState& campus, uint8_t requested_model) {
    return (requested_model == MERCH_MODEL_INHOUSE && !campus_has_building_pure(campus, CAMPUS_BLD_MUSEUM_MEGASTORE, 1u));
}

// Select kit contract model: In-House STRICTLY requires Museum & Megastore on Campus!
static inline bool merch_select_model_pure(MerchStudioState& ms, const ClubCampusState& campus,
                                           uint8_t new_model, int16_t cur_yr, int16_t club_rep,
                                           const char** out_err_ru = nullptr, const char** out_err_en = nullptr) {
    if (new_model > MERCH_MODEL_INHOUSE) return false;
    if (new_model == MERCH_MODEL_INHOUSE && !campus_has_building_pure(campus, CAMPUS_BLD_MUSEUM_MEGASTORE, 1u)) {
        if (out_err_ru) *out_err_ru = "Для своего производства (In-House) требуется Мегастор на кампусе!";
        if (out_err_en) *out_err_en = "In-House production requires Museum & Megastore built on Campus!";
        return false;
    }
    ms.model             = new_model;
    ms.contract_until_yr = static_cast<int16_t>(cur_yr + 2);
    double r = static_cast<double>(club_rep < 1000 ? 1000 : club_rep) / 5000.0;
    if (new_model == MERCH_MODEL_GIANT) {
        ms.annual_fixed_gbp = static_cast<int32_t>(420000.0 * r * r);
    } else if (new_model == MERCH_MODEL_BOUTIQUE) {
        ms.annual_fixed_gbp = static_cast<int32_t>(210000.0 * r * r);
    } else {
        ms.annual_fixed_gbp = 0; // Zero fixed fee — 100% retail margin minus print cost!
    }
    return true;
}

// Seasonal Inventory Risk Settlement (Overstock liquidated at -50% vs Trophy Sold-Out!)
struct MerchInventorySettlement {
    int32_t demand_units;
    int32_t units_sold;
    int32_t unsold_overstock;
    bool    sold_out;
    int32_t gross_retail_gbp;
    int32_t club_net_gbp;
    int32_t overstock_loss_gbp;
    int     fan_loyalty_delta;
};

static inline MerchInventorySettlement merch_settle_season_inventory_pure(
    MerchStudioState& ms, int16_t club_rep, bool won_trophy, bool relegation_or_poor_season,
    bool has_megastore) {
    MerchInventorySettlement res{};
    double r = static_cast<double>(club_rep < 1000 ? 1000 : club_rep) / 5000.0;
    double base_demand = 14000.0 * r * r;
    if (has_megastore) base_demand *= 1.22;
    if (ms.model == MERCH_MODEL_BOUTIQUE) base_demand *= 1.12;

    // Pricing elasticity & fan loyalty impact
    double unit_price_gbp = 22.0; // ~€62 scaled retail shirt price
    double vol_mult = 1.0;
    switch (ms.price_tier) {
        case MERCH_PRICE_FAN_FRIENDLY: unit_price_gbp = 18.7; vol_mult = 1.18; res.fan_loyalty_delta = +4; break;
        case MERCH_PRICE_PREMIUM:      unit_price_gbp = 26.0; vol_mult = 0.88; res.fan_loyalty_delta = -3; break;
        case MERCH_PRICE_GOUGING:      unit_price_gbp = 29.7; vol_mult = 0.70; res.fan_loyalty_delta = -10; break;
        default:                       unit_price_gbp = 22.0; vol_mult = 1.00; res.fan_loyalty_delta = 0; break;
    }
    if (won_trophy)                vol_mult *= 1.48;
    if (relegation_or_poor_season) vol_mult *= 0.52; // -48% demand shock!
    if (ms.active_drop != MERCH_DROP_NONE) vol_mult *= 1.12;

    res.demand_units = static_cast<int32_t>(base_demand * vol_mult);
    if (res.demand_units < 500) res.demand_units = 500;

    int32_t ordered = (ms.season_batch_ordered >= 500) ? ms.season_batch_ordered : res.demand_units;
    if (res.demand_units >= ordered) {
        res.units_sold       = ordered;
        res.unsold_overstock = 0;
        res.sold_out         = true;
    } else {
        res.units_sold       = res.demand_units;
        res.unsold_overstock = ordered - res.demand_units;
        res.sold_out         = false;
    }

    int64_t gross = static_cast<int64_t>(static_cast<double>(res.units_sold) * unit_price_gbp);
    res.gross_retail_gbp = static_cast<int32_t>(gross > 150000000LL ? 150000000LL : gross);

    int64_t net = 0;
    if (ms.model == MERCH_MODEL_GIANT) {
        // Big fixed fee + 12% royalty (minor overstock royalty deduction)
        net = ms.annual_fixed_gbp + (gross * 12LL) / 100LL;
    } else if (ms.model == MERCH_MODEL_BOUTIQUE) {
        net = ms.annual_fixed_gbp + (gross * 28LL) / 100LL;
    } else {
        // In-House: 100% retail margin minus £8/unit upfront print cost; unsold overstock cleared at -50% of cost!
        int64_t print_cost   = static_cast<int64_t>(ordered) * 8LL;
        int64_t clearance    = static_cast<int64_t>(static_cast<double>(res.unsold_overstock) * (unit_price_gbp * 0.25));
        res.overstock_loss_gbp = static_cast<int32_t>((static_cast<int64_t>(res.unsold_overstock) * 8LL) / 2LL);
        net = (gross + clearance) - print_cost;
    }
    // Overstock clearance penalty (-50% margin drag on unsold batch) even for Boutique/Giant if severely over-ordered!
    if (ms.model != MERCH_MODEL_INHOUSE && res.unsold_overstock > ordered / 4) {
        int64_t pen = static_cast<int64_t>(res.unsold_overstock) * 2LL;
        res.overstock_loss_gbp = static_cast<int32_t>(pen);
        net -= pen;
    }

    res.club_net_gbp       = static_cast<int32_t>(net < -20000000LL ? -20000000LL : (net > 60000000LL ? 60000000LL : net));
    ms.season_units_sold   = res.units_sold;
    ms.season_overstock    = res.unsold_overstock;
    ms.season_sold_out     = res.sold_out;
    ms.last_season_net_gbp = res.club_net_gbp;
    return res;
}

// Launch Limited Drop (Retro / Champions Capsule / Derby Pack)
static inline int32_t merch_launch_drop_pure(MerchStudioState& ms, uint8_t drop_kind, int16_t club_rep,
                                             bool won_trophy_recently) {
    if (drop_kind == MERCH_DROP_CHAMPIONS && !won_trophy_recently) return 0;
    ms.active_drop = drop_kind;
    double r = static_cast<double>(club_rep < 1000 ? 1000 : club_rep) / 5000.0;
    int32_t base = (drop_kind == MERCH_DROP_CHAMPIONS) ? 240000 : ((drop_kind == MERCH_DROP_RETRO) ? 110000 : 85000);
    int32_t rev  = static_cast<int32_t>(static_cast<double>(base) * r * r);
    if (rev < 15000) rev = 15000;
    if (rev > 4500000) rev = 4500000;
    ms.drop_revenue_gbp = rev;
    return rev;
}

// Live Squad Top-5 Shirt Sellers Ranking (real squad players!)
struct MerchSquadPlayerInput {
    int32_t person_uid;
    char    name[56];
    uint8_t role_group; // 0=GK,1=D,2=DM,3=M,4=AM,5=ST
    int16_t ca;
    int16_t rep_world;
};

static inline int merch_rank_top5_sellers_pure(const MerchSquadPlayerInput* squad, int squad_cnt,
                                               int32_t total_shirts, MerchTopSeller out[MERCH_TOP_SELLERS]) {
    memset(out, 0, sizeof(MerchTopSeller) * MERCH_TOP_SELLERS);
    if (!squad || squad_cnt <= 0) return 0;
    static const char* kPosTag[6] = { "GK", "DEF", "DM", "MID", "AM", "ST" };
    int scores[MERCH_TOP_SELLERS] = {};
    int out_n = 0;

    for (int i = 0; i < squad_cnt; ++i) {
        const auto& p = squad[i];
        if (!p.name[0]) continue;
        // Attacking stars (ST/AM) naturally sell more shirts than GKs/CBs!
        int role_w = (p.role_group == 5u) ? 135 : (p.role_group == 4u ? 128 : (p.role_group == 3u ? 112 : (p.role_group == 0u ? 82 : 95)));
        int base_s = (p.rep_world > 0 ? p.rep_world / 25 : p.ca * 2) + p.ca * 3;
        int sc     = (base_s * role_w) / 100;

        int ins = -1;
        if (out_n < MERCH_TOP_SELLERS) {
            ins = out_n++;
        } else {
            int worst = 0;
            for (int k = 1; k < out_n; ++k) if (scores[k] < scores[worst]) worst = k;
            if (sc > scores[worst]) ins = worst;
        }
        if (ins >= 0) {
            scores[ins] = sc;
            out[ins].person_uid = p.person_uid;
            snprintf(out[ins].name, sizeof(out[ins].name), "%s", p.name);
            snprintf(out[ins].pos_tag, sizeof(out[ins].pos_tag), "%s", kPosTag[p.role_group < 6u ? p.role_group : 3u]);
            out[ins].ca_or_rep = (p.rep_world > 0) ? p.rep_world : p.ca;
        }
    }
    for (int i = 0; i < out_n; ++i) {
        for (int j = i + 1; j < out_n; ++j) {
            if (scores[j] > scores[i]) {
                int ts = scores[i]; scores[i] = scores[j]; scores[j] = ts;
                MerchTopSeller tt = out[i]; out[i] = out[j]; out[j] = tt;
            }
        }
    }
    int sum_sc = 0;
    for (int i = 0; i < out_n; ++i) sum_sc += (scores[i] > 0 ? scores[i] : 1);
    int32_t pool = (total_shirts >= 1000) ? ((total_shirts * 55) / 100) : 1500;
    for (int i = 0; i < out_n; ++i) {
        out[i].est_shirts_sold = static_cast<int32_t>((static_cast<int64_t>(pool) * scores[i]) / (sum_sc > 0 ? sum_sc : 1));
    }
    return out_n;
}

// -----------------------------------------------------------------------------
// Hard Monthly P&L + 3-Year Rolling PSR / FFP Engine (Single Truth: CLUB_FINANCE+0x04)
// -----------------------------------------------------------------------------
static inline int32_t merch_step_monthly_pnl_and_psr_pure(
    ClubPnlPsrState& pnl,
    const CampusMonthlyFinancials& camp_m,
    MerchStudioState& merch,
    OwnerClubEquityState& eq,
    int16_t cur_year, int month, int16_t club_rep,
    bool won_trophy, bool relegation_or_no_euro_shock, bool has_megastore,
    int32_t* io_club_balance_gbp,
    int32_t* io_club_rem_tb_gbp = nullptr,
    int*     io_fan_conf_0_100  = nullptr,
    int16_t* io_native_fan_conf_10k = nullptr) {
    // Roll PSR 3-season window on season rollover (June)
    if (pnl.psr_cur_season_yr == 0) pnl.psr_cur_season_yr = cur_year;
    if (cur_year > pnl.psr_cur_season_yr && month >= 6) {
        pnl.psr_season_net_gbp[2] = pnl.psr_season_net_gbp[1];
        pnl.psr_season_net_gbp[1] = pnl.psr_season_net_gbp[0];
        pnl.psr_season_net_gbp[0] = 0;
        pnl.psr_cur_season_yr     = cur_year;
    }

    // 1. Merch monthly net cashflow (annual contract / 12 + seasonal retail / 12 + drop)
    MerchInventorySettlement inv = merch_settle_season_inventory_pure(
        merch, club_rep, won_trophy, relegation_or_no_euro_shock, has_megastore);
    int64_t merch_m_net = static_cast<int64_t>(inv.club_net_gbp) / 12LL + merch.drop_revenue_gbp;
    merch.drop_revenue_gbp = 0; // Consumed once!
    if (io_fan_conf_0_100 && inv.fan_loyalty_delta != 0) {
        int nf = *io_fan_conf_0_100 + (inv.fan_loyalty_delta / 3);
        *io_fan_conf_0_100 = (nf < 0) ? 0 : (nf > 100 ? 100 : nf);
    }
    // Direct native CLUB_MANAGER_CONFIDENCE +0x3C impact on price gouging / fan-friendly pricing!
    if (io_native_fan_conf_10k && inv.fan_loyalty_delta != 0) {
        int delta10k = (merch.price_tier == MERCH_PRICE_GOUGING) ? -600
                     : ((merch.price_tier == MERCH_PRICE_PREMIUM) ? -200
                     : ((merch.price_tier == MERCH_PRICE_FAN_FRIENDLY) ? +180 : 0));
        int nv = static_cast<int>(*io_native_fan_conf_10k) + delta10k;
        if (nv < 0) nv = 0;
        if (nv > 10000) nv = 10000;
        *io_native_fan_conf_10k = static_cast<int16_t>(nv);
    }

    // 2. LBO Acquisition Debt Service (6.5%/yr interest + 10-year principal amortization!)
    int64_t debt_svc = 0;
    if (eq.club_lbo_debt_gbp > 0) {
        int64_t interest  = (eq.club_lbo_debt_gbp * 65LL) / 12000LL; // 6.5% / 12
        int64_t principal = eq.club_lbo_debt_gbp / 120LL;
        if (principal < 5000LL && eq.club_lbo_debt_gbp > 0) principal = eq.club_lbo_debt_gbp;
        if (principal > eq.club_lbo_debt_gbp) principal = eq.club_lbo_debt_gbp;
        eq.club_lbo_debt_gbp -= principal;
        debt_svc = interest + principal;
    }

    // 3. EBITDA, Corporate Profit Tax (22% on positive profit only!), and Strictly Clamped net_delta
    int64_t total_rev  = camp_m.revenue_gbp + merch_m_net;
    int64_t total_cost = camp_m.opex_gbp + camp_m.maintenance_gbp + debt_svc;
    int64_t ebitda     = total_rev - total_cost;
    int64_t tax        = (ebitda > 0) ? ((ebitda * 22LL) / 100LL) : 0LL;
    int64_t raw_net    = ebitda - tax;

    if (raw_net > PNL_MAX_MONTHLY_GAIN_GBP) raw_net = PNL_MAX_MONTHLY_GAIN_GBP;
    if (raw_net < PNL_MAX_MONTHLY_LOSS_GBP) raw_net = PNL_MAX_MONTHLY_LOSS_GBP;
    int32_t net_delta = static_cast<int32_t>(raw_net);

    pnl.last_month_campus_rev_gbp = camp_m.revenue_gbp;
    pnl.last_month_merch_rev_gbp  = merch_m_net;
    pnl.last_month_opex_gbp       = camp_m.opex_gbp + camp_m.maintenance_gbp;
    pnl.last_month_debt_svc_gbp   = debt_svc;
    pnl.last_month_tax_gbp        = tax;
    pnl.last_month_net_delta_gbp  = net_delta;
    pnl.psr_season_net_gbp[0]    += net_delta;

    // 4. Apply ONLY net_delta to native ACTUAL_CLUB_FINANCE+0x04 (strict saturating i32 guard!)
    if (io_club_balance_gbp) {
        int64_t nb = static_cast<int64_t>(*io_club_balance_gbp) + net_delta;
        if (nb < -1500000000LL) nb = -1500000000LL;
        if (nb >  1800000000LL) nb =  1800000000LL;
        *io_club_balance_gbp = static_cast<int32_t>(nb);
    }

    // 5. Evaluate 3-Year Rolling PSR / FFP Compliance
    int64_t rolling_3yr = pnl.psr_season_net_gbp[0] + pnl.psr_season_net_gbp[1] + pnl.psr_season_net_gbp[2];
    int64_t max_loss    = (club_rep >= 6500) ? PSR_3YR_MAX_LOSS_ELITE_GBP : PSR_3YR_MAX_LOSS_SMALL_GBP;
    pnl.psr_transfer_embargo = false;
    pnl.psr_fine_applied_gbp = 0;

    if (rolling_3yr < -max_loss) {
        pnl.psr_status           = 2u; // Breach -> PSR Sanction (fine + transfer restriction!)
        pnl.psr_transfer_embargo = true;
        int64_t fine = (-rolling_3yr - max_loss) / 4LL;
        if (fine < 50000LL) fine = 50000LL;
        if (fine > 5000000LL) fine = 5000000LL;
        pnl.psr_fine_applied_gbp = static_cast<int32_t>(fine);
        if (io_club_balance_gbp) {
            int64_t nb = static_cast<int64_t>(*io_club_balance_gbp) - pnl.psr_fine_applied_gbp;
            if (nb < -1500000000LL) nb = -1500000000LL;
            *io_club_balance_gbp = static_cast<int32_t>(nb);
        }
        if (io_club_rem_tb_gbp && *io_club_rem_tb_gbp > 0) {
            *io_club_rem_tb_gbp = (*io_club_rem_tb_gbp * 65) / 100; // 35% PSR transfer budget restriction
        }
    } else if (rolling_3yr < -(max_loss * 70LL) / 100LL) {
        pnl.psr_status = 1u; // PSR Warning
    } else {
        pnl.psr_status = 0u; // Compliant
    }
    return net_delta;
}
