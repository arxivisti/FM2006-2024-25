// =============================================================================
// Module 50: Scouting Center 2.0 (v0.5.5) — Interactive CAD Vector World Map,
// Sub-15ms Indexed Native Player Search & Honest Fog-of-War Scout Reports
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [ScoutingCenter] Enabled=1 (or
// 1-click jump from Campus 2.0 Zone 6 "Scouting Hub"), save-scoped locked in
// <save>.fm.ecosystem.json ("locked": true).
//
// Binary-Verified Live Engine Anchors (FM 2006 v6.0.2f72973):
//   - g_PERSON_DB:             0x014EAA54 (DbTable* -> StepArray* of PERSON*)
//   - ACTUAL_PLAYER:           vt 0x010F12F4 (+0x14 CA, +0x16 PA, +0x1C Value GBP, +0xAC PLAYING_DATA*)
//   - Asking Price (vt[9]):    0x00894760 (__thiscall, ret 0x14 -> 5 args: selling_club, buying_club, 0, flags, 0)
//   - PLAYING_DATA:            vt 0x010BA73C (+0x1C..+0x34 pos[0..24], +0x5E Dirtiness, +0x61 Consistency,
//                              +0x64 ImportantMatches, +0x65 InjuryProneness, +0x66 Versatility)
//   - PERSON base p:           p-0xEC DB UID, p-0xB8 dob_doy, p-0xB6 dob_yr, p-0xAC primary NATION*,
//                              p-0x8C cur_team*, p-0x88 job, p-0x6C contracts TINY_ARRAY, p-0x34 RELATIONSHIPS*
//   - NATION (vt 0x010F1934):  +0x14 DB UID, +0xC8 CONTINENT* (+0x14 UID 1..6), +0xCC REGION*
//   - CLUB (vt 0x010EFFCC):    +0x118 CLUB_FINANCE* (STRICT vtable guard 0x010EFE14; reject stub 0x010EF344!),
//                              +0x1C remaining transfer budget GBP
//   - CLUB Scout Count:        0x00A2C1E0 (u8 __thiscall(CLUB*))
//   - SCOUT_MGR / Assignments: 0x0132C298 & 0x0132A1C0 (active regional scout assignments)
//   - ASSIGN_SCOUT_DIALOG:     0x0055E3B0 (regions), 0x0055EAC0 (nations), 'Psco' (0x5073636F) player scouting screen
//
// Core Design & Security Guarantees:
//   - ZERO raw hex addresses, ZERO internal filenames (.json/.dat/.ini), ZERO raw CA/PA or hidden
//     attribute numbers anywhere in UI! Only 1.0–5.0★ star ratings, role tiers, and Fog-of-War tags.
//   - Flat cached player index over full g_PERSON_DB (30,500+ persons) -> < 5 ms filter/preset/map updates!
//   - STRICT vtable guard 0x010EFE14 on CLUB_FINANCE before reading CF+0x1C transfer budget.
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

static constexpr uintptr_t VA_SC2_ASKING_PRICE_FN  = 0x00894760u; // int32_t __thiscall(pl*, sell_club*, buy_club*, 0, u32 flg, u32 a5) ret 0x14
static constexpr uintptr_t VA_SC2_SCOUT_MGR        = 0x0132C298u;
static constexpr uintptr_t VA_SC2_SCOUT_INFO_MGR   = 0x0132A1C0u;
static constexpr uintptr_t VA_SC2_CLUB_SCOUT_CNT   = 0x00A2C1E0u;
static constexpr uintptr_t VA_SC2_VT_NATION        = 0x010F1934u;
static constexpr uintptr_t VA_SC2_VT_ACTUAL_PLAYER = 0x010F12F4u;
static constexpr uint32_t  SC2_FOURCC_PSCO         = 0x5073636Fu; // 'Psco' — Native Person Scouting / Assign Scout section

static constexpr int SC2_REGION_COUNT     = 9;
static constexpr int SC2_MAX_NATIONS      = 128;
static constexpr int SC2_MAX_INDEX_ROWS   = 49152;
static constexpr int SC2_MAX_FILTER_HITS  = 4096;
static constexpr int SC2_PAGE_SIZE        = 11;   // rows of the player list on the smallest screen
static constexpr int SC2_PAGE_MAX         = 40;
static constexpr int SC2_MAX_SHORTLIST    = 32;
static constexpr int SC2_MAX_CLUB_SCOUTS  = 16;

// -----------------------------------------------------------------------------
// 1. REAL FM 2006 FOOTBALL REGIONS, FILTERS & DATA STRUCTURES
// -----------------------------------------------------------------------------
enum Sc2RegionId : uint8_t {
    SC2_REG_WEUR = 0, // Western Europe
    SC2_REG_UKIR = 1, // UK & Ireland
    SC2_REG_SCAN = 2, // Scandinavia
    SC2_REG_SEUR = 3, // Southern Europe
    SC2_REG_EEUR = 4, // Eastern Europe
    SC2_REG_SAM  = 5, // South America
    SC2_REG_NAM  = 6, // North America
    SC2_REG_AFR  = 7, // Africa
    SC2_REG_ASIA = 8, // Asia & Oceania
};

enum Sc2RegionAccess : uint8_t {
    SC2_ACC_OUT_OF_RANGE = 0, // Slate #334155
    SC2_ACC_IN_RANGE     = 1, // Sky   #38BDF8
    SC2_ACC_ACTIVE_HOME  = 2, // Emerald #10B981
};

enum Sc2PosFilter : uint8_t {
    SC2_POS_ALL = 0,
    SC2_POS_GK  = 1,
    SC2_POS_DC  = 2,
    SC2_POS_FB  = 3,
    SC2_POS_DM  = 4,
    SC2_POS_MC  = 5,
    SC2_POS_AMC = 6,
    SC2_POS_W   = 7,
    SC2_POS_ST  = 8,
};

enum Sc2AgeFilter : uint8_t {
    SC2_AGE_ALL  = 0,
    SC2_AGE_U19  = 1,
    SC2_AGE_U21  = 2,
    SC2_AGE_2227 = 3,
    SC2_AGE_28P  = 4,
};

enum Sc2ContractFilter : uint8_t {
    SC2_CT_ALL    = 0,
    SC2_CT_FREE   = 1,
    SC2_CT_BOSMAN = 2, // <= 6 months
    SC2_CT_LE12M  = 3, // <= 12 months
    SC2_CT_LOAN   = 4,
};

enum Sc2RoleFilter : uint8_t {
    SC2_ROLE_ALL      = 0,
    SC2_ROLE_STAR     = 1,
    SC2_ROLE_STARTER  = 2,
    SC2_ROLE_ROTATION = 3,
    SC2_ROLE_PROSPECT = 4,
};

enum Sc2PresetId : uint8_t {
    SC2_PRE_NONE       = 0,
    SC2_PRE_FREE_BOS   = 1,
    SC2_PRE_U21_TALENT = 2,
    SC2_PRE_FIRST_BUD  = 3,
    SC2_PRE_UNDERVAL   = 4,
};

enum Sc2SortCol : uint8_t {
    SC2_SORT_NONE     = 0, // Default (smart preset order)
    SC2_SORT_NAME     = 1, // Игрок / Player
    SC2_SORT_AGE      = 2, // Возр. / Age
    SC2_SORT_POS      = 3, // Поз. / Pos
    SC2_SORT_CLUB     = 4, // Клуб / Club
    SC2_SORT_VALUE    = 5, // Стоимость / Value
    SC2_SORT_PRICE    = 6, // Цена / Price (Asking Price)
    SC2_SORT_CONTRACT = 7, // До / Until
    SC2_SORT_ABILITY  = 8, // Уровень / Ability (STRICT Fog-of-War!)
};

struct Sc2FilterQuery {
    int8_t  region_filter;     // -1 = All, 0..8 = specific region
    int32_t nation_filter;     // 0 = All, >0 = specific NATION+0x14 DB UID
    uint8_t pos_filter;        // Sc2PosFilter
    uint8_t age_filter;        // Sc2AgeFilter
    uint8_t contract_filter;   // Sc2ContractFilter
    bool    budget_only;       // Compare Asking Price / Value <= rem_tb_gbp (vtable guarded!)
    bool    realistic_only;    // Hide players unrealistic for the club's division, rep & wage scale!
    bool    undervalued_only;  // Asking Price < Value (good deal!)
    uint8_t role_filter;       // Sc2RoleFilter
    bool    include_out_range; // Default false (realistic scouting reach anti-cheat!)
    char    search_text[40];   // Fast case-insensitive match on player name or club name
};

struct Sc2NationEntry {
    int32_t nation_uid;
    uint8_t region_id;
    int     player_count;
    char    name[36];
};

// Compact flat player row (144 bytes -> 35,000 rows = ~5 MB contiguous RAM -> < 2 ms filter scan!)
struct Sc2IndexRow {
    int32_t     person_uid;
    int32_t     club_uid;
    int32_t     nation_uid;        // Player's club nation (or player primary nation for free agents)
    const void* actual_player_ptr; // Runtime ONLY (re-validated before native Asking Price call)
    const void* club_ptr;          // Selling club pointer for 0x00894760
    int32_t     value_gbp;         // ACTUAL_PLAYER+0x1C
    int32_t     asking_gbp;        // Live 0x00894760 (cached lazily) or initial estimate
    int32_t     wage_gbp;          // FULL_CONTRACT+0x10
    int16_t     ca;                // INTERNAL ONLY — NEVER shown raw in UI!
    int16_t     pa;                // INTERNAL ONLY — NEVER shown raw in UI!
    int16_t     rep_world;         // ACTUAL_PLAYER+0x0E (INTERNAL ONLY — realistic target filter!)
    int16_t     rep_home;          // ACTUAL_PLAYER+0x10 (INTERNAL ONLY — realistic target filter!)
    int16_t     ct_exp_year;
    int16_t     ct_months_left;    // -1 = Free agent, 0..6 = Bosman, <=12 = expiring
    uint16_t    pos_mask;          // Bitmask of Sc2PosFilter (1<<pos)
    uint8_t     age;
    uint8_t     primary_pos;       // Sc2PosFilter 1..8
    uint8_t     role_group_6;      // 0..5 for DoF Wishlist / benchmark
    uint8_t     role_tier;         // Dof2PosTier: 0=Rot, 1=Prospect, 2=Starter, 3=Star
    uint8_t     region_id;         // Sc2RegionId 0..8 (based on club nation or player nation)
    uint8_t     is_free_agent : 1;
    uint8_t     is_loaned     : 1;
    uint8_t     is_user_club  : 1;
    uint8_t     ask_live_ok   : 1; // True once fetched from live 0x00894760!
    // Hidden attributes (INTERNAL ONLY — NEVER shown raw! Fog-of-War gated!)
    uint8_t     h_dirt;            // PLAYING_DATA+0x5E (1..20)
    uint8_t     h_cons;            // PLAYING_DATA+0x61 (1..20)
    uint8_t     h_imp;             // PLAYING_DATA+0x64 (1..20)
    uint8_t     h_ip;              // PLAYING_DATA+0x65 (1..20)
    uint8_t     h_vers;            // PLAYING_DATA+0x66 (1..20)
    int8_t      club_rel_signed;   // RELATIONSHIPS [p-0x34] FavClub/DislClub vs user's club
    char        name[42];
    char        club_name[34];
};

struct Sc2ClubScoutInfo {
    int32_t person_uid;
    char    name[48];
    uint8_t juda;                  // CA-scaled Judging Player Ability (1..20)
    uint8_t judp;                  // CA-scaled Judging Player Potential (1..20)
    uint8_t nat_region;            // Scout's own nationality region (unlocks regional reach!)
    int8_t  assigned_region;       // Active SCOUT_MGR assignment region (-1 if idle/unknown)
};

struct Sc2FogStarReport {
    bool    out_of_network;
    bool    limited_report;
    uint8_t cur_half_stars;        // 2..10 -> 1.0..5.0★ (with realistic JudA fog-of-war error!)
    uint8_t pot_half_stars;        // 2..10 -> 1.0..5.0★ (with realistic JudP fog-of-war error!)
    uint8_t cur_err_half_stars;    // Uncertainty band (+/- half-stars for diagnostics/testing)
    uint8_t pot_err_half_stars;
    bool    tag_big_matches;
    bool    tag_consistent;
    bool    tag_inconsistent;
    bool    tag_injury_prone;
    bool    tag_versatile;
    bool    tag_dirty;
    bool    tag_likes_club;
    bool    tag_dislikes_club;
    char    reliability_ru[56];
    char    reliability_en[56];
    char    tags_ru[180];
    char    tags_en[180];
    char    hc_opinion_ru[140];
    char    hc_opinion_en[140];
};

struct Sc2Runtime {
    bool              index_valid;
    int32_t           index_club_uid;
    int32_t           index_abs_day;
    int               total_persons_scanned;
    int               index_count;
    Sc2IndexRow*      rows;                // Heap-allocated flat buffer (freed on shutdown!)
    int               filtered_count;
    int               filtered_indices[SC2_MAX_FILTER_HITS];
    double            last_index_ms;
    double            last_filter_ms;
    int               region_totals[SC2_REGION_COUNT];

    // Live club scouting context
    int32_t           club_uid;
    char              club_name[64];
    uint32_t          club_primary_rgb;
    uint8_t           home_region;
    int32_t           home_nation_uid;
    int16_t           club_rep;                // TEAM[0]+0x6C
    int32_t           div_rep;                 // Senior division COMP+0x70 (1..20, 0 if unknown)
    uint8_t           pro_status;              // CLUB+0xEA (1=Pro, 2=Semi-Pro, 3=Amateur)
    uint8_t           campus_scout_lv;         // 1..5
    uint8_t           native_scout_count;      // From 0x00A2C1E0
    bool              finance_valid;           // STRICT 0x010EFE14 vtable guard!
    int32_t           rem_transfer_budget_gbp; // CF+0x1C (0 if stub 0x010EF344!)
    int32_t           wage_budget_gbp;         // CF+0x88 weekly wage budget (0 if stub!)
    int32_t           max_squad_wage_gbp;      // Highest first-team weekly wage GBP
    int16_t           squad_avg_ca;
    int16_t           role_top1_ca[6];
    int16_t           role_starter_avg_ca[6];
    Sc2RegionAccess   region_access[SC2_REGION_COUNT];
    int               nation_count;
    Sc2NationEntry    nations[SC2_MAX_NATIONS];
    bool              realistic_default_init;  // Defaults realistic_only=true once per save in live UI!
    int               scout_list_count;
    Sc2ClubScoutInfo  scouts[SC2_MAX_CLUB_SCOUTS];
    uint8_t           best_juda;
    uint8_t           best_judp;
    char              best_scout_name[48];
    int               live_ask_calls_ok;   // Count of verified 0x00894760 native Asking Price queries

    // UI state
    Sc2FilterQuery    query;
    uint8_t           active_preset;
    int               page;
    int               selected_hit_idx;    // Index into filtered_indices[]
    bool              search_editing;
    bool              show_hc_opinion;
    int               shortlist_count;
    int32_t           shortlist_uids[SC2_MAX_SHORTLIST];
    int32_t           pending_scout_uid;   // Pending native 'scp?' dialog trigger once PERSON_SCREEN mounts
    DWORD             pending_scout_deadline_ms;
    bool              pending_scout_auto_confirm;
    int               last_click_row_hi;   // Double-click timing fallback
    DWORD             last_click_row_ms;
    char              status_ru[180];
    char              status_en[180];

    // Interactive hitboxes
    D2D1_RECT_F       rc_close;
    D2D1_RECT_F       rc_scope_toggle;
    D2D1_RECT_F       rc_map_canvas;
    D2D1_RECT_F       rc_map_regions[SC2_REGION_COUNT];
    D2D1_RECT_F       rc_reg_pills[SC2_REGION_COUNT];
    D2D1_RECT_F       rc_presets[4];
    D2D1_RECT_F       rc_search_box;
    D2D1_RECT_F       rc_btn_reset_filters;
    D2D1_RECT_F       rc_pos_chips[9];
    D2D1_RECT_F       rc_age_chips[5];
    D2D1_RECT_F       rc_ct_chips[5];
    D2D1_RECT_F       rc_budget_chip;
    D2D1_RECT_F       rc_realistic_chip;
    D2D1_RECT_F       rc_region_cycle;
    D2D1_RECT_F       rc_country_cycle;
    D2D1_RECT_F       rc_role_chips[5];
    D2D1_RECT_F       rc_table_rows[SC2_PAGE_MAX];
    int               page_rows;             // rows that fit the current window, 0 before the first picture
    bool              page_resized;          // newly shown rows still need their live asking price
    uint8_t           sort_col;              // Sc2SortCol (0 = default, 1..8 = active column)
    bool              sort_asc;              // true = ascending (▲), false = descending (▼)
    D2D1_RECT_F       rc_col_headers[8];     // Clickable column headers for 8-column sorting
    D2D1_RECT_F       rc_btn_prev_page;
    D2D1_RECT_F       rc_btn_next_page;
    D2D1_RECT_F       rc_dossier_player_name;
    D2D1_RECT_F       rc_btn_open_profile;
    D2D1_RECT_F       rc_btn_shortlist;
    D2D1_RECT_F       rc_btn_assign_scout;
    D2D1_RECT_F       rc_btn_hc_opinion;
};

static Sc2Runtime g_sc2 = {};

static inline int sc2_page_rows() { return std::max(SC2_PAGE_SIZE, std::min(SC2_PAGE_MAX, g_sc2.page_rows)); }

// -----------------------------------------------------------------------------
// 2. PURE REGION MAPPING, NETWORK REACH, POSITION & FOG-OF-WAR ENGINES
// -----------------------------------------------------------------------------
static inline D2D1_COLOR_F sc2_hex(uint32_t rgb, float a = 1.0f) {
    return d2d_rgba(((rgb >> 16) & 0xFFu) / 255.f, ((rgb >> 8) & 0xFFu) / 255.f, (rgb & 0xFFu) / 255.f, a);
}

static inline const char* sc2_region_name(uint8_t r, bool ru) {
    static const char* kRu[SC2_REGION_COUNT] = {
        "Западная Европа", "Британия и Ирландия", "Скандинавия", "Южная Европа",
        "Восточная Европа", "Южная Америка", "Северная Америка", "Африка", "Азия и Океания"
    };
    static const char* kEn[SC2_REGION_COUNT] = {
        "Western Europe", "UK & Ireland", "Scandinavia", "Southern Europe",
        "Eastern Europe", "South America", "North America", "Africa", "Asia & Oceania"
    };
    return ru ? kRu[r % SC2_REGION_COUNT] : kEn[r % SC2_REGION_COUNT];
}

static inline const char* sc2_region_short(uint8_t r, bool ru) {
    static const char* kRu[SC2_REGION_COUNT] = {
        "Западная Европа", "Британия", "Скандинавия", "Южная Европа",
        "Восточная Европа", "Южная Америка", "Северная Америка", "Африка", "Азия и Океания"
    };
    static const char* kEn[SC2_REGION_COUNT] = {
        "Western Europe", "Britain", "Scandinavia", "Southern Europe",
        "Eastern Europe", "South America", "North America", "Africa", "Asia & Oceania"
    };
    return ru ? kRu[r % SC2_REGION_COUNT] : kEn[r % SC2_REGION_COUNT];
}

static inline const char* sc2_pos_label(uint8_t p, bool ru) {
    static const char* kEn[9] = { "All", "GK", "D C", "D RL", "DM", "M C", "AM C", "AM RL", "F C" };
    static const char* kRu[9] = { "Все", "ВР", "З Ц", "З ЛП", "ОП", "П Ц", "АП Ц", "АП ЛП", "Н Ц" };
    return (ru ? kRu : kEn)[p <= 8u ? p : 5u];
}

// Deterministic mapping of any FM 2006 Nation UID + Continent UID (1..6) into 9 real football regions!
static inline Sc2RegionId sc2_map_nation_to_region_pure(int32_t nation_uid, int32_t cont_uid) {
    if (cont_uid == 6) return SC2_REG_SAM;  // CONMEBOL
    if (cont_uid == 4) return SC2_REG_NAM;  // CONCACAF
    if (cont_uid == 1) return SC2_REG_AFR;  // CAF
    if (cont_uid == 2 || cont_uid == 5) return SC2_REG_ASIA; // AFC / OFC

    // UEFA (cont_uid == 3) or fallback by verified FM 2006 DB nation UIDs!
    switch (nation_uid) {
        // UK & Ireland
        case 765: case 785: case 789: case 793: case 801: return SC2_REG_UKIR;
        // Scandinavia
        case 764: case 768: case 774: case 786: case 797: case 767: return SC2_REG_SCAN;
        // Western Europe
        case 755: case 757: case 769: case 771: case 778: case 780: case 784: case 798: return SC2_REG_WEUR;
        // Southern Europe
        case 753: case 762: case 772: case 775: case 776: case 782: case 788: case 792: case 796: case 799: case 68002129:
            return SC2_REG_SEUR;
        default: break;
    }
    if (cont_uid == 3) return SC2_REG_EEUR;
    if (nation_uid >= 1640 && nation_uid <= 1670) return SC2_REG_SAM;
    if (nation_uid >= 355 && nation_uid <= 410)   return SC2_REG_NAM;
    if (nation_uid >= 1 && nation_uid <= 65)      return SC2_REG_AFR;
    if (nation_uid >= 90 && nation_uid <= 160)    return SC2_REG_ASIA;
    if (nation_uid >= 1430 && nation_uid <= 1460) return SC2_REG_ASIA;
    return SC2_REG_WEUR;
}

static inline Sc2RegionId sc2_region_from_nation_ptr(const uint8_t* nat) {
    if (!dof_is_heap_ptr(nat)) return SC2_REG_WEUR;
    int32_t nuid = *reinterpret_cast<const int32_t*>(nat + 0x14u);
    int32_t cuid = 0;
    const uint8_t* cont = *reinterpret_cast<const uint8_t* const*>(nat + 0xC8u);
    if (dof_is_heap_ptr(cont)) cuid = *reinterpret_cast<const int32_t*>(cont + 0x14u);
    return sc2_map_nation_to_region_pure(nuid, cuid);
}

// Honest Region Network Access Computation (ZERO fake Knowledge %!)
static inline void sc2_compute_region_access_pure(
    uint8_t home_reg, uint8_t campus_scout_lv,
    const Sc2ClubScoutInfo* scouts, int scout_cnt,
    Sc2RegionAccess out_acc[SC2_REGION_COUNT]) {
    for (int r = 0; r < SC2_REGION_COUNT; ++r) out_acc[r] = SC2_ACC_OUT_OF_RANGE;
    uint8_t hr = home_reg % SC2_REGION_COUNT;

    // 1. Campus Scouting Hub Tier (synced with ASSIGN_SCOUT_DIALOG hooks 0x0055E3B0 / 0x0055EAC0!)
    if (campus_scout_lv >= 5u) {
        for (int r = 0; r < SC2_REGION_COUNT; ++r) out_acc[r] = SC2_ACC_IN_RANGE;
    } else if (campus_scout_lv == 4u) {
        for (int r = 0; r <= SC2_REG_EEUR; ++r) out_acc[r] = SC2_ACC_IN_RANGE;
        out_acc[SC2_REG_SAM] = SC2_ACC_IN_RANGE;
        out_acc[SC2_REG_NAM] = SC2_ACC_IN_RANGE;
        out_acc[SC2_REG_AFR] = SC2_ACC_IN_RANGE;
    } else if (campus_scout_lv == 3u) {
        if (hr <= SC2_REG_EEUR) {
            for (int r = 0; r <= SC2_REG_EEUR; ++r) out_acc[r] = SC2_ACC_IN_RANGE;
        } else {
            out_acc[hr] = SC2_ACC_IN_RANGE;
            out_acc[(hr == SC2_REG_SAM) ? SC2_REG_NAM : SC2_REG_WEUR] = SC2_ACC_IN_RANGE;
        }
    } else if (campus_scout_lv == 2u) {
        // Regional: home region + immediate geographical neighbors
        out_acc[hr] = SC2_ACC_IN_RANGE;
        if (hr == SC2_REG_WEUR)      { out_acc[SC2_REG_UKIR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_SEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_SCAN] = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_UKIR) { out_acc[SC2_REG_WEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_SCAN] = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_SCAN) { out_acc[SC2_REG_WEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_UKIR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_EEUR] = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_SEUR) { out_acc[SC2_REG_WEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_EEUR] = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_EEUR) { out_acc[SC2_REG_WEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_SEUR] = SC2_ACC_IN_RANGE; out_acc[SC2_REG_SCAN] = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_SAM)  { out_acc[SC2_REG_NAM]  = SC2_ACC_IN_RANGE; }
        else if (hr == SC2_REG_NAM)  { out_acc[SC2_REG_SAM]  = SC2_ACC_IN_RANGE; }
    }

    // 2. Club's Hired Scouts: scout's own nationality region -> Sky Blue; active SCOUT_MGR assignment -> Emerald!
    for (int i = 0; i < scout_cnt; ++i) {
        uint8_t nr = scouts[i].nat_region % SC2_REGION_COUNT;
        if (out_acc[nr] == SC2_ACC_OUT_OF_RANGE) out_acc[nr] = SC2_ACC_IN_RANGE;
        if (scouts[i].assigned_region >= 0 && scouts[i].assigned_region < SC2_REGION_COUNT) {
            out_acc[scouts[i].assigned_region] = SC2_ACC_ACTIVE_HOME;
        }
    }
    // 3. Home region is ALWAYS Emerald (#10B981)!
    out_acc[hr] = SC2_ACC_ACTIVE_HOME;
}

// Detailed 8-bucket Position Classifier directly from binary-verified PLAYING_DATA+0x1C (pos[0..24])!
// Uses specific positional slots ([0x0C..0x18]) FIRST so wingers (AMR/AML/MR/ML) & AMCs are NEVER shadowed by generic MID[0x04]!
static inline void sc2_classify_positions_from_pdata_pure(const uint8_t* pd, uint16_t* out_mask, uint8_t* out_primary) {
    uint16_t mask = 0u;
    uint8_t prim  = SC2_POS_MC;
    if (!dof_is_heap_ptr(pd)) {
        if (out_mask) *out_mask = (1u << SC2_POS_MC);
        if (out_primary) *out_primary = SC2_POS_MC;
        return;
    }
    auto pv = [&](int idx) -> uint8_t {
        int8_t v = static_cast<int8_t>(pd[0x1Cu + idx]);
        return (v > 0 && v <= 20) ? static_cast<uint8_t>(v) : 0u;
    };
    uint8_t v_gk  = pv(0x00);
    uint8_t v_dc  = std::max(pv(0x01), pv(0x0D));
    uint8_t v_fb  = std::max({ pv(0x0C), pv(0x0E), pv(0x17), pv(0x18) });
    uint8_t v_dm  = pv(0x0F);
    uint8_t v_mc  = pv(0x11);
    uint8_t v_amc = pv(0x14);
    uint8_t v_w   = std::max({ pv(0x10), pv(0x12), pv(0x13), pv(0x15) });
    uint8_t v_st  = pv(0x16);

    // Fallback to broad FM06 role bytes ONLY when specific positional bytes are unset!
    if (v_dc == 0u && v_fb == 0u) v_dc = pv(0x02);
    if (v_dm == 0u)               v_dm = pv(0x03);
    if (v_mc == 0u && v_w == 0u && v_amc == 0u) v_mc = pv(0x04);
    if (v_amc == 0u && v_w == 0u) v_amc = pv(0x05);
    if (v_st == 0u)               v_st  = pv(0x06);

    // Priority order breaks ties naturally (GK -> ST -> W -> AMC -> DC -> FB -> DM -> MC)
    const uint8_t arr[9] = { 0u, v_gk, v_dc, v_fb, v_dm, v_mc, v_amc, v_w, v_st };
    static const uint8_t kOrder[8] = { SC2_POS_GK, SC2_POS_ST, SC2_POS_W, SC2_POS_AMC, SC2_POS_DC, SC2_POS_FB, SC2_POS_DM, SC2_POS_MC };
    uint8_t best_v = 0u;
    for (int oi = 0; oi < 8; ++oi) {
        uint8_t k = kOrder[oi];
        if (arr[k] >= 12u) mask |= static_cast<uint16_t>(1u << k);
        if (arr[k] > best_v) { best_v = arr[k]; prim = k; }
    }
    if (mask == 0u) mask = static_cast<uint16_t>(1u << prim);
    if (out_mask) *out_mask = mask;
    if (out_primary) *out_primary = prim;
}

// Honest Fog-of-War Scout Star Report (ZERO raw CA/PA! Error noise scales strictly with JudA/JudP!)
static inline Sc2FogStarReport sc2_build_fog_scout_report_pure(
    const Sc2IndexRow& r, int16_t squad_avg_ca, uint8_t scout_juda, uint8_t scout_judp,
    bool out_of_network, bool ru, const DofHeadCoachInfo* hc_opt = nullptr) {
    Sc2FogStarReport rep{};
    rep.out_of_network = out_of_network;

    int16_t base = (squad_avg_ca >= 40 && squad_avg_ca <= 190) ? squad_avg_ca : 100;
    auto ca_to_half_stars = [&](int16_t val) -> int {
        // Calibrated to user club's real squad level: squad_avg_ca ≈ 3.0★ (6 half-stars), +24 CA ≈ 5.0★!
        double hs = 6.0 + (static_cast<double>(val - base) / 6.0);
        int ihs = static_cast<int>(floor(hs + 0.5));
        if (ihs < 2) ihs = 2;
        if (ihs > 10) ihs = 10;
        return ihs;
    };

    // Deterministic scout evaluation error based strictly on JudA (+0x38) / JudP (+0x39)!
    uint32_t h1 = (static_cast<uint32_t>(r.person_uid) * 2654435761u) ^ 0xA511E9B3u;
    uint32_t h2 = (static_cast<uint32_t>(r.person_uid) * 2246822519u) ^ 0x63D83595u;
    auto err_band = [](uint8_t sk, bool oon) -> int {
        if (oon)      return 3; // +/- 1.5★ noise when out of scouting network!
        if (sk >= 16) return 0; // Elite scout: razor-sharp
        if (sk >= 12) return 1; // Strong scout: +/- 0.5★
        if (sk >= 8)  return 2; // Average scout: +/- 1.0★
        return 3;               // Weak scout: +/- 1.5★
    };

    int eb_ca = err_band(scout_juda, out_of_network);
    int eb_pa = err_band(scout_judp, out_of_network);
    rep.cur_err_half_stars = static_cast<uint8_t>(eb_ca);
    rep.pot_err_half_stars = static_cast<uint8_t>(eb_pa);

    int off_ca = (eb_ca > 0) ? (static_cast<int>(h1 % static_cast<uint32_t>(eb_ca * 2 + 1)) - eb_ca) : 0;
    int off_pa = (eb_pa > 0) ? (static_cast<int>(h2 % static_cast<uint32_t>(eb_pa * 2 + 1)) - eb_pa) : 0;

    int cur_hs = std::max(2, std::min(10, ca_to_half_stars(r.ca) + off_ca));
    int pot_hs = std::max(cur_hs, std::min(10, ca_to_half_stars(std::max(r.ca, r.pa)) + off_pa));
    rep.cur_half_stars = static_cast<uint8_t>(cur_hs);
    rep.pot_half_stars = static_cast<uint8_t>(pot_hs);

    uint8_t eff_sk = static_cast<uint8_t>((static_cast<int>(scout_juda) + static_cast<int>(scout_judp)) / 2);
    if (out_of_network) {
        rep.limited_report = true;
        snprintf(rep.reliability_ru, sizeof(rep.reliability_ru), "Скауты здесь не работают");
        snprintf(rep.reliability_en, sizeof(rep.reliability_en), "Our scouts do not work here");
        snprintf(rep.tags_ru, sizeof(rep.tags_ru), "О характере и здоровье игрока ничего не известно.");
        snprintf(rep.tags_en, sizeof(rep.tags_en), "Nothing is known about the player's character or fitness.");
    } else if (eff_sk < 9u) {
        rep.limited_report = true;
        snprintf(rep.reliability_ru, sizeof(rep.reliability_ru), "Низкая");
        snprintf(rep.reliability_en, sizeof(rep.reliability_en), "Low");
        if (r.h_ip >= 17u) rep.tag_injury_prone = true;
        if (r.club_rel_signed >= 75) rep.tag_likes_club = true;
        else if (r.club_rel_signed <= -75) rep.tag_dislikes_club = true;
    } else {
        bool elite = (eff_sk >= 14u);
        snprintf(rep.reliability_ru, sizeof(rep.reliability_ru), elite ? "Высокая" : "Средняя");
        snprintf(rep.reliability_en, sizeof(rep.reliability_en), elite ? "High" : "Medium");
        bool sees = elite || ((h1 % 100u) < 76u);
        if (sees && r.h_imp >= (elite ? 14u : 16u))  rep.tag_big_matches  = true;
        if (sees && r.h_cons >= (elite ? 15u : 17u)) rep.tag_consistent   = true;
        if (sees && r.h_cons > 0u && r.h_cons <= (elite ? 8u : 6u)) rep.tag_inconsistent = true;
        if (sees && r.h_ip >= (elite ? 14u : 16u))   rep.tag_injury_prone = true;
        if (sees && r.h_vers >= (elite ? 15u : 17u)) rep.tag_versatile    = true;
        if (sees && r.h_dirt >= (elite ? 15u : 17u)) rep.tag_dirty        = true;
        if (r.club_rel_signed >= 45)                 rep.tag_likes_club   = true;
        else if (r.club_rel_signed <= -45)           rep.tag_dislikes_club= true;
    }

    if (!out_of_network) {
        auto add_t = [](char* dst, size_t cap, const char* s) {
            size_t l = strlen(dst);
            if (l > 0 && l + 4 < cap) { strcat(dst, ", "); l += 3; }
            if (l + strlen(s) + 1 < cap) strcat(dst, s);
        };
        if (rep.tag_likes_club)    { add_t(rep.tags_ru, 180, "Симпатизирует нашему клубу"); add_t(rep.tags_en, 180, "Likes our club"); }
        if (rep.tag_dislikes_club) { add_t(rep.tags_ru, 180, "Не любит наш клуб");     add_t(rep.tags_en, 180, "Dislikes our club"); }
        if (rep.tag_big_matches)   { add_t(rep.tags_ru, 180, "Хорош в важных матчах");       add_t(rep.tags_en, 180, "Rises to big matches"); }
        if (rep.tag_consistent)    { add_t(rep.tags_ru, 180, "Играет стабильно");          add_t(rep.tags_en, 180, "Plays consistently"); }
        if (rep.tag_versatile)     { add_t(rep.tags_ru, 180, "Универсален");           add_t(rep.tags_en, 180, "Versatile"); }
        if (rep.tag_injury_prone)  { add_t(rep.tags_ru, 180, "Склонен к травмам");         add_t(rep.tags_en, 180, "Injury prone"); }
        if (rep.tag_inconsistent)  { add_t(rep.tags_ru, 180, "Играет нестабильно");          add_t(rep.tags_en, 180, "Plays inconsistently"); }
        if (rep.tag_dirty)         { add_t(rep.tags_ru, 180, "Играет грубо");         add_t(rep.tags_en, 180, "Plays dirty"); }
        if (!rep.tags_ru[0]) {
            snprintf(rep.tags_ru, sizeof(rep.tags_ru), rep.limited_report ? "Явных недостатков не замечено." : "Недостатков не замечено.");
            snprintf(rep.tags_en, sizeof(rep.tags_en), rep.limited_report ? "No obvious weaknesses." : "No weaknesses found.");
        }
    }

    // Optional DoF 2.0 Head Coach Tactical Opinion (Soft Influence!)
    if (hc_opt && hc_opt->present) {
        int fit = 68;
        if (r.age <= 22 && hc_opt->dna.youngsters >= 13) fit += 14;
        if (r.primary_pos == SC2_POS_W && hc_opt->dna.width >= 13) fit += 10;
        if (r.primary_pos == SC2_POS_AMC && hc_opt->dna.attacking >= 13) fit += 10;
        if (r.role_tier >= DOF2_TIER_STARTER) fit += 10;
        if (rep.tag_injury_prone) fit -= 14;
        fit = std::max(30, std::min(98, fit));
        snprintf(rep.hc_opinion_ru, sizeof(rep.hc_opinion_ru),
                 "%s: подходит на %d%%, %s",
                 hc_opt->name, fit, fit >= 78 ? "отлично впишется" : (fit >= 60 ? "пригодится в составе" : "не подходит под нашу игру"));
        snprintf(rep.hc_opinion_en, sizeof(rep.hc_opinion_en),
                 "%s: %d%% suitable, %s",
                 hc_opt->name, fit, fit >= 78 ? "fits our style" : (fit >= 60 ? "useful for the squad" : "does not fit our style"));
    }
    (void)ru;
    return rep;
}

// Fast ASCII + Cyrillic + Latin diacritic folding for live search (< 1 ms across 35k+ players!)
// Matches "Suarez" <-> "Mario Suárez", "Cestic" <-> "Čestić", "сорокин" <-> "Сорокин", "е" <-> "ё".
static inline void sc2_fold_utf8_for_search_pure(const char* src, char* dst, size_t cap) {
    if (!dst || cap == 0u) return;
    size_t di = 0u;
    if (!src) { dst[0] = '\0'; return; }
    for (size_t i = 0u; src[i] && di + 2u < cap; ) {
        uint8_t c0 = static_cast<uint8_t>(src[i]);
        if (c0 < 0x80u) {
            dst[di++] = (c0 >= 'A' && c0 <= 'Z') ? static_cast<char>(c0 + 32u) : static_cast<char>(c0);
            ++i;
        } else if (c0 == 0xC3u && src[i + 1u]) {
            // Latin-1 Supplement (U+00C0..U+00FF) -> plain lowercase ASCII
            uint8_t c1 = static_cast<uint8_t>(src[i + 1u]);
            char f = 0;
            if ((c1 >= 0x80u && c1 <= 0x86u) || (c1 >= 0xA0u && c1 <= 0xA6u)) f = 'a';
            else if (c1 == 0x87u || c1 == 0xA7u) f = 'c';
            else if ((c1 >= 0x88u && c1 <= 0x8Bu) || (c1 >= 0xA8u && c1 <= 0xABu)) f = 'e';
            else if ((c1 >= 0x8Cu && c1 <= 0x8Fu) || (c1 >= 0xACu && c1 <= 0xAFu)) f = 'i';
            else if (c1 == 0x90u || c1 == 0xB0u) f = 'd';
            else if (c1 == 0x91u || c1 == 0xB1u) f = 'n';
            else if ((c1 >= 0x92u && c1 <= 0x96u) || c1 == 0x98u || (c1 >= 0xB2u && c1 <= 0xB6u) || c1 == 0xB8u) f = 'o';
            else if ((c1 >= 0x99u && c1 <= 0x9Cu) || (c1 >= 0xB9u && c1 <= 0xBCu)) f = 'u';
            else if (c1 == 0x9Du || c1 == 0xBDu || c1 == 0xBFu) f = 'y';
            else if (c1 == 0x9Fu) f = 's'; // ß -> s
            if (f) { dst[di++] = f; }
            else { dst[di++] = static_cast<char>(c0); dst[di++] = static_cast<char>(c1); }
            i += 2u;
        } else if ((c0 == 0xC4u || c0 == 0xC5u) && src[i + 1u]) {
            // Latin Extended-A (č/ć/đ/ł/ń/ř/ś/š/ź/ż/ž etc.) -> plain lowercase ASCII
            uint16_t cp = static_cast<uint16_t>(((c0 & 0x1Fu) << 6) | (static_cast<uint8_t>(src[i + 1u]) & 0x3Fu));
            char f = 0;
            if (cp >= 0x0100u && cp <= 0x0105u) f = 'a';
            else if (cp >= 0x0106u && cp <= 0x010Du) f = 'c';
            else if (cp >= 0x010Eu && cp <= 0x0111u) f = 'd';
            else if (cp >= 0x0112u && cp <= 0x011Bu) f = 'e';
            else if (cp >= 0x011Cu && cp <= 0x0123u) f = 'g';
            else if (cp >= 0x0128u && cp <= 0x0131u) f = 'i';
            else if (cp >= 0x0139u && cp <= 0x0142u) f = 'l';
            else if (cp >= 0x0143u && cp <= 0x0148u) f = 'n';
            else if (cp >= 0x014Cu && cp <= 0x0151u) f = 'o';
            else if (cp >= 0x0154u && cp <= 0x0159u) f = 'r';
            else if (cp >= 0x015Au && cp <= 0x0161u) f = 's';
            else if (cp >= 0x0162u && cp <= 0x0167u) f = 't';
            else if (cp >= 0x0168u && cp <= 0x0173u) f = 'u';
            else if (cp >= 0x0176u && cp <= 0x0178u) f = 'y';
            else if (cp >= 0x0179u && cp <= 0x017Eu) f = 'z';
            if (f) { dst[di++] = f; }
            else { dst[di++] = static_cast<char>(c0); dst[di++] = src[i + 1u]; }
            i += 2u;
        } else if (c0 == 0xD0u && src[i + 1u]) {
            uint8_t c1 = static_cast<uint8_t>(src[i + 1u]);
            if (c1 == 0x81u) { // Ё -> е
                dst[di++] = static_cast<char>(0xD0u); dst[di++] = static_cast<char>(0xB5u);
            } else if (c1 >= 0x90u && c1 <= 0x9Fu) {
                dst[di++] = static_cast<char>(0xD0u); dst[di++] = static_cast<char>(c1 + 0x20u);
            } else if (c1 >= 0xA0u && c1 <= 0xAFu) {
                dst[di++] = static_cast<char>(0xD1u); dst[di++] = static_cast<char>(c1 - 0x20u);
            } else {
                dst[di++] = static_cast<char>(c0); dst[di++] = static_cast<char>(c1);
            }
            i += 2u;
        } else if (c0 == 0xD1u && src[i + 1u]) {
            uint8_t c1 = static_cast<uint8_t>(src[i + 1u]);
            if (c1 == 0x91u) { // ё -> е
                dst[di++] = static_cast<char>(0xD0u); dst[di++] = static_cast<char>(0xB5u);
            } else {
                dst[di++] = static_cast<char>(c0); dst[di++] = static_cast<char>(c1);
            }
            i += 2u;
        } else {
            dst[di++] = static_cast<char>(c0);
            ++i;
        }
    }
    dst[di] = '\0';
}

static inline bool sc2_ci_contains(const char* hay, const char* needle) {
    if (!needle || !needle[0]) return true;
    if (!hay || !hay[0]) return false;
    char hlo[96], nlo[64];
    sc2_fold_utf8_for_search_pure(hay, hlo, sizeof(hlo));
    sc2_fold_utf8_for_search_pure(needle, nlo, sizeof(nlo));
    return strstr(hlo, nlo) != nullptr;
}

// Realistic Targets willingness filter (hides unrealistic high-rep/high-wage stars & free agents for lower-tier clubs!)
struct Sc2ClubPullContext {
    int16_t club_rep;
    int32_t div_rep;           // COMP+0x70 (1..20, 0 if unknown)
    uint8_t pro_status;        // CLUB+0xEA (1=Pro, 2=Semi-Pro, 3=Amateur)
    int16_t squad_avg_ca;
    bool    finance_valid;
    int32_t wage_budget_gbp;   // CF+0x88 weekly wage budget GBP
    int32_t max_squad_wage_gbp;// Highest first-team weekly wage GBP
    uint8_t home_region;
    int32_t home_nation_uid;
};

static inline int32_t sc2_estimate_player_min_wage_gbp_pure(int16_t ca, int16_t pl_rep, uint8_t age, bool is_free_agent) {
    double w = 40.0;
    if (ca <= 75)       w = 40.0 + std::max(0, static_cast<int>(ca) - 40) * 1.8;
    else if (ca <= 95)  w = 105.0 + static_cast<double>(ca - 75) * 9.0;
    else if (ca <= 112) w = 285.0 + static_cast<double>(ca - 95) * 42.0;
    else if (ca <= 128) w = 1000.0 + static_cast<double>(ca - 112) * 150.0;
    else if (ca <= 145) w = 3400.0 + static_cast<double>(ca - 128) * 460.0;
    else                w = 11200.0 + static_cast<double>(ca - 145) * 1150.0;
    if (pl_rep > 4500) {
        double rr = static_cast<double>(pl_rep - 4500) / 5500.0;
        w = std::max(w, 800.0 + rr * rr * 18000.0);
    }
    if (is_free_agent && age >= 33u) w *= 0.72;
    else if (is_free_agent)          w *= 0.85;
    return std::max<int32_t>(30, static_cast<int32_t>(w + 0.5));
}

static inline bool sc2_is_realistic_target_pure(const Sc2IndexRow& r, const Sc2ClubPullContext& c) {
    // Players with strong affection for our club (>= 60 FavClub) are willing to drop further to join!
    const bool loyal_fan = (r.club_rel_signed >= 60);

    // 1. Compute effective club pulling reputation capped realistically by live division & pro status!
    int eff_pull = (c.club_rep > 0 && c.club_rep <= 10000) ? static_cast<int>(c.club_rep) : 4500;
    if (c.div_rep > 0) {
        int div_cap = 10000;
        if      (c.div_rep <= 4)  div_cap = 2100;
        else if (c.div_rep <= 7)  div_cap = 3400; // Tier 4 / Serie D
        else if (c.div_rep <= 10) div_cap = 5000; // Tier 3 / Serie C
        else if (c.div_rep <= 13) div_cap = 6600; // Tier 2 / mid D1
        else if (c.div_rep <= 16) div_cap = 8400; // Upper D1
        if (eff_pull > div_cap) eff_pull = div_cap + ((eff_pull - div_cap) * 15) / 100;
    }
    if (c.pro_status == 2u) {
        if (eff_pull > 3800) eff_pull = 3800;
        eff_pull = (eff_pull * 88) / 100;
    } else if (c.pro_status == 3u) {
        if (eff_pull > 2000) eff_pull = 2000;
    }

    // 2. Reputation gap check (uses ACTUAL_PLAYER+0x0E world rep & +0x10 home rep!)
    int pl_rep = static_cast<int>(std::max(r.rep_world, r.rep_home));
    if (pl_rep > 0) {
        int max_rep = eff_pull + 1350;
        if (r.is_free_agent && r.age >= 34u) max_rep += 450;
        if (loyal_fan) max_rep += 1500;
        if (pl_rep > max_rep) return false;
    }

    // 3. Ability (CA) ceiling relative to squad & tier
    int sq_ca = (c.squad_avg_ca >= 35 && c.squad_avg_ca <= 190) ? static_cast<int>(c.squad_avg_ca) : 95;
    int max_ca = std::max(sq_ca + 22, (eff_pull / 75) + 52);
    if (r.is_free_agent && r.age >= 33u) max_ca += 6;
    if (loyal_fan) max_ca += 14;
    if (c.div_rep > 0 && c.div_rep <= 7 && !loyal_fan) max_ca = std::min(max_ca, 114);
    if (c.pro_status == 2u && !loyal_fan)              max_ca = std::min(max_ca, 116);
    if (c.pro_status == 3u && !loyal_fan)              max_ca = std::min(max_ca, 88);
    if (r.ca > max_ca) return false;

    // 4. Weekly wage affordability (catches €0-fee free agents demanding €10k+/wk in Serie D!)
    if (c.finance_valid && (c.wage_budget_gbp > 0 || c.max_squad_wage_gbp > 0)) {
        int32_t max_offer = std::max(
            static_cast<int32_t>(static_cast<int64_t>(c.max_squad_wage_gbp) * 145LL / 100LL),
            static_cast<int32_t>(static_cast<int64_t>(c.wage_budget_gbp) * 14LL / 100LL));
        if (max_offer < 80) max_offer = 80;
        int32_t est_wage = (r.wage_gbp > 0)
            ? static_cast<int32_t>(static_cast<int64_t>(r.wage_gbp) * ((r.ct_months_left <= 6 || r.is_free_agent) ? 85LL : 100LL) / 100LL)
            : sc2_estimate_player_min_wage_gbp_pure(r.ca, static_cast<int16_t>(pl_rep), r.age, r.is_free_agent != 0u);
        if (!loyal_fan && est_wage > (max_offer * 115) / 100) return false;
    }

    // 5. Lower-division semi-pro/amateur geographical realism (foreign stars won't relocate for D4!)
    if ((c.pro_status >= 2u || (c.div_rep > 0 && c.div_rep <= 7)) && !loyal_fan) {
        bool local_or_reg = (r.region_id == c.home_region) || (c.home_nation_uid > 0 && r.nation_uid == c.home_nation_uid);
        if (!local_or_reg && pl_rep > eff_pull + 300) return false;
    }
    return true;
}

// Hygiene check: verifies NO raw hex, NO internal filenames, and NO raw CA/PA / hidden numbers in UI!
static inline bool sc2_ui_text_has_leak_pure(const char* s) {
    if (!s || !s[0]) return false;
    if (tm2_ui_text_has_leak_pure(s)) return true;
    if (strstr(s, "CA=") || strstr(s, "PA=") || strstr(s, "CA:") || strstr(s, "PA:") ||
        strstr(s, "ca_raw") || strstr(s, "pa_raw") || strstr(s, "SCOUT_MGR") ||
        strstr(s, "ASSIGN_SCOUT")) return true;
    return false;
}

// -----------------------------------------------------------------------------
// 3. SUB-15MS INDEX FILTERING, PRESETS & REAL NATIVE ASKING PRICE (0x00894760)
// -----------------------------------------------------------------------------
static inline void sc2_apply_preset_pure(Sc2FilterQuery& q, uint8_t preset_id) {
    const bool keep_real = q.realistic_only;
    memset(&q, 0, sizeof(q));
    q.region_filter  = -1;
    q.realistic_only = keep_real;
    switch (preset_id) {
        case SC2_PRE_FREE_BOS:
            q.contract_filter = SC2_CT_BOSMAN; // Includes Free + <=6m Bosman!
            break;
        case SC2_PRE_U21_TALENT:
            q.age_filter = SC2_AGE_U21;
            break;
        case SC2_PRE_FIRST_BUD:
            q.budget_only = true;
            q.role_filter = SC2_ROLE_STARTER;
            break;
        case SC2_PRE_UNDERVAL:
            q.undervalued_only = true;
            break;
        default:
            break;
    }
}

// Fast inline UTF-8 case-insensitive comparator (ASCII fast-path + Cyrillic fold, < 1.5 ms on 18,500+ players)
static inline int sc2_ci_cmp_fast(const char* a, const char* b) {
    if (!a) a = "";
    if (!b) b = "";
    const uint8_t* pa = reinterpret_cast<const uint8_t*>(a);
    const uint8_t* pb = reinterpret_cast<const uint8_t*>(b);
    // Ultra-fast pure-ASCII prefix loop (handles >95% of player/club names in 2 cycles/char)
    while (*pa && *pb && ((*pa | *pb) < 0x80u)) {
        uint8_t ca = (*pa >= 'A' && *pa <= 'Z') ? static_cast<uint8_t>(*pa + 32u) : *pa;
        uint8_t cb = (*pb >= 'A' && *pb <= 'Z') ? static_cast<uint8_t>(*pb + 32u) : *pb;
        if (ca != cb) return (ca < cb) ? -1 : 1;
        ++pa; ++pb;
    }
    while (*pa && *pb) {
        uint32_t ca = *pa, cb = *pb;
        if (ca >= 'A' && ca <= 'Z') { ca += 32u; ++pa; }
        else if (ca == 0xD0u && pa[1] >= 0x90u && pa[1] <= 0xAFu) {
            uint8_t b1 = pa[1];
            ca = (b1 <= 0x9Fu) ? (0xD000u | static_cast<uint32_t>(b1 + 0x20u))
                               : (0xD100u | static_cast<uint32_t>(b1 - 0x20u));
            pa += 2;
        } else if ((ca == 0xD0u || ca == 0xD1u) && pa[1]) {
            ca = (ca << 8) | pa[1];
            pa += 2;
        } else { ++pa; }

        if (cb >= 'A' && cb <= 'Z') { cb += 32u; ++pb; }
        else if (cb == 0xD0u && pb[1] >= 0x90u && pb[1] <= 0xAFu) {
            uint8_t b1 = pb[1];
            cb = (b1 <= 0x9Fu) ? (0xD000u | static_cast<uint32_t>(b1 + 0x20u))
                               : (0xD100u | static_cast<uint32_t>(b1 - 0x20u));
            pb += 2;
        } else if ((cb == 0xD0u || cb == 0xD1u) && pb[1]) {
            cb = (cb << 8) | pb[1];
            pb += 2;
        } else { ++pb; }

        if (ca != cb) return (ca < cb) ? -1 : 1;
    }
    return (*pa == *pb) ? 0 : (*pa ? 1 : -1);
}

// Default sort direction on first click of each column
static inline bool sc2_default_sort_asc_pure(uint8_t col) {
    switch (col) {
        case SC2_SORT_NAME:     return true;  // A -> Z
        case SC2_SORT_AGE:      return true;  // young -> old (▲)
        case SC2_SORT_POS:      return true;  // GK -> ST (▲)
        case SC2_SORT_CLUB:     return true;  // A -> Z (free agents at bottom)
        case SC2_SORT_VALUE:    return false; // expensive -> cheap (▼)
        case SC2_SORT_PRICE:    return true;  // cheap -> expensive (▲)
        case SC2_SORT_CONTRACT: return true;  // soonest expiring first (▲)
        case SC2_SORT_ABILITY:  return false; // best Fog stars -> worst (▼)
        default:                return true;
    }
}

static inline void sc2_toggle_sort_pure(uint8_t& sort_col, bool& sort_asc, uint8_t clicked_col) {
    if (clicked_col < SC2_SORT_NAME || clicked_col > SC2_SORT_ABILITY) {
        sort_col = SC2_SORT_NONE;
        sort_asc = true;
        return;
    }
    if (sort_col == clicked_col) {
        sort_asc = !sort_asc;
    } else {
        sort_col = clicked_col;
        sort_asc = sc2_default_sort_asc_pure(clicked_col);
    }
}

// STRICT ZERO-LEAK Fog-of-War half-stars helper matching sc2_build_fog_scout_report_pure identically!
// Returns 0 for Out-of-Range ("Unknown", always placed at bottom), else 2..10 half-stars.
static inline uint8_t sc2_fog_ability_half_stars_pure(
    const Sc2IndexRow& r, const Sc2RegionAccess reg_acc[SC2_REGION_COUNT],
    int16_t squad_avg_ca, uint8_t scout_juda) {
    if (reg_acc[r.region_id % SC2_REGION_COUNT] == SC2_ACC_OUT_OF_RANGE) return 0u;
    int16_t base = (squad_avg_ca >= 40 && squad_avg_ca <= 190) ? squad_avg_ca : 100;
    double hs = 6.0 + (static_cast<double>(r.ca - base) / 6.0);
    int ihs = static_cast<int>(floor(hs + 0.5));
    if (ihs < 2) ihs = 2;
    if (ihs > 10) ihs = 10;
    int eb = (scout_juda >= 16u) ? 0 : ((scout_juda >= 12u) ? 1 : ((scout_juda >= 8u) ? 2 : 3));
    int off = 0;
    if (eb > 0) {
        uint32_t h1 = (static_cast<uint32_t>(r.person_uid) * 2654435761u) ^ 0xA511E9B3u;
        off = static_cast<int>(h1 % static_cast<uint32_t>(eb * 2 + 1)) - eb;
    }
    return static_cast<uint8_t>(std::max(2, std::min(10, ihs + off)));
}

static inline int sc2_filter_index_pure(
    const Sc2IndexRow* rows, int row_count, const Sc2FilterQuery& q,
    const Sc2RegionAccess reg_acc[SC2_REGION_COUNT],
    bool finance_valid, int32_t rem_tb_gbp,
    int out_indices[SC2_MAX_FILTER_HITS], double* out_elapsed_ms = nullptr,
    uint8_t sort_col = SC2_SORT_NONE, bool sort_asc = true,
    int16_t squad_avg_ca = 100, uint8_t scout_juda = 12u,
    const Sc2ClubPullContext* pull_ctx = nullptr) {

    LARGE_INTEGER freq{}, t0{}, t1{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    static int s_sc2_all_hits[SC2_MAX_INDEX_ROWS];
    const bool custom_sort = (sort_col >= SC2_SORT_NAME && sort_col <= SC2_SORT_ABILITY);
    int* dst_buf = custom_sort ? s_sc2_all_hits : out_indices;
    const int dst_cap = custom_sort ? SC2_MAX_INDEX_ROWS : SC2_MAX_FILTER_HITS;

    int hits = 0;
    const bool has_txt = (q.search_text[0] != '\0');
    const int32_t eff_budget = finance_valid ? std::max<int32_t>(0, rem_tb_gbp) : 0;

    for (int i = 0; i < row_count && hits < dst_cap; ++i) {
        const auto& r = rows[i];
        if (r.is_user_club) continue;

        bool in_net = (reg_acc[r.region_id % SC2_REGION_COUNT] != SC2_ACC_OUT_OF_RANGE);
        if (!q.include_out_range && !in_net) continue;
        if (q.region_filter >= 0 && r.region_id != static_cast<uint8_t>(q.region_filter)) continue;
        if (q.nation_filter > 0 && r.nation_uid != q.nation_filter) continue;
        if (q.realistic_only && pull_ctx && !sc2_is_realistic_target_pure(r, *pull_ctx)) continue;
        if (q.pos_filter != SC2_POS_ALL && (r.pos_mask & static_cast<uint16_t>(1u << q.pos_filter)) == 0u) continue;

        if (q.age_filter == SC2_AGE_U19  && r.age > 19u) continue;
        if (q.age_filter == SC2_AGE_U21  && r.age > 21u) continue;
        if (q.age_filter == SC2_AGE_2227 && (r.age < 22u || r.age > 27u)) continue;
        if (q.age_filter == SC2_AGE_28P  && r.age < 28u) continue;

        if (q.contract_filter == SC2_CT_FREE   && !r.is_free_agent) continue;
        if (q.contract_filter == SC2_CT_BOSMAN && !r.is_free_agent && (r.ct_months_left < 0 || r.ct_months_left > 6)) continue;
        if (q.contract_filter == SC2_CT_LE12M  && !r.is_free_agent && (r.ct_months_left < 0 || r.ct_months_left > 12)) continue;
        if (q.contract_filter == SC2_CT_LOAN   && !r.is_loaned) continue;

        int32_t eff_price = r.is_free_agent ? 0 : (r.asking_gbp > 0 ? r.asking_gbp : r.value_gbp);
        if (q.budget_only) {
            if (!finance_valid) continue; // STRICT vtable guard 0x010EFE14!
            if (eff_price > eff_budget) continue;
        }
        if (q.undervalued_only) {
            if (r.is_free_agent || r.value_gbp < 50000 || eff_price <= 0 || eff_price >= r.value_gbp) continue;
        }

        if (q.role_filter == SC2_ROLE_STAR     && r.role_tier != DOF2_TIER_STAR) continue;
        if (q.role_filter == SC2_ROLE_STARTER  && r.role_tier < DOF2_TIER_STARTER) continue; // Starter+
        if (q.role_filter == SC2_ROLE_ROTATION && r.role_tier != DOF2_TIER_ROTATION) continue;
        if (q.role_filter == SC2_ROLE_PROSPECT && r.role_tier != DOF2_TIER_PROSPECT) continue;

        if (has_txt && !sc2_ci_contains(r.name, q.search_text) && !sc2_ci_contains(r.club_name, q.search_text)) continue;

        dst_buf[hits++] = i;
    }

    int out_count = std::min(hits, SC2_MAX_FILTER_HITS);

    if (custom_sort) {
        static uint8_t s_sc2_fog_hs[SC2_MAX_INDEX_ROWS];
        if (hits > 1 && sort_col == SC2_SORT_ABILITY) {
            for (int k = 0; k < hits; ++k) {
                int idx = dst_buf[k];
                s_sc2_fog_hs[idx] = sc2_fog_ability_half_stars_pure(rows[idx], reg_acc, squad_avg_ca, scout_juda);
            }
        }
        if (hits > 1) {
            auto cmp_col = [&](int a, int b) -> bool {
                const auto& ra = rows[a];
                const auto& rb = rows[b];
                switch (sort_col) {
                    case SC2_SORT_NAME: {
                        int d = sc2_ci_cmp_fast(ra.name, rb.name);
                        if (d != 0) return sort_asc ? (d < 0) : (d > 0);
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_AGE: {
                        if (ra.age != rb.age) return sort_asc ? (ra.age < rb.age) : (ra.age > rb.age);
                        if (ra.value_gbp != rb.value_gbp) return ra.value_gbp > rb.value_gbp;
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_POS: {
                        if (ra.primary_pos != rb.primary_pos) return sort_asc ? (ra.primary_pos < rb.primary_pos) : (ra.primary_pos > rb.primary_pos);
                        int d = sc2_ci_cmp_fast(ra.name, rb.name);
                        if (d != 0) return d < 0;
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_CLUB: {
                        const bool fa_a = (ra.is_free_agent != 0u || !ra.club_name[0] || (ra.club_name[0] == '-' && ra.club_name[1] == '\0'));
                        const bool fa_b = (rb.is_free_agent != 0u || !rb.club_name[0] || (rb.club_name[0] == '-' && rb.club_name[1] == '\0'));
                        if (fa_a != fa_b) return !fa_a; // Free agents ALWAYS neatly at bottom!
                        if (!fa_a) {
                            int d = sc2_ci_cmp_fast(ra.club_name, rb.club_name);
                            if (d != 0) return sort_asc ? (d < 0) : (d > 0);
                        }
                        int dn = sc2_ci_cmp_fast(ra.name, rb.name);
                        if (dn != 0) return dn < 0;
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_VALUE: {
                        const bool has_a = (ra.value_gbp > 0);
                        const bool has_b = (rb.value_gbp > 0);
                        if (has_a != has_b) return has_a; // "-" ALWAYS at bottom!
                        if (ra.value_gbp != rb.value_gbp) return sort_asc ? (ra.value_gbp < rb.value_gbp) : (ra.value_gbp > rb.value_gbp);
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_PRICE: {
                        const bool has_a = (ra.is_free_agent != 0u || ra.asking_gbp > 0);
                        const bool has_b = (rb.is_free_agent != 0u || rb.asking_gbp > 0);
                        if (has_a != has_b) return has_a; // Unknown "-" ALWAYS at bottom!
                        const int32_t pa = ra.is_free_agent ? 0 : ra.asking_gbp;
                        const int32_t pb = rb.is_free_agent ? 0 : rb.asking_gbp;
                        if (pa != pb) return sort_asc ? (pa < pb) : (pa > pb);
                        if (ra.value_gbp != rb.value_gbp) return ra.value_gbp > rb.value_gbp;
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_CONTRACT: {
                        // Group 0: dated contracts (sorted by expiry year + months), Group 1: loaned, Group 2: free agents ("-")
                        const int ga = ra.is_free_agent ? 2 : (ra.is_loaned ? 1 : 0);
                        const int gb = rb.is_free_agent ? 2 : (rb.is_loaned ? 1 : 0);
                        if (ga != gb) return ga < gb; // Loans & Free agents always predictably after dated contracts!
                        if (ga == 0) {
                            const int ya = ra.ct_exp_year ? static_cast<int>(ra.ct_exp_year) : static_cast<int>(era_start_year() + 2u);
                            const int yb = rb.ct_exp_year ? static_cast<int>(rb.ct_exp_year) : static_cast<int>(era_start_year() + 2u);
                            if (ya != yb) return sort_asc ? (ya < yb) : (ya > yb);
                            const int ma = (ra.ct_months_left >= 0) ? static_cast<int>(ra.ct_months_left) : 24;
                            const int mb = (rb.ct_months_left >= 0) ? static_cast<int>(rb.ct_months_left) : 24;
                            if (ma != mb) return sort_asc ? (ma < mb) : (ma > mb);
                        }
                        if (ra.value_gbp != rb.value_gbp) return ra.value_gbp > rb.value_gbp;
                        return ra.person_uid < rb.person_uid;
                    }
                    case SC2_SORT_ABILITY: {
                        // STRICT ZERO-LEAK Fog-of-War star rating ONLY (NO raw CA/PA tie-breaker!)
                        const uint8_t ha = s_sc2_fog_hs[a];
                        const uint8_t hb = s_sc2_fog_hs[b];
                        const bool known_a = (ha > 0u);
                        const bool known_b = (hb > 0u);
                        if (known_a != known_b) return known_a; // Out-of-range "Unknown" ALWAYS at bottom!
                        if (ha != hb) return sort_asc ? (ha < hb) : (ha > hb);
                        // Secondary tie-breaker: Value -> Price (NEVER raw CA/PA!)
                        if (ra.value_gbp != rb.value_gbp) return ra.value_gbp > rb.value_gbp;
                        const int32_t pa = ra.is_free_agent ? 0 : ra.asking_gbp;
                        const int32_t pb = rb.is_free_agent ? 0 : rb.asking_gbp;
                        if (pa != pb) return pa > pb;
                        return ra.person_uid < rb.person_uid;
                    }
                    default:
                        return a < b;
                }
            };
            // Partial sort top 256 (15+ full pages instantaneously in < 2ms even on 18,500+ players!)
            int sort_n = std::min(hits, std::min(out_count, 256));
            std::partial_sort(dst_buf, dst_buf + sort_n, dst_buf + hits, cmp_col);
        }
        if (out_count > 0) memcpy(out_indices, dst_buf, sizeof(int) * static_cast<size_t>(out_count));
    } else if (hits > 1) {
        // Default smart order (by PA for U21 preset, discount ratio for Undervalued, CA otherwise!)
        int sort_cap = std::min(hits, 512);
        if (q.age_filter == SC2_AGE_U21 || q.age_filter == SC2_AGE_U19 || q.role_filter == SC2_ROLE_PROSPECT) {
            std::partial_sort(out_indices, out_indices + sort_cap, out_indices + hits, [&](int a, int b) {
                if (rows[a].pa != rows[b].pa) return rows[a].pa > rows[b].pa;
                return rows[a].ca > rows[b].ca;
            });
        } else if (q.undervalued_only) {
            std::partial_sort(out_indices, out_indices + sort_cap, out_indices + hits, [&](int a, int b) {
                int da = rows[a].value_gbp - rows[a].asking_gbp;
                int db = rows[b].value_gbp - rows[b].asking_gbp;
                return da > db;
            });
        } else {
            std::partial_sort(out_indices, out_indices + sort_cap, out_indices + hits, [&](int a, int b) {
                if (rows[a].ca != rows[b].ca) return rows[a].ca > rows[b].ca;
                return rows[a].value_gbp > rows[b].value_gbp;
            });
        }
    }

    QueryPerformanceCounter(&t1);
    if (out_elapsed_ms && freq.QuadPart > 0) {
        *out_elapsed_ms = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
    }
    return out_count;
}

// VEH-guarded live call to FM 2006's real Asking Price function (ACTUAL_PLAYER::vt[9] = 0x00894760, ret 0x14)!
struct Sc2AskCtx {
    const void* pl;
    const void* sell_club;
    const void* buy_club;
    int32_t     out_price;
    bool        ok;
};

static void __cdecl sc2_fetch_live_asking_price_inner(void* raw) {
    auto* c = reinterpret_cast<Sc2AskCtx*>(raw);
    c->ok = false;
    c->out_price = 0;
    if (!c || !dof_is_heap_ptr(c->pl) || !dof_is_heap_ptr(c->sell_club) || g_orig_ir_mc_tick == nullptr) return;
    if (*reinterpret_cast<const uintptr_t*>(c->pl) != VA_SC2_VT_ACTUAL_PLAYER) return;
    if (*reinterpret_cast<const uintptr_t*>(c->sell_club) != VA_DOF2_VT_CLUB) return;
    using AskFn = int32_t (__thiscall*)(const void*, const void*, const void*, const void*, uint32_t, uint32_t);
    int32_t p = reinterpret_cast<AskFn>(VA_SC2_ASKING_PRICE_FN)(c->pl, c->sell_club, c->buy_club, nullptr, 0u, 0u);
    if (p > 0 && p < 300000000) {
        c->out_price = p;
        c->ok = true;
    }
}

static inline int sc2_enrich_visible_asking_prices(const void* buyer_club) {
    if (!g_sc2.rows || !g_sc2.index_valid || g_orig_ir_mc_tick == nullptr) return 0;
    int start = g_sc2.page * sc2_page_rows();
    int end   = std::min(g_sc2.filtered_count, start + sc2_page_rows());
    int updated = 0;
    for (int i = start; i < end; ++i) {
        auto& r = g_sc2.rows[g_sc2.filtered_indices[i]];
        if (r.ask_live_ok || r.is_free_agent || !r.actual_player_ptr || !r.club_ptr) continue;
        Sc2AskCtx ctx{ r.actual_player_ptr, r.club_ptr, buyer_club, 0, false };
        if (run_guarded_call(&sc2_fetch_live_asking_price_inner, &ctx) && ctx.ok) {
            if (r.asking_gbp != ctx.out_price) ++updated;
            r.asking_gbp = ctx.out_price;
            g_sc2.live_ask_calls_ok++;
        }
        r.ask_live_ok = 1u;
    }
    return updated;
}

// Pure sidecar JSON persistence for Scouting Shortlist UIDs (max 32 UIDs, ~300 B)
static inline bool sc2_append_shortlist_json_pure(const int32_t* uids, int count, char* buf, size_t cap, size_t& pos) {
    if (!buf || pos >= cap) return false;
    int n = std::max(0, std::min(SC2_MAX_SHORTLIST, count));
    int w = snprintf(buf + pos, cap - pos, ",\n  \"sc2_shortlist\": [");
    if (w < 0 || pos + static_cast<size_t>(w) + 4 >= cap) return false;
    pos += static_cast<size_t>(w);
    for (int i = 0; i < n; ++i) {
        if (!uids || uids[i] <= 0) continue;
        w = snprintf(buf + pos, cap - pos, "%s%d", (i > 0) ? "," : "", uids[i]);
        if (w < 0 || pos + static_cast<size_t>(w) + 4 >= cap) return false;
        pos += static_cast<size_t>(w);
    }
    w = snprintf(buf + pos, cap - pos, "]");
    if (w < 0 || pos + static_cast<size_t>(w) >= cap) return false;
    pos += static_cast<size_t>(w);
    return true;
}

static inline int sc2_parse_shortlist_json_pure(const char* json, int32_t out_uids[SC2_MAX_SHORTLIST]) {
    if (!out_uids) return 0;
    memset(out_uids, 0, sizeof(int32_t) * SC2_MAX_SHORTLIST);
    if (!json || !json[0]) return 0;
    const char* p = strstr(json, "\"sc2_shortlist\"");
    if (!p) return 0;
    p = strchr(p, '[');
    if (!p) return 0;
    ++p;
    int cnt = 0;
    while (*p && *p != ']' && cnt < SC2_MAX_SHORTLIST) {
        while (*p && (*p == ' ' || *p == ',' || *p == '\t' || *p == '\r' || *p == '\n')) ++p;
        if (*p == ']' || !*p) break;
        char* endp = nullptr;
        long v = strtol(p, &endp, 10);
        if (endp == p) break;
        if (v > 0) {
            bool dup = false;
            for (int j = 0; j < cnt; ++j) if (out_uids[j] == static_cast<int32_t>(v)) { dup = true; break; }
            if (!dup) out_uids[cnt++] = static_cast<int32_t>(v);
        }
        p = endp;
    }
    return cnt;
}

static inline bool sc2_toggle_shortlist_uid_pure(int32_t uids[SC2_MAX_SHORTLIST], int& count, int32_t person_uid, bool* out_added = nullptr) {
    if (out_added) *out_added = false;
    if (!uids || person_uid <= 0) return false;
    int ex = -1;
    for (int k = 0; k < count && k < SC2_MAX_SHORTLIST; ++k) {
        if (uids[k] == person_uid) { ex = k; break; }
    }
    if (ex >= 0) {
        for (int j = ex; j + 1 < count; ++j) uids[j] = uids[j + 1];
        count--;
        if (count >= 0 && count < SC2_MAX_SHORTLIST) uids[count] = 0;
        if (out_added) *out_added = false;
        return true;
    }
    if (count < SC2_MAX_SHORTLIST) {
        uids[count++] = person_uid;
        if (out_added) *out_added = true;
        return true;
    }
    return false;
}

// Helper: extracts HUMAN_NON_PLAYER->vt[+0xF4]() argument used by SCOUT_MGR (0x0132C298) & SHORTLIST_MAN (0x013304C0)
// Verified verbatim at 0x004E8366..0x004E8377 and 0x004E829F..0x004E82B2!
static inline void* sc2_get_human_mgr_f4_arg(void* human_mgr_person) {
    if (!dof_is_readable_mem(human_mgr_person, 8u)) return nullptr;
    const uint8_t* hm = reinterpret_cast<const uint8_t*>(human_mgr_person);
    uintptr_t cur_vt = *reinterpret_cast<const uintptr_t*>(hm);
    void* iface_ptr = nullptr;
    if (cur_vt == VA_DOF_VT_HUMAN_NP_PERSON) {
        iface_ptr = const_cast<uint8_t*>(hm);
    } else if (cur_vt == VA_DOF_VT_HUMAN_NP) {
        const int32_t* vbt = *reinterpret_cast<const int32_t* const*>(hm + 4u);
        if (!dof_is_readable_mem(vbt, 8u)) return nullptr;
        int32_t vboff = vbt[1];
        if (vboff < 0x10 || vboff > 0x4000) return nullptr;
        iface_ptr = const_cast<uint8_t*>(hm + 4 + vboff);
    } else {
        return nullptr;
    }
    if (!dof_is_readable_mem(iface_ptr, 8u)) return nullptr;
    const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(iface_ptr);
    if (!is_plausible_ptr(vt) || vt[0xF4u / 4u] < 0x00401000u || vt[0xF4u / 4u] >= 0x00E80000u) return nullptr;
    using GetF4Fn = void* (__thiscall*)(void*);
    return reinterpret_cast<GetF4Fn>(vt[0xF4u / 4u])(iface_ptr);
}

// Binary-verified check against g_SCOUT_MANAGER (0x0132C298 -> 0x00782360)
struct Sc2ScoutCheckCtx {
    int32_t person_uid;
    bool    is_scouted;
    bool    ok;
    int16_t mgr_count;
    uintptr_t dbg_target;
    uintptr_t dbg_human;
    uintptr_t dbg_hum_f4;
};

static void __cdecl sc2_is_player_being_scouted_inner(void* raw) {
    auto* c = reinterpret_cast<Sc2ScoutCheckCtx*>(raw);
    c->ok = false; c->is_scouted = false; c->mgr_count = 0;
    c->dbg_target = 0u; c->dbg_human = 0u; c->dbg_hum_f4 = 0u;
    if (!c || c->person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return;
    const uint8_t* smgr = reinterpret_cast<const uint8_t*>(VA_DOF_SCOUT_MGR_GLOB);
    if (dof_is_readable_mem(smgr, 0x48u)) {
        c->mgr_count = *reinterpret_cast<const int16_t*>(smgr + 0x44u);
    }
    void* person_db = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    void* target_p  = dof_find_person_iface_by_uid_pure(person_db, c->person_uid);
    void* human_p   = dof_get_active_human_person_iface_live();
    void* hum_f4    = sc2_get_human_mgr_f4_arg(human_p);
    c->dbg_target   = reinterpret_cast<uintptr_t>(target_p);
    c->dbg_human    = reinterpret_cast<uintptr_t>(human_p);
    c->dbg_hum_f4   = reinterpret_cast<uintptr_t>(hum_f4);
    if (!dof_is_readable_mem(target_p, 0x20u) || !hum_f4) return;
    using IsScoutedFn = uint8_t (__thiscall*)(void*, void*, void*);
    uint8_t r = reinterpret_cast<IsScoutedFn>(VA_DOF_SCOUT_IS_SCOUTED)(
        reinterpret_cast<void*>(VA_DOF_SCOUT_MGR_GLOB), target_p, hum_f4);
    c->is_scouted = (r != 0u);
    c->ok = true;
}

static inline bool sc2_is_player_being_scouted_live(int32_t person_uid, Sc2ScoutCheckCtx* out_dbg = nullptr) {
    if (person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return false;
    Sc2ScoutCheckCtx ctx{ person_uid, false, false, 0, 0u, 0u, 0u };
    bool ran = run_guarded_call(&sc2_is_player_being_scouted_inner, &ctx);
    if (out_dbg) *out_dbg = ctx;
    return ran && ctx.ok && ctx.is_scouted;
}

// Binary-verified native "Scout Player" dialog ('scp?' @ 0x004F53C7) or confirm ('scp!' @ 0x004F549F) on active PERSON_SCREEN!
struct Sc2TriggerScoutDlgCtx {
    int32_t person_uid;
    bool    auto_confirm; // false => opens native "Scout Player" Yes/No dialog ('scp?'), true => confirms ('scp!')
    bool    screen_ready;
    bool    ok;
};

static void __cdecl sc2_trigger_native_scout_on_person_screen_inner(void* raw) {
    auto* c = reinterpret_cast<Sc2TriggerScoutDlgCtx*>(raw);
    c->ok = false; c->screen_ready = false;
    if (!c || c->person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return;

    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_readable_mem(active_scr, 0x220u)) return;
    const uintptr_t* svt = *reinterpret_cast<const uintptr_t* const*>(active_scr);
    if (reinterpret_cast<uintptr_t>(svt) != VA_DOF_VT_PERSON_SCREEN) return;

    // Verify PERSON_SCREEN+0x210 matches target person_uid!
    const uint8_t* scr_person = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(active_scr) + 0x210u);
    if (!dof_is_readable_mem(scr_person, 0x20u)) return;
    int32_t scr_uid = *reinterpret_cast<const int32_t*>(scr_person + 0x14u);
    if (scr_uid != c->person_uid) return;
    c->screen_ready = true;

    uint32_t ev_id = c->auto_confirm ? DOF_FOURCC_SCP_BANG : DOF_FOURCC_SCP_Q;
    using EvCtorFn    = void*   (__thiscall*)(void*, uint32_t, uint32_t);
    using EvDtorFn    = void    (__thiscall*)(void*);
    using HandleEvFn  = uint8_t (__thiscall*)(void*, uint32_t, void*);

    alignas(8) uint8_t ev[0x80] = {};
    reinterpret_cast<EvCtorFn>(VA_DOF_SI_EVT_CTOR)(ev, ev_id, 0u);
    uint8_t handled = reinterpret_cast<HandleEvFn>(svt[5])(active_scr, ev_id, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_SI_EVT_DTOR)(ev);
    c->ok = (handled != 0u);
}

// Binary-verified native Client->Server Shortlist Add ('slpr' @ 0x004F5961) & Remove (0x0078A130 @ 0x004E82C3)
struct Sc2ShortlistNativeCtx {
    int32_t person_uid;
    bool    add;
    bool    ok;
};

static void __cdecl sc2_native_shortlist_toggle_inner(void* raw) {
    auto* c = reinterpret_cast<Sc2ShortlistNativeCtx*>(raw);
    c->ok = false;
    if (!c || c->person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return;
    void* person_db = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    void* target_p  = dof_find_person_iface_by_uid_pure(person_db, c->person_uid);
    void* human_p   = dof_get_active_human_person_iface_live();
    if (!dof_is_readable_mem(target_p, 0x20u) || !dof_is_readable_mem(human_p, 0x20u)) return;

    using StrCtorFn = void* (__thiscall*)(void*);
    using StrDtorFn = void  (__thiscall*)(void*);

    if (c->add) {
        void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
        if (!dof_is_readable_mem(active_scr, 0x80u)) return;
        using MsgCtorFn    = void* (__thiscall*)(void*, uint8_t);
        using MsgSetTypeFn = void  (__thiscall*)(void*, uint32_t);
        using ScrAttachFn  = void  (__thiscall*)(void*, void*, uint32_t);
        using WritePersFn  = uint8_t (__thiscall*)(void*, void*, void*, uint32_t);
        using WriteU8Fn    = uint8_t (__thiscall*)(void*, uint8_t);
        using WriteStrFn   = uint8_t (__thiscall*)(void*, const void*);
        using MsgSendFn    = void  (__thiscall*)(void*);
        using MsgDtor1Fn   = void  (__thiscall*)(void*);
        using MsgDtor2Fn   = void  (__thiscall*)(void*);

        alignas(8) uint8_t msg[0x100] = {};
        alignas(8) uint8_t empty_str[0x18] = {};
        reinterpret_cast<StrCtorFn>(VA_DOF_SI_STR_CTOR_EMPTY)(empty_str);
        reinterpret_cast<MsgCtorFn>(VA_DOF_SI_MSG_CTOR)(msg, 1u);
        reinterpret_cast<MsgSetTypeFn>(VA_DOF_SI_MSG_SET_TYPE)(msg, DOF_FOURCC_SLPR);
        uint32_t cid = *reinterpret_cast<const uint32_t*>(VA_DOF_CLIENT_ID_GLOB);
        reinterpret_cast<ScrAttachFn>(VA_DOF_SCR_ATTACH_MSG)(active_scr, msg, cid);
        // Binary-verified at 0x004F59B5..0x004F5A01: embedded SI_STREAM is at msg + 0x08!
        reinterpret_cast<WritePersFn>(VA_DOF_DB_WRITE_PERSON)(reinterpret_cast<void*>(VA_DOF_DB_REF_GLOB), target_p, msg + 8u, 0u);
        reinterpret_cast<WritePersFn>(VA_DOF_DB_WRITE_PERSON)(reinterpret_cast<void*>(VA_DOF_DB_REF_GLOB), human_p,  msg + 8u, 0u);
        reinterpret_cast<WriteU8Fn>(VA_DOF_STREAM_WRITE_U8)(msg + 8u, 0u); // 0 = Indefinite
        reinterpret_cast<WriteStrFn>(VA_DOF_STREAM_WRITE_STR)(msg + 8u, empty_str);
        reinterpret_cast<MsgSendFn>(VA_DOF_SI_MSG_SEND)(msg);
        reinterpret_cast<MsgDtor1Fn>(VA_DOF_SI_MSG_DTOR1)(msg);
        reinterpret_cast<MsgDtor2Fn>(VA_DOF_SI_MSG_DTOR2)(msg + 0x68u);
        reinterpret_cast<StrDtorFn>(VA_DOF_FM_STR_DTOR)(empty_str);
        c->ok = true;
    } else {
        void* hum_f4 = sc2_get_human_mgr_f4_arg(human_p);
        if (!hum_f4) return;
        alignas(8) uint8_t empty_str[0x18] = {};
        reinterpret_cast<StrCtorFn>(VA_DOF_SI_STR_CTOR_EMPTY)(empty_str);
        using SlRemFn = uint8_t (__thiscall*)(void*, void*, void*, void*, void*);
        uint8_t rem = reinterpret_cast<SlRemFn>(VA_DOF_SHORTLIST_REM)(
            reinterpret_cast<void*>(VA_DOF_SHORTLIST_MAN_GLOB), target_p, hum_f4, human_p, empty_str);
        reinterpret_cast<StrDtorFn>(VA_DOF_FM_STR_DTOR)(empty_str);
        c->ok = (rem != 0u);
    }
}

static inline bool sc2_native_shortlist_toggle_live(int32_t person_uid, bool add) {
    if (person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return false;
    Sc2ShortlistNativeCtx ctx{ person_uid, add, false };
    return run_guarded_call(&sc2_native_shortlist_toggle_inner, &ctx) && ctx.ok;
}

// Poll hook called on UI thread: once PERSON_SCREEN finishes loading for pending_scout_uid, fires native 'scp?' dialog!
static inline bool sc2_poll_pending_scout_dialog_live() {
    if (g_sc2.pending_scout_uid <= 0 || g_orig_ir_mc_tick == nullptr) return false;
    DWORD now = GetTickCount();
    DWORD arm_ms = g_sc2.pending_scout_deadline_ms - 4500u;
    if ((now - arm_ms) < 150u) return false;
    if (now > g_sc2.pending_scout_deadline_ms) {
        log_newgame_diag("SC2_SEND_SCOUT_TIMEOUT: person_uid=%d", g_sc2.pending_scout_uid);
        g_sc2.pending_scout_uid = 0;
        g_sc2.pending_scout_auto_confirm = false;
        return false;
    }
    Sc2TriggerScoutDlgCtx ctx{ g_sc2.pending_scout_uid, g_sc2.pending_scout_auto_confirm, false, false };
    if (run_guarded_call(&sc2_trigger_native_scout_on_person_screen_inner, &ctx) && ctx.screen_ready) {
        int32_t uid = g_sc2.pending_scout_uid;
        bool ac     = g_sc2.pending_scout_auto_confirm;
        g_sc2.pending_scout_uid = 0;
        g_sc2.pending_scout_auto_confirm = false;
        log_newgame_diag("SC2_SEND_SCOUT_DIALOG: person_uid=%d auto_confirm=%d ok=%d", uid, ac ? 1 : 0, ctx.ok ? 1 : 0);
        return ctx.ok;
    }
    return false;
}

// -----------------------------------------------------------------------------
// 4. LIVE FULL-DATABASE INDEX BUILDER (g_PERSON_DB 0x014EAA54 -> Flat RAM!)
// -----------------------------------------------------------------------------
static inline void sc2_refilter_live_now(const void* buyer_club) {
    if (!g_sc2.rows || !g_sc2.index_valid) { g_sc2.filtered_count = 0; return; }
    Sc2ClubPullContext pctx{
        g_sc2.club_rep, g_sc2.div_rep, g_sc2.pro_status, g_sc2.squad_avg_ca,
        g_sc2.finance_valid, g_sc2.wage_budget_gbp, g_sc2.max_squad_wage_gbp,
        g_sc2.home_region, g_sc2.home_nation_uid
    };
    g_sc2.filtered_count = sc2_filter_index_pure(
        g_sc2.rows, g_sc2.index_count, g_sc2.query, g_sc2.region_access,
        g_sc2.finance_valid, g_sc2.rem_transfer_budget_gbp,
        g_sc2.filtered_indices, &g_sc2.last_filter_ms,
        g_sc2.sort_col, g_sc2.sort_asc, g_sc2.squad_avg_ca, g_sc2.best_juda, &pctx);
    if (g_sc2.page * sc2_page_rows() >= g_sc2.filtered_count) g_sc2.page = 0;
    if (g_sc2.selected_hit_idx >= g_sc2.filtered_count) g_sc2.selected_hit_idx = 0;
    // If Price sort enriched visible rows with live Asking Prices, re-sort visible slice cleanly!
    int upd = sc2_enrich_visible_asking_prices(buyer_club);
    if (upd > 0 && g_sc2.sort_col == SC2_SORT_PRICE && g_sc2.filtered_count > 1) {
        int p0 = g_sc2.page * sc2_page_rows();
        int p1 = std::min(g_sc2.filtered_count, p0 + sc2_page_rows());
        bool asc = g_sc2.sort_asc;
        std::sort(g_sc2.filtered_indices + p0, g_sc2.filtered_indices + p1, [&](int a, int b) {
            const auto& ra = g_sc2.rows[a];
            const auto& rb = g_sc2.rows[b];
            bool ha = (ra.is_free_agent != 0u || ra.asking_gbp > 0);
            bool hb = (rb.is_free_agent != 0u || rb.asking_gbp > 0);
            if (ha != hb) return ha;
            int32_t pa = ra.is_free_agent ? 0 : ra.asking_gbp;
            int32_t pb = rb.is_free_agent ? 0 : rb.asking_gbp;
            if (pa != pb) return asc ? (pa < pb) : (pa > pb);
            if (ra.value_gbp != rb.value_gbp) return ra.value_gbp > rb.value_gbp;
            return ra.person_uid < rb.person_uid;
        });
    }
}

static inline void sc2_sync_live_index(
    const uint8_t* h_club, const uint8_t* h_team, int32_t club_uid, const char* club_name,
    uint32_t club_primary_rgb, int32_t nat_uid, int32_t abs_day, uint8_t campus_scout_lv,
    const uint8_t* live_cf_ptr, bool force_rebuild = false) {

    if (!dof_is_heap_ptr(h_club) || !dof_is_heap_ptr(h_team)) return;

    g_sc2.club_uid         = club_uid;
    g_sc2.club_primary_rgb = club_primary_rgb ? club_primary_rgb : 0x2563EBu;
    snprintf(g_sc2.club_name, sizeof(g_sc2.club_name), "%s", (club_name && club_name[0]) ? club_name : "Club");

    int16_t cur_yr = static_cast<int16_t>(era_start_year()); uint8_t cur_mo = 7, cur_da = 20;
    campus2_abs_day_to_ymd_pure(abs_day, &cur_yr, &cur_mo, &cur_da);

    // Resolve home region from club's real NATION* (via team->get_nation -> NATION+0xC8 CONTINENT*)
    g_sc2.home_nation_uid = nat_uid;
    void* nat_ptr = mf_find_nation_by_uid(nat_uid);
    g_sc2.home_region = static_cast<uint8_t>(dof_is_heap_ptr(nat_ptr)
        ? sc2_region_from_nation_ptr(reinterpret_cast<const uint8_t*>(nat_ptr))
        : sc2_map_nation_to_region_pure(nat_uid, 3));

    int16_t h_rep = *reinterpret_cast<const int16_t*>(h_team + 0x6Cu);
    if (h_rep < 100 || h_rep > 10000) h_rep = 4500;
    g_sc2.club_rep   = h_rep;
    g_sc2.pro_status = h_club[0xEAu];
    {
        int32_t drep = 0, duid = -1;
        finance_sync_read_club_div(h_club, &drep, &duid);
        g_sc2.div_rep = drep;
    }
    g_sc2.campus_scout_lv = (campus_scout_lv >= 1u && campus_scout_lv <= 5u)
                          ? campus_scout_lv : campus2_default_scouting_lv_pure(h_rep);

    // Default Realistic Targets ON once per live save so Serie D doesn't start flooded with La Liga stars!
    if (!g_sc2.realistic_default_init) {
        g_sc2.realistic_default_init = true;
        g_sc2.query.realistic_only   = true;
    }

    // STRICT VTABLE GUARD 0x010EFE14 before reading CLUB_FINANCE+0x1C transfer budget & +0x88 wage budget!
    g_sc2.finance_valid           = false;
    g_sc2.rem_transfer_budget_gbp = 0;
    g_sc2.wage_budget_gbp         = 0;
    if (dof_is_heap_ptr(live_cf_ptr) && dof2_is_actual_cf_vt_strict(*reinterpret_cast<const uintptr_t*>(live_cf_ptr), false)) {
        g_sc2.finance_valid           = true;
        int32_t tb = *reinterpret_cast<const int32_t*>(live_cf_ptr + 0x1Cu);
        int32_t wb = *reinterpret_cast<const int32_t*>(live_cf_ptr + 0x88u);
        g_sc2.rem_transfer_budget_gbp = (tb >= 0 && tb < 900000000) ? tb : 0;
        g_sc2.wage_budget_gbp         = (wb >= 0 && wb < 50000000)  ? wb : 0;
    }

    // Native Club Scout Count (0x00A2C1E0)
    if (g_orig_ir_mc_tick != nullptr) {
        using ClubU8Fn = uint8_t (__thiscall*)(const void*);
        uint8_t sc = reinterpret_cast<ClubU8Fn>(VA_SC2_CLUB_SCOUT_CNT)(h_club);
        g_sc2.native_scout_count = (sc <= 40u) ? sc : 0u;
    }

    // Only rebuild the full 30,500+ index when club/date changed or not yet built!
    if (!force_rebuild && g_sc2.index_valid && g_sc2.index_club_uid == club_uid && g_sc2.index_abs_day == abs_day) {
        sc2_compute_region_access_pure(g_sc2.home_region, g_sc2.campus_scout_lv,
                                       g_sc2.scouts, g_sc2.scout_list_count, g_sc2.region_access);
        return;
    }

    LARGE_INTEGER freq{}, t0{}, t1{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    if (!g_sc2.rows) {
        g_sc2.rows = reinterpret_cast<Sc2IndexRow*>(
            VirtualAlloc(nullptr, sizeof(Sc2IndexRow) * SC2_MAX_INDEX_ROWS, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!g_sc2.rows) return;
    }

    // 1. Compute user club's real squad CA & wage benchmarks (for role tiers & Realistic Targets filter!)
    memset(g_sc2.role_top1_ca, 0, sizeof(g_sc2.role_top1_ca));
    memset(g_sc2.role_starter_avg_ca, 0, sizeof(g_sc2.role_starter_avg_ca));
    g_sc2.squad_avg_ca       = 95;
    g_sc2.max_squad_wage_gbp = 0;
    {
        int16_t sq_n = *reinterpret_cast<const int16_t*>(h_team + 0x88u);
        if (sq_n > 0 && sq_n <= 96) {
            StepArray* sq_arr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(h_team + 0x80u));
            int sum_all = 0, cnt_all = 0, rsum[6] = {}, rcnt[6] = {};
            for (int16_t si = 0; si < sq_n; ++si) {
                const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(sq_arr, si));
                const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
                if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr) || !dof_is_heap_ptr(ppl)) continue;
                int16_t ca = *reinterpret_cast<const int16_t*>(ppl + 0x14u);
                if (ca < 1 || ca > 200) continue;
                const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ppl + 0xACu);
                uint8_t rg = dof_role_group_from_pdata(pd) % 6u;
                sum_all += ca; cnt_all++;
                if (ca > g_sc2.role_top1_ca[rg]) g_sc2.role_top1_ca[rg] = ca;
                rsum[rg] += ca; rcnt[rg]++;
                // Track highest first-team weekly wage for Realistic Targets affordability check
                if (dof_is_heap_ptr(pp) && dof_is_heap_ptr(pp - 0x6C)) {
                    int8_t cc = *reinterpret_cast<const int8_t*>(pp - 0x64u);
                    const uint8_t* const* ca_arr = (cc > 0 && cc <= 8) ? *reinterpret_cast<const uint8_t* const* const*>(pp - 0x68u) : nullptr;
                    if (dof_is_heap_ptr(ca_arr)) {
                        for (int8_t ci = 0; ci < cc; ++ci) {
                            const uint8_t* ct = ca_arr[ci];
                            if (dof_is_heap_ptr(ct) && *reinterpret_cast<const void* const*>(ct + 0x08u) == h_club &&
                                dof_is_player_contract_vt(*reinterpret_cast<const uintptr_t*>(ct))) {
                                int32_t wg = *reinterpret_cast<const int32_t*>(ct + 0x10u);
                                if (wg > g_sc2.max_squad_wage_gbp && wg < 2000000) g_sc2.max_squad_wage_gbp = wg;
                                break;
                            }
                        }
                    }
                }
            }
            if (cnt_all > 0) {
                g_sc2.squad_avg_ca = static_cast<int16_t>(sum_all / cnt_all);
                for (int r = 0; r < 6; ++r) {
                    g_sc2.role_starter_avg_ca[r] = (rcnt[r] > 0)
                        ? static_cast<int16_t>((rsum[r] / rcnt[r] + g_sc2.role_top1_ca[r]) / 2)
                        : g_sc2.squad_avg_ca;
                }
            }
        }
    }

    // 2. Single linear pass over g_PERSON_DB (0x014EAA54): collect club scouts + index ALL players + countries!
    g_sc2.scout_list_count     = 0;
    g_sc2.best_juda            = 8u;
    g_sc2.best_judp            = 8u;
    g_sc2.best_scout_name[0]   = '\0';
    g_sc2.index_count          = 0;
    g_sc2.nation_count         = 0;
    g_sc2.total_persons_scanned= 0;
    memset(g_sc2.region_totals, 0, sizeof(g_sc2.region_totals));

    void* pdb = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    StepArray* parr = dof_is_heap_ptr(pdb)
                    ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(pdb) + 0x04u)
                    : nullptr;
    if (dof_is_heap_ptr(parr) && dof_is_heap_ptr(parr->data) && parr->count > 0 && parr->count <= 450000) {
        g_sc2.total_persons_scanned = parr->count;
        for (int32_t pi = 0; pi < parr->count; ++pi) {
            const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(parr, pi));
            const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr, *pnp = nullptr;
            if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, &pnp)) continue;
            if (!dof_is_heap_ptr(pif) || !dof_is_heap_ptr(pp)) continue;
            if ((*reinterpret_cast<const uint16_t*>(pif + 0x1Cu) & 0x0401u) != 0u) continue;
            if (!dof_is_heap_ptr(pp - 0xD8u)) continue;

            int32_t puid = *reinterpret_cast<const int32_t*>(pif + 0x14u);

            // (A) Collect User Club's Hired Scouts (job == 0x0E or contracted as Scout!)
            if (dof_is_heap_ptr(pnp) && g_sc2.scout_list_count < SC2_MAX_CLUB_SCOUTS) {
                uint8_t pjob = *reinterpret_cast<const uint8_t*>(pp - 0x88u);
                int8_t c_cnt = *reinterpret_cast<const int8_t*>(pp - 0x64u);
                const uint8_t* const* c_arr = (c_cnt > 0 && c_cnt <= 8)
                    ? *reinterpret_cast<const uint8_t* const* const*>(pp - 0x68u) : nullptr;
                bool is_our_scout = false;
                if (dof_is_heap_ptr(c_arr)) {
                    for (int8_t ci = 0; ci < c_cnt; ++ci) {
                        const uint8_t* ct = c_arr[ci];
                        if (!dof_is_heap_ptr(ct)) continue;
                        if (*reinterpret_cast<const void* const*>(ct + 0x08u) != h_club) continue;
                        uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(ct);
                        uint8_t cjob = (cvt == VA_DOF_VT_FULL_CONTRACT) ? ct[0x45u] : pjob;
                        if (cjob == 0x0Eu || pjob == 0x0Eu) { is_our_scout = true; break; }
                    }
                }
                if (is_our_scout) {
                    int16_t np_ca = *reinterpret_cast<const int16_t*>(pnp + 0x0Eu);
                    const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(pnp + 0x3Cu);
                    uint8_t ja = 10u, jp = 10u;
                    if (dof_is_heap_ptr(npd)) {
                        ja = dof2_scale_np_attr_pure(np_ca, npd[0x38u]);
                        jp = dof2_scale_np_attr_pure(np_ca, npd[0x39u]);
                    }
                    auto& sc = g_sc2.scouts[g_sc2.scout_list_count++];
                    memset(&sc, 0, sizeof(sc));
                    sc.person_uid      = puid;
                    dof_read_person_name_from_p_utf8(pp, puid, sc.name, sizeof(sc.name));
                    sc.juda            = ja;
                    sc.judp            = jp;
                    const uint8_t* snat= *reinterpret_cast<const uint8_t* const*>(pp - 0xACu);
                    sc.nat_region      = static_cast<uint8_t>(sc2_region_from_nation_ptr(snat));
                    sc.assigned_region = -1;
                    if ((ja + jp) >= (g_sc2.best_juda + g_sc2.best_judp) || !g_sc2.best_scout_name[0]) {
                        g_sc2.best_juda = ja;
                        g_sc2.best_judp = jp;
                        snprintf(g_sc2.best_scout_name, sizeof(g_sc2.best_scout_name), "%s", sc.name);
                    }
                }
            }

            // (B) Index ALL ACTUAL_PLAYER entries into flat contiguous RAM table!
            if (!dof_is_heap_ptr(ppl) || g_sc2.index_count >= SC2_MAX_INDEX_ROWS) continue;
            int16_t ca = *reinterpret_cast<const int16_t*>(ppl + 0x14u);
            int16_t pa = *reinterpret_cast<const int16_t*>(ppl + 0x16u);
            if (ca <= 0 || ca > 200) continue;
            if (pa < ca || pa > 200) pa = ca;

            auto& r = g_sc2.rows[g_sc2.index_count++];
            memset(&r, 0, sizeof(r));
            r.person_uid        = puid;
            r.actual_player_ptr = ppl;
            r.ca                = ca;
            r.pa                = pa;
            {
                int16_t rw = *reinterpret_cast<const int16_t*>(ppl + 0x0Eu);
                int16_t rh = *reinterpret_cast<const int16_t*>(ppl + 0x10u);
                r.rep_world = (rw >= 0 && rw <= 10000) ? rw : 0;
                r.rep_home  = (rh >= 0 && rh <= 10000) ? rh : 0;
            }
            int32_t val = *reinterpret_cast<const int32_t*>(ppl + 0x1Cu);
            r.value_gbp = (val >= 0 && val < 300000000) ? val : 0;

            int16_t byr = *reinterpret_cast<const int16_t*>(pp - 0xB6u);
            int age = (byr >= 1950 && byr <= cur_yr) ? (cur_yr - byr) : 23;
            r.age = static_cast<uint8_t>(std::max(15, std::min(48, age)));

            dof_read_person_name_from_p_utf8(pp, puid, r.name, sizeof(r.name));

            // Playing Data: 8-bucket position mask + hidden Fog-of-War attributes!
            const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ppl + 0xACu);
            sc2_classify_positions_from_pdata_pure(pd, &r.pos_mask, &r.primary_pos);
            r.role_group_6 = dof_role_group_from_pdata(pd) % 6u;
            r.role_tier = static_cast<uint8_t>(dof2_classify_positional_tier_pure(
                ca, r.age, g_sc2.role_top1_ca[r.role_group_6],
                g_sc2.role_starter_avg_ca[r.role_group_6], g_sc2.squad_avg_ca));
            if (dof_is_heap_ptr(pd)) {
                r.h_dirt = dof2_scale_pl_hidden_pure(pd[0x5Eu]);
                r.h_cons = dof2_scale_pl_hidden_pure(pd[0x61u]);
                r.h_imp  = dof2_scale_pl_hidden_pure(pd[0x64u]);
                r.h_ip   = dof2_scale_pl_hidden_pure(pd[0x65u]);
                r.h_vers = dof2_scale_pl_hidden_pure(pd[0x66u]);
            }

            // Contract, Club, Loan status & Asking Price initial estimate (enriched lazily via 0x00894760!)
            int8_t c_cnt = *reinterpret_cast<const int8_t*>(pp - 0x64u);
            const uint8_t* const* c_arr = (c_cnt > 0 && c_cnt <= 8)
                ? *reinterpret_cast<const uint8_t* const* const*>(pp - 0x68u) : nullptr;
            const uint8_t* full_ct = nullptr;
            const uint8_t* own_club = nullptr;
            bool loaned = false;
            if (dof_is_heap_ptr(c_arr)) {
                for (int8_t ci = 0; ci < c_cnt; ++ci) {
                    const uint8_t* ct = c_arr[ci];
                    if (!dof_is_heap_ptr(ct)) continue;
                    uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(ct);
                    if (cvt == VA_DOF_VT_LOAN_CONTRACT) { loaned = true; continue; }
                    if (dof_is_player_contract_vt(cvt)) {
                        if (!full_ct || cvt == VA_DOF_VT_FULL_CONTRACT) {
                            full_ct  = ct;
                            own_club = *reinterpret_cast<const uint8_t* const*>(ct + 0x08u);
                        }
                    }
                }
            }
            if (!dof_is_heap_ptr(own_club)) {
                const uint8_t* ptm = *reinterpret_cast<const uint8_t* const*>(pp - 0x8Cu);
                if (dof_is_heap_ptr(ptm) && ptm[0x40u] == 0u) {
                    own_club = *reinterpret_cast<const uint8_t* const*>(ptm + 0x38u);
                }
            }

            r.is_loaned = loaned ? 1u : 0u;
            if (dof_is_heap_ptr(own_club) && *reinterpret_cast<const uintptr_t*>(own_club) == VA_DOF2_VT_CLUB) {
                r.club_ptr     = own_club;
                r.club_uid     = *reinterpret_cast<const int32_t*>(own_club + 0x14u);
                r.is_user_club = (own_club == h_club) ? 1u : 0u;
                dof_read_club_name_utf8(own_club, r.club_uid, r.club_name, sizeof(r.club_name));
                r.is_free_agent = 0u;
                // Contract expiry months & wage
                if (dof_is_heap_ptr(full_ct)) {
                    int32_t wg = *reinterpret_cast<const int32_t*>(full_ct + 0x10u);
                    r.wage_gbp = (wg > 0 && wg < 2000000) ? wg : 0;
                    uint16_t edoy = *reinterpret_cast<const uint16_t*>(full_ct + 0x20u);
                    uint16_t eyr  = *reinterpret_cast<const uint16_t*>(full_ct + 0x22u);
                    if (eyr >= 2020u && eyr <= 2060u) {
                        r.ct_exp_year = static_cast<int16_t>(eyr);
                        int32_t exp_abs = static_cast<int32_t>(eyr) * 365 + std::min<int32_t>(364, edoy);
                        int32_t diff_d  = exp_abs - abs_day;
                        r.ct_months_left = static_cast<int16_t>(std::max<int32_t>(0, diff_d / 30));
                    } else {
                        r.ct_months_left = 24;
                    }
                } else {
                    r.ct_months_left = 24;
                }
                // Fast initial Asking Price estimate (replaced by live 0x00894760 for displayed/selected rows!)
                int32_t est = r.value_gbp;
                if (r.ct_months_left <= 6)       est = (est * 55) / 100;
                else if (r.ct_months_left <= 12) est = (est * 78) / 100;
                else if (r.age <= 21)            est = (est * 135) / 100;
                else                             est = (est * 115) / 100;
                r.asking_gbp = est;
            } else {
                r.is_free_agent  = 1u;
                r.ct_months_left = -1;
                r.asking_gbp     = 0;
                snprintf(r.club_name, sizeof(r.club_name), "Free Agent");
            }

            // Region & Country assignment: player's current club's nation (where they play!) or player nationality for free agents!
            const uint8_t* reg_nat = nullptr;
            if (dof_is_heap_ptr(own_club) && *reinterpret_cast<const uintptr_t*>(own_club) == VA_DOF2_VT_CLUB) {
                reg_nat = *reinterpret_cast<const uint8_t* const*>(own_club + 0xDCu); // Verified CLUB+0xDC NATION*
            }
            if (!dof_is_heap_ptr(reg_nat) || *reinterpret_cast<const uintptr_t*>(reg_nat) != VA_SC2_VT_NATION) {
                reg_nat = *reinterpret_cast<const uint8_t* const*>(pp - 0xACu); // PERSON primary NATION*
            }
            r.region_id = static_cast<uint8_t>(sc2_region_from_nation_ptr(reg_nat));
            if (dof_is_heap_ptr(reg_nat) && *reinterpret_cast<const uintptr_t*>(reg_nat) == VA_SC2_VT_NATION) {
                int32_t rn_uid = *reinterpret_cast<const int32_t*>(reg_nat + 0x14u);
                r.nation_uid = rn_uid;
                if (rn_uid > 0 && !r.is_user_club) {
                    int found_n = -1;
                    for (int ni = 0; ni < g_sc2.nation_count; ++ni) {
                        if (g_sc2.nations[ni].nation_uid == rn_uid) { found_n = ni; break; }
                    }
                    if (found_n >= 0) {
                        g_sc2.nations[found_n].player_count++;
                    } else if (g_sc2.nation_count < SC2_MAX_NATIONS) {
                        auto& ne = g_sc2.nations[g_sc2.nation_count++];
                        memset(&ne, 0, sizeof(ne));
                        ne.nation_uid   = rn_uid;
                        ne.region_id    = r.region_id;
                        ne.player_count = 1;
                        extract_fm_str_utf8(reg_nat + 0x20u, ne.name, sizeof(ne.name));
                        if (!ne.name[0]) extract_fm_str_utf8(reg_nat + 0x1Cu, ne.name, sizeof(ne.name));
                        if (!ne.name[0]) snprintf(ne.name, sizeof(ne.name), "Nation %d", rn_uid);
                    }
                }
            }
            if (!r.is_user_club) g_sc2.region_totals[r.region_id]++;

            // Relationships [p-0x34] vs user's club (FavClub=3 / DislClub=4)
            const uint8_t* rels = *reinterpret_cast<const uint8_t* const*>(pp - 0x34u);
            if (dof_is_heap_ptr(rels)) {
                int16_t rcnt = *reinterpret_cast<const int16_t*>(rels + 0x08u);
                const uint8_t* rdata = *reinterpret_cast<const uint8_t* const*>(rels + 0x04u);
                if (rcnt > 0 && rcnt <= 32 && dof_is_heap_ptr(rdata)) {
                    for (int16_t ri = 0; ri < rcnt; ++ri) {
                        const uint8_t* ent = rdata + ri * 8;
                        if (*reinterpret_cast<const void* const*>(ent) == h_club) {
                            uint8_t rt = ent[5];
                            int8_t str = static_cast<int8_t>(std::min<uint8_t>(100u, ent[6]));
                            if (rt == 3u) r.club_rel_signed = str;
                            else if (rt == 4u) r.club_rel_signed = static_cast<int8_t>(-str);
                            break;
                        }
                    }
                }
            }
        }
    }

    // Sort discovered countries alphabetically (with user's home nation first for instant access!)
    if (g_sc2.nation_count > 1) {
        int32_t hn = g_sc2.home_nation_uid;
        std::sort(g_sc2.nations, g_sc2.nations + g_sc2.nation_count, [hn](const Sc2NationEntry& a, const Sc2NationEntry& b) {
            if ((a.nation_uid == hn) != (b.nation_uid == hn)) return a.nation_uid == hn;
            return sc2_ci_cmp_fast(a.name, b.name) < 0;
        });
    }

    sc2_compute_region_access_pure(g_sc2.home_region, g_sc2.campus_scout_lv,
                                   g_sc2.scouts, g_sc2.scout_list_count, g_sc2.region_access);
    QueryPerformanceCounter(&t1);
    if (freq.QuadPart > 0) {
        g_sc2.last_index_ms = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
    }
    g_sc2.index_valid    = true;
    g_sc2.index_club_uid = club_uid;
    g_sc2.index_abs_day  = abs_day;
    sc2_refilter_live_now(h_club);
}

static inline void sc2_free_index_memory() {
    if (g_sc2.rows) {
        VirtualFree(g_sc2.rows, 0, MEM_RELEASE);
        g_sc2.rows = nullptr;
    }
    g_sc2.index_valid = false;
    g_sc2.index_count = 0;
    g_sc2.filtered_count = 0;
}

// -----------------------------------------------------------------------------
// 5. WORLD MAP: NINE FOOTBALL REGIONS, EUROPE ENLARGED ON THE RIGHT
// -----------------------------------------------------------------------------
// Outlines of nine football regions, simplified from Natural Earth 1:110m (public domain, naturalearthdata.com).
// Records: region (0..8, 9 = open grid line), number of points, x, y, ... in a 4000-unit wide sheet; -1 ends the list.
static constexpr float kSc2WorldH = 2030.f;
static const int16_t kSc2World[3953] = {
0,34,1856,531,1846,540,1805,540,1803,549,1771,548,1745,535,1756,497,1737,474,1719,469,1719,458,1753,459,1751,442,1761,449,1812,420,1829,395,1867,389,1875,
382,1872,368,1887,368,1898,382,1916,375,1934,385,1945,423,1913,435,1916,446,1938,460,1948,453,1962,457,1968,466,1958,487,1932,490,1912,481,1875,497,1850,
497,1,7,1708,384,1699,407,1662,413,1673,398,1669,384,1695,366,1715,374,1,22,1725,389,1742,390,1744,382,1724,371,1723,357,1717,363,1713,343,1728,317,1750,
317,1737,332,1760,330,1745,354,1756,355,1781,397,1794,400,1787,413,1791,421,1713,440,1707,437,1736,419,1715,411,1728,406,2,7,1921,55,1948,51,1987,63,1966,
67,1952,87,1941,87,1894,55,2,39,2090,173,2068,179,2067,188,2084,196,2076,206,2090,221,2085,232,2095,242,2093,250,2109,260,2078,291,2024,300,2007,288,2007,
255,2043,230,2027,218,2010,222,2001,231,2004,239,1969,261,1963,280,1981,297,1972,313,1961,316,1952,352,1939,351,1933,362,1920,363,1892,305,1871,322,1857,
325,1842,318,1837,272,1894,238,1935,195,1977,169,2059,153,2090,161,2079,165,2,4,2017,48,2033,51,1998,58,1951,49,2,7,1887,368,1872,368,1869,342,1894,330,
1891,341,1898,347,1884,361,2,13,1631,211,1647,212,1643,221,1653,229,1597,251,1557,245,1568,239,1548,232,1567,226,1547,223,1556,215,1572,213,1585,222,3,5,
2202,742,2192,717,2201,689,2210,686,2210,692,3,23,2103,556,2114,570,2100,571,2086,583,2081,574,2067,572,2053,576,2062,584,2056,586,2042,579,2045,601,2059,
612,2059,621,2048,617,2052,624,2044,626,2049,639,2031,633,2010,591,2020,573,2062,562,2081,566,2081,559,3,25,2211,648,2210,636,2192,633,2184,642,2165,644,
2154,636,2130,643,2104,635,2087,612,2092,601,2084,594,2096,580,2115,579,2119,568,2142,570,2170,556,2189,556,2230,572,2267,563,2293,570,2295,582,2310,590,
2303,594,2315,628,2216,633,3,18,1745,535,1771,548,1803,549,1803,558,1776,571,1767,584,1766,604,1755,621,1737,635,1709,635,1690,645,1683,631,1654,632,1656,
612,1648,605,1660,574,1655,541,1673,530,3,22,1932,490,1934,503,1915,506,1918,525,1949,557,1958,557,1990,583,1988,589,1970,579,1965,589,1973,602,1962,616,
1956,617,1961,601,1953,585,1901,551,1889,528,1874,521,1856,531,1850,497,1875,497,1912,481,3,5,1933,615,1954,612,1950,636,1917,621,1918,614,3,5,1865,572,
1877,568,1885,578,1883,598,1868,598,4,257,2399,559,2396,544,2381,539,2365,518,2377,519,2375,508,2395,508,2394,494,2390,485,2368,482,2331,503,2322,518,2351,
559,2377,582,2367,583,2363,611,2351,604,2350,592,2329,604,2310,590,2295,582,2293,570,2267,563,2264,547,2202,508,2218,494,2211,488,2227,479,2180,493,2182,
502,2200,505,2198,510,2170,521,2152,507,2165,499,2161,496,2130,489,2119,511,2110,513,2099,548,2103,556,2081,559,2081,566,2062,562,2020,573,2010,591,2001,
582,2002,560,1988,549,1959,534,1945,511,1934,515,1934,503,1932,490,1958,487,1968,466,1962,457,1948,453,1938,460,1916,446,1913,435,1945,423,1934,385,1972,
370,1995,376,2012,365,2013,334,2023,329,2041,339,2043,321,2030,309,2079,305,2090,298,2078,291,2109,260,2093,250,2095,242,2085,232,2090,221,2076,206,2084,
196,2067,188,2068,179,2090,173,2100,168,2143,179,2192,200,2195,208,2170,218,2117,210,2135,219,2140,239,2163,246,2156,234,2161,229,2187,237,2195,234,2186,
225,2206,212,2225,217,2229,208,2212,185,2240,189,2248,197,2236,198,2238,205,2247,210,2309,182,2317,182,2310,190,2358,181,2372,189,2379,180,2366,173,2370,
169,2456,191,2459,185,2433,174,2420,154,2436,130,2468,140,2466,150,2504,187,2495,214,2507,216,2522,196,2512,180,2495,172,2495,159,2477,149,2488,141,2481,
133,2510,153,2500,144,2512,140,2553,146,2528,123,2582,119,2570,113,2574,105,2679,91,2679,81,2694,77,2734,90,2764,88,2803,97,2808,103,2783,116,2830,127,2843,
122,2923,131,2913,122,2949,124,3028,157,3022,145,3098,149,3077,138,3082,133,3176,140,3231,157,3287,156,3330,174,3393,172,3425,184,3431,180,3409,166,3520,
180,3593,231,3574,236,3632,267,3609,264,3585,276,3580,300,3553,290,3538,301,3508,300,3516,323,3537,331,3566,370,3553,377,3564,393,3550,397,3560,411,3556,
425,3471,343,3466,328,3479,325,3490,283,3476,264,3465,265,3471,276,3462,291,3434,274,3413,279,3411,301,3428,310,3393,315,3384,305,3366,303,3359,310,3293,
311,3269,371,3314,385,3315,378,3328,379,3357,395,3392,462,3391,493,3377,536,3366,544,3347,537,3338,553,3334,550,3318,512,3341,510,3333,461,3293,471,3260,
447,3237,443,3187,399,3154,390,3127,393,3123,400,3137,411,3138,437,3127,446,3080,435,3047,452,3020,449,2995,435,2959,438,2932,421,2889,410,2886,425,2895,
433,2888,443,2823,428,2764,462,2765,483,2740,478,2741,504,2715,513,2734,539,2727,543,2730,551,2654,537,2648,549,2620,546,2593,576,2572,568,2558,541,2541,
531,2507,534,2459,503,2430,512,2442,566,2416,551,4,5,2553,48,2581,40,2633,54,2642,64,2625,65,4,3,2654,59,2689,66,2649,74,4,4,3006,96,3080,100,3086,109,3041,
111,4,13,2292,123,2283,122,2300,111,2295,106,2311,100,2376,87,2401,90,2325,115,2307,138,2336,158,2300,158,2277,149,2273,143,4,10,3357,377,3440,454,3419,449,
3426,470,3454,495,3440,487,3440,498,3390,425,3358,392,3363,385,4,11,3558,190,3624,214,3608,205,3638,206,3675,218,3659,225,3677,241,3585,217,3578,220,3593,
231,3520,180,5,10,1005,1964,1024,1982,1059,1994,1058,2001,1039,1997,1032,2007,996,1999,939,1967,988,1985,989,1969,5,104,950,1967,932,1959,912,1932,899,1907,
905,1882,885,1878,891,1865,885,1841,900,1846,894,1815,885,1811,888,1830,880,1828,871,1769,857,1738,864,1667,851,1614,851,1502,842,1457,762,1402,705,1290,
684,1275,681,1254,702,1223,699,1216,694,1223,686,1216,686,1199,697,1171,714,1162,737,1125,730,1075,738,1053,760,1042,772,1017,792,1015,815,997,823,1002,811,
1012,812,1047,821,1036,818,1019,835,1013,838,1001,860,1025,885,1024,902,1032,911,1024,943,1023,931,1027,935,1034,955,1043,957,1055,977,1063,1002,1094,1044,
1097,1078,1120,1088,1154,1095,1157,1089,1184,1112,1186,1113,1201,1123,1192,1162,1206,1166,1223,1181,1218,1227,1226,1264,1255,1285,1260,1297,1293,1293,1317,
1249,1378,1245,1450,1228,1511,1216,1526,1182,1532,1146,1555,1137,1569,1138,1611,1091,1697,1079,1705,1063,1704,1032,1689,1062,1727,1056,1753,1040,1761,1002,
1763,1013,1790,979,1796,986,1810,1000,1810,1006,1818,990,1832,994,1854,976,1862,977,1873,1006,1886,1007,1900,996,1908,986,1937,1009,1960,994,1960,982,1968,
987,1982,5,4,1092,1960,1084,1953,1094,1945,1121,1949,6,220,337,370,331,361,344,324,318,323,303,305,282,297,266,298,247,286,171,310,217,281,49,354,-46,374,
62,340,111,313,81,320,83,313,74,318,78,311,54,317,71,303,54,301,50,291,60,278,106,256,156,248,173,234,125,238,115,235,117,222,170,211,178,211,167,217,189,
217,189,192,182,188,197,181,337,151,347,153,345,159,453,171,483,181,588,161,595,174,618,165,607,175,640,170,687,181,693,187,673,194,687,197,726,193,728,200,
752,184,773,182,781,192,804,197,835,195,852,185,863,189,852,202,891,179,881,166,916,144,931,151,929,165,915,171,931,173,919,186,941,176,945,185,934,194,937,
203,983,168,1008,171,1016,178,994,204,968,213,945,211,800,286,775,313,789,315,782,339,799,336,844,363,873,366,859,392,858,408,867,422,893,402,896,372,947,
346,952,325,945,315,967,300,981,267,1026,265,1041,283,1059,284,1045,313,1057,323,1105,294,1115,340,1106,349,1144,373,1143,385,1154,392,1148,408,1087,436,
1014,436,939,485,1006,452,1024,450,1031,457,1016,467,1014,494,1026,501,1046,499,1064,483,1067,498,989,533,980,532,984,520,1009,508,976,510,923,540,917,551,
923,562,874,572,896,572,870,575,849,602,844,593,845,609,828,627,833,598,828,614,820,612,827,617,823,652,736,713,730,734,736,781,727,806,716,807,712,797,699,
736,680,740,667,729,626,732,624,747,570,739,517,774,495,848,511,902,529,912,570,901,589,869,632,861,633,871,615,910,609,907,604,936,596,946,647,944,666,955,
655,1017,674,1049,691,1051,709,1039,738,1053,730,1075,726,1059,715,1049,698,1059,702,1070,696,1074,657,1057,639,1032,636,1040,629,1035,630,1017,607,990,610,
984,562,975,521,941,496,949,411,910,389,885,393,850,358,801,361,788,334,750,333,717,326,711,316,708,308,732,332,785,335,820,348,834,339,842,317,813,320,794,
293,769,308,756,295,741,292,689,282,675,260,666,253,601,255,581,309,504,327,465,344,468,340,481,352,466,356,454,339,433,324,427,337,406,328,400,6,5,1071,
134,1065,127,1074,122,1094,123,1101,133,6,10,1030,114,978,109,986,92,965,87,1013,87,1008,95,1017,100,1090,99,1094,103,1083,111,6,18,1148,416,1122,442,1131,
437,1137,440,1132,445,1157,450,1150,461,1159,458,1158,475,1149,488,1137,486,1141,472,1123,484,1116,484,1127,477,1117,474,1082,474,1120,429,6,8,946,226,974,
248,962,252,947,243,912,257,914,249,900,251,936,222,6,44,1052,142,1086,134,1109,146,1106,151,1125,148,1152,165,1153,177,1131,183,1162,195,1169,206,1183,207,
1148,231,1132,213,1118,215,1112,222,1129,239,1128,253,1119,262,1089,248,1101,272,1059,259,1051,252,1057,249,1036,235,1003,241,997,237,1011,227,1052,225,
1081,202,1082,192,1055,181,1064,178,1048,165,989,167,959,162,955,158,970,152,957,152,984,129,1025,121,1011,129,1011,136,1056,122,1060,134,6,5,939,120,983,
120,926,142,916,142,922,131,6,3,731,94,815,77,788,90,6,5,927,63,964,65,960,74,921,69,934,66,6,7,345,453,337,463,322,456,317,442,307,439,309,431,337,435,6,7,
680,115,745,116,752,125,642,156,644,151,631,144,679,123,6,12,860,93,876,96,857,107,796,114,786,110,811,105,760,104,802,90,840,101,844,91,858,87,865,88,6,20,
821,128,833,135,818,155,838,167,815,173,808,183,780,177,701,186,702,180,682,178,682,167,734,162,685,160,714,151,687,148,753,127,759,129,747,135,795,131,793,
147,6,9,862,133,879,134,877,126,894,121,920,122,904,131,912,136,879,152,857,137,6,4,950,89,929,107,900,100,911,92,6,9,1018,50,1068,40,1093,49,1097,59,1055,
70,1024,70,1021,65,1036,58,1021,58,6,16,1080,38,1195,24,1327,28,1223,54,1170,59,1180,60,1173,68,1100,94,1027,90,1057,75,1080,79,1066,69,1103,59,1099,49,
1143,47,1097,47,6,5,875,171,878,178,867,183,841,175,865,165,6,11,816,886,849,889,869,905,863,911,838,908,827,920,815,911,795,914,790,904,817,904,804,890,6,
63,1441,32,1515,20,1604,20,1649,27,1563,34,1630,33,1635,36,1624,41,1686,35,1713,40,1645,50,1664,50,1642,65,1638,77,1645,85,1616,89,1630,94,1628,104,1618,
105,1627,115,1606,116,1615,121,1611,125,1585,127,1592,141,1570,139,1591,149,1591,159,1573,161,1559,150,1559,158,1546,164,1583,165,1392,225,1347,262,1347,
273,1327,297,1311,298,1301,287,1280,287,1262,249,1263,203,1312,168,1283,176,1273,172,1286,157,1312,160,1279,147,1296,136,1290,110,1282,105,1286,101,1268,94,
1204,95,1190,84,1234,80,1185,73,1264,58,1271,54,1252,50,1312,36,1415,30,1456,37,6,10,694,838,747,847,796,880,749,886,758,878,745,873,740,860,701,851,702,
845,660,856,7,86,2284,1337,2284,1413,2270,1433,2243,1446,2207,1478,2216,1537,2175,1567,2179,1574,2168,1612,2105,1679,2083,1690,2043,1689,2006,1703,1989,
1689,1990,1656,1953,1588,1941,1513,1909,1453,1909,1419,1933,1363,1934,1343,1911,1258,1870,1199,1883,1137,1878,1127,1866,1112,1832,1119,1811,1089,1779,1091,
1728,1113,1693,1106,1649,1118,1584,1066,1560,1020,1537,1001,1536,980,1525,963,1544,926,1546,883,1536,869,1552,829,1591,770,1638,736,1644,697,1675,673,1689,
649,1735,658,1781,636,1881,625,1889,627,1889,634,1900,632,1891,678,1952,701,1958,714,2001,731,2013,720,2014,701,2031,692,2125,722,2151,712,2164,721,2192,
717,2202,742,2191,770,2169,738,2217,826,2215,838,2233,854,2243,905,2255,914,2268,945,2319,993,2322,1004,2315,1008,2334,1027,2397,1012,2425,1007,2419,1046,
2394,1103,2368,1140,2285,1221,2271,1253,2264,1271,2273,1285,2269,1310,7,13,2399,1363,2413,1417,2404,1418,2404,1435,2362,1555,2340,1565,2323,1556,2316,1523,
2333,1473,2328,1443,2335,1425,2360,1419,2379,1401,8,187,3334,550,3338,553,3329,562,3335,573,3317,589,3353,624,3368,651,3367,659,3349,668,3339,669,3320,634,
3328,632,3294,614,3292,592,3277,587,3244,602,3248,579,3237,572,3202,605,3238,628,3247,617,3269,624,3274,631,3258,636,3245,661,3261,670,3295,710,3299,721,
3292,725,3307,737,3308,761,3301,763,3282,816,3251,843,3189,863,3187,879,3180,880,3177,863,3159,859,3129,888,3127,898,3177,955,3186,1009,3137,1054,3134,1035,
3113,1024,3099,1001,3075,994,3076,983,3065,983,3058,1045,3067,1045,3076,1072,3116,1110,3129,1164,3119,1165,3091,1142,3072,1086,3049,1058,3048,1066,3050,
1012,3021,930,3000,948,2984,943,2982,911,2936,843,2924,842,2923,857,2906,853,2881,862,2877,882,2859,892,2827,936,2803,945,2803,1028,2774,1064,2761,1050,
2714,944,2696,864,2668,871,2650,853,2655,848,2651,842,2625,825,2609,803,2547,808,2493,798,2480,777,2458,787,2442,782,2415,767,2394,733,2379,730,2367,735,
2381,769,2399,784,2410,813,2411,794,2419,798,2424,824,2452,823,2479,789,2488,821,2513,831,2529,850,2514,878,2505,881,2505,900,2475,926,2438,938,2436,950,
2392,974,2324,994,2311,932,2263,865,2253,829,2200,764,2202,742,2210,692,2210,686,2201,689,2211,648,2216,633,2315,628,2303,594,2310,590,2329,604,2350,592,
2351,604,2363,611,2369,622,2390,632,2427,631,2423,601,2413,596,2414,586,2406,585,2406,573,2428,572,2412,554,2403,558,2404,569,2399,559,2416,551,2442,566,
2430,512,2459,503,2507,534,2541,531,2558,541,2572,568,2593,576,2620,546,2648,549,2654,537,2730,551,2727,543,2734,539,2715,513,2741,504,2740,478,2765,483,
2764,462,2823,428,2888,443,2895,433,2886,425,2889,410,2932,421,2959,438,2995,435,3020,449,3047,452,3080,435,3127,446,3138,437,3137,411,3123,400,3127,393,
3154,390,3187,399,3237,443,3260,447,3293,471,3333,461,3341,510,3318,512,8,30,3613,1222,3659,1241,3677,1265,3698,1274,3701,1282,3688,1283,3691,1293,3732,
1341,3697,1334,3675,1303,3658,1297,3638,1306,3639,1317,3628,1322,3608,1319,3584,1304,3563,1309,3578,1292,3571,1263,3516,1236,3506,1244,3494,1225,3517,1216,
3497,1216,3475,1197,3500,1188,3521,1195,3526,1224,3539,1233,3566,1208,8,11,3749,1266,3732,1277,3707,1269,3728,1265,3732,1258,3733,1266,3740,1264,3752,1254,
3751,1245,3761,1247,3761,1256,8,4,3383,1322,3428,1308,3388,1334,3375,1336,8,20,3307,1121,3300,1135,3323,1169,3308,1171,3304,1195,3291,1205,3285,1243,3283,
1238,3268,1244,3247,1229,3231,1235,3226,1228,3207,1227,3191,1177,3200,1153,3220,1155,3222,1143,3243,1137,3290,1079,3324,1102,8,4,3443,1225,3474,1229,3478,
1241,3440,1234,8,4,3437,1156,3441,1150,3451,1166,3444,1196,8,22,3359,1168,3390,1169,3406,1162,3386,1179,3339,1179,3337,1191,3349,1204,3381,1192,3356,1211,
3376,1263,3364,1262,3371,1250,3355,1251,3349,1222,3340,1227,3340,1265,3332,1268,3326,1263,3329,1235,3320,1225,3337,1174,3348,1163,8,11,3177,1278,3184,1284,
3209,1286,3212,1279,3236,1287,3240,1296,3275,1308,3260,1314,3155,1293,3141,1285,3151,1271,8,12,3126,1199,3153,1229,3147,1270,3133,1271,3106,1246,3054,1156,
3009,1101,3038,1105,3081,1152,3094,1152,3124,1181,3118,1194,8,5,3898,1494,3914,1514,3908,1517,3894,1507,3882,1483,8,13,3919,1778,3891,1799,3877,1805,3875,
1799,3891,1787,3893,1779,3883,1773,3913,1741,3913,1699,3928,1710,3927,1744,3942,1750,3957,1746,8,10,3778,1838,3861,1787,3857,1800,3870,1794,3869,1800,3828,
1837,3804,1843,3752,1878,3725,1872,3728,1866,8,6,3542,1795,3560,1793,3550,1811,3534,1828,3509,1832,3519,1790,8,67,3357,1665,3318,1675,3306,1689,3258,1690,
3230,1707,3213,1706,3197,1694,3217,1655,3209,1573,3213,1579,3212,1566,3220,1576,3215,1547,3224,1519,3231,1508,3230,1519,3267,1492,3323,1477,3359,1428,3362,
1441,3368,1438,3365,1431,3398,1395,3417,1389,3432,1405,3448,1406,3447,1398,3466,1370,3492,1364,3484,1351,3491,1349,3527,1366,3544,1360,3549,1367,3534,1382,
3525,1407,3579,1447,3589,1442,3606,1408,3611,1368,3625,1342,3636,1400,3645,1395,3654,1407,3656,1466,3684,1487,3688,1517,3701,1517,3700,1533,3719,1560,3714,
1603,3685,1655,3609,1742,3552,1766,3539,1757,3544,1749,3520,1762,3490,1751,3490,1723,3476,1715,3485,1696,3462,1710,3488,1674,3454,1704,3447,1698,3446,1670,
3415,1653,8,5,2823,1055,2829,1086,2812,1094,2802,1060,2807,1036,8,5,3189,904,3179,911,3167,906,3165,894,3192,883,8,4,3323,810,3316,855,3303,831,3316,805,8,
6,3362,1038,3368,1020,3375,1019,3374,1030,3382,1015,3371,1048,8,14,3414,1052,3419,1076,3415,1089,3410,1074,3404,1082,3406,1100,3389,1091,3389,1073,3380,
1066,3358,1075,3377,1053,3383,1060,3403,1049,3402,1037,8,13,3344,907,3351,928,3342,945,3346,969,3376,977,3380,996,3363,980,3360,986,3351,977,3333,976,3336,
966,3321,953,3324,907,8,9,3395,996,3405,1018,3394,1014,3399,1028,3393,1032,3385,1011,3392,1012,3392,1007,3382,995,8,19,3491,586,3506,658,3471,666,3460,683,
3444,666,3397,677,3414,688,3415,713,3409,719,3401,714,3399,700,3381,686,3409,654,3446,652,3446,626,3458,633,3473,612,3461,568,3472,565,8,13,3478,524,3488,
527,3493,521,3505,538,3490,542,3489,556,3464,546,3467,562,3453,563,3443,548,3442,536,3455,536,3442,504,8,6,3420,690,3421,674,3441,673,3441,687,3434,682,
3429,694,9,11,203,2068,-5,1854,-140,1631,-204,1407,-225,1183,-204,959,-140,735,-5,512,203,298,469,107,768,-22,9,11,519,2068,350,1854,240,1631,188,1407,171,
1183,188,959,240,735,350,512,519,298,735,107,979,-22,9,11,835,2068,705,1854,620,1631,580,1407,566,1183,580,959,620,735,705,512,835,298,1002,107,1190,-22,9,
11,1151,2068,1059,1854,1000,1631,972,1407,962,1183,972,959,1000,735,1059,512,1151,298,1268,107,1400,-22,9,11,1467,2068,1414,1854,1380,1631,1363,1407,1358,
1183,1363,959,1380,735,1414,512,1467,298,1535,107,1611,-22,9,11,1783,2068,1769,1854,1760,1631,1755,1407,1754,1183,1755,959,1760,735,1769,512,1783,298,1801,
107,1822,-22,9,11,2099,2068,2124,1854,2140,1631,2147,1407,2150,1183,2147,959,2140,735,2124,512,2099,298,2068,107,2032,-22,9,11,2415,2068,2478,1854,2520,
1631,2539,1407,2545,1183,2539,959,2520,735,2478,512,2415,298,2334,107,2243,-22,9,11,2731,2068,2833,1854,2900,1631,2931,1407,2941,1183,2931,959,2900,735,
2833,512,2731,298,2601,107,2454,-22,9,11,3047,2068,3188,1854,3280,1631,3323,1407,3337,1183,3323,959,3280,735,3188,512,3047,298,2867,107,2664,-22,9,11,3363,
2068,3542,1854,3659,1631,3714,1407,3733,1183,3714,959,3659,735,3542,512,3363,298,3134,107,2875,-22,9,11,3680,2068,3897,1854,4039,1631,4106,1407,4129,1183,
4106,959,4039,735,3897,512,3680,298,3400,107,3086,-22,9,2,-381,1631,4179,1631,9,2,-476,1183,4274,1183,9,2,-381,735,4179,735,9,2,2,298,3795,298,-1
};
static constexpr float kSc2EuropeH = 3927.f;
static const int16_t kSc2Europe[1919] = {
0,92,1460,2906,1389,2956,1249,2913,1140,2931,1123,2989,1037,2988,962,2929,932,2946,808,2875,787,2831,836,2780,887,2587,840,2469,802,2409,712,2346,723,2274,
811,2274,912,2324,916,2208,967,2263,1129,2215,1161,2138,1271,2115,1307,2092,1379,1954,1465,1922,1514,1930,1528,1910,1577,1909,1586,1932,1630,1886,1620,1848,
1621,1791,1664,1807,1701,1794,1700,1833,1758,1859,1755,1894,1816,1878,1849,1851,1914,1891,1942,1923,1956,1974,1939,2001,1962,2036,1977,2090,1973,2124,1999,
2188,1971,2198,1954,2187,1939,2206,1893,2225,1869,2250,1823,2271,1839,2343,1872,2367,1908,2411,1957,2443,1994,2402,2017,2394,2069,2423,2100,2417,2131,2435,
2126,2448,2134,2482,2130,2523,2092,2524,2106,2546,2086,2610,2073,2628,2013,2631,1979,2655,1922,2647,1824,2620,1809,2585,1741,2600,1733,2619,1692,2603,1685,
2643,1653,2659,1603,2643,1586,2682,1552,2683,1542,2666,1500,2697,1466,2699,1438,2674,1433,2702,1450,2741,1423,2769,1434,2848,1472,2864,0,6,1530,3056,1548,
3020,1597,2985,1605,3071,1576,3146,1543,3124,1,10,763,1745,753,1817,684,1890,563,1914,486,1872,566,1788,569,1682,724,1601,771,1611,812,1688,1,42,845,1807,
928,1838,950,1783,927,1712,864,1677,858,1647,890,1610,879,1578,837,1616,861,1522,849,1465,897,1371,959,1304,997,1322,1060,1330,978,1421,1034,1421,1090,1435,
1058,1511,988,1587,1043,1607,1068,1744,1104,1768,1126,1929,1194,1961,1176,2023,1140,2046,1155,2102,1091,2143,1008,2126,897,2130,873,2104,821,2139,767,2114,
714,2139,687,2111,803,2033,862,2026,772,1985,766,1942,835,1928,817,1867,2,63,2530,275,2482,328,2456,343,2467,412,2539,464,2523,545,2596,644,2590,733,2645,
796,2644,864,2726,914,2723,968,2623,1180,2537,1205,2457,1255,2379,1287,2344,1237,2293,1210,2292,1111,2260,1024,2275,964,2308,897,2390,777,2414,752,2403,711,
2338,673,2272,710,2240,784,2254,844,2192,930,2112,1021,2085,1163,2123,1232,2174,1284,2134,1399,2082,1425,2068,1593,2040,1688,1972,1679,1941,1758,1875,1763,
1859,1668,1816,1554,1781,1411,1750,1348,1640,1457,1568,1474,1502,1415,1497,1307,1512,1076,1563,1018,1691,947,1785,850,1868,714,1964,523,2115,318,2186,268,
2243,267,2280,178,2340,172,2393,142,2512,188,2477,224,2,17,1701,1794,1664,1807,1621,1791,1603,1734,1610,1632,1621,1606,1639,1577,1687,1574,1708,1548,1753,
1522,1748,1573,1730,1605,1735,1633,1765,1650,1749,1687,1733,1675,1689,1745,2,5,1761,1717,1844,1687,1861,1738,1825,1818,1767,1759,2,17,772,389,828,423,791,
478,805,559,722,607,536,613,404,485,464,468,412,379,486,401,500,374,440,309,500,269,559,288,577,378,658,360,688,408,3,16,3772,3987,3711,3987,3676,3931,3693,
3893,3686,3889,3698,3838,3697,3761,3705,3732,3732,3724,3736,3705,3757,3697,3768,3736,3756,3789,3770,3847,3764,3879,3775,3916,3,10,2901,3697,2944,3678,2938,
3709,2821,3735,2820,3719,2718,3713,2728,3669,2777,3697,2840,3682,2901,3680,3,46,2972,2997,2987,3033,3057,3052,3048,3079,2961,3102,2880,3201,2849,3160,2847,
3139,2761,3140,2673,3179,2732,3227,2695,3248,2653,3254,2607,3208,2595,3231,2618,3288,2662,3330,2635,3355,2684,3395,2726,3419,2734,3474,2658,3457,2686,3505,
2637,3521,2677,3604,2623,3612,2553,3576,2516,3500,2497,3436,2418,3340,2411,3312,2443,3261,2445,3229,2468,3212,2468,3186,2516,3172,2543,3148,2584,3145,2594,
3126,2608,3121,2664,3117,2720,3082,2777,3109,2843,3089,2837,3040,2907,2996,3,39,3721,3445,3681,3410,3701,3365,3656,3388,3586,3384,3545,3455,3429,3497,3354,
3460,3268,3477,3258,3521,3205,3545,3119,3508,3033,3527,2971,3438,2905,3393,2931,3310,2876,3271,2945,3163,3060,3137,3077,3056,3220,3038,3294,2954,3371,2904,
3489,2869,3632,2898,3746,2901,3824,2857,3887,2843,3953,2762,4025,2728,4060,2735,4060,3198,4032,3207,3956,3274,3894,3296,3848,3292,3771,3346,3741,3336,3752,
3390,3,43,787,2831,808,2875,932,2946,962,2929,1037,2988,1123,2989,1119,3047,1040,3101,941,3106,929,3138,874,3184,831,3258,851,3319,799,3355,771,3415,709,
3422,639,3485,464,3444,408,3466,369,3495,333,3477,311,3436,303,3374,235,3339,197,3354,160,3329,118,3327,150,3256,159,3194,128,3175,121,3133,145,3072,184,
3047,232,2957,242,2915,238,2876,244,2843,268,2776,252,2725,370,2687,450,2730,543,2755,614,2791,3,63,1922,2647,1914,2696,1931,2739,1875,2724,1817,2758,1820,
2808,1811,2836,1833,2887,1901,2938,1937,3020,2020,3100,2079,3098,2097,3120,2077,3140,2202,3201,2270,3250,2279,3268,2266,3304,2222,3260,2154,3247,2124,3312,
2181,3347,2174,3399,2142,3406,2102,3492,2069,3501,2069,3470,2084,3417,2100,3395,2044,3289,2012,3277,1989,3234,1940,3217,1907,3177,1851,3170,1793,3124,1727,
3057,1679,2997,1661,2898,1626,2884,1569,2848,1535,2859,1491,2902,1460,2906,1472,2864,1434,2848,1423,2769,1450,2741,1433,2702,1438,2674,1466,2699,1500,2697,
1542,2666,1552,2683,1586,2682,1603,2643,1653,2659,1685,2643,1692,2603,1733,2619,1741,2600,1809,2585,1824,2620,3,9,1914,3490,2055,3469,2028,3547,2040,3578,
2024,3629,1962,3592,1921,3582,1810,3530,1822,3479,3,9,1492,3183,1534,3191,1573,3163,1615,3236,1597,3367,1562,3358,1529,3389,1501,3361,1506,3241,3,10,3467,
3586,3472,3584,3479,3558,3536,3544,3601,3496,3558,3551,3572,3575,3499,3636,3457,3633,3429,3599,4,191,4060,-60,4060,2735,4025,2728,3953,2762,3949,2718,3909,
2660,3857,2641,3816,2644,3668,2575,3580,2565,3505,2528,3549,2497,3578,2398,3529,2373,3611,2301,3602,2281,3502,2342,3468,2387,3409,2411,3363,2464,3383,2523,
3423,2537,3489,2510,3486,2548,3417,2587,3340,2670,3296,2661,3300,2611,3219,2602,3226,2581,3282,2531,3257,2514,3147,2517,3134,2482,3075,2508,3062,2568,3025,
2652,3031,2677,3002,2705,2979,2700,2982,2823,2953,2871,2939,2946,2972,2997,2907,2996,2837,3040,2843,3089,2777,3109,2720,3082,2664,3117,2608,3121,2594,3126,
2584,3145,2543,3148,2516,3172,2468,3186,2468,3212,2445,3229,2443,3261,2411,3312,2397,3307,2394,3285,2349,3255,2340,3208,2341,3140,2350,3108,2336,3094,2320,
3087,2297,3056,2264,3038,2193,3005,2149,2971,2081,2944,2019,2872,2034,2864,2000,2823,1999,2789,1953,2774,1932,2817,1911,2784,1912,2749,1931,2739,1914,2696,
1922,2647,1979,2655,2013,2631,2073,2628,2086,2610,2106,2546,2092,2524,2130,2523,2134,2482,2126,2448,2131,2435,2100,2417,2069,2423,2017,2394,1994,2402,1957,
2443,1908,2411,1872,2367,1839,2343,1823,2271,1869,2250,1893,2225,1939,2206,1954,2187,1971,2198,1999,2188,1973,2124,1977,2090,1962,2036,1939,2001,1956,1974,
1942,1923,1982,1894,2143,1809,2202,1822,2208,1846,2264,1843,2273,1799,2349,1759,2328,1677,2322,1602,2342,1536,2388,1497,2441,1566,2483,1558,2479,1421,2462,
1436,2424,1406,2412,1349,2472,1313,2532,1288,2589,1295,2640,1282,2684,1216,2623,1180,2723,968,2726,914,2644,864,2645,796,2590,733,2596,644,2523,545,2539,
464,2467,412,2456,343,2482,328,2530,275,2555,233,2629,274,2729,267,2901,322,2948,355,2978,415,2959,480,2908,528,2713,514,2689,534,2774,585,2827,724,2931,
749,2919,702,2880,670,2892,625,3011,647,3035,612,2979,554,3026,428,3062,418,3111,434,3101,362,3044,323,3033,261,2980,218,3087,201,3134,240,3097,273,3124,
322,3168,338,3210,291,3186,231,3228,150,3284,10,3309,-1,3317,69,3360,52,3360,9,3412,-34,3418,-60,6,12,721,-60,757,-32,630,-9,503,0,397,-38,369,-60,333,-60,
311,-58,198,-13,88,-18,65,-35,2,-60,7,53,-60,3987,-60,3791,-49,3776,-25,3729,44,3680,136,3661,206,3639,283,3554,322,3501,380,3517,419,3570,496,3582,575,
3623,609,3632,696,3595,786,3595,843,3564,925,3547,1196,3561,1235,3580,1314,3549,1399,3557,1430,3582,1486,3581,1575,3547,1631,3562,1626,3612,1696,3578,1701,
3597,1659,3644,1657,3690,1684,3716,1670,3801,1613,3848,1627,3902,1670,3906,1690,3953,1722,3970,1770,3987,2526,3987,2577,3971,2693,3978,2701,3987,3332,3987,
3393,3967,3455,3966,3472,3987,3495,3987,3501,3972,3573,3978,3640,3966,3676,3931,3711,3987,8,23,4060,3987,3772,3987,3775,3916,3764,3879,3770,3847,3756,3789,
3768,3736,3757,3697,3736,3705,3732,3724,3705,3732,3715,3645,3738,3562,3712,3491,3721,3445,3752,3390,3741,3336,3771,3346,3848,3292,3894,3296,3956,3274,4032,
3207,4060,3198,9,6,-2516,2821,-1820,1834,-1169,1048,-460,303,298,-397,935,-920,9,6,-1810,3371,-1236,2316,-694,1459,-100,628,539,-169,1080,-777,9,6,-1031,
3814,-583,2707,-158,1793,311,894,818,19,1250,-660,9,6,-196,4145,122,3000,425,2045,761,1096,1126,162,1438,-570,9,6,678,4364,864,3194,1042,2212,1240,1230,
1455,257,1640,-510,9,6,1574,4467,1627,3287,1678,2292,1735,1294,1797,303,1850,-481,9,6,2476,4456,2397,3276,2320,2283,2235,1287,2142,298,2062,-484,9,6,3370,
4329,3157,3164,2953,2185,2728,1209,2482,242,2271,-520,9,6,4237,4088,3893,2949,3564,2001,3202,1061,2807,137,2471,-586,9,6,5062,3734,4589,2636,4139,1732,3645,
846,3110,-15,2656,-681,9,6,5828,3270,5229,2227,4664,1383,4047,568,3382,-211,2821,-804,9,16,-3003,2013,-2534,2533,-2005,2990,-1425,3381,-802,3703,-147,3955,
533,4136,1230,4245,1935,4281,2640,4245,3337,4136,4017,3955,4672,3703,5295,3381,5875,2990,6404,2533,9,16,-2320,1266,-1928,1727,-1479,2134,-982,2484,-446,
2773,122,3000,713,3164,1320,3262,1935,3295,2550,3262,3157,3164,3748,3000,4316,2773,4852,2484,5349,2134,5798,1727,9,16,-1569,568,-1255,958,-892,1303,-486,
1602,-45,1850,425,2045,917,2185,1422,2270,1935,2299,2448,2270,2953,2185,3445,2045,3915,1850,4356,1602,4762,1303,5125,958,9,16,-759,-76,-525,231,-251,505,59,
742,398,940,761,1096,1142,1209,1536,1277,1935,1300,2334,1277,2728,1209,3109,1096,3472,940,3811,742,4121,505,4395,231,9,16,101,-661,255,-447,438,-256,647,
-89,878,51,1126,162,1388,242,1659,291,1935,307,2211,291,2482,242,2744,162,2992,51,3223,-89,3432,-256,3615,-447,-1
};
struct Sc2MapView { float wx, wy, wk, ex, ey, ek; D2D1_RECT_F world, europe; };
static Sc2MapView g_sc2_map = {};

// Region outlines are built once per target; corners are rounded with quadratic curves through the edge midpoints.
static void sc2_build_map(FmUi& u, const int16_t* d, int slot) {
    if (u.res->geo[slot]) return;
    ID2D1Factory* f = nullptr;
    u.rt->GetFactory(&f);
    if (!f) return;
    for (int r = 0; r <= SC2_REGION_COUNT; ++r) {
        ID2D1GeometrySink* s = nullptr;
        ID2D1PathGeometry*& g = u.res->geo[slot + r];
        if (FAILED(f->CreatePathGeometry(&g)) || !g || FAILED(g->Open(&s)) || !s) continue;
        s->SetFillMode(D2D1_FILL_MODE_WINDING);
        for (const int16_t* p = d; *p >= 0; p += 2 + p[1] * 2) {
            if (*p != r) continue;
            const int n = p[1];
            const int16_t* q = p + 2;
            auto pt  = [&](int i) { i = (i + n) % n; return fmui_pt(q[i * 2], q[i * 2 + 1]); };
            auto mid = [&](int i) { D2D1_POINT_2F a = pt(i), b = pt(i + 1); return fmui_pt((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f); };
            if (r == SC2_REGION_COUNT) {                         // grid line
                s->BeginFigure(pt(0), D2D1_FIGURE_BEGIN_HOLLOW);
                for (int i = 1; i + 1 < n; ++i) { D2D1_QUADRATIC_BEZIER_SEGMENT b{ pt(i), i + 2 < n ? mid(i) : pt(n - 1) }; s->AddQuadraticBezier(&b); }
                s->EndFigure(D2D1_FIGURE_END_OPEN);
                continue;
            }
            s->BeginFigure(mid(0), D2D1_FIGURE_BEGIN_FILLED);
            for (int i = 1; i <= n; ++i) { D2D1_QUADRATIC_BEZIER_SEGMENT b{ pt(i), mid(i) }; s->AddQuadraticBezier(&b); }
            s->EndFigure(D2D1_FIGURE_END_CLOSED);
        }
        s->Close();
        s->Release();
    }
    f->Release();
}

// Region under a point of the map: the outline itself, or its close surroundings for small islands. -1 = sea.
static int sc2_map_region_at(const FmUiRes& res, float x, float y) {
    const Sc2MapView& m = g_sc2_map;
    const bool eu = fmui_in(m.europe, x, y);
    if (!eu && !fmui_in(m.world, x, y)) return -1;
    const float k = eu ? m.ek : m.wk;
    if (k <= 0.f) return -1;
    const D2D1_POINT_2F p = fmui_pt((x - (eu ? m.ex : m.wx)) / k, (y - (eu ? m.ey : m.wy)) / k);
    for (int pass = 0; pass < 2; ++pass)
        for (int r = 0; r < SC2_REGION_COUNT; ++r) {
            ID2D1PathGeometry* g = res.geo[(eu ? FG_EURO0 : FG_MAP0) + r];
            BOOL in = FALSE;
            if (!g) continue;
            if (pass == 0) g->FillContainsPoint(p, nullptr, 1.f, &in);
            else           g->StrokeContainsPoint(p, 9.f / k, nullptr, nullptr, 1.f, &in);
            if (in) return r;
        }
    return -1;
}

static void sc2_draw_map(FmUi& u, const D2D1_RECT_F& r) {
    g_sc2.rc_map_canvas = r;
    fmui_fill(u, r, 0x000000u, 0.24f);
    sc2_build_map(u, kSc2World, FG_MAP0);
    sc2_build_map(u, kSc2Europe, FG_EURO0);

    // Both sheets get the same height; Europe sits in a thin frame on the right
    Sc2MapView& m = g_sc2_map;
    const float aw = 4000.f / kSc2WorldH, ae = 4000.f / kSc2EuropeH, gap = 8.f;
    const float h = std::min(r.bottom - r.top, floorf(((r.right - r.left) - gap) / (aw + ae)));
    const float x0 = floorf((r.left + r.right - (aw + ae) * h - gap) * 0.5f), y0 = floorf((r.top + r.bottom - h) * 0.5f);
    m.wk = aw * h / 4000.f; m.ek = ae * h / 4000.f;
    m.wx = x0; m.wy = y0; m.ex = floorf(x0 + aw * h + gap); m.ey = y0;
    m.world  = fmui_rc(r.left, r.top, m.ex - gap * 0.5f, r.bottom);
    m.europe = fmui_rc(m.ex, r.top, r.right, r.bottom);

    const int hov = u.hover ? sc2_map_region_at(*u.res, u.hx, u.hy) : -1;
    const int sel = g_sc2.query.region_filter;
    for (int side = 0; side < 2; ++side) {
        const int slot = side ? FG_EURO0 : FG_MAP0;
        const float k = side ? m.ek : m.wk;
        const D2D1_RECT_F& box = side ? m.europe : m.world;
        u.rt->PushAxisAlignedClip(&box, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        D2D1_MATRIX_3X2_F keep = fmui_push(u, side ? m.ex : m.wx, side ? m.ey : m.wy, k);
        fmui_contour(u, u.res->geo[slot + SC2_REGION_COUNT], 0xBED4ECu, 0.07f, 0.8f / k);
        for (int q = 0; q < SC2_REGION_COUNT; ++q) {
            const Sc2RegionAccess a = g_sc2.region_access[q];
            ID2D1PathGeometry* g = u.res->geo[slot + q];
            if (a == SC2_ACC_ACTIVE_HOME || q == sel) {                       // soft light around the active regions
                const uint32_t c = q == sel ? u.c->value : u.c->info;
                fmui_contour(u, g, c, 0.07f, 9.f / k); fmui_contour(u, g, c, 0.12f, 4.5f / k);
            }
        }
        for (int q = 0; q < SC2_REGION_COUNT; ++q) {
            const Sc2RegionAccess a = g_sc2.region_access[q];
            ID2D1PathGeometry* g = u.res->geo[slot + q];
            fmui_shape(u, g, a == SC2_ACC_ACTIVE_HOME ? 0x4F90C2u : (a == SC2_ACC_IN_RANGE ? 0x3F7099u : 0x35434Fu), 1.f);
            if (q == sel) fmui_shape(u, g, u.c->value, 0.38f);
            if (q == hov) fmui_shape(u, g, 0xFFFFFFu, 0.14f);
            fmui_contour(u, g, q == sel ? u.c->value : 0xDCE8F4u, q == sel ? 0.95f : (a == SC2_ACC_OUT_OF_RANGE ? 0.22f : 0.45f), 0.9f / k);
        }
        fmui_pop(u, keep);
        u.rt->PopAxisAlignedClip();
    }
    fmui_line(u, m.ex - gap * 0.5f, r.top, m.ex - gap * 0.5f, r.bottom, 0xBED4ECu, 0.22f);

    // Names on the map; they answer to a click like the outlines
    static const float kAt[SC2_REGION_COUNT][2] = {
        { 1560.f, 2300.f }, { 620.f, 1130.f }, { 2000.f, 930.f }, { 1420.f, 3230.f }, { 2960.f, 1560.f },
        {  980.f, 1290.f }, { 690.f,  520.f }, { 1930.f, 900.f }, { 2900.f,  640.f }
    };
    for (int q = 0; q < SC2_REGION_COUNT; ++q) {
        const bool eu = q <= SC2_REG_EEUR;
        const D2D1_RECT_F& box = eu ? m.europe : m.world;
        const char* t = sc2_region_short(static_cast<uint8_t>(q), u.ru);
        const float w = fmui_text_width(u, t, FF_12) + 4.f, k = eu ? m.ek : m.wk;
        float cx = (eu ? m.ex : m.wx) + kAt[q][0] * k, cy = floorf((eu ? m.ey : m.wy) + kAt[q][1] * k);
        cx = floorf(std::max(box.left + 2.f + w * 0.5f, std::min(box.right - 2.f - w * 0.5f, cx)));
        const D2D1_RECT_F l = fmui_rc(cx - w * 0.5f, cy - 9.f, cx + w * 0.5f, cy + 9.f);
        const bool on = q == sel || q == hov || fmui_hot(u, l);
        g_sc2.rc_reg_pills[q] = l;
        if (q == sel) fmui_fill(u, fmui_rc(l.left - 3.f, l.top + 1.f, l.right + 3.f, l.bottom), 0x0B1520u, 0.62f);
        fmui_text(u, t, l, FF_12, on ? u.c->value : u.c->text, FA_C, g_sc2.region_access[q] == SC2_ACC_OUT_OF_RANGE && !on ? 0.55f : 1.f);
        fmui_hit(u, l, t);
    }
    if (hov >= 0) {
        static char s_tip[96];
        snprintf(s_tip, sizeof(s_tip), u.ru ? "%s, игроков в базе: %d" : "%s, %d players", sc2_region_name(static_cast<uint8_t>(hov), u.ru), g_sc2.region_totals[hov]);
        u.tip = s_tip;
    }

    // Key
    const char* key[3] = { u.ru ? "Работаем здесь" : "Active", u.ru ? "Доступно" : "Within range", u.ru ? "Недоступно" : "Out of range" };
    static const uint32_t kKey[3] = { 0x4F90C2u, 0x3F7099u, 0x35434Fu };
    for (int i = 0; i < 3; ++i) {
        const float y = r.bottom - 50.f + i * 15.f;
        fmui_fill(u, fmui_rc(r.left + 6.f, y + 5.f, r.left + 14.f, y + 13.f), kKey[i]);
        fmui_text(u, key[i], fmui_rc(r.left + 18.f, y, r.left + 112.f, y + 17.f), FF_12, u.c->text, FA_L, 0.7f);
    }
}

// Cycles active region filter (-1 = All, or accessible 0..8) and keeps nation_filter in sync!
static inline void sc2_cycle_region_filter_pure(Sc2Runtime& sc, int step) {
    int cand[SC2_REGION_COUNT + 1];
    int n = 0;
    cand[n++] = -1;
    for (int r = 0; r < SC2_REGION_COUNT; ++r) {
        if (sc.query.include_out_range || sc.region_access[r] != SC2_ACC_OUT_OF_RANGE) cand[n++] = r;
    }
    int cur = 0;
    for (int i = 0; i < n; ++i) if (cand[i] == sc.query.region_filter) { cur = i; break; }
    int nxt = (cur + (step >= 0 ? 1 : -1) + n) % n;
    sc.query.region_filter = static_cast<int8_t>(cand[nxt]);
    // Clear nation filter if it no longer belongs to the newly selected region!
    if (sc.query.region_filter >= 0 && sc.query.nation_filter > 0) {
        bool match = false;
        for (int i = 0; i < sc.nation_count; ++i) {
            if (sc.nations[i].nation_uid == sc.query.nation_filter &&
                sc.nations[i].region_id == static_cast<uint8_t>(sc.query.region_filter)) { match = true; break; }
        }
        if (!match) sc.query.nation_filter = 0;
    }
}

// Cycles active country filter (0 = All, or nations matching active region / scouting reach)!
static inline void sc2_cycle_country_filter_pure(Sc2Runtime& sc, int step) {
    int32_t cand[SC2_MAX_NATIONS + 1];
    int n = 0;
    cand[n++] = 0;
    for (int i = 0; i < sc.nation_count && i < SC2_MAX_NATIONS; ++i) {
        const auto& ne = sc.nations[i];
        if (sc.query.region_filter >= 0 && ne.region_id != static_cast<uint8_t>(sc.query.region_filter)) continue;
        if (!sc.query.include_out_range && sc.region_access[ne.region_id % SC2_REGION_COUNT] == SC2_ACC_OUT_OF_RANGE) continue;
        cand[n++] = ne.nation_uid;
    }
    int cur = 0;
    for (int i = 0; i < n; ++i) if (cand[i] == sc.query.nation_filter) { cur = i; break; }
    int nxt = (cur + (step >= 0 ? 1 : -1) + n) % n;
    sc.query.nation_filter = cand[nxt];
}

// -----------------------------------------------------------------------------
// 6. SCOUTING SCREEN
// -----------------------------------------------------------------------------
static void sc2_paint_filters(FmUi& u, float x0, float x1, float* yy) {
    const bool ru = u.ru;
    float y = fmui_heading(u, x0, x1, *yy, ru ? "Поиск игроков" : "Player Search");
    const char* rs = ru ? "Сбросить" : "Reset";
    const float rw = fmui_text_width(u, rs, FF_12) + 16.f;
    g_sc2.rc_btn_reset_filters = fmui_rc(x1 - rw, *yy, x1, *yy + 19.f);
    fmui_flat(u, g_sc2.rc_btn_reset_filters, rs, false);

    fmui_row_bg(u, x0, x1, y, false, false, 24.f);
    g_sc2.rc_search_box = fmui_rc(x0 + 2.f, y + 1.f, x1 - 2.f, y + 23.f);
    char t[64];
    const bool empty = !g_sc2.query.search_text[0];
    if (empty && !g_sc2.search_editing) snprintf(t, sizeof(t), "%s", ru ? "Имя игрока или клуб" : "Player or club name");
    else snprintf(t, sizeof(t), "%s%s", g_sc2.query.search_text, g_sc2.search_editing ? "_" : "");
    fmui_edit(u, g_sc2.rc_search_box, t, g_sc2.search_editing, empty && !g_sc2.search_editing);
    y += 24.f;

    // Region & Country selectors synced directly with the world map!
    {
        fmui_row_bg(u, x0, x1, y, false, false, 24.f);
        const float half = floorf((x1 - x0 - 6.f) * 0.5f);
        g_sc2.rc_region_cycle  = fmui_rc(x0 + 2.f, y + 1.f, x0 + 2.f + half, y + 23.f);
        g_sc2.rc_country_cycle = fmui_rc(x0 + 4.f + half, y + 1.f, x1 - 2.f, y + 23.f);
        char reg_lbl[64], cty_lbl[64];
        if (g_sc2.query.region_filter >= 0 && g_sc2.query.region_filter < SC2_REGION_COUNT) {
            snprintf(reg_lbl, sizeof(reg_lbl), "%s", sc2_region_short(static_cast<uint8_t>(g_sc2.query.region_filter), ru));
        } else {
            snprintf(reg_lbl, sizeof(reg_lbl), "%s", ru ? "Регион: все" : "Region: All");
        }
        const char* nat_nm = nullptr;
        if (g_sc2.query.nation_filter > 0) {
            for (int ni = 0; ni < g_sc2.nation_count; ++ni) {
                if (g_sc2.nations[ni].nation_uid == g_sc2.query.nation_filter) { nat_nm = g_sc2.nations[ni].name; break; }
            }
        }
        if (nat_nm && nat_nm[0]) snprintf(cty_lbl, sizeof(cty_lbl), "%s", nat_nm);
        else                     snprintf(cty_lbl, sizeof(cty_lbl), "%s", ru ? "Страна: все" : "Nation: All");
        fmui_cycle(u, g_sc2.rc_region_cycle, reg_lbl);
        fmui_cycle(u, g_sc2.rc_country_cycle, cty_lbl);
        y += 24.f;
    }

    // One row per filter, the chosen value is gold
    auto options = [&](const char* label, const char* const* names, int n, int active, D2D1_RECT_F* out) {
        fmui_row_bg(u, x0, x1, y);
        float x = x0 + 4.f, total = 0.f;
        if (label) { fmui_cell(u, x0, x0 + 78.f, y, label, u.c->text); x = x0 + 76.f; }
        for (int i = 0; i < n; ++i) total += fmui_text_width(u, names[i], FF_12);
        const float pad = std::min(16.f, floorf((x1 - x - 2.f - total) / n));
        for (int i = 0; i < n; ++i) {
            const float w = floorf(fmui_text_width(u, names[i], FF_12)) + pad;
            out[i] = fmui_rc(x, y, x + w, y + 19.f);
            const bool hot = fmui_hot(u, out[i]);
            fmui_text(u, names[i], fmui_rc(x, y - 1.f, x + w, y + 18.f), FF_12, (i == active || hot) ? u.c->value : u.c->menu, FA_C, i == active || hot ? 1.f : 0.8f);
            fmui_hit(u, out[i], names[i]);
            x += w;
        }
        y += FMUI_ROW;
    };
    const char* pre[4] = { ru ? "Свободные агенты" : "Free Transfers", ru ? "Таланты" : "Young Talent", ru ? "В основу" : "First Team", ru ? "Выгодная цена" : "Bargains" };
    options(nullptr, pre, 4, static_cast<int>(g_sc2.active_preset) - 1, g_sc2.rc_presets);
    const char* pos[9]; for (int i = 0; i < 9; ++i) pos[i] = sc2_pos_label(static_cast<uint8_t>(i), ru);
    const char* all = ru ? "Все" : "All";
    const char* age[5] = { all, ru ? "До 19" : "Under 19", ru ? "До 21" : "Under 21", "22-27", "28+" };
    const char* con[5] = { all, ru ? "Без клуба" : "None", ru ? "До 6 мес." : "6 months", ru ? "До года" : "1 year", ru ? "В аренде" : "On loan" };
    const char* rol[5] = { all, ru ? "Звезда" : "Star", ru ? "Основа" : "First team", ru ? "Ротация" : "Rotation", ru ? "Талант" : "Prospect" };
    options(ru ? "Позиция" : "Position", pos, 9, g_sc2.query.pos_filter, g_sc2.rc_pos_chips);
    options(ru ? "Возраст" : "Age", age, 5, g_sc2.query.age_filter, g_sc2.rc_age_chips);
    options(ru ? "Контракт" : "Contract", con, 5, g_sc2.query.contract_filter, g_sc2.rc_ct_chips);
    options(ru ? "Роль" : "Role", rol, 5, g_sc2.query.role_filter, g_sc2.rc_role_chips);

    fmui_row_bg(u, x0, x1, y, false, false, 23.f);
    const char* lbl_bud  = ru ? "По средствам" : "Affordable";
    const char* lbl_real = ru ? "Готовы перейти" : "Realistic";
    const char* lbl_allr = ru ? "Все регионы" : "All Regions";
    const float w_bud  = 22.f + fmui_text_width(u, lbl_bud,  FF_12) + 8.f;
    const float w_real = 22.f + fmui_text_width(u, lbl_real, FF_12) + 8.f;
    const float x_bud  = x0 + 4.f;
    const float x_real = x_bud + w_bud;
    const float x_allr = x_real + w_real;
    g_sc2.rc_budget_chip    = fmui_rc(x_bud,  y, x_real - 2.f, y + 22.f);
    g_sc2.rc_realistic_chip = fmui_rc(x_real, y, x_allr - 2.f, y + 22.f);
    g_sc2.rc_scope_toggle   = fmui_rc(x_allr, y, x1 - 2.f,     y + 22.f);
    fmui_choice(u, g_sc2.rc_budget_chip,    lbl_bud,  g_sc2.query.budget_only,       false);
    fmui_choice(u, g_sc2.rc_realistic_chip, lbl_real, g_sc2.query.realistic_only,    false);
    fmui_choice(u, g_sc2.rc_scope_toggle,   lbl_allr, g_sc2.query.include_out_range, false);
    if (fmui_hot(u, g_sc2.rc_realistic_chip)) u.tip = ru ? "Скрыть игроков, которые не захотят переходить в наш клуб" : "Hide players unlikely to join our club";
    else if (fmui_hot(u, g_sc2.rc_scope_toggle)) u.tip = ru ? "Включая регионы вне зоны работы скаутов" : "Include regions outside our scouting range";
    *yy = y + 23.f;
}

// Pixel-crisp 7x4 vector triangle (▲ / ▼) via fmui_fill (zero GDI/COM allocations, dGDI=+0)
static void sc2_draw_sort_arrow(FmUi& u, float cx, float cy, bool asc, uint32_t rgb) {
    const float x = floorf(cx + 0.5f), y = floorf(cy + 0.5f);
    for (int row = 0; row < 4; ++row) {
        const float half = static_cast<float>(asc ? row : (3 - row));
        fmui_fill(u, fmui_rc(x - half, y - 2.f + static_cast<float>(row), x + half + 1.f, y - 1.f + static_cast<float>(row)), rgb, 0.95f);
    }
}

static void sc2_paint_table(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const bool ru = u.ru;
    const float w = c.right - c.left;
    const float cx[9] = { c.left, c.left + floorf(w * 0.215f), c.left + floorf(w * 0.295f), c.left + floorf(w * 0.375f), c.left + floorf(w * 0.545f),
                          c.left + floorf(w * 0.680f), c.left + floorf(w * 0.775f), c.right - 84.f, c.right };
    const char* hd[8] = { ru ? "Игрок" : "Player", ru ? "Возр." : "Age", ru ? "Поз." : "Pos", ru ? "Клуб" : "Club", ru ? "Стоимость" : "Value", ru ? "Цена" : "Price", ru ? "До" : "Until", ru ? "Уровень" : "Ability" };
    static const char kAl[9] = "lrllrrrl";
    float y = fmui_heading(u, cx[0], cx[8], c.top, nullptr);
    for (int i = 0; i < 8; ++i) {
        const D2D1_RECT_F hrc = fmui_rc(cx[i], c.top, cx[i + 1], c.top + 19.f);
        g_sc2.rc_col_headers[i] = hrc;
        const bool active = (g_sc2.sort_col == static_cast<uint8_t>(i + 1));
        const bool hot    = fmui_hot(u, hrc);
        if (hot && !active) fmui_fill(u, fmui_rc(cx[i] + 1.f, c.top + 1.f, cx[i + 1] - 1.f, c.top + 18.f), 0x3A78B8u, 0.18f);
        const FmUiAlign al = (kAl[i] == 'r') ? FA_R : FA_L;
        const float tri_pad = active ? 10.f : 0.f;
        const D2D1_RECT_F trc = (al == FA_R)
            ? fmui_rc(cx[i] + 3.f, c.top + 1.f, cx[i + 1] - 4.f - tri_pad, c.top + 21.f)
            : fmui_rc(cx[i] + 4.f, c.top + 1.f, cx[i + 1] - 3.f - tri_pad, c.top + 21.f);
        const uint32_t col_rgb = (active || hot) ? u.c->value : u.c->text;
        fmui_text(u, hd[i], trc, FF_13, col_rgb, al);
        if (active) {
            float ax = (al == FA_R)
                ? (cx[i + 1] - 7.f)
                : std::min(cx[i + 1] - 7.f, cx[i] + 4.f + fmui_text_width(u, hd[i], FF_13) + 6.f);
            sc2_draw_sort_arrow(u, ax, c.top + 10.f, g_sc2.sort_asc, u.c->value);
        }
        fmui_hit(u, hrc, hd[i]);
    }
    // As many rows as the window has room for; the chosen player stays on the page
    const int fit = std::max(SC2_PAGE_SIZE, std::min(SC2_PAGE_MAX, static_cast<int>((c.bottom - c.top - 45.f) / FMUI_ROW)));
    if (fit != g_sc2.page_rows) {
        g_sc2.page_rows = fit;
        g_sc2.page = std::max(0, g_sc2.selected_hit_idx) / fit;
        g_sc2.page_resized = true;
    }
    const int start = g_sc2.page * fit;
    if (g_sc2.selected_hit_idx < 0 || g_sc2.selected_hit_idx >= g_sc2.filtered_count) g_sc2.selected_hit_idx = start;
    char v[96];
    if (g_sc2.filtered_count == 0 || !g_sc2.rows) { fmui_none(u, c.left, c.right, y, ru ? "Подходящих игроков нет" : "No matching players"); y += FMUI_ROW; }
    for (int i = 0; i < fit && g_sc2.rows; ++i) {
        const int hi = start + i;
        if (hi >= g_sc2.filtered_count) break;
        const auto& p = g_sc2.rows[g_sc2.filtered_indices[hi]];
        const D2D1_RECT_F r = fmui_rc(c.left, y, c.right, y + 20.f);
        const bool sel = hi == g_sc2.selected_hit_idx, far_off = g_sc2.region_access[p.region_id % SC2_REGION_COUNT] == SC2_ACC_OUT_OF_RANGE;
        g_sc2.rc_table_rows[i] = r;
        fmui_row_bg(u, c.left, c.right, y, sel, fmui_hot(u, r));
        fmui_cell(u, cx[0], cx[1], y, p.name, sel ? u.c->value : u.c->text, FA_L, FX_DATA);
        snprintf(v, sizeof(v), "%u", static_cast<unsigned>(p.age));
        fmui_cell(u, cx[1], cx[2], y, v, u.c->text, FA_R);
        fmui_cell(u, cx[2], cx[3], y, sc2_pos_label(p.primary_pos, ru), u.c->text);
        fmui_cell(u, cx[3], cx[4], y, p.club_name, u.c->text, FA_L, FX_DATA);
        if (p.value_gbp > 0) fmui_money(p.value_gbp, rate, sym, FM_SHORT, ru, v, sizeof(v)); else snprintf(v, sizeof(v), "-");
        fmui_cell(u, cx[4], cx[5], y, v, u.c->text, FA_R);
        const bool cheap = !p.is_free_agent && p.value_gbp > 0 && p.asking_gbp > 0 && p.asking_gbp < p.value_gbp;
        if (p.is_free_agent) fmui_money(0, rate, sym, FM_SHORT, ru, v, sizeof(v));
        else if (p.asking_gbp > 0) fmui_money(p.asking_gbp, rate, sym, FM_SHORT, ru, v, sizeof(v)); else snprintf(v, sizeof(v), "-");
        fmui_cell(u, cx[5], cx[6], y, v, cheap ? u.c->good : u.c->value, FA_R);
        if (p.is_free_agent) snprintf(v, sizeof(v), "-");
        else if (p.is_loaned) snprintf(v, sizeof(v), "%s", ru ? "аренда" : "loan");
        else snprintf(v, sizeof(v), "%d", static_cast<int>(p.ct_exp_year ? p.ct_exp_year : static_cast<uint16_t>(era_start_year() + 2u)));
        fmui_cell(u, cx[6], cx[7], y, v, (!p.is_free_agent && p.ct_months_left <= 6) ? u.c->warn : u.c->text, FA_R);
        if (far_off) fmui_cell(u, cx[7], cx[8], y, ru ? "Неизвестен" : "Unknown", u.c->text, FA_L, FX_NONE, 0.45f);
        else {
            Sc2FogStarReport f = sc2_build_fog_scout_report_pure(p, g_sc2.squad_avg_ca, g_sc2.best_juda, g_sc2.best_judp, false, ru);
            fmui_stars(u, cx[7] + 4.f, y + 9.f, f.cur_half_stars);
        }
        fmui_hit(u, r, p.name);
        y += FMUI_ROW;
    }
    // Pages
    const int pages = std::max(1, (g_sc2.filtered_count + fit - 1) / fit);
    const char* prev = ru ? "Назад" : "Previous";
    const char* next = ru ? "Далее" : "Next";
    const float bw = std::max(fmui_button_width(u, prev), fmui_button_width(u, next)) + 10.f;
    y = std::max(y, c.top + 20.f);
    const float ye = c.top + 20.f + fit * FMUI_ROW;
    fmui_fill_rows(u, c.left, c.right, y, ye);
    fmui_row_bg(u, c.left, c.right, ye, false, false, 25.f);
    g_sc2.rc_btn_prev_page = fmui_rc(c.right - 2.f * bw - 4.f, ye + 1.f, c.right - bw - 4.f, ye + 24.f);
    g_sc2.rc_btn_next_page = fmui_rc(c.right - bw, ye + 1.f, c.right, ye + 24.f);
    fmui_button(u, g_sc2.rc_btn_prev_page, prev, g_sc2.page > 0);
    fmui_button(u, g_sc2.rc_btn_next_page, next, g_sc2.page + 1 < pages);
    snprintf(v, sizeof(v), ru ? "Страница %d из %d, найдено игроков: %d" : "Page %d of %d, %d players found", g_sc2.page + 1, pages, g_sc2.filtered_count);
    fmui_cell(u, c.left, c.right - 2.f * bw - 10.f, ye, v, u.c->text, FA_L, FX_NONE, 1.f, 25.f);
    fmui_fill_rows(u, c.left, c.right, ye + 25.f, c.bottom);
}

static void sc2_paint_report(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym, uint8_t career_mode) {
    const bool ru = u.ru;
    float y = fmui_heading(u, c.left, c.right, c.top, ru ? "Отчёт скаута" : "Scout Report");
    if (g_sc2.filtered_count <= 0 || g_sc2.selected_hit_idx < 0 || g_sc2.selected_hit_idx >= g_sc2.filtered_count || !g_sc2.rows) {
        fmui_none(u, c.left, c.right, y, ru ? "Выберите игрока в списке" : "Select a player from the list");
        fmui_fill_rows(u, c.left, c.right, y + FMUI_ROW, c.bottom);
        return;
    }
    const auto& p = g_sc2.rows[g_sc2.filtered_indices[g_sc2.selected_hit_idx]];
    const bool far_off = g_sc2.region_access[p.region_id % SC2_REGION_COUNT] == SC2_ACC_OUT_OF_RANGE;
    Sc2FogStarReport rep = sc2_build_fog_scout_report_pure(p, g_sc2.squad_avg_ca, g_sc2.best_juda, g_sc2.best_judp, far_off, ru, g_dof_state.coach.present ? &g_dof_state.coach : nullptr);
    char v[160], pos[48];
    g_sc2.rc_dossier_player_name = fmui_rc(c.left + 130.f, c.top + 1.f, c.right - 4.f, c.top + 21.f);
    const bool name_hot = fmui_hot(u, g_sc2.rc_dossier_player_name);
    fmui_text(u, p.name, g_sc2.rc_dossier_player_name, FF_13, name_hot ? 0xFFF3B0u : u.c->value, FA_R, 1.f, FX_DATA);
    fmui_hit(u, g_sc2.rc_dossier_player_name, p.name);

    const float mid = c.left + floorf((c.right - c.left) * 0.5f);
    auto pair = [&](const char* l1, const char* v1, uint32_t c1, const char* l2, const char* v2, uint32_t c2) {
        fmui_prop(u, c.left, mid - 2.f, y, l1, v1, c1); fmui_prop(u, mid + 2.f, c.right, y, l2, v2, c2); y += FMUI_ROW;
    };
    const uint32_t gold = u.c->value;
    snprintf(pos, sizeof(pos), "%s", sc2_pos_label(p.primary_pos, ru));
    for (uint8_t k = 1u, n = 0u; k <= 8u && n < 2u; ++k)
        if (k != p.primary_pos && (p.pos_mask & static_cast<uint16_t>(1u << k)) != 0u) { strcat(pos, ", "); strcat(pos, sc2_pos_label(k, ru)); ++n; }
    snprintf(v, sizeof(v), "%u", static_cast<unsigned>(p.age));
    pair(ru ? "Возраст" : "Age", v, gold, ru ? "Позиция" : "Position", pos, gold);
    y = fmui_prop(u, c.left, c.right, y, ru ? "Клуб" : "Club", p.club_name);
    char a[32], b[32];
    if (p.value_gbp > 0) fmui_money(p.value_gbp, rate, sym, FM_SHORT, ru, a, sizeof(a)); else snprintf(a, sizeof(a), "-");
    if (p.is_free_agent) snprintf(b, sizeof(b), "%s", ru ? "Бесплатно" : "Free");
    else if (p.asking_gbp > 0) fmui_money(p.asking_gbp, rate, sym, FM_SHORT, ru, b, sizeof(b)); else snprintf(b, sizeof(b), "-");
    const bool cheap = !p.is_free_agent && p.value_gbp > 0 && p.asking_gbp > 0 && p.asking_gbp < p.value_gbp;
    pair(ru ? "Стоимость" : "Value", a, gold, ru ? "Цена" : "Price", b, cheap ? u.c->good : gold);
    if (p.wage_gbp > 0) fmui_money(p.wage_gbp, rate, sym, FM_WEEK, ru, a, sizeof(a)); else snprintf(a, sizeof(a), "-");
    if (p.is_free_agent) snprintf(b, sizeof(b), "%s", ru ? "Нет" : "None");
    else snprintf(b, sizeof(b), ru ? "до %d г." : "until %d", static_cast<int>(p.ct_exp_year ? p.ct_exp_year : static_cast<uint16_t>(era_start_year() + 2u)));
    pair(ru ? "Зарплата" : "Wage", a, gold, ru ? "Контракт" : "Contract", b, (!p.is_free_agent && p.ct_months_left <= 6) ? u.c->warn : gold);
    auto stars = [&](const char* l, uint8_t hs) {
        fmui_row_bg(u, c.left, c.right, y);
        fmui_cell(u, c.left, c.right - 80.f, y, l, u.c->text);
        if (far_off) fmui_cell(u, c.left, c.right, y, ru ? "Неизвестен" : "Unknown", u.c->text, FA_R, FX_NONE, 0.45f);
        else fmui_stars(u, c.right - 71.f, y + 9.f, hs);
        y += FMUI_ROW;
    };
    stars(ru ? "Нынешний уровень" : "Current Ability", rep.cur_half_stars);
    stars(ru ? "Потенциал" : "Potential Ability", rep.pot_half_stars);
    y = fmui_prop(u, c.left, c.right, y, ru ? "Роль в команде" : "Squad Role", dof_role_text(p.role_tier, ru));
    y = fmui_prop(u, c.left, c.right, y, ru ? "Точность отчёта" : "Report Accuracy", ru ? rep.reliability_ru : rep.reliability_en, far_off ? u.c->warn : gold);
    fmui_row_bg(u, c.left, c.right, y, false, false, 38.f);
    fmui_text(u, ru ? rep.tags_ru : rep.tags_en, fmui_rc(c.left + 4.f, y + 1.f, c.right - 4.f, y + 37.f), FF_12W, u.c->text, FA_L, far_off ? 0.55f : 0.9f);
    y += 38.f;
    if ((career_mode == 1u || g_sc2.show_hc_opinion) && rep.hc_opinion_ru[0]) {
        fmui_row_bg(u, c.left, c.right, y);
        fmui_cell(u, c.left, c.right, y, ru ? rep.hc_opinion_ru : rep.hc_opinion_en, gold, FA_L, FX_DATA);
        y += FMUI_ROW;
    }

    bool listed = false;
    for (int k = 0; k < g_sc2.shortlist_count; ++k) if (g_sc2.shortlist_uids[k] == p.person_uid) { listed = true; break; }
    const float bw = floorf((c.right - c.left - 4.f) * 0.5f);
    auto cell = [&](int i) { return fmui_rc(c.left + (i & 1) * (bw + 4.f), y + 3.f + (i / 2) * 25.f, c.left + (i & 1) * (bw + 4.f) + bw, y + 26.f + (i / 2) * 25.f); };
    g_sc2.rc_btn_assign_scout = cell(0);
    g_sc2.rc_btn_shortlist    = cell(1);
    g_sc2.rc_btn_open_profile = cell(2);
    fmui_button(u, g_sc2.rc_btn_assign_scout, ru ? "Отправить скаута" : "Send Scout");
    fmui_button(u, g_sc2.rc_btn_shortlist, listed ? (ru ? "Убрать из списка" : "Remove from Shortlist") : (ru ? "В список желаемых" : "Add to Shortlist"));
    fmui_button(u, g_sc2.rc_btn_open_profile, ru ? "Открыть профиль" : "Open Profile");
    if (career_mode == 1u) {
        g_sc2.rc_btn_hc_opinion = cell(3);
        fmui_button(u, g_sc2.rc_btn_hc_opinion, ru ? "Мнение тренера" : "Coach's View");
    }
    fmui_fill_rows(u, c.left, c.right, y + 54.f, c.bottom);
}

static inline void sc2_paint_docked_screen(
    ID2D1RenderTarget* rt, ID2D1Factory* /*fac*/, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru, double mrate, const char* msym,
    uint8_t career_mode) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const D2D1_RECT_F none = fmui_rc(0.f, 0.f, 0.f, 0.f);
    for (auto& r : g_sc2.rc_table_rows) r = none;
    for (auto& r : g_sc2.rc_map_regions) r = none;
    for (auto& r : g_sc2.rc_col_headers) r = none;
    g_sc2.rc_dossier_player_name = g_sc2.rc_btn_open_profile = g_sc2.rc_btn_shortlist = g_sc2.rc_btn_assign_scout = g_sc2.rc_btn_hc_opinion = none;
    g_sc2.rc_realistic_chip = g_sc2.rc_region_cycle = g_sc2.rc_country_cycle = none;

    D2D1_RECT_F c = fmui_screen(u, ru ? "Скаутинг" : "Scouting");
    fmui_back(u, &g_sc2.rc_close);
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.60f), rx = mid + 4.f;
    char v[128], m[32];

    // Map as high as the player list allows
    const float list_h = 20.f + SC2_PAGE_SIZE * FMUI_ROW + 25.f;
    snprintf(v, sizeof(v), "%s: %s", ru ? "География поиска" : "Scouting Range", campus2_scout_tier_name(g_sc2.campus_scout_lv, ru));
    float y = fmui_heading(u, c.left, mid, c.top, v);
    if (g_sc2.finance_valid) {
        fmui_money(g_sc2.rem_transfer_budget_gbp, mrate, msym, FM_SHORT, ru, m, sizeof(m));
        snprintf(v, sizeof(v), ru ? "Скаутов: %d, бюджет: %s" : "Scouts: %d, Budget: %s", std::max<int>(g_sc2.native_scout_count, g_sc2.scout_list_count), m);
    } else snprintf(v, sizeof(v), ru ? "Скаутов: %d" : "Scouts: %d", std::max<int>(g_sc2.native_scout_count, g_sc2.scout_list_count));
    fmui_text(u, v, fmui_rc(c.left + 260.f, c.top + 1.f, mid - 4.f, c.top + 21.f), FF_13, u.c->value, FA_R);
    const float mh = std::max(120.f, std::min(bot - y - FMUI_GAP - list_h, floorf((mid - c.left) / 3.0f)));
    sc2_draw_map(u, fmui_rc(c.left, y, mid, y + mh));
    sc2_paint_table(u, fmui_rc(c.left, y + mh + FMUI_GAP, mid, bot), mrate, msym);

    float yr = c.top;
    sc2_paint_filters(u, rx, c.right, &yr);
    sc2_paint_report(u, fmui_rc(rx, yr + FMUI_GAP, c.right, bot), mrate, msym, career_mode);
    fmui_status(u, ru ? g_sc2.status_ru : g_sc2.status_en);
    fmui_end(u);
}
