// =============================================================================
// Module 41B: Native Club Campus & Construction 2.0 (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Zero local paths. Zero raw hex in user-facing UI text.
//
// 100% Symmetric World Model: dynamically reflects ANY club in g_CLUB_DB
// (0x014EAA30) using verified native FM 2006 (6.0.2f72973) structures:
//   - CLUB (vt=0x010EFFCC): +0x14 db_uid (STRICT persistence key!), +0x64 teams,
//     +0xE0/+0xEB training, +0xE1 youth, +0xE2 founded, +0xEA pro_status,
//     +0xEC flags (bit0=PLC, bit1=YouthAcademy), +0xF0/+0xF4/+0xF8 attendance,
//     +0xFC Chairman, +0x10C Physios (+0x114 cnt), +0x118 CLUB_FINANCE*, +0x120 STADIUM*
//   - STADIUM (vt=0x01108EFC): +0x20 name, +0x34 cap, +0x38 seat, +0x3C used,
//     +0x40 exp_cap, +0x44 flags (bit0=Roof, bit1=Heating), +0x48 owner_club,
//     +0x4E/+0x50 pitch L/W, +0x52 pitch_cond, +0x53 stad_cond
//   - ACTUAL_CLUB_FINANCE (STRICT vtable guard 0x010EFE14; reject stub 0x010EF344!):
//     +0x04 balance_gbp, +0x84 fin_status, +0x85 in_admin, +0x265 pfa_embargo
//   - Staff limit call sites (0x0088BC5F coaches, 0x0088BD51 scouts, 0x0088BE4D physios)
//   - Scouting range hooks: ASSIGN_SCOUT_DIALOG (0x0055E3B0 regions, 0x0055EAC0 nations)
//   - Construction timers driven strictly by GAME_DATE (0x014EAB38).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <atomic>
#include <algorithm>
#include <d2d1.h>
#include <dwrite.h>

static constexpr uintptr_t VA_C2_VT_CLUB           = 0x010EFFCCu;
static constexpr uintptr_t VA_C2_VT_STADIUM        = 0x01108EFCu;
static constexpr uintptr_t VA_C2_VT_ACTUAL_CF      = 0x010EFE14u;
static constexpr uintptr_t VA_C2_VT_STUB_CF        = 0x010EF344u;
static constexpr uintptr_t VA_C2_COACH_COUNT_FN    = 0x00A2BF70u;
static constexpr uintptr_t VA_C2_SCOUT_COUNT_FN    = 0x00A2C1E0u;
static constexpr uintptr_t VA_C2_PHYSIO_COUNT_FN   = 0x00A2AE40u;
static constexpr uintptr_t VA_C2_STAFF_LIM_COACH   = 0x0088BC5Fu; // CALL 0x00A2BF70
static constexpr uintptr_t VA_C2_STAFF_LIM_SCOUT   = 0x0088BD51u; // CALL 0x00A2C1E0
static constexpr uintptr_t VA_C2_STAFF_LIM_PHYSIO  = 0x0088BE4Du; // CALL 0x00A2AE40
static constexpr uintptr_t VA_C2_SCOUT_REGIONS_FN  = 0x0055E3B0u; // ASSIGN_SCOUT_DIALOG::populate_regions
static constexpr uintptr_t VA_C2_SCOUT_NATIONS_FN  = 0x0055EAC0u; // ASSIGN_SCOUT_DIALOG::populate_nations

static constexpr int CAMPUS2_ZONE_COUNT        = 7;
static constexpr int CAMPUS2_MAX_PARALLEL      = 2;
static constexpr int CAMPUS2_MAX_STORED_CLUBS  = 32;
static constexpr int CAMPUS2_MAX_ZONE_PROJECTS = 5;

enum Campus2ZoneId : uint8_t {
    C2Z_STADIUM  = 0, // 1. Main Arena & Stands
    C2Z_PITCH    = 1, // 2. Main Pitch & Turf
    C2Z_TRAINING = 2, // 3. First Team Training Complex
    C2Z_ACADEMY  = 3, // 4. Youth Academy & Youth Base
    C2Z_MEDICAL  = 4, // 5. Medical & Rehab Wing
    C2Z_SCOUTING = 5, // 6. Scouting & Recruitment Hub
    C2Z_HQ       = 6, // 7. Club HQ (Status & Balance Overview)
};

enum Campus2ProjectType : uint8_t {
    C2P_NONE             = 0,
    C2P_BUY_STADIUM      = 1, // STADIUM+0x48 = CLUB*
    C2P_EXPAND_STANDS    = 2, // STADIUM+0x34/+0x38/+0x3C += step (<= expansion_cap)
    C2P_CONVERT_SEATING  = 3, // STADIUM+0x38 -> STADIUM+0x34
    C2P_INSTALL_ROOF     = 4, // STADIUM+0x44 |= 0x01
    C2P_REPAIR_STANDS    = 5, // STADIUM+0x53 -> 100
    C2P_RELAY_PITCH      = 6, // STADIUM+0x52 -> 100
    C2P_INSTALL_HEATING  = 7, // STADIUM+0x44 |= 0x02
    C2P_UPGRADE_TRAINING = 8, // CLUB+0xEB += 1 (<=20) + coach slot bonus
    C2P_UPGRADE_YOUTH    = 9, // CLUB+0xE1 += 1 (<=20)
    C2P_OPEN_ACADEMY     = 10,// CLUB+0xEC |= 0x02 (when youth >= 10)
    C2P_UPGRADE_MEDICAL  = 11,// sidecar medical_lv 1..5 -> -5..15% jadedness + physio slots
    C2P_UPGRADE_SCOUTING = 12,// sidecar scouting_lv 1..5 -> ASSIGN_SCOUT_DIALOG range + scout slots
};

struct Campus2BuildOrder {
    bool    active;
    uint8_t zone_id;
    uint8_t project_type;
    uint8_t target_level;       // For tier upgrades or condition target
    int32_t target_param;       // For stadium expansion (+seats)
    int32_t capex_gbp;          // Paid at kickoff
    int32_t opex_delta_gbp;     // Monthly OPEX added on completion
    int32_t start_abs_day;      // GAME_DATE abs_day at kickoff
    int32_t end_abs_day;        // GAME_DATE abs_day at completion
    int16_t end_year;
    uint8_t end_month;
    uint8_t end_day;
    char    label_ru[72];
    char    label_en[72];
};

// Persistent per-club record stored in <save_name>.fm.ecosystem.json keyed STRICTLY by CLUB+0x14 DB UID!
struct Campus2ClubRecord {
    int32_t club_uid;           // CLUB+0x14 DB UID (NEVER runtime row_id!)
    uint8_t medical_lv;         // 1..5
    uint8_t scouting_lv;        // 1..5
    int32_t monthly_opex_gbp;   // Ongoing OPEX from completed campus upgrades
    int32_t last_opex_mkey;     // year*12 + month (idempotent monthly charge)
    int32_t last_jade_abs_day;  // Idempotent weekly jadedness recovery tick
    int32_t board_reject_cd_day;// Anti-spam cooldown for Manager board rejections (45d)
    int16_t last_aging_year;    // Idempotent annual infrastructure wear/obsolescence year
    int16_t last_invest_year;   // Last year club invested/renovated campus
    int16_t years_no_invest;    // Consecutive years without campus investment
    int32_t builds_archived;    // Compacted lifetime completed builds counter (50+ yr)
    int64_t capex_archived_gbp; // Compacted lifetime CAPEX invested (50+ yr)
    Campus2BuildOrder builds[CAMPUS2_MAX_PARALLEL];
};

struct Campus2Store {
    int               count;
    Campus2ClubRecord clubs[CAMPUS2_MAX_STORED_CLUBS];
};

// Dynamic symmetric snapshot read directly from ANY club's live CLUB* + STADIUM* + ACTUAL_CLUB_FINANCE*!
struct Campus2Snapshot {
    bool    valid;
    bool    is_player_club;
    bool    is_readonly_foreign;
    int32_t club_uid;           // CLUB+0x14 DB UID
    char    club_name[80];
    uint16_t year_founded;      // CLUB+0xE2
    uint8_t pro_status;         // CLUB+0xEA (1=Pro, 2=Semi-Pro, 3=Amateur)
    bool    is_plc;             // CLUB+0xEC bit 0
    int16_t club_rep;           // TEAM[0]+0x6C (0..10000)

    // 1. Main Arena & Stands (STADIUM vt=0x01108EFC)
    bool    has_stadium;
    char    stadium_name[80];
    int32_t capacity;           // STADIUM+0x34
    int32_t seating;            // STADIUM+0x38
    int32_t used_capacity;      // STADIUM+0x3C
    int32_t expansion_cap;      // STADIUM+0x40
    bool    has_roof;           // STADIUM+0x44 bit 0
    bool    has_heating;        // STADIUM+0x44 bit 1
    bool    is_rented;          // STADIUM+0x48 == NULL
    uint8_t stadium_cond;       // STADIUM+0x53 (0..100)
    int32_t att_avg;            // CLUB+0xF0
    int32_t att_min;            // CLUB+0xF4
    int32_t att_max;            // CLUB+0xF8

    // 2. Main Pitch & Turf
    uint16_t pitch_len;         // STADIUM+0x4E
    uint16_t pitch_wid;         // STADIUM+0x50
    uint8_t  pitch_cond;        // STADIUM+0x52 (0..100)

    // 3. First Team Training Complex
    uint8_t training_lv;        // CLUB+0xEB (1..20)
    uint8_t coach_count;        // 0x00A2BF70
    uint8_t coach_limit_bonus;  // +0..+4 via 0x0088BC5F
    uint8_t top_coach_half_stars;

    // 4. Youth Academy
    uint8_t youth_lv;           // CLUB+0xE1 (1..20)
    bool    has_academy;        // CLUB+0xEC bit 1
    uint8_t team_count;         // CLUB+0x6C (1st + Reserves + U19)
    bool    has_reserves_or_u19;

    // 5. Medical & Rehab Wing
    uint8_t medical_lv;         // 1..5 (sidecar or derived from training_lv)
    uint8_t physio_count;       // 0x00A2AE40 / CLUB+0x114
    uint8_t physio_limit_bonus; // +0..+4 via 0x0088BE4D
    float   avg_squad_cond_pct; // Mean ACTUAL_PLAYER+0x08 / 100
    int16_t avg_squad_jade;     // Mean ACTUAL_PLAYER+0x0C
    int     jade_relief_pct;    // 5%..15%

    // 6. Scouting & Recruitment Hub
    uint8_t scouting_lv;        // 1..5 (sidecar or derived from rep)
    uint8_t scout_count;        // 0x00A2C1E0
    uint8_t scout_limit_bonus;  // +0..+4 via 0x0088BD51

    // 7. Finances (STRICT 0x010EFE14 vtable guard — read/write balance & status only!)
    bool    finance_valid;      // true ONLY when *(u32*)cf == 0x010EFE14!
    bool    finance_is_stub;    // true when *(u32*)cf == 0x010EF344!
    int32_t balance_gbp;        // CF+0x04
    int8_t  fin_status;         // CF+0x84
    bool    in_admin;           // CF+0x85
    bool    pfa_embargo;        // CF+0x265

    // Chairman & Board confidence (for Manager Board Request)
    int     board_conf_100;     // [team+0xF0]+0x24 / 100
    uint8_t chair_resources;    // NON_PLAYING_DATA+0x27
    uint8_t chair_patience;     // NON_PLAYING_DATA+0x25
    uint8_t chair_business;     // NON_PLAYING_DATA+0x1D

    // Computed overall rating & current date
    float   overall_stars;      // 1.0 .. 5.0
    int32_t cur_abs_day;
    int16_t cur_year;
    uint8_t cur_month;
    uint8_t cur_day;
    uint32_t club_primary_rgb;
    uint32_t club_secondary_rgb;

    // Active builds & monthly OPEX snapshot (copied from club's sidecar record)
    int     active_build_count;
    int32_t monthly_opex_gbp;
    Campus2BuildOrder builds[CAMPUS2_MAX_PARALLEL];
};

struct Campus2ProjectSpec {
    Campus2ProjectType type;
    Campus2ZoneId      zone;
    bool               available;      // false if maxed / limit reached / prereq missing
    bool               in_progress;    // true if currently building
    uint8_t            target_level;
    int32_t            target_param;
    int32_t            capex_gbp;
    int32_t            opex_delta_gbp;
    int                duration_months;
    int32_t            duration_days;
    int16_t            est_end_year;
    uint8_t            est_end_month;
    uint8_t            est_end_day;
    char               title_ru[72];
    char               title_en[72];
    char               effect_ru[140];
    char               effect_en[140];
    char               blocked_ru[120];
    char               blocked_en[120];
};

struct Campus2BoardEval {
    bool allowed_financially;
    int  chance_pct;            // 5..95% (Manager mode); 100% in DoF/Owner if financially allowed
    char reason_ru[160];
    char reason_en[160];
};

struct Campus2Runtime {
    Campus2Store    store;
    Campus2Snapshot snap;              // Currently displayed club (player's club OR inspected foreign club)
    int32_t         player_club_uid;
    void*           player_club_ptr;
    void*           player_team_ptr;
    void*           player_stad_ptr;
    void*           player_cf_ptr;
    void*           inspected_club_ptr;// Non-null when viewing another club's screen
    bool            force_own_club;    // Set when user clicks "Return to My Club"
    uint8_t         selected_zone;     // 0..6
    int             hovered_zone;      // -1 or 0..6
    int             selected_proj_idx; // 0..4 inside selected zone
    bool            hooks_installed;
    int32_t         active_scout_tier; // Live player club scouting tier 1..5 for ASSIGN_SCOUT_DIALOG hooks
    int32_t         player_nat_uid;
    int32_t         player_cont_uid;
    int16_t         last_ai_parity_year; // Idempotent summer AI world parity year
    char            last_msg_ru[180];
    char            last_msg_en[180];

    // Interactive CAD UI hitboxes
    D2D1_RECT_F     rc_zones[CAMPUS2_ZONE_COUNT];
    D2D1_RECT_F     rc_proj_rows[CAMPUS2_MAX_ZONE_PROJECTS];
    D2D1_RECT_F     rc_btn_start;
    D2D1_RECT_F     rc_btn_jump_tm;
    D2D1_RECT_F     rc_btn_jump_sc;
    D2D1_RECT_F     rc_btn_return_own;
    D2D1_RECT_F     rc_btn_close;
    int             proj_count;
    Campus2ProjectSpec projs[CAMPUS2_MAX_ZONE_PROJECTS];
};

static Campus2Runtime g_c2 = {};

