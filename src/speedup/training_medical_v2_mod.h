// =============================================================================
// Module 49: Training Studio & Medical Center with Anatomical Injury Map (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [TrainMedical] Enabled=1 (or quick-jump
// from Campus 2.0 Training/Medical zones), save-scoped locked in <save>.fm.ecosystem.json.
//
// Binary-Verified Live Engine Anchors (FM 2006 v6.0.2f72973):
//   - TRAINING_MANAGER:   0x01330BC0 (vt 0x010BAAA8):
//       +0x1C HUMAN_TRAINING_LIST (+0x20 data*, +0x24 i16 count)
//         -> TRAINING_HUMAN_INFO (vt 0x010D5B84):
//              +0x08 HUMAN_NON_PLAYER*, +0x0C CLUB*
//              +0x10 TRAINING_COACH_LIST (+0x14 data*, +0x18 i16 count)
//                -> TRAINING_COACH: +0x00 PERSON*, +0x04..+0x0C 9x u8 category flags
//              +0x20 TRAINING_SCHEDULE_LIST (+0x24 data*, +0x28 i16 count)
//                -> TRAINING_SCHEDULE (0x1C B): +0x00 u8 type (0..5 builtin, >=6 custom),
//                   +0x01..+0x09 9x u8 intensity sliders (0..25), +0x0C FM_STRING name,
//                   +0x18 u16 schedule_id, +0x1A u8 editable
//   - CLUB (vt 0x010EFFCC):
//       +0xEB u8 training_facilities (1..20), +0x10C physio StepArray (+0x110 data*, +0x114 u8 cnt)
//   - ACTUAL_PLAYER (vt 0x010F12F4):
//       +0x08 i16 condition (0..10000), +0x0A i16 match_fitness (0..10000),
//       +0x0C i16 jadedness (NEVER shown raw!), +0x2C INJURY_HOLDER*, +0xAC PLAYING_DATA*
//   - PLAYING_DATA (vt 0x010BA73C): +0x65 u8 injury_proneness (0..100 -> 1..20, Fog-of-War ONLY!)
//   - INJURY_HOLDER: +0x08 PLAYER_INJURY** array, +0x0C i8 active injury count
//   - PLAYER_INJURY (vt 0x00EA9430):
//       +0x0C INJURY* (vt 0x010E1E84 -> +0x1C FM_STRING localized name, +0x49 u8 contagious),
//       +0x54 start DATE (+0x58 u16 doy, +0x5A u16 year),
//       +0x5C i16 min_duration_days, +0x5E i16 max_duration_days (0x00A47E40 / 0x00A47E70)
//   - GAME_DATE: 0x014EAB38 (+0x00 u16 doy, +0x02 u16 year)
//
// Core Safety Guarantees:
//   - Direct validated live writes to native TRAINING_SCHEDULE+0x01..+0x09 (0..25) via
//     FM 2006's native slider accessors (0x00A8AA50 / 0x00A8B040) with VirtualQuery +
//     strict club ownership (THI+0x0C == human CLUB*) + read-only lock in DoF mode.
//     Zero .fm binary format changes (serialized natively via 0x008881E0 -> 0x00889550).
//   - ZERO raw hex addresses, ZERO internal filenames, ZERO raw hidden numbers (Jadedness /
//     Injury Proneness) anywhere in user-facing UI strings!
//   - STRICT vtable guard 0x010EFE14 (rejects stub 0x010EF344) for any finance lookup.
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

static constexpr uintptr_t VA_TM2_TRAINING_MANAGER = 0x01330BC0u;
static constexpr uintptr_t VA_TM2_VT_TRAIN_MGR     = 0x010BAAA8u;
static constexpr uintptr_t VA_TM2_VT_THI           = 0x010D5B84u;
static constexpr uintptr_t VA_TM2_VT_PLAYER_INJ    = 0x00EA9430u;
static constexpr uintptr_t VA_TM2_VT_INJURY        = 0x010E1E84u;
static constexpr uintptr_t VA_TM2_VT_ACTUAL_PLAYER = 0x010F12F4u;
static constexpr uintptr_t VA_TM2_SCHED_GET_PTR    = 0x00A8AA50u; // uint8_t* __thiscall(sched+1, int16_t cat)
static constexpr uintptr_t VA_TM2_SCHED_GET_VAL    = 0x00A8B040u; // uint8_t  __thiscall(sched+1, int16_t cat, uint8_t is_gk)
static constexpr uintptr_t VA_TM2_SCHED_ASSIGN     = 0x00889340u; // void     __thiscall(TRAINING_SCHEDULE*, const TRAINING_SCHEDULE*)
static constexpr uintptr_t VA_TM2_THI_RECALC       = 0x00554000u; // TRAINING_EDIT_SESSION::recalc_workloads()
static constexpr uintptr_t VA_TM2_PLAYER_SCHED_IDX = 0x007B52C0u; // int32_t  __cdecl(const void* person_iface) -> idx in THI+0x20

static constexpr int TM2_CAT_COUNT       = 9;
static constexpr int TM2_MAX_SCHEDULES   = 24;
static constexpr int TM2_SCHED_PAGE_SIZE = 6;
static constexpr int TM2_MAX_COACHES     = 24;
static constexpr int TM2_MAX_INJURIES    = 24;
static constexpr int TM2_MAX_WORLD_INJ   = 8;
static constexpr int TM2_MAX_RISK_LIST   = 32;
static constexpr int TM2_ZONE_COUNT      = 8;
static constexpr uint8_t TM2_SLIDER_MAX  = 25u;

// -----------------------------------------------------------------------------
// 1. ENUMS & DATA STRUCTURES
// -----------------------------------------------------------------------------
enum Tm2BodyZone : uint8_t {
    TM2_Z_HEAD  = 0, // Head & Neck
    TM2_Z_ARM   = 1, // Shoulder, Arm & Hand
    TM2_Z_TORSO = 2, // Back, Torso & Systemic Illness (also safe fallback!)
    TM2_Z_GROIN = 3, // Groin & Hip
    TM2_Z_THIGH = 4, // Thigh & Hamstring
    TM2_Z_KNEE  = 5, // Knee & Ligaments
    TM2_Z_CALF  = 6, // Shin, Calf & Achilles
    TM2_Z_ANKLE = 7, // Ankle & Foot
};

enum Tm2Severity : uint8_t {
    TM2_SEV_HEALTHY = 0, // Emerald #10B981
    TM2_SEV_MINOR   = 1, // Sky     #38BDF8 (< 7 days / rehab)
    TM2_SEV_MEDIUM  = 2, // Amber   #F59E0B (7..28 days)
    TM2_SEV_SEVERE  = 3, // Crimson #EF4444 (> 28 days)
};

enum Tm2RiskLevel : uint8_t {
    TM2_RISK_LOW      = 0,
    TM2_RISK_MODERATE = 1,
    TM2_RISK_ELEVATED = 2,
    TM2_RISK_CRITICAL = 3,
};

struct Tm2InjuryZoneMapResult {
    Tm2BodyZone zone;
    bool        is_systemic;
    bool        used_fallback;
};

struct Tm2ScheduleEntry {
    uint16_t schedule_id;
    uint8_t  type;                     // 0..5 built-in, >=6 custom
    uint8_t  editable_flag;            // Native TRAINING_SCHEDULE+0x1A
    uint8_t  sliders[TM2_CAT_COUNT];   // Live engine values 0..25
    char     name_ru[48];
    char     name_en[48];
    int      assigned_players;         // First-team squad players currently on this schedule
    bool     is_custom;
    bool     writable_verified;        // True ONLY when ownership + VirtualQuery + mode checks ALL pass!
};

struct Tm2CoachEntry {
    int32_t person_uid;
    char    name[64];
    uint8_t assigned[TM2_CAT_COUNT];   // 0 or 1 from TRAINING_COACH+0x04..+0x0C
    uint8_t assigned_count;
    uint8_t cat_half_stars[TM2_CAT_COUNT]; // 1..10 -> 0.5..5.0 stars
    uint8_t best_half_stars;
    uint8_t best_cat;
};

struct Tm2CategorySummary {
    uint8_t best_half_stars;           // 0..10 (0.5..5.0)
    uint8_t coach_count;
    uint8_t workload_tier;             // 0=Light, 1=Average, 2=Heavy
};

struct Tm2InjuredPlayer {
    int32_t     person_uid;
    char        player_name[64];
    char        club_name[56];
    char        pos_tag[12];
    int32_t     injury_uid;
    char        diagnosis[80];         // Localized directly from INJURY+0x1C!
    Tm2BodyZone body_zone;
    bool        is_systemic;
    Tm2Severity severity;
    int16_t     days_left_min;
    int16_t     days_left_max;
    int16_t     ret_year;
    uint8_t     ret_month;
    uint8_t     ret_day;
    float       cond_pct;
    float       fit_pct;
    bool        is_user_club;
};

struct Tm2RiskPlayer {
    int32_t      person_uid;
    char         player_name[64];
    char         pos_tag[12];
    float        cond_pct;             // 0..100
    float        fit_pct;              // 0..100
    uint8_t      fatigue_band;         // 0=Fresh, 1=Moderate, 2=Jaded, 3=Overtrained (NO raw int!)
    Tm2RiskLevel risk_level;
    int          sort_score;           // Internal sort key ONLY — NEVER displayed!
    bool         physio_flags_prone;   // Fog-of-War gated by club's best physio!
    bool         physio_flags_resilient;
    bool         physio_limited;
    bool         currently_injured;
    Tm2BodyZone  likely_zone;          // Stress zone hint for healthy high-risk players
    char         reason_ru[88];
    char         reason_en[88];
};

struct Tm2LiveSnapshot {
    bool               valid;
    int32_t            club_uid;
    char               club_name[64];
    uint32_t           club_primary_rgb;
    int32_t            cur_abs_day;
    int16_t            cur_year;
    uint8_t            cur_month;
    uint8_t            cur_day;

    // Training context
    uint8_t            training_lv;          // CLUB+0xEB (1..20)
    uint8_t            medical_lv;           // Campus Medical Wing (1..5)
    int                jade_relief_pct;      // Campus Medical recovery bonus %
    uint8_t            physio_count;         // CLUB+0x114
    uint8_t            best_physio_skill;    // Best club physio CA-scaled Physiotherapy (1..20, NEVER shown raw)
    char               best_physio_name[64];
    bool               has_live_schedules;
    bool               ownership_verified;   // Strict THI+0x0C == human CLUB* match!
    bool               dof_locked;           // True in DoF mode (training delegated to Head Coach)
    int                schedule_count;
    Tm2ScheduleEntry   schedules[TM2_MAX_SCHEDULES];
    int                coach_count;
    Tm2CoachEntry      coaches[TM2_MAX_COACHES];
    Tm2CategorySummary cats[TM2_CAT_COUNT];

    // Squad condition summary
    int                squad_count;
    float              avg_cond_pct;
    float              avg_fit_pct;
    uint8_t            squad_fatigue_band;   // 0..3 text level ONLY!
    int                high_risk_count;

    // Medical context
    int                club_inj_count;
    Tm2InjuredPlayer   club_inj[TM2_MAX_INJURIES];
    int                world_inj_count;
    Tm2InjuredPlayer   world_inj[TM2_MAX_WORLD_INJ];
    int                risk_count;
    Tm2RiskPlayer      risk_list[TM2_MAX_RISK_LIST];
};

struct Tm2Runtime {
    Tm2LiveSnapshot snap;
    uint8_t         sub_tab;                 // 0=Training Studio, 1=Medical Center
    int             sel_sched_idx;           // Selected schedule index
    uint16_t        sel_sched_id;            // Selected native TRAINING_SCHEDULE+0x18 ID
    int             sched_page;              // Page index (TM2_SCHED_PAGE_SIZE pills per page)
    bool            user_picked_sched;       // False until player explicitly clicks a schedule pill
    bool            whatif_active;           // Legacy field kept for offline layout audit mock ONLY (unused in live game!)
    uint8_t         whatif_sliders[TM2_CAT_COUNT];
    int32_t         session_club_uid;        // Tracks active club for session baseline capture
    bool            session_orig_valid[TM2_MAX_SCHEDULES];
    uint16_t        session_orig_ids[TM2_MAX_SCHEDULES];
    uint8_t         session_orig_sliders[TM2_MAX_SCHEDULES][TM2_CAT_COUNT];
    bool            session_dirty[TM2_MAX_SCHEDULES];
    bool            last_sync_ok;
    int             dragging_slider_cat;     // -1 when idle, 0..8 during active LMB drag
    uint8_t         med_list_mode;           // 0=Injury Room, 1=Squad Risk Radar
    int             sel_inj_idx;             // Selected index in club_inj (or world_inj when club_inj==0)
    int             sel_risk_idx;            // Selected index in risk_list
    int             med_scroll;
    int             manual_zone_filter;      // -1=auto from selected player, 0..7=inspected zone
    char            status_ru[180];
    char            status_en[180];

    // Interactive clickable rects
    D2D1_RECT_F     rc_close;
    D2D1_RECT_F     rc_sub_tabs[2];
    D2D1_RECT_F     rc_sched_pills[TM2_MAX_SCHEDULES];
    D2D1_RECT_F     rc_sched_prev;
    D2D1_RECT_F     rc_sched_next;
    D2D1_RECT_F     rc_slider_tracks[TM2_CAT_COUNT];
    D2D1_RECT_F     rc_btn_reset_live;       // Alias / Revert button rect
    D2D1_RECT_F     rc_btn_native_training;  // Open Native Training button rect
    D2D1_RECT_F     rc_med_mode_tabs[2];
    D2D1_RECT_F     rc_med_rows[8];
    D2D1_RECT_F     rc_zone_pills[TM2_ZONE_COUNT];
    D2D1_RECT_F     rc_btn_open_profile;
};

static Tm2Runtime g_tm2 = {};

// -----------------------------------------------------------------------------
// 2. COLOR, LABEL & CASE-INSENSITIVE UTF-8 HELPERS (ZERO RAW HEX!)
// -----------------------------------------------------------------------------
static inline D2D1_COLOR_F tm2_hex(uint32_t rgb, float a = 1.0f) {
    return d2d_rgba(((rgb >> 16) & 0xFFu) / 255.f, ((rgb >> 8) & 0xFFu) / 255.f, (rgb & 0xFFu) / 255.f, a);
}

static inline uint32_t tm2_slider_color_rgb_pure(uint8_t val) {
    if (val >= 20u) return 0xEF4444u; // Overload / injury risk (Crimson)
    if (val >= 15u) return 0xF59E0Bu; // High intensity (Amber)
    if (val >= 8u)  return 0x38BDF8u; // Medium balanced (Sky Blue)
    return 0x10B981u;                 // Light / recovery (Emerald)
}

static inline uint32_t tm2_severity_color_rgb_pure(Tm2Severity sev) {
    switch (sev) {
        case TM2_SEV_SEVERE: return 0xEF4444u; // > 4 weeks
        case TM2_SEV_MEDIUM: return 0xF59E0Bu; // 1-4 weeks
        case TM2_SEV_MINOR:  return 0x38BDF8u; // < 7 days / rehab
        default:             return 0x10B981u; // Healthy
    }
}

static inline uint32_t tm2_risk_color_rgb_pure(Tm2RiskLevel r) {
    switch (r) {
        case TM2_RISK_CRITICAL: return 0xEF4444u;
        case TM2_RISK_ELEVATED: return 0xF59E0Bu;
        case TM2_RISK_MODERATE: return 0x38BDF8u;
        default:                return 0x10B981u;
    }
}

