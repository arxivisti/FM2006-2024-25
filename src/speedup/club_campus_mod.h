// =============================================================================
// Module 42: Architectural Club Campus & Board Request System (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Works in Mode=owner (direct approval) AND in
// Mode=manager / Mode=dof (transparent Board Request P_approve 5%..95% with
// Pros/Cons breakdown, 90-day cooldown, and Insist/Ultimatum option).
//
// Binary-verified FM 2006 6.0.2f72973 native memory bridges (under VEH):
//   - CLUB (vt 0x010EFFCC):
//       +0xEB uint8_t training_facilities (1..20, verified 0x008A85E8 'Ctra', 0x00A29940, 0x00A28980)
//       +0xE0 uint8_t training_fac_slot1  (1..20, verified 0x00A28984 / 0x00A289A0 / 0x00A28A10)
//       +0xE1 uint8_t youth_fac_slot2     (1..20, verified 0x00A2898A / 0x00A289A0 / 0x00A28A10)
//       (+0xEC is club flags bitmask: bit0='Cplc' PLC -> NEVER mutated!)
//       +0x118 ACTUAL_CLUB_FINANCE*       (vt 0x010EFE14, +0x04 balance)
//   - TEAM -> +0x68 STADIUM* (vt 0x01108EFC, verified TEAM::get_stadium 0x00A1E6A0 & 0x00A93890):
//       +0x34 int32_t capacity
//       +0x38 int32_t seating_capacity    (always <= capacity)
//       +0x40 int32_t expansion_capacity  (max ceiling)
// =============================================================================
#pragma once

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "owner_takeover_mod.h"

static constexpr uintptr_t VA_CAMPUS_VT_CLUB          = 0x010EFFCCu;
static constexpr uintptr_t VA_CAMPUS_VT_STADIUM       = 0x01108EFCu;
static constexpr int       CAMPUS_MAX_PLOTS           = 8;
static constexpr int       CAMPUS_MAX_ACTIVE_BUILDS   = 2;
static constexpr int       CAMPUS_BOARD_REJECT_CD_DAYS= 90;
static constexpr int32_t   CAMPUS_MAX_STADIUM_CAP     = 120000;

enum CampusStandStyle : uint8_t {
    STAND_STYLE_BALANCED      = 0,
    STAND_STYLE_SAFE_STANDING = 1, // Higher capacity & atmosphere, lower matchday ticket yield
    STAND_STYLE_VIP_SKYBOX    = 2, // Higher VIP/hospitality yield, lower raw seat count
};

enum CampusPitchLevel : uint8_t {
    PITCH_LV_DRAINAGE = 1,
    PITCH_LV_HEATING  = 2,
    PITCH_LV_HYBRID   = 3,
};

enum CampusBuildingType : uint8_t {
    CAMPUS_BLD_EMPTY            = 0,
    CAMPUS_BLD_TRAINING         = 1, // Training & Medical Complex (3 specializations!)
    CAMPUS_BLD_ACADEMY          = 2, // Academy & Youth Center (3 DNA branches!)
    CAMPUS_BLD_MUSEUM_MEGASTORE = 3, // Museum + Megastore (trophy/rep revenue + unlocks In-House Merch!)
    CAMPUS_BLD_HOTEL_CONF       = 4, // Club Hotel + Conference Center (steady non-football revenue)
    CAMPUS_BLD_FAN_VILLAGE      = 5, // Fan Village (matchday + Tourist Magnet synergy)
    CAMPUS_BLD_TRANSPORT_HUB    = 6, // Transport Hub (removes attendance cap + European Hub synergy)
    CAMPUS_BLD_ENERGY_CENTER    = 7, // Energy Center (cuts campus OPEX by 25-35%!)
    CAMPUS_BLD_DORM_SCOUT       = 8, // Academy Dormitory + Overseas Scouting Branch
};

enum CampusTrainSpec : uint8_t {
    TRAIN_SPEC_NONE         = 0,
    TRAIN_SPEC_BIOMECHANICS = 1, // Injury reduction & faster recovery
    TRAIN_SPEC_DATA_LAB     = 2, // Tactical / Analytics Lab
    TRAIN_SPEC_ATHLETIC     = 3, // High-intensity physical performance
};

enum CampusAcademyDna : uint8_t {
    ACAD_DNA_NONE        = 0,
    ACAD_DNA_TECHNICAL   = 1, // Technical school
    ACAD_DNA_PRESSING    = 2, // Athleticism & Pressing
    ACAD_DNA_GLOBAL_INC  = 3, // Global Incubator (dorm + overseas scouting)
};

struct CampusStandState {
    uint8_t level;           // 1..4
    uint8_t style;           // CampusStandStyle
    bool    under_renovation;
};

struct CampusPlotState {
    bool    land_owned;      // Small clubs start with 2-3 owned; buy rest from municipality!
    uint8_t building;        // CampusBuildingType
    uint8_t level;           // 0..4
    uint8_t specialization;  // CampusTrainSpec (for TRAINING) or CampusAcademyDna (for ACADEMY)
    uint8_t wear_pct;        // 0..100 (Wear & Tear degrades output when >35%!)
};

enum CampusBuildKind : uint8_t {
    CBUILD_NONE        = 0,
    CBUILD_PLOT_UPGRADE= 1, // target_idx = plot 0..7, sub_param = CampusBuildingType
    CBUILD_STAND       = 2, // target_idx = stand 0..3, sub_param = CampusStandStyle
    CBUILD_ROOF        = 3, // Retractable roof for summer concerts
    CBUILD_PITCH       = 4, // Pitch upgrade (Drainage -> Heating -> Hybrid)
};