// =============================================================================
// 1. PURE HELPERS: DATE ARITHMETIC, TIER NAMES, DEFAULT LEVELS & STORE LOOKUP
// =============================================================================
static inline void campus2_abs_day_to_ymd_pure(int32_t abs_day, int16_t* out_y, uint8_t* out_m, uint8_t* out_d) {
    if (abs_day < 365) abs_day = static_cast<int32_t>(era_start_year()) * 365 + 180;
    int32_t y = abs_day / 365;
    int32_t doy = abs_day % 365;
    static const int kDim[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int m = 0;
    while (m < 11 && doy >= kDim[m]) { doy -= kDim[m]; ++m; }
    if (out_y) *out_y = static_cast<int16_t>(y);
    if (out_m) *out_m = static_cast<uint8_t>(m + 1);
    if (out_d) *out_d = static_cast<uint8_t>(doy + 1);
}

static inline uint8_t campus2_default_medical_lv_pure(uint8_t train_lv) {
    if (train_lv >= 18u) return 5u;
    if (train_lv >= 14u) return 4u;
    if (train_lv >= 10u) return 3u;
    if (train_lv >= 6u)  return 2u;
    return 1u;
}

static inline uint8_t campus2_default_scouting_lv_pure(int16_t club_rep) {
    if (club_rep >= 8000) return 5u;
    if (club_rep >= 6200) return 4u;
    if (club_rep >= 4000) return 3u;
    if (club_rep >= 2000) return 2u;
    return 1u;
}

static inline int campus2_jade_relief_pct_pure(uint8_t med_lv) {
    return EcoBalCfg::MED_JADE_RELIEF_PCT[med_lv <= 5u ? med_lv : 5u];
}

static inline uint8_t campus2_coach_slot_bonus_pure(uint8_t train_lv) {
    if (train_lv >= 18u) return 4u;
    if (train_lv >= 14u) return 3u;
    if (train_lv >= 10u) return 2u;
    if (train_lv >= 6u)  return 1u;
    return 0u;
}

static inline uint8_t campus2_tier_slot_bonus_pure(uint8_t lv_1_5) {
    return (lv_1_5 > 1u) ? static_cast<uint8_t>((lv_1_5 > 5u ? 5u : lv_1_5) - 1u) : 0u;
}

static inline const char* campus2_facility_desc(uint8_t lv, bool ru) {
    if (lv >= 19u) return ru ? "Образцовая"        : "State of the Art";
    if (lv >= 16u) return ru ? "Высший уровень"      : "Top";
    if (lv >= 13u) return ru ? "Отличная"         : "Excellent";
    if (lv >= 10u) return ru ? "Хорошая"          : "Good";
    if (lv >= 7u)  return ru ? "Добротная"        : "Adequate";
    if (lv >= 4u)  return ru ? "Базовая"          : "Basic";
    return ru ? "Скромная" : "Poor";
}

static inline const char* campus2_scout_tier_name(uint8_t lv, bool ru) {
    switch (lv) {
        case 5u: return ru ? "Весь мир"     : "Worldwide";
        case 4u: return ru ? "Несколько континентов"             : "Several Continents";
        case 3u: return ru ? "Континент"        : "Continent";
        case 2u: return ru ? "Регион"           : "Region";
        default: return ru ? "Своя страна"              : "Own Nation";
    }
}

static inline const char* campus2_pro_status_name(uint8_t st, bool ru) {
    if (st == 1u) return ru ? "Профессиональный"      : "Professional";
    if (st == 2u) return ru ? "Полупрофессиональный"  : "Semi-Professional";
    if (st == 3u) return ru ? "Любительский"          : "Amateur";
    return ru ? "Профессиональный" : "Professional";
}

static inline const char* campus2_zone_title(uint8_t z, bool ru) {
    switch (z) {
        case C2Z_STADIUM:  return ru ? "Стадион"    : "Stadium";
        case C2Z_PITCH:    return ru ? "Поле" : "Pitch";
        case C2Z_TRAINING: return ru ? "Тренировочная база"   : "Training Ground";
        case C2Z_ACADEMY:  return ru ? "Молодёжная академия"  : "Youth Academy";
        case C2Z_MEDICAL:  return ru ? "Медицинский центр"    : "Medical Center";
        case C2Z_SCOUTING: return ru ? "Скаутский центр"        : "Scouting Center";
        default:           return ru ? "Офис клуба"  : "Club Offices";
    }
}

static inline Campus2ClubRecord* campus2_find_club_rec(Campus2Store& st, int32_t club_uid) {
    if (club_uid <= 0) return nullptr;
    for (int i = 0; i < st.count && i < CAMPUS2_MAX_STORED_CLUBS; ++i) {
        if (st.clubs[i].club_uid == club_uid) return &st.clubs[i];
    }
    return nullptr;
}

static inline const Campus2ClubRecord* campus2_find_club_rec_const(const Campus2Store& st, int32_t club_uid) {
    if (club_uid <= 0) return nullptr;
    for (int i = 0; i < st.count && i < CAMPUS2_MAX_STORED_CLUBS; ++i) {
        if (st.clubs[i].club_uid == club_uid) return &st.clubs[i];
    }
    return nullptr;
}

static inline Campus2ClubRecord* campus2_get_or_create_club_rec(Campus2Store& st, int32_t club_uid,
                                                                uint8_t def_train_lv, int16_t def_rep) {
    if (club_uid <= 0) return nullptr;
    if (auto* ex = campus2_find_club_rec(st, club_uid)) return ex;
    int idx = (st.count < CAMPUS2_MAX_STORED_CLUBS) ? st.count++ : (CAMPUS2_MAX_STORED_CLUBS - 1);
    auto& r = st.clubs[idx];
    memset(&r, 0, sizeof(r));
    r.club_uid    = club_uid;
    r.medical_lv  = campus2_default_medical_lv_pure(def_train_lv);
    r.scouting_lv = campus2_default_scouting_lv_pure(def_rep);
    return &r;
}

static inline int campus2_active_builds_count_pure(const Campus2BuildOrder builds[CAMPUS2_MAX_PARALLEL]) {
    int n = 0;
    for (int i = 0; i < CAMPUS2_MAX_PARALLEL; ++i) if (builds[i].active) ++n;
    return n;
}

static inline const Campus2BuildOrder* campus2_active_build_for_zone(const Campus2BuildOrder builds[CAMPUS2_MAX_PARALLEL],
                                                                     uint8_t zone_id) {
    for (int i = 0; i < CAMPUS2_MAX_PARALLEL; ++i) {
        if (builds[i].active && builds[i].zone_id == zone_id) return &builds[i];
    }
    return nullptr;
}

static inline int campus2_build_progress_pct_pure(const Campus2BuildOrder& b, int32_t cur_abs_day) {
    if (!b.active) return 0;
    int32_t span = b.end_abs_day - b.start_abs_day;
    if (span <= 0) return 100;
    int32_t done = cur_abs_day - b.start_abs_day;
    if (done <= 0) return 0;
    if (done >= span) return 100;
    return static_cast<int>((done * 100LL) / span);
}

// =============================================================================
// 2. SIDECAR JSON PERSISTENCE (<save_name>.fm.ecosystem.json, STRICT CLUB+0x14 UID!)
//    Extends dof2_serialize_save_lock_json seamlessly without breaking Save-Lock!
// =============================================================================
static inline bool campus2_serialize_ecosystem_json_pure(
    const Dof2SaveLockConfig& lock_cfg, const Campus2Store& store,
    char* buf, size_t cap, size_t* out_len) {
    if (!buf || cap < 512) return false;
    const char* prof = (lock_cfg.club_profile == 1u) ? "selling_club"
                     : ((lock_cfg.club_profile == 2u) ? "youth_project" : "standard");
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) -> bool {
        if (pos + 4 >= cap) return false;
        va_list ap; va_start(ap, fmt);
        int n = vsnprintf(buf + pos, cap - pos, fmt, ap);
        va_end(ap);
        if (n < 0 || pos + static_cast<size_t>(n) >= cap) return false;
        pos += static_cast<size_t>(n);
        return true;
    };

    if (!app("{\n"
             "  \"schema\": \"fm2006_ecosystem_lock_v1\",\n"
             "  \"locked\": %s,\n"
             "  \"mode\": \"%s\",\n"
             "  \"club_profile\": \"%s\",\n"
             "  \"campus\": %s,\n"
             "  \"personal_life\": %s,\n"
             "  \"merch\": %s,\n"
             "  \"train_med\": %s,\n"
             "  \"scouting\": %s,\n"
             "  \"campus_clubs\": [",
             lock_cfg.locked ? "true" : "false",
             dof2_mode_ini_token(lock_cfg.career_mode),
             prof,
             lock_cfg.campus_enabled ? "true" : "false",
             lock_cfg.personal_life_enabled ? "true" : "false",
             lock_cfg.merch_enabled ? "true" : "false",
             lock_cfg.train_med_enabled ? "true" : "false",
             lock_cfg.scouting_enabled ? "true" : "false")) return false;

    int emitted = 0;
    for (int i = 0; i < store.count && i < CAMPUS2_MAX_STORED_CLUBS; ++i) {
        const auto& c = store.clubs[i];
        if (c.club_uid <= 0) continue;
        if (!app("%s\n    {\"uid\":%d,\"med\":%u,\"scout\":%u,\"opex\":%d,\"mkey\":%d,\"jday\":%d,\"cd\":%d,"
                 "\"ayr\":%d,\"iyr\":%d,\"yni\":%d,\"barc\":%d,\"carc\":%lld,\"builds\":[",
                 emitted ? "," : "", c.club_uid, static_cast<unsigned>(c.medical_lv),
                 static_cast<unsigned>(c.scouting_lv), c.monthly_opex_gbp, c.last_opex_mkey,
                 c.last_jade_abs_day, c.board_reject_cd_day,
                 static_cast<int>(c.last_aging_year), static_cast<int>(c.last_invest_year),
                 static_cast<int>(c.years_no_invest), c.builds_archived,
                 static_cast<long long>(c.capex_archived_gbp))) return false;
        int be = 0;
        for (int b = 0; b < CAMPUS2_MAX_PARALLEL; ++b) {
            const auto& bo = c.builds[b];
            if (!bo.active) continue;
            if (!app("%s{\"z\":%u,\"t\":%u,\"lv\":%u,\"p\":%d,\"cpx\":%d,\"opx\":%d,\"sd\":%d,\"ed\":%d}",
                     be ? "," : "", static_cast<unsigned>(bo.zone_id), static_cast<unsigned>(bo.project_type),
                     static_cast<unsigned>(bo.target_level), bo.target_param, bo.capex_gbp,
                     bo.opex_delta_gbp, bo.start_abs_day, bo.end_abs_day)) return false;
            ++be;
        }
        if (!app("]}")) return false;
        ++emitted;
    }
    if (!app("\n  ]\n}\n")) return false;
    if (out_len) *out_len = pos;
    return true;
}

static inline void campus2_fill_build_labels_pure(Campus2BuildOrder& b) {
    campus2_abs_day_to_ymd_pure(b.end_abs_day, &b.end_year, &b.end_month, &b.end_day);
    switch (b.project_type) {
        case C2P_BUY_STADIUM:      snprintf(b.label_ru, sizeof(b.label_ru), "Выкуп стадиона");          snprintf(b.label_en, sizeof(b.label_en), "Stadium purchase"); break;
        case C2P_EXPAND_STANDS:    snprintf(b.label_ru, sizeof(b.label_ru), "Расширение трибун, +%d", b.target_param); snprintf(b.label_en, sizeof(b.label_en), "Stand expansion, +%d", b.target_param); break;
        case C2P_CONVERT_SEATING:  snprintf(b.label_ru, sizeof(b.label_ru), "Сидячие трибуны");         snprintf(b.label_en, sizeof(b.label_en), "All-seater conversion"); break;
        case C2P_INSTALL_ROOF:     snprintf(b.label_ru, sizeof(b.label_ru), "Монтаж крыши");            snprintf(b.label_en, sizeof(b.label_en), "Stand roof"); break;
        case C2P_REPAIR_STANDS:    snprintf(b.label_ru, sizeof(b.label_ru), "Ремонт трибун");           snprintf(b.label_en, sizeof(b.label_en), "Stand refurbishment"); break;
        case C2P_RELAY_PITCH:      snprintf(b.label_ru, sizeof(b.label_ru), "Перестилка газона");       snprintf(b.label_en, sizeof(b.label_en), "New pitch"); break;
        case C2P_INSTALL_HEATING:  snprintf(b.label_ru, sizeof(b.label_ru), "Подогрев газона");         snprintf(b.label_en, sizeof(b.label_en), "Undersoil heating"); break;
        case C2P_UPGRADE_TRAINING: snprintf(b.label_ru, sizeof(b.label_ru), "Тренировочная база, уровень %u", b.target_level); snprintf(b.label_en, sizeof(b.label_en), "Training ground, level %u", b.target_level); break;
        case C2P_UPGRADE_YOUTH:    snprintf(b.label_ru, sizeof(b.label_ru), "Молодёжная база, уровень %u", b.target_level); snprintf(b.label_en, sizeof(b.label_en), "Youth facilities, level %u", b.target_level); break;
        case C2P_OPEN_ACADEMY:     snprintf(b.label_ru, sizeof(b.label_ru), "Открытие академии");       snprintf(b.label_en, sizeof(b.label_en), "Youth academy"); break;
        case C2P_UPGRADE_MEDICAL:  snprintf(b.label_ru, sizeof(b.label_ru), "Медицинский центр, уровень %u", b.target_level); snprintf(b.label_en, sizeof(b.label_en), "Medical center, level %u", b.target_level); break;
        case C2P_UPGRADE_SCOUTING: snprintf(b.label_ru, sizeof(b.label_ru), "Скаутский центр, уровень %u", b.target_level); snprintf(b.label_en, sizeof(b.label_en), "Scouting center, level %u", b.target_level); break;
        default:                   snprintf(b.label_ru, sizeof(b.label_ru), "Модернизация");            snprintf(b.label_en, sizeof(b.label_en), "Upgrade"); break;
    }
}

static inline void campus2_parse_campus_clubs_json_pure(const char* json, Campus2Store& out_store) {
    memset(&out_store, 0, sizeof(out_store));
    if (!json) return;
    const char* p = strstr(json, "\"campus_clubs\"");
    if (!p) return;
    p = strchr(p, '[');
    if (!p) return;
    ++p;

    auto read_int_field = [](const char* obj_start, const char* obj_end, const char* key, int32_t def) -> int32_t {
        char pat[32];
        snprintf(pat, sizeof(pat), "\"%s\":", key);
        const char* f = strstr(obj_start, pat);
        if (!f || f >= obj_end) return def;
        f += strlen(pat);
        while (f < obj_end && (*f == ' ' || *f == '\t')) ++f;
        return static_cast<int32_t>(strtol(f, nullptr, 10));
    };

    while (*p && out_store.count < CAMPUS2_MAX_STORED_CLUBS) {
        while (*p && *p != '{' && *p != ']') ++p;
        if (*p != '{') break;
        // Find matching club object end (accounting for nested builds array braces!)
        int depth = 0;
        const char* q = p;
        while (*q) {
            if (*q == '{') ++depth;
            else if (*q == '}') { if (--depth == 0) break; }
            ++q;
        }
        if (depth != 0) break;

        int32_t uid = read_int_field(p, q, "uid", 0);
        if (uid > 0) {
            auto& c = out_store.clubs[out_store.count++];
            memset(&c, 0, sizeof(c));
            c.club_uid          = uid;
            int32_t mv          = read_int_field(p, q, "med", 1);
            int32_t sv          = read_int_field(p, q, "scout", 1);
            c.medical_lv        = static_cast<uint8_t>(mv < 1 ? 1 : (mv > 5 ? 5 : mv));
            c.scouting_lv       = static_cast<uint8_t>(sv < 1 ? 1 : (sv > 5 ? 5 : sv));
            c.monthly_opex_gbp  = read_int_field(p, q, "opex", 0);
            c.last_opex_mkey    = read_int_field(p, q, "mkey", 0);
            c.last_jade_abs_day = read_int_field(p, q, "jday", 0);
            c.board_reject_cd_day = read_int_field(p, q, "cd", 0);
            c.last_aging_year   = static_cast<int16_t>(read_int_field(p, q, "ayr", 0));
            c.last_invest_year  = static_cast<int16_t>(read_int_field(p, q, "iyr", 0));
            c.years_no_invest   = static_cast<int16_t>(read_int_field(p, q, "yni", 0));
            c.builds_archived   = read_int_field(p, q, "barc", 0);
            {
                const char* fc = strstr(p, "\"carc\":");
                if (fc && fc < q) c.capex_archived_gbp = _strtoi64(fc + 7, nullptr, 10);
            }

            const char* bp = strstr(p, "\"builds\"");
            if (bp && bp < q) {
                bp = strchr(bp, '[');
                int bi = 0;
                while (bp && bp < q && bi < CAMPUS2_MAX_PARALLEL) {
                    const char* bo0 = strchr(bp, '{');
                    if (!bo0 || bo0 >= q) break;
                    const char* bo1 = strchr(bo0, '}');
                    if (!bo1 || bo1 >= q) break;
                    auto& bo = c.builds[bi++];
                    bo.active         = true;
                    bo.zone_id        = static_cast<uint8_t>(read_int_field(bo0, bo1, "z", 0));
                    bo.project_type   = static_cast<uint8_t>(read_int_field(bo0, bo1, "t", 0));
                    bo.target_level   = static_cast<uint8_t>(read_int_field(bo0, bo1, "lv", 0));
                    bo.target_param   = read_int_field(bo0, bo1, "p", 0);
                    bo.capex_gbp      = read_int_field(bo0, bo1, "cpx", 0);
                    bo.opex_delta_gbp = read_int_field(bo0, bo1, "opx", 0);
                    bo.start_abs_day  = read_int_field(bo0, bo1, "sd", 0);
                    bo.end_abs_day    = read_int_field(bo0, bo1, "ed", 0);
                    campus2_fill_build_labels_pure(bo);
                    bp = bo1 + 1;
                }
            }
        }
        p = q + 1;
    }
}