static inline Tm2Severity tm2_classify_injury_severity_pure(int16_t days_left_max) {
    if (days_left_max > 28) return TM2_SEV_SEVERE;
    if (days_left_max >= 7) return TM2_SEV_MEDIUM;
    return TM2_SEV_MINOR;
}

static inline const char* tm2_cat_name(int cat, bool ru) {
    static const char* kRu[TM2_CAT_COUNT] = {
        "Сила", "Выносливость", "Вратари", "Тактика", "Контроль мяча",
        "Оборона", "Атака", "Удары", "Стандарты"
    };
    static const char* kEn[TM2_CAT_COUNT] = {
        "Strength", "Aerobic", "Goalkeeping", "Tactics", "Ball Control",
        "Defending", "Attacking", "Shooting", "Set Pieces"
    };
    if (cat < 0 || cat >= TM2_CAT_COUNT) cat = 0;
    return ru ? kRu[cat] : kEn[cat];
}

static inline const char* tm2_cat_short_name(int cat, bool ru) {
    static const char* kRu[TM2_CAT_COUNT] = {
        "Сила", "Аэроб.", "Врат.", "Тактика", "Контроль",
        "Оборона", "Атака", "Удары", "Станд."
    };
    static const char* kEn[TM2_CAT_COUNT] = {
        "Strength", "Aerobic", "GK", "Tactics", "Ball Ctrl",
        "Defend", "Attack", "Shooting", "Set Pcs"
    };
    if (cat < 0 || cat >= TM2_CAT_COUNT) cat = 0;
    return ru ? kRu[cat] : kEn[cat];
}

static inline const char* tm2_zone_name(Tm2BodyZone z, bool ru) {
    static const char* kRu[TM2_ZONE_COUNT] = {
        "Голова и шея", "Плечо и рука", "Спина и корпус", "Пах и таз",
        "Бедро", "Колено", "Голень и икра", "Голеностоп и стопа"
    };
    static const char* kEn[TM2_ZONE_COUNT] = {
        "Head & Neck", "Shoulder & Arm", "Back & Torso", "Groin & Hip",
        "Thigh & Hamstring", "Knee", "Shin & Calf", "Ankle & Foot"
    };
    int idx = static_cast<int>(z);
    if (idx < 0 || idx >= TM2_ZONE_COUNT) idx = TM2_Z_TORSO;
    return ru ? kRu[idx] : kEn[idx];
}

static inline const char* tm2_zone_short(Tm2BodyZone z, bool ru) {
    static const char* kRu[TM2_ZONE_COUNT] = {
        "Голова", "Рука", "Корпус", "Пах", "Бедро", "Колено", "Голень", "Стопа"
    };
    static const char* kEn[TM2_ZONE_COUNT] = {
        "Head", "Arm", "Torso", "Groin", "Thigh", "Knee", "Calf", "Ankle"
    };
    int idx = static_cast<int>(z);
    if (idx < 0 || idx >= TM2_ZONE_COUNT) idx = TM2_Z_TORSO;
    return ru ? kRu[idx] : kEn[idx];
}

static inline const char* tm2_fatigue_label(uint8_t band, bool ru) {
    if (ru) {
        switch (band) {
            case 3u: return "Переутомление";
            case 2u: return "Высокая";
            case 1u: return "Умеренная";
            default: return "Нет";
        }
    }
    switch (band) {
        case 3u: return "Exhausted";
        case 2u: return "Tired";
        case 1u: return "Slightly tired";
        default: return "Fresh";
    }
}

static inline const char* tm2_risk_label(Tm2RiskLevel r, bool ru) {
    if (ru) {
        switch (r) {
            case TM2_RISK_CRITICAL: return "Очень высокий";
            case TM2_RISK_ELEVATED: return "Высокий";
            case TM2_RISK_MODERATE: return "Средний";
            default:                return "Низкий";
        }
    }
    switch (r) {
        case TM2_RISK_CRITICAL: return "Very high";
        case TM2_RISK_ELEVATED: return "High";
        case TM2_RISK_MODERATE: return "Medium";
        default:                return "Low";
    }
}

static inline const char* tm2_workload_label(uint8_t tier, bool ru) {
    if (ru) {
        if (tier >= 2u) return "Тяжёлая";
        if (tier == 1u) return "Средняя";
        return "Лёгкая";
    }
    if (tier >= 2u) return "Heavy";
    if (tier == 1u) return "Average";
    return "Light";
}

static inline const char* tm2_physio_quality_label(uint8_t skill, bool ru) {
    if (skill >= 16u) return ru ? "Высшая"     : "Outstanding";
    if (skill >= 13u) return ru ? "Высокая"     : "Very good";
    if (skill >= 10u) return ru ? "Хорошая"    : "Good";
    if (skill >= 1u)  return ru ? "Средняя"     : "Average";
    return ru ? "Нет специалистов" : "None";
}

// Lowercases ASCII + UTF-8 Cyrillic (А-Я -> а-я, Ё -> ё) for reliable localized matching!
static inline void tm2_utf8_tolower(const char* src, char* dst, size_t cap) {
    if (!dst || cap == 0) return;
    size_t di = 0;
    if (!src) { dst[0] = '\0'; return; }
    for (size_t i = 0; src[i] && di + 2 < cap; ) {
        unsigned char c0 = static_cast<unsigned char>(src[i]);
        if (c0 < 0x80u) {
            dst[di++] = (c0 >= 'A' && c0 <= 'Z') ? static_cast<char>(c0 + 32u) : static_cast<char>(c0);
            ++i;
        } else if (c0 == 0xD0u && src[i + 1]) {
            unsigned char c1 = static_cast<unsigned char>(src[i + 1]);
            if (c1 >= 0x90u && c1 <= 0x9Fu) {
                dst[di++] = static_cast<char>(0xD0u);
                dst[di++] = static_cast<char>(c1 + 0x20u);
            } else if (c1 >= 0xA0u && c1 <= 0xAFu) {
                dst[di++] = static_cast<char>(0xD1u);
                dst[di++] = static_cast<char>(c1 - 0x20u);
            } else if (c1 == 0x81u) { // Ё -> ё
                dst[di++] = static_cast<char>(0xD1u);
                dst[di++] = static_cast<char>(0x91u);
            } else {
                dst[di++] = static_cast<char>(c0);
                dst[di++] = static_cast<char>(c1);
            }
            i += 2;
        } else {
            dst[di++] = static_cast<char>(c0);
            ++i;
        }
    }
    dst[di] = '\0';
}

// -----------------------------------------------------------------------------
// 3. PURE INJURY -> 8 ANATOMICAL BODY ZONES MAPPER (WITH SAFE TORSO FALLBACK!)
// -----------------------------------------------------------------------------
static inline Tm2InjuryZoneMapResult tm2_map_injury_to_zone_pure(int32_t /*inj_uid*/, const char* inj_name, bool contagious_flag = false) {
    Tm2InjuryZoneMapResult res{ TM2_Z_TORSO, contagious_flag, false };
    if (!inj_name || !inj_name[0]) {
        res.used_fallback = !contagious_flag;
        return res;
    }
    char lo[160] = {};
    tm2_utf8_tolower(inj_name, lo, sizeof(lo));

    auto has_any = [&](const char* const* kws, int n) -> bool {
        for (int i = 0; i < n; ++i) {
            if (strstr(lo, kws[i]) != nullptr) return true;
        }
        return false;
    };

    // 1. Systemic Illness / Virus / Infection -> Torso + Systemic Contour Halo!
    static const char* kIllness[] = {
        "virus", "flu", "cold", "illness", "poison", "infect", "fever", "exhaust", "fatigue",
        "вирус", "грипп", "простуд", "отравлен", "инфекц", "болезн", "лихорад", "ангин", "истощен"
    };
    if (contagious_flag || has_any(kIllness, sizeof(kIllness) / sizeof(kIllness[0]))) {
        res.zone = TM2_Z_TORSO;
        res.is_systemic = true;
        res.used_fallback = false;
        return res;
    }

    // 2. Knee & Ligaments (check BEFORE leg/thigh so "knee ligament"/"cruciate" maps to Knee!)
    static const char* kKnee[] = {
        "knee", "cruciate", "acl", "mcl", "pcl", "menisc", "cartilage", "patella", "kneecap",
        "колен", "крестообраз", "мениск", "хрящ", "надколен", "чашечк"
    };
    if (has_any(kKnee, sizeof(kKnee) / sizeof(kKnee[0]))) {
        res.zone = TM2_Z_KNEE; return res;
    }

    // 3. Ankle & Foot (check BEFORE finger/toe ambiguity!)
    static const char* kAnkle[] = {
        "ankle", "foot", "feet", "metatars", "heel", "toe", "plantar", "instep", "sole",
        "голеностоп", "лодыжк", "стоп", "ступн", "плюсн", "пятк", "подошв", "пальца ног", "палец ног"
    };
    if (has_any(kAnkle, sizeof(kAnkle) / sizeof(kAnkle[0]))) {
        res.zone = TM2_Z_ANKLE; return res;
    }

    // 4. Shin, Calf & Achilles (incl. broken/fractured lower leg)
    static const char* kCalf[] = {
        "calf", "shin", "achilles", "tibia", "fibula", "lower leg", "broken leg", "fractured leg", "gashed leg",
        "икр", "голен", "ахилл", "берцов", "перелом ног", "сломанн", "рваная рана ног"
    };
    if (has_any(kCalf, sizeof(kCalf) / sizeof(kCalf[0]))) {
        res.zone = TM2_Z_CALF; return res;
    }

    // 5. Thigh & Hamstring
    static const char* kThigh[] = {
        "hamstring", "thigh", "quad", "dead leg", "upper leg", "leg strain",
        "бедр", "задн", "подколен", "квадрицепс", "четырехглав", "четырёхглав", "мышц ног"
    };
    if (has_any(kThigh, sizeof(kThigh) / sizeof(kThigh[0]))) {
        res.zone = TM2_Z_THIGH; return res;
    }

    // 6. Groin & Hip
    static const char* kGroin[] = {
        "groin", "hip", "hernia", "adductor", "pelvi", "pubis", "glute", "buttock",
        "пах", "таз", "грыж", "приводящ", "ягодиц"
    };
    if (has_any(kGroin, sizeof(kGroin) / sizeof(kGroin[0]))) {
        res.zone = TM2_Z_GROIN; return res;
    }

    // 7. Head & Neck
    static const char* kHead[] = {
        "head", "concuss", "neck", "jaw", "cheek", "nose", "skull", "facial", "eye", "ear", "concussion",
        "голов", "сотряс", "шея", "шеи", "шей", "челюст", "скул", "нос", "череп", "лиц", "глаз", "ухо", "уха"
    };
    if (has_any(kHead, sizeof(kHead) / sizeof(kHead[0]))) {
        res.zone = TM2_Z_HEAD; return res;
    }

    // 8. Shoulder, Arm & Hand
    static const char* kArm[] = {
        "shoulder", "collarbone", "clavicle", "arm", "elbow", "wrist", "hand", "finger", "thumb", "forearm", "bicep",
        "плеч", "ключиц", "рук", "локт", "запяст", "кист", "палец", "пальц", "предплеч"
    };
    if (has_any(kArm, sizeof(kArm) / sizeof(kArm[0]))) {
        res.zone = TM2_Z_ARM; return res;
    }

    // 9. Back, Ribs, Chest, Abdomen -> Torso
    static const char* kTorso[] = {
        "back", "rib", "chest", "abdom", "stomach", "spine", "disc", "torso", "trunk", "side", "collar",
        "спин", "ребр", "рёбр", "груд", "живот", "позвоноч", "поясниц", "корпус", "боков", "мышц пресса"
    };
    if (has_any(kTorso, sizeof(kTorso) / sizeof(kTorso[0]))) {
        res.zone = TM2_Z_TORSO; return res;
    }

    // Safe Fallback: any unrecognized / modded custom injury highlights Torso cleanly!
    res.zone = TM2_Z_TORSO;
    res.used_fallback = true;
    return res;
}

// -----------------------------------------------------------------------------
// 4. PURE COACHING STARS (9 CATEGORIES), WORKLOAD & FOG-OF-WAR INJURY RISK
// -----------------------------------------------------------------------------
struct Tm2CoachAttrs {
    uint8_t gk, att, def, fit, men, tec, tac;
    uint8_t det, disc, mot;
};

// Authentic FM 2006 9-Category Coaching Rating (returns half-stars 1..10 -> 0.5..5.0)
static inline uint8_t tm2_compute_coach_cat_half_stars_pure(const Tm2CoachAttrs& a, int cat, uint8_t assigned_cats) {
    int ddm = static_cast<int>(a.det) + static_cast<int>(a.disc) + static_cast<int>(a.mot);
    double raw = 0.0, max_v = 1.0;
    switch (cat) {
        case 0: // Strength
        case 1: // Aerobic
            raw = a.fit * 9.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
        case 2: // Goalkeeping
            raw = a.gk  * 9.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
        case 3: // Tactics
            raw = a.tac * 9.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
        case 4: // Ball Control
            raw = a.tec * 6.0 + a.men * 3.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
        case 5: // Defending
            raw = a.def * 8.0 + a.tac * 3.0 + ddm * 2.0; max_v = 20.0 * 11.0 + 60.0 * 2.0; break;
        case 6: // Attacking
            raw = a.att * 6.0 + a.tac * 3.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
        case 7: // Shooting
            raw = a.tec * 6.0 + a.att * 6.0 + ddm * 2.0; max_v = 20.0 * 12.0 + 60.0 * 2.0; break;
        default: // Set Pieces
            raw = (a.att + a.men + a.tec) * 3.0 + ddm * 2.0; max_v = 20.0 * 9.0 + 60.0 * 2.0; break;
    }
    double norm = raw / max_v;
    // Authentic FM 2006 coaching overload penalty when spread across too many categories!
    if (assigned_cats >= 6u) norm *= 0.84;
    else if (assigned_cats >= 4u) norm *= 0.92;
    int hs = static_cast<int>(floor(norm * 9.5 + 1.0));
    if (hs < 1) hs = 1;
    if (hs > 10) hs = 10;
    return static_cast<uint8_t>(hs);
}

static inline uint8_t tm2_compute_cat_workload_tier_pure(uint8_t assigned_coaches, int squad_count) {
    if (assigned_coaches == 0u) return 2u; // Heavy (unassigned)
    int ratio = (squad_count > 0 ? squad_count : 22) / static_cast<int>(assigned_coaches);
    if (ratio >= 18) return 2u; // Heavy
    if (ratio >= 10) return 1u; // Average
    return 0u;                  // Light
}

static inline int tm2_compute_overall_workload_pct_pure(const uint8_t sliders[TM2_CAT_COUNT]) {
    int sum = 0;
    for (int i = 0; i < TM2_CAT_COUNT; ++i) sum += std::min<int>(TM2_SLIDER_MAX, sliders[i]);
    // Standard FM06 full-time balanced schedule sums ~88..110; heavy >= 145; overload >= 175
    int pct = (sum * 100) / (TM2_CAT_COUNT * 20);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    return pct;
}

static inline uint8_t tm2_classify_fatigue_band_pure(int16_t jadedness) {
    if (jadedness >= 550) return 3u;
    if (jadedness >= 300) return 2u;
    if (jadedness >= 120) return 1u;
    return 0u;
}

