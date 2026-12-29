// =============================================================================
// Module 48: Merch Studio 2.0 (6 Categories + Honest % Economy) & Commercial
//            Sponsors Block (Native SPONSOR*[] + Slot Negotiations) (v0.5.5)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly opt-in via [MerchStudio] Enabled=1 (or Owner
// mode access) and save-locked in <save>.fm.ecosystem.json ("locked": true).
//
// Binary-Verified Native Anchors (FM 2006 v6.0.2f72973):
//   - ACTUAL_CLUB_FINANCE: vt == 0x010EFE14 (stub 0x010EF344 ALWAYS blocked!)
//       +0x04 balance_gbp, FINANCE_RECORD[ThisMonth +0xB4 / ThisSeason +0x17C]:
//       +0x04 OtherExpenses, +0x54 Merchandising, +0x5C Sponsorship
//   - CLUB:        +0x14 DB UID, +0xF0 avg_attendance, +0x130 embedded Rivals StepArray (u8 count)
//   - TEAM[0]:     +0x6C int16 club_rep, +0xF0 CLUB_MANAGER_CONFIDENCE (vt 0x010A7404, +0x3C fan_10k)
//   - STADIUM:     +0x48 CLUB* owner_club (Naming Rights STRICTLY locked if != current_club!)
//   - FINANCE_MGR: 0x0132A1F8 + 0x1C StepArray* of SPONSOR* (+0x00 club*, +0x04 type, +0x08 annual_gbp, +0x12 exp_yr)
//
// Anti-Arcade Guarantees:
//   - 6 realistic merch categories: Kits, Scarves, Pins, Backpacks/Bags, Casual, Limited Drop.
//   - Each successful line yields +2%..+12% club merch revenue boost; HARD CAP <= +25% total!
//   - Overproduction or Premium gouging at modest clubs causes unsold stock, real loss on CF+0x04,
//     and a real penalty to native Fan Confidence ([team+0xF0]+0x3C).
//   - Stadium Naming Rights LOCKED when stadium is rented (STADIUM+0x48 != current_club).
//   - Zero raw hex and zero internal filenames (.json/.dat/.ini) in UI!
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

static constexpr int   MERCH2_CAT_COUNT          = 6;
static constexpr int   MERCH2_MAX_ACTIVE_LINES   = 4;
static constexpr int   MERCH2_MAX_CLUBS          = 6;
static constexpr int   MERCH2_MAX_LEDGER         = 6;
static constexpr float MERCH2_HARD_CAP_BOOST_PCT = EcoBalCfg::MERCH_HARD_CAP_BOOST_PCT; // Calibrated <= 18.0% anti-inflation cap!
static constexpr int   SPON2_SLOT_COUNT          = 4;
static constexpr int   SPON2_OFFER_COUNT         = 3;

enum Merch2Category : uint8_t {
    M2_CAT_KIT     = 0, // Match Kits (Home / Away / Third / Anniversary Retro)
    M2_CAT_SCARF   = 1, // Scarves & Terrace Gear (Scarves, Beanies, Flags)
    M2_CAT_PINS    = 2, // Enamel Pins & Collector Badges
    M2_CAT_BAGS    = 3, // Backpacks, Gym Bags & Accessories
    M2_CAT_CASUAL  = 4, // Casual Apparel (Hoodies, Polos, Jackets)
    M2_CAT_LIMITED = 5, // Limited Drop (Derby vs Rivals / European Night / Anniversary)
};

enum Spon2Slot : uint8_t {
    SP2_SLOT_MAIN_KIT   = 0,
    SP2_SLOT_TECH_KIT   = 1,
    SP2_SLOT_REGIONAL   = 2,
    SP2_SLOT_NAMING     = 3, // STRICTLY requires STADIUM+0x48 == current_club!
};

enum Spon2Strategy : uint8_t {
    SP2_STRAT_FIXED  = 0, // Stable 3-4 yr fixed cash
    SP2_STRAT_KPI    = 1, // Lower base + big Europe/Title/Survival bonus
    SP2_STRAT_BRIDGE = 2, // 1-season flexible bridge before promotion
};

// -----------------------------------------------------------------------------
// 1. PERSISTENT DATA STRUCTURES (KEYED STRICTLY BY CLUB+0x14 DB UID!)
// -----------------------------------------------------------------------------
struct Merch2ActiveLine {
    bool    active;
    uint8_t category;        // Merch2Category 0..5
    uint8_t run_tier;        // 0=Small, 1=Medium, 2=Large
    uint8_t price_tier;      // 0=Accessible, 1=Market, 2=Premium
    char    title[64];
    int32_t units_ordered;
    int32_t units_sold;
    int32_t sell_through_pct;
    int32_t prod_cost_gbp;
    int32_t net_profit_gbp;  // Can be negative while recouping cost or on overstock!
    float   boost_pct;       // 0.0 .. 10.0% (cumulative across lines <= 18.0%!)
    int16_t season_year;
    // Gradual retail sales state (v0.5.9.1+; defaults to settled legacy mode if absent in older sidecars)
    int32_t unit_cost_gbp;
    int32_t unit_price_gbp;
    int32_t gross_earned_gbp;
    int32_t start_abs_day;
    int32_t end_abs_day;
    int32_t last_tick_abs_day;
    float   target_boost_pct;
    bool    gradual;
    bool    settled;
};

struct Spon2SignedDeal {
    bool    active;
    uint8_t slot;            // Spon2Slot 0..3
    uint8_t strategy;        // Spon2Strategy 0..2
    char    partner_name[56];
    int32_t annual_fixed_gbp;
    int32_t kpi_bonus_gbp;
    int16_t start_year;
    int16_t end_year;
    int16_t last_paid_year;
    bool    signed_by_board; // True when auto-signed by the board in Manager mode
};

struct Merch2LedgerEntry {
    int32_t abs_day;
    int32_t delta_gbp;       // Negative = debit (production), Positive = credit (sales / clearance / sponsor)
    uint8_t kind;            // 0=Production, 1=Merch Sales, 2=Clearance, 3=Sponsor
    char    label[48];
};

struct Merch2ClubRecord {
    int32_t           club_uid; // STRICT CLUB+0x14 DB UID!
    int               line_count;
    Merch2ActiveLine  lines[MERCH2_MAX_ACTIVE_LINES];
    Spon2SignedDeal   deals[SPON2_SLOT_COUNT];
    int64_t           lifetime_merch_net_gbp;
    int64_t           lifetime_spon_net_gbp;
    int16_t           season_merch_year;       // Tracks current season for strict <= 18% annual net cap!
    int32_t           season_merch_net_gbp;    // Cumulative positive merch net posted this season
    int32_t           archived_batches;        // Compacted >5y merch batches count (60+ yr sidecar guard)
    int32_t           archived_seasons;        // Compacted >5y seasons count
    int32_t           last_board_spon_abs_day; // Last GAME_DATE abs_day board evaluated vacant slots in Manager mode
    int               ledger_count;
    Merch2LedgerEntry ledger[MERCH2_MAX_LEDGER];
};

struct Merch2Store {
    int              club_count;
    Merch2ClubRecord clubs[MERCH2_MAX_CLUBS];
};

// Live snapshot read from native engine structs (NEVER serialized)
struct Merch2LiveCtx {
    bool     valid;
    bool     finance_valid;    // STRICT *(u32*)cf == 0x010EFE14!
    int32_t  club_uid;
    char     club_name[64];
    int16_t  club_rep;         // TEAM[0]+0x6C
    int32_t  div_rep;          // Live senior division COMP+0x70 (1..20, 0 if unknown)
    uint8_t  pro_status;       // CLUB+0xEA (1=Pro, 2=Semi-Pro, 3=Amateur, 0 if unknown)
    uint8_t  native_sponsor_mask; // Bitmask of Spon2Slot already covered by native FM 2006 FINANCE_MGR sponsors
    int32_t  att_avg;          // CLUB+0xF0
    int32_t  balance_gbp;      // CF+0x04
    int32_t  native_merch_yr_gbp; // FINANCE_RECORD +0x54 (LastSeason or ThisSeason)
    int32_t  top_star_uid;        // Strongest first-team player DB UID (for clickable profile)
    char     top_star_name[64];   // Strongest first-team player name (NEVER raw CA/PA!)
    int16_t  top_star_ca;         // Best squad CA (internal star computation only)
    bool     has_rival;
    int32_t  rival_club_uid;
    uint8_t  rival_rating;
    bool     rival_from_fallback;
    char     rival_name[56];      // Real fierce rival from CLUB+0x70 TEAM_CONTAINER::relationships!
    bool     has_nickname;
    char     club_nickname[64];   // Real club nickname from CLUB+0xBC / +0xCC (omitted when empty)
    bool     stadium_owned;       // STRICT STADIUM+0x48 == current_club!
    char     stadium_name[64];
    int16_t  cur_year;
    int32_t  cur_abs_day;         // Current GAME_DATE abs_day
    int      fan_conf_100;
    uint32_t prim_rgb;
    uint32_t sec_rgb;
    uint32_t acc_rgb;
};

struct Merch2BatchPreview {
    uint8_t category;
    uint8_t run_tier;
    uint8_t price_tier;
    int32_t units_ordered;
    int32_t unit_cost_gbp;
    int32_t unit_price_gbp;
    int32_t prod_cost_gbp;
    int32_t est_demand_units;
    int32_t est_units_sold;
    int32_t est_unsold;
    int32_t est_sell_through_pct; // 0..100
    int32_t est_gross_rev_gbp;
    int32_t est_net_profit_gbp;
    float   est_raw_boost_pct;    // +2%..+12% before global cap
    float   est_eff_boost_pct;    // Clamped to remaining headroom under +25% HARD CAP!
    int     est_fan_delta;        // Negative on gouging/overstock!
    uint8_t risk_level;           // 0=Low, 1=Moderate, 2=High, 3=Overstock Loss Risk
};

struct Spon2Offer {
    uint8_t slot;
    uint8_t strategy;
    char    partner_name[56];
    int32_t annual_fixed_gbp;
    int32_t kpi_bonus_gbp;
    int     years;
    int     fan_delta;            // -10 for Stadium Naming Rights, 0 otherwise!
    char    kpi_desc_ru[72];
    char    kpi_desc_en[72];
};

struct Merch2Runtime {
    Merch2Store   store;
    Merch2LiveCtx ctx;

    uint8_t       sub_tab;        // 0=Merch Studio (6 Categories), 1=Sponsors & Commercial
    uint8_t       sel_cat;        // 0..5
    uint8_t       sel_run;        // 0=Small, 1=Medium, 2=Large
    uint8_t       sel_price;      // 0=Accessible, 1=Market, 2=Premium
    uint8_t       sel_preset_idx; // Cycles realistic item titles within category
    uint8_t       sel_spon_slot;  // 0..3

    Spon2Offer    offers[SPON2_OFFER_COUNT];
    int32_t       offers_club_uid;
    uint8_t       offers_slot;

    // Optional PNG item preview cache (zero GDI/USER leaks!)
    Pl2PortraitSlot cat_png[MERCH2_CAT_COUNT];

    char          status_ru[180];
    char          status_en[180];

    // Hitboxes
    D2D1_RECT_F   rc_close;
    D2D1_RECT_F   rc_sub_tabs[2];
    D2D1_RECT_F   rc_cat_btn[MERCH2_CAT_COUNT];
    D2D1_RECT_F   rc_run_btn[3];
    D2D1_RECT_F   rc_price_btn[3];
    D2D1_RECT_F   rc_preset_btn;
    D2D1_RECT_F   rc_launch_btn;
    D2D1_RECT_F   rc_star_player;
    D2D1_RECT_F   rc_retire_line[MERCH2_MAX_ACTIVE_LINES];
    D2D1_RECT_F   rc_spon_slot[SPON2_SLOT_COUNT];
    D2D1_RECT_F   rc_spon_sign[SPON2_OFFER_COUNT];
    D2D1_RECT_F   rc_spon_regen;
};

static Merch2Runtime g_m2 = {};

// -----------------------------------------------------------------------------
// 2. LABELS & PRESET ITEM CATALOG (6 REALISTIC CATEGORIES)
// -----------------------------------------------------------------------------
static inline const char* m2_cat_name(uint8_t c, bool ru) {
    if (ru) {
        switch (c) {
            case M2_CAT_KIT:     return "Игровая форма";
            case M2_CAT_SCARF:   return "Шарфы и шапки";
            case M2_CAT_PINS:    return "Значки";
            case M2_CAT_BAGS:    return "Сумки";
            case M2_CAT_CASUAL:  return "Повседневная одежда";
            case M2_CAT_LIMITED: return "Особая серия";
            default:             return "Атрибутика";
        }
    }
    switch (c) {
        case M2_CAT_KIT:     return "Match Kits";
        case M2_CAT_SCARF:   return "Scarves & Hats";
        case M2_CAT_PINS:    return "Badges";
        case M2_CAT_BAGS:    return "Bags";
        case M2_CAT_CASUAL:  return "Casual Wear";
        case M2_CAT_LIMITED: return "Special Edition";
        default:             return "Merchandise";
    }
}

static inline const char* m2_cat_png_key(uint8_t c) {
    static const char* kKeys[MERCH2_CAT_COUNT] = { "kit", "scarf", "pins", "backpack", "casual", "limited" };
    return kKeys[c % MERCH2_CAT_COUNT];
}

static inline void m2_format_preset_title(uint8_t cat, uint8_t preset_idx, const Merch2LiveCtx& ctx, bool ru, char* out, size_t cap) {
    uint8_t idx = preset_idx % 3u;
    if (cat == M2_CAT_KIT) {
        const char* r[3] = { "Домашняя футболка", "Гостевая футболка", "Ретро-футболка" };
        const char* e[3] = { "Home Shirt", "Away Shirt", "Retro Shirt" };
        snprintf(out, cap, "%s", ru ? r[idx] : e[idx]);
    } else if (cat == M2_CAT_SCARF) {
        const char* r[3] = { "Клубный шарф", "Вязаная шапка", "Клубный флаг" };
        const char* e[3] = { "Club Scarf", "Woolly Hat", "Club Flag" };
        snprintf(out, cap, "%s", ru ? r[idx] : e[idx]);
    } else if (cat == M2_CAT_PINS) {
        const char* r[3] = { "Клубный значок", "Набор значков", "Значок к дерби" };
        const char* e[3] = { "Club Badge", "Badge Set", "Derby Badge" };
        snprintf(out, cap, "%s", ru ? r[idx] : e[idx]);
    } else if (cat == M2_CAT_BAGS) {
        const char* r[3] = { "Клубный рюкзак", "Спортивная сумка", "Клубная кружка" };
        const char* e[3] = { "Club Backpack", "Sports Bag", "Club Mug" };
        snprintf(out, cap, "%s", ru ? r[idx] : e[idx]);
    } else if (cat == M2_CAT_CASUAL) {
        const char* r[3] = { "Клубная толстовка", "Поло с гербом", "Клубная куртка" };
        const char* e[3] = { "Club Hoodie", "Polo Shirt", "Club Jacket" };
        snprintf(out, cap, "%s", ru ? r[idx] : e[idx]);
    } else {
        if (ctx.has_rival && ctx.rival_name[0] && idx == 0u) {
            snprintf(out, cap, ru ? "Серия к дерби с «%s»" : "Derby Edition v %s", ctx.rival_name);
        } else if (idx == 1u) {
            snprintf(out, cap, "%s", ru ? "Серия к еврокубкам" : "European Edition");
        } else if (ctx.has_nickname && ctx.club_nickname[0]) {
            snprintf(out, cap, ru ? "Серия «%s»" : "%s Edition", ctx.club_nickname);
        } else {
            snprintf(out, cap, "%s", ru ? "Юбилейная серия" : "Anniversary Edition");
        }
    }
}