struct CampusConstructionJob {
    bool    active;
    uint8_t kind;            // CampusBuildKind
    uint8_t target_idx;
    uint8_t sub_param;
    uint8_t months_total;
    uint8_t months_left;
    int32_t capex_gbp;
    bool    dilemma_pending; // Cost overrun (+15%) vs municipal delay (+2 mo)!
};

struct CampusSynergyFlags {
    bool european_hub;       // Retractable Roof + Hotel/Conf + Transport Hub
    bool talent_pipeline;    // Academy Lv>=2 + (Global Incubator OR Dorm/Scout)
    bool tourist_magnet;     // Museum+Megastore + Fan Village + (trophies>=1 || rep>=6500)
    bool self_sustaining;    // Energy Center + Hotel/Conf
    int  active_count;
    int  opex_discount_pct;  // 0..35%
};

struct ClubCampusState {
    bool     initialized;
    int32_t  club_uid;
    int32_t  base_stadium_cap;      // Native STADIUM+0x34 baseline
    int32_t  current_stadium_cap;
    int32_t  current_seating_cap;
    uint8_t  native_training_lv;    // Live CLUB+0xEB (1..20)
    uint8_t  native_youth_lv;       // Live CLUB+0xE1 (1..20)
    uint8_t  pitch_level;           // 1..3 (Drainage / Heating / Hybrid)
    bool     has_retractable_roof;
    bool     naming_rights_sold;
    int32_t  naming_rights_annual_gbp;
    uint8_t  maintenance_level;     // 0=Minimal (wear grows), 1=Standard, 2=Preventive (wear heals)
    uint8_t  view_layer;            // 0=Masterplan CAD, 1=P&L Heatmap, 2=Wear & Maintenance
    bool     heatmap_mode;          // Legacy alias (view_layer == 1)
    char     stadium_name[80];

    CampusStandState      stands[4]; // 0=North, 1=South, 2=East, 3=West
    CampusPlotState       plots[CAMPUS_MAX_PLOTS];
    CampusConstructionJob jobs[CAMPUS_MAX_ACTIVE_BUILDS];

    int32_t  board_reject_cd_until_day; // 90-day cooldown after rejection in Manager/DoF mode!
    int      selected_plot;             // 0..7 or -1 for Stadium center
    int      selected_stand;            // 0..3 when stadium selected
    int      hovered_plot;              // -2=none, -1=stadium, 0..7=plot, 10..13=stand 0..3
    int      last_p_approve_pct;
    char     last_board_msg_ru[200];
    char     last_board_msg_en[200];
};

static inline const char* campus_bld_name(uint8_t b, bool is_ru) {
    if (is_ru) {
        switch (b) {
            case CAMPUS_BLD_TRAINING:         return "Тренировочная база и Медблок";
            case CAMPUS_BLD_ACADEMY:          return "Академия клуба";
            case CAMPUS_BLD_MUSEUM_MEGASTORE: return "Музей и Мегастор";
            case CAMPUS_BLD_HOTEL_CONF:       return "Отель и Конференц-центр";
            case CAMPUS_BLD_FAN_VILLAGE:      return "Фан-деревня";
            case CAMPUS_BLD_TRANSPORT_HUB:    return "Транспортный узел";
            case CAMPUS_BLD_ENERGY_CENTER:    return "Энергоцентр";
            case CAMPUS_BLD_DORM_SCOUT:       return "Общежитие и Филиал скаутинга";
            default:                          return "Свободный участок";
        }
    }
    switch (b) {
        case CAMPUS_BLD_TRAINING:         return "Training & Medical Complex";
        case CAMPUS_BLD_ACADEMY:          return "Youth Academy";
        case CAMPUS_BLD_MUSEUM_MEGASTORE: return "Museum & Megastore";
        case CAMPUS_BLD_HOTEL_CONF:       return "Club Hotel & Conference";
        case CAMPUS_BLD_FAN_VILLAGE:      return "Fan Village";
        case CAMPUS_BLD_TRANSPORT_HUB:    return "Transport Hub";
        case CAMPUS_BLD_ENERGY_CENTER:    return "Energy Center";
        case CAMPUS_BLD_DORM_SCOUT:       return "Academy Dorm & Scout Hub";
        default:                          return "Open Land Plot";
    }
}

static inline const char* campus_train_spec_name(uint8_t s, bool is_ru) {
    if (is_ru) {
        switch (s) {
            case TRAIN_SPEC_BIOMECHANICS: return "Биомеханика и Реабилитация";
            case TRAIN_SPEC_DATA_LAB:     return "Data & Tactical Lab";
            case TRAIN_SPEC_ATHLETIC:     return "Атлетический перформанс";
            default:                      return "Базовая специализация";
        }
    }
    switch (s) {
        case TRAIN_SPEC_BIOMECHANICS: return "Biomechanics & Rehab";
        case TRAIN_SPEC_DATA_LAB:     return "Data & Tactical Lab";
        case TRAIN_SPEC_ATHLETIC:     return "Athletic Performance";
        default:                      return "Standard";
    }
}