static inline bool tm2_is_overtraining_warning_pure(int overall_workload_pct, uint8_t squad_fatigue_band, float avg_cond_pct) {
    if (overall_workload_pct >= 72 && squad_fatigue_band >= 2u) return true;
    if (overall_workload_pct >= 80 && avg_cond_pct < 90.0f) return true;
    if (squad_fatigue_band >= 3u) return true;
    return false;
}

struct Tm2RiskInput {
    int32_t person_uid;
    int16_t cond_10k;          // ACTUAL_PLAYER+0x08 (0..10000)
    int16_t fit_10k;           // ACTUAL_PLAYER+0x0A (0..10000)
    int16_t jadedness;         // ACTUAL_PLAYER+0x0C (HIDDEN — NEVER output raw!)
    uint8_t inj_prone_raw;     // PLAYING_DATA+0x65 (0..100 -> 1..20, HIDDEN — Fog-of-War ONLY!)
    int     workload_pct;      // Active schedule overall workload 0..100
    uint8_t best_physio_skill; // Best club physio skill 1..20
    uint8_t campus_med_lv;     // Campus Medical Wing 1..5
    bool    currently_injured;
};

struct Tm2RiskOutput {
    Tm2RiskLevel level;
    uint8_t      fatigue_band;
    int          sort_score;
    bool         physio_flags_prone;
    bool         physio_flags_resilient;
    bool         physio_limited;
    Tm2BodyZone  likely_zone;
    char         reason_ru[88];
    char         reason_en[88];
};

// Pure Fog-of-War Injury Risk Calculator (ZERO raw hidden Injury Proneness or Jadedness leaked!)
static inline Tm2RiskOutput tm2_evaluate_player_injury_risk_pure(const Tm2RiskInput& in) {
    Tm2RiskOutput out{};
    float cond = std::max(0.f, std::min(100.f, in.cond_10k * 0.01f));
    float fit  = std::max(0.f, std::min(100.f, in.fit_10k  * 0.01f));
    out.fatigue_band = tm2_classify_fatigue_band_pure(in.jadedness);

    uint8_t ip20 = dof2_scale_pl_hidden_pure(in.inj_prone_raw);
    uint8_t ps   = in.best_physio_skill;
    uint32_t dh  = (static_cast<uint32_t>(in.person_uid) * 2654435761u) % 100u;

    // Fog-of-War filter strictly gated by best club physio's Physiotherapy attribute!
    if (ps >= 15u) {
        if (ip20 >= 14u) out.physio_flags_prone     = true;
        else if (ip20 <= 6u) out.physio_flags_resilient = true;
    } else if (ps >= 10u) {
        bool sees = (dh < 78u);
        if (sees && ip20 >= 16u) out.physio_flags_prone = true;
        else if (sees && ip20 <= 5u) out.physio_flags_resilient = true;
    } else {
        out.physio_limited = true;
        if (ip20 >= 18u) out.physio_flags_prone = true;
    }

    int score = 10;
    if (cond < 75.f)      score += 36;
    else if (cond < 85.f) score += 22;
    else if (cond < 92.f) score += 10;

    if (fit < 65.f)       score += 18;
    else if (fit < 80.f)  score += 8;

    score += static_cast<int>(out.fatigue_band) * 16;
    if (in.workload_pct >= 78)      score += 18;
    else if (in.workload_pct >= 62) score += 9;

    if (out.physio_flags_prone)     score += (ip20 >= 17u && ps >= 14u) ? 24 : 16;
    if (out.physio_flags_resilient) score -= 8;
    // Campus Medical Center recovery tier softens overload risk modestly
    if (in.campus_med_lv >= 4u)     score -= 6;
    else if (in.campus_med_lv >= 2u) score -= 3;
    if (in.currently_injured)       score += 20;

    if (score < 0) score = 0;
    if (score > 100) score = 100;
    out.sort_score = score;

    if (score >= 70)      out.level = TM2_RISK_CRITICAL;
    else if (score >= 46) out.level = TM2_RISK_ELEVATED;
    else if (score >= 24) out.level = TM2_RISK_MODERATE;
    else                  out.level = TM2_RISK_LOW;

    // Likely stress zone for visual anatomical preview on healthy at-risk players
    if (out.fatigue_band >= 2u || in.workload_pct >= 72) out.likely_zone = TM2_Z_THIGH;
    else if (cond < 82.f)                                out.likely_zone = TM2_Z_CALF;
    else if (out.physio_flags_prone)                     out.likely_zone = TM2_Z_KNEE;
    else                                                 out.likely_zone = TM2_Z_ANKLE;

    if (in.currently_injured) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Восстанавливается после травмы");
        snprintf(out.reason_en, sizeof(out.reason_en), "Recovering from an injury");
    } else if (out.fatigue_band >= 2u && out.physio_flags_prone) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Устал и склонен к травмам");
        snprintf(out.reason_en, sizeof(out.reason_en), "Tired and injury prone");
    } else if (out.fatigue_band >= 2u) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Нуждается в отдыхе");
        snprintf(out.reason_en, sizeof(out.reason_en), "Needs a rest");
    } else if (out.physio_flags_prone) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Склонен к травмам");
        snprintf(out.reason_en, sizeof(out.reason_en), "Injury prone");
    } else if (cond < 84.f) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Не восстановился после нагрузки");
        snprintf(out.reason_en, sizeof(out.reason_en), "Has not recovered from recent games");
    } else if (fit < 75.f) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Не хватает игровой практики");
        snprintf(out.reason_en, sizeof(out.reason_en), "Lacks match practice");
    } else if (out.physio_flags_resilient) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Крепкий, травмируется редко");
        snprintf(out.reason_en, sizeof(out.reason_en), "Rarely gets injured");
    } else if (out.physio_limited) {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "Врачи затрудняются с оценкой");
        snprintf(out.reason_en, sizeof(out.reason_en), "The physios are not sure");
    } else {
        snprintf(out.reason_ru, sizeof(out.reason_ru), "В хорошем состоянии");
        snprintf(out.reason_en, sizeof(out.reason_en), "In good shape");
    }
    return out;
}

// Hygiene check: verifies NO raw hidden numbers (Jadedness / Injury Proneness) or raw hex leak!
static inline bool tm2_ui_text_has_leak_pure(const char* s) {
    if (!s || !s[0]) return false;
    if (dof2_ui_text_has_raw_hex_leak_pure(s)) return true;
    if (strstr(s, "PLAYING_DATA") || strstr(s, "ACTUAL_PLAYER") ||
        strstr(s, "TRAINING_MANAGER") || strstr(s, "PLAYER_INJURY") ||
        strstr(s, "jadedness=") || strstr(s, "injury_proneness=") ||
        strstr(s, "ip_raw=") || strstr(s, "jade_raw=")) return true;
    return false;
}

// -----------------------------------------------------------------------------
// 5. LIVE VEH MEMORY READER & VALIDATED DIRECT WRITER (TRAINING_MGR 0x01330BC0)
// -----------------------------------------------------------------------------
static inline bool tm2_is_schedule_locked_pure(bool dof_mode, bool has_live, bool ownership_ok, bool sched_writable) {
    return dof_mode || !has_live || !ownership_ok || !sched_writable;
}

// Pure validated single-slider writer used by both unit tests and the live VEH wrapper
static inline bool tm2_write_schedule_slider_pure(
    uint8_t* sched_bytes, int cat, uint8_t new_val, bool locked_readonly, bool ownership_ok, uint8_t* out_written = nullptr) {
    if (locked_readonly || !ownership_ok || !sched_bytes) return false;
    if (cat < 0 || cat >= TM2_CAT_COUNT) return false;
    uint8_t clamped = (new_val <= TM2_SLIDER_MAX) ? new_val : TM2_SLIDER_MAX;
    if (g_orig_ir_mc_tick != nullptr) {
        if (!dof_is_writable_mem(sched_bytes, 0x1Cu)) return false;
        using GetPtrFn = uint8_t* (__thiscall*)(void*, int16_t);
        using GetValFn = uint8_t  (__thiscall*)(void*, int16_t, uint8_t);
        uint8_t* slot = reinterpret_cast<GetPtrFn>(VA_TM2_SCHED_GET_PTR)(sched_bytes + 1u, static_cast<int16_t>(cat));
        if (!dof_is_writable_mem(slot, 1u) || slot != (sched_bytes + 1u + cat)) return false;
        *slot = clamped;
        uint8_t rb = reinterpret_cast<GetValFn>(VA_TM2_SCHED_GET_VAL)(sched_bytes + 1u, static_cast<int16_t>(cat), 0u);
        if (rb != clamped) return false;
    } else {
        sched_bytes[1u + cat] = clamped;
    }
    if (out_written) *out_written = clamped;
    return true;
}

struct Tm2WriteSliderCtx {
    const void* human_club;
    int         sched_idx;
    uint16_t    expected_sched_id;
    int         cat;
    uint8_t     new_val;
    uint8_t     written_val;
    uint8_t     native_overall;
    bool        ok;
};

static void __cdecl tm2_write_live_slider_inner(void* raw) {
    auto* c = reinterpret_cast<Tm2WriteSliderCtx*>(raw);
    c->ok = false;
    if (!c || g_orig_ir_mc_tick == nullptr) return;
    if (g_dof_cfg.career_mode == DOF_CAREER_DOF) return; // Strict DoF lock!
    if (!dof_is_readable_mem(c->human_club, 0x20u)) return;
    if (c->sched_idx < 0 || c->cat < 0 || c->cat >= TM2_CAT_COUNT) return;

    const uint8_t* tmgr = reinterpret_cast<const uint8_t*>(VA_TM2_TRAINING_MANAGER);
    if (!dof_is_readable_mem(tmgr, 0x28u) || *reinterpret_cast<const uintptr_t*>(tmgr) != VA_TM2_VT_TRAIN_MGR) return;

    const uint8_t* const* thi_data = *reinterpret_cast<const uint8_t* const* const*>(tmgr + 0x20u);
    int16_t thi_cnt = *reinterpret_cast<const int16_t*>(tmgr + 0x24u);
    if (!dof_is_readable_mem(thi_data, 4u) || thi_cnt <= 0 || thi_cnt > 32) return;

    // STRICT club ownership match: NEVER fall back to another club's TRAINING_HUMAN_INFO!
    const uint8_t* my_thi = nullptr;
    for (int16_t ti = 0; ti < thi_cnt; ++ti) {
        const uint8_t* thi = thi_data[ti];
        if (!dof_is_readable_mem(thi, 0x30u) || *reinterpret_cast<const uintptr_t*>(thi) != VA_TM2_VT_THI) continue;
        if (*reinterpret_cast<const void* const*>(thi + 0x0Cu) == c->human_club) { my_thi = thi; break; }
    }
    if (!my_thi) return;

    uint8_t* const* sc_data = *reinterpret_cast<uint8_t* const* const*>(my_thi + 0x24u);
    int16_t sc_cnt = *reinterpret_cast<const int16_t*>(my_thi + 0x28u);
    if (!dof_is_readable_mem(sc_data, 4u) || sc_cnt <= 0 || sc_cnt > 64) return;

    // Match by native schedule_id (+0x18) first so custom schedules stay aligned even if vanilla reorders!
    uint8_t* sc = nullptr;
    if (c->expected_sched_id != 0u) {
        for (int16_t si = 0; si < sc_cnt; ++si) {
            uint8_t* cand = sc_data[si];
            if (!dof_is_writable_mem(cand, 0x1Cu)) continue;
            if (*reinterpret_cast<const uint16_t*>(cand + 0x18u) == c->expected_sched_id) {
                sc = cand;
                break;
            }
        }
    }
    if (!sc && c->sched_idx >= 0 && c->sched_idx < sc_cnt) {
        uint8_t* cand = sc_data[c->sched_idx];
        if (dof_is_writable_mem(cand, 0x1Cu)) {
            uint16_t live_sid = *reinterpret_cast<const uint16_t*>(cand + 0x18u);
            if (c->expected_sched_id == 0u || live_sid == c->expected_sched_id) sc = cand;
        }
    }
    if (!sc) return;

    uint8_t written = 0u;
    if (!tm2_write_schedule_slider_pure(sc, c->cat, c->new_val, false, true, &written)) return;

    using GetValFn = uint8_t (__thiscall*)(void*, int16_t, uint8_t);
    uint8_t is_gk = (sc[0x00u] == 1u || sc[0x00u] == 3u || sc[0x00u] == 5u) ? 1u : 0u;
    c->native_overall = reinterpret_cast<GetValFn>(VA_TM2_SCHED_GET_VAL)(sc + 1u, static_cast<int16_t>(-1), is_gk);
    c->written_val    = written;
    c->ok             = true;
}

static inline int tm2_find_or_alloc_orig_slot_pure(Tm2Runtime& rt, uint16_t sched_id, int fallback_idx) {
    if (sched_id != 0u) {
        for (int i = 0; i < TM2_MAX_SCHEDULES; ++i) {
            if (rt.session_orig_valid[i] && rt.session_orig_ids[i] == sched_id) return i;
        }
        for (int i = 0; i < TM2_MAX_SCHEDULES; ++i) {
            if (!rt.session_orig_valid[i]) return i;
        }
    }
    return (fallback_idx >= 0 && fallback_idx < TM2_MAX_SCHEDULES) ? fallback_idx : 0;
}

static inline int tm2_pick_preferred_schedule_pure(const Tm2ScheduleEntry* schedules, int count) {
    if (!schedules || count <= 0) return 0;
    int best_assigned_idx = -1, best_assigned = 0;
    int first_custom_idx  = -1;
    for (int i = 0; i < count; ++i) {
        if (schedules[i].is_custom && first_custom_idx < 0) first_custom_idx = i;
        if (schedules[i].assigned_players > best_assigned ||
            (schedules[i].assigned_players == best_assigned && best_assigned > 0 && schedules[i].is_custom &&
             (best_assigned_idx < 0 || !schedules[best_assigned_idx].is_custom))) {
            best_assigned     = schedules[i].assigned_players;
            best_assigned_idx = i;
        }
    }
    if (best_assigned_idx >= 0 && best_assigned > 0) return best_assigned_idx;
    if (first_custom_idx >= 0) return first_custom_idx;
    return 0;
}