static inline bool campus2_save_ecosystem_sidecar_atomic_w(
    const wchar_t* sidecar_path, const Dof2SaveLockConfig& lock_cfg, const Campus2Store& store) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    static char s_json_buf[32768];
    size_t len = 0;
    if (!campus2_serialize_ecosystem_json_pure(lock_cfg, store, s_json_buf, sizeof(s_json_buf), &len)) return false;

    wchar_t tmp_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", sidecar_path);
    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, s_json_buf, static_cast<DWORD>(len), &wr, nullptr) && (wr == static_cast<DWORD>(len));
    if (ok) FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp_path); return false; }
    if (!MoveFileExW(tmp_path, sidecar_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static inline bool campus2_load_ecosystem_sidecar_safe_w(
    const wchar_t* sidecar_path, Campus2Store& out_store) {
    memset(&out_store, 0, sizeof(out_store));
    if (!sidecar_path || !sidecar_path[0]) return false;
    HANDLE h = CreateFileW(sidecar_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    static char s_rbuf[32768];
    DWORD rd = 0;
    BOOL ok = ReadFile(h, s_rbuf, sizeof(s_rbuf) - 1, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return false;
    s_rbuf[rd] = '\0';
    campus2_parse_campus_clubs_json_pure(s_rbuf, out_store);
    return true;
}

// =============================================================================
// 3. SYMMETRIC NATIVE SNAPSHOT READER (ANY CLUB IN g_CLUB_DB + VTABLE GUARDS!)
// =============================================================================
static inline float campus2_compute_overall_stars_pure(const Campus2Snapshot& s) {
    // Weighted 1.0 .. 5.0 star infrastructure index from real native metrics
    double sc_stad  = std::min(1.0, static_cast<double>(s.capacity) / 55000.0) * 0.70
                    + (s.has_roof ? 0.12 : 0.0) + (s.has_heating ? 0.08 : 0.0) + (!s.is_rented ? 0.10 : 0.0);
    double sc_train = static_cast<double>(s.training_lv) / 20.0;
    double sc_youth = (static_cast<double>(s.youth_lv) / 20.0) * 0.85 + (s.has_academy ? 0.15 : 0.0);
    double sc_med   = static_cast<double>(s.medical_lv) / 5.0;
    double sc_scout = static_cast<double>(s.scouting_lv) / 5.0;
    double sc_pitch = (static_cast<double>(s.pitch_cond) / 100.0) * 0.75 + (s.has_heating ? 0.25 : 0.0);
    double norm = sc_stad * 0.25 + sc_train * 0.25 + sc_youth * 0.20 + sc_med * 0.12 + sc_scout * 0.12 + sc_pitch * 0.06;
    double stars = 1.0 + norm * 4.0;
    if (stars < 1.0) stars = 1.0;
    if (stars > 5.0) stars = 5.0;
    // Snap to 0.5 star increments for clean UI display
    return static_cast<float>(floor(stars * 2.0 + 0.5) * 0.5);
}

// Pure symmetric reader from raw memory buffers (shared identically between live VEH & unit tests!)
static inline bool campus2_read_club_snapshot_pure(
    const uint8_t* club, const uint8_t* first_team, const uint8_t* stad_override,
    const Campus2Store& store, int32_t player_club_uid,
    int32_t cur_abs_day, bool allow_live_engine_calls,
    Campus2Snapshot& out) {
    memset(&out, 0, sizeof(out));
    if (!club || *reinterpret_cast<const uintptr_t*>(club) != VA_C2_VT_CLUB) return false;

    int32_t uid = *reinterpret_cast<const int32_t*>(club + 0x14u); // STRICT DB UID!
    if (uid <= 0) return false;
    out.valid               = true;
    out.club_uid            = uid;
    out.is_player_club      = (player_club_uid > 0 && uid == player_club_uid);
    out.is_readonly_foreign = !out.is_player_club;
    out.cur_abs_day         = cur_abs_day;
    campus2_abs_day_to_ymd_pure(cur_abs_day, &out.cur_year, &out.cur_month, &out.cur_day);
    dof_read_club_name_utf8(club, uid, out.club_name, sizeof(out.club_name));

    out.year_founded = *reinterpret_cast<const uint16_t*>(club + 0xE2u);
    if (out.year_founded < 1850u || out.year_founded > static_cast<uint16_t>(era_start_year() + 2u)) out.year_founded = 1900u;
    out.pro_status   = club[0xEAu];
    uint8_t cflags   = club[0xECu];
    out.is_plc       = (cflags & 0x01u) != 0u;
    out.has_academy  = (cflags & 0x02u) != 0u;

    uint8_t tr = club[0xEBu];
    uint8_t yt = club[0xE1u];
    out.training_lv = (tr >= 1u && tr <= 20u) ? tr : 8u;
    out.youth_lv    = (yt >= 1u && yt <= 20u) ? yt : 7u;
    if (out.youth_lv >= 16u && !out.has_academy) out.has_academy = true; // Top academies in DB

    out.att_avg = *reinterpret_cast<const int32_t*>(club + 0xF0u);
    out.att_min = *reinterpret_cast<const int32_t*>(club + 0xF4u);
    out.att_max = *reinterpret_cast<const int32_t*>(club + 0xF8u);
    if (out.att_avg < 0 || out.att_avg > 200000) out.att_avg = 0;
    if (out.att_min < 0 || out.att_min > 200000) out.att_min = 0;
    if (out.att_max < 0 || out.att_max > 200000) out.att_max = 0;

    out.team_count = club[0x6Cu];
    if (out.team_count > 16u) out.team_count = 1u;
    out.has_reserves_or_u19 = (out.team_count >= 2u);

    // Resolve first_team if not passed explicitly (from CLUB+0x64 StepArray<TEAM*>)
    const uint8_t* tm = first_team;
    if (!tm && out.team_count >= 1u) {
        const StepArray* tarr = reinterpret_cast<const StepArray*>(club + 0x64u);
        if (dof_is_heap_ptr(tarr->data)) {
            const uint8_t* t0 = reinterpret_cast<const uint8_t*>(get_array_elem(const_cast<StepArray*>(tarr), 0));
            if (dof_is_heap_ptr(t0)) tm = t0;
        }
    }
    if (tm) {
        int16_t rep = *reinterpret_cast<const int16_t*>(tm + 0x6Cu);
        out.club_rep = (rep >= 1 && rep <= 10000) ? rep : 4000;
        // Board confidence from [TEAM+0xF0] CLUB_MANAGER_CONFIDENCE (vt=0x010A7404, +0x24 board_10k)
        const uint8_t* mconf = *reinterpret_cast<const uint8_t* const*>(tm + 0xF0u);
        if (dof_is_heap_ptr(mconf) && *reinterpret_cast<const uintptr_t*>(mconf) == VA_DOF_VT_CLUB_MGR_CONF) {
            int16_t b10k = *reinterpret_cast<const int16_t*>(mconf + 0x24u);
            if (b10k < 0 || b10k > 10000) b10k = *reinterpret_cast<const int16_t*>(mconf + 0x20u);
            out.board_conf_100 = (b10k >= 0 && b10k <= 10000) ? (b10k / 100) : 65;
        } else {
            out.board_conf_100 = 65;
        }
    } else {
        out.club_rep = 4000;
        out.board_conf_100 = 65;
    }

    // STADIUM (CLUB+0x120, fallback TEAM[0]+0x68, STRICT vt == 0x01108EFC!)
    const uint8_t* stad = stad_override ? stad_override : *reinterpret_cast<const uint8_t* const*>(club + 0x120u);
    if ((!dof_is_heap_ptr(stad) || *reinterpret_cast<const uintptr_t*>(stad) != VA_C2_VT_STADIUM) && tm) {
        const uint8_t* st2 = *reinterpret_cast<const uint8_t* const*>(tm + 0x68u);
        if (dof_is_heap_ptr(st2) && *reinterpret_cast<const uintptr_t*>(st2) == VA_C2_VT_STADIUM) stad = st2;
    }
    if (stad && *reinterpret_cast<const uintptr_t*>(stad) == VA_C2_VT_STADIUM) {
        out.has_stadium = true;
        extract_fm_str_utf8(stad + 0x20u, out.stadium_name, sizeof(out.stadium_name));
        if (!out.stadium_name[0]) extract_fm_str_utf8(stad + 0x24u, out.stadium_name, sizeof(out.stadium_name));
        if (!out.stadium_name[0]) extract_fm_str_utf8(stad + 0x1Cu, out.stadium_name, sizeof(out.stadium_name));
        if (!out.stadium_name[0]) snprintf(out.stadium_name, sizeof(out.stadium_name), "%s Arena", out.club_name);
        out.capacity      = *reinterpret_cast<const int32_t*>(stad + 0x34u);
        out.seating       = *reinterpret_cast<const int32_t*>(stad + 0x38u);
        out.used_capacity = *reinterpret_cast<const int32_t*>(stad + 0x3Cu);
        out.expansion_cap = *reinterpret_cast<const int32_t*>(stad + 0x40u);
        if (out.capacity < 500 || out.capacity > 200000) out.capacity = 5000;
        if (out.seating < 0 || out.seating > out.capacity) out.seating = out.capacity;
        if (out.used_capacity <= 0 || out.used_capacity > out.capacity) out.used_capacity = out.capacity;
        if (out.expansion_cap < out.capacity) out.expansion_cap = out.capacity;
        uint8_t sfl       = stad[0x44u];
        out.has_roof      = (sfl & 0x01u) != 0u;
        out.has_heating   = (sfl & 0x02u) != 0u;
        const void* owner = *reinterpret_cast<const void* const*>(stad + 0x48u);
        out.is_rented     = (owner == nullptr);
        out.pitch_len     = *reinterpret_cast<const uint16_t*>(stad + 0x4Eu);
        out.pitch_wid     = *reinterpret_cast<const uint16_t*>(stad + 0x50u);
        if (out.pitch_len < 85u || out.pitch_len > 125u) out.pitch_len = 105u;
        if (out.pitch_wid < 50u || out.pitch_wid > 90u)  out.pitch_wid = 68u;
        uint8_t pc        = stad[0x52u];
        uint8_t sc        = stad[0x53u];
        out.pitch_cond    = (pc <= 100u && pc > 0u) ? pc : 82u;
        out.stadium_cond  = (sc <= 100u && sc > 0u) ? sc : 85u;
    } else {
        out.capacity = 5000; out.seating = 3000; out.used_capacity = 5000; out.expansion_cap = 10000;
        out.pitch_len = 105u; out.pitch_wid = 68u; out.pitch_cond = 80u; out.stadium_cond = 80u;
        snprintf(out.stadium_name, sizeof(out.stadium_name), "%s Ground", out.club_name);
    }

    // Finances (STRICT 0x010EFE14 vtable guard — NEVER read > +0x04 on stub 0x010EF344!)
    const uint8_t* cf = *reinterpret_cast<const uint8_t* const*>(club + 0x118u);
    if (cf) {
        uintptr_t cf_vt = *reinterpret_cast<const uintptr_t*>(cf);
        if (cf_vt == VA_C2_VT_ACTUAL_CF) {
            out.finance_valid   = true;
            out.finance_is_stub = false;
            out.balance_gbp     = *reinterpret_cast<const int32_t*>(cf + 0x04u);
            out.fin_status      = static_cast<int8_t>(cf[0x84u]);
            out.in_admin        = (cf[0x85u] != 0u);
            out.pfa_embargo     = (cf[0x265u] != 0u);
        } else if (cf_vt == VA_C2_VT_STUB_CF) {
            out.finance_valid   = false;
            out.finance_is_stub = true;
            out.balance_gbp     = *reinterpret_cast<const int32_t*>(cf + 0x04u); // Safe +0x04 ONLY!
        }
    }

    // Chairman attributes (CLUB+0xFC) for Manager-mode Board Request evaluation
    out.chair_resources = 10u; out.chair_patience = 10u; out.chair_business = 10u;
    const uint8_t* ch_raw = *reinterpret_cast<const uint8_t* const*>(club + 0xFCu);
    const uint8_t *ch_if = nullptr, *ch_p = nullptr, *ch_np = nullptr;
    if (dof_is_heap_ptr(ch_raw) && dof_resolve_person_layout(ch_raw, &ch_if, &ch_p, nullptr, &ch_np) && dof_is_heap_ptr(ch_np)) {
        const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(ch_np + 0x3Cu);
        if (dof_is_heap_ptr(npd)) {
            auto c20 = [](uint8_t v) -> uint8_t { return (v >= 1u && v <= 20u) ? v : 10u; };
            out.chair_business  = c20(npd[0x1Du]);
            out.chair_patience  = c20(npd[0x25u]);
            out.chair_resources = c20(npd[0x27u]);
        }
    }

    // Staff counts (native getters when running inside live FM 2006!)
    out.physio_count = club[0x114u];
    if (out.physio_count > 30u) out.physio_count = 0u;
    if (allow_live_engine_calls) {
        using ClubU8Fn = uint8_t (__thiscall*)(const void*);
        uint8_t cc = reinterpret_cast<ClubU8Fn>(VA_C2_COACH_COUNT_FN)(club);
        uint8_t sc = reinterpret_cast<ClubU8Fn>(VA_C2_SCOUT_COUNT_FN)(club);
        uint8_t pc = reinterpret_cast<ClubU8Fn>(VA_C2_PHYSIO_COUNT_FN)(club);
        out.coach_count  = (cc <= 40u) ? cc : 0u;
        out.scout_count  = (sc <= 40u) ? sc : 0u;
        out.physio_count = (pc <= 30u) ? pc : out.physio_count;
    }

    // First-team average condition & jadedness (ACTUAL_PLAYER+0x08 / +0x0C)
    out.avg_squad_cond_pct = 95.0f;
    out.avg_squad_jade     = 0;
    if (tm) {
        int16_t sq_n = *reinterpret_cast<const int16_t*>(tm + 0x88u);
        if (sq_n > 0 && sq_n <= 80) {
            const StepArray* sq_arr = reinterpret_cast<const StepArray*>(tm + 0x80u);
            if (dof_is_heap_ptr(sq_arr->data)) {
                double c_sum = 0.0;
                int64_t j_sum = 0;
                int cnt = 0;
                for (int16_t si = 0; si < sq_n; ++si) {
                    const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(const_cast<StepArray*>(sq_arr), si));
                    const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
                    if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr) || !dof_is_heap_ptr(ppl)) continue;
                    int16_t cond = *reinterpret_cast<const int16_t*>(ppl + 0x08u);
                    int16_t jade = *reinterpret_cast<const int16_t*>(ppl + 0x0Cu);
                    if (cond >= 0 && cond <= 10000) { c_sum += static_cast<double>(cond) * 0.01; ++cnt; }
                    if (jade >= -1000 && jade <= 2000) j_sum += jade;
                }
                if (cnt > 0) {
                    out.avg_squad_cond_pct = static_cast<float>(c_sum / cnt);
                    out.avg_squad_jade     = static_cast<int16_t>(j_sum / cnt);
                }
            }
        }
    }

    // Merge persistent sidecar record keyed STRICTLY by CLUB+0x14 DB UID!
    const Campus2ClubRecord* rec = campus2_find_club_rec_const(store, uid);
    if (rec) {
        out.medical_lv       = rec->medical_lv ? rec->medical_lv : campus2_default_medical_lv_pure(out.training_lv);
        out.scouting_lv      = rec->scouting_lv ? rec->scouting_lv : campus2_default_scouting_lv_pure(out.club_rep);
        out.monthly_opex_gbp = rec->monthly_opex_gbp;
        for (int b = 0; b < CAMPUS2_MAX_PARALLEL; ++b) {
            out.builds[b] = rec->builds[b];
            if (out.builds[b].active) out.active_build_count++;
        }
    } else {
        out.medical_lv  = campus2_default_medical_lv_pure(out.training_lv);
        out.scouting_lv = campus2_default_scouting_lv_pure(out.club_rep);
    }
    out.jade_relief_pct    = campus2_jade_relief_pct_pure(out.medical_lv);
    out.coach_limit_bonus  = campus2_coach_slot_bonus_pure(out.training_lv);
    out.physio_limit_bonus = campus2_tier_slot_bonus_pure(out.medical_lv);
    out.scout_limit_bonus  = campus2_tier_slot_bonus_pure(out.scouting_lv);
    out.top_coach_half_stars = (out.is_player_club && g_dof_state.coach.present && g_dof_state.coach.dna.best_training_half_stars > 0u)
                             ? g_dof_state.coach.dna.best_training_half_stars
                             : static_cast<uint8_t>(std::max(2, std::min(10, static_cast<int>(out.training_lv / 2))));
    out.overall_stars      = campus2_compute_overall_stars_pure(out);
    out.club_primary_rgb   = 0x2563EBu;
    out.club_secondary_rgb = 0xE2E8F0u;
    return true;
}

// =============================================================================
// 4. NONLINEAR CAPEX / OPEX / DURATION & 7-ZONE PROJECT ENUMERATION
// =============================================================================
static inline int32_t campus2_facility_upgrade_capex_gbp_pure(uint8_t cur_lv_1_20) {
    // Nonlinear curve centralized in EcoBalCfg (raw GBP; displayed EUR ≈ *4.06)
    return eco_bal_facility_capex_gbp_pure(cur_lv_1_20);
}

static inline int campus2_facility_duration_months_pure(uint8_t cur_lv_1_20) {
    if (cur_lv_1_20 >= 17u) return 9;
    if (cur_lv_1_20 >= 15u) return 7;
    if (cur_lv_1_20 >= 11u) return 6;
    if (cur_lv_1_20 >= 7u)  return 5;
    return 4;
}

static inline int32_t campus2_tier5_capex_gbp_pure(uint8_t cur_lv_1_5, int16_t club_rep) {
    static const int32_t kBase[5] = { 65000, 145000, 320000, 720000, 1400000 };
    int idx = (cur_lv_1_5 >= 1u && cur_lv_1_5 <= 4u) ? static_cast<int>(cur_lv_1_5 - 1u) : 3;
    double rep_s = 0.70 + 0.65 * (static_cast<double>(std::max<int>(1000, club_rep)) / 10000.0);
    int32_t v = static_cast<int32_t>(kBase[idx] * rep_s);
    return (v / 5000) * 5000;
}

static inline int campus2_enumerate_zone_projects_pure(
    const Campus2Snapshot& s, Campus2ZoneId zone, Campus2ProjectSpec out[CAMPUS2_MAX_ZONE_PROJECTS]) {
    memset(out, 0, sizeof(Campus2ProjectSpec) * CAMPUS2_MAX_ZONE_PROJECTS);
    int n = 0;

    auto push = [&](Campus2ProjectType t, bool avail, uint8_t tlv, int32_t tpar,
                    int32_t capex, int32_t opex, int mo,
                    const char* tru, const char* ten, const char* eru, const char* een,
                    const char* bru = "", const char* ben = "") {
        if (n >= CAMPUS2_MAX_ZONE_PROJECTS) return;
        auto& p = out[n++];
        p.type            = t;
        p.zone            = zone;
        p.available       = avail;
        p.target_level    = tlv;
        p.target_param    = tpar;
        p.capex_gbp       = capex;
        p.opex_delta_gbp  = opex;
        p.duration_months = mo;
        p.duration_days   = mo * 30;
        campus2_abs_day_to_ymd_pure(s.cur_abs_day + p.duration_days, &p.est_end_year, &p.est_end_month, &p.est_end_day);
        for (int b = 0; b < CAMPUS2_MAX_PARALLEL; ++b) {
            if (s.builds[b].active && s.builds[b].project_type == t) {
                p.in_progress = true;
                p.available   = false;
            }
        }
        snprintf(p.title_ru,   sizeof(p.title_ru),   "%s", tru);
        snprintf(p.title_en,   sizeof(p.title_en),   "%s", ten);
        snprintf(p.effect_ru,  sizeof(p.effect_ru),  "%s", eru);
        snprintf(p.effect_en,  sizeof(p.effect_en),  "%s", een);
        snprintf(p.blocked_ru, sizeof(p.blocked_ru), "%s", bru);
        snprintf(p.blocked_en, sizeof(p.blocked_en), "%s", ben);
    };

    if (zone == C2Z_STADIUM) {
        // (a) Buy Stadium if leased (owner_club == NULL)
        if (s.is_rented) {
            int32_t buy_cpx = std::max(250000, std::min(15000000, s.capacity * 110));
            buy_cpx = (buy_cpx / 10000) * 10000;
            push(C2P_BUY_STADIUM, true, 1u, 0, buy_cpx, 0, 9,
                 "Выкуп стадиона", "Buy the Stadium",
                 "Стадион перейдёт в собственность клуба.",
                 "The club will own the stadium outright.");
        }
        // (b) Expand Stands up to STADIUM+0x40 expansion_cap
        int32_t room = s.expansion_cap - s.capacity;
        if (room > 200) {
            int32_t step = (s.capacity < 10000) ? 2000 : ((s.capacity < 30000) ? 4500 : 8000);
            if (step > room) step = room;
            int32_t exp_cpx = std::max(180000, static_cast<int32_t>(static_cast<int64_t>(step) * (165 + s.capacity / 240)));
            exp_cpx = (exp_cpx / 10000) * 10000;
            int32_t exp_opx = std::max(1200, step / 2);
            int exp_mo = (step <= 2500) ? 6 : ((step <= 5000) ? 10 : 14);
            char tru[72], ten[72], eru[140], een[140];
            snprintf(tru, sizeof(tru), "Расширение трибун, +%d мест", step);
            snprintf(ten, sizeof(ten), "Expand Stands, +%d seats", step);
            snprintf(eru, sizeof(eru), "Вместимость вырастет с %d до %d (предел %d).", s.capacity, s.capacity + step, s.expansion_cap);
            snprintf(een, sizeof(een), "Capacity will rise from %d to %d (limit %d).", s.capacity, s.capacity + step, s.expansion_cap);
            push(C2P_EXPAND_STANDS, !s.is_rented, 1u, step, exp_cpx, exp_opx, exp_mo, tru, ten, eru, een,
                 s.is_rented ? "Сначала нужно выкупить стадион" : "",
                 s.is_rented ? "The club must buy the stadium first" : "");
        } else {
            push(C2P_EXPAND_STANDS, false, 0u, 0, 0, 0, 0,
                 "Расширение трибун", "Expand Stands",
                 "Стадион расширен до предела.", "The stadium cannot be expanded any further.",
                 "Стадион расширен до предела", "The stadium cannot be expanded any further");
        }
        // (c) Convert Standing to All-Seater
        int32_t stand_diff = s.capacity - s.seating;
        if (stand_diff > 100) {
            int32_t c_cpx = std::max(60000, stand_diff * 55);
            c_cpx = (c_cpx / 5000) * 5000;
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Число сидячих мест вырастет с %d до %d.", s.seating, s.capacity);
            snprintf(een, sizeof(een), "Seats will rise from %d to %d.", s.seating, s.capacity);
            push(C2P_CONVERT_SEATING, !s.is_rented, 1u, stand_diff, c_cpx, std::max(400, stand_diff / 8), 5,
                 "Замена стоячих мест сидячими", "Convert Terraces to Seats", eru, een,
                 s.is_rented ? "Сначала нужно выкупить стадион" : "",
                 s.is_rented ? "The club must buy the stadium first" : "");
        }
        // (d) Install Roof (STADIUM+0x44 bit 0)
        if (!s.has_roof) {
            int32_t r_cpx = std::max(140000, s.capacity * 48);
            r_cpx = (r_cpx / 5000) * 5000;
            push(C2P_INSTALL_ROOF, !s.is_rented, 1u, 0, r_cpx, std::max(800, s.capacity / 15), 6,
                 "Крыша над трибунами", "Roof Over the Stands",
                 "Трибуны будут защищены от дождя и снега.",
                 "Supporters will be protected from the weather.",
                 s.is_rented ? "Сначала нужно выкупить стадион" : "",
                 s.is_rented ? "The club must buy the stadium first" : "");
        }
        // (e) Refurbish Stands (STADIUM+0x53 -> 100%)
        if (s.stadium_cond < 96u) {
            int32_t rep_cpx = std::max(45000, ((100 - static_cast<int>(s.stadium_cond)) * std::max(4000, s.capacity)) / 80);
            rep_cpx = (rep_cpx / 5000) * 5000;
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Состояние трибун улучшится с %u%% до 100%%.", static_cast<unsigned>(s.stadium_cond));
            snprintf(een, sizeof(een), "The condition of the stands will rise from %u%% to 100%%.", static_cast<unsigned>(s.stadium_cond));
            push(C2P_REPAIR_STANDS, true, 100u, 0, rep_cpx, 0, 3,
                 "Капитальный ремонт трибун", "Refurbish Stands", eru, een);
        }
    } else if (zone == C2Z_PITCH) {
        // (a) Relay Pitch (1 month, STADIUM+0x52 -> 100%)
        int32_t rl_cpx = std::max(30000, static_cast<int32_t>(30000 + s.club_rep * 10));
        rl_cpx = (rl_cpx / 5000) * 5000;
        char eru[140], een[140];
        snprintf(eru, sizeof(eru), "Состояние газона улучшится с %u%% до 100%%.", static_cast<unsigned>(s.pitch_cond));
        snprintf(een, sizeof(een), "The condition of the pitch will rise from %u%% to 100%%.", static_cast<unsigned>(s.pitch_cond));
        push(C2P_RELAY_PITCH, s.pitch_cond < 98u, 100u, 0, rl_cpx, 0, 1,
             "Перестилка газона", "Relay the Pitch", eru, een,
             s.pitch_cond >= 98u ? "Газон в отличном состоянии" : "",
             s.pitch_cond >= 98u ? "The pitch is in excellent condition" : "");

        // (b) Undersoil Heating (3-4 months, STADIUM+0x44 bit 1)
        if (!s.has_heating) {
            int32_t ht_cpx = std::max(110000, static_cast<int32_t>(95000 + s.club_rep * 22));
            ht_cpx = (ht_cpx / 5000) * 5000;
            push(C2P_INSTALL_HEATING, true, 1u, 0, ht_cpx, 2200, 4,
                 "Подогрев газона", "Undersoil Heating",
                 "Поле не будет промерзать, зимние матчи не придётся переносить.",
                 "Matches will no longer be postponed because of a frozen pitch.");
        } else {
            push(C2P_INSTALL_HEATING, false, 1u, 0, 0, 0, 0,
                 "Подогрев газона", "Undersoil Heating",
                 "Поле уже с подогревом.", "The pitch already has undersoil heating.",
                 "Уже установлен", "Already installed");
        }
    } else if (zone == C2Z_TRAINING) {
        if (s.training_lv < 20u) {
            uint8_t nlv = static_cast<uint8_t>(s.training_lv + 1u);
            int32_t cpx = campus2_facility_upgrade_capex_gbp_pure(s.training_lv);
            int32_t opx = std::max(1200, cpx / 110);
            int mo      = campus2_facility_duration_months_pure(s.training_lv);
            int next_b  = static_cast<int>(campus2_coach_slot_bonus_pure(nlv)) - static_cast<int>(s.coach_limit_bonus);
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Сейчас: %s (%u), станет: %s (%u)%s",
                     campus2_facility_desc(s.training_lv, true), static_cast<unsigned>(s.training_lv),
                     campus2_facility_desc(nlv, true), static_cast<unsigned>(nlv),
                     next_b > 0 ? ", плюс место тренера" : ", игроки растут быстрее");
            snprintf(een, sizeof(een), "Now: %s (%u). After the work: %s (%u)%s",
                     campus2_facility_desc(s.training_lv, false), static_cast<unsigned>(s.training_lv),
                     campus2_facility_desc(nlv, false), static_cast<unsigned>(nlv),
                     next_b > 0 ? ", one more coach place" : ", players improve faster");
            push(C2P_UPGRADE_TRAINING, true, nlv, 0, cpx, opx, mo,
                 "Улучшить тренировочную базу", "Improve Training Facilities", eru, een);
        } else {
            push(C2P_UPGRADE_TRAINING, false, 20u, 0, 0, 0, 0,
                 "Улучшить тренировочную базу", "Improve Training Facilities",
                 "Лучшей базы уже не построить.", "The training facilities are already state of the art.",
                 "Высший уровень достигнут", "The highest level has been reached");
        }
    } else if (zone == C2Z_ACADEMY) {
        if (s.youth_lv < 20u) {
            uint8_t nlv = static_cast<uint8_t>(s.youth_lv + 1u);
            int32_t cpx = static_cast<int32_t>(campus2_facility_upgrade_capex_gbp_pure(s.youth_lv) * 0.90);
            cpx = (cpx / 5000) * 5000;
            int32_t opx = std::max(1000, cpx / 120);
            int mo      = campus2_facility_duration_months_pure(s.youth_lv);
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Сейчас: %s (%u), станет: %s (%u), юниоры сильнее.",
                     campus2_facility_desc(s.youth_lv, true), static_cast<unsigned>(s.youth_lv),
                     campus2_facility_desc(nlv, true), static_cast<unsigned>(nlv));
            snprintf(een, sizeof(een), "Now: %s (%u). After the work: %s (%u), better young players every year.",
                     campus2_facility_desc(s.youth_lv, false), static_cast<unsigned>(s.youth_lv),
                     campus2_facility_desc(nlv, false), static_cast<unsigned>(nlv));
            push(C2P_UPGRADE_YOUTH, true, nlv, 0, cpx, opx, mo,
                 "Улучшить молодёжную базу", "Improve Youth Facilities", eru, een);
        } else {
            push(C2P_UPGRADE_YOUTH, false, 20u, 0, 0, 0, 0,
                 "Улучшить молодёжную базу", "Improve Youth Facilities",
                 "Лучшей молодёжной базы уже не построить.", "The youth facilities are already state of the art.",
                 "Высший уровень достигнут", "The highest level has been reached");
        }
        if (!s.has_academy) {
            bool can_open = (s.youth_lv >= 10u);
            int32_t ac_cpx = std::max(280000, static_cast<int32_t>(260000 + s.club_rep * 45));
            ac_cpx = (ac_cpx / 5000) * 5000;
            push(C2P_OPEN_ACADEMY, can_open, 1u, 0, ac_cpx, 4500, 6,
                 "Открыть академию", "Establish a Youth Academy",
                 "У клуба появится собственная молодёжная академия.",
                 "The club will have a youth academy of its own.",
                 can_open ? "" : "Молодёжная база должна быть не ниже уровня 10",
                 can_open ? "" : "Youth facilities must be at level 10 or higher");
        }
    } else if (zone == C2Z_MEDICAL) {
        if (s.medical_lv < 5u) {
            uint8_t nlv = static_cast<uint8_t>(s.medical_lv + 1u);
            int32_t cpx = campus2_tier5_capex_gbp_pure(s.medical_lv, s.club_rep);
            int32_t opx = std::max(1400, cpx / 95);
            int mo      = 3 + static_cast<int>(s.medical_lv >= 3u ? 2 : (s.medical_lv >= 2u ? 1 : 0));
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Уровень с %u до %u, ускорение восстановления с %d%% до %d%%. Плюс место врача.",
                     static_cast<unsigned>(s.medical_lv), static_cast<unsigned>(nlv),
                     campus2_jade_relief_pct_pure(s.medical_lv), campus2_jade_relief_pct_pure(nlv));
            snprintf(een, sizeof(een), "From level %u to %u. Faster recovery: from %d%% to %d%%. One more physio place.",
                     static_cast<unsigned>(s.medical_lv), static_cast<unsigned>(nlv),
                     campus2_jade_relief_pct_pure(s.medical_lv), campus2_jade_relief_pct_pure(nlv));
            push(C2P_UPGRADE_MEDICAL, true, nlv, 0, cpx, opx, mo,
                 "Расширить медицинский центр", "Expand Medical Center", eru, een);
        } else {
            push(C2P_UPGRADE_MEDICAL, false, 5u, 0, 0, 0, 0,
                 "Расширить медицинский центр", "Expand Medical Center",
                 "Лучшего медицинского центра уже не построить.",
                 "The medical center is already the best available.",
                 "Высший уровень достигнут", "The highest level has been reached");
        }
    } else if (zone == C2Z_SCOUTING) {
        if (s.scouting_lv < 5u) {
            uint8_t nlv = static_cast<uint8_t>(s.scouting_lv + 1u);
            int32_t cpx = campus2_tier5_capex_gbp_pure(s.scouting_lv, s.club_rep);
            int32_t opx = std::max(1600, cpx / 90);
            int mo      = 3 + static_cast<int>(s.scouting_lv >= 3u ? 3 : (s.scouting_lv >= 2u ? 1 : 0));
            char eru[140], een[140];
            snprintf(eru, sizeof(eru), "Сейчас: %s, станет: %s. Плюс место скаута.",
                     campus2_scout_tier_name(s.scouting_lv, true), campus2_scout_tier_name(nlv, true));
            snprintf(een, sizeof(een), "Scouting range: from %s to %s, one more scout place.",
                     campus2_scout_tier_name(s.scouting_lv, false), campus2_scout_tier_name(nlv, false));
            push(C2P_UPGRADE_SCOUTING, true, nlv, 0, cpx, opx, mo,
                 "Расширить скаутскую сеть", "Expand Scouting Network", eru, een);
        } else {
            push(C2P_UPGRADE_SCOUTING, false, 5u, 0, 0, 0, 0,
                 "Расширить скаутскую сеть", "Expand Scouting Network",
                 "Скауты клуба уже работают по всему миру.",
                 "The club already scouts the whole world.",
                 "Высший уровень достигнут", "The highest level has been reached");
        }
    }
    return n;
}