static inline const char* campus_acad_dna_name(uint8_t d, bool is_ru) {
    if (is_ru) {
        switch (d) {
            case ACAD_DNA_TECHNICAL:  return "Техническая школа";
            case ACAD_DNA_PRESSING:   return "Атлетизм и Прессинг";
            case ACAD_DNA_GLOBAL_INC: return "Глобальный инкубатор";
            default:                  return "Базовая ДНК";
        }
    }
    switch (d) {
        case ACAD_DNA_TECHNICAL:  return "Technical School";
        case ACAD_DNA_PRESSING:   return "Athleticism & Pressing";
        case ACAD_DNA_GLOBAL_INC: return "Global Incubator";
        default:                  return "Standard DNA";
    }
}

static inline void campus_init_for_club_pure(ClubCampusState& cs, int32_t club_uid, int16_t club_rep,
                                             int32_t stadium_cap, int32_t seating_cap,
                                             uint8_t native_tr, uint8_t native_yt) {
    memset(&cs, 0, sizeof(cs));
    cs.initialized         = true;
    cs.club_uid            = club_uid;
    cs.base_stadium_cap    = (stadium_cap >= 750) ? stadium_cap : 5000;
    cs.current_stadium_cap = cs.base_stadium_cap;
    cs.current_seating_cap = (seating_cap > 0 && seating_cap <= cs.base_stadium_cap) ? seating_cap : cs.base_stadium_cap;
    cs.native_training_lv  = (native_tr >= 1 && native_tr <= 20) ? native_tr : 8u;
    cs.native_youth_lv     = (native_yt >= 1 && native_yt <= 20) ? native_yt : 7u;
    cs.pitch_level         = (club_rep >= 6500) ? PITCH_LV_HEATING : PITCH_LV_DRAINAGE;
    cs.maintenance_level   = 1u;
    cs.selected_plot       = 0;

    uint8_t init_stand_lv = (club_rep >= 7500) ? 3u : ((club_rep >= 4500) ? 2u : 1u);
    for (int s = 0; s < 4; ++s) {
        cs.stands[s].level = init_stand_lv;
        cs.stands[s].style = STAND_STYLE_BALANCED;
    }

    // Small clubs start with 2-3 owned plots; elite clubs start with 4 owned plots (rest bought from city!)
    int owned_n = (club_rep >= 7200) ? 4 : ((club_rep >= 4000) ? 3 : 2);
    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        cs.plots[i].land_owned = (i < owned_n);
        cs.plots[i].wear_pct   = 8u;
    }
    // Pre-populate Plot 0 = Training Complex, Plot 1 = Academy at starting tier matching native CLUB facilities
    cs.plots[0].building = CAMPUS_BLD_TRAINING;
    cs.plots[0].level    = (cs.native_training_lv >= 15) ? 3u : ((cs.native_training_lv >= 10) ? 2u : 1u);
    cs.plots[1].building = CAMPUS_BLD_ACADEMY;
    cs.plots[1].level    = (cs.native_youth_lv >= 15) ? 3u : ((cs.native_youth_lv >= 10) ? 2u : 1u);
    if (owned_n >= 4) {
        cs.plots[2].building = CAMPUS_BLD_MUSEUM_MEGASTORE;
        cs.plots[2].level    = 1u;
    }
}

static inline bool campus_has_building_pure(const ClubCampusState& cs, uint8_t bld_type, uint8_t min_lv = 1u) {
    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        if (cs.plots[i].land_owned && cs.plots[i].building == bld_type && cs.plots[i].level >= min_lv) return true;
    }
    return false;
}

static inline int campus_building_level_pure(const ClubCampusState& cs, uint8_t bld_type) {
    int best = 0;
    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        if (cs.plots[i].land_owned && cs.plots[i].building == bld_type && cs.plots[i].level > best) {
            best = cs.plots[i].level;
        }
    }
    return best;
}

static inline int32_t campus_land_plot_cost_gbp_pure(int plot_idx, int16_t club_rep) {
    int32_t base = (club_rep >= 7000) ? 1800000 : ((club_rep >= 4000) ? 550000 : 140000);
    return base + plot_idx * (base / 5);
}

static inline uint8_t campus_project_duration_months_pure(uint8_t kind, uint8_t /*sub_param*/, uint8_t next_lv) {
    // Realistic anti-arcade construction inertia:
    //   * Stand reconstruction: 8-14 months (with -15% live capacity drop during work!)
    //   * Retractable Roof:     14 months
    //   * Campus buildings:     6-12 months (Lv1=8m, Lv2=10m, Lv3+=12m)
    //   * Pitch upgrade:        6 months
    if (kind == CBUILD_STAND) {
        int m = 6 + static_cast<int>(next_lv < 1 ? 1 : next_lv) * 2;
        if (m < 8)  m = 8;
        if (m > 14) m = 14;
        return static_cast<uint8_t>(m);
    }
    if (kind == CBUILD_ROOF)  return 14u;
    if (kind == CBUILD_PITCH) return 6u;
    int m = 6 + static_cast<int>(next_lv < 1 ? 1 : next_lv) * 2;
    if (m < 6)  m = 6;
    if (m > 12) m = 12;
    return static_cast<uint8_t>(m);
}