// -----------------------------------------------------------------------------
// 2b. PURE NATIVE CLUB RIVALS (CLUB+0x70), NICKNAME (CLUB+0xBC/+0xCC) &
//     STAR PLAYER NAME FORMATTING (STRICT VirtualQuery + VTABLE 0x010EFFCC!)
// -----------------------------------------------------------------------------
static constexpr uintptr_t VA_M2_FM_STR_ASSIGN_W = 0x00C52120u; // FM_STRING::assign(const wchar_t*) -> 0x00C51F20!

// UTF-8 aware name abbreviation: "Michal Trávník" -> "M. Trávník" (for narrow viewports)
static inline void m2_abbreviate_player_name_pure(const char* full_name, char* out, size_t cap) {
    if (!out || cap == 0u) return;
    out[0] = '\0';
    if (!full_name || !full_name[0]) return;
    const char* s = full_name;
    while (*s == ' ') ++s;
    const char* sp = strrchr(s, ' ');
    if (!sp || sp == s || !sp[1]) {
        snprintf(out, cap, "%s", s);
        return;
    }
    // Extract first UTF-8 codepoint (1..4 bytes)
    uint8_t b0 = static_cast<uint8_t>(*s);
    size_t cp_len = 1u;
    if ((b0 & 0xE0u) == 0xC0u && s[1]) cp_len = 2u;
    else if ((b0 & 0xF0u) == 0xE0u && s[1] && s[2]) cp_len = 3u;
    else if ((b0 & 0xF8u) == 0xF0u && s[1] && s[2] && s[3]) cp_len = 4u;
    char init[8] = {};
    memcpy(init, s, cp_len);
    init[cp_len] = '\0';
    snprintf(out, cap, "%s. %s", init, sp + 1);
}

// Binary-verified native Fierce Rivals reader:
//   CLUB + 0x70 = TEAM_CONTAINER::relationships embedded TINY_ARRAY:
//     +0x74: const uint8_t* data (array of 8-byte RELATIONSHIP structs inline!)
//     +0x78: int8_t count
//   RELATIONSHIP (8B): +0x00 CLUB* target (vt 0x010EFFCC), +0x04 kind (1=Club), +0x05 rtype (5=Rival), +0x06 rating (1..100)
static inline bool m2_read_club_primary_rival_pure(
    const uint8_t* club, int32_t* out_uid, char* out_name, size_t name_cap, uint8_t* out_rating) {
    if (out_uid) *out_uid = 0;
    if (out_name && name_cap > 0u) out_name[0] = '\0';
    if (out_rating) *out_rating = 0u;
    if (!dof_is_readable_mem(club, 0x1B8u)) return false;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_O2_VT_CLUB) return false;

    int8_t cnt = *reinterpret_cast<const int8_t*>(club + 0x78u);
    const uint8_t* data = *reinterpret_cast<const uint8_t* const*>(club + 0x74u);
    if (cnt <= 0 || cnt > 64 || !dof_is_readable_mem(data, static_cast<size_t>(cnt) * 8u)) return false;

    const uint8_t* best_rv = nullptr;
    int32_t best_uid = 0;
    uint8_t best_rt  = 0u;
    for (int8_t i = 0; i < cnt; ++i) {
        const uint8_t* ent = data + static_cast<size_t>(i) * 8u;
        if (ent[4] != 1u || ent[5] != 5u) continue; // kind==1 (Club), rtype==5 (Rival Club)
        const uint8_t* rv = *reinterpret_cast<const uint8_t* const*>(ent);
        if (!rv || rv == club) continue;
        if (!dof_is_readable_mem(rv, 0xE0u)) continue;
        if (*reinterpret_cast<const uintptr_t*>(rv) != VA_O2_VT_CLUB) continue;
        int32_t rv_uid = *reinterpret_cast<const int32_t*>(rv + 0x14u);
        if (rv_uid <= 0) continue;
        uint8_t rt = ent[6];
        if (!best_rv || rt > best_rt) {
            best_rv  = rv;
            best_uid = rv_uid;
            best_rt  = rt;
        }
    }
    if (!best_rv) return false;
    char tmp[64] = {};
    dof_read_club_name_utf8(best_rv, best_uid, tmp, sizeof(tmp));
    if (!tmp[0]) return false;
    if (out_uid) *out_uid = best_uid;
    if (out_name && name_cap > 0u) snprintf(out_name, name_cap, "%s", tmp);
    if (out_rating) *out_rating = best_rt;
    return true;
}

// Binary-verified native Club Nickname reader:
//   CLUB + 0xBC = FM_STRING Nickname 1, CLUB + 0xCC = FM_STRING Nickname 2
static inline bool m2_read_club_nickname_pure(const uint8_t* club, char* out, size_t cap) {
    if (out && cap > 0u) out[0] = '\0';
    if (!out || cap < 2u || !dof_is_readable_mem(club, 0xE0u)) return false;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_O2_VT_CLUB) return false;

    char buf[64] = {};
    extract_fm_str_utf8(club + 0xBCu, buf, sizeof(buf));
    if (!buf[0]) extract_fm_str_utf8(club + 0xCCu, buf, sizeof(buf));
    // Trim leading/trailing whitespace & reject placeholders
    const char* s = buf;
    while (*s == ' ' || *s == '\t') ++s;
    size_t len = strlen(s);
    while (len > 0u && (s[len - 1u] == ' ' || s[len - 1u] == '\t')) --len;
    if (len == 0u || (len == 1u && s[0] == '-')) return false;
    snprintf(out, cap, "%.*s", static_cast<int>(len), s);
    return out[0] != '\0';
}

// Fast lazy read-only lang_db.dat (TOC[8]) UID -> Nickname cache for legacy Russian saves
// where vanilla FM 2006 (0x00A307C4 cmp eax, 8) previously wiped CLUB+0xBC at save creation!
struct M2LangNickEntry {
    int32_t uid;
    char    nick[48];
};
struct M2LangNickCache {
    bool             loaded;
    int              count;
    M2LangNickEntry* entries;
};
static M2LangNickCache g_m2_nick_cache = {};

static inline bool m2_read_le_i32(const uint8_t* p, size_t sz, size_t& pos, int32_t& out) {
    if (pos + 4u > sz) return false;
    memcpy(&out, p + pos, 4u);
    pos += 4u;
    return true;
}

static inline bool m2_skip_lang_str(const uint8_t* p, size_t sz, size_t& pos, char* out_utf8 = nullptr, size_t out_cap = 0u) {
    if (out_utf8 && out_cap > 0u) out_utf8[0] = '\0';
    int32_t n = 0;
    if (!m2_read_le_i32(p, sz, pos, n) || n < 0 || n > 4096) return false;
    if (n == 0) return true;
    size_t bytes = static_cast<size_t>(n) * 2u;
    if (pos + bytes + 2u > sz) return false;
    if (out_utf8 && out_cap > 1u) {
        int wr = WideCharToMultiByte(CP_UTF8, 0, reinterpret_cast<const wchar_t*>(p + pos), n,
                                     out_utf8, static_cast<int>(out_cap) - 1, nullptr, nullptr);
        out_utf8[wr > 0 ? wr : 0] = '\0';
    }
    pos += bytes + 2u; // UTF-16LE chars + i16 flag
    return true;
}

static inline void m2_reset_lang_nick_cache() {
    if (g_m2_nick_cache.entries) {
        HeapFree(GetProcessHeap(), 0, g_m2_nick_cache.entries);
        g_m2_nick_cache.entries = nullptr;
    }
    g_m2_nick_cache.count  = 0;
    g_m2_nick_cache.loaded = false;
}

static inline void m2_ensure_lang_nick_cache_loaded(const wchar_t* base_dir) {
    if (g_m2_nick_cache.loaded) return;
    g_m2_nick_cache.loaded = true;
    if (!base_dir || !base_dir[0]) return;

    wchar_t path[MAX_PATH] = {};
    wchar_t era_dir[MAX_PATH] = {};
    if (era_get_active_db_dir_w(era_dir, MAX_PATH)) {
        _snwprintf(path, MAX_PATH - 1, L"%ls\\lang_db.dat", era_dir);
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) path[0] = L'\0';
    }
    if (!path[0]) {
        _snwprintf(path, MAX_PATH - 1, L"%ls\\data\\db\\lang_db.dat", base_dir);
    }
    HANDLE hf = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart < 256 || fsz.QuadPart > 300LL * 1024 * 1024) {
        CloseHandle(hf);
        return;
    }
    HANDLE hmap = CreateFileMappingW(hf, nullptr, PAGE_READONLY, 0, 0, nullptr);
    const uint8_t* base = hmap ? reinterpret_cast<const uint8_t*>(MapViewOfFile(hmap, FILE_MAP_READ, 0, 0, 0)) : nullptr;
    if (!base) {
        if (hmap) CloseHandle(hmap);
        CloseHandle(hf);
        return;
    }
    const size_t sz = static_cast<size_t>(fsz.QuadPart);
    int32_t off8 = -1;
    uint8_t ntoc = base[9];
    for (uint8_t ti = 0; ti < ntoc && (10u + (static_cast<size_t>(ti) + 1u) * 8u) <= sz; ++ti) {
        int32_t lid = 0, loff = 0;
        memcpy(&lid,  base + 10u + static_cast<size_t>(ti) * 8u, 4u);
        memcpy(&loff, base + 14u + static_cast<size_t>(ti) * 8u, 4u);
        if (lid == 8) { off8 = loff; break; }
    }
    if (off8 > 0 && static_cast<size_t>(off8) + 16u < sz) {
        size_t pos = static_cast<size_t>(off8) + 9u;
        int32_t n_aw = 0;
        bool ok = m2_read_le_i32(base, sz, pos, n_aw) && n_aw >= 0 && n_aw < 50000;
        for (int32_t i = 0; ok && i < n_aw; ++i) {
            int32_t u = 0;
            ok = m2_read_le_i32(base, sz, pos, u) && m2_skip_lang_str(base, sz, pos) && (pos < sz) && (++pos, true) &&
                 m2_skip_lang_str(base, sz, pos) && (pos < sz) && (++pos, true);
        }
        int32_t n_cl = 0;
        if (ok && m2_read_le_i32(base, sz, pos, n_cl) && n_cl > 0 && n_cl <= 60000) {
            auto* tmp = reinterpret_cast<M2LangNickEntry*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(M2LangNickEntry) * 12000u));
            int cnt = 0;
            if (tmp) {
                char n1[48] = {}, n2[48] = {};
                for (int32_t i = 0; ok && i < n_cl; ++i) {
                    int32_t u = 0;
                    ok = m2_read_le_i32(base, sz, pos, u)
                      && m2_skip_lang_str(base, sz, pos) && (pos < sz) && (++pos, true)
                      && m2_skip_lang_str(base, sz, pos) && (pos < sz) && (++pos, true)
                      && m2_skip_lang_str(base, sz, pos) && (pos < sz) && (++pos, true)
                      && m2_skip_lang_str(base, sz, pos, n1, sizeof(n1)) && (pos < sz) && (++pos, true)
                      && m2_skip_lang_str(base, sz, pos, n2, sizeof(n2));
                    const char* pick = n1[0] ? n1 : n2;
                    if (ok && u > 0 && pick[0] && cnt < 11990) {
                        tmp[cnt].uid = u;
                        snprintf(tmp[cnt].nick, sizeof(tmp[cnt].nick), "%s", pick);
                        ++cnt;
                    }
                }
                // Curated verified authentic additions missing from lang_db.dat (zero invented strings!)
                static const struct { int32_t uid; const char* nick; } kExtra[] = {
                    { 131289, "Modrob\xC3\xADl\xC3\xAD" }, // 1. FC Slovácko ("Modrobílí")
                    { 131287, "\xC5\xA0" "evci" },        // FC Zlín ("Ševci")
                };
                for (const auto& ex : kExtra) {
                    bool found = false;
                    for (int k = 0; k < cnt; ++k) if (tmp[k].uid == ex.uid) { found = true; break; }
                    if (!found && cnt < 11998) {
                        tmp[cnt].uid = ex.uid;
                        snprintf(tmp[cnt].nick, sizeof(tmp[cnt].nick), "%s", ex.nick);
                        ++cnt;
                    }
                }
                std::sort(tmp, tmp + cnt, [](const M2LangNickEntry& a, const M2LangNickEntry& b) { return a.uid < b.uid; });
                g_m2_nick_cache.entries = tmp;
                g_m2_nick_cache.count   = cnt;
            }
        }
    }
    UnmapViewOfFile(base);
    CloseHandle(hmap);
    CloseHandle(hf);
}

static inline bool m2_lookup_lang_db_nickname_utf8(const wchar_t* base_dir, int32_t club_uid, char* out, size_t cap) {
    if (out && cap > 0u) out[0] = '\0';
    if (club_uid <= 0 || !out || cap < 2u) return false;
    m2_ensure_lang_nick_cache_loaded(base_dir);
    if (!g_m2_nick_cache.entries || g_m2_nick_cache.count <= 0) return false;
    int lo = 0, hi = g_m2_nick_cache.count - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int32_t mu = g_m2_nick_cache.entries[mid].uid;
        if (mu == club_uid) {
            snprintf(out, cap, "%s", g_m2_nick_cache.entries[mid].nick);
            return out[0] != '\0';
        }
        if (mu < club_uid) lo = mid + 1;
        else               hi = mid - 1;
    }
    return false;
}

// Safely restores wiped CLUB+0xBC nickname in live RAM (strict VirtualQuery + vtable 0x010EFFCC guard)
static inline bool m2_restore_club_nickname_in_ram_if_empty(uint8_t* club, const char* nick_utf8) {
    if (!nick_utf8 || !nick_utf8[0] || g_orig_ir_mc_tick == nullptr) return false;
    if (!dof_is_writable_mem(club, 0xE0u)) return false;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_O2_VT_CLUB) return false;
    char cur[64] = {};
    if (m2_read_club_nickname_pure(club, cur, sizeof(cur))) return false; // Already populated!
    wchar_t wbuf[64] = {};
    int wn = MultiByteToWideChar(CP_UTF8, 0, nick_utf8, -1, wbuf, 63);
    if (wn <= 1) return false;
    using FmStrAssignWFn = void* (__thiscall*)(void*, const wchar_t*);
    reinterpret_cast<FmStrAssignWFn>(VA_M2_FM_STR_ASSIGN_W)(club + 0xBCu, wbuf);
    return true;
}

static inline const char* sp2_slot_name(uint8_t slot, bool ru) {
    if (ru) {
        switch (slot) {
            case SP2_SLOT_MAIN_KIT: return "Спонсор на форме";
            case SP2_SLOT_TECH_KIT: return "Поставщик формы";
            case SP2_SLOT_REGIONAL: return "Региональный спонсор";
            case SP2_SLOT_NAMING:   return "Название стадиона";
            default:                return "Спонсор";
        }
    }
    switch (slot) {
        case SP2_SLOT_MAIN_KIT: return "Kit Sponsor";
        case SP2_SLOT_TECH_KIT: return "Kit Supplier";
        case SP2_SLOT_REGIONAL: return "Regional Sponsor";
        case SP2_SLOT_NAMING:   return "Stadium Name";
        default:                return "Sponsor";
    }
}

// -----------------------------------------------------------------------------
// 3. CLUB RECORD STORE (KEYED BY CLUB+0x14 DB UID!)
// -----------------------------------------------------------------------------
static inline Merch2ClubRecord* m2_find_or_create_club_pure(Merch2Store& st, int32_t club_uid, bool create_if_missing) {
    if (club_uid <= 0) return nullptr;
    for (int i = 0; i < st.club_count && i < MERCH2_MAX_CLUBS; ++i) {
        if (st.clubs[i].club_uid == club_uid) return &st.clubs[i];
    }
    if (!create_if_missing) return nullptr;
    int idx = (st.club_count < MERCH2_MAX_CLUBS) ? st.club_count++ : (MERCH2_MAX_CLUBS - 1);
    memset(&st.clubs[idx], 0, sizeof(Merch2ClubRecord));
    st.clubs[idx].club_uid = club_uid;
    return &st.clubs[idx];
}