static inline bool tm2_apply_slider_live(const void* human_club, int sched_idx, int cat, uint8_t new_val) {
    auto& s = g_tm2.snap;
    if (sched_idx < 0 || sched_idx >= s.schedule_count || sched_idx >= TM2_MAX_SCHEDULES) return false;
    if (cat < 0 || cat >= TM2_CAT_COUNT) return false;
    bool locked = tm2_is_schedule_locked_pure(
        g_dof_cfg.career_mode == DOF_CAREER_DOF, s.has_live_schedules, s.ownership_verified, s.schedules[sched_idx].writable_verified);
    if (locked) {
        if (g_dof_cfg.career_mode == DOF_CAREER_DOF) {
            snprintf(g_tm2.status_ru, sizeof(g_tm2.status_ru), "Тренировки ведёт главный тренер.");
            snprintf(g_tm2.status_en, sizeof(g_tm2.status_en), "Training is managed by the head coach.");
        } else {
            snprintf(g_tm2.status_ru, sizeof(g_tm2.status_ru), "Это расписание нельзя изменить.");
            snprintf(g_tm2.status_en, sizeof(g_tm2.status_en), "This schedule cannot be edited.");
        }
        return false;
    }
    int oslot = tm2_find_or_alloc_orig_slot_pure(g_tm2, s.schedules[sched_idx].schedule_id, sched_idx);
    if (!g_tm2.session_orig_valid[oslot]) {
        memcpy(g_tm2.session_orig_sliders[oslot], s.schedules[sched_idx].sliders, TM2_CAT_COUNT);
        g_tm2.session_orig_ids[oslot]   = s.schedules[sched_idx].schedule_id;
        g_tm2.session_orig_valid[oslot] = true;
    }

    uint8_t clamped = (new_val <= TM2_SLIDER_MAX) ? new_val : TM2_SLIDER_MAX;
    Tm2WriteSliderCtx ctx{ human_club, sched_idx, s.schedules[sched_idx].schedule_id, cat, clamped, 0u, 0u, false };
    bool ok = (g_orig_ir_mc_tick != nullptr)
            ? (run_guarded_call(&tm2_write_live_slider_inner, &ctx) && ctx.ok)
            : true;
    if (!ok) {
        s.schedules[sched_idx].writable_verified = false;
        g_tm2.last_sync_ok = false;
        snprintf(g_tm2.status_ru, sizeof(g_tm2.status_ru), "Не удалось обновить расписание.");
        snprintf(g_tm2.status_en, sizeof(g_tm2.status_en), "Could not update the training schedule.");
        return false;
    }
    uint8_t final_v = (g_orig_ir_mc_tick != nullptr) ? ctx.written_val : clamped;
    s.schedules[sched_idx].sliders[cat] = final_v;
    g_tm2.session_dirty[sched_idx] = (memcmp(s.schedules[sched_idx].sliders, g_tm2.session_orig_sliders[oslot], TM2_CAT_COUNT) != 0);
    g_tm2.last_sync_ok = true;
    snprintf(g_tm2.status_ru, sizeof(g_tm2.status_ru), "Расписание обновлено и сохранено в тренировках.");
    snprintf(g_tm2.status_en, sizeof(g_tm2.status_en), "Training schedule updated.");
    return true;
}

static inline bool tm2_revert_schedule_live(const void* human_club, int sched_idx) {
    auto& s = g_tm2.snap;
    if (sched_idx < 0 || sched_idx >= s.schedule_count || sched_idx >= TM2_MAX_SCHEDULES) return false;
    int oslot = tm2_find_or_alloc_orig_slot_pure(g_tm2, s.schedules[sched_idx].schedule_id, sched_idx);
    if (!g_tm2.session_orig_valid[oslot]) return false;
    bool all_ok = true;
    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
        if (!tm2_apply_slider_live(human_club, sched_idx, k, g_tm2.session_orig_sliders[oslot][k])) all_ok = false;
    }
    if (all_ok) {
        g_tm2.session_dirty[sched_idx] = false;
        snprintf(g_tm2.status_ru, sizeof(g_tm2.status_ru), "Исходные значения расписания восстановлены.");
        snprintf(g_tm2.status_en, sizeof(g_tm2.status_en), "Schedule restored to its previous values.");
    }
    return all_ok;
}

static inline void tm2_builtin_sched_name(uint8_t type, char* out_ru, size_t cap_ru, char* out_en, size_t cap_en) {
    switch (type) {
        case 0u: snprintf(out_ru, cap_ru, "Общее");     snprintf(out_en, cap_en, "General"); break;
        case 1u: snprintf(out_ru, cap_ru, "Вратари");            snprintf(out_en, cap_en, "Goalkeepers"); break;
        case 2u: snprintf(out_ru, cap_ru, "Полупрофи");  snprintf(out_en, cap_en, "Part-Time"); break;
        case 3u: snprintf(out_ru, cap_ru, "Вратари (п/п)");  snprintf(out_en, cap_en, "Part-Time Keepers"); break;
        case 4u: snprintf(out_ru, cap_ru, "Молодёжь");      snprintf(out_en, cap_en, "Youth"); break;
        case 5u: snprintf(out_ru, cap_ru, "Молодые вратари");    snprintf(out_en, cap_en, "Youth Keepers"); break;
        default: snprintf(out_ru, cap_ru, "Своё %u", static_cast<unsigned>(type));
                 snprintf(out_en, cap_en, "Custom %u",     static_cast<unsigned>(type)); break;
    }
}

static inline bool tm2_read_player_active_injury_pure(
    const uint8_t* pl, int32_t cur_abs_day, int32_t puid,
    const char* pname, const char* cname, const char* pos_tag, bool is_user_club,
    Tm2InjuredPlayer& out) {
    if (!dof_is_heap_ptr(pl) || *reinterpret_cast<const uintptr_t*>(pl) != VA_TM2_VT_ACTUAL_PLAYER) return false;
    const uint8_t* ih = *reinterpret_cast<const uint8_t* const*>(pl + 0x2Cu);
    if (!dof_is_heap_ptr(ih)) return false;
    int8_t icnt = *reinterpret_cast<const int8_t*>(ih + 0x0Cu);
    if (icnt <= 0 || icnt > 8) return false;
    const uint8_t* const* iarr = *reinterpret_cast<const uint8_t* const* const*>(ih + 0x08u);
    if (!dof_is_heap_ptr(iarr)) return false;

    const uint8_t* pi = iarr[0];
    if (!dof_is_heap_ptr(pi) || *reinterpret_cast<const uintptr_t*>(pi) != VA_TM2_VT_PLAYER_INJ) return false;
    const uint8_t* inj = *reinterpret_cast<const uint8_t* const*>(pi + 0x0Cu);
    if (!dof_is_heap_ptr(inj)) return false;

    memset(&out, 0, sizeof(out));
    out.person_uid   = puid;
    out.is_user_club = is_user_club;
    snprintf(out.player_name, sizeof(out.player_name), "%s", (pname && pname[0]) ? pname : "Player");
    snprintf(out.club_name,   sizeof(out.club_name),   "%s", (cname && cname[0]) ? cname : "Club");
    snprintf(out.pos_tag,     sizeof(out.pos_tag),     "%s", (pos_tag && pos_tag[0]) ? pos_tag : "MID");

    out.injury_uid = *reinterpret_cast<const int32_t*>(inj + 0x14u);
    extract_fm_str_utf8(inj + 0x1Cu, out.diagnosis, sizeof(out.diagnosis));
    if (!out.diagnosis[0]) extract_fm_str_utf8(inj + 0x2Cu, out.diagnosis, sizeof(out.diagnosis));
    if (!out.diagnosis[0]) snprintf(out.diagnosis, sizeof(out.diagnosis), "Muscle strain");
    // Capitalize first letter cleanly (supports ASCII & UTF-8 Cyrillic а-я / ё)
    {
        unsigned char c0 = static_cast<unsigned char>(out.diagnosis[0]);
        if (c0 >= 'a' && c0 <= 'z') {
            out.diagnosis[0] = static_cast<char>(c0 - 32u);
        } else if (c0 == 0xD0u && out.diagnosis[1]) {
            unsigned char c1 = static_cast<unsigned char>(out.diagnosis[1]);
            if (c1 >= 0xB0u && c1 <= 0xBFu) out.diagnosis[1] = static_cast<char>(c1 - 0x20u);
        } else if (c0 == 0xD1u && out.diagnosis[1]) {
            unsigned char c1 = static_cast<unsigned char>(out.diagnosis[1]);
            if (c1 >= 0x80u && c1 <= 0x8Fu) { out.diagnosis[0] = static_cast<char>(0xD0u); out.diagnosis[1] = static_cast<char>(c1 + 0x20u); }
            else if (c1 == 0x91u)           { out.diagnosis[0] = static_cast<char>(0xD0u); out.diagnosis[1] = static_cast<char>(0x81u); }
        }
    }
    bool contagious = (inj[0x49u] != 0u && inj[0x49u] <= 4u &&
                       (*reinterpret_cast<const uintptr_t*>(inj) == VA_TM2_VT_INJURY) &&
                       (inj[0x44u] != 0u)); // Conservative check alongside keyword detector!

    Tm2InjuryZoneMapResult zm = tm2_map_injury_to_zone_pure(out.injury_uid, out.diagnosis, contagious);
    out.body_zone   = zm.zone;
    out.is_systemic = zm.is_systemic;

    // Exact FM 2006 return date math verified at 0x00A47E40 / 0x00A47E70: DATE(pi+0x54) + d_min/d_max!
    uint16_t s_doy = *reinterpret_cast<const uint16_t*>(pi + 0x58u);
    uint16_t s_yr  = *reinterpret_cast<const uint16_t*>(pi + 0x5Au);
    int16_t  d_min = *reinterpret_cast<const int16_t*>(pi + 0x5Cu);
    int16_t  d_max = *reinterpret_cast<const int16_t*>(pi + 0x5Eu);
    if (d_min < 1 || d_min > 730) d_min = 7;
    if (d_max < d_min || d_max > 730) d_max = d_min;

    int32_t start_abs = (s_yr >= 1990u && s_yr <= 2200u && s_doy < 366u)
                      ? (static_cast<int32_t>(s_yr) * 365 + static_cast<int32_t>(s_doy))
                      : cur_abs_day;
    int32_t ret_min_abs = start_abs + d_min;
    int32_t ret_max_abs = start_abs + d_max;
    int32_t left_min = ret_min_abs - cur_abs_day;
    int32_t left_max = ret_max_abs - cur_abs_day;
    if (left_max < 1) { left_min = 1; left_max = std::max<int32_t>(1, d_max); ret_max_abs = cur_abs_day + left_max; }
    if (left_min < 0) left_min = 0;

    out.days_left_min = static_cast<int16_t>(std::min<int32_t>(left_min, 730));
    out.days_left_max = static_cast<int16_t>(std::min<int32_t>(left_max, 730));
    out.severity      = tm2_classify_injury_severity_pure(out.days_left_max);
    campus2_abs_day_to_ymd_pure(ret_max_abs, &out.ret_year, &out.ret_month, &out.ret_day);

    int16_t c10k = *reinterpret_cast<const int16_t*>(pl + 0x08u);
    int16_t f10k = *reinterpret_cast<const int16_t*>(pl + 0x0Au);
    out.cond_pct = (c10k >= 0 && c10k <= 10000) ? (c10k * 0.01f) : 72.0f;
    out.fit_pct  = (f10k >= 0 && f10k <= 10000) ? (f10k * 0.01f) : 65.0f;
    return true;
}