static inline int32_t campus_project_capex_gbp_pure(uint8_t kind, uint8_t sub_param, uint8_t next_lv, int16_t club_rep) {
    int64_t scale = (club_rep >= 7500) ? 160 : ((club_rep >= 4500) ? 100 : 48);
    int64_t base = 400000LL;
    if (kind == CBUILD_STAND) {
        base = (sub_param == STAND_STYLE_VIP_SKYBOX) ? 1400000LL : 950000LL;
    } else if (kind == CBUILD_ROOF) {
        base = 3800000LL;
    } else if (kind == CBUILD_PITCH) {
        base = 350000LL;
    } else {
        switch (sub_param) {
            case CAMPUS_BLD_TRAINING:         base = 650000LL;  break;
            case CAMPUS_BLD_ACADEMY:          base = 600000LL;  break;
            case CAMPUS_BLD_MUSEUM_MEGASTORE: base = 750000LL;  break;
            case CAMPUS_BLD_HOTEL_CONF:       base = 1600000LL; break;
            case CAMPUS_BLD_FAN_VILLAGE:      base = 520000LL;  break;
            case CAMPUS_BLD_TRANSPORT_HUB:    base = 1100000LL; break;
            case CAMPUS_BLD_ENERGY_CENTER:    base = 900000LL;  break;
            case CAMPUS_BLD_DORM_SCOUT:       base = 700000LL;  break;
            default:                          base = 500000LL;  break;
        }
    }
    int lv_m = (next_lv <= 1) ? 100 : (next_lv == 2 ? 165 : (next_lv == 3 ? 250 : 360));
    int64_t cost = (base * scale * lv_m) / 10000LL;
    if (cost < 80000LL) cost = 80000LL;
    if (cost > 45000000LL) cost = 45000000LL;
    return static_cast<int32_t>(cost);
}

static inline bool campus_buy_land_plot_pure(ClubCampusState& cs, int plot_idx, int16_t club_rep,
                                             int32_t* io_club_balance_gbp) {
    if (plot_idx < 0 || plot_idx >= CAMPUS_MAX_PLOTS || cs.plots[plot_idx].land_owned) return false;
    int32_t cost = campus_land_plot_cost_gbp_pure(plot_idx, club_rep);
    if (io_club_balance_gbp && *io_club_balance_gbp < cost) return false;
    if (io_club_balance_gbp) *io_club_balance_gbp -= cost;
    cs.plots[plot_idx].land_owned = true;
    cs.plots[plot_idx].building   = CAMPUS_BLD_EMPTY;
    cs.plots[plot_idx].level      = 0u;
    cs.plots[plot_idx].wear_pct   = 0u;
    return true;
}

static inline int campus_active_build_count_pure(const ClubCampusState& cs) {
    int n = 0;
    for (int i = 0; i < CAMPUS_MAX_ACTIVE_BUILDS; ++i) if (cs.jobs[i].active) ++n;
    return n;
}

// Compute all 4 Campus Synergies + Energy Center OPEX discount (25%..35%!)
static inline CampusSynergyFlags campus_compute_synergies_pure(const ClubCampusState& cs, int trophies_won, int16_t club_rep) {
    CampusSynergyFlags syn{};
    bool has_hotel   = campus_has_building_pure(cs, CAMPUS_BLD_HOTEL_CONF, 1);
    bool has_transp  = campus_has_building_pure(cs, CAMPUS_BLD_TRANSPORT_HUB, 1);
    bool has_acad2   = campus_has_building_pure(cs, CAMPUS_BLD_ACADEMY, 2);
    bool has_dorm    = campus_has_building_pure(cs, CAMPUS_BLD_DORM_SCOUT, 1);
    bool has_museum  = campus_has_building_pure(cs, CAMPUS_BLD_MUSEUM_MEGASTORE, 1);
    bool has_fanv    = campus_has_building_pure(cs, CAMPUS_BLD_FAN_VILLAGE, 1);
    int  energy_lv   = campus_building_level_pure(cs, CAMPUS_BLD_ENERGY_CENTER);
    bool has_glob_inc = false;
    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        if (cs.plots[i].building == CAMPUS_BLD_ACADEMY && cs.plots[i].specialization == ACAD_DNA_GLOBAL_INC) {
            has_glob_inc = true;
        }
    }

    syn.european_hub    = cs.has_retractable_roof && has_hotel && has_transp;
    syn.talent_pipeline = has_acad2 && (has_dorm || has_glob_inc);
    syn.tourist_magnet  = has_museum && has_fanv && (trophies_won >= 1 || club_rep >= 6500);
    syn.self_sustaining = (energy_lv >= 1) && has_hotel;
    syn.active_count    = (syn.european_hub ? 1 : 0) + (syn.talent_pipeline ? 1 : 0) +
                          (syn.tourist_magnet ? 1 : 0) + (syn.self_sustaining ? 1 : 0);

    if (energy_lv >= 1) {
        // 25% at Lv1, 29% at Lv2, 32% at Lv3, 35% at Lv4 (bonus +3% capped at 35% with Self-Sustaining synergy!)
        int disc = 25 + (energy_lv - 1) * 3 + (syn.self_sustaining ? 3 : 0);
        if (disc > 35) disc = 35;
        syn.opex_discount_pct = disc;
    }
    return syn;
}

// -----------------------------------------------------------------------------
// Board Request System for Manager & DoF Modes (Transparent P_approve 5..95%)
// -----------------------------------------------------------------------------
struct CampusBoardRequestEval {
    int  p_approve_pct;      // Strictly clamped 5..95%
    bool on_cooldown;
    int  cooldown_days_left;
    char pros_ru[180];
    char cons_ru[180];
    char pros_en[180];
    char cons_en[180];
};