static inline float m2_total_active_boost_pct_pure(const Merch2ClubRecord* rec) {
    if (!rec) return 0.0f;
    float sum = 0.0f;
    for (int i = 0; i < rec->line_count && i < MERCH2_MAX_ACTIVE_LINES; ++i) {
        if (rec->lines[i].active) sum += rec->lines[i].boost_pct;
    }
    return (sum > MERCH2_HARD_CAP_BOOST_PCT) ? MERCH2_HARD_CAP_BOOST_PCT : sum;
}

// -----------------------------------------------------------------------------
// 4. MERCH STUDIO 2.0 ECONOMY ENGINE (HONEST %, +18% HARD CAP, GRADUAL SALES!)
// -----------------------------------------------------------------------------
static inline void m2_record_ledger_pure(
    Merch2ClubRecord& rec, int32_t abs_day, int32_t delta_gbp, uint8_t kind, const char* label) {
    if (delta_gbp == 0) return;
    int keep = std::min(rec.ledger_count, MERCH2_MAX_LEDGER - 1);
    if (keep > 0) memmove(&rec.ledger[1], &rec.ledger[0], sizeof(Merch2LedgerEntry) * static_cast<size_t>(keep));
    rec.ledger_count = std::min(rec.ledger_count + 1, MERCH2_MAX_LEDGER);
    auto& e = rec.ledger[0];
    memset(&e, 0, sizeof(e));
    e.abs_day   = abs_day;
    e.delta_gbp = delta_gbp;
    e.kind      = kind;
    snprintf(e.label, sizeof(e.label), "%s", (label && label[0]) ? label : "Merchandise");
}

static inline int32_t m2_category_window_days_pure(uint8_t cat) {
    switch (cat % MERCH2_CAT_COUNT) {
        case M2_CAT_KIT:     return 150; // ~5 months across the season
        case M2_CAT_CASUAL:
        case M2_CAT_BAGS:    return 120; // ~4 months
        case M2_CAT_SCARF:
        case M2_CAT_PINS:    return 90;  // ~3 months
        case M2_CAT_LIMITED: return 45;  // ~6.5 weeks limited run
        default:             return 90;
    }
}

static inline double m2_effective_commercial_r_pure(const Merch2LiveCtx& ctx) {
    int rep = std::max(500, std::min(10000, static_cast<int>(ctx.club_rep > 0 ? ctx.club_rep : 3000)));
    double r = static_cast<double>(rep) / 5000.0;
    // Lower-division fallen clubs (e.g. Serie D Semi-Pro with legacy rep=5000) scale to live division reality!
    if (ctx.div_rep > 0 && ctx.div_rep <= 10) {
        double div_cap = 0.28 + static_cast<double>(ctx.div_rep) * 0.072; // div_rep=6 -> 0.712
        if (r > div_cap) r = div_cap;
    }
    if (ctx.pro_status == 2u)      r *= 0.82;
    else if (ctx.pro_status == 3u) r *= 0.45;
    if (r < 0.10) r = 0.10;
    return r;
}

static inline int64_t m2_club_annual_merch_base_gbp_pure(const Merch2LiveCtx& ctx) {
    int att = std::max(400, std::min(95000, ctx.att_avg > 0 ? ctx.att_avg : 4000));
    double r = m2_effective_commercial_r_pure(ctx);
    int64_t base_club_merch = ctx.native_merch_yr_gbp;
    if (base_club_merch < 25000LL) {
        base_club_merch = static_cast<int64_t>(std::max(10000.0, 22.0 * att + 32000.0 * r * r));
    }
    return base_club_merch;
}

static inline Merch2BatchPreview m2_preview_batch_pure(
    const Merch2LiveCtx& ctx, float current_total_boost_pct,
    uint8_t category, uint8_t run_tier, uint8_t price_tier) {
    Merch2BatchPreview p{};
    p.category   = category % MERCH2_CAT_COUNT;
    p.run_tier   = run_tier % 3u;
    p.price_tier = price_tier % 3u;

    int rep = std::max(500, std::min(10000, static_cast<int>(ctx.club_rep > 0 ? ctx.club_rep : 3000)));
    int att = std::max(400, std::min(95000, ctx.att_avg > 0 ? ctx.att_avg : 4000));
    double r = m2_effective_commercial_r_pure(ctx);
    int eff_rep = static_cast<int>(r * 5000.0);
    double a = static_cast<double>(att) / 10000.0;

    // Category-specific unit economics (in raw FM06 GBP; EUR ≈ GBP * 4.06!)
    double base_cost = 6.0, base_price = 16.0, base_demand = 1500.0, raw_boost_hi = 8.0;
    double overstock_sens = 1.0;
    switch (p.category) {
        case M2_CAT_KIT:
            base_cost = 9.0; base_price = 23.0;
            base_demand = 1600.0 * r * r + 0.42 * att;
            if (ctx.top_star_ca >= 150) base_demand *= 1.25;
            raw_boost_hi = 11.5; overstock_sens = 1.15;
            break;
        case M2_CAT_SCARF:
            base_cost = 2.4; base_price = 7.5;
            base_demand = 0.95 * att + 500.0 * r; // Attendance-driven mass terrace demand!
            raw_boost_hi = 7.5; overstock_sens = 0.85;
            break;
        case M2_CAT_PINS:
            base_cost = 1.1; base_price = 4.6;
            base_demand = 0.65 * att + 900.0 * r; // Steady core-fan demand, low risk!
            raw_boost_hi = 5.5; overstock_sens = 0.55;
            break;
        case M2_CAT_BAGS:
            base_cost = 5.5; base_price = 14.0;
            base_demand = 750.0 * r * r + 0.25 * att;
            raw_boost_hi = 6.5; overstock_sens = 0.95;
            break;
        case M2_CAT_CASUAL:
            base_cost = 7.5; base_price = 19.5;
            // Thrives at high rep (>=5500), significantly weaker in lower divisions!
            base_demand = (eff_rep >= 5500) ? (1400.0 * r * r + 0.30 * att) : (320.0 * r * r + 0.08 * att);
            raw_boost_hi = (eff_rep >= 5500) ? 9.5 : 4.5;
            overstock_sens = (eff_rep < 4500) ? 1.45 : 1.05;
            break;
        case M2_CAT_LIMITED:
            base_cost = 8.0; base_price = 25.0;
            base_demand = (ctx.has_rival ? 1.22 : 0.95) * (650.0 * r * r + 0.22 * att);
            raw_boost_hi = 10.5; overstock_sens = 1.10;
            break;
    }

    // Pricing tier elasticity (Premium in a modest club crushes demand & hurts fan trust!)
    double price_mult = 1.0, dem_mult = 1.0;
    if (p.price_tier == 0u) {
        price_mult = 0.82; dem_mult = 1.22; // Accessible
    } else if (p.price_tier == 2u) {
        price_mult = 1.28;
        dem_mult   = (eff_rep >= 7200) ? 0.84 : ((eff_rep >= 5000) ? 0.64 : 0.44); // Brutal elasticity at modest clubs!
    }

    // Print run size (Small / Medium / Large) scaled to club baseline
    static constexpr double kRunMult[3] = { 0.55, 1.00, 1.85 };
    double ref_run_base = std::max(280.0, 0.48 * att + 550.0 * r);
    if (p.category == M2_CAT_PINS)    ref_run_base *= 1.15;
    if (p.category == M2_CAT_SCARF)   ref_run_base *= 1.25;
    if (p.category == M2_CAT_BAGS)    ref_run_base *= 0.62;
    if (p.category == M2_CAT_LIMITED) ref_run_base *= 0.65;

    p.unit_cost_gbp  = std::max(1, static_cast<int32_t>(base_cost + 0.5));
    p.unit_price_gbp = std::max(p.unit_cost_gbp + 1, static_cast<int32_t>(base_price * price_mult + 0.5));
    p.units_ordered  = std::max(200, static_cast<int32_t>(ref_run_base * kRunMult[p.run_tier]));
    p.est_demand_units = std::max(80, static_cast<int32_t>(base_demand * dem_mult));

    p.est_units_sold       = std::min(p.units_ordered, p.est_demand_units);
    p.est_unsold           = p.units_ordered - p.est_units_sold;
    p.est_sell_through_pct = (p.units_ordered > 0) ? ((p.est_units_sold * 100) / p.units_ordered) : 0;

    int64_t prod_c  = static_cast<int64_t>(p.units_ordered) * static_cast<int64_t>(p.unit_cost_gbp);
    int64_t gross   = static_cast<int64_t>(p.est_units_sold) * static_cast<int64_t>(p.unit_price_gbp);
    // Unsold inventory cleared at only 20% of unit cost + warehouse write-off!
    int64_t clear_v = static_cast<int64_t>(static_cast<double>(p.est_unsold) * base_cost * 0.20);
    int64_t net     = (gross + clear_v) - prod_c;

    // Anchor maximum positive profit realistically against real club merchandising base (NO fake millions!)
    int64_t base_club_merch = m2_club_annual_merch_base_gbp_pure(ctx);
    int64_t max_single_line_gain = (base_club_merch * static_cast<int64_t>(EcoBalCfg::MERCH_SINGLE_LINE_MAX_PCT)) / 100LL;
    if (net > max_single_line_gain) net = max_single_line_gain;

    p.prod_cost_gbp     = static_cast<int32_t>(std::min<int64_t>(12000000LL, prod_c));
    p.est_gross_rev_gbp = static_cast<int32_t>(std::min<int64_t>(25000000LL, gross));
    p.est_net_profit_gbp = static_cast<int32_t>(std::max<int64_t>(-8000000LL, std::min<int64_t>(12000000LL, net)));

    // Honest % Boost (+2.0% .. +10.0% per successful line; HARD CAP <= +18.0% cumulative!)
    if (p.est_net_profit_gbp > 0 && p.est_sell_through_pct >= 68) {
        double scale = static_cast<double>(p.est_sell_through_pct) / 100.0;
        double run_f = (p.run_tier == 0u) ? 0.55 : ((p.run_tier == 1u) ? 0.85 : 1.05);
        double raw_b = std::max(2.0, std::min(static_cast<double>(EcoBalCfg::MERCH_SINGLE_LINE_MAX_PCT), raw_boost_hi * scale * run_f));
        p.est_raw_boost_pct = static_cast<float>(raw_b);
        float headroom = std::max(0.0f, MERCH2_HARD_CAP_BOOST_PCT - current_total_boost_pct);
        p.est_eff_boost_pct = std::min(p.est_raw_boost_pct, headroom);
    } else {
        p.est_raw_boost_pct = 0.0f;
        p.est_eff_boost_pct = 0.0f;
    }

    // Fan trust impact & Risk classification
    p.est_fan_delta = 0;
    if (p.price_tier == 2u && eff_rep < 6000) p.est_fan_delta -= 3;
    if (p.est_sell_through_pct < 60 || p.est_net_profit_gbp < 0) p.est_fan_delta -= 2;
    else if (p.price_tier == 0u && p.est_sell_through_pct >= 85) p.est_fan_delta += 1;

    if (p.est_net_profit_gbp < 0 || p.est_sell_through_pct < 58) p.risk_level = 3u;
    else if (p.est_sell_through_pct < 74 || (overstock_sens > 1.25 && p.run_tier == 2u)) p.risk_level = 2u;
    else if (p.est_sell_through_pct < 88) p.risk_level = 1u;
    else p.risk_level = 0u;

    (void)a; (void)rep;
    return p;
}

static inline bool m2_launch_batch_pure(
    Merch2Store& store, const Merch2LiveCtx& ctx, uint8_t* cf_ptr, uint8_t* mconf_ptr,
    uint8_t category, uint8_t run_tier, uint8_t price_tier, const char* custom_title,
    Merch2BatchPreview* out_prev = nullptr,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0,
    bool gradual_sales = false) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    // STRICT VTABLE GUARD: block stub 0x010EF344 unconditionally!
    if (!o2_is_actual_cf_strict(cf_ptr)) {
        setm("Финансы клуба недоступны.", "Club finances are not available.");
        return false;
    }
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(store, ctx.club_uid, true);
    if (!rec) return false;
    if (rec->line_count >= MERCH2_MAX_ACTIVE_LINES) {
        setm("В продаже уже четыре товара. Снимите один из них.",
             "Four products are already on sale. Withdraw one of them first.");
        return false;
    }

    float cur_boost = m2_total_active_boost_pct_pure(rec);
    Merch2BatchPreview pv = m2_preview_batch_pure(ctx, cur_boost, category, run_tier, price_tier);

    // Track seasonal year for strict <= 18% annual net contribution cap across ALL 6 merch categories!
    int16_t yr_now = ctx.cur_year > 0 ? ctx.cur_year : static_cast<int16_t>(era_start_year());
    if (rec->season_merch_year != yr_now) {
        if (rec->season_merch_year > 0) rec->archived_seasons++;
        rec->season_merch_year    = yr_now;
        rec->season_merch_net_gbp = 0;
    }
    if (!gradual_sales && pv.est_net_profit_gbp > 0) {
        int64_t base_club_merch = m2_club_annual_merch_base_gbp_pure(ctx);
        int64_t max_yr_net = (base_club_merch * static_cast<int64_t>(EcoBalCfg::MERCH_SEASON_NET_CAP_PCT)) / 100LL;
        int64_t rem_yr_net = std::max<int64_t>(0LL, max_yr_net - static_cast<int64_t>(rec->season_merch_net_gbp));
        if (static_cast<int64_t>(pv.est_net_profit_gbp) > rem_yr_net) {
            pv.est_net_profit_gbp = static_cast<int32_t>(rem_yr_net);
        }
    }
    if (out_prev) *out_prev = pv;

    int32_t* p_bal = reinterpret_cast<int32_t*>(cf_ptr + 0x04u);
    if (*p_bal < pv.prod_cost_gbp) {
        setm("На счету клуба недостаточно средств.",
             "The club cannot afford this batch.");
        return false;
    }

    const char* title_s = (custom_title && custom_title[0]) ? custom_title : m2_cat_name(pv.category, false);
    int32_t cur_day = (ctx.cur_abs_day > 0) ? ctx.cur_abs_day : (static_cast<int32_t>(yr_now) * 365 + 200);

    auto& ln = rec->lines[rec->line_count++];
    memset(&ln, 0, sizeof(ln));
    ln.active           = true;
    ln.category         = pv.category;
    ln.run_tier         = pv.run_tier;
    ln.price_tier       = pv.price_tier;
    snprintf(ln.title, sizeof(ln.title), "%s", title_s);
    ln.units_ordered    = pv.units_ordered;
    ln.prod_cost_gbp    = pv.prod_cost_gbp;
    ln.unit_cost_gbp    = pv.unit_cost_gbp;
    ln.unit_price_gbp   = pv.unit_price_gbp;
    ln.season_year      = yr_now;

    if (gradual_sales) {
        // Realistic gradual sales: pay production cost upfront into ACTUAL_CLUB_FINANCE; sales accrue weekly via GAME_DATE!
        eco_bal_cf_add_saturating_pure(cf_ptr, -static_cast<int64_t>(pv.prod_cost_gbp));
        o2_post_finrec_delta_pure(cf_ptr, 0x04u, pv.prod_cost_gbp); // Native Other Expenses (+0x04 across all 3 ledgers!)
        m2_record_ledger_pure(*rec, cur_day, -pv.prod_cost_gbp, 0u, title_s);

        ln.units_sold        = 0;
        ln.sell_through_pct  = 0;
        ln.gross_earned_gbp  = 0;
        ln.net_profit_gbp    = -pv.prod_cost_gbp;
        ln.boost_pct         = 0.0f;
        ln.target_boost_pct  = pv.est_eff_boost_pct;
        ln.start_abs_day     = cur_day;
        ln.end_abs_day       = cur_day + m2_category_window_days_pure(pv.category);
        ln.last_tick_abs_day = cur_day;
        ln.gradual           = true;
        ln.settled           = false;
        rec->lifetime_merch_net_gbp = eco_bal_add_i64_saturating(
            rec->lifetime_merch_net_gbp, -static_cast<int64_t>(pv.prod_cost_gbp),
            -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);

        setm("Партия заказана, производство оплачено. Продажи пойдут по ходу сезона.",
             "Batch ordered and production paid. Sales will build over the season.");
        return true;
    }

    // Immediate settlement path (offline unit-test compatibility)
    eco_bal_cf_add_saturating_pure(cf_ptr, static_cast<int64_t>(pv.est_net_profit_gbp));
    if (pv.est_net_profit_gbp > 0) {
        rec->season_merch_net_gbp += pv.est_net_profit_gbp;
        o2_post_finrec_delta_pure(cf_ptr, 0x54u, pv.est_net_profit_gbp); // Native Merchandising (+0x54)
        m2_record_ledger_pure(*rec, cur_day, pv.est_net_profit_gbp, 1u, title_s);
    } else if (pv.est_net_profit_gbp < 0) {
        o2_post_finrec_delta_pure(cf_ptr, 0x04u, -pv.est_net_profit_gbp); // Native Other Expenses (+0x04 overstock loss)
        m2_record_ledger_pure(*rec, cur_day, pv.est_net_profit_gbp, 0u, title_s);
    }

    // Real Fan Confidence feedback on gouging/overstock!
    if (pv.est_fan_delta != 0 && mconf_ptr && *reinterpret_cast<const uintptr_t*>(mconf_ptr) == VA_O2_VT_MGR_CONF) {
        int16_t* p_fan = reinterpret_cast<int16_t*>(mconf_ptr + 0x3Cu);
        int nf = static_cast<int>(*p_fan) + pv.est_fan_delta * 100;
        *p_fan = static_cast<int16_t>(std::max(0, std::min(10000, nf)));
    }

    ln.units_sold       = pv.est_units_sold;
    ln.sell_through_pct = pv.est_sell_through_pct;
    ln.gross_earned_gbp = pv.est_gross_rev_gbp;
    ln.net_profit_gbp   = pv.est_net_profit_gbp;
    ln.boost_pct        = pv.est_eff_boost_pct;
    ln.target_boost_pct = pv.est_eff_boost_pct;
    ln.gradual          = false;
    ln.settled          = true;
    rec->lifetime_merch_net_gbp = eco_bal_add_i64_saturating(
        rec->lifetime_merch_net_gbp, pv.est_net_profit_gbp,
        -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);

    if (pv.est_net_profit_gbp < 0) {
        setm("Партия продаётся плохо, клуб терпит убыток.",
             "The batch is selling badly and the club has lost money.");
    } else if (cur_boost >= MERCH2_HARD_CAP_BOOST_PCT - 0.1f) {
        setm("Партия продана. Больше заработать на атрибутике в этом сезоне нельзя.",
             "The batch has sold out. Merchandising cannot earn any more this season.");
    } else {
        setm("Партия поступила в продажу.",
             "The batch has gone on sale.");
    }
    return true;
}