// =============================================================================
// 5. ANTI-ARCADE BOARD APPROVAL, ATOMIC START & GAME_DATE COMPLETION ENGINE
// =============================================================================
static inline int32_t campus2_safe_balance_floor_gbp_pure(int16_t club_rep) {
    return eco_bal_safe_reserve_gbp_pure(club_rep);
}

static inline Campus2BoardEval campus2_eval_start_request_pure(
    const Campus2Snapshot& s, const Campus2ProjectSpec& proj,
    uint8_t career_mode, int32_t board_reject_cd_day) {
    Campus2BoardEval ev{};
    if (s.is_readonly_foreign) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Чужим клубом управлять нельзя.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "You are not in charge of this club.");
        return ev;
    }
    if (!proj.available || proj.in_progress) {
        if (proj.in_progress) {
            snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Строительство уже идёт.");
            snprintf(ev.reason_en, sizeof(ev.reason_en), "Construction is already under way.");
        } else {
            snprintf(ev.reason_ru, sizeof(ev.reason_ru), "%s", proj.blocked_ru[0] ? proj.blocked_ru : "Проект сейчас недоступен.");
            snprintf(ev.reason_en, sizeof(ev.reason_en), "%s", proj.blocked_en[0] ? proj.blocked_en : "This project is not available.");
        }
        return ev;
    }
    if (s.active_build_count >= CAMPUS2_MAX_PARALLEL) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Клуб уже ведёт две стройки одновременно.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club already has two projects under way.");
        return ev;
    }
    if (!s.finance_valid) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Лига клуба неактивна, строить нельзя.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club plays in an inactive league.");
        return ev;
    }
    if (s.in_admin) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Клуб находится под внешним управлением.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club is in administration.");
        return ev;
    }
    if (s.pfa_embargo) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "На клуб наложено финансовое эмбарго.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club is under a financial embargo.");
        return ev;
    }
    int32_t floor_gbp = campus2_safe_balance_floor_gbp_pure(s.club_rep);
    if (s.balance_gbp - proj.capex_gbp < floor_gbp) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "На счету клуба недостаточно средств.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club cannot afford this at the moment.");
        return ev;
    }
    if (career_mode == 0u && board_reject_cd_day > s.cur_abs_day) {
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Совет недавно отказал. Повторить можно через %d дн.",
                 board_reject_cd_day - s.cur_abs_day);
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The board declined recently. Ask again in %d days.",
                 board_reject_cd_day - s.cur_abs_day);
        return ev;
    }

    ev.allowed_financially = true;
    if (career_mode != 0u) {
        // Dir. of Football / Club Owner: direct execution within budget!
        ev.chance_pct = 100;
        snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Средства позволяют начать строительство.");
        snprintf(ev.reason_en, sizeof(ev.reason_en), "The club can afford to start construction.");
        return ev;
    }

    // Manager Mode: honest Board Request probability from Board Confidence + Balance Margin + Chairman Attributes!
    double ratio = (s.balance_gbp > 0) ? (static_cast<double>(proj.capex_gbp) / static_cast<double>(s.balance_gbp)) : 1.0;
    int ch = 36 + (s.board_conf_100 - 50) / 2
                + (static_cast<int>(s.chair_resources) - 10) * 3
                + (static_cast<int>(s.chair_business)  - 10) * 2
                + (static_cast<int>(s.chair_patience)  - 10);
    if (ratio > 0.65) ch -= 26;
    else if (ratio > 0.40) ch -= 12;
    else if (ratio < 0.20) ch += 12;
    if (ch < 5) ch = 5;
    if (ch > 95) ch = 95;
    ev.chance_pct = ch;
    snprintf(ev.reason_ru, sizeof(ev.reason_ru), "Вероятность согласия совета: %d%%", ch);
    snprintf(ev.reason_en, sizeof(ev.reason_en), "Chance of board approval: %d%%", ch);
    return ev;
}

static inline bool campus2_start_build_pure(
    Campus2Store& store, const Campus2Snapshot& snap, const Campus2ProjectSpec& proj,
    uint8_t career_mode, uint8_t* live_cf_ptr, uint32_t roll_0_99,
    char* out_msg_ru, size_t cap_ru, char* out_msg_en, size_t cap_en) {
    auto set_msg = [&](const char* ru, const char* en) {
        if (out_msg_ru && cap_ru) snprintf(out_msg_ru, cap_ru, "%s", ru);
        if (out_msg_en && cap_en) snprintf(out_msg_en, cap_en, "%s", en);
    };
    Campus2ClubRecord* rec = campus2_get_or_create_club_rec(store, snap.club_uid, snap.training_lv, snap.club_rep);
    if (!rec) { set_msg("Клуб не найден.", "Club not found."); return false; }

    Campus2BoardEval ev = campus2_eval_start_request_pure(snap, proj, career_mode, rec->board_reject_cd_day);
    if (!ev.allowed_financially) { set_msg(ev.reason_ru, ev.reason_en); return false; }

    // CRITICAL VTABLE GUARD before atomic CAPEX deduction!
    if (!live_cf_ptr || *reinterpret_cast<const uintptr_t*>(live_cf_ptr) != VA_C2_VT_ACTUAL_CF) {
        set_msg("Финансы клуба недоступны.", "Club finances are not available.");
        return false;
    }

    if (career_mode == 0u && static_cast<int>(roll_0_99 % 100u) >= ev.chance_pct) {
        rec->board_reject_cd_day = snap.cur_abs_day + 45;
        set_msg("Совет директоров отклонил запрос.",
                "The board has turned down your request.");
        return false;
    }

    int slot = -1;
    for (int i = 0; i < CAMPUS2_MAX_PARALLEL; ++i) if (!rec->builds[i].active) { slot = i; break; }
    if (slot < 0) { set_msg("Клуб уже ведёт две стройки одновременно.", "The club already has two projects under way."); return false; }

    // Atomic saturating CAPEX deduction from ACTUAL_CLUB_FINANCE+0x04 + all 3 Ground Maintenance (+0x0C) ledgers!
    if (!eco_bal_cf_add_saturating_pure(live_cf_ptr, -static_cast<int64_t>(proj.capex_gbp))) {
        set_msg("Финансы клуба недоступны.", "Club finances are not available.");
        return false;
    }
    eco_bal_post_finrec_delta_pure(live_cf_ptr, 0x0Cu, static_cast<int64_t>(proj.capex_gbp));

    auto& bo = rec->builds[slot];
    memset(&bo, 0, sizeof(bo));
    bo.active         = true;
    bo.zone_id        = static_cast<uint8_t>(proj.zone);
    bo.project_type   = static_cast<uint8_t>(proj.type);
    bo.target_level   = proj.target_level;
    bo.target_param   = proj.target_param;
    bo.capex_gbp      = proj.capex_gbp;
    bo.opex_delta_gbp = proj.opex_delta_gbp;
    bo.start_abs_day  = snap.cur_abs_day;
    bo.end_abs_day    = snap.cur_abs_day + proj.duration_days;
    campus2_fill_build_labels_pure(bo);

    char mru[180], men[180];
    snprintf(mru, sizeof(mru), "Строительство начато: %s, окончание %02u.%02u.%d",
             bo.label_ru, static_cast<unsigned>(bo.end_day), static_cast<unsigned>(bo.end_month), static_cast<int>(bo.end_year));
    snprintf(men, sizeof(men), "Construction has started: %s, due %02u.%02u.%d",
             bo.label_en, static_cast<unsigned>(bo.end_day), static_cast<unsigned>(bo.end_month), static_cast<int>(bo.end_year));
    set_msg(mru, men);
    return true;
}