static inline void tm2_sync_live_snapshot(
    const uint8_t* h_club, const uint8_t* h_team, int32_t club_uid, const char* club_name,
    uint32_t club_primary_rgb, int32_t abs_day, uint8_t campus_med_lv, int campus_jade_relief_pct) {

    auto& s = g_tm2.snap;
    memset(&s, 0, sizeof(s));
    if (!dof_is_heap_ptr(h_club) || !dof_is_heap_ptr(h_team)) return;

    s.valid            = true;
    s.club_uid         = club_uid;
    s.club_primary_rgb = club_primary_rgb ? club_primary_rgb : 0x2563EBu;
    s.cur_abs_day      = abs_day;
    campus2_abs_day_to_ymd_pure(abs_day, &s.cur_year, &s.cur_month, &s.cur_day);
    snprintf(s.club_name, sizeof(s.club_name), "%s", (club_name && club_name[0]) ? club_name : "Club");

    uint8_t tr = h_club[0xEBu];
    s.training_lv     = (tr >= 1u && tr <= 20u) ? tr : 10u;
    s.medical_lv      = (campus_med_lv >= 1u && campus_med_lv <= 5u) ? campus_med_lv : campus2_default_medical_lv_pure(s.training_lv);
    s.jade_relief_pct = (campus_jade_relief_pct > 0) ? campus_jade_relief_pct : campus2_jade_relief_pct_pure(s.medical_lv);

    // 1. Read Club Physios from CLUB+0x10C embedded StepArray (+0x110 data*, +0x114 u8 cnt)!
    uint8_t pcnt = h_club[0x114u];
    if (pcnt > 24u) pcnt = 0u;
    s.physio_count = pcnt;
    const uint8_t* const* ph_data = *reinterpret_cast<const uint8_t* const* const*>(h_club + 0x110u);
    if (pcnt > 0u && dof_is_heap_ptr(ph_data)) {
        for (uint8_t i = 0; i < pcnt; ++i) {
            const uint8_t* po = ph_data[i];
            const uint8_t *pif = nullptr, *pp = nullptr, *pnp = nullptr;
            if (!dof_resolve_person_layout(po, &pif, &pp, nullptr, &pnp) || !dof_is_heap_ptr(pnp)) continue;
            int16_t ca = *reinterpret_cast<const int16_t*>(pnp + 0x0Eu);
            const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(pnp + 0x3Cu);
            if (!dof_is_heap_ptr(npd)) continue;
            uint8_t psk = dof2_scale_np_attr_pure(ca, npd[0x3Cu]);
            if (psk > s.best_physio_skill) {
                s.best_physio_skill = psk;
                int32_t ph_uid = dof_is_heap_ptr(pif) ? *reinterpret_cast<const int32_t*>(pif + 0x14u) : 0;
                dof_read_person_name_from_p_utf8(pp, ph_uid, s.best_physio_name, sizeof(s.best_physio_name));
            }
        }
    }
    if (s.best_physio_skill == 0u && pcnt > 0u) s.best_physio_skill = 10u;

    // 2. Read REAL Schedules & Coaches from TRAINING_MANAGER (0x01330BC0 -> +0x1C HUMAN_TRAINING_LIST)!
    s.dof_locked         = (g_dof_cfg.career_mode == DOF_CAREER_DOF);
    s.ownership_verified = false;
    if (g_tm2.session_club_uid != club_uid) {
        g_tm2.session_club_uid = club_uid;
        memset(g_tm2.session_orig_valid, 0, sizeof(g_tm2.session_orig_valid));
        memset(g_tm2.session_orig_ids,   0, sizeof(g_tm2.session_orig_ids));
        memset(g_tm2.session_dirty,      0, sizeof(g_tm2.session_dirty));
        g_tm2.user_picked_sched   = false;
        g_tm2.sel_sched_id        = 0u;
        g_tm2.sel_sched_idx       = 0;
        g_tm2.sched_page          = 0;
        g_tm2.dragging_slider_cat = -1;
    }
    const uint8_t* tmgr = reinterpret_cast<const uint8_t*>(VA_TM2_TRAINING_MANAGER);
    if (dof_is_readable_mem(tmgr, 0x28u) && *reinterpret_cast<const uintptr_t*>(tmgr) == VA_TM2_VT_TRAIN_MGR) {
        const uint8_t* const* thi_data = *reinterpret_cast<const uint8_t* const* const*>(tmgr + 0x20u);
        int16_t thi_cnt = *reinterpret_cast<const int16_t*>(tmgr + 0x24u);
        const uint8_t* my_thi = nullptr;
        const uint8_t* fallback_thi = nullptr;
        if (dof_is_readable_mem(thi_data, 4u) && thi_cnt > 0 && thi_cnt <= 32) {
            for (int16_t ti = 0; ti < thi_cnt; ++ti) {
                const uint8_t* thi = thi_data[ti];
                if (!dof_is_readable_mem(thi, 0x30u) || *reinterpret_cast<const uintptr_t*>(thi) != VA_TM2_VT_THI) continue;
                if (*reinterpret_cast<const void* const*>(thi + 0x0Cu) == h_club) {
                    my_thi = thi;
                    s.ownership_verified = true;
                    break;
                }
                if (!fallback_thi) fallback_thi = thi;
            }
        }
        const uint8_t* read_thi = my_thi ? my_thi : fallback_thi;

        if (read_thi) {
            // 2A. Schedules (THI + 0x20: +0x24 data*, +0x28 i16 count)
            const uint8_t* const* sc_data = *reinterpret_cast<const uint8_t* const* const*>(read_thi + 0x24u);
            int16_t sc_cnt = *reinterpret_cast<const int16_t*>(read_thi + 0x28u);
            if (dof_is_readable_mem(sc_data, 4u) && sc_cnt > 0 && sc_cnt <= 64) {
                for (int16_t si = 0; si < sc_cnt && s.schedule_count < TM2_MAX_SCHEDULES; ++si) {
                    const uint8_t* sc = sc_data[si];
                    if (!dof_is_readable_mem(sc, 0x1Cu)) continue;
                    int idx = s.schedule_count++;
                    auto& e = s.schedules[idx];
                    memset(&e, 0, sizeof(e));
                    e.type              = sc[0x00u];
                    e.schedule_id       = *reinterpret_cast<const uint16_t*>(sc + 0x18u);
                    e.editable_flag     = sc[0x1Au];
                    e.writable_verified = (s.ownership_verified && !s.dof_locked && dof_is_writable_mem(sc, 0x1Cu));
                    for (int c = 0; c < TM2_CAT_COUNT; ++c) {
                        uint8_t v = sc[0x01u + c];
                        e.sliders[c] = (v <= TM2_SLIDER_MAX) ? v : TM2_SLIDER_MAX;
                    }
                    int oslot = tm2_find_or_alloc_orig_slot_pure(g_tm2, e.schedule_id, idx);
                    if (!g_tm2.session_orig_valid[oslot]) {
                        memcpy(g_tm2.session_orig_sliders[oslot], e.sliders, TM2_CAT_COUNT);
                        g_tm2.session_orig_ids[oslot]   = e.schedule_id;
                        g_tm2.session_orig_valid[oslot] = true;
                        g_tm2.session_dirty[idx]        = false;
                    } else {
                        g_tm2.session_dirty[idx] = (memcmp(e.sliders, g_tm2.session_orig_sliders[oslot], TM2_CAT_COUNT) != 0);
                    }
                    char cname_buf[48] = {};
                    extract_fm_str_utf8(sc + 0x0Cu, cname_buf, sizeof(cname_buf));
                    if (cname_buf[0]) {
                        e.is_custom = true;
                        snprintf(e.name_ru, sizeof(e.name_ru), "%s", cname_buf);
                        snprintf(e.name_en, sizeof(e.name_en), "%s", cname_buf);
                    } else {
                        e.is_custom = (e.type >= 6u);
                        tm2_builtin_sched_name(e.type, e.name_ru, sizeof(e.name_ru), e.name_en, sizeof(e.name_en));
                    }
                }
                s.has_live_schedules = (s.schedule_count > 0);
            }

            // 2B. Coaches & Assignments (THI + 0x10: +0x14 data*, +0x18 i16 count)
            const uint8_t* const* co_data = *reinterpret_cast<const uint8_t* const* const*>(read_thi + 0x14u);
            int16_t co_cnt = *reinterpret_cast<const int16_t*>(read_thi + 0x18u);
            if (dof_is_heap_ptr(co_data) && co_cnt > 0 && co_cnt <= 64) {
                for (int16_t ci = 0; ci < co_cnt && s.coach_count < TM2_MAX_COACHES; ++ci) {
                    const uint8_t* co = co_data[ci];
                    if (!dof_is_heap_ptr(co)) continue;
                    const uint8_t* pers = *reinterpret_cast<const uint8_t* const*>(co + 0x00u);
                    const uint8_t *pif = nullptr, *pp = nullptr, *pnp = nullptr;
                    if (!dof_resolve_person_layout(pers, &pif, &pp, nullptr, &pnp) || !dof_is_heap_ptr(pnp)) continue;
                    auto& ce = s.coaches[s.coach_count++];
                    memset(&ce, 0, sizeof(ce));
                    ce.person_uid = dof_is_heap_ptr(pif) ? *reinterpret_cast<const int32_t*>(pif + 0x14u) : 0;
                    dof_read_person_name_from_p_utf8(pp, ce.person_uid, ce.name, sizeof(ce.name));
                    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
                        ce.assigned[k] = (co[0x04u + k] != 0u) ? 1u : 0u;
                        ce.assigned_count += ce.assigned[k];
                    }
                    int16_t ca = *reinterpret_cast<const int16_t*>(pnp + 0x0Eu);
                    const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(pnp + 0x3Cu);
                    Tm2CoachAttrs ca_a{ 10, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
                    if (dof_is_heap_ptr(npd)) {
                        auto c20 = [](uint8_t v) -> uint8_t { return (v >= 1u && v <= 20u) ? v : 10u; };
                        ca_a.disc = c20(npd[0x20u]);
                        ca_a.det  = c20(npd[0x29u]);
                        ca_a.gk   = dof2_scale_np_attr_pure(ca, npd[0x37u]);
                        ca_a.mot  = dof2_scale_np_attr_pure(ca, npd[0x3Bu]);
                        ca_a.att  = dof2_scale_np_attr_pure(ca, npd[0x3Eu]);
                        ca_a.def  = dof2_scale_np_attr_pure(ca, npd[0x3Fu]);
                        ca_a.fit  = dof2_scale_np_attr_pure(ca, npd[0x40u]);
                        ca_a.men  = dof2_scale_np_attr_pure(ca, npd[0x41u]);
                        ca_a.tec  = dof2_scale_np_attr_pure(ca, npd[0x42u]);
                        ca_a.tac  = dof2_scale_np_attr_pure(ca, npd[0x43u]);
                    }
                    uint8_t eff_cnt = ce.assigned_count ? ce.assigned_count : 1u;
                    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
                        ce.cat_half_stars[k] = tm2_compute_coach_cat_half_stars_pure(ca_a, k, eff_cnt);
                        if (ce.assigned[k] && ce.cat_half_stars[k] > ce.best_half_stars) {
                            ce.best_half_stars = ce.cat_half_stars[k];
                            ce.best_cat        = static_cast<uint8_t>(k);
                        }
                    }
                }
            }
        }
    }

    // Fallback default schedule if TRAINING_MANAGER had 0 entries (e.g. non-human context)
    if (s.schedule_count == 0) {
        s.schedule_count = 1;
        auto& e = s.schedules[0];
        tm2_builtin_sched_name(0u, e.name_ru, sizeof(e.name_ru), e.name_en, sizeof(e.name_en));
        static const uint8_t kDef[TM2_CAT_COUNT] = { 11, 11, 0, 11, 11, 11, 11, 11, 11 };
        memcpy(e.sliders, kDef, TM2_CAT_COUNT);
    }
    if (g_tm2.sel_sched_idx < 0 || g_tm2.sel_sched_idx >= s.schedule_count) g_tm2.sel_sched_idx = 0;

    // 3. Scan First-Team Squad (TEAM+0x80) for Condition, Match Fitness, Jadedness, Active Injuries,
    //    Assigned Training Schedule (0x007B52C0) & Risk Radar!
    static const char* kPos6[6] = { "GK", "DEF", "DM", "MID", "AM", "ST" };

    // Count players assigned to each schedule via binary-verified 0x007B52C0(person_iface) BEFORE resolving active schedule!
    int16_t sq_cnt = *reinterpret_cast<const int16_t*>(h_team + 0x88u);
    if (sq_cnt > 0 && sq_cnt <= 128 && g_orig_ir_mc_tick != nullptr && s.has_live_schedules) {
        StepArray* sq_arr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(h_team + 0x80u));
        using PlayerSchedIdxFn = int32_t (__cdecl*)(const void*);
        auto get_ps_idx = reinterpret_cast<PlayerSchedIdxFn>(VA_TM2_PLAYER_SCHED_IDX);
        for (int16_t si = 0; si < sq_cnt; ++si) {
            const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(sq_arr, si));
            const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
            if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr) || !dof_is_heap_ptr(pif) || !dof_is_heap_ptr(ppl)) continue;
            int32_t ps_idx = get_ps_idx(pif);
            if (ps_idx >= 0 && ps_idx < s.schedule_count) {
                s.schedules[ps_idx].assigned_players++;
            }
        }
    }

    // Resolve active schedule: honor user pick by schedule_id, else auto-pick most-assigned / custom schedule!
    if (g_tm2.user_picked_sched && g_tm2.sel_sched_id != 0u) {
        int found = -1;
        for (int i = 0; i < s.schedule_count; ++i) {
            if (s.schedules[i].schedule_id == g_tm2.sel_sched_id) { found = i; break; }
        }
        if (found >= 0) g_tm2.sel_sched_idx = found;
    } else if (!g_tm2.user_picked_sched) {
        g_tm2.sel_sched_idx = tm2_pick_preferred_schedule_pure(s.schedules, s.schedule_count);
    }
    if (g_tm2.sel_sched_idx < 0 || g_tm2.sel_sched_idx >= s.schedule_count) g_tm2.sel_sched_idx = 0;
    g_tm2.sel_sched_id = s.schedules[g_tm2.sel_sched_idx].schedule_id;
    {
        int pages = std::max(1, (s.schedule_count + TM2_SCHED_PAGE_SIZE - 1) / TM2_SCHED_PAGE_SIZE);
        if (!g_tm2.user_picked_sched || g_tm2.sched_page < 0 || g_tm2.sched_page >= pages) {
            g_tm2.sched_page = g_tm2.sel_sched_idx / TM2_SCHED_PAGE_SIZE;
        }
    }

    int active_wl = tm2_compute_overall_workload_pct_pure(s.schedules[g_tm2.sel_sched_idx].sliders);
    if (sq_cnt > 0 && sq_cnt <= 128) {
        StepArray* sq_arr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(h_team + 0x80u));
        double c_sum = 0.0, f_sum = 0.0;
        int64_t j_sum = 0;
        for (int16_t si = 0; si < sq_cnt; ++si) {
            const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(sq_arr, si));
            const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
            if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr)) continue;
            if (!dof_is_heap_ptr(pif) || !dof_is_heap_ptr(pp) || !dof_is_heap_ptr(ppl)) continue;

            int32_t puid = *reinterpret_cast<const int32_t*>(pif + 0x14u);
            char pname[64] = {};
            dof_read_person_name_from_p_utf8(pp, puid, pname, sizeof(pname));
            const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ppl + 0xACu);
            uint8_t rg = dof_role_group_from_pdata(pd);
            const char* ptag = kPos6[rg % 6u];

            int16_t c10k = *reinterpret_cast<const int16_t*>(ppl + 0x08u);
            int16_t f10k = *reinterpret_cast<const int16_t*>(ppl + 0x0Au);
            int16_t jade = *reinterpret_cast<const int16_t*>(ppl + 0x0Cu);
            if (c10k < 0 || c10k > 10000) c10k = 9000;
            if (f10k < 0 || f10k > 10000) f10k = 8500;
            if (jade < -1000 || jade > 2500) jade = 0;
            c_sum += c10k * 0.01;
            f_sum += f10k * 0.01;
            j_sum += jade;
            s.squad_count++;

            Tm2InjuredPlayer inj_rec{};
            bool is_inj = tm2_read_player_active_injury_pure(ppl, abs_day, puid, pname, s.club_name, ptag, true, inj_rec);
            if (is_inj && s.club_inj_count < TM2_MAX_INJURIES) {
                s.club_inj[s.club_inj_count++] = inj_rec;
            }

            if (s.risk_count < TM2_MAX_RISK_LIST) {
                uint8_t ip_raw = dof_is_heap_ptr(pd) ? pd[0x65u] : 40u;
                Tm2RiskInput rin{ puid, c10k, f10k, jade, ip_raw, active_wl, s.best_physio_skill, s.medical_lv, is_inj };
                Tm2RiskOutput rout = tm2_evaluate_player_injury_risk_pure(rin);
                auto& rp = s.risk_list[s.risk_count++];
                rp.person_uid             = puid;
                snprintf(rp.player_name, sizeof(rp.player_name), "%s", pname);
                snprintf(rp.pos_tag,     sizeof(rp.pos_tag),     "%s", ptag);
                rp.cond_pct               = c10k * 0.01f;
                rp.fit_pct                = f10k * 0.01f;
                rp.fatigue_band           = rout.fatigue_band;
                rp.risk_level             = rout.level;
                rp.sort_score             = rout.sort_score;
                rp.physio_flags_prone     = rout.physio_flags_prone;
                rp.physio_flags_resilient = rout.physio_flags_resilient;
                rp.physio_limited         = rout.physio_limited;
                rp.currently_injured      = is_inj;
                rp.likely_zone            = is_inj ? inj_rec.body_zone : rout.likely_zone;
                snprintf(rp.reason_ru, sizeof(rp.reason_ru), "%s", rout.reason_ru);
                snprintf(rp.reason_en, sizeof(rp.reason_en), "%s", rout.reason_en);
                if (rp.risk_level >= TM2_RISK_ELEVATED) s.high_risk_count++;
            }
        }
        if (s.squad_count > 0) {
            s.avg_cond_pct       = static_cast<float>(c_sum / s.squad_count);
            s.avg_fit_pct        = static_cast<float>(f_sum / s.squad_count);
            s.squad_fatigue_band = tm2_classify_fatigue_band_pure(static_cast<int16_t>(j_sum / s.squad_count));
        }
    }

    // Sort Risk Radar descending by internal risk score (highest risk players at top!)
    std::sort(s.risk_list, s.risk_list + s.risk_count, [](const Tm2RiskPlayer& a, const Tm2RiskPlayer& b) {
        if (a.sort_score != b.sort_score) return a.sort_score > b.sort_score;
        return a.cond_pct < b.cond_pct;
    });

    // Aggregate per-category best coaching stars & workload tier!
    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
        uint8_t best_hs = 0u, cnt_k = 0u;
        for (int ci = 0; ci < s.coach_count; ++ci) {
            if (s.coaches[ci].assigned[k]) {
                cnt_k++;
                if (s.coaches[ci].cat_half_stars[k] > best_hs) best_hs = s.coaches[ci].cat_half_stars[k];
            }
        }
        s.cats[k].coach_count     = cnt_k;
        s.cats[k].best_half_stars = best_hs;
        s.cats[k].workload_tier   = tm2_compute_cat_workload_tier_pure(cnt_k, s.squad_count > 0 ? s.squad_count : 22);
    }

    // 4. If user's club currently has 0 injuries (common on Day 1 of a save), sample up to 8 REAL injured
    //    players from g_PERSON_DB so the Medical Center Anatomical Map can inspect live world diagnoses!
    if (s.club_inj_count < 3) {
        void* pdb = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
        StepArray* parr = dof_is_heap_ptr(pdb)
                        ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(pdb) + 0x04u)
                        : nullptr;
        if (dof_is_heap_ptr(parr) && dof_is_heap_ptr(parr->data) && parr->count > 0 && parr->count < 400000) {
            for (int32_t pi = 0; pi < parr->count && s.world_inj_count < TM2_MAX_WORLD_INJ; ++pi) {
                const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(parr, pi));
                const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
                if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr)) continue;
                if (!dof_is_heap_ptr(pif) || !dof_is_heap_ptr(pp) || !dof_is_heap_ptr(ppl)) continue;
                const uint8_t* ih = *reinterpret_cast<const uint8_t* const*>(ppl + 0x2Cu);
                if (!dof_is_heap_ptr(ih)) continue;
                if (*reinterpret_cast<const int8_t*>(ih + 0x0Cu) <= 0) continue;

                const uint8_t* ptm = *reinterpret_cast<const uint8_t* const*>(pp - 0x8Cu);
                const uint8_t* pcl = dof_is_heap_ptr(ptm) ? *reinterpret_cast<const uint8_t* const*>(ptm + 0x38u) : nullptr;
                if (pcl == h_club) continue; // Already in club_inj

                int32_t puid = *reinterpret_cast<const int32_t*>(pif + 0x14u);
                char pname[64] = {}, cname[56] = {};
                dof_read_person_name_from_p_utf8(pp, puid, pname, sizeof(pname));
                if (dof_is_heap_ptr(pcl)) {
                    dof_read_club_name_utf8(pcl, *reinterpret_cast<const int32_t*>(pcl + 0x14u), cname, sizeof(cname));
                } else {
                    snprintf(cname, sizeof(cname), "Free Agent");
                }
                const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ppl + 0xACu);
                uint8_t rg = dof_role_group_from_pdata(pd);
                Tm2InjuredPlayer wi{};
                if (tm2_read_player_active_injury_pure(ppl, abs_day, puid, pname, cname, kPos6[rg % 6u], false, wi)) {
                    s.world_inj[s.world_inj_count++] = wi;
                }
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 6. DRAWN PARTS: SCHEDULE BALANCE CHART AND THE FIGURE OF A FOOTBALLER
// -----------------------------------------------------------------------------
static void tm2_draw_balance(FmUi& u, const D2D1_RECT_F& r, const uint8_t live[TM2_CAT_COUNT], const uint8_t shown[TM2_CAT_COUNT], bool preview) {
    fmui_fill(u, r, 0x000000u, 26.f / 255.f);
    const float cx = floorf((r.left + r.right) * 0.5f), rad = std::min(((r.right - r.left) - 210.f) * 0.5f, ((r.bottom - r.top) - 38.f) * 0.5f);
    const float cy = floorf((r.top + r.bottom) * 0.5f + rad * 0.03f);
    auto at = [&](int k, float f) { float a = -1.5707963f + 6.2831853f * k / TM2_CAT_COUNT; return fmui_pt(cx + cosf(a) * rad * f, cy + sinf(a) * rad * f); };
    for (int ring = 1; ring <= 5; ++ring)
        for (int k = 0; k < TM2_CAT_COUNT; ++k) {
            D2D1_POINT_2F a = at(k, ring * 0.2f), b = at((k + 1) % TM2_CAT_COUNT, ring * 0.2f);
            fmui_line(u, a.x, a.y, b.x, b.y, 0xFFFFFFu, ring == 5 ? 0.22f : 0.09f);
        }
    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
        D2D1_POINT_2F e = at(k, 1.f), l = at(k, 1.f + 9.f / rad);
        fmui_line(u, cx, cy, e.x, e.y, 0xFFFFFFu, 0.09f);
        const char* t = tm2_cat_name(k, u.ru);
        const float w = fmui_text_width(u, t, FF_12) + 2.f;
        FmUiAlign al = (k == 0) ? FA_C : (l.x > cx ? FA_L : FA_R);
        float x0 = (k == 0) ? l.x - w * 0.5f : (l.x > cx ? l.x : l.x - w), y0 = l.y - (k == 0 ? 15.f : 9.f);
        fmui_text(u, t, fmui_rc(x0, y0, x0 + w, y0 + 17.f), FF_12, u.c->text, al, 0.85f);
    }
    ID2D1Factory* fac = nullptr;
    u.rt->GetFactory(&fac);
    auto poly = [&](const uint8_t v[TM2_CAT_COUNT], uint32_t rgb, float fill, float line) {
        ID2D1PathGeometry* g = nullptr; ID2D1GeometrySink* s = nullptr;
        if (!fac || FAILED(fac->CreatePathGeometry(&g)) || !g) return;
        if (SUCCEEDED(g->Open(&s)) && s) {
            s->BeginFigure(at(0, std::max(0.04f, v[0] / 25.f)), D2D1_FIGURE_BEGIN_FILLED);
            for (int k = 1; k < TM2_CAT_COUNT; ++k) s->AddLine(at(k, std::max(0.04f, v[k] / 25.f)));
            s->EndFigure(D2D1_FIGURE_END_CLOSED); s->Close(); s->Release();
        }
        if (fill > 0.f) fmui_shape(u, g, rgb, fill);
        fmui_contour(u, g, rgb, line, 1.3f);
        g->Release();
    };
    if (preview) poly(live, u.c->text, 0.f, 0.45f);
    poly(shown, preview ? u.c->value : u.c->info, 0.22f, 0.9f);
    if (fac) fac->Release();
}