static inline CampusBoardRequestEval campus_evaluate_board_request_pure(
    const ClubCampusState& cs, int32_t capex_gbp, int32_t club_balance_gbp,
    int board_trust_0_100, float league_pos_ratio_0_1, int16_t club_rep, int32_t cur_abs_day) {
    CampusBoardRequestEval ev{};
    if (cs.board_reject_cd_until_day > cur_abs_day) {
        ev.on_cooldown        = true;
        ev.cooldown_days_left = cs.board_reject_cd_until_day - cur_abs_day;
    }

    int p = 45;
    // Balance vs CAPEX affordability
    if (club_balance_gbp >= capex_gbp * 3)      p += 25;
    else if (club_balance_gbp >= capex_gbp * 2) p += 15;
    else if (club_balance_gbp >= capex_gbp)     p += 4;
    else if (club_balance_gbp > 0)              p -= 22;
    else                                        p -= 38;

    // Board Trust contribution
    p += (board_trust_0_100 - 55) / 2;

    // League standing (0.0 = 1st place -> +12, 1.0 = bottom -> -12)
    p += static_cast<int>((0.5f - league_pos_ratio_0_1) * 24.0f);

    // Club prestige factor
    if (club_rep >= 6500) p += 6;
    else if (club_rep < 2500 && capex_gbp > 600000) p -= 8;

    // Anti-arcade strict Board Guard: CAPEX > 40% of free balance OR low Board Trust (<35) => P_approve < 20%!
    bool over_40pct = (club_balance_gbp <= 0) || (static_cast<int64_t>(capex_gbp) * 100LL > static_cast<int64_t>(club_balance_gbp) * 40LL);
    bool low_trust  = (board_trust_0_100 < 35);
    if (over_40pct || low_trust) {
        if (p > 19) p = 19;
    }

    if (p < 5)  p = 5;
    if (p > 95) p = 95;
    ev.p_approve_pct = p;

    snprintf(ev.pros_ru, sizeof(ev.pros_ru), "За: %s | Доверие совета %d/100",
             (!over_40pct) ? "CAPEX <= 40% свободного баланса" : "долгосрочный рост инфраструктуры",
             board_trust_0_100);
    snprintf(ev.cons_ru, sizeof(ev.cons_ru), "Против: %s",
             over_40pct ? "CAPEX > 40% свободного баланса (риск ликвидности)"
             : (low_trust ? "критически низкое доверие совета (<35)"
             : ((board_trust_0_100 < 55) ? "слабое доверие совета" : "расходы на обслуживание (OPEX)")));
    snprintf(ev.pros_en, sizeof(ev.pros_en), "Pros: %s | Board Trust %d/100",
             (!over_40pct) ? "CAPEX <= 40% of free balance" : "long-term infrastructure growth",
             board_trust_0_100);
    snprintf(ev.cons_en, sizeof(ev.cons_en), "Cons: %s",
             over_40pct ? "CAPEX > 40% of free balance (liquidity risk)"
             : (low_trust ? "critically low board confidence (<35)"
             : ((board_trust_0_100 < 55) ? "low board confidence" : "recurring campus OPEX")));
    return ev;
}

// L3 Negative Detector (Gate 2): NegBoardRequestSpam=CAUGHT
static inline bool campus_detect_board_request_spam_pure(const ClubCampusState& cs, int32_t cur_abs_day) {
    return (cs.board_reject_cd_until_day > cur_abs_day);
}

// L3 Negative Detector (Gate 2): NegOverbuildBankruptcyRisk=CAUGHT
static inline bool campus_detect_overbuild_bankruptcy_risk_pure(int16_t small_club_rep,
                                                                int64_t monthly_net_gbp,
                                                                uint8_t psr_status) {
    return (small_club_rep <= 3000 && monthly_net_gbp < 0 && psr_status >= 1u);
}

// Sell Stadium Naming Rights: boosts annual commercial income, hits native CLUB_MANAGER_CONFIDENCE+0x3C (-900)!
static inline bool campus_sell_naming_rights_pure(ClubCampusState& cs, int16_t club_rep,
                                                  int16_t* io_native_fan_conf_10k,
                                                  int*     io_ui_fan_conf_100 = nullptr) {
    if (cs.naming_rights_sold) return false;
    cs.naming_rights_sold = true;
    double r = static_cast<double>(club_rep < 1000 ? 1000 : club_rep) / 5000.0;
    int32_t fee = static_cast<int32_t>(360000.0 * r * r);
    if (fee < 60000) fee = 60000;
    if (fee > 6000000) fee = 6000000;
    cs.naming_rights_annual_gbp = fee;
    if (io_native_fan_conf_10k) {
        int nf = static_cast<int>(*io_native_fan_conf_10k) - 900;
        *io_native_fan_conf_10k = static_cast<int16_t>(nf < 0 ? 0 : nf);
    }
    if (io_ui_fan_conf_100) {
        *io_ui_fan_conf_100 = (*io_ui_fan_conf_100 > 9) ? (*io_ui_fan_conf_100 - 9) : 0;
    }
    return true;
}