static inline int16_t campus2_trim_jadedness_pure(int16_t raw_jade, uint8_t med_lv) {
    if (med_lv < 1u || raw_jade <= EcoBalCfg::MED_JADE_SAFE_FLOOR || raw_jade > 1500) return raw_jade;
    int pct = campus2_jade_relief_pct_pure(med_lv);
    int16_t cut = static_cast<int16_t>((raw_jade * pct) / 100);
    if (cut < 1) cut = 1;
    int16_t nj = static_cast<int16_t>(raw_jade - cut);
    return (nj < EcoBalCfg::MED_JADE_SAFE_FLOOR) ? EcoBalCfg::MED_JADE_SAFE_FLOOR : nj;
}

// Tick active constructions strictly by GAME_DATE + apply completed upgrades directly to native FM 2006 memory!
static inline int campus2_tick_club_game_date_pure(
    Campus2ClubRecord& rec, int32_t cur_abs_day,
    uint8_t* club_ptr, uint8_t* stad_ptr, uint8_t* cf_ptr, uint8_t* team_ptr,
    char* out_done_ru = nullptr, size_t cap_ru = 0,
    char* out_done_en = nullptr, size_t cap_en = 0) {
    bool club_ok = (club_ptr != nullptr && *reinterpret_cast<const uintptr_t*>(club_ptr) == VA_C2_VT_CLUB);
    bool stad_ok = (stad_ptr != nullptr && *reinterpret_cast<const uintptr_t*>(stad_ptr) == VA_C2_VT_STADIUM);
    bool cf_ok   = (cf_ptr   != nullptr && *reinterpret_cast<const uintptr_t*>(cf_ptr)   == VA_C2_VT_ACTUAL_CF);

    int completed = 0;
    for (int i = 0; i < CAMPUS2_MAX_PARALLEL; ++i) {
        auto& b = rec.builds[i];
        if (!b.active || cur_abs_day < b.end_abs_day) continue;

        // Real native mutation on completion!
        switch (b.project_type) {
            case C2P_BUY_STADIUM:
                if (stad_ok && club_ok) *reinterpret_cast<void**>(stad_ptr + 0x48u) = club_ptr;
                break;
            case C2P_EXPAND_STANDS:
                if (stad_ok) {
                    int32_t cap = *reinterpret_cast<int32_t*>(stad_ptr + 0x34u);
                    int32_t sea = *reinterpret_cast<int32_t*>(stad_ptr + 0x38u);
                    int32_t usd = *reinterpret_cast<int32_t*>(stad_ptr + 0x3Cu);
                    int32_t exp = *reinterpret_cast<int32_t*>(stad_ptr + 0x40u);
                    int32_t ncap = cap + b.target_param;
                    if (exp > cap && ncap > exp) ncap = exp;
                    int32_t delta = ncap - cap;
                    if (delta > 0) {
                        *reinterpret_cast<int32_t*>(stad_ptr + 0x34u) = ncap;
                        *reinterpret_cast<int32_t*>(stad_ptr + 0x38u) = std::min(ncap, sea + delta);
                        *reinterpret_cast<int32_t*>(stad_ptr + 0x3Cu) = std::min(ncap, usd + delta);
                    }
                }
                break;
            case C2P_CONVERT_SEATING:
                if (stad_ok) {
                    int32_t cap = *reinterpret_cast<int32_t*>(stad_ptr + 0x34u);
                    *reinterpret_cast<int32_t*>(stad_ptr + 0x38u) = cap;
                }
                break;
            case C2P_INSTALL_ROOF:
                if (stad_ok) stad_ptr[0x44u] |= 0x01u;
                break;
            case C2P_REPAIR_STANDS:
                if (stad_ok) stad_ptr[0x53u] = 100u;
                break;
            case C2P_RELAY_PITCH:
                if (stad_ok) stad_ptr[0x52u] = 100u;
                break;
            case C2P_INSTALL_HEATING:
                if (stad_ok) stad_ptr[0x44u] |= 0x02u;
                break;
            case C2P_UPGRADE_TRAINING:
                if (club_ok) {
                    uint8_t cur = club_ptr[0xEBu];
                    uint8_t nlv = (cur < 20u) ? static_cast<uint8_t>(cur + 1u) : 20u;
                    club_ptr[0xEBu] = nlv;
                    if (club_ptr[0xE0u] < nlv) club_ptr[0xE0u] = nlv; // Syncs native 0x00A28A10 rating!
                }
                break;
            case C2P_UPGRADE_YOUTH:
                if (club_ok) {
                    uint8_t cur = club_ptr[0xE1u];
                    club_ptr[0xE1u] = (cur < 20u) ? static_cast<uint8_t>(cur + 1u) : 20u;
                }
                break;
            case C2P_OPEN_ACADEMY:
                if (club_ok) club_ptr[0xECu] |= 0x02u;
                break;
            case C2P_UPGRADE_MEDICAL:
                if (rec.medical_lv < 5u) rec.medical_lv++;
                break;
            case C2P_UPGRADE_SCOUTING:
                if (rec.scouting_lv < 5u) rec.scouting_lv++;
                break;
            default:
                break;
        }
        rec.monthly_opex_gbp = std::min<int32_t>(EcoBalCfg::OPEX_MONTHLY_MAX_GBP, rec.monthly_opex_gbp + b.opex_delta_gbp);
        rec.builds_archived++;
        rec.capex_archived_gbp = eco_bal_add_i64_saturating(rec.capex_archived_gbp, b.capex_gbp, 0LL, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
        int16_t done_y = static_cast<int16_t>(era_start_year()); uint8_t done_m = 7, done_d = 1;
        campus2_abs_day_to_ymd_pure(cur_abs_day, &done_y, &done_m, &done_d);
        rec.last_invest_year = done_y;
        rec.years_no_invest  = 0;
        if (out_done_ru && cap_ru) snprintf(out_done_ru, cap_ru, "Строительство завершено: %s", b.label_ru);
        if (out_done_en && cap_en) snprintf(out_done_en, cap_en, "Construction completed: %s", b.label_en);
        b.active = false;
        ++completed;
    }

    // Monthly Progressive OPEX deduction (strictly under 0x010EFE14 guard + saturating clamp!)
    int16_t cy = static_cast<int16_t>(era_start_year()); uint8_t cm = 7, cd = 1;
    campus2_abs_day_to_ymd_pure(cur_abs_day, &cy, &cm, &cd);
    int32_t mkey = static_cast<int32_t>(cy) * 12 + static_cast<int32_t>(cm);
    if (rec.last_opex_mkey == 0) {
        rec.last_opex_mkey = mkey;
    } else if (mkey > rec.last_opex_mkey && cf_ok) {
        int32_t months = std::min(12, mkey - rec.last_opex_mkey);
        rec.last_opex_mkey = mkey;
        int32_t prog_opex = 0;
        if (club_ok) {
            int32_t scap = stad_ok ? *reinterpret_cast<const int32_t*>(stad_ptr + 0x34u) : 8000;
            bool roof = stad_ok && ((stad_ptr[0x44u] & 0x01u) != 0u);
            bool heat = stad_ok && ((stad_ptr[0x44u] & 0x02u) != 0u);
            int16_t crep = 4500;
            if (team_ptr) {
                int16_t trp = *reinterpret_cast<const int16_t*>(team_ptr + 0x6Cu);
                if (trp >= 1 && trp <= 10000) crep = trp;
            }
            prog_opex = eco_bal_progressive_monthly_opex_gbp_pure(
                club_ptr[0xEBu], club_ptr[0xE1u], rec.medical_lv, rec.scouting_lv, scap, roof, heat, crep);
        }
        int32_t eff_mo_opex = std::max(rec.monthly_opex_gbp, prog_opex);
        if (eff_mo_opex > 0) {
            int64_t opex_tot = static_cast<int64_t>(eff_mo_opex) * static_cast<int64_t>(months);
            eco_bal_cf_add_saturating_pure(cf_ptr, -opex_tot);
            eco_bal_post_finrec_delta_pure(cf_ptr, 0x0Cu, opex_tot); // Native Ground Maintenance (+0x0C across all 3 ledgers!)
        }
    }

    // Annual Infrastructure Wear & Elite Technology Obsolescence (idempotent per summer!)
    if (rec.last_aging_year == 0) {
        rec.last_aging_year = cy;
        if (rec.last_invest_year == 0) rec.last_invest_year = cy;
    } else if (cm >= 6u && cy > rec.last_aging_year) {
        int32_t dyrs = std::min<int32_t>(5, cy - rec.last_aging_year);
        rec.last_aging_year = cy;
        for (int32_t yi = 0; yi < dyrs; ++yi) {
            if (rec.last_invest_year < cy) rec.years_no_invest++;
            bool strain = cf_ok && (*reinterpret_cast<const int32_t*>(cf_ptr + 0x04u) < 0);
            int yni_tmp = static_cast<int>(rec.years_no_invest);
            eco_bal_apply_annual_aging_pure(club_ok ? club_ptr : nullptr, stad_ok ? stad_ptr : nullptr,
                                            yni_tmp, strain, &yni_tmp);
            rec.years_no_invest = static_cast<int16_t>(yni_tmp);
        }
    }

    // Soft non-arcade Medical Wing recovery: trims 5%..15% of positive squad Jadedness (+0x0C) once per 7 game days!
    // (NEVER touches injuries or disables injury probability!)
    if (team_ptr && rec.medical_lv >= 1u && cur_abs_day >= rec.last_jade_abs_day + 7) {
        rec.last_jade_abs_day = cur_abs_day;
        int16_t sq_n = *reinterpret_cast<const int16_t*>(team_ptr + 0x88u);
        if (sq_n > 0 && sq_n <= 80) {
            StepArray* sq_arr = reinterpret_cast<StepArray*>(team_ptr + 0x80u);
            if (dof_is_heap_ptr(sq_arr->data)) {
                for (int16_t si = 0; si < sq_n; ++si) {
                    uint8_t* po = reinterpret_cast<uint8_t*>(get_array_elem(sq_arr, si));
                    const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
                    if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr) || !dof_is_heap_ptr(ppl)) continue;
                    int16_t* p_jade = reinterpret_cast<int16_t*>(const_cast<uint8_t*>(ppl) + 0x0Cu);
                    *p_jade = campus2_trim_jadedness_pure(*p_jade, rec.medical_lv);
                }
            }
        }
    }
    return completed;
}

// =============================================================================
// 6. OPT-IN ENGINE HOOKS: STAFF LIMITS (0x0088BC5F/D51/E4D) & SCOUTING RANGE
//    (0x0055E3B0 / 0x0055EAC0) — Strictly gated by Campus active state!
// =============================================================================
using C2ClubCountFn    = uint8_t (__thiscall*)(void* club);
using C2ScoutPopMenuFn = void    (__thiscall*)(void* dlg, void* menu);
static C2ScoutPopMenuFn g_orig_c2_scout_regions = nullptr;
static C2ScoutPopMenuFn g_orig_c2_scout_nations = nullptr;

static inline bool campus2_is_module_active_for_hooks();

static uint8_t __fastcall hook_c2_staff_limit_coach_cnt(void* club, void* /*edx*/) {
    uint8_t raw = reinterpret_cast<C2ClubCountFn>(VA_C2_COACH_COUNT_FN)(club);
    if (!campus2_is_module_active_for_hooks() || !dof_is_heap_ptr(club)) return raw;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    if (*reinterpret_cast<const uintptr_t*>(cb) != VA_C2_VT_CLUB) return raw;
    uint8_t bonus = campus2_coach_slot_bonus_pure(cb[0xEBu]);
    return (raw > bonus) ? static_cast<uint8_t>(raw - bonus) : 0u;
}

static uint8_t __fastcall hook_c2_staff_limit_scout_cnt(void* club, void* /*edx*/) {
    uint8_t raw = reinterpret_cast<C2ClubCountFn>(VA_C2_SCOUT_COUNT_FN)(club);
    if (!campus2_is_module_active_for_hooks() || !dof_is_heap_ptr(club)) return raw;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    if (*reinterpret_cast<const uintptr_t*>(cb) != VA_C2_VT_CLUB) return raw;
    int32_t cuid = *reinterpret_cast<const int32_t*>(cb + 0x14u);
    const auto* rec = campus2_find_club_rec_const(g_c2.store, cuid);
    uint8_t slv = rec ? rec->scouting_lv : 1u;
    uint8_t bonus = campus2_tier_slot_bonus_pure(slv);
    return (raw > bonus) ? static_cast<uint8_t>(raw - bonus) : 0u;
}

static uint8_t __fastcall hook_c2_staff_limit_physio_cnt(void* club, void* /*edx*/) {
    uint8_t raw = reinterpret_cast<C2ClubCountFn>(VA_C2_PHYSIO_COUNT_FN)(club);
    if (!campus2_is_module_active_for_hooks() || !dof_is_heap_ptr(club)) return raw;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    if (*reinterpret_cast<const uintptr_t*>(cb) != VA_C2_VT_CLUB) return raw;
    int32_t cuid = *reinterpret_cast<const int32_t*>(cb + 0x14u);
    const auto* rec = campus2_find_club_rec_const(g_c2.store, cuid);
    uint8_t mlv = rec ? rec->medical_lv : 1u;
    uint8_t bonus = campus2_tier_slot_bonus_pure(mlv);
    return (raw > bonus) ? static_cast<uint8_t>(raw - bonus) : 0u;
}

// Pure scouting range allow-rule by Scouting Hub level (1=Local..5=Elite)
static inline bool campus2_scout_allows_region_tier_pure(uint8_t scout_lv, bool same_continent, int region_idx) {
    if (scout_lv >= 4u) return true;            // Global / Elite: all world regions
    if (scout_lv == 3u) return same_continent;  // Continental: all regions on own continent
    if (scout_lv == 2u) return same_continent && (region_idx < 10); // Regional
    return false;                               // Local: home nation only (regions unlock at Lv 2!)
}

static void __fastcall hook_c2_scout_regions(void* dlg, void* /*edx*/, void* menu) {
    if (!g_orig_c2_scout_regions) return;
    if (!campus2_is_module_active_for_hooks() || g_c2.active_scout_tier >= 4) {
        g_orig_c2_scout_regions(dlg, menu);
        return;
    }
    if (g_c2.active_scout_tier <= 1) {
        // Local Scouting Hub (Lv 1): regions unlock when upgrading Scouting Hub to Lv 2 (Regional)!
        return;
    }
    g_orig_c2_scout_regions(dlg, menu);
}

static void __fastcall hook_c2_scout_nations(void* dlg, void* /*edx*/, void* menu) {
    if (!g_orig_c2_scout_nations) return;
    g_orig_c2_scout_nations(dlg, menu);
}

static inline void campus2_ensure_hooks_installed() {
    if (g_c2.hooks_installed || g_orig_ir_mc_tick == nullptr) return;
    g_c2.hooks_installed = true;

    auto patch_rel_call = [](uintptr_t site, uintptr_t expected_target, void* hook_fn) -> bool {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(site);
        if (p[0] != 0xE8u) return false;
        int32_t cur_rel = *reinterpret_cast<const int32_t*>(p + 1);
        if (site + 5u + static_cast<uintptr_t>(cur_rel) != expected_target) return false;
        uint8_t buf[5];
        buf[0] = 0xE8u;
        int32_t nrel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(hook_fn) - (site + 5u));
        memcpy(buf + 1, &nrel, 4);
        patch_code_bytes(site, buf, 5);
        return true;
    };

    bool ok_c = patch_rel_call(VA_C2_STAFF_LIM_COACH,  VA_C2_COACH_COUNT_FN,  reinterpret_cast<void*>(&hook_c2_staff_limit_coach_cnt));
    bool ok_s = patch_rel_call(VA_C2_STAFF_LIM_SCOUT,  VA_C2_SCOUT_COUNT_FN,  reinterpret_cast<void*>(&hook_c2_staff_limit_scout_cnt));
    bool ok_p = patch_rel_call(VA_C2_STAFF_LIM_PHYSIO, VA_C2_PHYSIO_COUNT_FN, reinterpret_cast<void*>(&hook_c2_staff_limit_physio_cnt));

    static const uint8_t exp_sd[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    g_orig_c2_scout_regions = reinterpret_cast<C2ScoutPopMenuFn>(
        install_hook(VA_C2_SCOUT_REGIONS_FN, exp_sd, sizeof(exp_sd), reinterpret_cast<void*>(&hook_c2_scout_regions), true));
    g_orig_c2_scout_nations = reinterpret_cast<C2ScoutPopMenuFn>(
        install_hook(VA_C2_SCOUT_NATIONS_FN, exp_sd, sizeof(exp_sd), reinterpret_cast<void*>(&hook_c2_scout_nations), true));

    log_newgame_diag("CAMPUS2_HOOKS: staff_lim(coach=%d scout=%d physio=%d) scout_dlg(reg=%d nat=%d)",
                     ok_c ? 1 : 0, ok_s ? 1 : 0, ok_p ? 1 : 0,
                     g_orig_c2_scout_regions ? 1 : 0, g_orig_c2_scout_nations ? 1 : 0);
}