static const char kTm2Body[] =
    "M100,7 C112.5,7 121,17 121.5,32 C124.5,31 126.5,34.5 125.7,40 C125,45 122.8,48 120.8,46.5 C119.5,53.5 116,59.5 111.5,63.5 C111,69 111.5,74.5 114.5,79 "
    "C121.5,85.5 135,87 146,91 C157.5,95 165,104 166.3,118 C167.3,131 168.5,145 170.5,157 C176,170 181,189 183.2,211 C184.6,219 188,226.5 189,236 C190,247 "
    "188,259 184,266.5 C181.5,271 177.3,270.3 176.8,265.5 C176.3,259.5 175.9,254.5 175.5,249.5 C174.3,253.5 170.8,254.5 169,250.5 C167,245 170,234.5 "
    "169.3,217 C162.5,203 154.5,186 151,166 C148.5,153 144.5,141 141,129 C140.8,143 137,158 133,171 C130,184 130.5,197 134,211 C138.5,226 141.5,243 "
    "141,262 C140.8,290 135,316 130.5,338 C129,348 130.4,357 132,367 C135.2,387 130.8,411 124,436 C123.4,444 125,450 130,457 C135.6,464 137,470.5 "
    "130.5,472.5 C122,474.5 111,474 108.5,469.5 C107.5,461 110.5,451 110.5,441 C108.5,420 104.5,398 106.5,376 C107.5,364 106.5,354 106,344 C105.5,316 "
    "103,288 100.8,259 L99.2,259 C97,288 94.5,316 94,344 C93.5,354 92.5,364 93.5,376 C95.5,398 91.5,420 89.5,441 C89.5,451 92.5,461 91.5,469.5 C89,474 "
    "78,474.5 69.5,472.5 C63,470.5 64.4,464 70,457 C75,450 76.6,444 76,436 C69.2,411 64.8,387 68,367 C69.6,357 71,348 69.5,338 C65,316 59.2,290 59,262 "
    "C58.5,243 61.5,226 66,211 C69.5,197 70,184 67,171 C63,158 59.2,143 59,129 C55.5,141 51.5,153 49,166 C45.5,186 37.5,203 30.7,217 C30,234.5 33,245 "
    "31,250.5 C29.2,254.5 25.7,253.5 24.5,249.5 C24.1,254.5 23.7,259.5 23.2,265.5 C22.7,270.3 18.5,271 16,266.5 C12,259 10,247 11,236 C12,226.5 15.4,219 "
    "16.8,211 C19,189 24,170 29.5,157 C31.5,145 32.7,131 33.7,118 C35,104 42.5,95 54,91 C65,87 78.5,85.5 85.5,79 C88.5,74.5 89,69 88.5,63.5 C84,59.5 "
    "80.5,53.5 79.2,46.5 C77.2,48 75,45 74.3,40 C73.5,34.5 75.5,31 78.5,32 C79,17 87.5,7 100,7 Z";
static const char kTm2Lines[] =
    "M102,101.5 C110,98.5 128,100 141,108 E M101,134 C112,143.5 129,140.5 139,127 E M104,151 C109,153.5 114,153.5 118.5,150 E M104,169 C109,171.5 "
    "114,171.5 118.5,168 E M104,187 C108.5,189.5 113.5,189.5 117.5,186 E M121,146 C123,164 123,182 120,199 E M149,97 C152,108 151,119 147,127 E M155,167 "
    "C159,170 165,169 169.5,164 E M179.5,252 C179.8,257 179.4,262 178.8,266 E M183.6,251 C183.8,256 183.2,261 182,265 E M110.5,343 C114,338.5 123,338.5 "
    "127,343.5 C128,351 126.4,358 122,361 C117.5,363 112.6,361 110.8,356 C109.6,351 109.6,347 110.5,343 E M119,378 C118,396 117.6,414 117.4,430 E "
    "M98,101.5 C90,98.5 72,100 59,108 E M99,134 C88,143.5 71,140.5 61,127 E M96,151 C91,153.5 86,153.5 81.5,150 E M96,169 C91,171.5 86,171.5 81.5,168 E "
    "M96,187 C91.5,189.5 86.5,189.5 82.5,186 E M79,146 C77,164 77,182 80,199 E M51,97 C48,108 49,119 53,127 E M45,167 C41,170 35,169 30.5,164 E M20.5,252 "
    "C20.2,257 20.6,262 21.2,266 E M16.4,251 C16.2,256 16.8,261 18,265 E M89.5,343 C86,338.5 77,338.5 73,343.5 C72,351 73.6,358 78,361 C82.5,363 87.4,361 "
    "89.2,356 C90.4,351 90.4,347 89.5,343 E M81,378 C82,396 82.4,414 82.6,430 E M100,104 L100,214 E";
static const char kTm2KitLines[] =
    "M101,221 C114,221 126,219 136,215.5 E M137.5,301.5 C126,306.5 113,307 103.6,303 E M131,378 C124,381 114,381 106.5,379 E M101,222 L101,258 E "
    "M123.5,446.5 C119,449.5 114,449.5 110.6,447.5 E M121,461 C117.5,463 113.5,463 110,461.5 E M99,221 C86,221 74,219 64,215.5 E M62.5,301.5 C74,306.5 "
    "87,307 96.4,303 E M69,378 C76,381 86,381 93.5,379 E M99,222 L99,258 E M76.5,446.5 C81,449.5 86,449.5 89.4,447.5 E M79,461 C82.5,463 86.5,463 90,461.5 "
    "E";
static const char kTm2Shorts[] =
    "M40,214 C80,222 120,222 160,214 L160,300 C140,308 118,308 101,300 L99,300 C82,308 60,308 40,300 Z";
static const char kTm2Socks[] =
    "M40,376 C70,381 130,381 160,376 L160,449 C130,456 70,456 40,449 Z";
static const char kTm2Boots[] =
    "M40,449 C70,455 130,455 160,449 L160,482 L40,482 Z";
static const char* const kTm2ZoneShape[TM2_ZONE_COUNT] = {
    "M70,0 L130,0 L130,78 C120,86 108,90 100,90 C92,90 80,86 70,78 Z",
    "M144,84 C151,96 149,112 138,132 L146,290 L200,290 L200,84 Z M56,84 C49,96 51,112 62,132 L54,290 L0,290 L0,84 Z",
    "M70,79 C80,86 92,90 100,90 C108,90 120,86 130,79 L145,84 C151,96 149,112 139,131 L140,206 C126,213 112,216 100,216 C88,216 74,213 60,206 L61,131 C51,112 49,96 55,84 Z",
    "M56,205 C74,213 88,216 100,216 C112,216 126,213 144,205 L146,236 C132,246 114,258 100,274 C86,258 68,246 54,236 Z",
    "M50,237 C68,246 86,258 100,274 C114,258 132,246 150,237 L148,330 C134,336 118,338 100,338 C82,338 66,336 52,330 Z",
    "M52,330 C66,336 82,338 100,338 C118,338 134,336 148,330 L148,369 C134,364 118,364 100,366 C82,364 66,364 52,369 Z",
    "M52,369 C66,364 82,364 100,366 C118,364 134,364 148,369 L146,434 C132,440 116,441 100,440 C84,441 68,440 54,434 Z",
    "M54,434 C68,440 84,441 100,440 C116,441 132,440 146,434 L150,480 L50,480 Z"
};
struct Tm2Callout { const char* diagnosis; const char* term; uint32_t rgb; bool whole_body; };