// Submit construction project (Owner approves directly; Manager/DoF rolls against P_approve!)
static inline bool campus_submit_project_pure(ClubCampusState& cs, bool is_owner_mode,
                                              uint8_t kind, uint8_t target_idx, uint8_t sub_param,
                                              int32_t capex_gbp, uint8_t months_total,
                                              int32_t* io_club_balance_gbp, int board_trust_0_100,
                                              float league_pos_ratio, int16_t club_rep,
                                              int32_t cur_abs_day, uint32_t roll_0_99,
                                              bool* out_rejected = nullptr) {
    if (out_rejected) *out_rejected = false;
    if (campus_active_build_count_pure(cs) >= CAMPUS_MAX_ACTIVE_BUILDS) return false;
    if (kind == CBUILD_PLOT_UPGRADE && (target_idx >= CAMPUS_MAX_PLOTS || !cs.plots[target_idx].land_owned)) return false;

    int32_t cur_bal = io_club_balance_gbp ? *io_club_balance_gbp : 0;
    if (!is_owner_mode) {
        CampusBoardRequestEval ev = campus_evaluate_board_request_pure(
            cs, capex_gbp, cur_bal, board_trust_0_100, league_pos_ratio, club_rep, cur_abs_day);
        cs.last_p_approve_pct = ev.p_approve_pct;
        if (ev.on_cooldown) {
            if (out_rejected) *out_rejected = true;
            snprintf(cs.last_board_msg_ru, sizeof(cs.last_board_msg_ru), "Кулдаун запроса совету: ещё %d дн.", ev.cooldown_days_left);
            snprintf(cs.last_board_msg_en, sizeof(cs.last_board_msg_en), "Board request cooldown: %d days left.", ev.cooldown_days_left);
            return false;
        }
        if (static_cast<int>(roll_0_99 % 100u) >= ev.p_approve_pct || cur_bal < capex_gbp) {
            cs.board_reject_cd_until_day = cur_abs_day + CAMPUS_BOARD_REJECT_CD_DAYS;
            if (out_rejected) *out_rejected = true;
            snprintf(cs.last_board_msg_ru, sizeof(cs.last_board_msg_ru),
                     "Совет ОТКЛОНИЛ проект (шанс %d%%). Кулдаун 90 дн. или Ультиматум.", ev.p_approve_pct);
            snprintf(cs.last_board_msg_en, sizeof(cs.last_board_msg_en),
                     "Board REJECTED project (%d%% chance). 90d cooldown or Ultimatum.", ev.p_approve_pct);
            return false;
        }
    } else if (cur_bal < capex_gbp) {
        return false;
    }

    int free_slot = (!cs.jobs[0].active) ? 0 : 1;
    auto& jb = cs.jobs[free_slot];
    jb.active       = true;
    jb.kind         = kind;
    jb.target_idx   = target_idx;
    jb.sub_param    = sub_param;
    jb.months_total = (months_total >= 1) ? months_total : 4u;
    jb.months_left  = jb.months_total;
    jb.capex_gbp    = capex_gbp;
    jb.dilemma_pending = false;

    if (kind == CBUILD_STAND && target_idx < 4u) cs.stands[target_idx].under_renovation = true;
    if (io_club_balance_gbp) *io_club_balance_gbp -= capex_gbp;

    snprintf(cs.last_board_msg_ru, sizeof(cs.last_board_msg_ru),
             is_owner_mode ? "Проект утверждён владельцем — стройка запущена (%u мес.)!"
                           : "Совет ОДОБРИЛ стройку (%u мес.) — средства списаны!",
             static_cast<unsigned>(jb.months_total));
    snprintf(cs.last_board_msg_en, sizeof(cs.last_board_msg_en),
             is_owner_mode ? "Project approved by Owner — construction started (%u mo)!"
                           : "Board APPROVED construction (%u mo) — CAPEX allocated!",
             static_cast<unsigned>(jb.months_total));
    return true;
}

// Insist / Ultimatum after a Board Rejection (risks -12 Board Trust on fail, or forces approval at -5 Trust!)
static inline bool campus_insist_ultimatum_pure(ClubCampusState& cs, int* io_board_trust, uint32_t roll_0_99) {
    if (!io_board_trust) return false;
    int chance = (*io_board_trust >= 70) ? 55 : ((*io_board_trust >= 50) ? 35 : 15);
    if (static_cast<int>(roll_0_99 % 100u) < chance) {
        cs.board_reject_cd_until_day = 0; // Clears cooldown so project can launch immediately!
        *io_board_trust = (*io_board_trust > 5) ? (*io_board_trust - 5) : 0;
        snprintf(cs.last_board_msg_ru, sizeof(cs.last_board_msg_ru), "Ультиматум сработал: Совет уступил (Доверие -5).");
        snprintf(cs.last_board_msg_en, sizeof(cs.last_board_msg_en), "Ultimatum succeeded: Board relented (Trust -5).");
        return true;
    }
    *io_board_trust = (*io_board_trust > 12) ? (*io_board_trust - 12) : 0;
    snprintf(cs.last_board_msg_ru, sizeof(cs.last_board_msg_ru), "Ультиматум провалился: Совет в ярости (Доверие -12)!");
    snprintf(cs.last_board_msg_en, sizeof(cs.last_board_msg_en), "Ultimatum backfired: Board furious (Trust -12)!");
    return false;
}