// =============================================================================
// 7. CLUB CAMPUS SCREEN: SITE PLAN + PROJECTS (native panel, tables and buttons)
// =============================================================================
static inline D2D1_COLOR_F c2_rgba(float r, float g, float b, float a = 1.0f) {
    return D2D1::ColorF(r, g, b, a);
}
static inline D2D1_COLOR_F c2_hex(uint32_t rgb, float a = 1.0f) {
    return D2D1::ColorF(((rgb >> 16) & 0xFFu) / 255.f, ((rgb >> 8) & 0xFFu) / 255.f, (rgb & 0xFFu) / 255.f, a);
}

// The plan is laid out once in a 1000 x 760 sheet and scaled as a whole, so proportions
// are the same at every resolution. Lots touch the roads: there is no unused ground.
static constexpr float C2_SHEET_W = 1000.f, C2_SHEET_H = 760.f;
static const float kC2Lots[CAMPUS2_ZONE_COUNT][4] = {
    {  14.f,  14.f, 566.f, 446.f },   // stadium
    { 0.f, 0.f, 0.f, 0.f },           // main pitch (inside the bowl)
    { 598.f,  14.f, 986.f, 446.f },   // training ground
    { 598.f, 482.f, 986.f, 746.f },   // youth academy
    { 250.f, 482.f, 402.f, 746.f },   // medical center
    { 414.f, 482.f, 566.f, 746.f },   // scouting center
    {  14.f, 482.f, 238.f, 746.f },   // club offices
};

struct C2Sheet {
    FmUi* u; float ox, oy, k;
    D2D1_RECT_F rc(float l, float t, float r, float b) const { return fmui_rc(ox + l * k, oy + t * k, ox + r * k, oy + b * k); }
    float x(float v) const { return ox + v * k; }
    float y(float v) const { return oy + v * k; }
    void fill(float l, float t, float r, float b, uint32_t rgb, float a = 1.f) const { fmui_fill(*u, rc(l, t, r, b), rgb, a); }
    void box(float l, float t, float r, float b, uint32_t rgb, float a, float w = 1.f) const {
        D2D1_COLOR_F c = fmui_rgb(rgb, a); D2D1_RECT_F q = rc(l, t, r, b);
        u->br->SetColor(&c); u->rt->DrawRectangle(&q, u->br, w, nullptr);
    }
    void line(float x0, float y0, float x1, float y1, uint32_t rgb, float a, float w = 1.f) const { fmui_line(*u, x(x0), y(y0), x(x1), y(y1), rgb, a, w); }
    void dot(float cx, float cy, float r, uint32_t rgb, float a) const {
        D2D1_COLOR_F c = fmui_rgb(rgb, a); D2D1_ELLIPSE e = D2D1::Ellipse(fmui_pt(x(cx), y(cy)), r * k, r * k);
        u->br->SetColor(&c); u->rt->FillEllipse(&e, u->br);
    }
    void ring(float cx, float cy, float r, uint32_t rgb, float a, float w = 1.f) const {
        D2D1_COLOR_F c = fmui_rgb(rgb, a); D2D1_ELLIPSE e = D2D1::Ellipse(fmui_pt(x(cx), y(cy)), r * k, r * k);
        u->br->SetColor(&c); u->rt->DrawEllipse(&e, u->br, w, nullptr);
    }
    void rfill(float l, float t, float r, float b, float rad, uint32_t rgb, float a = 1.f) const {
        D2D1_COLOR_F c = fmui_rgb(rgb, a); D2D1_ROUNDED_RECT q{ rc(l, t, r, b), rad * k, rad * k };
        u->br->SetColor(&c); u->rt->FillRoundedRectangle(&q, u->br);
    }
    void rbox(float l, float t, float r, float b, float rad, uint32_t rgb, float a, float w = 1.f) const {
        D2D1_COLOR_F c = fmui_rgb(rgb, a); D2D1_ROUNDED_RECT q{ rc(l, t, r, b), rad * k, rad * k };
        u->br->SetColor(&c); u->rt->DrawRoundedRectangle(&q, u->br, w, nullptr);
    }
};

static inline uint32_t c2_mix(uint32_t a, uint32_t b, float t) {
    uint32_t o = 0u;
    for (int s = 0; s < 24; s += 8) {
        float v = static_cast<float>((a >> s) & 0xFFu) * (1.f - t) + static_cast<float>((b >> s) & 0xFFu) * t;
        o |= static_cast<uint32_t>(v + 0.5f) << s;
    }
    return o;
}

static inline C2Sheet campus2_sheet_for(FmUi& u, const D2D1_RECT_F& canvas) {
    float cw = canvas.right - canvas.left, ch = canvas.bottom - canvas.top;
    float k = std::min(cw / C2_SHEET_W, ch / C2_SHEET_H);
    return C2Sheet{ &u, canvas.left + (cw - C2_SHEET_W * k) * 0.5f, canvas.top + (ch - C2_SHEET_H * k) * 0.5f, k };
}

// Bowl size follows the real capacity: about 0.62 of the lot for a 2,000 ground, full size from 80,000.
static inline float campus2_bowl_scale(int capacity) {
    float c = static_cast<float>(capacity < 1000 ? 1000 : capacity);
    float t = logf(c / 2000.f) / logf(40.f);
    return 0.62f + 0.38f * (t < 0.f ? 0.f : (t > 1.f ? 1.f : t));
}

// Half sizes of the pitch on the plan; a smaller ground is drawn from closer up.
static inline void campus2_pitch_half(int capacity, float* hw, float* hh) {
    const float z = 1.f - campus2_bowl_scale(capacity);
    *hw = 105.f + 92.f * z; *hh = *hw * 68.f / 105.f;
}

static inline void campus2_compute_cad_zone_rects(const C2Sheet& s, int capacity, D2D1_RECT_F out_rc[CAMPUS2_ZONE_COUNT]) {
    for (int z = 0; z < CAMPUS2_ZONE_COUNT; ++z) out_rc[z] = s.rc(kC2Lots[z][0], kC2Lots[z][1], kC2Lots[z][2], kC2Lots[z][3]);
    float pw, ph;
    campus2_pitch_half(capacity, &pw, &ph);
    out_rc[C2Z_PITCH] = s.rc(290.f - pw, 236.f - ph, 290.f + pw, 236.f + ph);
}

static void campus2_draw_trees(const C2Sheet& s, float x0, float y0, float x1, float y1, int n) {
    for (int i = 0; i < n; ++i) {
        float t = (n > 1) ? static_cast<float>(i) / (n - 1) : 0.5f;
        float x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t, r = 5.4f + ((i * 7) % 3) * 0.9f;
        s.dot(x + 1.6f, y + 2.f, r, 0x000000u, 0.28f);
        s.dot(x, y, r, 0x2E5B44u, 0.95f);
        s.dot(x - r * 0.25f, y - r * 0.3f, r * 0.55f, 0x4A7F5Eu, 0.75f);
    }
}

static void campus2_draw_field(const C2Sheet& s, float l, float t, float r, float b, float quality, bool detailed) {
    const uint32_t a = c2_mix(0x55663Bu, 0x2F6B3Fu, quality), c = c2_mix(0x5E7042u, 0x377848u, quality);
    s.fill(l - 3.f, t - 3.f, r + 3.f, b + 3.f, c2_mix(a, 0x000000u, 0.25f));
    const int n = detailed ? 10 : 6;
    for (int i = 0; i < n; ++i) s.fill(l + (r - l) * i / n, t, l + (r - l) * (i + 1) / n, b, (i & 1) ? a : c);
    const float la = detailed ? 0.85f : 0.55f, w = (r - l), h = (b - t), mx = (l + r) * 0.5f, my = (t + b) * 0.5f;
    s.box(l, t, r, b, 0xEAF2ECu, la);
    s.line(mx, t, mx, b, 0xEAF2ECu, la);
    s.ring(mx, my, h * 0.135f, 0xEAF2ECu, la);
    s.box(l, my - h * 0.30f, l + w * 0.157f, my + h * 0.30f, 0xEAF2ECu, la);
    s.box(r - w * 0.157f, my - h * 0.30f, r, my + h * 0.30f, 0xEAF2ECu, la);
    if (!detailed) return;
    s.box(l, my - h * 0.135f, l + w * 0.052f, my + h * 0.135f, 0xEAF2ECu, la);
    s.box(r - w * 0.052f, my - h * 0.135f, r, my + h * 0.135f, 0xEAF2ECu, la);
    s.dot(mx, my, 1.6f, 0xEAF2ECu, la);
    s.dot(l + w * 0.105f, my, 1.2f, 0xEAF2ECu, la);
    s.dot(r - w * 0.105f, my, 1.2f, 0xEAF2ECu, la);
}

// Point on a rounded rectangle for t in 0..1; the same t gives matching points on nested outlines.
static D2D1_POINT_2F campus2_rr_point(float cx, float cy, float hw, float hh, float rad, float t) {
    const float kPi = 3.14159265f;
    float seg = t * 8.f; int i = static_cast<int>(seg) & 7; float f = seg - static_cast<int>(seg);
    const float ix = hw - rad, iy = hh - rad;
    switch (i) {
        case 0: return fmui_pt(cx - ix + 2.f * ix * f, cy - hh);
        case 1: { float a = -kPi * 0.5f + f * kPi * 0.5f; return fmui_pt(cx + ix + cosf(a) * rad, cy - iy + sinf(a) * rad); }
        case 2: return fmui_pt(cx + hw, cy - iy + 2.f * iy * f);
        case 3: { float a = f * kPi * 0.5f; return fmui_pt(cx + ix + cosf(a) * rad, cy + iy + sinf(a) * rad); }
        case 4: return fmui_pt(cx + ix - 2.f * ix * f, cy + hh);
        case 5: { float a = kPi * 0.5f + f * kPi * 0.5f; return fmui_pt(cx - ix + cosf(a) * rad, cy + iy + sinf(a) * rad); }
        case 6: return fmui_pt(cx - hw, cy + iy - 2.f * iy * f);
        default:{ float a = kPi + f * kPi * 0.5f; return fmui_pt(cx - ix + cosf(a) * rad, cy - iy + sinf(a) * rad); }
    }
}

static void campus2_draw_stadium(const C2Sheet& s, const Campus2Snapshot& st) {
    const float cx = 290.f, cy = 236.f, ks = campus2_bowl_scale(st.capacity);
    float pw, ph;
    campus2_pitch_half(st.capacity, &pw, &ph);
    const uint32_t club = st.club_primary_rgb ? st.club_primary_rgb : 0x35618Fu;
    const uint32_t seat_a = c2_mix(club, 0x2A3B4Eu, 0.42f), seat_b = c2_mix(club, 0x415870u, 0.55f), concrete = 0x3B4C5Fu;
    const float quality = st.pitch_cond / 100.f;
    const int tier = (st.capacity >= 55000) ? 4 : ((st.capacity >= 25000) ? 3 : ((st.capacity >= 5000) ? 2 : 1));

    // Paved surroundings with a walkway, gates and trees in the corners
    s.fill(20.f, 40.f, 560.f, 420.f, 0x2A3949u);
    s.rbox(28.f, 46.f, 552.f, 414.f, 40.f, 0x6D8299u, 0.30f);
    s.rbox(34.f, 52.f, 546.f, 408.f, 36.f, 0x6D8299u, 0.18f);
    for (int k = 0; k < 4; ++k) {
        const float gx = (k & 1) ? 1.f : -1.f, gy = (k & 2) ? 1.f : -1.f;
        campus2_draw_trees(s, cx + gx * 258.f, cy + gy * 168.f, cx + gx * 206.f, cy + gy * 176.f, 5);
        campus2_draw_trees(s, cx + gx * 258.f, cy + gy * 148.f, cx + gx * 252.f, cy + gy * 110.f, 3);
    }

    const float ihw = pw + 13.f, ihh = ph + 12.f;                             // first row of seats
    const float grow = tier == 1 ? 0.52f : 1.f;
    const float ohw = std::min(244.f, ihw + 134.f * ks * grow), ohh = std::min(176.f, ihh + 110.f * ks * grow);
    if (tier <= 2) {
        // Separate stands: main stand (north), opposite stand, and two ends when the ground has them
        struct Stand { float l, t, r, b; int side; bool on; };
        const float d1 = ohh - ihh, d2 = ohw - ihw;
        const Stand sd[4] = {
            { cx - ihw + 4.f, cy - ihh - d1, cx + ihw - 4.f, cy - ihh, 0, true },
            { cx - ihw + (tier == 1 ? 34.f : 4.f), cy + ihh, cx + ihw - (tier == 1 ? 34.f : 4.f), cy + ihh + d1 * 0.86f, 1, true },
            { cx - ihw - d2 * 0.8f, cy - ihh + 6.f, cx - ihw, cy + ihh - 6.f, 2, tier == 2 },
            { cx + ihw, cy - ihh + 6.f, cx + ihw + d2 * 0.8f, cy + ihh - 6.f, 3, tier == 2 },
        };
        for (const Stand& q : sd) {
            if (!q.on) { campus2_draw_trees(s, (q.l + q.r) * 0.5f, q.t + 14.f, (q.l + q.r) * 0.5f, q.b - 14.f, 6); continue; }
            s.fill(q.l + 4.f, q.t + 5.f, q.r + 4.f, q.b + 5.f, 0x000000u, 0.32f);
            s.fill(q.l, q.t, q.r, q.b, concrete);
            const bool hz = q.side < 2;
            const int rows = 7;
            for (int i = 0; i < rows; ++i) {                                    // seat rows
                float a = (i + 0.18f) / rows, b = (i + 0.82f) / rows;
                uint32_t c = (i & 1) ? seat_b : seat_a;
                if (hz) s.fill(q.l + 3.f, q.t + (q.b - q.t) * a, q.r - 3.f, q.t + (q.b - q.t) * b, c);
                else    s.fill(q.l + (q.r - q.l) * a, q.t + 3.f, q.l + (q.r - q.l) * b, q.b - 3.f, c);
            }
            for (int i = 1; i < 6; ++i) {                                       // stairs
                float f = i / 6.f;
                if (hz) s.line(q.l + (q.r - q.l) * f, q.t, q.l + (q.r - q.l) * f, q.b, 0xC3D0DDu, 0.45f);
                else    s.line(q.l, q.t + (q.b - q.t) * f, q.r, q.t + (q.b - q.t) * f, 0xC3D0DDu, 0.45f);
            }
            if (q.side == 0 || st.has_roof) {                                   // canopy over the back rows
                float rl = q.l, rt = q.t, rr = q.r, rb = q.b;
                if (q.side == 0) rb = q.t + (q.b - q.t) * 0.55f; else if (q.side == 1) rt = q.b - (q.b - q.t) * 0.55f;
                else if (q.side == 2) rr = q.l + (q.r - q.l) * 0.55f; else rl = q.r - (q.r - q.l) * 0.55f;
                s.fill(rl - 3.f, rt - 3.f, rr + 3.f, rb, 0x93A7BBu, 0.92f);
                const int beams = 9;
                for (int i = 0; i <= beams; ++i) {
                    float f = static_cast<float>(i) / beams;
                    if (hz) s.line(rl - 3.f + (rr - rl + 6.f) * f, rt - 3.f, rl - 3.f + (rr - rl + 6.f) * f, rb, 0x5C7085u, 0.55f);
                    else    s.line(rl - 3.f, rt - 3.f + (rb - rt + 6.f) * f, rr + 3.f, rt - 3.f + (rb - rt + 6.f) * f, 0x5C7085u, 0.55f);
                }
                s.box(rl - 3.f, rt - 3.f, rr + 3.f, rb, 0xD5DFE9u, 0.6f);
            } else s.box(q.l, q.t, q.r, q.b, 0x9FB2C6u, 0.5f);
        }
        const float fx = ihw + d2 * (tier == 2 ? 0.55f : 0.35f), fy = ihh + d1 * 0.5f;
        for (int i = 0; i < 4; ++i) {                                           // floodlight masts
            float mx = cx + ((i & 1) ? fx : -fx), my = cy + ((i & 2) ? fy : -fy);
            s.dot(mx, my, 10.f, 0xFFF4C8u, 0.10f); s.dot(mx, my, 3.6f, 0xE9EEF4u, 0.95f);
        }
    } else {
        // Continuous bowl: nested tiers, stairs, concourse rings and a canopy
        const float rad_o = (tier == 4) ? 150.f : 96.f, rad_i = 22.f;
        s.rfill(cx - ohw + 5.f, cy - ohh + 7.f, cx + ohw + 5.f, cy + ohh + 7.f, rad_o, 0x000000u, 0.35f);
        s.rfill(cx - ohw, cy - ohh, cx + ohw, cy + ohh, rad_o, concrete);
        const int tiers = (tier == 4) ? 3 : 2, rows = (tier == 4) ? 5 : 6;
        for (int i = tiers * rows - 1; i >= 0; --i) {
            float f = (i + 1 + 0.35f * (i / rows)) / (tiers * rows + 0.35f * tiers + 0.6f);
            float hw = ihw + (ohw - 6.f - ihw) * f, hh = ihh + (ohh - 6.f - ihh) * f, r = rad_i + (rad_o - 6.f - rad_i) * f;
            s.rfill(cx - hw, cy - hh, cx + hw, cy + hh, r, (i % rows == rows - 1) ? 0x51647Au : ((i & 1) ? seat_b : seat_a));
        }
        const int n = (tier == 4) ? 72 : 56;
        for (int i = 0; i < n; ++i) {                                           // stairs between the blocks
            float t = (i + 0.5f) / n;
            D2D1_POINT_2F a = campus2_rr_point(cx, cy, ihw, ihh, rad_i, t), b = campus2_rr_point(cx, cy, ohw - 6.f, ohh - 6.f, rad_o - 6.f, t);
            s.line(a.x, a.y, b.x, b.y, 0xC3D0DDu, 0.28f);
        }
        // Canopy: complete ring with the roof fitted, main stand only without it
        const float cf = 0.60f, chw = ihw + (ohw - ihw) * cf, chh = ihh + (ohh - ihh) * cf, cr = rad_i + (rad_o - rad_i) * cf;
        const int beams = (tier == 4) ? 64 : 48;
        for (int i = 0; i < beams; ++i) {
            float t0 = static_cast<float>(i) / beams, t1 = static_cast<float>(i + 1) / beams;
            if (!st.has_roof && !(t0 < 0.125f)) continue;
            D2D1_POINT_2F p0 = campus2_rr_point(cx, cy, ohw + 3.f, ohh + 3.f, rad_o + 3.f, t0), p1 = campus2_rr_point(cx, cy, ohw + 3.f, ohh + 3.f, rad_o + 3.f, t1);
            D2D1_POINT_2F q0 = campus2_rr_point(cx, cy, chw, chh, cr, t0), q1 = campus2_rr_point(cx, cy, chw, chh, cr, t1);
            const int steps = 9;
            for (int j = 0; j <= steps; ++j) {                                  // thin strips keep the seats visible underneath
                float f = static_cast<float>(j) / steps;
                s.line(q0.x + (p0.x - q0.x) * f, q0.y + (p0.y - q0.y) * f, q1.x + (p1.x - q1.x) * f, q1.y + (p1.y - q1.y) * f,
                       0xA9BBCDu, 0.62f, std::max(1.f, (ohh - chh) / steps * s.k + 0.6f));
            }
            s.line(p0.x, p0.y, q0.x, q0.y, 0x5C7085u, 0.55f);
        }
        if (st.has_roof) s.rbox(cx - chw, cy - chh, cx + chw, cy + chh, cr, 0xE4ECF4u, 0.75f, 1.4f);
        s.rbox(cx - ohw - 3.f, cy - ohh - 3.f, cx + ohw + 3.f, cy + ohh + 3.f, rad_o + 3.f, 0xD5DFE9u, 0.55f, 1.2f);
    }
    s.rfill(cx - ihw, cy - ihh, cx + ihw, cy + ihh, 14.f, 0x2B4A38u);           // surround
    campus2_draw_field(s, cx - pw, cy - ph, cx + pw, cy + ph, quality, true);
    s.fill(cx - pw - 4.f, cy - ph * 0.13f, cx - pw, cy + ph * 0.13f, 0xF2F6FAu, 0.55f);
    s.fill(cx + pw, cy - ph * 0.13f, cx + pw + 4.f, cy + ph * 0.13f, 0xF2F6FAu, 0.55f);
    s.fill(cx - 26.f, cy - ihh + 3.f, cx - 6.f, cy - ihh + 8.f, 0xD5DFE9u, 0.7f);  // dugouts
    s.fill(cx + 6.f, cy - ihh + 3.f, cx + 26.f, cy - ihh + 8.f, 0xD5DFE9u, 0.7f);
}