// Front view in a 200 x 482 sheet with a name on a thin line for each of the eight areas.
static void tm2_draw_figure(FmUi& u, const D2D1_RECT_F& r, int zone, bool marked, const Tm2Callout& co, uint32_t club_rgb) {
    fmui_fill(u, r, 0x000000u, 0.20f);
    for (float x = r.left + 20.f; x < r.right; x += 20.f) fmui_line(u, x + 0.5f, r.top, x + 0.5f, r.bottom, 0xBED4ECu, 0.035f);
    for (float y = r.top + 20.f; y < r.bottom; y += 20.f) fmui_line(u, r.left, y + 0.5f, r.right, y + 0.5f, 0xBED4ECu, 0.035f);
    const float k = ((r.bottom - r.top) - 16.f) / 482.f, ox = floorf((r.left + r.right) * 0.5f - 100.f * k), oy = r.top + 6.f;

    ID2D1PathGeometry* body = fmui_outline(u, FG_BODY, kTm2Body);
    ID2D1PathGeometry* lines = fmui_outline(u, FG_LINES, kTm2Lines);
    ID2D1PathGeometry* kit = fmui_outline(u, FG_KIT_LINES, kTm2KitLines);
    ID2D1PathGeometry* shorts = fmui_outline_in(u, FG_SHORTS, kTm2Shorts, body);
    ID2D1PathGeometry* socks = fmui_outline_in(u, FG_SOCKS, kTm2Socks, body);
    ID2D1PathGeometry* boots = fmui_outline_in(u, FG_BOOTS, kTm2Boots, body);
    ID2D1PathGeometry* area = marked ? fmui_outline_in(u, FG_ZONE0 + zone, kTm2ZoneShape[zone], body) : nullptr;

    D2D1_MATRIX_3X2_F keep = fmui_push(u, ox + 3.f, oy + 4.f, k);
    fmui_shape(u, body, 0x000000u, 0.30f);                                     // soft shadow
    fmui_pop(u, keep);
    keep = fmui_push(u, ox, oy, k);
    fmui_shape(u, body, 0x5B7189u, 1.f);
    if (club_rgb) { fmui_shape(u, shorts, club_rgb, 0.16f); fmui_shape(u, socks, club_rgb, 0.16f); }
    fmui_shape(u, shorts, 0x08101Au, 0.22f);
    fmui_shape(u, socks, 0x08101Au, 0.22f);
    fmui_shape(u, boots, 0x08101Au, 0.48f);
    if (marked && co.whole_body) fmui_shape(u, body, co.rgb, 0.30f);
    if (area) { fmui_shape(u, area, co.rgb, 0.62f); fmui_contour(u, area, co.rgb, 1.f, 1.2f / k); }
    fmui_contour(u, lines, 0xDCE8F4u, 0.30f, 0.9f / k);
    fmui_contour(u, kit, 0xDCE8F4u, 0.38f, 0.9f / k);
    fmui_contour(u, body, 0xC4D6E6u, 0.80f, 1.1f / k);
    fmui_pop(u, keep);

    // Head, arm, thigh and calf are named on the right, the rest on the left
    struct Side { float ax, ay, ly; bool right; };
    static const Side kSide[TM2_ZONE_COUNT] = {
        { 119.f,  30.f,  22.f, true  }, { 168.f, 150.f, 142.f, true  }, {  72.f, 150.f, 128.f, false }, {  74.f, 226.f, 218.f, false },
        { 134.f, 300.f, 292.f, true  }, {  70.f, 352.f, 326.f, false }, { 129.f, 402.f, 388.f, true  }, {  70.f, 462.f, 436.f, false },
    };
    const float lx1 = ox + 8.f * k, rx0 = ox + 192.f * k;
    for (int z = 0; z < TM2_ZONE_COUNT; ++z) {
        const Side& s = kSide[z];
        const bool on = marked && z == zone;
        const char* t = tm2_zone_name(static_cast<Tm2BodyZone>(z), u.ru);
        const float w = std::min(fmui_text_width(u, t, FF_12) + 6.f, (s.right ? r.right - rx0 : lx1 - r.left) - 16.f);
        const float ax = ox + s.ax * k, ay = oy + s.ay * k, by = floorf(oy + s.ly * k) + 18.5f;
        const float tx0 = s.right ? rx0 + 8.f : lx1 - 8.f - w, tx1 = tx0 + w;
        float wl = w;                                                          // the underline also carries the diagnosis
        if (on && co.diagnosis) wl = std::max(wl, fmui_text_width(u, co.diagnosis, FF_12) + 6.f);
        if (on && co.term)      wl = std::max(wl, fmui_text_width(u, co.term, FF_12) + 6.f);
        const float ex = s.right ? std::min(r.right - 8.f, tx0 + wl) : std::max(r.left + 8.f, tx1 - wl);
        const uint32_t lc = on ? co.rgb : u.c->text;
        D2D1_RECT_F hit = s.right ? fmui_rc(tx0 - 2.f, by - 19.f, r.right - 8.f, by) : fmui_rc(r.left + 8.f, by - 19.f, tx1 + 2.f, by);
        const bool hot = fmui_hot(u, hit);
        fmui_line(u, ax, ay, s.right ? tx0 - 4.f : tx1 + 4.f, by, lc, on ? 0.9f : 0.28f);
        fmui_line(u, s.right ? tx0 - 4.f : tx1 + 4.f, by, on ? ex : (s.right ? tx1 : tx0), by, lc, on ? 0.9f : 0.28f);
        D2D1_ELLIPSE e = D2D1::Ellipse(fmui_pt(ax, ay), on ? 3.f : 1.8f, on ? 3.f : 1.8f);
        D2D1_COLOR_F ec = fmui_rgb(lc, on ? 1.f : 0.5f);
        u.br->SetColor(&ec); u.rt->FillEllipse(&e, u.br);
        fmui_text(u, t, s.right ? fmui_rc(tx0, by - 19.f, tx1 + 2.f, by - 1.f) : fmui_rc(tx0 - 2.f, by - 19.f, tx1, by - 1.f), FF_12, (on || hot) ? u.c->value : u.c->text, s.right ? FA_L : FA_R, on || hot ? 1.f : 0.8f);
        g_tm2.rc_zone_pills[z] = hit;
        fmui_hit(u, hit, t);
        if (on) {
            D2D1_RECT_F d1 = s.right ? fmui_rc(tx0, by + 1.f, r.right - 6.f, by + 19.f) : fmui_rc(r.left + 6.f, by + 1.f, tx1, by + 19.f);
            D2D1_RECT_F d2 = fmui_rc(d1.left, d1.top + 16.f, d1.right, d1.bottom + 16.f);
            if (co.diagnosis && co.diagnosis[0]) fmui_text(u, co.diagnosis, d1, FF_12, co.rgb, s.right ? FA_L : FA_R, 1.f, FX_DATA);
            if (co.term && co.term[0])           fmui_text(u, co.term, d2, FF_12, u.c->text, s.right ? FA_L : FA_R, 0.85f, FX_DATA);
        }
    }
}

// -----------------------------------------------------------------------------
// 7. TRAINING AND MEDICAL CENTER SCREENS
// -----------------------------------------------------------------------------
static const char* tm2_intensity_word(uint8_t v, bool ru) {
    if (v == 0u) return ru ? "Нет" : "None";
    if (v < 8u)  return ru ? "Лёгкая" : "Light";
    if (v < 15u) return ru ? "Средняя" : "Medium";
    if (v < 20u) return ru ? "Высокая" : "High";
    return ru ? "Предельная" : "Intensive";
}