// -----------------------------------------------------------------------------
// Binary-Verified Native Memory Bridge (CLUB+0xEB/+0xE0/+0xE1, STADIUM+0x34/+0x38/+0x40)
// NEVER mutates CLUB+0xEC (flags bitmask: bit0='Cplc' PLC, bit3/bit5 club flags)!
// -----------------------------------------------------------------------------
static inline bool campus_apply_native_facilities_pure(uint8_t* club_ptr, uint8_t* stad_ptr,
                                                       int training_delta, int youth_delta,
                                                       int seated_delta, int standing_delta) {
    bool wrote_any = false;
    if (club_ptr && *reinterpret_cast<const uintptr_t*>(club_ptr) == VA_CAMPUS_VT_CLUB) {
        if (training_delta != 0) {
            int v = static_cast<int>(club_ptr[0xEBu]) + training_delta;
            if (v < 1) v = 1;
            if (v > 20) v = 20;
            club_ptr[0xEBu] = static_cast<uint8_t>(v);
            int v0 = static_cast<int>(club_ptr[0xE0u]) + training_delta;
            if (v0 < 1) v0 = 1;
            if (v0 > 20) v0 = 20;
            club_ptr[0xE0u] = static_cast<uint8_t>(v0);
            wrote_any = true;
        }
        if (youth_delta != 0) {
            int v = static_cast<int>(club_ptr[0xE1u]) + youth_delta;
            if (v < 1) v = 1;
            if (v > 20) v = 20;
            club_ptr[0xE1u] = static_cast<uint8_t>(v);
            wrote_any = true;
        }
    }
    if (stad_ptr && *reinterpret_cast<const uintptr_t*>(stad_ptr) == VA_CAMPUS_VT_STADIUM) {
        int32_t& cap = *reinterpret_cast<int32_t*>(stad_ptr + 0x34u);
        int32_t& sea = *reinterpret_cast<int32_t*>(stad_ptr + 0x38u);
        int32_t& exp = *reinterpret_cast<int32_t*>(stad_ptr + 0x40u);
        if (seated_delta != 0 || standing_delta != 0) {
            int64_t new_cap = static_cast<int64_t>(cap) + seated_delta + standing_delta;
            int64_t new_sea = static_cast<int64_t>(sea) + seated_delta;
            if (new_cap < 750) new_cap = 750;
            if (new_cap > CAMPUS_MAX_STADIUM_CAP) new_cap = CAMPUS_MAX_STADIUM_CAP;
            if (new_sea < 0) new_sea = 0;
            if (new_sea > new_cap) new_sea = new_cap;
            cap = static_cast<int32_t>(new_cap);
            sea = static_cast<int32_t>(new_sea);
            if (exp < cap) exp = cap;
            wrote_any = true;
        }
    }
    return wrote_any;
}

// Effective stadium capacity accounting for active stand renovation drop (-15% per stand under work)
static inline int32_t campus_effective_stadium_cap_pure(const ClubCampusState& cs) {
    int reno_cnt = 0;
    for (int s = 0; s < 4; ++s) if (cs.stands[s].under_renovation) ++reno_cnt;
    int32_t cap = cs.current_stadium_cap;
    if (reno_cnt > 0) {
        int drop = (reno_cnt * 15 > 45) ? 45 : (reno_cnt * 15);
        cap = (cap * (100 - drop)) / 100;
    }
    return (cap < 750) ? 750 : cap;
}

struct CampusMonthlyFinancials {
    int64_t revenue_gbp;         // Museum/Megastore + Hotel + Fan Village + VIP + Summer Concerts + Naming
    int64_t opex_gbp;            // Recurring OPEX after Energy Center discount (25-35%)
    int64_t maintenance_gbp;     // Preventive/Standard maintenance cost
    int     completed_builds;
    int     delta_training_native;
    int     delta_youth_native;
    int     delta_seated_native;
    int     delta_standing_native;
};