// Flat-roofed block seen from above, with a parapet, a lit side and roof plant.
static void campus2_draw_block(const C2Sheet& s, float l, float t, float r, float b, uint32_t roof, int plant = 1) {
    s.fill(l + 5.f, t + 6.f, r + 5.f, b + 6.f, 0x000000u, 0.32f);
    s.fill(l, t, r, b, c2_mix(roof, 0x000000u, 0.25f));
    s.fill(l + 2.5f, t + 2.5f, r - 2.5f, b - 2.5f, roof);
    s.line(l, t, r, t, 0xFFFFFFu, 0.30f); s.line(l, t, l, b, 0xFFFFFFu, 0.22f);
    for (int i = 0; i < plant; ++i) {
        float px = l + (r - l) * (0.22f + 0.30f * i), py = t + (b - t) * 0.32f;
        if (px + 13.f > r - 4.f) break;
        s.fill(px + 1.5f, py + 2.f, px + 12.5f, py + 9.f, 0x000000u, 0.25f);
        s.fill(px, py, px + 11.f, py + 7.f, 0xB4C2D0u, 0.85f);
    }
}
static void campus2_draw_glass(const C2Sheet& s, float l, float t, float r, float b) {
    s.fill(l, t, r, b, 0x7FB2D8u, 0.75f);
    for (float x = l + 7.f; x < r - 2.f; x += 7.f) s.line(x, t, x, b, 0x24384Cu, 0.6f);
    s.box(l, t, r, b, 0xD8E8F4u, 0.6f);
}

static void campus2_draw_training(const C2Sheet& s, uint8_t lv) {
    const int pitches = (lv >= 16u) ? 6 : ((lv >= 11u) ? 4 : ((lv >= 6u) ? 3 : 2));
    const bool hall = lv >= 15u;
    const float q = 0.45f + lv / 40.f;
    for (int i = 0; i < 6; ++i) {
        float l = 612.f + (i & 1) * 186.f, t = 74.f + (i / 2) * 114.f, r = l + 172.f, b = t + 102.f;
        if (hall && i == 5) {                                                    // indoor hall
            s.fill(l + 5.f, t + 7.f, r + 5.f, b + 7.f, 0x000000u, 0.32f);
            for (int g = 0; g < 8; ++g) s.fill(l + (r - l) * g / 8.f, t, l + (r - l) * (g + 1) / 8.f, b, (g & 1) ? 0x9DB0C3u : 0xB5C5D5u);
            s.line(l, (t + b) * 0.5f, r, (t + b) * 0.5f, 0x5C7085u, 0.7f);
            s.box(l, t, r, b, 0xE4ECF4u, 0.6f);
        } else if (i < pitches) campus2_draw_field(s, l, t, r, b, q, false);
        else {                                                                   // open ground until the next level
            s.fill(l, t, r, b, 0x33513Eu, 0.55f);
            campus2_draw_trees(s, l + 16.f, t + 18.f, r - 16.f, t + 18.f, 7);
            campus2_draw_trees(s, l + 26.f, b - 18.f, r - 26.f, b - 18.f, 6);
        }
    }
    campus2_draw_block(s, 612.f, 40.f, 612.f + 90.f + lv * 6.f, 64.f, 0x5B6F84u, 3);
    campus2_draw_glass(s, 616.f, 57.f, 612.f + 84.f + lv * 6.f, 62.f);
}

static void campus2_draw_academy(const C2Sheet& s, uint8_t lv, bool open) {
    const int pitches = (lv >= 16u) ? 4 : ((lv >= 8u) ? 3 : 2);
    const float q = 0.40f + lv / 40.f;
    for (int i = 0; i < 4; ++i) {
        float l = 716.f + (i & 1) * 134.f, t = 520.f + (i / 2) * 110.f, r = l + 122.f, b = t + 98.f;
        if (i < pitches) campus2_draw_field(s, l, t, r, b, q, false);
        else { s.fill(l, t, r, b, 0x33513Eu, 0.55f); campus2_draw_trees(s, l + 16.f, t + 24.f, r - 16.f, t + 24.f, 5); campus2_draw_trees(s, l + 22.f, b - 24.f, r - 22.f, b - 24.f, 4); }
    }
    const float h = 60.f + lv * 6.f;
    campus2_draw_block(s, 612.f, 524.f, 698.f, 524.f + h, open ? 0x5B6F84u : 0x46566Au, 2);
    campus2_draw_glass(s, 690.f, 532.f, 696.f, 516.f + h);
    s.fill(648.f, 482.f, 662.f, 524.f, 0x3A4754u);
    campus2_draw_trees(s, 616.f, 706.f, 694.f, 706.f, 6);
}

static void campus2_draw_medical(const C2Sheet& s, uint8_t lv) {
    campus2_draw_block(s, 264.f, 540.f, 356.f, 612.f, 0x70859Bu, 0);
    if (lv >= 2u) campus2_draw_block(s, 264.f, 612.f, 304.f, 672.f, 0x66798Eu, 1);
    if (lv >= 3u) { s.rfill(314.f, 624.f, 388.f, 660.f, 6.f, 0xD5DFE9u, 0.9f); s.rfill(318.f, 628.f, 384.f, 656.f, 5.f, 0x4F9BC4u, 1.f);
                    for (int i = 1; i < 4; ++i) s.line(318.f, 628.f + i * 7.f, 384.f, 628.f + i * 7.f, 0xFFFFFFu, 0.35f); }
    if (lv >= 4u) campus2_draw_block(s, 356.f, 540.f, 390.f, 612.f, 0x66798Eu, 1);
    if (lv >= 5u) { s.dot(352.f, 698.f, 22.f, 0x51647Au, 1.f); s.ring(352.f, 698.f, 18.f, 0xF2F6FAu, 0.9f, 1.4f);
                    s.fill(344.f, 688.f, 347.f, 708.f, 0xF2F6FAu, 0.95f); s.fill(357.f, 688.f, 360.f, 708.f, 0xF2F6FAu, 0.95f); s.fill(347.f, 696.5f, 357.f, 699.5f, 0xF2F6FAu, 0.95f); }
    s.fill(296.f, 556.f, 324.f, 596.f, 0xF2F6FAu, 0.f);
    s.fill(303.f, 558.f, 317.f, 594.f, 0xF2F6FAu, 0.95f); s.fill(292.f, 569.f, 328.f, 583.f, 0xF2F6FAu, 0.95f);   // roof cross
    s.fill(306.f, 561.f, 314.f, 591.f, 0xC8313Au, 1.f);   s.fill(295.f, 572.f, 325.f, 580.f, 0xC8313Au, 1.f);
    s.fill(302.f, 482.f, 318.f, 540.f, 0x3A4754u);
    campus2_draw_trees(s, 262.f, 510.f, 290.f, 510.f, 3); campus2_draw_trees(s, 334.f, 510.f, 390.f, 510.f, 5);
    if (lv < 5u) campus2_draw_trees(s, 268.f, 704.f, 388.f, 704.f, 8);
    if (lv < 3u) campus2_draw_trees(s, 322.f, 684.f, 388.f, 640.f, 6);
}

static void campus2_draw_scouting(const C2Sheet& s, uint8_t lv) {
    campus2_draw_block(s, 428.f, 540.f, 504.f, 606.f, 0x70859Bu, 1);
    if (lv >= 2u) campus2_draw_block(s, 504.f, 556.f, 552.f, 606.f, 0x66798Eu, 1);
    if (lv >= 3u) campus2_draw_block(s, 428.f, 606.f, 468.f, 668.f, 0x66798Eu, 1);
    if (lv >= 4u) campus2_draw_block(s, 512.f, 606.f, 552.f, 668.f, 0x66798Eu, 1);
    campus2_draw_glass(s, 470.f, 598.f, 504.f, 605.f);
    if (lv >= 5u) { campus2_draw_block(s, 468.f, 640.f, 512.f, 668.f, 0x5B6F84u, 1); }
    s.dot(452.f, 566.f, 14.f, 0x000000u, 0.25f); s.dot(450.f, 563.f, 13.f, 0xD5DFE9u, 0.95f);                      // dish
    s.ring(450.f, 563.f, 8.f, 0x7E93A8u, 0.9f); s.line(450.f, 563.f, 459.f, 555.f, 0x4B5D70u, 1.f, 1.4f); s.dot(459.f, 555.f, 2.f, 0x4B5D70u, 1.f);
    s.fill(478.f, 482.f, 494.f, 540.f, 0x3A4754u);
    campus2_draw_trees(s, 426.f, 510.f, 464.f, 510.f, 4); campus2_draw_trees(s, 510.f, 510.f, 554.f, 510.f, 4);
    campus2_draw_trees(s, 432.f, 704.f, 550.f, 704.f, 8);
    if (lv < 4u) campus2_draw_trees(s, 520.f, 682.f, 552.f, 640.f, 5);
}

static void campus2_draw_offices(const C2Sheet& s, uint32_t club_rgb) {
    const uint32_t club = club_rgb ? club_rgb : 0x35618Fu;
    s.fill(118.f, 482.f, 134.f, 540.f, 0x3A4754u);
    campus2_draw_trees(s, 34.f, 510.f, 106.f, 510.f, 6); campus2_draw_trees(s, 146.f, 510.f, 218.f, 510.f, 6);
    campus2_draw_block(s, 30.f, 540.f, 222.f, 586.f, 0x70859Bu, 3);
    campus2_draw_block(s, 30.f, 586.f, 72.f, 646.f, 0x66798Eu, 1);
    campus2_draw_block(s, 180.f, 586.f, 222.f, 646.f, 0x66798Eu, 1);
    campus2_draw_glass(s, 76.f, 578.f, 176.f, 586.f);
    s.fill(104.f, 586.f, 148.f, 602.f, club, 0.95f); s.box(104.f, 586.f, 148.f, 602.f, 0xF2F6FAu, 0.55f);              // entrance in club colours
    s.dot(126.f, 628.f, 13.f, 0x54708Bu, 1.f); s.dot(126.f, 628.f, 9.f, 0x3E7F5Au, 1.f);                              // roundabout
    s.fill(30.f, 656.f, 222.f, 720.f, 0x26333Fu, 1.f);                                                                // car park
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i <= 12; ++i) s.line(34.f + i * 15.3f, 659.f + row * 36.f, 34.f + i * 15.3f, 681.f + row * 36.f, 0xC3D0DDu, 0.45f);
    static const uint32_t kCar[6] = { 0xB9C4CFu, 0x7A2E35u, 0x2F4F73u, 0xD9DEE4u, 0x3B3F45u, 0x6F7F56u };
    for (int i = 0; i < 24; ++i) {
        if ((i * 5 + 3) % 7 < 3) continue;
        float cx = 37.f + (i % 12) * 15.3f, cy = 662.f + (i / 12) * 36.f;
        s.rfill(cx, cy, cx + 9.f, cy + 17.f, 2.f, kCar[(i * 5) % 6], 0.95f);
        s.fill(cx + 1.5f, cy + 5.f, cx + 7.5f, cy + 8.f, 0x16202Bu, 0.75f);
    }
}

static void campus2_draw_roads(const C2Sheet& s) {
    s.rfill(0.f, 0.f, C2_SHEET_W, C2_SHEET_H, 10.f, 0x1C2A36u);                  // site
    for (float g = 40.f; g < C2_SHEET_W; g += 40.f) s.line(g, 0.f, g, C2_SHEET_H, 0x9FB8D2u, 0.05f);
    for (float g = 40.f; g < C2_SHEET_H; g += 40.f) s.line(0.f, g, C2_SHEET_W, g, 0x9FB8D2u, 0.05f);
    s.fill(0.f, 450.f, C2_SHEET_W, 478.f, 0x3A4754u); s.fill(570.f, 0.f, 594.f, 450.f, 0x3A4754u);
    s.fill(570.f, 478.f, 594.f, C2_SHEET_H, 0x3A4754u);
    for (float x = 8.f; x + 13.f < C2_SHEET_W; x += 26.f) if (x < 556.f || x > 594.f) s.fill(x, 463.2f, x + 13.f, 464.8f, 0xE4ECF4u, 0.55f);
    for (float y = 8.f; y + 13.f < C2_SHEET_H; y += 26.f) if (y < 436.f || y > 480.f) s.fill(581.2f, y, 582.8f, y + 13.f, 0xE4ECF4u, 0.55f);
    s.dot(582.f, 464.f, 19.f, 0x3A4754u, 1.f); s.dot(582.f, 464.f, 9.f, 0x3E7F5Au, 1.f); s.ring(582.f, 464.f, 9.f, 0xE4ECF4u, 0.6f);
}