// Helper: credit merch revenue tranche to ACTUAL_CLUB_FINANCE under strict <= 18% annual net cap
// (cost recovery up to prod_cost is never capped; positive profit above break-even honors 18% cap!)
static inline int32_t m2_credit_gradual_merch_tranche_pure(
    Merch2ClubRecord& rec, Merch2ActiveLine& ln, const Merch2LiveCtx& ctx,
    uint8_t* cf_ptr, int64_t raw_gross_gbp, int32_t cur_abs_day, uint8_t kind) {
    if (raw_gross_gbp <= 0 || !o2_is_actual_cf_strict(cf_ptr)) return 0;

    int16_t yr_now = ctx.cur_year > 0 ? ctx.cur_year : (ln.season_year > 0 ? ln.season_year : static_cast<int16_t>(era_start_year()));
    if (rec.season_merch_year != yr_now) {
        if (rec.season_merch_year > 0) rec.archived_seasons++;
        rec.season_merch_year    = yr_now;
        rec.season_merch_net_gbp = 0;
    }

    int64_t base_club_merch = m2_club_annual_merch_base_gbp_pure(ctx);
    int64_t max_yr_net      = (base_club_merch * static_cast<int64_t>(EcoBalCfg::MERCH_SEASON_NET_CAP_PCT)) / 100LL;
    int64_t rem_yr_net      = std::max<int64_t>(0LL, max_yr_net - static_cast<int64_t>(rec.season_merch_net_gbp));

    int64_t prev_gross = static_cast<int64_t>(ln.gross_earned_gbp);
    int64_t prod_cost  = static_cast<int64_t>(ln.prod_cost_gbp);
    int64_t to_breakeven = std::max<int64_t>(0LL, prod_cost - prev_gross);
    int64_t recov_part   = std::min(raw_gross_gbp, to_breakeven);
    int64_t profit_part  = raw_gross_gbp - recov_part;
    if (profit_part > rem_yr_net) profit_part = rem_yr_net;

    int32_t allowed = static_cast<int32_t>(std::min<int64_t>(12000000LL, recov_part + profit_part));
    if (allowed <= 0) return 0;

    eco_bal_cf_add_saturating_pure(cf_ptr, static_cast<int64_t>(allowed));
    o2_post_finrec_delta_pure(cf_ptr, 0x54u, allowed); // Native Merchandising (+0x54 across all 3 ledgers!)
    ln.gross_earned_gbp += allowed;
    ln.net_profit_gbp    = ln.gross_earned_gbp - ln.prod_cost_gbp;
    if (profit_part > 0) rec.season_merch_net_gbp += static_cast<int32_t>(profit_part);
    rec.lifetime_merch_net_gbp = eco_bal_add_i64_saturating(
        rec.lifetime_merch_net_gbp, static_cast<int64_t>(allowed),
        -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
    m2_record_ledger_pure(rec, cur_abs_day, allowed, kind, ln.title);
    return allowed;
}

// Realistic Weekly Gradual Merch Sales Ticker driven strictly by GAME_DATE + club rep, attendance, fan mood & season!
static inline int32_t m2_tick_gradual_merch_sales_pure(
    Merch2Store& store, const Merch2LiveCtx& ctx, uint8_t* cf_ptr, uint8_t* mconf_ptr, int32_t cur_abs_day) {
    if (ctx.club_uid <= 0 || cur_abs_day <= 0 || !o2_is_actual_cf_strict(cf_ptr)) return 0;
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(store, ctx.club_uid, false);
    if (!rec) return 0;

    int16_t cy = static_cast<int16_t>(era_start_year()); uint8_t cm = 8, cd = 1;
    campus2_abs_day_to_ymd_pure(cur_abs_day, &cy, &cm, &cd);
    double month_mult = (cm == 7u || cm == 8u || cm == 9u || cm == 12u) ? 1.18
                      : ((cm == 1u || cm == 6u) ? 0.85 : 1.00);
    int fconf = std::max(10, std::min(100, ctx.fan_conf_100 > 0 ? ctx.fan_conf_100 : 60));
    double fan_mult = 0.78 + 0.0044 * static_cast<double>(fconf); // 50->1.00, 85->1.15, 25->0.89

    int32_t total_credited = 0;
    for (int i = 0; i < rec->line_count && i < MERCH2_MAX_ACTIVE_LINES; ++i) {
        auto& ln = rec->lines[i];
        if (!ln.active || !ln.gradual || ln.settled) continue;
        if (ln.end_abs_day <= ln.start_abs_day) ln.end_abs_day = ln.start_abs_day + m2_category_window_days_pure(ln.category);
        if (cur_abs_day < ln.last_tick_abs_day + 7 && cur_abs_day < ln.end_abs_day) continue;

        int32_t eff_day = std::min(cur_abs_day, ln.end_abs_day);
        int32_t elapsed = std::max<int32_t>(1, eff_day - ln.last_tick_abs_day);
        int32_t window  = std::max<int32_t>(14, ln.end_abs_day - ln.start_abs_day);
        double  prog0   = static_cast<double>(std::max<int32_t>(0, ln.last_tick_abs_day - ln.start_abs_day)) / static_cast<double>(window);
        double  curve   = (prog0 < 0.30) ? 1.30 : ((prog0 < 0.70) ? 1.00 : 0.78); // Front-loaded launch curve

        // Live demand evaluated against CURRENT club rep, division tier, attendance & price tier!
        Merch2BatchPreview live_pv = m2_preview_batch_pure(ctx, 0.0f, ln.category, ln.run_tier, ln.price_tier);
        double live_demand = static_cast<double>(live_pv.est_demand_units) * fan_mult * month_mult;
        int32_t max_sellable = std::min(ln.units_ordered, std::max<int32_t>(1, static_cast<int32_t>(live_demand + 0.5)));
        int32_t rem_cap = std::max<int32_t>(0, max_sellable - ln.units_sold);

        int32_t delta_u = 0;
        if (rem_cap > 0) {
            double raw_u = (live_demand * (static_cast<double>(elapsed) / static_cast<double>(window)) * curve);
            delta_u = std::max<int32_t>(1, static_cast<int32_t>(raw_u + 0.5));
            if (delta_u > rem_cap) delta_u = rem_cap;
        }
        if (delta_u > 0) {
            int32_t up = (ln.unit_price_gbp > 0) ? ln.unit_price_gbp : live_pv.unit_price_gbp;
            int64_t gross = static_cast<int64_t>(delta_u) * static_cast<int64_t>(up);
            total_credited += m2_credit_gradual_merch_tranche_pure(*rec, ln, ctx, cf_ptr, gross, eff_day, 1u);
            ln.units_sold       += delta_u;
            ln.sell_through_pct  = (ln.units_ordered > 0) ? ((ln.units_sold * 100) / ln.units_ordered) : 0;
            // Smoothly accrue boost_pct up to target_boost_pct & global 18% cap!
            if (ln.target_boost_pct > 0.0f && ln.net_profit_gbp > 0) {
                float other_boost = m2_total_active_boost_pct_pure(rec) - ln.boost_pct;
                float headroom = std::max(0.0f, MERCH2_HARD_CAP_BOOST_PCT - other_boost);
                float ratio = std::min(1.0f, static_cast<float>(ln.sell_through_pct) / 100.0f);
                ln.boost_pct = std::min(headroom, ln.target_boost_pct * ratio);
            }
        }
        ln.last_tick_abs_day = eff_day;

        // End of selling window OR sold out -> settle clearance & fan confidence feedback once!
        if (cur_abs_day >= ln.end_abs_day || ln.units_sold >= ln.units_ordered) {
            ln.settled = true;
            int32_t unsold = std::max<int32_t>(0, ln.units_ordered - ln.units_sold);
            if (unsold > 0) {
                int32_t uc = (ln.unit_cost_gbp > 0) ? ln.unit_cost_gbp : live_pv.unit_cost_gbp;
                int64_t clear_gbp = static_cast<int64_t>(static_cast<double>(unsold) * static_cast<double>(uc) * 0.20);
                if (clear_gbp > 0) {
                    total_credited += m2_credit_gradual_merch_tranche_pure(*rec, ln, ctx, cf_ptr, clear_gbp, cur_abs_day, 2u);
                }
            }
            int eff_rep = static_cast<int>(m2_effective_commercial_r_pure(ctx) * 5000.0);
            int fan_d = 0;
            if (ln.price_tier == 2u && eff_rep < 6000) fan_d -= 3;
            if (ln.sell_through_pct < 60 || ln.net_profit_gbp < 0) fan_d -= 2;
            else if (ln.price_tier == 0u && ln.sell_through_pct >= 85) fan_d += 1;
            if (fan_d != 0 && mconf_ptr && *reinterpret_cast<const uintptr_t*>(mconf_ptr) == VA_O2_VT_MGR_CONF) {
                int16_t* p_fan = reinterpret_cast<int16_t*>(mconf_ptr + 0x3Cu);
                int nf = static_cast<int>(*p_fan) + fan_d * 100;
                *p_fan = static_cast<int16_t>(std::max(0, std::min(10000, nf)));
            }
        }
    }
    return total_credited;
}

static inline bool m2_withdraw_line_pure(
    Merch2Store& store, const Merch2LiveCtx& ctx, int line_idx, uint8_t* cf_ptr, int32_t cur_abs_day) {
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(store, ctx.club_uid, false);
    if (!rec || line_idx < 0 || line_idx >= rec->line_count) return false;
    auto& ln = rec->lines[line_idx];
    if (ln.active && ln.gradual && !ln.settled && o2_is_actual_cf_strict(cf_ptr)) {
        int32_t unsold = std::max<int32_t>(0, ln.units_ordered - ln.units_sold);
        if (unsold > 0 && ln.unit_cost_gbp > 0) {
            int64_t clear_gbp = static_cast<int64_t>(static_cast<double>(unsold) * static_cast<double>(ln.unit_cost_gbp) * 0.20);
            if (clear_gbp > 0) {
                m2_credit_gradual_merch_tranche_pure(*rec, ln, ctx, cf_ptr, clear_gbp, cur_abs_day > 0 ? cur_abs_day : ln.last_tick_abs_day, 2u);
            }
        }
    }
    for (int j = line_idx; j + 1 < rec->line_count; ++j) rec->lines[j] = rec->lines[j + 1];
    rec->line_count--;
    memset(&rec->lines[rec->line_count], 0, sizeof(Merch2ActiveLine));
    return true;
}

// 5-Season Sidecar Compaction for Merch & Expired Sponsors (60+ year stability!)
static inline int m2_compact_history_pure(Merch2Store& st, int16_t cur_year) {
    int folded = 0;
    int16_t cutoff = static_cast<int16_t>(cur_year - EcoBalCfg::SIDECAR_DETAIL_SEASONS);
    for (int ci = 0; ci < st.club_count && ci < MERCH2_MAX_CLUBS; ++ci) {
        auto& rec = st.clubs[ci];
        int kept = 0;
        for (int li = 0; li < rec.line_count && li < MERCH2_MAX_ACTIVE_LINES; ++li) {
            if (!rec.lines[li].active || (rec.lines[li].season_year > 0 && rec.lines[li].season_year < cutoff)) {
                rec.archived_batches++;
                ++folded;
            } else {
                if (kept != li) rec.lines[kept] = rec.lines[li];
                ++kept;
            }
        }
        for (int li = kept; li < MERCH2_MAX_ACTIVE_LINES; ++li) memset(&rec.lines[li], 0, sizeof(Merch2ActiveLine));
        rec.line_count = kept;
        for (int si = 0; si < SPON2_SLOT_COUNT; ++si) {
            if (rec.deals[si].active && rec.deals[si].end_year > 0 && rec.deals[si].end_year <= cur_year) {
                rec.deals[si].active = false;
                ++folded;
            }
        }
    }
    return folded;
}

// Idempotent Annual Commercial Sponsor Tranche Payout (strict 0x010EFE14 guard + saturating CF write!)
static inline int64_t m2_tick_annual_sponsors_pure(Merch2Store& st, int32_t club_uid, int16_t cur_year, uint8_t* cf_ptr) {
    if (club_uid <= 0 || cur_year <= 2000 || !o2_is_actual_cf_strict(cf_ptr)) return 0;
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(st, club_uid, false);
    if (!rec) return 0;
    int64_t paid = 0;
    for (int si = 0; si < SPON2_SLOT_COUNT; ++si) {
        auto& d = rec->deals[si];
        if (!d.active) continue;
        if (cur_year >= d.end_year) { d.active = false; continue; }
        if (d.last_paid_year < cur_year && d.annual_fixed_gbp > 0) {
            d.last_paid_year = cur_year;
            eco_bal_cf_add_saturating_pure(cf_ptr, static_cast<int64_t>(d.annual_fixed_gbp));
            o2_post_finrec_delta_pure(cf_ptr, 0x5Cu, d.annual_fixed_gbp);
            rec->lifetime_spon_net_gbp = eco_bal_add_i64_saturating(
                rec->lifetime_spon_net_gbp, d.annual_fixed_gbp,
                -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
            paid += d.annual_fixed_gbp;
        }
    }
    return paid;
}

// -----------------------------------------------------------------------------
// 5. COMMERCIAL SPONSORS ENGINE (DIVISION-SCALED OFFERS + BOARD AUTO-SIGNING!)
// -----------------------------------------------------------------------------
static inline void m2_generate_sponsor_offers_pure(
    const Merch2LiveCtx& ctx, uint8_t slot, Spon2Offer out[SPON2_OFFER_COUNT]) {
    memset(out, 0, sizeof(Spon2Offer) * SPON2_OFFER_COUNT);
    uint8_t sl = slot % SPON2_SLOT_COUNT;
    int rep = std::max(500, std::min(10000, static_cast<int>(ctx.club_rep > 0 ? ctx.club_rep : 3500)));
    int att = std::max(400, std::min(95000, ctx.att_avg > 0 ? ctx.att_avg : 4000));
    double r = static_cast<double>(rep) / 5000.0;

    // Realistic annual base calibrated to club rep, attendance, live division rep (COMP+0x70) & pro status (CLUB+0xEA)!
    double div_pro_mult = eco_bal_sponsor_div_pro_mult_pure(ctx.div_rep, ctx.pro_status);
    double base_ann = (EcoBalCfg::SPON_REP_BASE_GBP * r * r + EcoBalCfg::SPON_ATT_COEFF_GBP * att) * div_pro_mult;
    double slot_mult = EcoBalCfg::SPON_SLOT_MULT[sl];
    double min_floor = ((ctx.div_rep > 0 && ctx.div_rep <= 10) || ctx.pro_status >= 2u)
                     ? static_cast<double>(EcoBalCfg::SPON_ANNUAL_MIN_LOW_GBP)
                     : static_cast<double>(EcoBalCfg::SPON_ANNUAL_MIN_GBP);

    int32_t ref = static_cast<int32_t>(std::max(
        min_floor,
        std::min(static_cast<double>(EcoBalCfg::SPON_ANNUAL_MAX_GBP), base_ann * slot_mult)));
    int fan_pen = (sl == SP2_SLOT_NAMING) ? EcoBalCfg::SPON_NAMING_FAN_PENALTY : 0;

    static const char* kFixedNames[4]  = { "Nordic Energy Group", "Aegis Sports Apparel", "Metro Regional Bank", "Vanguard Arena Group" };
    static const char* kKpiNames[4]    = { "Apex Global Airways", "Veloce Pro Kits",      "Horizon Telecom",     "PrimeTel Stadium Corp" };
    static const char* kBridgeNames[4] = { "Local Trade Partners","Atelier Kit Studio",   "City Motors Group",   "Civic Media Partners" };

    // Offer 0: Stable 3-4 yr Fixed
    out[0].slot             = sl;
    out[0].strategy         = SP2_STRAT_FIXED;
    snprintf(out[0].partner_name, sizeof(out[0].partner_name), "%s", kFixedNames[sl]);
    out[0].annual_fixed_gbp = ref;
    out[0].kpi_bonus_gbp    = 0;
    out[0].years            = (sl == SP2_SLOT_NAMING) ? 4 : 3;
    out[0].fan_delta        = fan_pen;
    snprintf(out[0].kpi_desc_ru, sizeof(out[0].kpi_desc_ru), "Твёрдая сумма каждый год");
    snprintf(out[0].kpi_desc_en, sizeof(out[0].kpi_desc_en), "A guaranteed sum every year");

    // Offer 1: Sporting Bonus — strictly tailored to club's live division tier!
    out[1].slot             = sl;
    out[1].strategy         = SP2_STRAT_KPI;
    snprintf(out[1].partner_name, sizeof(out[1].partner_name), "%s", kKpiNames[sl]);
    out[1].annual_fixed_gbp = (ref * 74) / 100;
    out[1].kpi_bonus_gbp    = (ref * 55) / 100;
    out[1].years            = 3;
    out[1].fan_delta        = fan_pen;
    if (ctx.div_rep > 0 && ctx.div_rep <= 7) {
        snprintf(out[1].kpi_desc_ru, sizeof(out[1].kpi_desc_ru), "Бонус за повышение в классе");
        snprintf(out[1].kpi_desc_en, sizeof(out[1].kpi_desc_en), "Bonus for winning promotion");
    } else if (ctx.div_rep > 0 && ctx.div_rep <= 13) {
        snprintf(out[1].kpi_desc_ru, sizeof(out[1].kpi_desc_ru), "Бонус за повышение или кубок");
        snprintf(out[1].kpi_desc_en, sizeof(out[1].kpi_desc_en), "Bonus for promotion or a cup run");
    } else {
        snprintf(out[1].kpi_desc_ru, sizeof(out[1].kpi_desc_ru), "Бонус за еврокубки или титул");
        snprintf(out[1].kpi_desc_en, sizeof(out[1].kpi_desc_en), "Bonus for Europe, the title or avoiding relegation");
    }

    // Offer 2: Short-Term 1-Season Bridge (flexible before promotion!)
    out[2].slot             = sl;
    out[2].strategy         = SP2_STRAT_BRIDGE;
    snprintf(out[2].partner_name, sizeof(out[2].partner_name), "%s", kBridgeNames[sl]);
    out[2].annual_fixed_gbp = (ref * 86) / 100;
    out[2].kpi_bonus_gbp    = (ref * 15) / 100;
    out[2].years            = 1;
    out[2].fan_delta        = (sl == SP2_SLOT_NAMING) ? -7 : 0;
    snprintf(out[2].kpi_desc_ru, sizeof(out[2].kpi_desc_ru), "Короткий контракт на один сезон");
    snprintf(out[2].kpi_desc_en, sizeof(out[2].kpi_desc_en), "A one-season deal, handy before promotion");
}

static inline bool m2_commit_sponsor_deal_internal(
    Merch2ClubRecord& rec, const Merch2LiveCtx& ctx, uint8_t* cf_ptr, uint8_t* mconf_ptr,
    const Spon2Offer& off, bool by_board, int32_t cur_abs_day) {
    uint8_t sl = off.slot % SPON2_SLOT_COUNT;
    int16_t yr = ctx.cur_year > 0 ? ctx.cur_year : static_cast<int16_t>(era_start_year());
    if (rec.deals[sl].active && rec.deals[sl].end_year > yr) return false;

    auto& d = rec.deals[sl];
    memset(&d, 0, sizeof(d));
    d.active           = true;
    d.slot             = sl;
    d.strategy         = off.strategy;
    snprintf(d.partner_name, sizeof(d.partner_name), "%s", off.partner_name);
    d.annual_fixed_gbp = off.annual_fixed_gbp;
    d.kpi_bonus_gbp    = off.kpi_bonus_gbp;
    d.start_year       = yr;
    d.end_year         = static_cast<int16_t>(yr + std::max(1, off.years));
    d.last_paid_year   = yr;
    d.signed_by_board  = by_board;

    // Credit annual upfront tranche to saturating CF+0x04 & ALL 3 native Sponsorship ledgers (+0x7C/+0x110/+0x1D8)!
    eco_bal_cf_add_saturating_pure(cf_ptr, static_cast<int64_t>(off.annual_fixed_gbp));
    o2_post_finrec_delta_pure(cf_ptr, 0x5Cu, off.annual_fixed_gbp); // Native Sponsorship (+0x5C)
    rec.lifetime_spon_net_gbp = eco_bal_add_i64_saturating(
        rec.lifetime_spon_net_gbp, off.annual_fixed_gbp,
        -EcoBalCfg::PERSONAL_CASH_MAX_GBP, EcoBalCfg::PERSONAL_CASH_MAX_GBP);
    int32_t lday = (cur_abs_day > 0) ? cur_abs_day : (static_cast<int32_t>(yr) * 365 + 200);
    m2_record_ledger_pure(rec, lday, off.annual_fixed_gbp, 3u, off.partner_name);

    // Fan Confidence hit for Stadium Naming Rights!
    if (off.fan_delta != 0 && mconf_ptr && *reinterpret_cast<const uintptr_t*>(mconf_ptr) == VA_O2_VT_MGR_CONF) {
        int16_t* p_fan = reinterpret_cast<int16_t*>(mconf_ptr + 0x3Cu);
        int nf = static_cast<int>(*p_fan) + off.fan_delta * 100;
        *p_fan = static_cast<int16_t>(std::max(0, std::min(10000, nf)));
    }
    return true;
}

static inline bool m2_sign_sponsor_offer_pure(
    Merch2Store& store, const Merch2LiveCtx& ctx, uint8_t career_mode,
    uint8_t* cf_ptr, uint8_t* mconf_ptr, const Spon2Offer& off,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    auto setm = [&](const char* r, const char* e) {
        if (msg_ru && cru) snprintf(msg_ru, cru, "%s", r);
        if (msg_en && cen) snprintf(msg_en, cen, "%s", e);
    };
    // Negotiations active ONLY in DoF (1) & Owner (2); Manager (0) is handled by the board!
    if (career_mode == 0u) {
        setm("Контракты со спонсорами заключает совет директоров.",
             "Sponsorship deals are agreed by the board.");
        return false;
    }
    // STRICT STADIUM OWNERSHIP LOCK for Stadium Naming Rights (STADIUM+0x48 == current_club)!
    if (off.slot == SP2_SLOT_NAMING && !ctx.stadium_owned) {
        setm("Название арендованного стадиона продать нельзя.",
             "The name of a rented stadium cannot be sold.");
        return false;
    }
    // Avoid double-signing over a club's active native FM 2006 sponsor in the same slot!
    uint8_t sl = off.slot % SPON2_SLOT_COUNT;
    if ((ctx.native_sponsor_mask & static_cast<uint8_t>(1u << sl)) != 0u) {
        setm("У клуба уже действует базовый контракт по этому направлению.",
             "The club already has an active base contract for this slot.");
        return false;
    }
    // STRICT VTABLE GUARD (0x010EFE14 vs stub 0x010EF344)
    if (!o2_is_actual_cf_strict(cf_ptr)) {
        setm("Финансы клуба недоступны.", "Club finances are not available.");
        return false;
    }
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(store, ctx.club_uid, true);
    if (!rec) return false;
    int16_t yr = ctx.cur_year > 0 ? ctx.cur_year : static_cast<int16_t>(era_start_year());
    if (rec->deals[sl].active && rec->deals[sl].end_year > yr) {
        setm("Такой контракт у клуба уже есть.",
             "The club already has a contract of this kind.");
        return false;
    }

    if (!m2_commit_sponsor_deal_internal(*rec, ctx, cf_ptr, mconf_ptr, off, false, ctx.cur_abs_day)) return false;

    if (sl == SP2_SLOT_NAMING) {
        setm("Контракт подписан. Болельщики недовольны новым названием стадиона.",
             "The deal has been signed. Supporters are unhappy with the new stadium name.");
    } else {
        setm("Контракт подписан, первый платёж поступил на счёт клуба.",
             "The deal has been signed and the first payment has been received.");
    }
    return true;
}

// Manager-mode Board Auto-Signing: the board organically negotiates & signs genuinely vacant commercial slots
// without EVER double-signing over native FM 2006 sponsors (native_sponsor_mask)!
static inline bool m2_tick_board_auto_sponsors_pure(
    Merch2Store& store, const Merch2LiveCtx& ctx, uint8_t career_mode,
    uint8_t* cf_ptr, uint8_t* mconf_ptr, int32_t cur_abs_day,
    char* msg_ru = nullptr, size_t cru = 0, char* msg_en = nullptr, size_t cen = 0) {
    if (career_mode != 0u || ctx.club_uid <= 0 || cur_abs_day <= 0 || !o2_is_actual_cf_strict(cf_ptr)) return false;
    Merch2ClubRecord* rec = m2_find_or_create_club_pure(store, ctx.club_uid, true);
    if (!rec) return false;
    if (rec->last_board_spon_abs_day > 0 && cur_abs_day < rec->last_board_spon_abs_day + 14) return false;

    int16_t yr = ctx.cur_year > 0 ? ctx.cur_year : static_cast<int16_t>(era_start_year());
    // Order: Kit Supplier -> Regional -> Main Kit (only if no native kit/general sponsor!) -> Naming (only if owned + financially justified)
    static constexpr uint8_t kOrder[4] = { SP2_SLOT_TECH_KIT, SP2_SLOT_REGIONAL, SP2_SLOT_MAIN_KIT, SP2_SLOT_NAMING };
    for (int oi = 0; oi < 4; ++oi) {
        uint8_t sl = kOrder[oi];
        if ((ctx.native_sponsor_mask & static_cast<uint8_t>(1u << sl)) != 0u) continue; // Covered by native FM 2006 contract!
        if (rec->deals[sl].active && rec->deals[sl].end_year > yr) continue;
        if (sl == SP2_SLOT_NAMING) {
            if (!ctx.stadium_owned) continue;
            // Traditional smaller solvent clubs don't recklessly sell their stadium name
            if (ctx.balance_gbp >= 150000 && ctx.club_rep < 6500) continue;
        }
        Spon2Offer offs[SPON2_OFFER_COUNT];
        m2_generate_sponsor_offers_pure(ctx, sl, offs);
        // Pick 1-year bridge if fallen club in lower division expecting promotion; else stable fixed offer!
        int pick = (ctx.div_rep > 0 && ctx.div_rep <= 7 && ctx.club_rep >= 3500) ? 2 : 0;
        if (m2_commit_sponsor_deal_internal(*rec, ctx, cf_ptr, mconf_ptr, offs[pick], true, cur_abs_day)) {
            rec->last_board_spon_abs_day = cur_abs_day;
            if (msg_ru && cru) snprintf(msg_ru, cru, "Совет директоров подписал спонсора: %s.", offs[pick].partner_name);
            if (msg_en && cen) snprintf(msg_en, cen, "The board signed a sponsor: %s.", offs[pick].partner_name);
            return true;
        }
    }
    rec->last_board_spon_abs_day = cur_abs_day;
    return false;
}

// -----------------------------------------------------------------------------
// 6. SIDECAR JSON SERIALIZER & PARSER ("merch_sponsors2" block inside ecosystem.json)
// -----------------------------------------------------------------------------
static inline bool m2_append_json_block_pure(const Merch2Store& st, char* buf, size_t cap, size_t& pos) {
    auto app = [&](const char* fmt, ...) -> bool {
        va_list ap; va_start(ap, fmt);
        int n = vsnprintf(buf + pos, (pos < cap) ? (cap - pos) : 0, fmt, ap);
        va_end(ap);
        if (n < 0 || pos + static_cast<size_t>(n) >= cap) return false;
        pos += static_cast<size_t>(n);
        return true;
    };
    if (!app(",\n  \"merch_sponsors2\": [")) return false;
    for (int ci = 0; ci < st.club_count && ci < MERCH2_MAX_CLUBS; ++ci) {
        const auto& c = st.clubs[ci];
        if (!app("%s{\"uid\":%d,\"lm\":%lld,\"ls\":%lld,\"sy\":%d,\"sn\":%d,\"ab\":%d,\"as\":%d,\"bsd\":%d,\"lines\":[",
                 ci ? "," : "", c.club_uid,
                 static_cast<long long>(c.lifetime_merch_net_gbp),
                 static_cast<long long>(c.lifetime_spon_net_gbp),
                 static_cast<int>(c.season_merch_year), c.season_merch_net_gbp,
                 c.archived_batches, c.archived_seasons, c.last_board_spon_abs_day)) return false;
        for (int li = 0; li < c.line_count && li < MERCH2_MAX_ACTIVE_LINES; ++li) {
            const auto& l = c.lines[li];
            char et[112] = {}; dof_json_escape(l.title, et, sizeof(et));
            if (!app("%s{\"a\":%d,\"cat\":%u,\"run\":%u,\"pr\":%u,\"t\":\"%s\",\"uo\":%d,\"us\":%d,\"st\":%d,\"pc\":%d,\"np\":%d,\"bp\":%.2f,\"yr\":%d,\"uc\":%d,\"up\":%d,\"ge\":%d,\"sd\":%d,\"ed\":%d,\"td\":%d,\"tb\":%.2f,\"gr\":%d,\"se\":%d}",
                     li ? "," : "", l.active ? 1 : 0, static_cast<unsigned>(l.category),
                     static_cast<unsigned>(l.run_tier), static_cast<unsigned>(l.price_tier),
                     et, l.units_ordered, l.units_sold, l.sell_through_pct, l.prod_cost_gbp,
                     l.net_profit_gbp, static_cast<double>(l.boost_pct), static_cast<int>(l.season_year),
                     l.unit_cost_gbp, l.unit_price_gbp, l.gross_earned_gbp,
                     l.start_abs_day, l.end_abs_day, l.last_tick_abs_day,
                     static_cast<double>(l.target_boost_pct), l.gradual ? 1 : 0, l.settled ? 1 : 0)) return false;
        }
        if (!app("],\"deals\":[")) return false;
        int dc = 0;
        for (int si = 0; si < SPON2_SLOT_COUNT; ++si) {
            const auto& d = c.deals[si];
            if (!d.active) continue;
            char ep[112] = {}; dof_json_escape(d.partner_name, ep, sizeof(ep));
            if (!app("%s{\"sl\":%u,\"st\":%u,\"nm\":\"%s\",\"fix\":%d,\"kpi\":%d,\"sy\":%d,\"ey\":%d,\"py\":%d,\"bd\":%d}",
                     dc++ ? "," : "", static_cast<unsigned>(d.slot), static_cast<unsigned>(d.strategy),
                     ep, d.annual_fixed_gbp, d.kpi_bonus_gbp,
                     static_cast<int>(d.start_year), static_cast<int>(d.end_year), static_cast<int>(d.last_paid_year),
                     d.signed_by_board ? 1 : 0)) return false;
        }
        if (!app("],\"lg\":[")) return false;
        for (int gi = 0; gi < c.ledger_count && gi < MERCH2_MAX_LEDGER; ++gi) {
            const auto& g = c.ledger[gi];
            char el[96] = {}; dof_json_escape(g.label, el, sizeof(el));
            if (!app("%s{\"d\":%d,\"a\":%d,\"k\":%u,\"l\":\"%s\"}",
                     gi ? "," : "", g.abs_day, g.delta_gbp, static_cast<unsigned>(g.kind), el)) return false;
        }
        if (!app("]}")) return false;
    }
    return app("]");
}

static inline void m2_parse_json_block_pure(const char* json, Merch2Store& out) {
    memset(&out, 0, sizeof(out));
    if (!json) return;
    const char* p = strstr(json, "\"merch_sponsors2\"");
    if (!p) return;
    const char* ab = strchr(p, '[');
    if (!ab) return;
    int depth = 0;
    const char* ae = ab;
    while (*ae) {
        if (*ae == '[') ++depth;
        else if (*ae == ']') { if (--depth == 0) break; }
        ++ae;
    }
    if (depth != 0) return;

    auto rd_i = [](const char* a, const char* b, const char* k, int def) -> int {
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return def;
        f += strlen(pat);
        return static_cast<int>(_strtoi64(f, nullptr, 10));
    };
    auto rd_f = [](const char* a, const char* b, const char* k, float def) -> float {
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return def;
        f += strlen(pat);
        return static_cast<float>(strtod(f, nullptr));
    };
    auto rd_s = [](const char* a, const char* b, const char* k, char* dst, size_t cap) {
        if (!dst || !cap) return;
        dst[0] = '\0';
        char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
        const char* f = strstr(a, pat);
        if (!f || f >= b) return;
        f += strlen(pat);
        while (f < b && (*f == ' ' || *f == '\t')) ++f;
        if (f >= b || *f != '"') return;
        ++f;
        size_t o = 0;
        while (f < b && *f && *f != '"' && o + 1 < cap) {
            if (*f == '\\' && f + 1 < b) ++f;
            dst[o++] = *f++;
        }
        dst[o] = '\0';
    };

    const char* cur = ab + 1;
    while (cur < ae && out.club_count < MERCH2_MAX_CLUBS) {
        const char* c0 = strchr(cur, '{');
        if (!c0 || c0 >= ae) break;
        int d = 0;
        const char* c1 = c0;
        while (c1 < ae) {
            if (*c1 == '{') ++d;
            else if (*c1 == '}') { if (--d == 0) break; }
            ++c1;
        }
        if (d != 0) break;

        auto& rec = out.clubs[out.club_count++];
        memset(&rec, 0, sizeof(rec));
        rec.club_uid               = rd_i(c0, c1, "uid", 0);
        {
            auto rd_i64 = [](const char* a, const char* b, const char* k, int64_t def) -> int64_t {
                char pat[32]; snprintf(pat, sizeof(pat), "\"%s\":", k);
                const char* f = strstr(a, pat);
                if (!f || f >= b) return def;
                f += strlen(pat);
                return _strtoi64(f, nullptr, 10);
            };
            rec.lifetime_merch_net_gbp = rd_i64(c0, c1, "lm", 0);
            rec.lifetime_spon_net_gbp  = rd_i64(c0, c1, "ls", 0);
        }
        rec.season_merch_year      = static_cast<int16_t>(rd_i(c0, c1, "sy", 0));
        rec.season_merch_net_gbp   = rd_i(c0, c1, "sn", 0);
        rec.archived_batches       = rd_i(c0, c1, "ab", 0);
        rec.archived_seasons       = rd_i(c0, c1, "as", 0);
        rec.last_board_spon_abs_day= rd_i(c0, c1, "bsd", 0);

        const char* lp = strstr(c0, "\"lines\"");
        if (lp && lp < c1) {
            const char* lb = strchr(lp, '[');
            const char* le = lb ? strchr(lb, ']') : nullptr;
            const char* lc = lb;
            while (lc && le && lc < le && rec.line_count < MERCH2_MAX_ACTIVE_LINES) {
                const char* o0 = strchr(lc, '{');
                if (!o0 || o0 >= le) break;
                const char* o1 = strchr(o0, '}');
                if (!o1 || o1 >= le) break;
                auto& l = rec.lines[rec.line_count++];
                l.active           = (rd_i(o0, o1, "a", 1) != 0);
                l.category         = static_cast<uint8_t>(rd_i(o0, o1, "cat", 0) % MERCH2_CAT_COUNT);
                l.run_tier         = static_cast<uint8_t>(rd_i(o0, o1, "run", 1) % 3);
                l.price_tier       = static_cast<uint8_t>(rd_i(o0, o1, "pr",  1) % 3);
                rd_s(o0, o1, "t", l.title, sizeof(l.title));
                l.units_ordered    = rd_i(o0, o1, "uo", 0);
                l.units_sold       = rd_i(o0, o1, "us", 0);
                l.sell_through_pct = rd_i(o0, o1, "st", 0);
                l.prod_cost_gbp    = rd_i(o0, o1, "pc", 0);
                l.net_profit_gbp   = rd_i(o0, o1, "np", 0);
                l.boost_pct        = std::max(0.0f, std::min(12.0f, rd_f(o0, o1, "bp", 0.0f)));
                l.season_year      = static_cast<int16_t>(rd_i(o0, o1, "yr", static_cast<int>(era_start_year())));
                l.unit_cost_gbp    = rd_i(o0, o1, "uc", 0);
                l.unit_price_gbp   = rd_i(o0, o1, "up", 0);
                l.gross_earned_gbp = rd_i(o0, o1, "ge", 0);
                l.start_abs_day    = rd_i(o0, o1, "sd", 0);
                l.end_abs_day      = rd_i(o0, o1, "ed", 0);
                l.last_tick_abs_day= rd_i(o0, o1, "td", 0);
                l.target_boost_pct = std::max(0.0f, std::min(12.0f, rd_f(o0, o1, "tb", l.boost_pct)));
                l.gradual          = (rd_i(o0, o1, "gr", 0) != 0);
                l.settled          = (rd_i(o0, o1, "se", 1) != 0); // Older sidecar batches default settled!
                lc = o1 + 1;
            }
        }
        const char* dp = strstr(c0, "\"deals\"");
        if (dp && dp < c1) {
            const char* db = strchr(dp, '[');
            const char* de = db ? strchr(db, ']') : nullptr;
            const char* dc = db;
            while (dc && de && dc < de) {
                const char* o0 = strchr(dc, '{');
                if (!o0 || o0 >= de) break;
                const char* o1 = strchr(o0, '}');
                if (!o1 || o1 >= de) break;
                uint8_t sl = static_cast<uint8_t>(rd_i(o0, o1, "sl", 0) % SPON2_SLOT_COUNT);
                auto& dl = rec.deals[sl];
                dl.active           = true;
                dl.slot             = sl;
                dl.strategy         = static_cast<uint8_t>(rd_i(o0, o1, "st", 0) % 3);
                rd_s(o0, o1, "nm", dl.partner_name, sizeof(dl.partner_name));
                dl.annual_fixed_gbp = rd_i(o0, o1, "fix", 0);
                dl.kpi_bonus_gbp    = rd_i(o0, o1, "kpi", 0);
                dl.start_year       = static_cast<int16_t>(rd_i(o0, o1, "sy", static_cast<int>(era_start_year())));
                dl.end_year         = static_cast<int16_t>(rd_i(o0, o1, "ey", static_cast<int>(era_start_year() + 3u)));
                dl.last_paid_year   = static_cast<int16_t>(rd_i(o0, o1, "py", static_cast<int>(era_start_year())));
                dl.signed_by_board  = (rd_i(o0, o1, "bd", 0) != 0);
                dc = o1 + 1;
            }
        }
        const char* gp = strstr(c0, "\"lg\"");
        if (gp && gp < c1) {
            const char* gb = strchr(gp, '[');
            const char* ge = gb ? strchr(gb, ']') : nullptr;
            const char* gc = gb;
            while (gc && ge && gc < ge && rec.ledger_count < MERCH2_MAX_LEDGER) {
                const char* o0 = strchr(gc, '{');
                if (!o0 || o0 >= ge) break;
                const char* o1 = strchr(o0, '}');
                if (!o1 || o1 >= ge) break;
                auto& le = rec.ledger[rec.ledger_count++];
                le.abs_day   = rd_i(o0, o1, "d", 0);
                le.delta_gbp = rd_i(o0, o1, "a", 0);
                le.kind      = static_cast<uint8_t>(rd_i(o0, o1, "k", 0) & 3);
                rd_s(o0, o1, "l", le.label, sizeof(le.label));
                gc = o1 + 1;
            }
        }
        cur = c1 + 1;
    }
}

// -----------------------------------------------------------------------------
// 7. PRODUCT PICTURE IN CLUB COLOURS (a PNG from the graphics folder wins when present)
// -----------------------------------------------------------------------------
static void m2_draw_item_art(FmUi& u, const D2D1_RECT_F& rc, uint8_t cat, const Merch2LiveCtx& ctx, const Pl2PortraitSlot& png) {
    if (png.has_image && png.bmp) { fmui_picture(u, rc, png.bmp); return; }
    fmui_fill(u, rc, 0x6E8297u, 0.42f);                                        // light enough for clubs that play in black
    const uint32_t c1 = ctx.prim_rgb ? ctx.prim_rgb : 0x1D4E89u, c2 = ctx.sec_rgb ? ctx.sec_rgb : 0xF2F5F9u, c3 = ctx.acc_rgb ? ctx.acc_rgb : 0xD9B352u;
    const uint32_t shade = 0x0A121Au;
    const float k = std::min((rc.right - rc.left) / 108.f, (rc.bottom - rc.top) / 104.f);
    D2D1_MATRIX_3X2_F keep = fmui_push(u, (rc.left + rc.right) * 0.5f - 50.f * k, (rc.top + rc.bottom) * 0.5f - 50.f * k, k);
    auto disc = [&](float x, float y, float r, uint32_t rgb, float a) { D2D1_ELLIPSE e = D2D1::Ellipse(fmui_pt(x, y), r, r); D2D1_COLOR_F c = fmui_rgb(rgb, a); u.br->SetColor(&c); u.rt->FillEllipse(&e, u.br); };
    auto ring = [&](float x, float y, float r, uint32_t rgb, float a, float w) { D2D1_ELLIPSE e = D2D1::Ellipse(fmui_pt(x, y), r, r); D2D1_COLOR_F c = fmui_rgb(rgb, a); u.br->SetColor(&c); u.rt->DrawEllipse(&e, u.br, w, nullptr); };
    if (cat == M2_CAT_KIT) {
        ID2D1PathGeometry* body = fmui_outline(u, FG_SHIRT, "M36,12 C41,19 59,19 64,12 L79,17 C78,28 76,36 76,46 L77,90 C60,94 40,94 23,90 L24,46 C24,36 22,28 21,17 Z");
        ID2D1PathGeometry* arms = fmui_outline(u, FG_SLEEVES, "M21,17 C14,21 9,33 5,45 L20,51 L24,41 Z M79,17 C86,21 91,33 95,45 L80,51 L76,41 Z");
        fmui_shape(u, arms, c1, 1.f); fmui_shape(u, arms, shade, 0.18f); fmui_shape(u, body, c1, 1.f);
        for (int i = 0; i < 3; ++i) fmui_fill(u, fmui_rc(31.f + i * 15.f, 21.f, 38.f + i * 15.f, 90.5f), c2, 0.95f);
        fmui_line(u, 6.f, 43.f, 21.f, 49.f, c2, 1.f, 2.4f); fmui_line(u, 94.f, 43.f, 79.f, 49.f, c2, 1.f, 2.4f);
        fmui_contour(u, body, 0xFFFFFFu, 0.22f, 0.8f); fmui_contour(u, arms, 0xFFFFFFu, 0.22f, 0.8f);
        ID2D1PathGeometry* neck = fmui_outline(u, FG_COLLAR, "M36,12 C41,19 59,19 64,12 L67,13 C60,24 40,24 33,13 Z");
        fmui_shape(u, neck, c3, 1.f);
        disc(62.f, 34.f, 3.6f, c3, 1.f);
    } else if (cat == M2_CAT_SCARF) {
        ID2D1PathGeometry* loop = fmui_outline(u, FG_SCARF, "M24,40 C16,14 84,14 76,40 L60,44 C64,30 36,30 40,44 Z");
        fmui_shape(u, loop, c1, 1.f); fmui_shape(u, loop, shade, 0.20f); fmui_contour(u, loop, 0xFFFFFFu, 0.22f, 0.8f);
        for (int s = 0; s < 2; ++s) {
            const float x = s ? 58.f : 22.f, e = s ? 82.f : 88.f;
            for (int i = 0; i < 6; ++i) fmui_fill(u, fmui_rc(x, 38.f + i * (e - 38.f) / 6.f, x + 20.f, 38.f + (i + 1) * (e - 38.f) / 6.f), (i & 1) ? c2 : c1);
            fmui_fill(u, fmui_rc(x + 15.f, 38.f, x + 20.f, e), shade, 0.16f);
            for (int i = 0; i < 6; ++i) fmui_line(u, x + 2.f + i * 3.2f, e, x + 2.f + i * 3.2f, e + 6.f, c2, 0.9f, 1.3f);
        }
    } else if (cat == M2_CAT_PINS) {
        disc(51.f, 53.f, 37.f, 0x000000u, 0.30f); disc(50.f, 50.f, 37.f, 0xC9D3DDu, 1.f); disc(50.f, 50.f, 33.5f, c1, 1.f);
        ID2D1PathGeometry* sh = fmui_outline(u, FG_SHIELD, "M50,26 C57,31 65,32 71,31 C72,52 66,66 50,75 C34,66 28,52 29,31 C35,32 43,31 50,26 Z");
        fmui_shape(u, sh, c2, 1.f); fmui_contour(u, sh, 0xC9D3DDu, 1.f, 1.6f);
        fmui_fill(u, fmui_rc(46.5f, 34.f, 53.5f, 66.f), c1); fmui_fill(u, fmui_rc(36.f, 44.f, 64.f, 50.f), c1);
        ring(50.f, 50.f, 35.2f, 0xFFFFFFu, 0.45f, 1.f);
    } else if (cat == M2_CAT_BAGS) {
        ring(50.f, 14.f, 8.f, c3, 1.f, 3.f);
        ID2D1PathGeometry* bag = fmui_outline(u, FG_BAG, "M32,16 C40,10 60,10 68,16 C76,22 79,40 80,60 L80,86 C80,92 76,94 72,94 L28,94 C24,94 20,92 20,86 L20,60 C21,40 24,22 32,16 Z");
        fmui_shape(u, bag, c1, 1.f); fmui_contour(u, bag, 0xFFFFFFu, 0.25f, 0.8f);
        D2D1_ROUNDED_RECT pk{ fmui_rc(29.f, 56.f, 71.f, 87.f), 6.f, 6.f };
        D2D1_COLOR_F c = fmui_rgb(c2, 0.95f); u.br->SetColor(&c); u.rt->FillRoundedRectangle(&pk, u.br);
        fmui_line(u, 33.f, 63.f, 67.f, 63.f, c1, 0.9f, 1.8f); fmui_line(u, 28.f, 48.f, 72.f, 48.f, shade, 0.45f, 1.6f);
        disc(50.f, 33.f, 6.f, c2, 1.f); disc(50.f, 33.f, 3.2f, c1, 1.f);
    } else if (cat == M2_CAT_CASUAL) {
        ID2D1PathGeometry* body = fmui_outline(u, FG_HOODIE, "M33,20 C40,28 60,28 67,20 L82,26 C90,36 94,52 96,70 L82,74 L77,52 L77,88 C60,92 40,92 23,88 L23,52 L18,74 L4,70 C6,52 10,36 18,26 Z");
        ID2D1PathGeometry* hood = fmui_outline(u, FG_HOOD, "M33,20 C32,2 68,2 67,20 C60,30 40,30 33,20 Z M39,19 C40,8 60,8 61,19 C56,25 44,25 39,19 Z");
        fmui_shape(u, body, c1, 1.f); fmui_shape(u, hood, c1, 1.f); fmui_shape(u, hood, shade, 0.22f);
        fmui_contour(u, body, 0xFFFFFFu, 0.22f, 0.8f); fmui_contour(u, hood, 0xFFFFFFu, 0.22f, 0.8f);
        fmui_line(u, 45.f, 27.f, 44.f, 42.f, c2, 1.f, 1.6f); fmui_line(u, 55.f, 27.f, 56.f, 42.f, c2, 1.f, 1.6f);
        fmui_fill(u, fmui_rc(34.f, 64.f, 66.f, 79.f), shade, 0.25f); fmui_line(u, 34.f, 64.f, 66.f, 64.f, c2, 0.8f, 1.2f);
        fmui_fill(u, fmui_rc(23.f, 84.f, 77.f, 88.f), shade, 0.25f);
    } else {
        fmui_fill(u, fmui_rc(18.f, 40.f, 84.f, 90.f), 0x000000u, 0.30f);
        fmui_fill(u, fmui_rc(16.f, 38.f, 82.f, 88.f), c1); fmui_fill(u, fmui_rc(12.f, 26.f, 86.f, 40.f), c1);
        fmui_fill(u, fmui_rc(12.f, 38.f, 86.f, 40.f), shade, 0.35f); fmui_fill(u, fmui_rc(66.f, 40.f, 82.f, 88.f), shade, 0.16f);
        fmui_fill(u, fmui_rc(44.f, 26.f, 54.f, 88.f), c3);
        ring(40.f, 20.f, 8.f, c3, 1.f, 3.4f); ring(58.f, 20.f, 8.f, c3, 1.f, 3.4f); disc(49.f, 24.f, 4.6f, c3, 1.f);
    }
    fmui_pop(u, keep);
}

// -----------------------------------------------------------------------------
// 8. MERCHANDISE AND SPONSORS SCREENS
// -----------------------------------------------------------------------------
static void m2_paint_merchandise(FmUi& u, const D2D1_RECT_F& c, const Merch2ClubRecord* rec, double rate, const char* sym, const wchar_t* base_dir) {
    const auto& ctx = g_m2.ctx;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.56f), rx = mid + 4.f;
    const float boost = m2_total_active_boost_pct_pure(rec);
    const uint8_t cat = g_m2.sel_cat % MERCH2_CAT_COUNT;
    char v[96], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, m, sizeof(m)); return m; };

    // Product
    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Товар" : "Product");
    const float cw = floorf((mid - c.left) / 3.f);
    for (int k = 0; k < MERCH2_CAT_COUNT; ++k) {
        if (k % 3 == 0) fmui_row_bg(u, c.left, mid, y + (k / 3) * 25.f, false, false, 25.f);
        g_m2.rc_cat_btn[k] = fmui_rc(c.left + 6.f + (k % 3) * cw, y + (k / 3) * 25.f, c.left + (k % 3 + 1) * cw - 2.f, y + (k / 3) * 25.f + 24.f);
        fmui_choice(u, g_m2.rc_cat_btn[k], m2_cat_name(static_cast<uint8_t>(k), ru), cat == k, true);
    }
    y += 50.f + FMUI_GAP;

    // Batch: picture on the left, choices on the right
    pl2_ensure_portrait_slot(g_m2.cat_png[cat], u.rt, base_dir, m2_cat_png_key(cat), 0, nullptr);
    y = fmui_heading(u, c.left, mid, y, ru ? "Партия" : "Batch");
    const float art = 108.f, ax = c.left + art + 4.f;
    m2_draw_item_art(u, fmui_rc(c.left, y, c.left + art, y + 104.f), cat, ctx, g_m2.cat_png[cat]);
    const float lx = ax + 84.f, rw = floorf((mid - lx) / 3.f);
    auto line = [&](float yy, const char* label) { fmui_row_bg(u, ax, mid, yy, false, false, 26.f); fmui_cell(u, ax, lx, yy, label, u.c->text, FA_L, FX_NONE, 1.f, 26.f); };
    char title[80];
    m2_format_preset_title(cat, g_m2.sel_preset_idx, ctx, ru, title, sizeof(title));
    line(y, ru ? "Модель" : "Item");
    g_m2.rc_preset_btn = fmui_rc(lx, y + 2.f, std::min(mid - 2.f, lx + 300.f), y + 25.f);
    fmui_cycle(u, g_m2.rc_preset_btn, title);
    const char* run[3] = { ru ? "Малый" : "Small", ru ? "Средний" : "Medium", ru ? "Большой" : "Large" };
    const char* prc[3] = { ru ? "Низкая" : "Low", ru ? "Обычная" : "Standard", ru ? "Высокая" : "High" };
    line(y + 26.f, ru ? "Тираж" : "Print Run");
    line(y + 52.f, ru ? "Цена" : "Price");
    for (int i = 0; i < 3; ++i) {
        g_m2.rc_run_btn[i]   = fmui_rc(lx + 4.f + i * rw, y + 26.f, lx + (i + 1) * rw - 2.f, y + 51.f);
        g_m2.rc_price_btn[i] = fmui_rc(lx + 4.f + i * rw, y + 52.f, lx + (i + 1) * rw - 2.f, y + 77.f);
        fmui_choice(u, g_m2.rc_run_btn[i], run[i], g_m2.sel_run == i, true);
        fmui_choice(u, g_m2.rc_price_btn[i], prc[i], g_m2.sel_price == i, true);
    }
    static const char* const kWhoRu[MERCH2_CAT_COUNT] = { "Лучше всего идёт после громких покупок", "Чем больше зрителей, тем выше продажи", "Дёшево в производстве, спрос ровный",
                                                          "Продаётся весь год", "Хорошо идёт у известных клубов", "Покупают к дерби и большим матчам" };
    static const char* const kWhoEn[MERCH2_CAT_COUNT] = { "Sells best after a big signing", "Sales follow the attendance", "Cheap to make, steady demand",
                                                          "Sells all year round", "Popular at well-known clubs", "Bought for derbies and big nights" };
    line(y + 78.f, ru ? "Спрос" : "Demand");
    fmui_cell(u, lx, mid, y + 78.f, (ru ? kWhoRu : kWhoEn)[cat], u.c->text, FA_L, FX_NONE, 0.75f, 26.f);
    y += 104.f + FMUI_GAP;

    // Forecast
    Merch2BatchPreview pv = m2_preview_batch_pure(ctx, boost, cat, g_m2.sel_run, g_m2.sel_price);
    y = fmui_heading(u, c.left, mid, y, ru ? "Прогноз" : "Batch Forecast");
    const float hx = c.left + floorf((mid - c.left) * 0.5f);
    const char* risk = pv.risk_level >= 3u ? (ru ? "Очень высокий" : "Very high") : pv.risk_level == 2u ? (ru ? "Высокий" : "High") : pv.risk_level == 1u ? (ru ? "Средний" : "Medium") : (ru ? "Низкий" : "Low");
    auto pair = [&](const char* l1, const char* v1, uint32_t c1, const char* l2, const char* v2, uint32_t c2) {
        fmui_prop(u, c.left, hx - 2.f, y, l1, v1, c1); fmui_prop(u, hx + 2.f, mid, y, l2, v2, c2); y += FMUI_ROW;
    };
    const uint32_t gold = u.c->value;
    // Whatever stands between income and the club's profit: the retailers' part, or stock sold off at the end
    const int64_t rest = static_cast<int64_t>(pv.est_net_profit_gbp) - (static_cast<int64_t>(pv.est_gross_rev_gbp) - pv.prod_cost_gbp);
    char a[48], b[48];
    snprintf(a, sizeof(a), "%d", pv.units_ordered);
    pair(ru ? "Выручка" : "Revenue", money(pv.est_gross_rev_gbp, FM_SHORT), gold, ru ? "Тираж" : "Units", a, gold);
    snprintf(a, sizeof(a), "%s", money(pv.unit_cost_gbp, FM_SHORT));
    pair(ru ? "Производство" : "Production Cost", money(pv.prod_cost_gbp, FM_SHORT), gold, ru ? "Себестоимость" : "Unit Cost", a, gold);
    snprintf(a, sizeof(a), "%s", money(pv.unit_price_gbp, FM_SHORT));
    pair(rest > 0 ? (ru ? "Распродажа остатков" : "Stock Clearance") : (ru ? "Доля магазинов" : "Retailers' Share"), money(rest > 0 ? rest : -rest, FM_SHORT), gold,
         ru ? "Цена в магазине" : "Shop Price", a, gold);
    snprintf(a, sizeof(a), "%d (%d%%)", pv.est_units_sold, pv.est_sell_through_pct);
    pair(ru ? "Прибыль/(убыток)" : "Profit/(Loss)", money(pv.est_net_profit_gbp, FM_LOSS), pv.est_net_profit_gbp < 0 ? u.c->bad : gold,
         ru ? "Продажи" : "Expected Sales", a, gold);
    snprintf(a, sizeof(a), "+%.1f%%", pv.est_eff_boost_pct);
    snprintf(b, sizeof(b), "%d", pv.est_unsold);
    pair(ru ? "Рост дохода" : "Income Growth", a, gold, ru ? "Останется на складе" : "Unsold Stock", b, pv.risk_level >= 2u ? u.c->warn : gold);
    pair(ru ? "Риск убытка" : "Risk of a Loss", risk, pv.risk_level >= 3u ? u.c->alert : (pv.risk_level == 2u ? u.c->warn : gold),
         ru ? "Болельщики" : "Supporters", pv.est_fan_delta < 0 ? (ru ? "Будут недовольны" : "Will be unhappy") : (pv.est_fan_delta > 0 ? (ru ? "Будут довольны" : "Will be pleased") : (ru ? "Без изменений" : "No change")),
         pv.est_fan_delta < 0 ? u.c->alert : gold);
    const char* go = ru ? "Запустить партию" : "Launch Batch";
    const bool can = ctx.finance_valid && ctx.balance_gbp >= pv.prod_cost_gbp;
    float bw = fmui_button_width(u, go) + 30.f;
    g_m2.rc_launch_btn = fmui_rc(mid - bw, y + 4.f, mid, y + 27.f);
    fmui_button(u, g_m2.rc_launch_btn, go, can);
    if (!can) fmui_text(u, ru ? "На счету клуба недостаточно средств" : "The club cannot afford this batch", fmui_rc(c.left + 4.f, y + 5.f, mid - bw - 8.f, y + 25.f), FF_12, u.c->alert);
    fmui_fill_rows(u, c.left, mid, y + 32.f, bot);

    // Demand
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Клуб" : "Club");
    y = fmui_prop(u, rx, c.right, y, ru ? "Баланс клуба" : "Club Balance", money(ctx.balance_gbp, FM_LOSS), ctx.balance_gbp < 0 ? u.c->bad : gold);
    snprintf(v, sizeof(v), "%d", ctx.att_avg);
    y = fmui_prop(u, rx, c.right, y, ru ? "Средняя посещаемость" : "Average Attendance", v);
    if (ctx.has_nickname && ctx.club_nickname[0]) {
        y = fmui_prop(u, rx, c.right, y, ru ? "Прозвище" : "Nickname", ctx.club_nickname);
    }
    fmui_row_bg(u, rx, c.right, y);
    {
        const char* star_lbl = ru ? "Главная звезда" : "Star Player";
        const float lw = fmui_text_width(u, star_lbl) + 10.f;
        const int hs = (static_cast<int>(ctx.top_star_ca) + 10) / 20;
        const float sw = (hs > 0) ? fmui_stars_width(hs) : 0.f;
        fmui_cell(u, rx, rx + lw + 2.f, y, star_lbl, u.c->text);
        if (hs > 0) fmui_stars(u, c.right - sw - 4.f, y + 9.f, hs);
        if (ctx.top_star_name[0]) {
            const float name_l = rx + lw + 4.f;
            const float name_r = (hs > 0) ? (c.right - sw - 8.f) : (c.right - 2.f);
            const float avail  = name_r - name_l - 8.f;
            char disp_star[64] = {};
            if (avail > 20.f && fmui_text_width(u, ctx.top_star_name) <= avail) {
                snprintf(disp_star, sizeof(disp_star), "%s", ctx.top_star_name);
            } else {
                m2_abbreviate_player_name_pure(ctx.top_star_name, disp_star, sizeof(disp_star));
            }
            const D2D1_RECT_F s_hit = fmui_rc(name_l, y + 1.f, c.right - 4.f, y + FMUI_ROW - 1.f);
            const bool star_hot = (ctx.top_star_uid > 0) && fmui_hot(u, s_hit);
            fmui_cell(u, name_l, name_r, y, disp_star, star_hot ? 0xFFF3B0u : gold, FA_R, FX_DATA);
            if (ctx.top_star_uid > 0) {
                g_m2.rc_star_player = s_hit;
                fmui_hit(u, s_hit, disp_star);
            }
        } else if (hs <= 0) {
            fmui_cell(u, rx + lw + 4.f, c.right, y, "-", gold, FA_R);
        }
    }
    y += FMUI_ROW;
    y = fmui_prop(u, rx, c.right, y, ru ? "Принципиальный соперник" : "Main Rivals", ctx.has_rival ? ctx.rival_name : (ru ? "Нет" : "None"));
    snprintf(v, sizeof(v), "+%.1f%%", boost);
    if (fmui_hot(u, fmui_rc(rx, y, c.right, y + FMUI_ROW))) u.tip = ru ? "За сезон доход от атрибутики может вырасти не больше чем на 18%" : "Merchandising income can grow by no more than 18% in a season";
    y = fmui_prop_bar(u, rx, c.right, y, ru ? "Рост дохода за сезон" : "Income Growth This Season", v, boost / MERCH2_HARD_CAP_BOOST_PCT, 0xFFFFFFFFu, 0.50f, 64.f);

    // Lines on sale
    const float w = c.right - rx, xb = c.right - 74.f;
    const float cx[4] = { rx, rx + floorf(w * 0.44f), rx + floorf(w * 0.44f) + floorf((xb - rx - floorf(w * 0.44f)) * 0.55f), xb };
    const char* hd[3] = { ru ? "В продаже" : "On Sale", ru ? "Продано" : "Sold", ru ? "Прибыль" : "Profit" };
    y += FMUI_GAP;
    fmui_heading(u, rx, c.right, y, nullptr);
    y = fmui_columns(u, cx, hd, "lrr", 3, y, false);
    int shown = 0;
    for (int i = 0; rec && i < rec->line_count && i < MERCH2_MAX_ACTIVE_LINES; ++i) {
        const auto& l = rec->lines[i];
        if (!l.active) continue;
        ++shown;
        fmui_row_bg(u, rx, c.right, y, false, false, 25.f);
        fmui_cell(u, cx[0], cx[1], y, l.title, u.c->text, FA_L, FX_DATA, 1.f, 25.f);
        snprintf(v, sizeof(v), "%d (%d%%)", l.units_sold, l.sell_through_pct);
        fmui_cell(u, cx[1], cx[2], y, v, u.c->text, FA_R, FX_NONE, 1.f, 25.f);
        fmui_cell(u, cx[2], cx[3], y, money(l.net_profit_gbp, FM_LOSS), l.net_profit_gbp < 0 ? u.c->bad : gold, FA_R, FX_NONE, 1.f, 25.f);
        g_m2.rc_retire_line[i] = fmui_rc(xb + 2.f, y + 1.f, c.right, y + 24.f);
        fmui_button(u, g_m2.rc_retire_line[i], ru ? "Снять" : "Withdraw");
        y += 25.f;
    }
    if (!shown) { fmui_none(u, rx, c.right, y, ru ? "Пока ничего" : "Nothing yet"); y += FMUI_ROW; }
    // Recent real balance credits / debits so the player sees every cash movement cleanly!
    if (rec && rec->ledger_count > 0 && y + FMUI_GAP + 20.f + FMUI_ROW <= bot + 0.5f) {
        const float lx[4] = { rx, rx + 54.f, c.right - 92.f, c.right };
        const char* lh[3] = { ru ? "Дата" : "Date", ru ? "Последние операции" : "Recent Operations", ru ? "Сумма" : "Amount" };
        y = fmui_columns(u, lx, lh, "llr", 3, y + FMUI_GAP);
        for (int i = 0; i < rec->ledger_count && y + FMUI_ROW <= bot + 0.5f; ++i) {
            const auto& g = rec->ledger[i];
            int16_t gy = static_cast<int16_t>(era_start_year()); uint8_t gm = 7, gd = 1;
            campus2_abs_day_to_ymd_pure(g.abs_day, &gy, &gm, &gd);
            fmui_row_bg(u, rx, c.right, y);
            snprintf(v, sizeof(v), "%02u.%02u", static_cast<unsigned>(gd), static_cast<unsigned>(gm));
            fmui_cell(u, lx[0], lx[1], y, v, u.c->text);
            fmui_cell(u, lx[1], lx[2], y, g.label, u.c->text, FA_L, FX_DATA);
            fmui_cell(u, lx[2], lx[3], y, money(g.delta_gbp, FM_SHORT | FM_SIGN), g.delta_gbp < 0 ? u.c->bad : u.c->good, FA_R);
            y += FMUI_ROW;
        }
    }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static void m2_paint_sponsors(FmUi& u, const D2D1_RECT_F& c, const Merch2ClubRecord* rec, double rate, const char* sym, uint8_t career_mode) {
    const auto& ctx = g_m2.ctx;
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.47f), rx = mid + 4.f;
    char v[128], m[32];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, m, sizeof(m)); return m; };

    // Contracts the club can place
    const float w = mid - c.left;
    const float cx[5] = { c.left, c.left + floorf(w * 0.36f), c.left + floorf(w * 0.66f), c.left + floorf(w * 0.88f), mid };
    const char* hd[4] = { ru ? "Контракт" : "Contract", ru ? "Спонсор" : "Sponsor", ru ? "Сумма" : "Amount", ru ? "До" : "Until" };
    float y = fmui_columns(u, cx, hd, "llrr", 4, c.top);
    for (int sl = 0; sl < SPON2_SLOT_COUNT; ++sl) {
        D2D1_RECT_F r = fmui_rc(c.left, y, mid, y + 25.f);
        g_m2.rc_spon_slot[sl] = r;
        const bool sel = g_m2.sel_spon_slot == sl, rented = (sl == SP2_SLOT_NAMING && !ctx.stadium_owned);
        const bool nat_cov = (ctx.native_sponsor_mask & static_cast<uint8_t>(1u << sl)) != 0u;
        fmui_row_bg(u, c.left, mid, y, sel, fmui_hot(u, r), 25.f);
        fmui_cell(u, cx[0], cx[1], y, sp2_slot_name(static_cast<uint8_t>(sl), ru), sel ? u.c->value : u.c->text, FA_L, FX_NONE, 1.f, 25.f);
        const Spon2SignedDeal* d = (rec && rec->deals[sl].active) ? &rec->deals[sl] : nullptr;
        if (d) {
            fmui_cell(u, cx[1], cx[2], y, d->partner_name, u.c->value, FA_L, FX_DATA, 1.f, 25.f);
            fmui_cell(u, cx[2], cx[3], y, money(d->annual_fixed_gbp, FM_YEAR), u.c->value, FA_R, FX_NONE, 1.f, 25.f);
            snprintf(v, sizeof(v), "%d", static_cast<int>(d->end_year));
            fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R, FX_NONE, 1.f, 25.f);
        } else if (nat_cov) {
            fmui_cell(u, cx[1], mid, y, ru ? "Базовый контракт клуба" : "Club base contract", u.c->info, FA_L, FX_NONE, 0.85f, 25.f);
        } else {
            fmui_cell(u, cx[1], mid, y, rented ? (ru ? "Стадион в аренде" : "The stadium is rented") : (ru ? "Свободно" : "Vacant"), u.c->text, FA_L, FX_NONE, 0.45f, 25.f);
        }
        fmui_hit(u, r, "slot");
        y += 25.f;
    }

    // Everything the club already receives
    const auto& ck = g_o2.cockpit;
    const float sx[4] = { c.left, c.left + floorf(w * 0.50f), c.left + floorf(w * 0.80f), mid };
    const char* sh[3] = { ru ? "Действующие спонсоры" : "Active Sponsors", ru ? "Сумма" : "Amount", ru ? "До" : "Until" };
    y = fmui_columns(u, sx, sh, "lrr", 3, y + FMUI_GAP);
    if (ck.sponsor_count == 0) { fmui_none(u, c.left, mid, y, ru ? "Нет" : "None"); y += FMUI_ROW; }
    for (int i = 0; i < ck.sponsor_count && y + 2 * FMUI_ROW <= bot + 0.5f; ++i) {
        const auto& s = ck.sponsors[i];
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, sx[0], sx[1], y, o2_sponsor_row_name(s, ru), u.c->text);
        fmui_cell(u, sx[1], sx[2], y, money(s.annual_amt_gbp, FM_YEAR), u.c->value, FA_R);
        snprintf(v, sizeof(v), "%u", static_cast<unsigned>(s.exp_year));
        fmui_cell(u, sx[2], sx[3], y, v, u.c->text, FA_R);
        y += FMUI_ROW;
    }
    if (ck.sponsor_count > 0) {
        fmui_row_bg(u, c.left, mid, y, true);
        fmui_cell(u, sx[0], sx[1], y, ru ? "Итого" : "Total", u.c->value);
        fmui_cell(u, sx[1], sx[2], y, money(ck.total_sponsor_annual_gbp, FM_YEAR), u.c->value, FA_R);
        y += FMUI_ROW;
    }
    if (rec && rec->ledger_count > 0 && y + FMUI_GAP + 20.f + FMUI_ROW <= bot + 0.5f) {
        const float lx[4] = { c.left, c.left + 52.f, mid - 86.f, mid };
        const char* lh[3] = { ru ? "Дата" : "Date", ru ? "Последние операции" : "Recent Operations", ru ? "Сумма" : "Amount" };
        y = fmui_columns(u, lx, lh, "llr", 3, y + FMUI_GAP);
        for (int i = 0; i < rec->ledger_count && y + FMUI_ROW <= bot + 0.5f; ++i) {
            const auto& g = rec->ledger[i];
            int16_t gy = static_cast<int16_t>(era_start_year()); uint8_t gm = 7, gd = 1;
            campus2_abs_day_to_ymd_pure(g.abs_day, &gy, &gm, &gd);
            fmui_row_bg(u, c.left, mid, y);
            snprintf(v, sizeof(v), "%02u.%02u", static_cast<unsigned>(gd), static_cast<unsigned>(gm));
            fmui_cell(u, lx[0], lx[1], y, v, u.c->text);
            fmui_cell(u, lx[1], lx[2], y, g.label, u.c->text, FA_L, FX_DATA);
            fmui_cell(u, lx[2], lx[3], y, money(g.delta_gbp, FM_SHORT | FM_SIGN), g.delta_gbp < 0 ? u.c->bad : u.c->good, FA_R);
            y += FMUI_ROW;
        }
    }
    fmui_fill_rows(u, c.left, mid, y, bot);

    // Offers for the selected contract
    if (g_m2.offers_club_uid != ctx.club_uid || g_m2.offers_slot != g_m2.sel_spon_slot) {
        m2_generate_sponsor_offers_pure(ctx, g_m2.sel_spon_slot, g_m2.offers);
        g_m2.offers_club_uid = ctx.club_uid;
        g_m2.offers_slot     = g_m2.sel_spon_slot;
    }
    const bool rented  = (g_m2.sel_spon_slot == SP2_SLOT_NAMING && !ctx.stadium_owned);
    const bool nat_cov = (ctx.native_sponsor_mask & static_cast<uint8_t>(1u << g_m2.sel_spon_slot)) != 0u;
    const bool can = career_mode != 0u && !rented && !nat_cov && ctx.finance_valid;
    snprintf(v, sizeof(v), "%s - %s", ru ? "Предложения" : "Offers", sp2_slot_name(g_m2.sel_spon_slot, ru));
    y = fmui_heading(u, rx, c.right, c.top, v);
    const char* rf = ru ? "Обновить" : "Refresh";
    float fw = fmui_text_width(u, rf, FF_12) + 16.f;
    g_m2.rc_spon_regen = fmui_rc(c.right - fw, c.top, c.right, c.top + 19.f);
    fmui_flat(u, g_m2.rc_spon_regen, rf, false);
    const char* sign = ru ? "Подписать" : "Sign Deal";
    const float sb = fmui_button_width(u, sign) + 10.f;
    for (int i = 0; i < SPON2_OFFER_COUNT; ++i) {
        const auto& of = g_m2.offers[i];
        fmui_row_bg(u, rx, c.right, y, false, false, 25.f);
        fmui_cell(u, rx, c.right - sb - 6.f, y, of.partner_name, u.c->value, FA_L, FX_DATA, 1.f, 25.f);
        g_m2.rc_spon_sign[i] = fmui_rc(c.right - sb, y + 1.f, c.right, y + 24.f);
        fmui_button(u, g_m2.rc_spon_sign[i], sign, can);
        y += 25.f;
        y = fmui_prop(u, rx, c.right, y, ru ? "Сумма" : "Amount", money(of.annual_fixed_gbp, FM_YEAR));
        y = fmui_prop(u, rx, c.right, y, ru ? "Бонус за результаты" : "Bonus for Results", of.kpi_bonus_gbp > 0 ? money(of.kpi_bonus_gbp, FM_SHORT) : (ru ? "Нет" : "None"));
        snprintf(v, sizeof(v), ru ? (of.years == 1 ? "1 год" : (of.years < 5 ? "%d года" : "%d лет")) : (of.years == 1 ? "1 year" : "%d years"), of.years);
        y = fmui_prop(u, rx, c.right, y, ru ? "Срок" : "Length", v);
        fmui_row_bg(u, rx, c.right, y);
        fmui_cell(u, rx, c.right, y, ru ? of.kpi_desc_ru : of.kpi_desc_en, u.c->text, FA_L, FX_NONE, 0.65f);
        y += FMUI_ROW + FMUI_GAP;
    }
    const char* note = rented ? (ru ? "Название арендованного стадиона продать нельзя." : "The name of a rented stadium cannot be sold.")
                     : nat_cov ? (ru ? "По этому направлению уже действует базовый контракт клуба." : "The club already has an active base contract for this slot.")
                     : career_mode == 0u ? (ru ? "Совет сам подписывает свободные контракты по ходу сезона." : "The board agrees vacant sponsorship deals over the season.")
                     : g_m2.sel_spon_slot == SP2_SLOT_NAMING ? (ru ? "Болельщикам не понравится новое название стадиона." : "Supporters will not like a new stadium name.") : nullptr;
    if (note) { fmui_row_bg(u, rx, c.right, y); fmui_cell(u, rx, c.right, y, note, nat_cov ? u.c->info : u.c->alert); y += FMUI_ROW; }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static inline void m2_paint_docked_screen(
    ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, DofD2DTextCache& tx,
    const DofThemePalette& /*pal*/, float fw, float fh, bool ru, double mrate, const char* msym,
    const wchar_t* game_base_dir, uint8_t career_mode) {
    FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
    const Merch2ClubRecord* rec = m2_find_or_create_club_pure(g_m2.store, g_m2.ctx.club_uid, false);
    const D2D1_RECT_F none = fmui_rc(0.f, 0.f, 0.f, 0.f);
    for (auto& r : g_m2.rc_cat_btn) r = none;
    for (auto& r : g_m2.rc_run_btn) r = none;
    for (auto& r : g_m2.rc_price_btn) r = none;
    for (auto& r : g_m2.rc_retire_line) r = none;
    for (auto& r : g_m2.rc_spon_slot) r = none;
    for (auto& r : g_m2.rc_spon_sign) r = none;
    g_m2.rc_preset_btn = g_m2.rc_launch_btn = g_m2.rc_spon_regen = g_m2.rc_star_player = none;

    const char* names[2] = { ru ? "Атрибутика" : "Merchandise", ru ? "Спонсоры" : "Sponsors" };
    const uint8_t tab = g_m2.sub_tab ? 1u : 0u;
    char title[96];
    snprintf(title, sizeof(title), "%s - %s", ru ? "Мерч и спонсоры" : "Merch & Sponsors", names[tab]);
    D2D1_RECT_F c = fmui_screen(u, title);
    fmui_back(u, &g_m2.rc_close);
    fmui_tabs(u, names, 2, tab, g_m2.rc_sub_tabs);
    if (tab == 0u) m2_paint_merchandise(u, c, rec, mrate, msym, game_base_dir);
    else           m2_paint_sponsors(u, c, rec, mrate, msym, career_mode);
    fmui_status(u, ru ? g_m2.status_ru : g_m2.status_en);
    fmui_end(u);
}