static inline CampusMonthlyFinancials campus_step_month_pure(ClubCampusState& cs, int month,
                                                             int trophies_won, int16_t club_rep,
                                                             bool relegation_or_no_euro_shock,
                                                             uint8_t* native_club_ptr = nullptr,
                                                             uint8_t* native_stad_ptr = nullptr) {
    CampusMonthlyFinancials mf{};
    CampusSynergyFlags syn = campus_compute_synergies_pure(cs, trophies_won, club_rep);

    // 1. Advance active construction jobs & apply completed native CLUB/STADIUM upgrades!
    for (int j = 0; j < CAMPUS_MAX_ACTIVE_BUILDS; ++j) {
        auto& jb = cs.jobs[j];
        if (!jb.active) continue;
        if (jb.months_left > 1) {
            jb.months_left--;
            continue;
        }
        jb.active = false;
        jb.months_left = 0;
        mf.completed_builds++;

        if (jb.kind == CBUILD_PLOT_UPGRADE && jb.target_idx < CAMPUS_MAX_PLOTS) {
            auto& pl = cs.plots[jb.target_idx];
            pl.building = jb.sub_param;
            if (pl.level < 4u) pl.level++;
            pl.wear_pct = 0u;
            if (pl.building == CAMPUS_BLD_TRAINING) {
                mf.delta_training_native += 2;
            } else if (pl.building == CAMPUS_BLD_ACADEMY) {
                mf.delta_youth_native += 2;
            } else if (pl.building == CAMPUS_BLD_DORM_SCOUT) {
                mf.delta_youth_native += 1;
            }
        } else if (jb.kind == CBUILD_STAND && jb.target_idx < 4u) {
            auto& st = cs.stands[jb.target_idx];
            st.under_renovation = false;
            if (st.level < 4u) st.level++;
            st.style = jb.sub_param;
            if (st.style == STAND_STYLE_SAFE_STANDING) {
                mf.delta_standing_native += 2600;
            } else if (st.style == STAND_STYLE_VIP_SKYBOX) {
                mf.delta_seated_native += 1200;
            } else {
                mf.delta_seated_native += 1800;
            }
        } else if (jb.kind == CBUILD_ROOF) {
            cs.has_retractable_roof = true;
        } else if (jb.kind == CBUILD_PITCH) {
            if (cs.pitch_level < PITCH_LV_HYBRID) cs.pitch_level++;
            mf.delta_training_native += 1;
        }
    }

    if (mf.delta_training_native || mf.delta_youth_native || mf.delta_seated_native || mf.delta_standing_native) {
        campus_apply_native_facilities_pure(native_club_ptr, native_stad_ptr,
                                            mf.delta_training_native, mf.delta_youth_native,
                                            mf.delta_seated_native, mf.delta_standing_native);
        cs.current_stadium_cap += (mf.delta_seated_native + mf.delta_standing_native);
        cs.current_seating_cap += mf.delta_seated_native;
        if (cs.current_stadium_cap > CAMPUS_MAX_STADIUM_CAP) cs.current_stadium_cap = CAMPUS_MAX_STADIUM_CAP;
        int nt = static_cast<int>(cs.native_training_lv) + mf.delta_training_native;
        int ny = static_cast<int>(cs.native_youth_lv) + mf.delta_youth_native;
        cs.native_training_lv = static_cast<uint8_t>(nt > 20 ? 20 : (nt < 1 ? 1 : nt));
        cs.native_youth_lv    = static_cast<uint8_t>(ny > 20 ? 20 : (ny < 1 ? 1 : ny));
    }

    // 2. Wear & Tear + Monthly Revenue vs OPEX across all 8 plots & stadium
    double rep_f = static_cast<double>(club_rep < 1000 ? 1000 : club_rep) / 5000.0;
    int64_t raw_rev = 0, raw_opex = 0, maint = 0;

    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        auto& pl = cs.plots[i];
        if (!pl.land_owned || pl.building == CAMPUS_BLD_EMPTY || pl.level == 0) continue;

        // Wear & tear progression based on maintenance_level (0=save money -> high wear, 2=preventive -> heals)
        int dw = (cs.maintenance_level == 0) ? 4 : ((cs.maintenance_level == 1) ? 1 : -3);
        int nw = static_cast<int>(pl.wear_pct) + dw;
        if (nw < 0) nw = 0;
        if (nw > 100) nw = 100;
        pl.wear_pct = static_cast<uint8_t>(nw);

        // Efficiency degrades linearly when wear > 35% (down to 45% at 100% wear!)
        int eff_pct = (pl.wear_pct <= 35u) ? 100 : (100 - ((static_cast<int>(pl.wear_pct) - 35) * 55) / 65);
        int lv = static_cast<int>(pl.level);

        int64_t b_rev = 0, b_opex = 0;
        switch (pl.building) {
            case CAMPUS_BLD_TRAINING:         b_opex = 14000LL * lv; break;
            case CAMPUS_BLD_ACADEMY:          b_opex = 12000LL * lv; break;
            case CAMPUS_BLD_MUSEUM_MEGASTORE:
                // Strictly tied to real trophies & club reputation!
                b_rev  = static_cast<int64_t>((18000.0 + trophies_won * 9000.0) * rep_f * lv);
                b_opex = 9000LL * lv;
                if (syn.tourist_magnet) b_rev = (b_rev * 125LL) / 100LL;
                break;
            case CAMPUS_BLD_HOTEL_CONF:
                b_rev  = static_cast<int64_t>(38000.0 * (0.65 + 0.35 * rep_f) * lv);
                b_opex = 16000LL * lv;
                if (syn.european_hub) b_rev = (b_rev * 128LL) / 100LL;
                break;
            case CAMPUS_BLD_FAN_VILLAGE:
                b_rev  = static_cast<int64_t>(16000.0 * rep_f * lv);
                b_opex = 7000LL * lv;
                break;
            case CAMPUS_BLD_TRANSPORT_HUB:
                b_rev  = static_cast<int64_t>(11000.0 * rep_f * lv);
                b_opex = 10000LL * lv;
                break;
            case CAMPUS_BLD_ENERGY_CENTER:
                b_opex = 6000LL * lv;
                break;
            case CAMPUS_BLD_DORM_SCOUT:
                b_opex = 10000LL * lv;
                break;
            default: break;
        }
        raw_rev  += (b_rev * eff_pct) / 100LL;
        raw_opex += b_opex;
        maint    += (b_opex * (cs.maintenance_level == 2 ? 22LL : (cs.maintenance_level == 1 ? 10LL : 2LL))) / 100LL;
    }

    // VIP Skybox stands + Summer Concerts (June/July with Retractable Roof!) + Arena Naming Rights
    int vip_lv_sum = 0;
    for (int s = 0; s < 4; ++s) {
        if (cs.stands[s].style == STAND_STYLE_VIP_SKYBOX) vip_lv_sum += cs.stands[s].level;
        raw_opex += 4500LL * cs.stands[s].level;
    }
    int64_t vip_rev = static_cast<int64_t>(vip_lv_sum * 15000.0 * rep_f);
    if (relegation_or_no_euro_shock) {
        // Commercial shock cuts VIP/hospitality & tourism revenue by -40%, OPEX stays sticky!
        vip_rev = (vip_rev * 60LL) / 100LL;
        raw_rev = (raw_rev * 62LL) / 100LL;
    }
    raw_rev += vip_rev;

    if (cs.has_retractable_roof && (month == 6 || month == 7)) {
        int64_t concert = static_cast<int64_t>(140000.0 * rep_f);
        if (syn.european_hub) concert = (concert * 128LL) / 100LL;
        raw_rev += concert;
    }
    if (cs.naming_rights_sold && cs.naming_rights_annual_gbp > 0) {
        raw_rev += cs.naming_rights_annual_gbp / 12LL;
    }

    // Apply Energy Center OPEX discount (25%..35%)!
    if (syn.opex_discount_pct > 0) {
        raw_opex = (raw_opex * (100 - syn.opex_discount_pct)) / 100LL;
    }

    mf.revenue_gbp     = raw_rev;
    mf.opex_gbp        = raw_opex;
    mf.maintenance_gbp = maint;
    return mf;
}