static inline void campus2_draw_amber_hatch(const C2Sheet& s, const D2D1_RECT_F& rc) {
    FmUi& u = *s.u;
    u.rt->PushAxisAlignedClip(&rc, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    fmui_fill(u, rc, 0x3A2A0Cu, 0.20f);
    const float h = rc.bottom - rc.top;
    for (float d = rc.left - h; d < rc.right; d += 11.f) fmui_line(u, d, rc.bottom, d + h, rc.top, u.c->warn, 0.30f, 1.4f);
    u.rt->PopAxisAlignedClip();
}

// Short names for the plan, where a lot can be less than 90 px wide.
static const char* campus2_plan_title(uint8_t z, bool ru) {
    if (z == C2Z_MEDICAL)  return ru ? "Медцентр" : "Medical";
    if (z == C2Z_SCOUTING) return ru ? "Скаутинг" : "Scouting";
    return campus2_zone_title(z, ru);
}

static const char* campus2_level_text(uint8_t lv, uint8_t max, bool ru, char* buf, size_t cap) {
    snprintf(buf, cap, ru ? "Уровень %u из %u" : "Level %u of %u", static_cast<unsigned>(lv), static_cast<unsigned>(max));
    return buf;
}

// Site plan with seven selectable lots.
static void campus2_draw_site_plan(FmUi& u, const D2D1_RECT_F& canvas) {
    const auto& st = g_c2.snap;
    const bool ru = u.ru;
    C2Sheet s = campus2_sheet_for(u, canvas);
    campus2_compute_cad_zone_rects(s, st.capacity, g_c2.rc_zones);
    campus2_draw_roads(s);

    static const uint8_t kOrder[6] = { C2Z_STADIUM, C2Z_TRAINING, C2Z_ACADEMY, C2Z_MEDICAL, C2Z_SCOUTING, C2Z_HQ };
    for (uint8_t z : kOrder) {
        const float* q = kC2Lots[z];
        s.fill(q[0], q[1], q[2], q[3], (z == C2Z_STADIUM || z == C2Z_HQ) ? 0x233242u : 0x24382Fu);
    }
    campus2_draw_stadium(s, st);
    campus2_draw_training(s, st.training_lv);
    campus2_draw_academy(s, st.youth_lv, st.has_academy);
    campus2_draw_medical(s, st.medical_lv);
    campus2_draw_scouting(s, st.scouting_lv);
    campus2_draw_offices(s, st.club_primary_rgb);

    char sub[CAMPUS2_ZONE_COUNT][64] = {};
    snprintf(sub[C2Z_STADIUM], 64, ru ? "Вместимость %d" : "Capacity %d", st.capacity);
    snprintf(sub[C2Z_PITCH], 64, "%u%%", static_cast<unsigned>(st.pitch_cond));
    snprintf(sub[C2Z_TRAINING], 64, "%s", campus2_facility_desc(st.training_lv, ru));
    snprintf(sub[C2Z_ACADEMY], 64, "%s", st.has_academy ? campus2_facility_desc(st.youth_lv, ru) : (ru ? "Не открыта" : "Not established"));
    campus2_level_text(st.medical_lv, 5u, ru, sub[C2Z_MEDICAL], 64);
    campus2_level_text(st.scouting_lv, 5u, ru, sub[C2Z_SCOUTING], 64);
    snprintf(sub[C2Z_HQ], 64, "%s", campus2_pro_status_name(st.pro_status, ru));

    for (int z = 0; z < CAMPUS2_ZONE_COUNT; ++z) {
        const D2D1_RECT_F& r = g_c2.rc_zones[z];
        const bool sel = (g_c2.selected_zone == z), hot = (g_c2.hovered_zone == z);
        const Campus2BuildOrder* job = campus2_active_build_for_zone(st.builds, static_cast<uint8_t>(z));
        if (job && job->active) campus2_draw_amber_hatch(s, r);
        if (z == C2Z_STADIUM || z == C2Z_PITCH) { if (sel || hot) { D2D1_COLOR_F c = fmui_rgb(sel ? u.c->value : u.c->text, sel ? 0.8f : 0.4f); u.br->SetColor(&c); u.rt->DrawRectangle(&r, u.br, 1.f, nullptr); } }
        else {
            if (sel || hot) fmui_fill(u, r, 0x3A78B8u, sel ? 0.16f : 0.08f);
            D2D1_COLOR_F c = fmui_rgb(sel ? u.c->value : 0x9FB2C6u, sel ? 0.8f : (hot ? 0.45f : 0.22f));
            u.br->SetColor(&c); u.rt->DrawRectangle(&r, u.br, 1.f, nullptr);
        }
        if (z == C2Z_PITCH) continue;
        // Caption on the lot: name, then the one figure that matters
        fmui_fill(u, fmui_rc(r.left + 1.f, r.top + 1.f, r.right - 1.f, r.top + 18.f), 0x0E1722u, 0.62f);
        fmui_fill(u, fmui_rc(r.left + 1.f, r.bottom - 18.f, r.right - 1.f, r.bottom - 1.f), 0x0E1722u, 0.62f);
        fmui_text(u, campus2_plan_title(static_cast<uint8_t>(z), ru), fmui_rc(r.left + 5.f, r.top, r.right - 4.f, r.top + 18.f), FF_12, sel ? u.c->value : u.c->text, FA_L);
        fmui_text(u, sub[z], fmui_rc(r.left + 5.f, r.bottom - 19.f, r.right - 5.f, r.bottom - 2.f), FF_12, u.c->text, FA_L, 0.9f);
        if (job && job->active) {
            char b[48];
            const int done = campus2_build_progress_pct_pure(*job, st.cur_abs_day);
            snprintf(b, sizeof(b), "%d%%  %02u.%02u.%d", done, static_cast<unsigned>(job->end_day), static_cast<unsigned>(job->end_month), static_cast<int>(job->end_year));
            float w = fmui_text_width(u, b, FF_12) + 12.f;
            if (fmui_text_width(u, campus2_plan_title(static_cast<uint8_t>(z), ru), FF_12) + w + 14.f <= r.right - r.left) {
                // Room in the name line: progress runs along its lower edge and nothing on the plan is covered
                fmui_text(u, b, fmui_rc(r.right - w - 4.f, r.top, r.right - 5.f, r.top + 18.f), FF_12, u.c->warn, FA_R);
                fmui_fill(u, fmui_rc(r.left + 1.f, r.top + 18.f, r.right - 1.f, r.top + 20.f), 0x0E1722u, 0.92f);
                fmui_fill(u, fmui_rc(r.left + 1.f, r.top + 18.f, r.left + 1.f + (r.right - r.left - 2.f) * done / 100.f, r.top + 20.f), u.c->warn);
            } else {
                if (w > r.right - r.left - 10.f) { snprintf(b, sizeof(b), "%d%%", done); w = fmui_text_width(u, b, FF_12) + 12.f; }
                const float by = r.top + 22.f;
                D2D1_RECT_F q = fmui_rc(r.left + 5.f, by, r.left + 5.f + w, by + 18.f);
                fmui_fill(u, q, 0x16202Bu, 0.92f);
                fmui_fill(u, fmui_rc(q.left, q.bottom - 2.f, q.left + w * done / 100.f, q.bottom), u.c->warn);
                fmui_text(u, b, fmui_rc(q.left + 6.f, by - 1.f, q.right - 5.f, by + 17.f), FF_12, u.c->warn);
            }
        }
    }
}

// Docked screen: site plan on the left, the selected object and its projects on the right.
static inline void campus2_paint_docked_screen(
    ID2D1RenderTarget* rt, ID2D1Factory* /*fac*/, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru, double mrate, const char* msym,
    uint8_t career_mode) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const auto& s = g_c2.snap;
    const uint8_t sz = g_c2.selected_zone % CAMPUS2_ZONE_COUNT;
    char v[180];

    snprintf(v, sizeof(v), "%s - %s", ru ? "Кампус клуба" : "Club Campus", s.is_readonly_foreign ? s.club_name : campus2_zone_title(sz, ru));
    D2D1_RECT_F c = fmui_screen(u, v);
    fmui_back(u, &g_c2.rc_btn_close);
    g_c2.rc_btn_jump_tm = g_c2.rc_btn_jump_sc = g_c2.rc_btn_return_own = g_c2.rc_btn_start = d2d_rc(0.f, 0.f, 0.f, 0.f);
    for (int i = 0; i < CAMPUS2_MAX_ZONE_PROJECTS; ++i) g_c2.rc_proj_rows[i] = d2d_rc(0.f, 0.f, 0.f, 0.f);
    if (s.is_readonly_foreign) {
        const char* back = ru ? "Мой клуб" : "My Club";
        float w = fmui_text_width(u, back, FF_12) + 20.f;
        g_c2.rc_btn_return_own = fmui_rc(fw - 44.f - w, 3.f, fw - 44.f, 27.f);
        fmui_flat(u, g_c2.rc_btn_return_own, back, false);
    }
    const float bot = c.bottom - FMUI_STATUS_H;

    // Plan: as wide as its height allows, the rest goes to the tables
    float plan_h = bot - (c.top + 20.f) - 4.f;
    float plan_w = std::min(floorf((c.right - c.left) * 0.62f), floorf(plan_h * C2_SHEET_W / C2_SHEET_H));
    const float px1 = c.left + plan_w, rx = px1 + 6.f;
    fmui_heading(u, c.left, px1, c.top, ru ? "План территории" : "Site Plan");
    if (s.finance_valid) {
        char m[40]; fmui_money(s.balance_gbp, mrate, msym, FM_LOSS, ru, m, sizeof(m));
        snprintf(v, sizeof(v), ru ? "Баланс клуба: %s" : "Club Balance: %s", m);
        fmui_text(u, v, fmui_rc(c.left + 160.f, c.top + 1.f, px1 - 4.f, c.top + 21.f), FF_13, u.c->value, FA_R);
    }
    float sheet_h = std::min(plan_h, floorf(plan_w * C2_SHEET_H / C2_SHEET_W));
    campus2_draw_site_plan(u, fmui_rc(c.left, c.top + 24.f, px1, c.top + 24.f + sheet_h));
    if (c.top + 24.f + sheet_h + FMUI_ROW + 8.f < bot) fmui_fill_rows(u, c.left, px1, c.top + 28.f + sheet_h, bot);

    // Selected object
    float y = fmui_heading(u, rx, c.right, c.top, campus2_zone_title(sz, ru));
    auto row = [&](const char* l, const char* val, uint32_t rgb = 0xFFFFFFFFu) { y = fmui_prop(u, rx, c.right, y, l, val, rgb); };
    auto num = [&](const char* l, int n) { char b[24]; snprintf(b, sizeof(b), "%d", n); row(l, b); };
    auto pct = [&](const char* l, float p) { char b[16]; snprintf(b, sizeof(b), "%.0f%%", p); y = fmui_prop_bar(u, rx, c.right, y, l, b, p / 100.f, p < 60.f ? u.c->warn : u.c->bar, 0.42f, 48.f); };
    const char* jump = nullptr;
    if (sz == C2Z_STADIUM) {
        row(ru ? "Название" : "Name", s.stadium_name);
        num(ru ? "Вместимость" : "Capacity", s.capacity);
        num(ru ? "Предел расширения" : "Expansion Limit", s.expansion_cap);
        num(ru ? "Сидячих мест" : "Seats", s.seating);
        num(ru ? "Средняя посещаемость" : "Average Attendance", s.att_avg);
        row(ru ? "Собственность" : "Ownership", s.is_rented ? (ru ? "Аренда" : "Rented") : (ru ? "Клуб" : "Club-owned"));
        pct(ru ? "Состояние трибун" : "Condition", s.stadium_cond);
    } else if (sz == C2Z_PITCH) {
        pct(ru ? "Состояние газона" : "Condition", s.pitch_cond);
        snprintf(v, sizeof(v), ru ? "%u x %u м" : "%u x %u m", static_cast<unsigned>(s.pitch_len), static_cast<unsigned>(s.pitch_wid));
        row(ru ? "Размеры" : "Dimensions", v);
        row(ru ? "Подогрев" : "Undersoil heating", s.has_heating ? (ru ? "Есть" : "Yes") : (ru ? "Нет" : "No"));
    } else if (sz == C2Z_TRAINING) {
        row(ru ? "Уровень базы" : "Facilities", campus2_facility_desc(s.training_lv, ru));
        campus2_level_text(s.training_lv, 20u, ru, v, sizeof(v)); row(ru ? "Развитие" : "Development", v);
        num(ru ? "Тренеров в клубе" : "Coaches", s.coach_count);
        num(ru ? "Дополнительные места в штабе" : "Extra Staff Places", s.coach_limit_bonus);
        jump = ru ? "Тренировки" : "Training";
    } else if (sz == C2Z_ACADEMY) {
        row(ru ? "Уровень базы" : "Facilities", campus2_facility_desc(s.youth_lv, ru));
        campus2_level_text(s.youth_lv, 20u, ru, v, sizeof(v)); row(ru ? "Развитие" : "Development", v);
        row(ru ? "Академия" : "Youth Academy", s.has_academy ? (ru ? "Открыта" : "Established") : (ru ? "Не открыта" : "Not established"));
        num(ru ? "Команд в клубе" : "Club Teams", s.team_count);
    } else if (sz == C2Z_MEDICAL) {
        row(ru ? "Развитие" : "Development", campus2_level_text(s.medical_lv, 5u, ru, v, sizeof(v)));
        num(ru ? "Физиотерапевтов" : "Physios", s.physio_count);
        num(ru ? "Дополнительные места в штабе" : "Extra Staff Places", s.physio_limit_bonus);
        snprintf(v, sizeof(v), "%d%%", s.jade_relief_pct); row(ru ? "Быстрее восстановление" : "Faster Recovery", v);
        pct(ru ? "Кондиции состава" : "Squad Condition", s.avg_squad_cond_pct);
        jump = ru ? "Медицинский центр" : "Medical Center";
    } else if (sz == C2Z_SCOUTING) {
        row(ru ? "Развитие" : "Development", campus2_level_text(s.scouting_lv, 5u, ru, v, sizeof(v)));
        row(ru ? "География поиска" : "Scouting Range", campus2_scout_tier_name(s.scouting_lv, ru));
        num(ru ? "Скаутов в клубе" : "Scouts", s.scout_count);
        num(ru ? "Дополнительные места в штабе" : "Extra Staff Places", s.scout_limit_bonus);
        jump = ru ? "Скаутинг" : "Scouting Center";
    } else {
        num(ru ? "Год основания" : "Year Founded", s.year_founded);
        row(ru ? "Статус" : "Status", campus2_pro_status_name(s.pro_status, ru));
        fmui_money(s.monthly_opex_gbp, mrate, msym, FM_MONTH, ru, v, sizeof(v));
        row(ru ? "Содержание кампуса" : "Campus Upkeep", v);
        snprintf(v, sizeof(v), ru ? "%d из 2" : "%d of 2", s.active_build_count);
        row(ru ? "Идёт строек" : "Projects Under Way", v);
        for (int b = 0; b < CAMPUS2_MAX_PARALLEL; ++b) {
            if (!s.builds[b].active) continue;
            snprintf(v, sizeof(v), "%02u.%02u.%d", static_cast<unsigned>(s.builds[b].end_day), static_cast<unsigned>(s.builds[b].end_month), static_cast<int>(s.builds[b].end_year));
            row(ru ? s.builds[b].label_ru : s.builds[b].label_en, v, u.c->warn);
        }
    }
    if (jump && !s.is_readonly_foreign) {
        D2D1_RECT_F& j = (sz == C2Z_SCOUTING) ? g_c2.rc_btn_jump_sc : g_c2.rc_btn_jump_tm;
        float w = fmui_button_width(u, jump) + 14.f;
        j = fmui_rc(c.right - w, y + 3.f, c.right, y + 26.f);
        fmui_button(u, j, jump);
        y += 27.f;
    }

    // Projects
    g_c2.proj_count = campus2_enumerate_zone_projects_pure(s, static_cast<Campus2ZoneId>(sz), g_c2.projs);
    if (g_c2.proj_count > 0) {
        if (g_c2.selected_proj_idx < 0 || g_c2.selected_proj_idx >= g_c2.proj_count) g_c2.selected_proj_idx = 0;
        y = fmui_heading(u, rx, c.right, y + FMUI_GAP, ru ? "Проекты" : "Projects");
        for (int i = 0; i < g_c2.proj_count; ++i) {
            const auto& pr = g_c2.projs[i];
            D2D1_RECT_F r = fmui_rc(rx, y, c.right, y + FMUI_ROW);
            g_c2.rc_proj_rows[i] = r;
            const bool sel = (g_c2.selected_proj_idx == i);
            fmui_row_bg(u, rx, c.right, y, sel, fmui_hot(u, r));
            char m[32] = {};
            if (pr.in_progress) snprintf(m, sizeof(m), "%s", ru ? "Строится" : "Under way");
            else if (pr.capex_gbp > 0) fmui_money(pr.capex_gbp, mrate, msym, FM_SHORT, ru, m, sizeof(m));
            float mw = m[0] ? fmui_text_width(u, m) + 12.f : 0.f;
            fmui_cell(u, rx, c.right - mw, y, ru ? pr.title_ru : pr.title_en, sel ? u.c->value : u.c->text, FA_L, FX_DATA, pr.available || pr.in_progress ? 1.f : 0.45f);
            if (m[0]) fmui_cell(u, c.right - mw - 4.f, c.right, y, m, pr.in_progress ? u.c->warn : u.c->value, FA_R);
            fmui_hit(u, r, ru ? pr.title_ru : pr.title_en);
            y += FMUI_ROW;
        }

        const auto& sp = g_c2.projs[g_c2.selected_proj_idx];
        const auto* rec = campus2_find_club_rec_const(g_c2.store, s.club_uid);
        Campus2BoardEval bev = campus2_eval_start_request_pure(s, sp, career_mode, rec ? rec->board_reject_cd_day : 0);
        y = fmui_heading(u, rx, c.right, y + FMUI_GAP, ru ? "Условия" : "Project Details");
        if (sp.available || sp.in_progress) {
            char m[32];
            fmui_money(sp.capex_gbp, mrate, msym, FM_SHORT, ru, m, sizeof(m));       row(ru ? "Стоимость" : "Cost", m);
            fmui_money(sp.opex_delta_gbp, mrate, msym, FM_MONTH, ru, m, sizeof(m));  row(ru ? "Содержание" : "Upkeep", m);
            snprintf(v, sizeof(v), ru ? "%d мес., до %02u.%02u.%d" : "%d months, until %02u.%02u.%d", sp.duration_months,
                     static_cast<unsigned>(sp.est_end_day), static_cast<unsigned>(sp.est_end_month), static_cast<int>(sp.est_end_year));
            row(ru ? "Срок" : "Duration", v);
        }
        float eh = fmui_text(u, ru ? sp.effect_ru : sp.effect_en, fmui_rc(rx + 4.f, y + 2.f, c.right - 4.f, y + 42.f), FF_13W, u.c->text, FA_L, 0.85f);
        y += (eh > 20.f ? 40.f : 22.f);
        fmui_row_bg(u, rx, c.right, y);
        fmui_cell(u, rx, c.right, y, ru ? bev.reason_ru : bev.reason_en, sp.in_progress ? u.c->warn : (bev.allowed_financially ? u.c->text : u.c->alert), FA_L, FX_DATA);
        y += FMUI_ROW;
        if (!s.is_readonly_foreign) {
            const bool can = bev.allowed_financially && sp.available && !sp.in_progress;
            const char* b = sp.in_progress ? (ru ? "Идёт строительство" : "Under Construction")
                          : (career_mode == 0u ? (ru ? "Обратиться к совету директоров" : "Ask the Board") : (ru ? "Начать строительство" : "Start Construction"));
            float w = fmui_button_width(u, b) + 20.f;
            g_c2.rc_btn_start = fmui_rc(c.right - w, y + 4.f, c.right, y + 27.f);
            fmui_button(u, g_c2.rc_btn_start, b, can);
            y += 30.f;
        }
    }
    fmui_fill_rows(u, rx, c.right, y + 2.f, bot);
    fmui_status(u, ru ? g_c2.last_msg_ru : g_c2.last_msg_en);
    fmui_end(u);
}