static void tm2_paint_training(FmUi& u, const D2D1_RECT_F& c) {
    const auto& s = g_tm2.snap;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.58f), rx = mid + 4.f;
    const int sidx = (g_tm2.sel_sched_idx >= 0 && g_tm2.sel_sched_idx < s.schedule_count) ? g_tm2.sel_sched_idx : 0;
    const bool is_dof_locked = (g_dof_cfg.career_mode == DOF_CAREER_DOF) || s.dof_locked;
    const bool is_offline_mock = (g_orig_ir_mc_tick == nullptr);
    const bool is_locked = is_offline_mock
        ? is_dof_locked
        : tm2_is_schedule_locked_pure(is_dof_locked, s.has_live_schedules, s.ownership_verified, s.schedules[sidx].writable_verified);
    const bool is_dirty = !is_locked && (g_tm2.session_dirty[sidx] || (is_offline_mock && g_tm2.whatif_active));
    const uint8_t* shown = (is_offline_mock && g_tm2.whatif_active) ? g_tm2.whatif_sliders : s.schedules[sidx].sliders;
    const int oslot = tm2_find_or_alloc_orig_slot_pure(g_tm2, s.schedules[sidx].schedule_id, sidx);
    const uint8_t* orig  = g_tm2.session_orig_valid[oslot] ? g_tm2.session_orig_sliders[oslot] : s.schedules[sidx].sliders;
    char v[96];

    // Schedules (supports up to TM2_MAX_SCHEDULES via clean 6-pill pages so custom schedules are NEVER hidden!)
    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Расписание" : "Schedule");
    const int pages = std::max(1, (s.schedule_count + TM2_SCHED_PAGE_SIZE - 1) / TM2_SCHED_PAGE_SIZE);
    if (g_tm2.sched_page < 0) g_tm2.sched_page = 0;
    if (g_tm2.sched_page >= pages) g_tm2.sched_page = pages - 1;
    if (pages > 1) {
        g_tm2.rc_sched_next = fmui_rc(mid - 24.f, c.top, mid, c.top + 19.f);
        g_tm2.rc_sched_prev = fmui_rc(mid - 82.f, c.top, mid - 58.f, c.top + 19.f);
        fmui_flat(u, g_tm2.rc_sched_prev, "<", false);
        snprintf(v, sizeof(v), "%d/%d", g_tm2.sched_page + 1, pages);
        fmui_text(u, v, fmui_rc(mid - 58.f, c.top + 1.f, mid - 24.f, c.top + 20.f), FF_12, u.c->text, FA_C, 0.78f);
        fmui_flat(u, g_tm2.rc_sched_next, ">", false);
    }
    const int p0 = g_tm2.sched_page * TM2_SCHED_PAGE_SIZE;
    const int p1 = std::min(s.schedule_count, p0 + TM2_SCHED_PAGE_SIZE);
    const int n  = std::max(0, p1 - p0);
    fmui_row_bg(u, c.left, mid, y, false, false, 25.f);
    if (n == 0) fmui_cell(u, c.left, mid, y, ru ? "Расписаний нет" : "No schedules", u.c->text, FA_L, FX_NONE, 0.45f, 25.f);
    for (int j = 0; j < n; ++j) {
        const int i = p0 + j;
        const float w = (mid - c.left - 4.f) / static_cast<float>(n);
        D2D1_RECT_F r = fmui_rc(c.left + 2.f + j * w, y + 1.f, c.left + (j + 1) * w, y + 24.f);
        const bool on = i == sidx, hot = fmui_hot(u, r);
        g_tm2.rc_sched_pills[i] = r;
        if (hot && !on && u.res->tile[FT_EMBO_M]) {
            fmui_tile(u, FT_EMBO_L, fmui_rc(r.left, r.top, r.left + 10.f, r.bottom)); fmui_tile(u, FT_EMBO_M, fmui_rc(r.left + 10.f, r.top, r.right - 12.f, r.bottom));
            fmui_tile(u, FT_EMBO_R, fmui_rc(r.right - 12.f, r.top, r.right, r.bottom));
        }
        char plbl[64];
        const char* base_nm = ru ? s.schedules[i].name_ru : s.schedules[i].name_en;
        if (s.schedules[i].assigned_players > 0) snprintf(plbl, sizeof(plbl), "%s (%d)", base_nm, s.schedules[i].assigned_players);
        else snprintf(plbl, sizeof(plbl), "%s", base_nm);
        fmui_text(u, plbl, fmui_rc(r.left + 2.f, r.top, r.right - 2.f, r.bottom), FF_12, (on || hot) ? u.c->value : u.c->menu, FA_C, 1.f, FX_DATA);
        fmui_hit(u, r, "schedule");
    }
    y += 25.f + FMUI_GAP;

    // Nine categories: slider, level, coaching stars, coaches' workload
    const float w = mid - c.left;
    const float cx[6] = { c.left, c.left + floorf(w * 0.20f), c.left + floorf(w * 0.52f), c.left + floorf(w * 0.67f), c.left + floorf(w * 0.82f), mid };
    const char* hd[5] = { ru ? "Занятия" : "Category", ru ? "Интенсивность" : "Intensity", "", ru ? "Тренеры" : "Coaching", ru ? "Нагрузка" : "Workload" };
    y = fmui_columns(u, cx, hd, "ll ll", 5, y);
    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
        fmui_row_bg(u, c.left, mid, y, false, false, 25.f);
        fmui_cell(u, cx[0], cx[1], y, tm2_cat_name(k, ru), u.c->text, FA_L, FX_NONE, is_locked ? 0.65f : 1.f, 25.f);
        const D2D1_RECT_F tr = fmui_rc(cx[1] + 2.f, y + 2.f, cx[2] - 6.f, y + 23.f);
        if (!is_locked) {
            g_tm2.rc_slider_tracks[k] = tr;
            fmui_slider(u, tr.left + 2.f, tr.right - 2.f, y + 12.f, shown[k] / static_cast<float>(TM2_SLIDER_MAX), fmui_hot(u, tr) || g_tm2.dragging_slider_cat == k);
            fmui_hit(u, tr, "slider");
        } else {
            fmui_slider(u, tr.left + 2.f, tr.right - 2.f, y + 12.f, shown[k] / static_cast<float>(TM2_SLIDER_MAX), false);
            fmui_fill(u, tr, 0x0B131Du, 0.44f);
        }
        fmui_cell(u, cx[2], cx[3], y, tm2_intensity_word(shown[k], ru), shown[k] >= 20u ? u.c->warn : u.c->value, FA_L, FX_NONE, is_locked ? 0.55f : 1.f, 25.f);
        if (s.cats[k].coach_count > 0u) fmui_stars(u, cx[3] + 4.f, y + 12.f, s.cats[k].best_half_stars);
        else fmui_cell(u, cx[3], cx[4], y, ru ? "Нет" : "None", u.c->alert, FA_L, FX_NONE, 1.f, 25.f);
        fmui_cell(u, cx[4], cx[5], y, tm2_workload_label(s.cats[k].workload_tier, ru), s.cats[k].workload_tier >= 2u ? u.c->warn : u.c->text, FA_L, FX_NONE, 1.f, 25.f);
        y += 25.f;
    }
    const int wl = tm2_compute_overall_workload_pct_pure(shown);
    const char* wt = wl >= 78 ? (ru ? "Предельная" : "Very heavy") : (wl >= 58 ? (ru ? "Тяжёлая" : "Heavy") : (wl >= 35 ? (ru ? "Средняя" : "Medium") : (ru ? "Лёгкая" : "Light")));
    y += FMUI_GAP;
    y = fmui_prop_bar(u, c.left, mid, y, ru ? "Общая нагрузка" : "Overall Workload", wt, wl / 100.f, wl >= 78 ? u.c->alert : (wl >= 58 ? u.c->warn : u.c->bar), 0.30f, 92.f);
    // Action row: Revert (when modified) + Open Native Training + restrained sync/lock note
    {
        fmui_row_bg(u, c.left, mid, y, false, false, 26.f);
        const char* b_nat = ru ? "Открыть тренировки" : "Open Native Training";
        const float bw_nat = fmui_button_width(u, b_nat) + 6.f;
        float bx = mid;
        g_tm2.rc_btn_native_training = fmui_rc(bx - bw_nat, y + 2.f, bx, y + 25.f);
        fmui_button(u, g_tm2.rc_btn_native_training, b_nat);
        bx -= bw_nat + 4.f;
        if (is_dirty) {
            const char* b_rev = ru ? "Вернуть" : "Revert";
            const float bw_rev = fmui_button_width(u, b_rev) + 6.f;
            g_tm2.rc_btn_reset_live = fmui_rc(bx - bw_rev, y + 2.f, bx, y + 25.f);
            fmui_button(u, g_tm2.rc_btn_reset_live, b_rev);
            bx -= bw_rev + 4.f;
        }
        const char* note = is_dof_locked
            ? (ru ? "Тренировки ведёт главный тренер." : "Training is managed by the head coach.")
            : (is_locked
                ? (ru ? "Расписание только для просмотра." : "Schedule cannot be edited here.")
                : (is_dirty
                    ? (ru ? "Изменения применены к расписанию." : "Changes applied to the schedule.")
                    : (ru ? "Перетащите ползунок для изменения." : "Drag a slider to adjust intensity.")));
        fmui_cell(u, c.left, bx - 4.f, y, note, is_dirty ? u.c->good : u.c->text, FA_L, FX_NONE, is_dirty ? 0.95f : 0.72f, 26.f);
        y += 26.f;
    }
    y = fmui_prop(u, c.left, mid, y + FMUI_GAP, ru ? "Тренировочная база" : "Training Facilities", campus2_facility_desc(s.training_lv, ru));
    snprintf(v, sizeof(v), "%d", s.coach_count);
    y = fmui_prop(u, c.left, mid, y, ru ? "Тренеров в клубе" : "Coaches", v);
    fmui_fill_rows(u, c.left, mid, y, bot);

    // Balance, squad, coaches
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Баланс расписания" : "Schedule Balance");
    const float bh = std::max(176.f, floorf((bot - c.top) * 0.43f));
    tm2_draw_balance(u, fmui_rc(rx, y, c.right, y + bh), orig, shown, is_dirty);
    y = fmui_heading(u, rx, c.right, y + bh + FMUI_GAP, ru ? "Команда" : "Squad");
    snprintf(v, sizeof(v), "%.0f%%", s.avg_cond_pct);
    y = fmui_prop_bar(u, rx, c.right, y, ru ? "Физическое состояние" : "Condition", v, s.avg_cond_pct / 100.f, s.avg_cond_pct < 80.f ? u.c->warn : u.c->bar, 0.42f, 48.f);
    snprintf(v, sizeof(v), "%.0f%%", s.avg_fit_pct);
    y = fmui_prop_bar(u, rx, c.right, y, ru ? "Игровая практика" : "Match Fitness", v, s.avg_fit_pct / 100.f, s.avg_fit_pct < 65.f ? u.c->warn : u.c->bar, 0.42f, 48.f);
    const bool tired = tm2_is_overtraining_warning_pure(wl, s.squad_fatigue_band, s.avg_cond_pct);
    y = fmui_prop(u, rx, c.right, y, ru ? "Усталость" : "Fatigue", tired ? (ru ? "Команде нужен отдых" : "The squad needs a rest") : tm2_fatigue_label(s.squad_fatigue_band, ru), tired ? u.c->alert : (s.squad_fatigue_band >= 2u ? u.c->warn : u.c->value));
    snprintf(v, sizeof(v), "%d", s.high_risk_count);
    y = fmui_prop(u, rx, c.right, y, ru ? "Под угрозой травмы" : "Players at Risk of Injury", v, s.high_risk_count ? u.c->warn : u.c->value);

    const float cw = c.right - rx;
    const float kx[4] = { rx, rx + floorf(cw * 0.46f), rx + floorf(cw * 0.76f), c.right };
    const char* kh[3] = { ru ? "Тренер" : "Coach", ru ? "Лучше всего" : "Best At", ru ? "Уровень" : "Rating" };
    y = fmui_columns(u, kx, kh, "lll", 3, y + FMUI_GAP);
    if (s.coach_count == 0) { fmui_none(u, rx, c.right, y, ru ? "Тренеров нет" : "No coaches"); y += FMUI_ROW; }
    for (int i = 0; i < s.coach_count && y + FMUI_ROW <= bot + 0.5f; ++i) {
        const auto& q = s.coaches[i];
        fmui_row_bg(u, rx, c.right, y);
        fmui_cell(u, kx[0], kx[1], y, q.name, u.c->text, FA_L, FX_DATA);
        fmui_cell(u, kx[1], kx[2], y, tm2_cat_name(q.best_cat, ru), u.c->text);
        fmui_stars(u, kx[2] + 4.f, y + 9.f, q.best_half_stars);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static void tm2_paint_medical(FmUi& u, const D2D1_RECT_F& c) {
    const auto& s = g_tm2.snap;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.48f), rx = mid + 4.f, w = mid - c.left;
    const bool risk = g_tm2.med_list_mode == 1u;
    char v[128];

    // Which list
    float y = c.top;
    const char* modes[2] = { ru ? "Травмированные" : "Injured Players", ru ? "Риск травм" : "Injury Risk" };
    fmui_row_bg(u, c.left, mid, y, false, false, 25.f);
    float mx = c.left + 6.f;
    for (int m = 0; m < 2; ++m) {
        snprintf(v, sizeof(v), "%s (%d)", modes[m], m ? s.high_risk_count : s.club_inj_count);
        const float mw = 20.f + fmui_text_width(u, v, FF_13) + 6.f;
        g_tm2.rc_med_mode_tabs[m] = fmui_rc(mx, y, mx + mw, y + 24.f);
        fmui_choice(u, g_tm2.rc_med_mode_tabs[m], v, risk == (m == 1), true, FF_13);
        mx += mw + 18.f;
    }
    y += 25.f + FMUI_GAP;

    // The list itself; with nobody injured at the club it shows injuries elsewhere
    int zone = TM2_Z_TORSO;
    bool marked = false;
    int32_t uid = 0;
    Tm2Callout co = { "", "", u.c->info, false };
    static char s_diag[96], s_term[96];
    s_diag[0] = s_term[0] = '\0';
    auto sev_rgb = [&](Tm2Severity q) { return q == TM2_SEV_SEVERE ? u.c->alert : (q == TM2_SEV_MEDIUM ? u.c->warn : u.c->info); };
    const Tm2InjuredPlayer* ip = nullptr;
    const Tm2RiskPlayer* rp = nullptr;
    if (!risk) {
        const bool world = s.club_inj_count == 0;
        const Tm2InjuredPlayer* arr = world ? s.world_inj : s.club_inj;
        const int cnt = world ? s.world_inj_count : s.club_inj_count;
        if (world) {
            fmui_row_bg(u, c.left, mid, y);
            fmui_cell(u, c.left, mid, y, ru ? "В команде травмированных нет." : "There are no injured players at the club.", u.c->text);
            y += FMUI_ROW + FMUI_GAP;
        }
        const float cx[5] = { c.left, c.left + floorf(w * 0.32f), c.left + floorf(w * (world ? 0.56f : 0.42f)), c.left + floorf(w * 0.80f), mid };
        const char* hd[4] = { world ? (ru ? "Травмы в других клубах" : "Injuries Elsewhere") : (ru ? "Игрок" : "Player"), world ? (ru ? "Клуб" : "Club") : (ru ? "Поз." : "Pos"), ru ? "Травма" : "Injury", ru ? "Вернётся" : "Returns" };
        y = fmui_columns(u, cx, hd, "lllr", 4, y);
        if (g_tm2.sel_inj_idx < 0 || g_tm2.sel_inj_idx >= cnt) g_tm2.sel_inj_idx = 0;
        if (cnt == 0) { fmui_none(u, c.left, mid, y, ru ? "Нет" : "None"); y += FMUI_ROW; }
        for (int i = 0; i < cnt && i < 8; ++i) {
            const auto& q = arr[i];
            D2D1_RECT_F r = fmui_rc(c.left, y, mid, y + 20.f);
            const bool sel = i == g_tm2.sel_inj_idx;
            g_tm2.rc_med_rows[i] = r;
            fmui_row_bg(u, c.left, mid, y, sel, fmui_hot(u, r));
            fmui_cell(u, cx[0], cx[1], y, q.player_name, sel ? u.c->value : u.c->text, FA_L, FX_DATA);
            fmui_cell(u, cx[1], cx[2], y, world ? q.club_name : fmui_pos(q.pos_tag, ru), u.c->text, FA_L, FX_DATA);
            fmui_cell(u, cx[2], cx[3], y, q.diagnosis, sev_rgb(q.severity), FA_L, FX_DATA);
            snprintf(v, sizeof(v), "%02u.%02u.%d", static_cast<unsigned>(q.ret_day), static_cast<unsigned>(q.ret_month), static_cast<int>(q.ret_year));
            fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R);
            fmui_hit(u, r, q.player_name);
            y += FMUI_ROW;
        }
        if (cnt > 0) {
            ip = &arr[g_tm2.sel_inj_idx];
            zone = ip->body_zone; marked = ip->severity != TM2_SEV_HEALTHY; uid = ip->person_uid;
            snprintf(s_diag, sizeof(s_diag), "%s", ip->diagnosis);
            snprintf(s_term, sizeof(s_term), ru ? "Вернётся %02u.%02u.%d" : "Back %02u.%02u.%d", static_cast<unsigned>(ip->ret_day), static_cast<unsigned>(ip->ret_month), static_cast<int>(ip->ret_year));
            co = { s_diag, s_term, sev_rgb(ip->severity), ip->is_systemic };
        }
    } else {
        const int cnt = s.risk_count;
        const float cx[6] = { c.left, c.left + floorf(w * 0.40f), c.left + floorf(w * 0.50f), c.left + floorf(w * 0.64f), c.left + floorf(w * 0.78f), mid };
        const char* hd[5] = { ru ? "Игрок" : "Player", ru ? "Поз." : "Pos", ru ? "Сост." : "Cond", ru ? "Практ." : "Fit", ru ? "Риск" : "Risk" };
        y = fmui_columns(u, cx, hd, "llrrr", 5, y);
        if (g_tm2.sel_risk_idx < 0 || g_tm2.sel_risk_idx >= cnt) g_tm2.sel_risk_idx = 0;
        if (cnt == 0) { fmui_none(u, c.left, mid, y, ru ? "Нет" : "None"); y += FMUI_ROW; }
        auto risk_rgb = [&](Tm2RiskLevel q) { return q == TM2_RISK_CRITICAL ? u.c->alert : (q == TM2_RISK_ELEVATED ? u.c->warn : (q == TM2_RISK_MODERATE ? u.c->info : u.c->text)); };
        for (int i = 0; i < cnt && i < 8; ++i) {
            const auto& q = s.risk_list[i];
            D2D1_RECT_F r = fmui_rc(c.left, y, mid, y + 20.f);
            const bool sel = i == g_tm2.sel_risk_idx;
            g_tm2.rc_med_rows[i] = r;
            fmui_row_bg(u, c.left, mid, y, sel, fmui_hot(u, r));
            fmui_cell(u, cx[0], cx[1], y, q.player_name, sel ? u.c->value : u.c->text, FA_L, FX_DATA);
            fmui_cell(u, cx[1], cx[2], y, fmui_pos(q.pos_tag, ru), u.c->text, FA_L, FX_DATA);
            snprintf(v, sizeof(v), "%.0f%%", q.cond_pct); fmui_cell(u, cx[2], cx[3], y, v, u.c->text, FA_R);
            snprintf(v, sizeof(v), "%.0f%%", q.fit_pct);  fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R);
            fmui_cell(u, cx[4], cx[5], y, tm2_risk_label(q.risk_level, ru), risk_rgb(q.risk_level), FA_R);
            fmui_hit(u, r, q.player_name);
            y += FMUI_ROW;
        }
        if (cnt > 0) {
            rp = &s.risk_list[g_tm2.sel_risk_idx];
            zone = rp->likely_zone; marked = rp->risk_level != TM2_RISK_LOW; uid = rp->person_uid;
            snprintf(s_diag, sizeof(s_diag), ru ? "Риск: %s" : "%s risk", tm2_risk_label(rp->risk_level, ru));
            snprintf(s_term, sizeof(s_term), ru ? "Усталость: %s" : "%s", tm2_fatigue_label(rp->fatigue_band, ru));
            co = { s_diag, s_term, risk_rgb(rp->risk_level), false };
        }
    }

    // Selected player
    if (ip || rp) {
        y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ip ? ip->player_name : rp->player_name);
        if (ip) {
            y = fmui_prop(u, c.left, mid, y, ru ? "Клуб" : "Club", ip->club_name);
            y = fmui_prop(u, c.left, mid, y, ru ? "Травма" : "Injury", ip->diagnosis, sev_rgb(ip->severity));
            if (ip->days_left_min < ip->days_left_max) snprintf(v, sizeof(v), ru ? "%d-%d дн." : "%d-%d days", static_cast<int>(ip->days_left_min), static_cast<int>(ip->days_left_max));
            else snprintf(v, sizeof(v), ru ? "%d дн." : "%d days", static_cast<int>(ip->days_left_max));
            y = fmui_prop(u, c.left, mid, y, ru ? "Пропустит ещё" : "Out For", v);
        } else {
            y = fmui_prop(u, c.left, mid, y, ru ? "Мнение врачей" : "Physio's Opinion", ru ? rp->reason_ru : rp->reason_en);
            y = fmui_prop(u, c.left, mid, y, ru ? "Усталость" : "Fatigue", tm2_fatigue_label(rp->fatigue_band, ru), rp->fatigue_band >= 2u ? u.c->warn : u.c->value);
        }
        const float cond = ip ? ip->cond_pct : rp->cond_pct, fit = ip ? ip->fit_pct : rp->fit_pct;
        snprintf(v, sizeof(v), "%.0f%%", cond);
        y = fmui_prop_bar(u, c.left, mid, y, ru ? "Физическое состояние" : "Condition", v, cond / 100.f, cond < 80.f ? u.c->warn : u.c->bar, 0.42f, 48.f);
        snprintf(v, sizeof(v), "%.0f%%", fit);
        y = fmui_prop_bar(u, c.left, mid, y, ru ? "Игровая практика" : "Match Fitness", v, fit / 100.f, fit < 65.f ? u.c->warn : u.c->bar, 0.42f, 48.f);
        if (uid > 0) {
            const char* b = ru ? "Открыть профиль" : "Open Profile";
            const float bw = fmui_button_width(u, b) + 16.f;
            g_tm2.rc_btn_open_profile = fmui_rc(mid - bw, y + 4.f, mid, y + 27.f);
            fmui_button(u, g_tm2.rc_btn_open_profile, b);
            y += 29.f;
        }
    }

    // Medical team
    if (y + FMUI_GAP + 20.f + 3 * FMUI_ROW <= bot + 0.5f) {
        y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ru ? "Медицинский штаб" : "Medical Team");
        snprintf(v, sizeof(v), "%u", static_cast<unsigned>(s.physio_count));
        y = fmui_prop(u, c.left, mid, y, ru ? "Физиотерапевтов" : "Physios", v);
        y = fmui_prop(u, c.left, mid, y, ru ? "Квалификация" : "Quality", tm2_physio_quality_label(s.best_physio_skill, ru));
        snprintf(v, sizeof(v), ru ? "Уровень %u из 5" : "Level %u of 5", static_cast<unsigned>(s.medical_lv));
        y = fmui_prop(u, c.left, mid, y, ru ? "Медицинский центр" : "Medical Center", v);
    }
    fmui_fill_rows(u, c.left, mid, y, bot);

    // A click on an area shows it instead of the player's own one, with the number of players it concerns
    if (g_tm2.manual_zone_filter >= 0 && g_tm2.manual_zone_filter < TM2_ZONE_COUNT && !(marked && g_tm2.manual_zone_filter == zone)) {
        zone = g_tm2.manual_zone_filter;
        int hits = 0;
        if (risk) { for (int i = 0; i < s.risk_count; ++i) hits += (s.risk_list[i].likely_zone == zone && s.risk_list[i].risk_level >= TM2_RISK_ELEVATED) ? 1 : 0; }
        else      { for (int i = 0; i < s.club_inj_count; ++i) hits += (s.club_inj[i].body_zone == zone) ? 1 : 0; }
        snprintf(s_diag, sizeof(s_diag), risk ? (ru ? "Игроков под угрозой: %d" : "Players at risk: %d") : (ru ? "Травмированных: %d" : "Injured players: %d"), hits);
        co = { s_diag, "", hits ? u.c->warn : u.c->info, false };
        marked = true;
    }
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Медицинская карта" : "Medical Report");
    tm2_draw_figure(u, fmui_rc(rx, y, c.right, bot), zone, marked, co, s.club_primary_rgb);
}

static inline void tm2_paint_docked_screen(
    ID2D1RenderTarget* rt, ID2D1Factory* /*fac*/, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const D2D1_RECT_F none = fmui_rc(0.f, 0.f, 0.f, 0.f);
    for (auto& r : g_tm2.rc_sched_pills) r = none;
    for (auto& r : g_tm2.rc_slider_tracks) r = none;
    for (auto& r : g_tm2.rc_med_mode_tabs) r = none;
    for (auto& r : g_tm2.rc_med_rows) r = none;
    for (auto& r : g_tm2.rc_zone_pills) r = none;
    g_tm2.rc_sched_prev = g_tm2.rc_sched_next = none;
    g_tm2.rc_btn_reset_live = g_tm2.rc_btn_native_training = g_tm2.rc_btn_open_profile = none;

    const char* names[2] = { ru ? "Тренировки" : "Training", ru ? "Медицинский центр" : "Medical Center" };
    const uint8_t tab = g_tm2.sub_tab ? 1u : 0u;
    D2D1_RECT_F c = fmui_screen(u, names[tab]);
    fmui_back(u, &g_tm2.rc_close);
    fmui_tabs(u, names, 2, tab, g_tm2.rc_sub_tabs);
    if (tab == 0u) tm2_paint_training(u, c);
    else           tm2_paint_medical(u, c);
    fmui_status(u, ru ? g_tm2.status_ru : g_tm2.status_en);
    fmui_end(u);
}
