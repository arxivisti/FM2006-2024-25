#pragma once
// Clean modular implementation of:
//   - Module 11: World Domestic Leagues & Cups (D1, D2 + promo/releg, 4/8/16-team Cups)
//   - Module 12: Continental Cup Expansion (AFC, CAF, CONCACAF, OFC, UEFA, CONMEBOL)
// Included inside fm2006_speedup.cpp after helper & Module 10 definitions.

static inline void wl_doy_to_md(uint16_t year, uint16_t doy0, uint8_t* out_m, uint8_t* out_d) {
    const bool leap = ((year % 4u) == 0u && ((year % 100u) != 0u || (year % 400u) == 0u));
    const uint8_t md[12] = { 31u, static_cast<uint8_t>(leap ? 29u : 28u), 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u };
    uint16_t r = doy0;
    for (uint8_t m = 0; m < 12u; ++m) {
        if (r < md[m]) { if (out_m) *out_m = static_cast<uint8_t>(m + 1u); if (out_d) *out_d = static_cast<uint8_t>(r + 1u); return; }
        r = static_cast<uint16_t>(r - md[m]);
    }
    if (out_m) *out_m = 12u;
    if (out_d) *out_d = 31u;
}

static inline uint8_t wl_doy_to_month1(uint16_t doy0) {
    static const uint16_t kCum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    for (int m = 11; m >= 0; --m) {
        if (doy0 >= kCum[m]) return static_cast<uint8_t>(m + 1);
    }
    return 1u;
}

static const WorldLeagueEntry* find_wl_by_nat(uint32_t nat_uid) {
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        if (g_world_leagues[i].nat_uid == nat_uid) return &g_world_leagues[i];
    }
    return nullptr;
}

static const WorldLeagueEntry* find_wl_by_comp(uint32_t comp_uid, bool* out_is_d2 = nullptr, bool* out_is_d3 = nullptr) {
    if (out_is_d2) *out_is_d2 = false;
    if (out_is_d3) *out_is_d3 = false;
    if (!comp_uid) return nullptr;
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        if (g_world_leagues[i].d1_uid == comp_uid) return &g_world_leagues[i];
        if (g_world_leagues[i].d2_uid == comp_uid) {
            if (out_is_d2) *out_is_d2 = true;
            return &g_world_leagues[i];
        }
        if (g_world_leagues[i].d3_uid != 0u && g_world_leagues[i].d3_uid == comp_uid) {
            if (out_is_d3) *out_is_d3 = true;
            return &g_world_leagues[i];
        }
        if (g_world_leagues[i].cup_uid == comp_uid) return &g_world_leagues[i];
    }
    return nullptr;
}

// Pure unit-testable helper: resolve tier (0=D1, 1=D2, 2=D3), promo/releg counts, tie-breaker
// mode (0=GD->GF, 1=H2H->GD->GF), sub quota (5-in-3), and tier-scaled cup winner prize.
struct WorldTierRulesSummary {
    uint8_t tier;
    uint8_t team_cnt;
    uint8_t meetings;
    uint8_t promo_up;
    uint8_t releg_down;
    uint8_t tie_first_code;  // 0=GD, 3=H2H (binary-verified from ESP/ITA)
    uint8_t subs_allowed;    // 5 (synced with 5-in-3 +1 ET)
    uint8_t cal_profile;     // 0=Aug-May std, 1=Winter-Break, 2=Warm/No-Snow
    uint8_t foreign_lim;
    uint8_t yellow_ban;
    uint8_t rules_src;       // 1=FM24 explicit, 0=Clean Standard Fallback
    int32_t cup_final_win_prize;
};

static inline int32_t wl_cup_prize_scale_pure(uint8_t prize_tier, int32_t base_prize) {
    switch (prize_tier) {
        case 4u: return base_prize * 3;
        case 3u: return base_prize;
        case 2u: return (base_prize * 4) / 10;
        default: return (base_prize * 15) / 100;
    }
}

static inline WorldTierRulesSummary wl_compute_tier_rules_pure(const WorldLeagueEntry& e, uint8_t tier) {
    WorldTierRulesSummary r{};
    r.tier           = tier;
    bool has_d2      = (e.d2_uid != 0u && e.d2_cnt >= 6u);
    bool has_d3      = (has_d2 && e.d3_uid != 0u && e.d3_cnt >= 6u);
    uint8_t r12      = has_d2 ? ((e.d1_cnt >= 10u && e.d2_cnt >= 10u) ? 2u : 1u) : 0u;
    uint8_t r23      = has_d3 ? ((e.d2_cnt >= 10u && e.d3_cnt >= 10u) ? 2u : 1u) : 0u;
    if (tier == 0u) {
        r.team_cnt   = e.d1_cnt;
        r.meetings   = (e.d1_meets == 4u) ? 4u : 2u;
        r.promo_up   = 0u;
        r.releg_down = r12;
    } else if (tier == 1u) {
        r.team_cnt   = e.d2_cnt;
        r.meetings   = (e.d2_meets == 4u) ? 4u : 2u;
        r.promo_up   = r12;
        r.releg_down = r23;
    } else {
        r.team_cnt   = e.d3_cnt;
        r.meetings   = (e.d3_meets == 4u) ? 4u : 2u;
        r.promo_up   = r23;
        r.releg_down = 0u;
    }
    r.tie_first_code      = (e.tie_mode == 1u) ? 3u : 0u;
    r.subs_allowed        = 5u;
    r.cal_profile         = e.cal_profile;
    r.foreign_lim         = e.foreign_lim;
    r.yellow_ban          = (e.yellow_ban >= 3u && e.yellow_ban <= 10u) ? e.yellow_ban : 5u;
    r.rules_src           = e.rules_src;
    r.cup_final_win_prize = wl_cup_prize_scale_pure(e.prize_tier, 100000);
    return r;
}

static const char g_code_scg[] = "SCG";
static const char g_code_swi[] = "SWI";
static const char g_code_mne[] = "MNE";
static const char g_code_kos[] = "KOS";
static const char g_code_gib[] = "GIB";
static const char g_code_sin[] = "SIN";
static const char g_code_rom[] = "ROM";
static const char g_code_cze[] = "CZE";
static const char g_code_jpx[] = "JPX";

static constexpr int CUSTOM_3LET_SLOT_COUNT = 9;

static int custom_3let_slot_idx(uint32_t uid, const char** out_code) {
    switch (uid) {
        case 802u:      if (out_code) *out_code = g_code_scg; return 0; // Serbia (SRB -> stock SCG)
        case 798u:      if (out_code) *out_code = g_code_swi; return 1; // Switzerland (SUI -> stock SWI)
        case 68002127u: if (out_code) *out_code = g_code_mne; return 2; // Montenegro
        case 68002128u: if (out_code) *out_code = g_code_kos; return 3; // Kosovo
        case 68002129u: if (out_code) *out_code = g_code_gib; return 4; // Gibraltar
        case 134u:      if (out_code) *out_code = g_code_sin; return 5; // Singapore (2024 ISO SGP -> stock SIN)
        case 790u:      if (out_code) *out_code = g_code_rom; return 6; // Romania (2024 ISO ROU -> stock ROM)
        case 763u:      if (out_code) *out_code = g_code_cze; return 7; // Czechia (protects Spanish lang_id=19 CHE -> stock CZE)
        case 116u:      if (out_code) *out_code = g_code_jpx; return 8; // Japan (as_prefix=1 only: bypasses dead SI jpn_* stub -> world_leagues_mod)
        default:        if (out_code) *out_code = nullptr;    return -1;
    }
}

static const char* __stdcall lookup_custom_3let_code(uint32_t uid) {
    const char* code = nullptr;
    custom_3let_slot_idx(uid, &code);
    return code;
}

using NationGet3LetFn = void* (__thiscall*)(void* nat, uint8_t as_prefix);
static NationGet3LetFn g_orig_nation_get_3let = nullptr;

#pragma pack(push, 1)
struct StaticSiStringData {
    uint16_t       ref_cnt;
    uint16_t       pool_idx;
    uint16_t       len;
    uint16_t       cap;
    const wchar_t* wbuf;
};
struct StaticSiString {
    uint32_t            vtbl0;
    uint32_t            vtbl4;
    StaticSiStringData* data;
    uint32_t            pad;
};
#pragma pack(pop)

alignas(4) static StaticSiString     g_custom_3let_fmstr[CUSTOM_3LET_SLOT_COUNT]      = {};
alignas(4) static StaticSiStringData g_custom_3let_sdata[CUSTOM_3LET_SLOT_COUNT]      = {};
alignas(2) static wchar_t            g_custom_3let_wbuf[CUSTOM_3LET_SLOT_COUNT][4]    = {};
static bool                          g_custom_3let_fmstr_init[CUSTOM_3LET_SLOT_COUNT] = {false};

static bool verify_custom_fmstr_valid(const StaticSiString* s) {
    if (!s || !is_plausible_ptr(s->data)) return false;
    uint16_t len = s->data->len;
    const wchar_t* wb = s->data->wbuf;
    return len == 3 && is_plausible_ptr(const_cast<wchar_t*>(wb)) && wb[0] != 0;
}

static void* __fastcall hook_nation_get_3let(void* nat, void* /*edx*/, uint8_t as_prefix) {
    if (as_prefix != 0 && is_plausible_ptr(nat)) {
        uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
        const char* code = nullptr;
        int slot = custom_3let_slot_idx(uid, &code);
        if (slot >= 0 && slot < CUSTOM_3LET_SLOT_COUNT && code) {
            if (!g_custom_3let_fmstr_init[slot] || !verify_custom_fmstr_valid(&g_custom_3let_fmstr[slot])) {
                // Build immortal UTF-16 StaticSiString directly (avoids VA_FM_STR_CTOR_CSTR pool/layout mismatch
                // that previously dropped SWI(798) and KOS(68002128) on some launches).
                memset(&g_custom_3let_fmstr[slot], 0, sizeof(StaticSiString));
                g_custom_3let_wbuf[slot][0] = static_cast<wchar_t>(static_cast<uint8_t>(code[0]));
                g_custom_3let_wbuf[slot][1] = static_cast<wchar_t>(static_cast<uint8_t>(code[1]));
                g_custom_3let_wbuf[slot][2] = static_cast<wchar_t>(static_cast<uint8_t>(code[2]));
                g_custom_3let_wbuf[slot][3] = 0;
                g_custom_3let_sdata[slot].ref_cnt  = 0xFFFFu; // immortal constant literal (never freed)
                g_custom_3let_sdata[slot].pool_idx = 0u;
                g_custom_3let_sdata[slot].len      = 3u;
                g_custom_3let_sdata[slot].cap      = 4u;
                g_custom_3let_sdata[slot].wbuf     = g_custom_3let_wbuf[slot];
                g_custom_3let_fmstr[slot].vtbl0    = static_cast<uint32_t>(VA_SI_STR_VTBL0);
                g_custom_3let_fmstr[slot].vtbl4    = static_cast<uint32_t>(VA_SI_STR_VTBL4);
                g_custom_3let_fmstr[slot].data     = &g_custom_3let_sdata[slot];
                g_custom_3let_fmstr_init[slot]     = true;
            }
            return &g_custom_3let_fmstr[slot];
        }
    }
    return g_orig_nation_get_3let ? g_orig_nation_get_3let(nat, as_prefix) : nullptr;
}

static bool g_no_world_leagues = false;
static bool g_no_cont_cups     = false;

struct RttiVtable {
    uint32_t rtti_col;    // MSVC RTTI CompleteObjectLocator* at vtable[-1] (VA - 4)
    void*    funcs[0xC0]; // primary virtual function slots starting at [0]
};
static_assert(sizeof(RttiVtable) == 4 + 0xC0 * 4, "RttiVtable layout mismatch");

static const WorldLeagueEntry* g_cur_wl_entry = nullptr;
static RttiVtable g_comp_d1_vt_wrap  = {};
static RttiVtable g_comp_d2_vt_wrap  = {};
static RttiVtable g_comp_d3_vt_wrap  = {};
static RttiVtable g_comp_cup_vt_wrap = {};
static bool       g_wl_vt_init       = false;

using RgHasPrefixFn   = bool  (__thiscall*)(void* this_p18, void* fm_str);
using RgLookupFn      = void* (__thiscall*)(void* rg, const char* suffix);
using RgmBuildListFn     = bool (__thiscall*)(void* rgm, uint8_t reload);
using RgmLoadFn          = bool (__thiscall*)(void* rgm, void* file_stream);
using UiFillCountriesFn  = void (__thiscall*)(void* ui, void* arg);
using UiInitNationsFn    = bool (__thiscall*)(void* ui, uint32_t flag);
using DbArrGetAtFn    = void* (__thiscall*)(void* arr, int32_t idx);
using RgsCtorFn       = void* (__thiscall*)(void* rgs);
using RgsSetDateFn    = void  (__thiscall*)(void* rgs, uint32_t day, uint32_t mon0);
using RgsAddDivFn     = void  (__thiscall*)(void* rgs, uint32_t div_uid, int32_t lvl, uint8_t flg);
using RgsSetU32Fn     = void  (__thiscall*)(void* rgs, uint32_t val);
using XferWinFn       = void* (__thiscall*)(void* xfer, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);
using ValCheckMinFn   = bool  (__thiscall*)(void* val, uint32_t uid, uint32_t z0, uint32_t min_cnt, int32_t neg1, uint32_t z1);
using CompAlloc190Fn  = void* (__cdecl*)(uint32_t sz);
using CompBaseCtorFn  = void* (__thiscall*)(void* comp, uint32_t uid, uint32_t idx, int32_t lvl);
using CompInitFlagsFn = void  (__thiscall*)(void* comp, uint8_t flg);
using RgAddCompFn     = void  (__thiscall*)(void* rg, void* comp);
using SchedCtorDtorFn = void* (__thiscall*)(void* sched);
using LssCtorFn       = void* (__thiscall*)(void* lss);
using LsCtorFn        = void* (__thiscall*)(void* ls, uint32_t yr, void* comp, void* lss);
using LssLinkDivFn    = void  (__thiscall*)(void* lss, uint32_t comp_uid, uint32_t spots, int32_t neg1);
using LssDatesFn      = void  (__thiscall*)(void* sched, uint32_t, uint32_t, uint32_t, uint32_t);
using LssMeetFn       = void  (__thiscall*)(void* sched, uint8_t meetings);
using LssEvDateFn     = void  (__thiscall*)(void* sched, int32_t, int32_t);
using LssWinterBrkFn  = void  (__thiscall*)(void* sched, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);
using LsAddMdFn       = void  (__thiscall*)(void* ls, int32_t, int32_t, int32_t, int32_t, int32_t);
using LsCommitFn      = void  (__thiscall*)(void* ls, void* sched);
using LssFinFn        = void* (__thiscall*)(void* lss);
using LsDtorFn        = void  (__thiscall*)(void* ls_p8);
using CollectTeamsFn  = void  (__cdecl*)(uint32_t comp_uid, void* vec, int32_t max_t, uint32_t z0, uint8_t f1);
using PickNatTeamsFn  = void  (__cdecl*)(int32_t neg1, void* vec, int32_t cnt, uint32_t nat_uid, int32_t one, int32_t neg1b, uint8_t flg);
using DedupVecFn      = void  (__thiscall*)(void* vec);
using CupAssignRndFn  = void  (__cdecl*)(void* vec, void* rounds_buf);
using CupStageCtorFn  = void* (__thiscall*)(void* stg, int32_t, void* vec, void* rounds, int32_t);
using CompAttachStgFn = void  (__thiscall*)(void* comp, void* stg, uint8_t one);
using CssCtorFn       = void* (__thiscall*)(void* css);
using CsCtorFn        = void* (__thiscall*)(void* cs, uint32_t yr, void* comp, void* css);
using CsSetRndFn      = void  (__thiscall*)(void* cs, int32_t rnd);
using CsFirstRndFn    = void  (__thiscall*)(void* cs, int32_t, int32_t, int32_t, int32_t, int32_t);
using CsLinkRndFn     = void  (__thiscall*)(void* cs, int32_t, int32_t, int32_t);
using CsRndRulesFn    = void  (__thiscall*)(void* cs, int32_t, int32_t, int32_t, int32_t);
using CsRndDateFn     = void  (__thiscall*)(void* cs, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);
using CsRndPrizeFn    = void  (__thiscall*)(void* cs, int32_t, int32_t, int32_t);
using CsZeroFn        = void  (__thiscall*)(void* cs);

static RgHasPrefixFn  g_orig_has_prefix      = nullptr;
static RgHasPrefixFn  g_orig_cfee_has_prefix = nullptr;
static RgLookupFn     g_orig_rg_lookup       = nullptr;
static RgmBuildListFn     g_orig_rgm_build_list     = nullptr;
static RgmLoadFn          g_orig_rgm_load           = nullptr;
static UiFillCountriesFn  g_orig_ui_fill_countries  = nullptr;

static void reset_on_rgm_load_enter();
static void on_rgm_load_success();

struct NonStock3LetCacheItem {
    wchar_t  chars[4];
    uint32_t nat_uid;
};
static NonStock3LetCacheItem g_nonstock_3let[WORLD_LEAGUE_COUNT];
static uint32_t g_nonstock_3let_cnt        = 0;
static bool     g_nonstock_3let_init       = false;
static uint8_t  g_wl_classic_flags[WORLD_LEAGUE_COUNT]  = {};
static uint8_t  g_wl_classic_d1_cnt[WORLD_LEAGUE_COUNT] = {};
static uint8_t  g_wl_classic_d2_cnt[WORLD_LEAGUE_COUNT] = {};
static uint8_t  g_wl_classic_d3_cnt[WORLD_LEAGUE_COUNT] = {};
static bool     g_wl_classic_flags_init    = false;

static void wl_reset_nonstock_3let_cache() {
    g_nonstock_3let_init    = false;
    g_wl_classic_flags_init = false;
    memset(g_wl_classic_d1_cnt, 0, sizeof(g_wl_classic_d1_cnt));
    memset(g_wl_classic_d2_cnt, 0, sizeof(g_wl_classic_d2_cnt));
    memset(g_wl_classic_d3_cnt, 0, sizeof(g_wl_classic_d3_cnt));
}

static void wl_ensure_classic_db_flags() {
    if (g_wl_classic_flags_init || era_is_modern_formats()) return;
    memset(g_wl_classic_flags, 0, sizeof(g_wl_classic_flags));
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(comp_db) || !is_plausible_ptr(team_db) ||
        !is_plausible_ptr(team_db->arr) || !is_plausible_ptr(team_db->arr->data)) {
        return;
    }
    uint16_t d1_cnt[WORLD_LEAGUE_COUNT] = {};
    uint16_t d2_cnt[WORLD_LEAGUE_COUNT] = {};
    uint16_t d3_cnt[WORLD_LEAGUE_COUNT] = {};
    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    for (int32_t i = 0; i < t_cnt && t_cnt <= 500000; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb) || tb[0x40] != 0 || *reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;
        void* div_ptr = *reinterpret_cast<void**>(tb + 0x54);
        if (!is_plausible_ptr(div_ptr)) continue;
        uint32_t duid = static_cast<uint32_t>(call_get_uid(div_ptr));
        if (duid == 0u) continue;
        for (uint32_t k = 0; k < WORLD_LEAGUE_COUNT; ++k) {
            const WorldLeagueEntry& e = g_world_leagues[k];
            if (e.is_stock != 0) continue;
            if (e.d1_uid == duid)      { ++d1_cnt[k]; break; }
            else if (e.d2_uid == duid) { ++d2_cnt[k]; break; }
            else if (e.d3_uid == duid) { ++d3_cnt[k]; break; }
        }
    }
    uint32_t ready_n = 0u;
    for (uint32_t k = 0; k < WORLD_LEAGUE_COUNT; ++k) {
        const WorldLeagueEntry& e = g_world_leagues[k];
        if (e.is_stock != 0 || e.d1_uid == 0u) continue;
        // Skip only nations that are historically dormant at start_year (MNE <2006, GIB <2013, KOS <2016)
        if ((e.nat_uid == 68002127u && g_era.start_year <= 2005u) ||
            (e.nat_uid == 68002129u && g_era.start_year <= 2012u) ||
            (e.nat_uid == 68002128u && g_era.start_year <= 2015u)) continue;
        uint8_t fl = 0u;
        if (d1_cnt[k] >= 6u && is_plausible_ptr(hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.d1_uid)))) {
            fl |= 0x01u;
            g_wl_classic_d1_cnt[k] = static_cast<uint8_t>(d1_cnt[k] > 32u ? 32u : d1_cnt[k]);
            ++ready_n;
            if (e.d2_uid != 0u && d2_cnt[k] >= 6u &&
                is_plausible_ptr(hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.d2_uid)))) {
                fl |= 0x02u;
                g_wl_classic_d2_cnt[k] = static_cast<uint8_t>(d2_cnt[k] > 32u ? 32u : d2_cnt[k]);
                if (e.d3_uid != 0u && d3_cnt[k] >= 6u &&
                    is_plausible_ptr(hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.d3_uid)))) {
                    fl |= 0x04u;
                    g_wl_classic_d3_cnt[k] = static_cast<uint8_t>(d3_cnt[k] > 32u ? 32u : d3_cnt[k]);
                }
            }
            if (e.cup_uid != 0u &&
                is_plausible_ptr(hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.cup_uid)))) {
                fl |= 0x08u;
            }
        }
        g_wl_classic_flags[k] = fl;
    }
    g_wl_classic_flags_init = true;
    log_newgame_diag("WL_CLASSIC_DB_AUDIT: unlocked %u verified non-stock nations for classic era (%s)",
                     ready_n, g_era.profile_id);
}

static inline uint8_t wl_get_classic_flags_for(const WorldLeagueEntry* e) {
    if (!e) return 0u;
    if (era_is_modern_formats()) return 0x0Fu;
    wl_ensure_classic_db_flags();
    uint32_t idx = static_cast<uint32_t>(e - g_world_leagues);
    return (idx < WORLD_LEAGUE_COUNT) ? g_wl_classic_flags[idx] : 0u;
}

static inline bool wl_entry_is_supported_in_current_db(const WorldLeagueEntry* e) {
    if (!e || e->is_stock != 0 || e->d1_uid == 0u) return false;
    if (era_is_modern_formats()) return true;
    return (wl_get_classic_flags_for(e) & 0x01u) != 0u;
}
static uint32_t g_rg_u8_patches_applied    = 0;
static uint32_t g_cfee_nonstock_hits       = 0;
static uint32_t g_has_prefix_nonstock_hits = 0;
static uint32_t g_rg_lookup_settings_hits  = 0;
static uint32_t g_rg_lookup_comps_hits     = 0;
static uint8_t  g_gib_cfee = 0, g_gib_pref = 0, g_gib_set = 0, g_gib_comp = 0;
static uint8_t  g_kaz_cfee = 0, g_kaz_pref = 0, g_kaz_set = 0, g_kaz_comp = 0;

struct StepArrVec {
    uint32_t vt;
    void**   data;
    uint32_t count; // +0x08 (low 16 bits used by engine; +0x0A must be zeroed)
    uint32_t cap;   // +0x0C (low 16 bits used by 0x005583D3: mov ax, word ptr [esi+0x0C])
    void init() {
        vt = 0x00EB4ECCu;
        data = nullptr;
        count = 0;
        cap = 0;
    }
    void destroy() {
        if (data) {
            reinterpret_cast<void (__cdecl*)(void*)>(0x00D7E088u)(data);
            data = nullptr;
        }
        count = 0;
        cap = 0;
    }
};
static_assert(sizeof(StepArrVec) == 16, "StepArrVec must be 16 bytes");

static void* __cdecl wl_get_settings() {
    const WorldLeagueEntry* e = g_cur_wl_entry;
    uint8_t* rgs = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x58));
    if (!rgs || !e) return nullptr;
    reinterpret_cast<RgsCtorFn>(VA_RGS_CTOR)(rgs);

    reinterpret_cast<RgsSetDateFn>(VA_RGS_SET_START_DATE)(rgs, 20, 5);
    reinterpret_cast<RgsAddDivFn>(VA_RGS_ADD_DIV)(rgs, e->d1_uid, 0, 0);
    uint8_t cfl = wl_get_classic_flags_for(e);
    bool has_d2 = (e->d2_uid != 0 && e->d2_cnt >= 6 && (cfl & 0x02u) != 0u);
    bool has_d3 = (has_d2 && e->d3_uid != 0 && e->d3_cnt >= 6 && (cfl & 0x04u) != 0u);
    if (has_d2) {
        reinterpret_cast<RgsAddDivFn>(VA_RGS_ADD_DIV)(rgs, e->d2_uid, 1, 0);
    }
    if (has_d3) {
        reinterpret_cast<RgsAddDivFn>(VA_RGS_ADD_DIV)(rgs, e->d3_uid, 2, 0);
    }

    uint8_t max_lvl = has_d3 ? 2u : (has_d2 ? 1u : 0u);
    rgs[0x09] = max_lvl;
    rgs[0x0A] = max_lvl;
    *reinterpret_cast<uint16_t*>(rgs + 0x12) = 0x78A;
    *reinterpret_cast<uint16_t*>(rgs + 0x14) = 0x596;
    rgs[0x18] = 0x42;

    reinterpret_cast<RgsSetU32Fn>(VA_RGS_SET_N1)(rgs, 2);
    reinterpret_cast<RgsSetU32Fn>(VA_RGS_SET_N2)(rgs, has_d2 ? 1 : 2);

    uint8_t* xfer = *reinterpret_cast<uint8_t**>(rgs + 0x34);
    if (is_plausible_ptr(xfer)) {
        xfer[0] = 9;
        uint8_t* w1 = reinterpret_cast<uint8_t*>(
            reinterpret_cast<XferWinFn>(VA_XFER_WIN_A)(xfer, 0, 0, 24, 13, 0, 1));
        if (is_plausible_ptr(w1)) {
            w1[0x10] = 3; w1[0x15] = 20; w1[0x16] = 7; w1[0x17] = 10; w1[0x18] = 4;
            *reinterpret_cast<uint16_t*>(w1 + 0x12) = 0x76C;
        }
        uint8_t* w2 = reinterpret_cast<uint8_t*>(
            reinterpret_cast<XferWinFn>(VA_XFER_WIN_B)(xfer, 1, 24, 13, 0, 0, 4));
        if (is_plausible_ptr(w2)) {
            w2[0x10] = 7; w2[0x15] = 20; w2[0x16] = 7; w2[0x17] = 10; w2[0x18] = 4;
            *reinterpret_cast<uint16_t*>(w2 + 0x12) = 0x4B0;
        }
    }
    return rgs;
}

static void __cdecl wl_get_min_div_teams(uint32_t /*max_lvl*/, void* validator) {
    const WorldLeagueEntry* e = g_cur_wl_entry;
    if (!is_plausible_ptr(validator) || !e) return;
    auto check = reinterpret_cast<ValCheckMinFn>(VA_VAL_CHECK_MIN);
    uint8_t cfl = wl_get_classic_flags_for(e);
    check(validator, e->d1_uid, 0, (e->d1_cnt >= 6) ? 6u : 4u, -1, 0);
    if (e->d2_uid != 0 && e->d2_cnt >= 6 && (cfl & 0x02u) != 0u) {
        check(validator, e->d2_uid, 0, 6u, -1, 0);
    }
    if (e->d2_uid != 0 && e->d2_cnt >= 6 && (cfl & 0x02u) != 0u &&
        e->d3_uid != 0 && e->d3_cnt >= 6 && (cfl & 0x04u) != 0u) {
        check(validator, e->d3_uid, 0, 6u, -1, 0);
    }
    // Note: Do NOT check e->cup_uid via VA_VAL_CHECK_MIN! Domestic cups have 0 clubs assigned
    // via team.division_rid in server_db.dat (cup participants are drawn dynamically at season start),
    // so checking cup_uid sets validator[0x28]=1 -> rg[0x58]=1 (inactive), hiding all nations in UI!
    uint8_t failed = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(validator) + 0x28);
    if (failed != 0) {
        log_newgame_diag("WARN wl_get_min_div_teams failed: nat_uid=%u d1=%u (cnt=%u) d2=%u (cnt=%u) d3=%u (cnt=%u)",
                         e->nat_uid, e->d1_uid, e->d1_cnt, e->d2_uid, e->d2_cnt, e->d3_uid, e->d3_cnt);
    }
}

struct LeagueStageBuildArg {
    void*     comp;
    uint8_t   is_backup;
    uint16_t* p_team_cnt;
    void*     out_lss;
};

static uint8_t calc_d1_d2_parity_releg(uint8_t d1_cnt, uint8_t d2_cnt);
static void    maybe_swap_lowest_div_with_inactive(void* comp, const WorldLeagueEntry* e);

static void __cdecl build_league_stage_settings_inner(void* raw_arg) {
    auto* a = reinterpret_cast<LeagueStageBuildArg*>(raw_arg);
    a->out_lss = nullptr;
    if (!is_plausible_ptr(a->comp) || a->is_backup != 0 || !is_plausible_ptr(a->p_team_cnt)) return;

    int32_t comp_uid = call_get_uid(a->comp);
    bool is_d2 = false, is_d3 = false;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(comp_uid), &is_d2, &is_d3);
    if (!e) return;

    uint8_t cfl = wl_get_classic_flags_for(e);
    uint32_t e_idx = static_cast<uint32_t>(e - g_world_leagues);
    uint8_t eff_d1_cnt = (!era_is_modern_formats() && e_idx < WORLD_LEAGUE_COUNT && g_wl_classic_d1_cnt[e_idx] >= 6u)
        ? g_wl_classic_d1_cnt[e_idx] : e->d1_cnt;
    uint8_t eff_d2_cnt = (!era_is_modern_formats() && e_idx < WORLD_LEAGUE_COUNT && g_wl_classic_d2_cnt[e_idx] >= 6u)
        ? g_wl_classic_d2_cnt[e_idx] : e->d2_cnt;
    uint8_t eff_d3_cnt = (!era_is_modern_formats() && e_idx < WORLD_LEAGUE_COUNT && g_wl_classic_d3_cnt[e_idx] >= 6u)
        ? g_wl_classic_d3_cnt[e_idx] : e->d3_cnt;

    uint16_t default_cnt = is_d3 ? eff_d3_cnt : (is_d2 ? eff_d2_cnt : eff_d1_cnt);
    if (default_cnt < 4) default_cnt = 10;
    if (*a->p_team_cnt == 0xFFFFu) *a->p_team_cnt = default_cnt;

    uint8_t sched[64];
    uint8_t ls[64];
    memset(sched, 0, sizeof(sched));
    memset(ls, 0, sizeof(ls));

    reinterpret_cast<SchedCtorDtorFn>(VA_SCHED_CTOR)(sched);
    uint8_t* lss = reinterpret_cast<uint8_t*>(
        reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0xA8));
    if (!lss) {
        reinterpret_cast<SchedCtorDtorFn>(VA_SCHED_DTOR)(sched);
        return;
    }
    reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss);
    reinterpret_cast<LsCtorFn>(VA_LS_CTOR)(ls, 2000u, a->comp, lss);

    void* tie_vec = lss + 0x1C;
    using TieVecFn = void (__thiscall*)(void*, int32_t);
    if (e->tie_mode == 1u) {
        // Binary-verified FM 2006 Head-to-Head (3) -> GD (0) -> GF (1) (matches ESP LaLiga & ITA Serie A)
        reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 3);
    }
    reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 0);
    reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 1);

    uint8_t meetings = is_d3 ? e->d3_meets : (is_d2 ? e->d2_meets : e->d1_meets);
    if (!era_is_modern_formats()) {
        meetings = (*a->p_team_cnt <= 9u) ? 4u : 2u;
    }
    if (meetings != 2 && meetings != 4) meetings = 2;

    bool has_active_d2 = (e->d2_uid != 0 && eff_d2_cnt >= 6 && (cfl & 0x02u) != 0u);
    bool has_active_d3 = (has_active_d2 && e->d3_uid != 0 && eff_d3_cnt >= 6 && (cfl & 0x04u) != 0u);
    uint8_t d1_d2_releg = 0;
    if (has_active_d2) {
        d1_d2_releg = (!g_no_balanced_releg && e->is_stock == 0)
            ? calc_d1_d2_parity_releg(eff_d1_cnt, eff_d2_cnt)
            : e->releg_cnt;
    }
    uint8_t d2_d3_releg = 0;
    if (has_active_d3) {
        d2_d3_releg = (!g_no_balanced_releg && e->is_stock == 0)
            ? calc_d1_d2_parity_releg(eff_d2_cnt, eff_d3_cnt)
            : e->releg23_cnt;
    }

    uint8_t promo_spots = is_d3 ? d2_d3_releg : (is_d2 ? d1_d2_releg : 0u);
    uint8_t releg_spots = is_d3 ? 0u : (is_d2 ? d2_d3_releg : d1_d2_releg);

    *reinterpret_cast<uint32_t*>(lss + 0x04) = 0;
    *reinterpret_cast<uint16_t*>(lss + 0x08) = 0;
    lss[0x0A] = meetings;
    lss[0x0B] = static_cast<uint8_t>(*a->p_team_cnt);
    *reinterpret_cast<uint16_t*>(lss + 0x0C) = (is_d2 || is_d3) ? 3u : 1u;
    lss[0x11] = promo_spots;
    lss[0x12] = promo_spots;
    lss[0x13] = 0;
    lss[0x14] = releg_spots;
    lss[0x15] = era_is_modern_subs() ? 5u : 3u; // Respects classic 3 subs (<2020-05-01) vs modern 5-in-3!
    lss[0x18] = 1;
    lss[0x2C] = 2;
    lss[0x2D] = (is_d2 || is_d3) ? 0 : 2;
    lss[0x2E] = 0;

    if (is_d3 && e->d2_uid != 0 && d2_d3_releg > 0) {
        reinterpret_cast<LssLinkDivFn>(VA_LSS_ADD_PROMO)(lss, e->d2_uid, d2_d3_releg, -1);
    } else if (is_d2) {
        if (e->d1_uid != 0 && d1_d2_releg > 0) {
            reinterpret_cast<LssLinkDivFn>(VA_LSS_ADD_PROMO)(lss, e->d1_uid, d1_d2_releg, -1);
        }
        if (has_active_d3 && d2_d3_releg > 0) {
            reinterpret_cast<LssLinkDivFn>(VA_LSS_ADD_RELEG)(lss, e->d3_uid, d2_d3_releg, -1);
        }
    } else if (!is_d2 && !is_d3 && has_active_d2 && d1_d2_releg > 0) {
        reinterpret_cast<LssLinkDivFn>(VA_LSS_ADD_RELEG)(lss, e->d2_uid, d1_d2_releg, -1);
    }

    *reinterpret_cast<void**>(sched) = ls;
    if (e->cal_profile == 1u) {
        // Winter-break profile (CIS/Baltic/Balkan/Central Europe): mid-Jul -> late May, Dec-Feb break
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_START)(sched, 1, 20, 6, 2000);
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_END)(sched, 1, 27, 4, 2001);
        reinterpret_cast<LssMeetFn>(VA_LSS_SET_MEETINGS)(sched, lss[0x0A]);
        sched[0x1E] = 1;
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 1, -1);
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 4, -1);
        reinterpret_cast<LssWinterBrkFn>(VA_LSS_SET_WINTER_BRK)(sched, 2, 10, 11, 2000, 6, 20, 1, 2001);
    } else if (e->cal_profile == 2u) {
        // Warm / No-Snow profile (MENA/Africa/Asia/Americas/Oceania): Aug -> May without 2-month frost break
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_START)(sched, 1, 13, 7, 2000);
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_END)(sched, 1, 27, 4, 2001);
        reinterpret_cast<LssMeetFn>(VA_LSS_SET_MEETINGS)(sched, lss[0x0A]);
        sched[0x1E] = 1;
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 1, -1);
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 4, -1);
    } else {
        // Standard Aug-May profile with short holiday winter break
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_START)(sched, 1, 13, 7, 2000);
        reinterpret_cast<LssDatesFn>(VA_LSS_SET_END)(sched, 1, 27, 4, 2001);
        reinterpret_cast<LssMeetFn>(VA_LSS_SET_MEETINGS)(sched, lss[0x0A]);
        sched[0x1E] = 1; // WAL_DIV1 0x00B98C7C: [esp+0x62] after 2 pushes = sched+0x1E
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 1, -1);
        reinterpret_cast<LssEvDateFn>(VA_LSS_SET_EVENT_DATE)(sched, 4, -1);
        reinterpret_cast<LssWinterBrkFn>(VA_LSS_SET_WINTER_BRK)(sched, 2, 20, 11, 2000, 6, 10, 0, 2001);
    }

    auto add_md = reinterpret_cast<LsAddMdFn>(VA_LS_ADD_MATCHDAY);
    add_md(ls, 29, 11, 2000, 0x596, 1);
    add_md(ls, 1,  0,  2001, 0x596, 1);
    add_md(ls, 5,  0,  2001, 0x596, 1);
    add_md(ls, 28, 3,  2001, 0x596, 1);
    add_md(ls, 28, 11, 2000, 0x7D0, 1);
    add_md(ls, 31, 9,  2000, 0x7D0, 1);

    lss[0x49] = 1;
    reinterpret_cast<LsCommitFn>(VA_LS_COMMIT_SCHED)(ls, sched);
    reinterpret_cast<LssFinFn>(VA_LSS_FINALIZE)(lss);
    *reinterpret_cast<uint32_t*>(ls + 0x18) = 0x00E31320u;
    *reinterpret_cast<uint32_t*>(ls + 0x20) = 0x00E31320u;
    reinterpret_cast<LsDtorFn>(VA_LS_DTOR_OFF8)(ls + 0x08);
    reinterpret_cast<SchedCtorDtorFn>(VA_SCHED_DTOR)(sched);
    a->out_lss = lss;
}

static void __cdecl build_league_stage_settings_fallback(void* raw_arg) {
    auto* a = reinterpret_cast<LeagueStageBuildArg*>(raw_arg);
    a->out_lss = nullptr;
    if (!is_plausible_ptr(a->comp) || !is_plausible_ptr(a->p_team_cnt)) return;

    int32_t comp_uid = call_get_uid(a->comp);
    bool is_d2 = false, is_d3 = false;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(comp_uid), &is_d2, &is_d3);
    uint16_t cnt = (e ? (is_d3 ? e->d3_cnt : (is_d2 ? e->d2_cnt : e->d1_cnt)) : 10u);
    if (cnt < 4u) cnt = 10u;
    if (*a->p_team_cnt == 0xFFFFu) *a->p_team_cnt = cnt;

    uint8_t* lss = reinterpret_cast<uint8_t*>(
        reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0xA8));
    if (!lss) return;
    reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss);

    void* tie_vec = lss + 0x1C;
    using TieVecFn = void (__thiscall*)(void*, int32_t);
    if (e && e->tie_mode == 1u) {
        reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 3);
    }
    reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 0);
    reinterpret_cast<TieVecFn>((*reinterpret_cast<void***>(tie_vec))[0])(tie_vec, 1);

    uint8_t meetings = (e ? (is_d3 ? e->d3_meets : (is_d2 ? e->d2_meets : e->d1_meets)) : 2u);
    if (meetings != 2 && meetings != 4) meetings = 2;

    *reinterpret_cast<uint32_t*>(lss + 0x04) = 0;
    *reinterpret_cast<uint16_t*>(lss + 0x08) = 0;
    lss[0x0A] = meetings;
    lss[0x0B] = static_cast<uint8_t>(*a->p_team_cnt);
    *reinterpret_cast<uint16_t*>(lss + 0x0C) = (is_d2 || is_d3) ? 3u : 1u;
    lss[0x15] = 5;
    lss[0x18] = 1;
    lss[0x2C] = 2;
    lss[0x2D] = (is_d2 || is_d3) ? 0 : 2;
    lss[0x2E] = 0;
    lss[0x49] = 1;
    reinterpret_cast<LssFinFn>(VA_LSS_FINALIZE)(lss);
    a->out_lss = lss;
}

static void* __fastcall hook_wl_league_create_stage_settings(
    void* comp, void* /*edx*/, uint8_t is_backup, uint16_t* p_team_cnt) {
    static uint32_t s_lss_log = 0;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : 0;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(uid));
    uint32_t nat_uid = e ? e->nat_uid : 0u;
    if (++s_lss_log <= 400) {
        log_newgame_diag("wl_league_stage_settings_begin #%u nat_uid=%u comp_uid=%d backup=%u",
                         s_lss_log, nat_uid, uid, static_cast<unsigned>(is_backup));
    }
    LeagueStageBuildArg arg{ comp, is_backup, p_team_cnt, nullptr };
    bool ok = run_guarded_call(&build_league_stage_settings_inner, &arg);
    if (!ok || (!arg.out_lss && is_backup == 0)) {
        LeagueStageBuildArg fb{ comp, 0, p_team_cnt, nullptr };
        bool fb_ok = run_guarded_call(&build_league_stage_settings_fallback, &fb);
        if (fb_ok && fb.out_lss) {
            arg.out_lss = fb.out_lss;
            ok = true;
        }
        log_newgame_diag("wl_league_stage_settings_fallback nat_uid=%u comp_uid=%d backup=%u fb_ok=%u out=%p",
                         nat_uid, uid, static_cast<unsigned>(is_backup), fb_ok ? 1u : 0u, arg.out_lss);
    }
    if (!ok || !arg.out_lss || s_lss_log <= 400) {
        log_newgame_diag("wl_league_stage_settings #%u nat_uid=%u comp_uid=%d backup=%u ok=%u out=%p",
                         s_lss_log, nat_uid, uid, static_cast<unsigned>(is_backup), ok ? 1u : 0u, arg.out_lss);
    }
    return arg.out_lss;
}

static uint8_t __fastcall hook_wl_league_setup_stages(void* comp, void* /*edx*/, uint8_t /*unused*/) {
    static uint32_t s_lstg_log = 0;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : 0;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(uid));
    uint32_t nat_uid = e ? e->nat_uid : 0u;
    if (++s_lstg_log <= 400) {
        log_newgame_diag("wl_league_setup_stages_begin #%u nat_uid=%u comp_uid=%d",
                         s_lstg_log, nat_uid, uid);
    }
    if (!g_no_balanced_releg && e && e->is_stock == 0) {
        maybe_swap_lowest_div_with_inactive(comp, e);
    }
    struct Arg { void* comp; uint8_t ok; } arg{ comp, 0 };
    bool ok = run_guarded_call([](void* raw) {
        auto* a = reinterpret_cast<Arg*>(raw);
        if (!is_plausible_ptr(a->comp)) return;
        reinterpret_cast<CompInitFlagsFn>(VA_COMP_INIT_FLAGS)(a->comp, 1);
        using LeagueSetupStagesInnerFn = uint8_t (__thiscall*)(void*);
        a->ok = reinterpret_cast<LeagueSetupStagesInnerFn>(VA_LEAGUE_SETUP_STAGES)(a->comp);
    }, &arg);
    if (!ok || arg.ok == 0 || s_lstg_log <= 400) {
        log_newgame_diag("wl_league_setup_stages #%u nat_uid=%u comp_uid=%d ok=%u res=%u",
                         s_lstg_log, nat_uid, uid, ok ? 1u : 0u, static_cast<unsigned>(arg.ok));
    }
    return arg.ok;
}

static void __cdecl build_cup_setup_stages_inner(void* raw_arg) {
    struct Arg { void* comp; uint8_t ok; } *a = reinterpret_cast<Arg*>(raw_arg);
    a->ok = 0;
    if (!is_plausible_ptr(a->comp)) return;

    reinterpret_cast<CompInitFlagsFn>(VA_COMP_INIT_FLAGS)(a->comp, 1);
    int32_t cup_uid = call_get_uid(a->comp);
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(cup_uid));
    if (!e) return;

    int32_t target_cnt = (e->cup_size == 16 || e->cup_size == 8 || e->cup_size == 4)
        ? static_cast<int32_t>(e->cup_size) : 8;

    StepArrVec vec;
    vec.init();
    uint8_t rounds[64];
    memset(rounds, 0, sizeof(rounds));

    auto collect_div = reinterpret_cast<CollectTeamsFn>(VA_COLLECT_DIV_TEAMS);
    auto pick_nat    = reinterpret_cast<PickNatTeamsFn>(VA_PICK_NAT_TEAMS);

    collect_div(e->d1_uid, &vec, target_cnt, 0, 1);
    if (e->d2_uid != 0 && static_cast<int32_t>(vec.count & 0xFFFFu) < target_cnt) {
        collect_div(e->d2_uid, &vec, target_cnt - static_cast<int32_t>(vec.count & 0xFFFFu), 0, 1);
    }
    if (e->d3_uid != 0 && static_cast<int32_t>(vec.count & 0xFFFFu) < target_cnt) {
        collect_div(e->d3_uid, &vec, target_cnt - static_cast<int32_t>(vec.count & 0xFFFFu), 0, 1);
    }
    if (static_cast<int32_t>(vec.count & 0xFFFFu) < target_cnt) {
        pick_nat(-1, &vec, target_cnt - static_cast<int32_t>(vec.count & 0xFFFFu), e->nat_uid, 1, -1, 0);
    }
    if (static_cast<int32_t>(vec.count & 0xFFFFu) < target_cnt) {
        pick_nat(-1, &vec, target_cnt - static_cast<int32_t>(vec.count & 0xFFFFu), e->nat_uid, 1, -1, 1);
    }

    reinterpret_cast<DedupVecFn>(VA_DEDUP_TEAM_LIST)(&vec);
    uint16_t raw_cnt = static_cast<uint16_t>(vec.count & 0xFFFFu);
    uint16_t aligned_cnt = 0u;
    if (raw_cnt >= 16u && target_cnt >= 16) aligned_cnt = 16u;
    else if (raw_cnt >= 8u && target_cnt >= 8) aligned_cnt = 8u;
    else if (raw_cnt >= 4u) aligned_cnt = 4u;

    if (aligned_cnt != static_cast<uint16_t>(target_cnt) || raw_cnt != aligned_cnt) {
        log_newgame_diag("cup_setup_stages_align nat_uid=%u cup_uid=%d target=%d raw_cnt=%u aligned=%u",
                         e->nat_uid, cup_uid, target_cnt,
                         static_cast<unsigned>(raw_cnt), static_cast<unsigned>(aligned_cnt));
    }
    if (aligned_cnt < 4u) {
        vec.destroy();
        return;
    }
    vec.count = aligned_cnt;
    reinterpret_cast<CupAssignRndFn>(VA_CUP_ASSIGN_ROUNDS)(&vec, rounds);

    void* stg = reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x30);
    if (stg) {
        stg = reinterpret_cast<CupStageCtorFn>(VA_CUP_STAGE_CTOR)(stg, 0, &vec, rounds, 0);
    }
    if (stg) {
        reinterpret_cast<CompAttachStgFn>(VA_COMP_ATTACH_STAGE)(a->comp, stg, 1);
        a->ok = 1;
    } else {
        log_newgame_diag("cup_setup_stages_null_stg nat_uid=%u cup_uid=%d", e->nat_uid, cup_uid);
    }
    vec.destroy();
}

static uint8_t __fastcall hook_wl_cup_setup_stages(void* comp, void* /*edx*/, uint8_t /*unused*/) {
    static uint32_t s_cstg_log = 0;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : 0;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(uid));
    uint32_t nat_uid = e ? e->nat_uid : 0u;
    if (++s_cstg_log <= 32) {
        log_newgame_diag("wl_cup_setup_stages_begin #%u nat_uid=%u comp_uid=%d", s_cstg_log, nat_uid, uid);
    }
    struct Arg { void* comp; uint8_t ok; } arg{ comp, 0 };
    bool ok = run_guarded_call(&build_cup_setup_stages_inner, &arg);
    if (!ok || arg.ok == 0 || s_cstg_log <= 32) {
        log_newgame_diag("wl_cup_setup_stages #%u nat_uid=%u comp_uid=%d ok=%u res=%u",
                         s_cstg_log, nat_uid, uid, ok ? 1u : 0u, static_cast<unsigned>(arg.ok));
    }
    return arg.ok;
}

struct CupRoundDef {
    uint8_t  rnd_id;
    uint8_t  prev_rnd_id;
    uint8_t  day;
    uint8_t  mon;
    uint16_t yr;
    uint16_t teams;
    uint16_t ties;
    uint16_t newly_entered;
    uint16_t seeded_flag;
    int32_t  prize_win;
    int32_t  prize_lose;
};

static void __cdecl build_cup_stage_settings_inner(void* raw_arg) {
    LeagueStageBuildArg* a = reinterpret_cast<LeagueStageBuildArg*>(raw_arg);
    a->out_lss = nullptr;
    if (!is_plausible_ptr(a->comp) || a->is_backup != 0 || !is_plausible_ptr(a->p_team_cnt)) return;

    int32_t cup_uid = call_get_uid(a->comp);
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(cup_uid));
    if (!e) return;

    uint16_t csz = (e->cup_size == 16 || e->cup_size == 8 || e->cup_size == 4) ? e->cup_size : 8;
    uint16_t req_cnt = *a->p_team_cnt;
    if (req_cnt != 0xFFFFu) {
        if (req_cnt >= 16u && csz >= 16u) csz = 16u;
        else if (req_cnt >= 8u && csz >= 8u) csz = 8u;
        else csz = 4u;
    }
    if (csz == 16) {
        using WalCupSettingsFn = void* (__thiscall*)(void*, uint8_t, uint16_t*);
        void* const* wal_vt = reinterpret_cast<void* const*>(VA_WAL_CUP16_VT);
        a->out_lss = reinterpret_cast<WalCupSettingsFn>(wal_vt[0x11C / 4])(a->comp, a->is_backup, a->p_team_cnt);
        return;
    }

    if (*a->p_team_cnt == 0xFFFFu) *a->p_team_cnt = csz;

    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x48));
    if (!css) return;
    reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css);

    uint8_t cs[0x98];
    memset(cs, 0, sizeof(cs));
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0;
    *reinterpret_cast<uint16_t*>(css + 0x08) = csz;
    reinterpret_cast<CsCtorFn>(VA_CS_CTOR)(cs, 2000u, a->comp, css);

    static const CupRoundDef rnds_8[] = {
        { 0x11, 0,    23, 0,  2001, 8, 4, 8, 0, 15000, 0 },
        { 0x12, 0x11, 20, 2,  2001, 4, 2, 0, 0, 25000, 0 },
        { 0x14, 0x12, 8,  4,  2001, 2, 1, 0, 0, 100000, 50000 },
    };
    static const CupRoundDef rnds_4[] = {
        { 0x12, 0,    20, 2,  2001, 4, 2, 4, 0, 25000, 0 },
        { 0x14, 0x12, 8,  4,  2001, 2, 1, 0, 0, 100000, 50000 },
    };
    const CupRoundDef* defs = (csz == 8) ? rnds_8 : rnds_4;
    size_t n_rnds = (csz == 8) ? 3u : 2u;

    // Exact CS offsets verified against WAL_CUP16 (0x00B99260) & VA_CS_COMMIT_ROUND (0x00B482E0):
    // cs+0x20=draw_flags(u16), cs+0x22=et_pens(u16), cs+0x25=subs(u8),
    // cs+0x26=teams(u16), cs+0x28=ties(u16), cs+0x2A=newly_entered(u16),
    // cs+0x2E/0x30=0(u16), cs+0x32=is_final(u8), cs+0x33=0(u8), cs+0x34=legs(u8),
    // cs+0x3E=1(u8), cs+0x4D=winner_next(0xFF), cs+0x4E=loser_next(0xFE),
    // cs+0x7C/0x84=SI_DATE vtables (0x00E31320) before VA_CS_DTOR.
    *reinterpret_cast<uint16_t*>(cs + 0x20) = 0;
    *reinterpret_cast<uint16_t*>(cs + 0x22) = 3;
    cs[0x25] = 5; // 5 subs (aligned with 5-in-3 +1 ET rules)
    *reinterpret_cast<uint16_t*>(cs + 0x2E) = 0;
    *reinterpret_cast<uint16_t*>(cs + 0x30) = 0;
    cs[0x32] = 0;
    cs[0x33] = 0;
    cs[0x34] = 1;
    cs[0x3E] = 1;
    cs[0x4D] = 0xFF;
    cs[0x4E] = 0xFE;

    for (size_t i = 0; i < n_rnds; ++i) {
        const CupRoundDef& r = defs[i];
        reinterpret_cast<CsSetRndFn>(VA_CS_SET_ROUND)(cs, r.rnd_id);
        if (i == 0) {
            reinterpret_cast<CsFirstRndFn>(VA_CS_ADD_FIRST_ROUND)(cs, 1200, 16, 7, 2000, 5);
        } else {
            reinterpret_cast<CsLinkRndFn>(VA_CS_LINK_PREV_ROUND)(cs, 1200, r.prev_rnd_id, 1);
        }
        reinterpret_cast<CsRndDateFn>(VA_CS_SET_ROUND_DATE)(cs, 0x76C, r.day, r.mon, r.yr, 3, 0);

        *reinterpret_cast<uint16_t*>(cs + 0x20) = r.seeded_flag;
        *reinterpret_cast<uint16_t*>(cs + 0x26) = r.teams;
        *reinterpret_cast<uint16_t*>(cs + 0x28) = r.ties;
        *reinterpret_cast<uint16_t*>(cs + 0x2A) = r.newly_entered;
        cs[0x32] = (i + 1 == n_rnds) ? 1 : 0;
        int32_t pw = wl_cup_prize_scale_pure(e->prize_tier, r.prize_win);
        int32_t pl = wl_cup_prize_scale_pure(e->prize_tier, r.prize_lose);
        reinterpret_cast<CsRndPrizeFn>(VA_CS_SET_ROUND_PRIZE)(cs, pw, pl, 0);
        reinterpret_cast<CsZeroFn>(VA_CS_COMMIT_ROUND)(cs);
    }

    *reinterpret_cast<uint32_t*>(cs + 0x7C) = 0x00E31320u;
    *reinterpret_cast<uint32_t*>(cs + 0x84) = 0x00E31320u;
    reinterpret_cast<CsZeroFn>(VA_CS_DTOR)(cs);
    a->out_lss = css;
}

static void* __fastcall hook_wl_cup_create_stage_settings(
    void* comp, void* /*edx*/, uint8_t is_backup, uint16_t* p_team_cnt) {
    static uint32_t s_css_log = 0;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : 0;
    const WorldLeagueEntry* e = find_wl_by_comp(static_cast<uint32_t>(uid));
    uint32_t nat_uid = e ? e->nat_uid : 0u;
    if (++s_css_log <= 32) {
        log_newgame_diag("wl_cup_stage_settings_begin #%u nat_uid=%u comp_uid=%d backup=%u",
                         s_css_log, nat_uid, uid, static_cast<unsigned>(is_backup));
    }
    LeagueStageBuildArg arg{ comp, is_backup, p_team_cnt, nullptr };
    bool ok = run_guarded_call(&build_cup_stage_settings_inner, &arg);
    if (!ok || !arg.out_lss || s_css_log <= 32) {
        log_newgame_diag("wl_cup_stage_settings #%u nat_uid=%u comp_uid=%d backup=%u ok=%u out=%p",
                         s_css_log, nat_uid, uid, static_cast<unsigned>(is_backup), ok ? 1u : 0u, arg.out_lss);
    }
    return arg.out_lss;
}

static void init_world_league_vtables() {
    if (g_wl_vt_init) return;
    memcpy(&g_comp_d1_vt_wrap, reinterpret_cast<const void*>(VA_WAL_DIV1_VT - 4), sizeof(RttiVtable));
    g_comp_d1_vt_wrap.funcs[0x114 / 4] = reinterpret_cast<void*>(&hook_wl_league_setup_stages);
    g_comp_d1_vt_wrap.funcs[0x11C / 4] = reinterpret_cast<void*>(&hook_wl_league_create_stage_settings);

    memcpy(&g_comp_d2_vt_wrap, reinterpret_cast<const void*>(VA_SVN_DIV2_VT - 4), sizeof(RttiVtable));
    g_comp_d2_vt_wrap.funcs[0x114 / 4] = reinterpret_cast<void*>(&hook_wl_league_setup_stages);
    g_comp_d2_vt_wrap.funcs[0x11C / 4] = reinterpret_cast<void*>(&hook_wl_league_create_stage_settings);
    g_comp_d2_vt_wrap.funcs[0x120 / 4] = reinterpret_cast<void*>(0x007560A0u); // avoid Slovenia D1-hardcoded 0x00B75650 playoff

    memcpy(&g_comp_d3_vt_wrap, reinterpret_cast<const void*>(VA_SVN_DIV2_VT - 4), sizeof(RttiVtable));
    g_comp_d3_vt_wrap.funcs[0x114 / 4] = reinterpret_cast<void*>(&hook_wl_league_setup_stages);
    g_comp_d3_vt_wrap.funcs[0x11C / 4] = reinterpret_cast<void*>(&hook_wl_league_create_stage_settings);
    g_comp_d3_vt_wrap.funcs[0x120 / 4] = reinterpret_cast<void*>(0x007560A0u);

    memcpy(&g_comp_cup_vt_wrap, reinterpret_cast<const void*>(VA_WAL_CUP16_VT - 4), sizeof(RttiVtable));
    g_comp_cup_vt_wrap.funcs[0x114 / 4] = reinterpret_cast<void*>(&hook_wl_cup_setup_stages);
    g_comp_cup_vt_wrap.funcs[0x11C / 4] = reinterpret_cast<void*>(&hook_wl_cup_create_stage_settings);
    g_wl_vt_init = true;
}

static void* spawn_world_comp(uint32_t comp_uid, uint32_t idx, int32_t lvl,
                              void* primary_vt, const uint32_t sub_vt[4],
                              uint8_t b80, uint8_t b81, uint8_t b85, uint8_t b87, uint8_t b88) {
    uint8_t* comp = reinterpret_cast<uint8_t*>(
        reinterpret_cast<CompAlloc190Fn>(VA_COMP_ALLOC_190)(0x190));
    if (!comp) return nullptr;
    reinterpret_cast<CompBaseCtorFn>(VA_COMP_BASE_CTOR)(comp, comp_uid, idx, lvl);
    *reinterpret_cast<void**>(comp + 0x00)     = primary_vt;
    *reinterpret_cast<uint32_t*>(comp + 0x04)  = sub_vt[0];
    *reinterpret_cast<uint32_t*>(comp + 0x08)  = sub_vt[1];
    *reinterpret_cast<uint32_t*>(comp + 0x0C)  = sub_vt[2];
    *reinterpret_cast<uint32_t*>(comp + 0x10)  = sub_vt[3];
    comp[0x80] = b80;
    comp[0x81] = b81;
    comp[0x85] = b85;
    comp[0x86] = 0;
    comp[0x87] = b87;
    comp[0x88] = b88;
    return comp;
}

static void __cdecl wl_setup_comps_inner(void* raw_arg) {
    struct Arg { void* rg; } *a = reinterpret_cast<Arg*>(raw_arg);
    const WorldLeagueEntry* e = g_cur_wl_entry;
    if (!is_plausible_ptr(a->rg) || !e) return;
    init_world_league_vtables();

    auto add_comp = reinterpret_cast<RgAddCompFn>((*reinterpret_cast<void***>(a->rg))[0]);
    static const uint32_t d1_sub[4]  = { 0x01132158u, 0x01132130u, 0x01132124u, 0x01132110u };
    static const uint32_t d2_sub[4]  = { 0x011260D8u, 0x011260B0u, 0x011260A4u, 0x01126090u };
    static const uint32_t cup_sub[4] = { 0x01132478u, 0x01132450u, 0x01132444u, 0x01132430u };

    uint8_t cfl = wl_get_classic_flags_for(e);
    if (e->d1_uid != 0 && (cfl & 0x01u) != 0u) {
        void* d1 = spawn_world_comp(e->d1_uid, 0, 0, g_comp_d1_vt_wrap.funcs, d1_sub, 1, 0, 7, 4, 1);
        if (d1) add_comp(a->rg, d1);
    }
    if (e->d2_uid != 0 && e->d2_cnt >= 6 && (cfl & 0x02u) != 0u) {
        void* d2 = spawn_world_comp(e->d2_uid, 1, 1, g_comp_d2_vt_wrap.funcs, d2_sub, 0, 0, 6, 5, 1);
        if (d2) {
            reinterpret_cast<CompInitFlagsFn>(VA_COMP_INIT_FLAGS)(d2, 1);
            add_comp(a->rg, d2);
        }
        if (e->d3_uid != 0 && e->d3_cnt >= 6 && (cfl & 0x04u) != 0u) {
            void* d3 = spawn_world_comp(e->d3_uid, 2, 2, g_comp_d3_vt_wrap.funcs, d2_sub, 0, 0, 6, 5, 1);
            if (d3) {
                reinterpret_cast<CompInitFlagsFn>(VA_COMP_INIT_FLAGS)(d3, 1);
                add_comp(a->rg, d3);
            }
        }
    }
    if (e->cup_uid != 0 && e->cup_size > 0 && (cfl & 0x08u) != 0u) {
        void* cup = spawn_world_comp(e->cup_uid, 4, -1, g_comp_cup_vt_wrap.funcs, cup_sub, 0, 0, 8, 4, 1);
        if (cup) add_comp(a->rg, cup);
    }
}

static void __cdecl wl_setup_comps(void* rg, uint32_t /*lvl_flag*/) {
    struct Arg { void* rg; } arg{ rg };
    bool ok = run_guarded_call(&wl_setup_comps_inner, &arg);
    static uint32_t s_sc_log = 0;
    const WorldLeagueEntry* e = g_cur_wl_entry;
    if (!ok || !e || ++s_sc_log <= 16 || e->nat_uid == 68002129u || e->nat_uid == 119u) {
        log_newgame_diag("wl_setup_comps #%u nat_uid=%u ok=%u d1=%u d2=%u cup=%u",
                         s_sc_log, e ? e->nat_uid : 0u, ok ? 1u : 0u,
                         e ? e->d1_uid : 0u, e ? e->d2_uid : 0u, e ? e->cup_uid : 0u);
    }
}

static inline wchar_t ascii_or_w_upper(wchar_t c) {
    if (c >= L'a' && c <= L'z') return static_cast<wchar_t>(c - (L'a' - L'A'));
    return c;
}

static bool read_si_string_view(void* fm_str, uint16_t* out_len, const wchar_t** out_wbuf) {
    if (out_len)  *out_len = 0;
    if (out_wbuf) *out_wbuf = nullptr;
    if (!is_plausible_ptr(fm_str)) return false;
    // SI_STRING layout verified in 0x00C4FA90: [fm_str+8] -> StringData*, [data+4] -> u16 len, [data+8] -> wchar_t*
    void* inner = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fm_str) + 8);
    if (!is_plausible_ptr(inner)) return false;
    uint16_t len = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(inner) + 4);
    const wchar_t* wbuf = *reinterpret_cast<const wchar_t* const*>(reinterpret_cast<const uint8_t*>(inner) + 8);
    if (len == 0 || !is_plausible_ptr(const_cast<wchar_t*>(wbuf))) return false;
    if (out_len)  *out_len = len;
    if (out_wbuf) *out_wbuf = wbuf;
    return true;
}

static void ensure_nonstock_3let_cache() {
    if (g_nonstock_3let_init) return;
    void** p_tbl = reinterpret_cast<void**>(VA_NATION_DB_TABLE);
    if (!p_tbl || !is_plausible_ptr(*p_tbl)) return;
    void* arr = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(*p_tbl) + 4);
    if (!is_plausible_ptr(arr)) return;
    void** vt = *reinterpret_cast<void***>(arr);
    if (!is_plausible_ptr(vt)) return;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    if (cnt <= 0 || cnt > 2000) return;

    auto get_at = reinterpret_cast<DbArrGetAtFn>(vt[0x28 / 4]);
    auto get_3let = reinterpret_cast<NationGet3LetFn>(VA_NATION_GET_3LET_FN);
    g_nonstock_3let_cnt = 0;
    for (int32_t i = 0; i < cnt && g_nonstock_3let_cnt < WORLD_LEAGUE_COUNT; ++i) {
        void* nat = get_at(arr, i);
        if (!is_plausible_ptr(nat)) continue;
        uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
        const WorldLeagueEntry* e = find_wl_by_nat(uid);
        if (!wl_entry_is_supported_in_current_db(e)) continue;
        void* fm_s = get_3let(nat, 1);
        uint16_t slen = 0;
        const wchar_t* wbuf = nullptr;
        if (!read_si_string_view(fm_s, &slen, &wbuf) || slen != 3) {
            void* dbg_inner = is_plausible_ptr(fm_s)
                ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fm_s) + 8)
                : nullptr;
            log_newgame_diag("3let_skip idx=%d nat_uid=%u fm_s=%p inner=%p slen=%u",
                             i, uid, fm_s, dbg_inner, static_cast<unsigned>(slen));
            const char* cust = lookup_custom_3let_code(uid);
            if (cust && strlen(cust) == 3) {
                NonStock3LetCacheItem& dst = g_nonstock_3let[g_nonstock_3let_cnt++];
                dst.chars[0] = ascii_or_w_upper(static_cast<wchar_t>(static_cast<uint8_t>(cust[0])));
                dst.chars[1] = ascii_or_w_upper(static_cast<wchar_t>(static_cast<uint8_t>(cust[1])));
                dst.chars[2] = ascii_or_w_upper(static_cast<wchar_t>(static_cast<uint8_t>(cust[2])));
                dst.chars[3] = 0;
                dst.nat_uid = uid;
            }
            continue;
        }
        NonStock3LetCacheItem& dst = g_nonstock_3let[g_nonstock_3let_cnt++];
        dst.chars[0] = ascii_or_w_upper(wbuf[0]);
        dst.chars[1] = ascii_or_w_upper(wbuf[1]);
        dst.chars[2] = ascii_or_w_upper(wbuf[2]);
        dst.chars[3] = 0;
        dst.nat_uid = uid;
    }
    g_nonstock_3let_init = true;
    log_newgame_diag("Built non-stock 3let cache: %u active nations (total DB nations=%d)",
                     g_nonstock_3let_cnt, cnt);
}

static bool __fastcall hook_cfee_has_prefix(void* self, void* /*edx*/, void* fm_str) {
    if (g_orig_cfee_has_prefix && g_orig_cfee_has_prefix(self, fm_str)) return true;
    if (g_no_world_leagues || !is_plausible_ptr(fm_str)) return false;

    uint16_t len = 0;
    const wchar_t* wbuf = nullptr;
    if (!read_si_string_view(fm_str, &len, &wbuf) || len != 3) return false;

    ensure_nonstock_3let_cache();
    wchar_t c0 = ascii_or_w_upper(wbuf[0]);
    wchar_t c1 = ascii_or_w_upper(wbuf[1]);
    wchar_t c2 = ascii_or_w_upper(wbuf[2]);
    for (uint32_t i = 0; i < g_nonstock_3let_cnt; ++i) {
        if (g_nonstock_3let[i].chars[0] == c0 &&
            g_nonstock_3let[i].chars[1] == c1 &&
            g_nonstock_3let[i].chars[2] == c2) {
            ++g_cfee_nonstock_hits;
            uint32_t uid = g_nonstock_3let[i].nat_uid;
            if (uid == 68002129u) g_gib_cfee = 1;
            if (uid == 119u)      g_kaz_cfee = 1;
            if (g_cfee_nonstock_hits <= 5 || uid == 68002129u || uid == 119u) {
                log_newgame_diag("cfee_has_prefix match #%u: code=%c%c%c nat_uid=%u",
                                 g_cfee_nonstock_hits,
                                 static_cast<char>(c0 & 0x7F),
                                 static_cast<char>(c1 & 0x7F),
                                 static_cast<char>(c2 & 0x7F),
                                 uid);
            }
            return true;
        }
    }
    return false;
}

static bool __fastcall hook_si_reg_has_prefix(void* this_p18, void* /*edx*/, void* fm_str) {
    if (g_orig_has_prefix && g_orig_has_prefix(this_p18, fm_str)) return true;
    if (g_no_world_leagues || !is_plausible_ptr(this_p18)) return false;

    uint8_t* rg  = reinterpret_cast<uint8_t*>(this_p18) - 0x18;
    void*    nat = *reinterpret_cast<void**>(rg + 0x0C);
    if (!is_plausible_ptr(nat)) return false;

    uint32_t nat_uid = static_cast<uint32_t>(call_get_uid(nat));
    const WorldLeagueEntry* e = find_wl_by_nat(nat_uid);
    if (!wl_entry_is_supported_in_current_db(e)) return false;

    ++g_has_prefix_nonstock_hits;
    if (nat_uid == 68002129u) g_gib_pref = 1;
    if (nat_uid == 119u)      g_kaz_pref = 1;
    if (g_has_prefix_nonstock_hits <= 5 || nat_uid == 68002129u || nat_uid == 119u) {
        log_newgame_diag("has_prefix match #%u: nat_uid=%u rg=%p rg_count=%u",
                         g_has_prefix_nonstock_hits, nat_uid, rg,
                         static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE)));
    }
    *reinterpret_cast<void**>(this_p18) = nullptr;
    return true;
}

static void* __fastcall hook_rg_lookup_fn(void* rg, void* /*edx*/, const char* suffix) {
    if (!g_no_world_leagues && is_plausible_ptr(rg) && suffix) {
        void* reg_handle = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(rg) + 0x18);
        void* nat        = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(rg) + 0x0C);
        if (reg_handle == nullptr && is_plausible_ptr(nat)) {
            uint32_t nat_uid = static_cast<uint32_t>(call_get_uid(nat));
            const WorldLeagueEntry* e = find_wl_by_nat(nat_uid);
            if (wl_entry_is_supported_in_current_db(e)) {
                g_cur_wl_entry = e;
                static uint32_t s_lkp_cnt = 0;
                ++s_lkp_cnt;
                if (strcmp(suffix, "_get_settings") == 0) {
                    ++g_rg_lookup_settings_hits;
                    if (nat_uid == 68002129u) g_gib_set = 1;
                    if (nat_uid == 119u)      g_kaz_set = 1;
                } else if (strcmp(suffix, "_setup_comps") == 0) {
                    ++g_rg_lookup_comps_hits;
                    if (nat_uid == 68002129u) g_gib_comp = 1;
                    if (nat_uid == 119u)      g_kaz_comp = 1;
                }
                if (s_lkp_cnt <= 8 || nat_uid == 68002129u || nat_uid == 119u) {
                    log_newgame_diag("rg_lookup #%u nat_uid=%u suffix=%s rg_count=%u",
                                     s_lkp_cnt, nat_uid, suffix,
                                     static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE)));
                }
                if (strcmp(suffix, "_get_settings") == 0)               return reinterpret_cast<void*>(&wl_get_settings);
                if (strcmp(suffix, "_setup_comps") == 0)                return reinterpret_cast<void*>(&wl_setup_comps);
                if (strcmp(suffix, "_setup_transfer_rules") == 0)       return reinterpret_cast<void*>(VA_SVN_TRANSFER_RULES);
                if (strcmp(suffix, "_setup_fixture_rules") == 0)        return reinterpret_cast<void*>(VA_SVN_FIXTURE_RULES);
                if (strcmp(suffix, "_setup_discipline_rules") == 0)     return reinterpret_cast<void*>(VA_SVN_DISC_RULES);
                if (strcmp(suffix, "_get_minimum_division_teams") == 0) return reinterpret_cast<void*>(&wl_get_min_div_teams);
                {
                    static uint32_t s_unk_lkp_cnt = 0;
                    if (++s_unk_lkp_cnt <= 32) {
                        log_newgame_diag("rg_lookup UNHANDLED #%u nat_uid=%u suffix=%s",
                                         s_unk_lkp_cnt, nat_uid, suffix);
                    }
                }
                return nullptr;
            }
        }
    }
    return g_orig_rg_lookup ? g_orig_rg_lookup(rg, suffix) : nullptr;
}

static inline uint8_t compute_effective_rgm_reload(uint8_t req_reload, bool world_leagues_enabled) {
    // On Load Game, RULE_GROUP_MANAGER::load (0x00AEEEC0) calls RGM_build_list(reload=1).
    // With reload=1, RGM_build_list skips any nation whose [nat+0x158]==0 (0x00AEED7E..0x00AEED8C),
    // dropping dynamic non-stock rule groups before save deserialization.
    // Because RGM_build_list ALWAYS clears RG_LIST at 0x00AEEABD before rebuilding, forcing
    // eff_reload=0 deterministically rebuilds all 210 rule groups with ZERO duplicates on both
    // fresh-boot Load Game and repeated mid-game Load Game.
    return world_leagues_enabled ? 0u : req_reload;
}

static uint32_t count_dup_u32_list(const uint32_t* arr, uint32_t cnt) {
    uint32_t dups = 0;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (arr[i] == 0u) continue;
        for (uint32_t j = 0; j < i; ++j) {
            if (arr[j] == arr[i]) {
                ++dups;
                break;
            }
        }
    }
    return dups;
}

static bool __fastcall hook_rgm_build_list(void* rgm, void* /*edx*/, uint8_t reload) {
    wl_reset_nonstock_3let_cache();
    g_cfee_nonstock_hits = 0;
    g_has_prefix_nonstock_hits = 0;
    g_rg_lookup_settings_hits = 0;
    g_rg_lookup_comps_hits = 0;
    g_gib_cfee = g_gib_pref = g_gib_set = g_gib_comp = 0;
    g_kaz_cfee = g_kaz_pref = g_kaz_set = g_kaz_comp = 0;

    uint8_t eff_reload = compute_effective_rgm_reload(reload, !g_no_world_leagues);
    bool ok = g_orig_rgm_build_list ? g_orig_rgm_build_list(rgm, eff_reload) : false;
    unsigned rg_cnt = static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE));
    uint32_t rg_stock = 0, rg_nonstock = 0, rg_playable = 0;
    int32_t  gib_in_rg = 0, gib_inact = -1, gib_divs = -1;
    int32_t  kaz_in_rg = 0, kaz_inact = -1, kaz_divs = -1;
    uint32_t nat_uids[256] = {};
    uint32_t nat_uid_cnt = 0;
    uint32_t inact_uids[64] = {};
    uint32_t inact_uid_cnt = 0;
    void* rg_arr = reinterpret_cast<void*>(VA_RG_LIST_ARR);
    void** rg_vt = *reinterpret_cast<void***>(rg_arr);
    if (is_plausible_ptr(rg_vt)) {
        auto get_rg = reinterpret_cast<DbArrGetAtFn>(rg_vt[0x28 / 4]);
        for (unsigned i = 0; i < rg_cnt && i < 255u; ++i) {
            uint8_t* rg = reinterpret_cast<uint8_t*>(get_rg(rg_arr, static_cast<int32_t>(i)));
            if (!is_plausible_ptr(rg)) continue;
            void* nat = *reinterpret_cast<void**>(rg + 0x0C);
            if (!is_plausible_ptr(nat)) continue;
            uint8_t inact = rg[0x58];
            uint8_t* rgs  = *reinterpret_cast<uint8_t**>(rg + 0x28);
            uint16_t divs = is_plausible_ptr(rgs) ? *reinterpret_cast<const uint16_t*>(rgs + 0x30) : 0;
            uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
            if (inact == 0 && is_plausible_ptr(rgs) && divs >= 1) {
                ++rg_playable;
            } else if (inact_uid_cnt < 64u) {
                inact_uids[inact_uid_cnt++] = uid;
            }
            if (nat_uid_cnt < 256u) nat_uids[nat_uid_cnt++] = uid;
            const WorldLeagueEntry* e = find_wl_by_nat(uid);
            if (e && e->is_stock == 0) ++rg_nonstock;
            else ++rg_stock;
            if (uid == 68002129u) { gib_in_rg = 1; gib_inact = inact; gib_divs = divs; }
            if (uid == 119u)      { kaz_in_rg = 1; kaz_inact = inact; kaz_divs = divs; }
        }
    }
    uint32_t dup_nats = count_dup_u32_list(nat_uids, nat_uid_cnt);
    log_newgame_diag("RGM_build_list summary: ok=%u req_reload=%u eff_reload=%u RG_LIST.count=%u (stock_nat=%u nonstock_nat=%u playable_ui=%u dup_nats=%u) cfee=%u has_prefix=%u set=%u comp=%u",
                     ok ? 1u : 0u, static_cast<unsigned>(reload), static_cast<unsigned>(eff_reload),
                     rg_cnt, rg_stock, rg_nonstock, rg_playable, dup_nats,
                     g_cfee_nonstock_hits, g_has_prefix_nonstock_hits,
                     g_rg_lookup_settings_hits, g_rg_lookup_comps_hits);
    if (inact_uid_cnt > 0u) {
        char ibuf[512];
        size_t pos = 0;
        for (uint32_t k = 0; k < inact_uid_cnt && pos + 16 < sizeof(ibuf); ++k) {
            int n = snprintf(ibuf + pos, sizeof(ibuf) - pos, "%s%u", (k == 0 ? "" : ","), inact_uids[k]);
            if (n > 0) pos += static_cast<size_t>(n);
        }
        ibuf[pos] = '\0';
        log_newgame_diag("RGM_build_list inactive_or_hidden (%u): [%s]", inact_uid_cnt, ibuf);
    }
    log_newgame_diag("RGM_build_list key nations: Gibraltar(68002129) cfee=%u pref=%u set=%u comp=%u in_rg=%d inact=%d divs=%d | Kazakhstan(119) cfee=%u pref=%u set=%u comp=%u in_rg=%d inact=%d divs=%d",
                     g_gib_cfee, g_gib_pref, g_gib_set, g_gib_comp, gib_in_rg, gib_inact, gib_divs,
                     g_kaz_cfee, g_kaz_pref, g_kaz_set, g_kaz_comp, kaz_in_rg, kaz_inact, kaz_divs);
    return ok;
}

static bool __fastcall hook_rgm_load(void* rgm, void* /*edx*/, void* file_stream) {
    huge_db_perf_invalidate_all("rgm_load");
    cmt_ramdisk_clear_all(false);
    perf_ai_bucket_index_invalidate(true);
    wl_reset_nonstock_3let_cache();
    reset_on_rgm_load_enter();
    log_newgame_diag("RGM_load(0x00AEEEC0) enter: rgm=%p stream=%p rg_u8_patches=%u",
                     rgm, file_stream, g_rg_u8_patches_applied);

    bool ok = g_orig_rgm_load ? g_orig_rgm_load(rgm, file_stream) : false;

    unsigned rg_cnt = static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE));
    uint32_t rg_active = 0, rg_nonstock_total = 0, rg_nonstock_active = 0;
    uint32_t nat_uids[256] = {};
    uint32_t nat_uid_cnt = 0;
    void* rg_arr = reinterpret_cast<void*>(VA_RG_LIST_ARR);
    void** rg_vt = *reinterpret_cast<void***>(rg_arr);
    if (is_plausible_ptr(rg_vt)) {
        auto get_rg = reinterpret_cast<DbArrGetAtFn>(rg_vt[0x28 / 4]);
        for (unsigned i = 0; i < rg_cnt && i < 255u; ++i) {
            uint8_t* rg = reinterpret_cast<uint8_t*>(get_rg(rg_arr, static_cast<int32_t>(i)));
            if (!is_plausible_ptr(rg)) continue;
            bool active = (rg[0x14] != 0);
            if (active) ++rg_active;
            void* nat = *reinterpret_cast<void**>(rg + 0x0C);
            if (is_plausible_ptr(nat)) {
                uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
                if (nat_uid_cnt < 256u) nat_uids[nat_uid_cnt++] = uid;
                const WorldLeagueEntry* e = find_wl_by_nat(uid);
                if (e && e->is_stock == 0) {
                    ++rg_nonstock_total;
                    if (active) ++rg_nonstock_active;
                }
            }
        }
    }
    uint32_t dup_nats = count_dup_u32_list(nat_uids, nat_uid_cnt);

    if (ok) {
        on_rgm_load_success();
    }

    log_newgame_diag("RGM_load(0x00AEEEC0) exit: ok=%u RG_LIST.count=%u (active=%u nonstock_total=%u nonstock_active=%u dup_nats=%u)",
                     ok ? 1u : 0u, rg_cnt, rg_active, rg_nonstock_total, rg_nonstock_active, dup_nats);
    return ok;
}

static void __fastcall hook_ui_fill_countries(void* ui, void* /*edx*/, void* arg) {
    if (g_orig_ui_fill_countries) g_orig_ui_fill_countries(ui, arg);
    if (!is_plausible_ptr(ui)) return;
    uint8_t* list = reinterpret_cast<uint8_t*>(ui) + 0x94;
    uint32_t cnt = list[0x08];
    uint8_t* data = *reinterpret_cast<uint8_t**>(list + 0x04);
    uint8_t gib_ui = 0, kaz_ui = 0;
    if (is_plausible_ptr(data) && cnt > 0 && cnt <= 254) {
        for (uint32_t i = 0; i < cnt; ++i) {
            uint8_t* rg = *reinterpret_cast<uint8_t**>(data + i * 12 + 4);
            if (!is_plausible_ptr(rg)) continue;
            void* nat = *reinterpret_cast<void**>(rg + 0x0C);
            if (!is_plausible_ptr(nat)) continue;
            uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
            if (uid == 68002129u) gib_ui = 1;
            if (uid == 119u)      kaz_ui = 1;
        }
    }
    log_newgame_diag("UI_fill_countries(0x00833330): ui_list_count=%u Gibraltar_in_ui=%u Kazakhstan_in_ui=%u",
                     cnt, gib_ui, kaz_ui);
}

static UiInitNationsFn g_orig_ui_init_nations = nullptr;
static bool            g_newgame_ui_clean_init = false;

static void clear_all_rg_active_flags() {
    unsigned rg_cnt = static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE));
    void* rg_arr = reinterpret_cast<void*>(VA_RG_LIST_ARR);
    void** rg_vt = *reinterpret_cast<void***>(rg_arr);
    if (!is_plausible_ptr(rg_vt)) return;
    auto get_rg = reinterpret_cast<DbArrGetAtFn>(rg_vt[0x28 / 4]);
    using RgSetActiveFn = void (__thiscall*)(void*, uint8_t);
    auto set_active = reinterpret_cast<RgSetActiveFn>(0x00AD0E50u);
    for (unsigned i = 0; i < rg_cnt; ++i) {
        void* rg = get_rg(rg_arr, static_cast<int32_t>(i));
        if (is_plausible_ptr(rg)) set_active(rg, 0);
    }
}

static void log_rg_active_summary(uint32_t in_flag, uint32_t used_flag) {
    unsigned rg_cnt = static_cast<unsigned>(*reinterpret_cast<const uint8_t*>(VA_RG_COUNT_BYTE));
    void* rg_arr = reinterpret_cast<void*>(VA_RG_LIST_ARR);
    void** rg_vt = *reinterpret_cast<void***>(rg_arr);
    if (!is_plausible_ptr(rg_vt)) return;
    auto get_rg = reinterpret_cast<DbArrGetAtFn>(rg_vt[0x28 / 4]);
    unsigned act_cnt = 0;
    uint32_t first_uid = 0;
    for (unsigned i = 0; i < rg_cnt; ++i) {
        uint8_t* rg = reinterpret_cast<uint8_t*>(get_rg(rg_arr, static_cast<int32_t>(i)));
        if (!is_plausible_ptr(rg) || rg[0x58] != 0 || rg[0x14] == 0) continue;
        ++act_cnt;
        if (first_uid == 0) {
            void* nat = *reinterpret_cast<void**>(rg + 0x0C);
            if (is_plausible_ptr(nat)) first_uid = static_cast<uint32_t>(call_get_uid(nat));
        }
    }
    log_newgame_diag("UI_init_nations(in_flag=%u used_flag=%u): rg_count=%u active_after=%u first_active_nat_uid=%u",
                     in_flag, used_flag, rg_cnt, act_cnt, first_uid);
}

static bool __fastcall hook_ui_init_nations(void* ui, void* /*edx*/, uint32_t flag) {
    uint32_t used_flag = flag;
    if (flag == 8u && !g_newgame_ui_clean_init) {
        g_newgame_ui_clean_init = true;
        clear_all_rg_active_flags();
        used_flag = 4u; // Bypass stale last_extra_nations / last_normal_nations Registry restore on first entry
    }
    bool res = g_orig_ui_init_nations ? g_orig_ui_init_nations(ui, used_flag) : false;
    log_rg_active_summary(flag, used_flag);
    return res;
}

static void patch_rg_list_u8_limits() {
    struct BytePatch {
        uintptr_t va;
        uint8_t   len;
        uint8_t   exp[15];
        uint8_t   rep[15];
    };
    static const BytePatch kPatches[] = {
        // --- All signed VA_RG_COUNT_BYTE (0x014EB684) reads & loops ---
        { 0x0045AF22u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x0045B085u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x0045F692u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x0045F723u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx edx -> movzx edx
        { 0x004BB872u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x004BB8E1u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x0053FEA3u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x0053FF41u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x006AF42Eu, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x006AF6D4u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx eax -> movzx eax
        { 0x006DA26Du, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x006DA29Eu, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x006ECF55u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x006ECF95u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x0077989Fu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x007798F0u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x008333B6u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx ecx -> movzx ecx
        { 0x00833521u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx ebx -> movzx ebx
        { 0x0083424Au, 2, { 0x0F, 0x8D }, { 0x0F, 0x83 } }, // jge -> jae (byte ptr [edi+0x9C] ui_list_count)
        { 0x008345E7u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx ebp -> movzx ebp
        { 0x00B00831u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x00B00ABCu, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00B24212u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x00B242A1u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00B39055u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00B39091u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00B6EA77u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00B6EAE7u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00B72DBAu, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x00B72F90u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00B736D0u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x00B73A90u, 2, { 0x0F, 0x8D }, { 0x0F, 0x83 } }, // jge -> jae

        // --- RULE_GROUP_MANAGER [this+0x14] (= 0x014EB684 RG_LIST.count alias) loops ---
        { 0x00AE19FFu, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe (0x00AE19B0)
        { 0x00AE1DF2u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00AE1E66u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE1E50)
        { 0x00AE1E9Du, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE1EC6u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE1EB0)
        { 0x00AE1F2Au, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE1F56u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe (0x00AE1F40)
        { 0x00AE20D6u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00AE20FFu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE20F0 find_rg_by_type)
        { 0x00AE2123u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE21BBu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE2130)
        { 0x00AE21DCu, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE21F0u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00AE2211u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2409u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE2230)
        { 0x00AE2484u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE25A0u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00AE25D4u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2816u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE2800)
        { 0x00AE283Du, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2A31u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE2A00)
        { 0x00AE2A72u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2ACEu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00AE2B0Au, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2C8Eu, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe (0x00AE2C20)
        { 0x00AE2CCDu, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe
        { 0x00AE2D60u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00AE2D73u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        { 0x00AE2D83u, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00AE2DB0u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2E9Du, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (0x00AE2E10 RGM load/setup)
        { 0x00AE2ECBu, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE2FAAu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe
        { 0x00AE2FD4u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb
        { 0x00AE52C4u, 2, { 0x0F, 0x8E }, { 0x0F, 0x86 } }, // jle -> jbe (0x00AE5260)
        { 0x00AE5595u, 2, { 0x0F, 0x8C }, { 0x0F, 0x82 } }, // jl  -> jb
        // --- RULE_GROUP_MANAGER::load (0x00AEEEC0) & RGM_build_list (0x00AEEA80) signed int8 -> uint8 ---
        { 0x00AEECFAu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (RGM_build_list init loop [ebp+0x14])
        { 0x00AEED4Au, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } }, // movsx ecx -> movzx ecx (RGM_build_list [ebp+0x14])
        { 0x00AEED53u, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb  (RGM_build_list init loop)
        { 0x00AEF0DEu, 1, { 0x7E },       { 0x76 }       }, // jle -> jbe (RGM::load RG_LIST search [edi+0x14], fixes 210=-46 skip!)
        { 0x00AEF13Au, 1, { 0x7C },       { 0x72 }       }, // jl  -> jb  (RGM::load RG_LIST search loop)

        // --- STEP_ARRAY_U8 (RG_LIST 0x01113960 + 0x009E46C0) ---
        { 0x009E46C2u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x009E46ECu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A2D270u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A2D294u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x00A2D29Bu, 1, { 0x7D }, { 0x73 } },
        { 0x00A2D2A0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A2D2D4u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x00A2D2DBu, 1, { 0x7D }, { 0x73 } },
        { 0x00A2D2E0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x0049A544u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x0049A54Bu, 1, { 0x7D }, { 0x73 } },
        { 0x0049A550u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00AE28ABu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00AE28CBu, 1, { 0x7E }, { 0x76 } },
        { 0x00AE28CDu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00AE28FBu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x005651FBu, 1, { 0x7D }, { 0x73 } },
        { 0x00565209u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x0056521Cu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A66224u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A6623Au, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A6623Du, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A6624Cu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A6627Eu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A66282u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A6628Au, 1, { 0x7D }, { 0x73 } },
        { 0x009DFA97u, 1, { 0x7E }, { 0x76 } },
        { 0x009DFABAu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A66315u, 1, { 0x7E }, { 0x76 } },
        { 0x00A6633Au, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A65704u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x00A6570Bu, 1, { 0x7D }, { 0x73 } },
        { 0x00A65710u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00AE2984u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x00AE298Bu, 1, { 0x7D }, { 0x73 } },
        { 0x00AE2990u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00AE29C4u, 4, { 0x84, 0xC0, 0x7C, 0x11 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x00AE29CBu, 1, { 0x7D }, { 0x73 } },
        { 0x00AE29D0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A662C0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },

        // --- STEP_ARRAY_12 (0x00E93410: New Game UI country list [edi+0x94], cap 127 -> 254) ---
        { 0x0049187Eu, 1, { 0x7D }, { 0x73 } },
        { 0x00491886u, 15,
          { 0x3C, 0x01, 0x88, 0x44, 0x24, 0x04, 0x7D, 0x4C, 0xB0, 0x7F, 0x38, 0x46, 0x0C, 0x7D, 0x49 },
          { 0x3A, 0x46, 0x0C, 0x77, 0x0A, 0xB0, 0xFE, 0x38, 0x46, 0x0C, 0x73, 0x4C, 0x90, 0x90, 0x90 } },
        { 0x004918AAu, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x004B19F4u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x004B1A3Du, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x007305E4u, 4, { 0x84, 0xC0, 0x7C, 0x14 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x007305EBu, 1, { 0x7D }, { 0x73 } },
        { 0x007305F0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x004917B4u, 4, { 0x84, 0xC0, 0x7C, 0x14 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x004917BBu, 1, { 0x7D }, { 0x73 } },
        { 0x004917C0u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00491814u, 4, { 0x84, 0xC0, 0x7C, 0x14 }, { 0x90, 0x90, 0x90, 0x90 } },
        { 0x0049181Bu, 1, { 0x7D }, { 0x73 } },
        { 0x00491820u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x00A74BC7u, 2, { 0x7C, 0x2B }, { 0x90, 0x90 } },
        { 0x00A74BCCu, 1, { 0x7D }, { 0x73 } },
        { 0x00A74BD1u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x008334FBu, 1, { 0x7C }, { 0x72 } },
        { 0x00833502u, 2, { 0x0F, 0xBE }, { 0x0F, 0xB6 } },
        { 0x0083424Au, 2, { 0x0F, 0x8D }, { 0x0F, 0x83 } },
    };

    g_rg_u8_patches_applied = 0;
    uint32_t already = 0;
    uint32_t failed = 0;
    for (size_t i = 0; i < sizeof(kPatches) / sizeof(kPatches[0]); ++i) {
        const BytePatch& p = kPatches[i];
        if (verify_bytes(p.va, p.exp, p.len) && patch_code_bytes(p.va, p.rep, p.len)) {
            ++g_rg_u8_patches_applied;
        } else if (verify_bytes(p.va, p.rep, p.len)) {
            ++already;
        } else {
            ++failed;
            log_newgame_diag("WARN u8_patch mismatch at 0x%08X", static_cast<unsigned>(p.va));
        }
    }
    log_newgame_diag("patch_rg_list_u8_limits: applied=%u already=%u failed=%u",
                     g_rg_u8_patches_applied, already, failed);
}

// ============================================================================
// Module 12: Worldwide Continental Cups Expansion (AFC, CAF, CONCACAF, OFC, UEFA, CONMEBOL)
// ============================================================================
using AsiRegionCtorFn = void  (__thiscall*)(void* asi_reg);
using AfrSeedingFn    = void  (__thiscall*)(void* afr_seed);
using AfrPickClubFn   = void* (__thiscall*)(void* afr_seed, void* nat, uint8_t flg0, int32_t one, void* comp, uint8_t z0, void* out_club);
using AfrAddClubFn    = bool  (__thiscall*)(void* afr_seed, void* club, uint16_t* cnt, void* comp, uint8_t mode, void* nat);
using CompVirt220Fn   = void  (__thiscall*)(void* comp, int32_t arg);
using CompHolderFn    = void* (__thiscall*)(void* hist);
using NamSubSeedFn    = void  (__thiscall*)(void* nam_cc, void* vec, uint8_t count);

static AsiRegionCtorFn g_orig_asi_region_ctor = nullptr;
static AfrSeedingFn    g_orig_afr_cl_seeding    = nullptr;
static AfrSeedingFn    g_orig_afr_conf_seeding  = nullptr;
static NamSubSeedFn    g_orig_nam_uncaf         = nullptr;
static NamSubSeedFn    g_orig_nam_cfu           = nullptr;

static bool u32_vec_contains(const uint8_t* vec, uint32_t val) {
    if (!is_plausible_ptr(vec)) return false;
    uint8_t cnt = vec[8];
    const uint32_t* arr = *reinterpret_cast<const uint32_t* const*>(vec + 4);
    if (!is_plausible_ptr(const_cast<uint32_t*>(arr)) || cnt == 0 || cnt > 127) return false;
    for (uint8_t i = 0; i < cnt; ++i) {
        if (arr[i] == val) return true;
    }
    return false;
}

static void u32_vec_push(uint8_t* vec, uint32_t val) {
    if (!is_plausible_ptr(vec)) return;
    using PushFn = void (__thiscall*)(void*, uint32_t);
    reinterpret_cast<PushFn>((*reinterpret_cast<void***>(vec))[0])(vec, val);
}

static void u32_vec_clear_keep_cap(uint8_t* vec) {
    if (!is_plausible_ptr(vec)) return;
    using ClearFn = void (__thiscall*)(void*, uint8_t, uint8_t);
    reinterpret_cast<ClearFn>((*reinterpret_cast<void***>(vec))[0x14 / 4])(vec, 0u, 0u);
}

// Pure testable ASI_SEEDING zone sanitizer:
//   zones[0]=ACL_East (+0x40, target=6), zones[1]=ACL_West (+0x50, target=8),
//   zones[2]=AFC_East (+0x60, target=8), zones[3]=AFC_West (+0x70, target=6),
//   zones[4]=PRES_East (+0x80, pool),    zones[5]=PRES_West (+0x90, pool).
// Prevents stock 0x00C1B000 bug where promoting a winner whose nation already sits in
// another zone (e.g. Turkmenistan 0x8e in [+0x70] duplicated into [+0x60]) causes
// 14 West-locked teams vs 12 West slots -> unbounded recursion in 0x00B5A4D0 -> STACK_OVERFLOW.
static bool sanitize_asi_zone_arrays(uint32_t zones[6][64], uint8_t cnts[6],
                                     uint32_t* out_dups_removed, uint32_t* out_rebalanced) {
    uint32_t orig_z[6][64] = {};
    uint8_t  orig_c[6]     = {};
    for (int k = 0; k < 6; ++k) {
        if (cnts[k] > 64u) cnts[k] = 64u;
        orig_c[k] = cnts[k];
        for (uint8_t i = 0; i < cnts[k]; ++i) orig_z[k][i] = zones[k][i];
    }

    uint32_t seen[384] = {};
    uint32_t seen_cnt  = 0u;
    uint32_t dups_rem  = 0u;
    uint32_t rebal_ops = 0u;

    // Priority order: higher tier first, West before East within the same tier
    // (matches 0x00C19720 & 0x00C1A6B0 checking West first and 0x00C1B000 falling through to East).
    static constexpr int kOrder[6] = { 1, 0, 3, 2, 5, 4 };
    for (int oi = 0; oi < 6; ++oi) {
        int k = kOrder[oi];
        uint8_t w = 0u;
        for (uint8_t i = 0; i < cnts[k]; ++i) {
            uint32_t uid = zones[k][i];
            if (uid == 0u || uid == 0xFFFFFFFFu) {
                ++dups_rem;
                continue;
            }
            bool dup = false;
            for (uint32_t s = 0; s < seen_cnt; ++s) {
                if (seen[s] == uid) { dup = true; break; }
            }
            if (dup) {
                ++dups_rem;
                continue;
            }
            if (seen_cnt < 384u) seen[seen_cnt++] = uid;
            zones[k][w++] = uid;
        }
        cnts[k] = w;
    }

    auto move_back = [&](int src, int dst) -> bool {
        if (cnts[src] == 0u || cnts[dst] >= 64u) return false;
        uint32_t uid = zones[src][cnts[src] - 1u];
        --cnts[src];
        zones[dst][cnts[dst]++] = uid;
        ++rebal_ops;
        return true;
    };

    auto rebalance_ladder = [&](int top, uint8_t top_target, int mid, uint8_t mid_target, int bot) {
        while (cnts[top] > top_target) {
            if (!move_back(top, mid)) break;
        }
        while (cnts[top] < top_target) {
            if (cnts[mid] > 0u)      { if (!move_back(mid, top)) break; }
            else if (cnts[bot] > 0u) { if (!move_back(bot, top)) break; }
            else break;
        }
        while (cnts[mid] > mid_target) {
            if (!move_back(mid, bot)) break;
        }
        while (cnts[mid] < mid_target) {
            if (cnts[bot] > 0u) { if (!move_back(bot, mid)) break; }
            else break;
        }
    };

    // East ladder: ACL East (6) <-> AFC Cup East (8) <-> Pres Cup East (pool)
    rebalance_ladder(0, 6u, 2, 8u, 4);
    // West ladder: ACL West (8) <-> AFC Cup West (6) <-> Pres Cup West (pool)
    rebalance_ladder(1, 8u, 3, 6u, 5);

    bool changed = false;
    for (int k = 0; k < 6; ++k) {
        if (cnts[k] != orig_c[k]) {
            changed = true;
            break;
        }
        for (uint8_t i = 0; i < cnts[k]; ++i) {
            if (zones[k][i] != orig_z[k][i]) {
                changed = true;
                break;
            }
        }
        if (changed) break;
    }

    if (out_dups_removed) *out_dups_removed = dups_rem;
    if (out_rebalanced)   *out_rebalanced   = rebal_ops;
    return changed;
}

static void __cdecl sanitize_asi_seeding_zones_inner(void* raw_asi) {
    if (!is_plausible_ptr(raw_asi)) return;
    uint8_t* base = reinterpret_cast<uint8_t*>(raw_asi);
    static constexpr uint32_t kOffs[6] = { 0x40u, 0x50u, 0x60u, 0x70u, 0x80u, 0x90u };

    uint32_t zones[6][64] = {};
    uint8_t  cnts[6]      = {};
    for (int k = 0; k < 6; ++k) {
        uint8_t* vec = base + kOffs[k];
        uint8_t  c   = vec[8];
        if (c > 64u) c = 64u;
        const uint32_t* arr = *reinterpret_cast<const uint32_t* const*>(vec + 4);
        if (c > 0u && !is_plausible_ptr(const_cast<uint32_t*>(arr))) return;
        cnts[k] = c;
        for (uint8_t i = 0; i < c; ++i) zones[k][i] = arr[i];
    }

    uint32_t dups = 0u, rebal = 0u;
    if (!sanitize_asi_zone_arrays(zones, cnts, &dups, &rebal)) return;

    for (int k = 0; k < 6; ++k) {
        uint8_t* vec = base + kOffs[k];
        u32_vec_clear_keep_cap(vec);
        for (uint8_t i = 0; i < cnts[k]; ++i) {
            u32_vec_push(vec, zones[k][i]);
        }
    }

    log_newgame_diag("asi_seeding_sanitize: fixed dups=%u rebal=%u counts=[%u,%u,%u,%u,%u,%u]",
                     dups, rebal,
                     static_cast<unsigned>(cnts[0]), static_cast<unsigned>(cnts[1]),
                     static_cast<unsigned>(cnts[2]), static_cast<unsigned>(cnts[3]),
                     static_cast<unsigned>(cnts[4]), static_cast<unsigned>(cnts[5]));
}

using AsiSeedLoadFn      = bool (__thiscall*)(void* asi_seed, void* stream);
using GroupStageDraw4kFn = void (__thiscall*)(void* gs, void* groups, uint32_t attempt_raw);

static AsiSeedLoadFn      g_orig_asi_seed_load         = nullptr;
static GroupStageDraw4kFn g_orig_group_stage_draw_4000 = nullptr;
static int32_t            g_gs_draw4000_depth          = 0;

static constexpr uint8_t kGroupDraw4kMaxAttempts = 16u;

static inline bool should_fallback_group_draw_4000(uint8_t attempt, int depth) {
    return (attempt >= kGroupDraw4kMaxAttempts) || (depth >= static_cast<int>(kGroupDraw4kMaxAttempts));
}

// Pure non-recursive 3-pass fallback planner for GROUP_STAGE::draw_groups (flag 0x4000 @ 0x00B5A4D0).
// Guarantees O(N * G) termination with zero stack recursion even when +0x1F4 constraints are unsatisfiable.
static bool plan_group_stage_fallback(int num_teams, int num_groups,
                                      const int* group_caps,
                                      const uint8_t* can_place_matrix,
                                      const uint32_t* team_nat_ids,
                                      int* out_team_group,
                                      int* out_p1, int* out_p2, int* out_p3) {
    if (num_teams <= 0 || num_teams > 256 || num_groups <= 0 || num_groups > 64 ||
        !group_caps || !can_place_matrix || !out_team_group) {
        return false;
    }

    int* used = reinterpret_cast<int*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(int) * 64u));
    int* order = reinterpret_cast<int*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(int) * 256u));
    int* allow_cnt = reinterpret_cast<int*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(int) * 256u));
    if (!used || !order || !allow_cnt) {
        if (used) HeapFree(GetProcessHeap(), 0, used);
        if (order) HeapFree(GetProcessHeap(), 0, order);
        if (allow_cnt) HeapFree(GetProcessHeap(), 0, allow_cnt);
        return false;
    }

    for (int t = 0; t < num_teams; ++t) {
        out_team_group[t] = -1;
        order[t] = t;
        int ac = 0;
        for (int g = 0; g < num_groups; ++g) {
            if (can_place_matrix[t * num_groups + g] != 0u) ++ac;
        }
        allow_cnt[t] = ac;
    }

    // Sort constrained teams FIRST (fewest allowed groups first), mirroring 0x00B5A617..0x00B5A6B0
    for (int i = 1; i < num_teams; ++i) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && allow_cnt[order[j]] > allow_cnt[key]) {
            order[j + 1] = order[j];
            --j;
        }
        order[j + 1] = key;
    }

    auto has_same_nat_in_group = [&](int t, int g) -> bool {
        if (!team_nat_ids || team_nat_ids[t] == 0u) return false;
        uint32_t nu = team_nat_ids[t];
        for (int other = 0; other < num_teams; ++other) {
            if (out_team_group[other] == g && team_nat_ids[other] == nu) return true;
        }
        return false;
    };

    int p1 = 0, p2 = 0, p3 = 0;

    // Pass 1: respect both +0x1F4 (zone) AND same-nation separation, picking least-filled valid group
    for (int oi = 0; oi < num_teams; ++oi) {
        int t = order[oi];
        int best_g = -1;
        int best_u = 1000000;
        for (int g = 0; g < num_groups; ++g) {
            if (used[g] >= group_caps[g]) continue;
            if (can_place_matrix[t * num_groups + g] == 0u) continue;
            if (has_same_nat_in_group(t, g)) continue;
            if (used[g] < best_u) { best_u = used[g]; best_g = g; }
        }
        if (best_g >= 0) {
            out_team_group[t] = best_g;
            ++used[best_g];
            ++p1;
        }
    }

    // Pass 2: respect +0x1F4 (zone), relax same-nation separation (matches stock attempt > 10)
    for (int oi = 0; oi < num_teams; ++oi) {
        int t = order[oi];
        if (out_team_group[t] >= 0) continue;
        int best_g = -1;
        int best_u = 1000000;
        for (int g = 0; g < num_groups; ++g) {
            if (used[g] >= group_caps[g]) continue;
            if (can_place_matrix[t * num_groups + g] == 0u) continue;
            if (used[g] < best_u) { best_u = used[g]; best_g = g; }
        }
        if (best_g >= 0) {
            out_team_group[t] = best_g;
            ++used[best_g];
            ++p2;
        }
    }

    // Pass 3: deadlock breaker — place any remaining overflow team into least-filled group with capacity
    for (int oi = 0; oi < num_teams; ++oi) {
        int t = order[oi];
        if (out_team_group[t] >= 0) continue;
        int best_g = -1;
        int best_u = 1000000;
        for (int g = 0; g < num_groups; ++g) {
            if (used[g] >= group_caps[g]) continue;
            if (used[g] < best_u) { best_u = used[g]; best_g = g; }
        }
        if (best_g < 0) {
            // Extreme fallback if total teams exceed sum(group_caps): pick least-filled group
            for (int g = 0; g < num_groups; ++g) {
                if (used[g] < best_u) { best_u = used[g]; best_g = g; }
            }
        }
        if (best_g >= 0) {
            out_team_group[t] = best_g;
            ++used[best_g];
            ++p3;
        }
    }

    HeapFree(GetProcessHeap(), 0, used);
    HeapFree(GetProcessHeap(), 0, order);
    HeapFree(GetProcessHeap(), 0, allow_cnt);

    if (out_p1) *out_p1 = p1;
    if (out_p2) *out_p2 = p2;
    if (out_p3) *out_p3 = p3;
    return true;
}

struct GroupDraw4kFallbackCtx {
    void*   gs;
    void*   groups;
    uint8_t attempt;
    int32_t depth;
};

static void __cdecl group_stage_draw_4000_fallback_inner(void* raw_ctx) {
    auto* ctx = reinterpret_cast<GroupDraw4kFallbackCtx*>(raw_ctx);
    if (!ctx || !is_plausible_ptr(ctx->gs) || !is_plausible_ptr(ctx->groups)) return;

    uint8_t* gs     = reinterpret_cast<uint8_t*>(ctx->gs);
    uint8_t* groups = reinterpret_cast<uint8_t*>(ctx->groups);
    int num_groups  = static_cast<int>(*reinterpret_cast<const int8_t*>(groups + 8));
    int num_teams   = static_cast<int>(*reinterpret_cast<const int16_t*>(gs + 0x24));
    uint8_t* entries = *reinterpret_cast<uint8_t**>(gs + 0x20);
    uint8_t* gs_cfg  = *reinterpret_cast<uint8_t**>(gs + 0x1C);
    if (num_groups <= 0 || num_groups > 64 || num_teams <= 0 || num_teams > 256 ||
        !is_plausible_ptr(entries) || !is_plausible_ptr(gs_cfg)) {
        return;
    }

    using GetAtFn       = void* (__thiscall*)(void*, int32_t);
    using GrpClearFn    = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using GrpPushFn     = void  (__thiscall*)(void*, void*);
    using GsGetCompFn   = void* (__thiscall*)(void*);
    using CompCanGrpFn  = bool  (__thiscall*)(void*, void*, void*, int32_t);
    using TeamGetNatFn  = void* (__thiscall*)(void*);

    void** gs_vt   = *reinterpret_cast<void***>(gs);
    void** grps_vt = *reinterpret_cast<void***>(groups);
    if (!is_plausible_ptr(gs_vt) || !is_plausible_ptr(grps_vt)) return;

    void* comp = reinterpret_cast<GsGetCompFn>(gs_vt[0x44 / 4])(gs);
    if (!is_plausible_ptr(comp)) return;
    void** comp_vt = *reinterpret_cast<void***>(comp);
    if (!is_plausible_ptr(comp_vt)) return;

    void* cfg_arr = gs_cfg + 0x0C;
    void** cfg_vt = *reinterpret_cast<void***>(cfg_arr);
    if (!is_plausible_ptr(cfg_vt)) return;

    // Heap-allocate scratch buffers so fallback adds near-zero stack usage
    void**    grp_vecs  = reinterpret_cast<void**>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(void*) * 64u));
    int*      grp_caps  = reinterpret_cast<int*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(int) * 64u));
    void**    teams     = reinterpret_cast<void**>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(void*) * 256u));
    uint32_t* nat_ids   = reinterpret_cast<uint32_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(uint32_t) * 256u));
    uint8_t*  can_mat   = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, static_cast<size_t>(num_teams * num_groups)));
    int*      assigned  = reinterpret_cast<int*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(int) * 256u));

    if (grp_vecs && grp_caps && teams && nat_ids && can_mat && assigned) {
        // 1. Clear every group vector (mirrors 0x00B5A534..0x00B5A55F) and read group capacities
        for (int g = 0; g < num_groups; ++g) {
            void* gv = reinterpret_cast<GetAtFn>(grps_vt[0x28 / 4])(groups, g);
            grp_vecs[g] = gv;
            if (is_plausible_ptr(gv)) {
                void** gvt = *reinterpret_cast<void***>(gv);
                if (is_plausible_ptr(gvt)) {
                    reinterpret_cast<GrpClearFn>(gvt[0x14 / 4])(gv, 1u, 1u);
                }
            }
            void* gcfg = reinterpret_cast<GetAtFn>(cfg_vt[0x28 / 4])(cfg_arr, g);
            int cap = is_plausible_ptr(gcfg) ? static_cast<int>(*reinterpret_cast<const int8_t*>(reinterpret_cast<const uint8_t*>(gcfg) + 0x0B)) : 4;
            if (cap <= 0) cap = 4;
            grp_caps[g] = cap;
        }

        // 2. Collect teams & evaluate COMP::can_team_be_in_group (+0x1F4) and nation UIDs
        int valid_teams = 0;
        for (int i = 0; i < num_teams; ++i) {
            void* tm = *reinterpret_cast<void**>(entries + i * 16 + 8);
            if (!is_plausible_ptr(tm)) continue;
            teams[valid_teams] = tm;
            void* nat = reinterpret_cast<TeamGetNatFn>(VA_TEAM_GET_NATION)(tm);
            int32_t nuid = is_plausible_ptr(nat) ? safe_get_uid(nat) : 0;
            nat_ids[valid_teams] = (nuid > 0) ? static_cast<uint32_t>(nuid) : 0u;
            for (int g = 0; g < num_groups; ++g) {
                bool ok = reinterpret_cast<CompCanGrpFn>(comp_vt[0x1F4 / 4])(comp, tm, gs, g);
                can_mat[valid_teams * num_groups + g] = ok ? 1u : 0u;
            }
            ++valid_teams;
        }

        // 3. Plan non-recursive placement and push into groups
        int p1 = 0, p2 = 0, p3 = 0;
        if (valid_teams > 0 && plan_group_stage_fallback(valid_teams, num_groups, grp_caps, can_mat, nat_ids, assigned, &p1, &p2, &p3)) {
            for (int t = 0; t < valid_teams; ++t) {
                int g = assigned[t];
                if (g >= 0 && g < num_groups && is_plausible_ptr(grp_vecs[g])) {
                    void** gvt = *reinterpret_cast<void***>(grp_vecs[g]);
                    if (is_plausible_ptr(gvt)) {
                        reinterpret_cast<GrpPushFn>(gvt[0])(grp_vecs[g], teams[t]);
                    }
                }
            }
        }

        // 4. Null out source team pointers (mirrors 0x00B5A816..0x00B5A834)
        for (int i = 0; i < num_teams; ++i) {
            *reinterpret_cast<void**>(entries + i * 16 + 8) = nullptr;
        }

        int32_t cuid = safe_get_uid(comp);
        log_newgame_diag("group_stage_draw_4000 FALLBACK: comp_uid=%ld groups=%d teams=%d p1=%d p2=%d p3=%d (depth=%ld attempt=%u)",
                         static_cast<long>(cuid), num_groups, valid_teams, p1, p2, p3,
                         static_cast<long>(ctx->depth), static_cast<unsigned>(ctx->attempt));
    }

    if (grp_vecs) HeapFree(GetProcessHeap(), 0, grp_vecs);
    if (grp_caps) HeapFree(GetProcessHeap(), 0, grp_caps);
    if (teams)    HeapFree(GetProcessHeap(), 0, teams);
    if (nat_ids)  HeapFree(GetProcessHeap(), 0, nat_ids);
    if (can_mat)  HeapFree(GetProcessHeap(), 0, can_mat);
    if (assigned) HeapFree(GetProcessHeap(), 0, assigned);
}

static bool __fastcall hook_asi_seed_load(void* asi_seed, void* /*edx*/, void* stream) {
    bool ok = g_orig_asi_seed_load ? g_orig_asi_seed_load(asi_seed, stream) : false;
    if (ok && is_plausible_ptr(asi_seed)) {
        run_guarded_call(&sanitize_asi_seeding_zones_inner, asi_seed);
    }
    return ok;
}

static void __fastcall hook_group_stage_draw_4000(void* gs, void* /*edx*/, void* groups, uint32_t attempt_raw) {
    uint8_t attempt = static_cast<uint8_t>(attempt_raw & 0xFFu);
    if (!g_orig_group_stage_draw_4000 || should_fallback_group_draw_4000(attempt, g_gs_draw4000_depth)) {
        GroupDraw4kFallbackCtx ctx{ gs, groups, attempt, g_gs_draw4000_depth };
        run_guarded_call(&group_stage_draw_4000_fallback_inner, &ctx);
        return;
    }

    struct DepthScope {
        int32_t* p;
        explicit DepthScope(int32_t* ptr) : p(ptr) { ++(*p); }
        ~DepthScope() { --(*p); }
    } scope(&g_gs_draw4000_depth);

    g_orig_group_stage_draw_4000(gs, groups, attempt_raw);
}

using ExpireLoanContractFn = void (__thiscall*)(void* tm, void* person, void* contract, uint32_t a3, uint32_t a4, uint32_t a5);
static ExpireLoanContractFn g_orig_tm_expire_loan_contract = nullptr;
static uint32_t             g_tm_expire_loan_guard_cnt     = 0;

// Pure guard predicate for TRANSFER_MANAGER::expire_loan_contract @ 0x007C5F10:
// At 0x007C5F6B the engine calls pbase->vtable[+0x278]() -> ACTUAL_PLAYER* (EDI), and at
// 0x007C664C unconditionally dereferences [EDI + 4] (`mov edx, [edi + 4]`).
// If an ACTUAL_NON_PLAYER (where vtable[+0x278] returns NULL) has a legacy TRIAL/LOAN
// contract expiring (e.g. from pre-fix saves), EDI == 0 -> ACCESS_VIOLATION reading 0x00000004.
static bool should_guard_expire_loan_non_player(bool person_valid, bool has_actual_player) {
    return !person_valid || !has_actual_player;
}

struct ExpireLoanProbeCtx {
    void*   person;
    void*   contract;
    void*   pbase;
    void*   actual_player;
    uint8_t ct_type;
    bool    removed;
};

static void __cdecl probe_expire_loan_person_inner(void* raw) {
    auto* ctx = reinterpret_cast<ExpireLoanProbeCtx*>(raw);
    if (!ctx || !is_plausible_ptr(ctx->person)) return;
    uint8_t* p_raw = reinterpret_cast<uint8_t*>(ctx->person);
    int32_t* vbptr = *reinterpret_cast<int32_t**>(p_raw + 4);
    if (!is_plausible_ptr(vbptr)) return;
    int32_t vboff = vbptr[1];
    if (vboff < -0x4000 || vboff > 0x4000) return;
    void* pbase = p_raw + 4 + vboff;
    if (!is_plausible_ptr(pbase)) return;
    ctx->pbase = pbase;
    void** vt = *reinterpret_cast<void***>(pbase);
    if (!is_plausible_ptr(vt)) return;
    using GetPtrThisFn = void* (__thiscall*)(void*);
    void* ap = reinterpret_cast<GetPtrThisFn>(vt[0x278 / 4])(pbase);
    ctx->actual_player = ap;
    if (!ap && is_plausible_ptr(ctx->contract)) {
        void** cvt = *reinterpret_cast<void***>(ctx->contract);
        if (is_plausible_ptr(cvt)) {
            using GetTypeThisFn = uint8_t (__thiscall*)(void*);
            uint8_t ct_type = reinterpret_cast<GetTypeThisFn>(cvt[0x28 / 4])(ctx->contract);
            ctx->ct_type = ct_type;
            // Cleanly detach bogus LOAN(1)/TRIAL(2) contract from non-player so legacy saves
            // fall back to PERSON::club_team and stop re-triggering expire_loan_contract daily.
            if (ct_type == 1u || ct_type == 2u) {
                using RemoveCtThisFn = void (__thiscall*)(void*, void*);
                reinterpret_cast<RemoveCtThisFn>(vt[0x16C / 4])(pbase, ctx->contract);
                ctx->removed = true;
            }
        }
    }
}

static void __fastcall hook_tm_expire_loan_contract(
    void* tm, void* /*edx*/, void* person, void* contract, uint32_t a3, uint32_t a4, uint32_t a5) {
    ExpireLoanProbeCtx ctx{ person, contract, nullptr, nullptr, 0xFFu, false };
    bool ok = run_guarded_call(&probe_expire_loan_person_inner, &ctx);
    if (!ok || should_guard_expire_loan_non_player(ctx.pbase != nullptr, ctx.actual_player != nullptr)) {
        ++g_tm_expire_loan_guard_cnt;
        if (g_tm_expire_loan_guard_cnt <= 20u) {
            log_newgame_diag(
                "TM_EXPIRE_LOAN_GUARD #%u: skipped non-player expire_loan_contract "
                "(person=%p pbase=%p ct=%p ct_type=%u removed=%d probe_ok=%d)",
                static_cast<unsigned>(g_tm_expire_loan_guard_cnt),
                person, ctx.pbase, contract, static_cast<unsigned>(ctx.ct_type),
                ctx.removed ? 1 : 0, ok ? 1 : 0);
        }
        return;
    }
    if (g_orig_tm_expire_loan_contract) {
        g_orig_tm_expire_loan_contract(tm, person, contract, a3, a4, a5);
    }
}

// ============================================================================
// League-table head-to-head sort guard (2026-12-17)
// Crash: new game, ACCESS_VIOLATION @ 0x00B0BD06 inside 0x00B0BB00 (H2H tie-break sort,
// called from 0x00B0EACC). A table row held a garbage TEAM* (0x8C002600) and the engine
// called team->vtbl[0x10] on it. Here we validate every row before the sort; bad rows ->
// skip this H2H re-sort (only tie order is affected) and log it instead of crashing.
// ============================================================================
static constexpr uintptr_t VA_TABLE_H2H_SORT = 0x00B0BB00; // __cdecl void(row* rows /*stride 0x4C, +0 = TEAM* */, int8 count)
static constexpr uint32_t  H2H_ROW_STRIDE    = 0x4Cu;
using TableH2hSortFn = void (__cdecl*)(void* rows, uint32_t count);
static TableH2hSortFn g_orig_table_h2h_sort = nullptr;
static uint32_t g_h2h_guard_cnt = 0;

struct H2hCheckCtx { uint8_t* rows; uint32_t count; uint32_t cur; int bad_idx; uint32_t bad_val; };
struct H2hCallCtx  { void* rows; uint32_t count; };

static void __cdecl h2h_validate_rows_inner(void* raw) {
    H2hCheckCtx* c = reinterpret_cast<H2hCheckCtx*>(raw);
    for (uint32_t i = 0; i < c->count; ++i) {
        c->cur = i;
        void* team = *reinterpret_cast<void**>(c->rows + i * H2H_ROW_STRIDE);
        uintptr_t tv = reinterpret_cast<uintptr_t>(team);
        if (!is_plausible_ptr(team)) { c->bad_idx = static_cast<int>(i); c->bad_val = static_cast<uint32_t>(tv); return; }
        uintptr_t vt = *reinterpret_cast<uintptr_t*>(team); // a fault here is caught by the VEH guard
        if (vt < 0x00400000u || vt >= 0x015B4000u) { c->bad_idx = static_cast<int>(i); c->bad_val = static_cast<uint32_t>(tv); return; }
    }
}

static void __cdecl h2h_call_orig_inner(void* raw) {
    H2hCallCtx* c = reinterpret_cast<H2hCallCtx*>(raw);
    g_orig_table_h2h_sort(c->rows, c->count);
}

static void __cdecl hook_table_h2h_sort(void* rows, uint32_t count) {
    int8_t n = static_cast<int8_t>(count & 0xFFu);
    if (n <= 0) { g_orig_table_h2h_sort(rows, count); return; } // engine skips its loops itself
    H2hCheckCtx chk = { reinterpret_cast<uint8_t*>(rows), static_cast<uint32_t>(n), 0u, -1, 0u };
    bool ok = is_plausible_ptr(rows) && run_guarded_call(&h2h_validate_rows_inner, &chk);
    if (!ok && chk.bad_idx < 0) { chk.bad_idx = static_cast<int>(chk.cur); }
    if (!ok || chk.bad_idx >= 0) {
        ++g_h2h_guard_cnt;
        if (g_h2h_guard_cnt <= 50u) {
            log_newgame_diag("H2H_SORT_GUARD #%u: skipped head-to-head sort (rows=%p count=%d bad_row=%d team=0x%08X fault=%d)",
                             static_cast<unsigned>(g_h2h_guard_cnt), rows, static_cast<int>(n),
                             chk.bad_idx, static_cast<unsigned>(chk.bad_val), ok ? 0 : 1);
        }
        return;
    }
    H2hCallCtx cc = { rows, count };
    if (!run_guarded_call(&h2h_call_orig_inner, &cc)) {
        ++g_h2h_guard_cnt;
        log_newgame_diag("H2H_SORT_GUARD #%u: fault inside 0x00B0BB00 caught, sort skipped (rows=%p count=%d)",
                         static_cast<unsigned>(g_h2h_guard_cnt), rows, static_cast<int>(n));
    }
}

// ============================================================================
// LEAGUE_STAGE table sanitizer (2026-12-17, 2nd crash)
// After the H2H guard skipped a sort (rows=.. count=5 bad_row=2), the engine crashed
// again at 0x00C55D9B reading the same garbage TEAM* (0x8C000410). So the bad row must be
// removed from the table itself. Hook LEAGUE_STAGE::sort_table (0x00B0E9C0, vtable
// 0x01117F84 + 0x88, __thiscall, ret 0x10): before sorting, drop every row whose TEAM*
// is not a real engine object, compact the rows (stride 0x4C) and lower the row count
// (int8 at stage+0x20). Rows live at stage+0x1C.
// ============================================================================
static constexpr uintptr_t VA_LS_SORT_TABLE = 0x00B0E9C0;
using LsSortTableFn = uint32_t (__thiscall*)(void* stg, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
static LsSortTableFn g_orig_ls_sort_table = nullptr;
static uint32_t g_ls_sanitize_cnt = 0;

// stage -> competition map, filled by the COMP::attach_stage hook (season audit module),
// so the table sanitizer can say which competition a broken table belongs to.
struct StageCompRec { void* stage; uint32_t comp_uid; char name[48]; };
static constexpr uint32_t STAGE_COMP_MAP_SIZE = 4096u;
static StageCompRec g_stage_comp_map[STAGE_COMP_MAP_SIZE];
static uint32_t g_stage_comp_next = 0;
static const StageCompRec* find_stage_comp(void* stage) {
    for (uint32_t i = 0; i < STAGE_COMP_MAP_SIZE; ++i) {
        if (g_stage_comp_map[i].stage == stage) return &g_stage_comp_map[i];
    }
    return nullptr;
}
struct TeamPtrCheck { void* team; uintptr_t vt; int ok; };
static void __cdecl team_ptr_check_inner(void* raw) {
    TeamPtrCheck* c = reinterpret_cast<TeamPtrCheck*>(raw);
    c->ok = 0;
    c->vt = 0;
    if (!is_plausible_ptr(c->team)) return;
    uintptr_t vt = *reinterpret_cast<uintptr_t*>(c->team); // fault -> caught by VEH guard
    c->vt = vt;
    if (vt < 0x00400000u || vt >= 0x015B4000u) return;
    c->ok = 1;
}
// Returns the team's primary vtable, or 0 if the pointer is not a readable engine object.
static uintptr_t team_vtable_or_zero(void* team) {
    TeamPtrCheck c = { team, 0, 0 };
    if (!run_guarded_call(&team_ptr_check_inner, &c)) return 0;
    return c.ok ? c.vt : 0;
}

struct TeamUidCall { void* team; uint32_t uid; };
static void __cdecl team_uid_inner(void* raw) {
    TeamUidCall* c = reinterpret_cast<TeamUidCall*>(raw);
    using GetUidFn = uint32_t (__thiscall*)(void*);
    GetUidFn fn = reinterpret_cast<GetUidFn>((*reinterpret_cast<uintptr_t**>(c->team))[4]);
    c->uid = fn(c->team);
}
static uint32_t team_uid_guarded(void* team) {
    TeamUidCall c = { team, 0xFFFFFFFFu };
    if (!run_guarded_call(&team_uid_inner, &c)) return 0xFFFFFFFFu;
    return c.uid;
}

// The broken tables seen so far (Oceania setup) have a few real rows and then rows that were
// never filled (heap garbage such as 0x8C000400 / 0x8C000800, or a pointer to an unrelated object
// that happens to have a vtable). So: a row is valid only if its TEAM* has the same vtable as the
// first row, and the table is cut at the first invalid row (everything after it is treated as unfilled).
static void read_comp_best_name(const void* comp_db_rec, char* out, size_t cap);
struct LsOwnerNameArg { uint32_t uid; char* out; };
static void __cdecl ls_owner_name_inner(void* raw) {
    LsOwnerNameArg* a = reinterpret_cast<LsOwnerNameArg*>(raw);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    void* rec = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(a->uid));
    if (is_plausible_ptr(rec)) read_comp_best_name(rec, a->out, 48);
}

static constexpr uintptr_t VA_TEAM_VT_EARLY = 0x010EDF6Cu;      // TEAM (club teams)
static constexpr uintptr_t VA_NATTEAM_VT     = 0x0110194Cu;      // NATIONAL_TEAM (national sides)
static inline bool is_team_vt(uintptr_t vt) { return vt == VA_TEAM_VT_EARLY || vt == VA_NATTEAM_VT; }
static void sanitize_league_stage_rows(void* stg) {
    if (!is_plausible_ptr(stg)) return;
    uint8_t* s = reinterpret_cast<uint8_t*>(stg);
    uint8_t* rows = *reinterpret_cast<uint8_t**>(s + 0x1C);
    int n = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n <= 0 || !is_plausible_ptr(rows)) return;
    // v12: keep every row whose team is real, moving them up (whole 0x4C-byte rows, row index byte +4
    // renumbered), instead of cutting the table at the first bad row (that dropped real clubs after it).
    uintptr_t ref_vt = VA_TEAM_VT_EARLY;
    int keep = 0;
    int real_rows = 0;
    for (int i = 0; i < n; ++i)
        if (is_team_vt(team_vtable_or_zero(*reinterpret_cast<void**>(rows + static_cast<uint32_t>(i) * H2H_ROW_STRIDE)))) ++real_rows;
    if (real_rows == 0) return;   // never empty a table: nothing recognisable means it is not ours to judge
    uint32_t first_bad_val = 0;
    bool any_bad = false;
    for (int i = 0; i < n; ++i) {
        uint8_t* r = rows + static_cast<uint32_t>(i) * H2H_ROW_STRIDE;
        void* team = *reinterpret_cast<void**>(r);
        if (!is_team_vt(team_vtable_or_zero(team))) {
            if (!any_bad) first_bad_val = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(team));
            any_bad = true;
            continue;
        }
        if (keep != i) {
            uint8_t* d = rows + static_cast<uint32_t>(keep) * H2H_ROW_STRIDE;
            uint8_t tmp[H2H_ROW_STRIDE];
            for (uint32_t b = 0; b < H2H_ROW_STRIDE; ++b) tmp[b] = d[b];
            for (uint32_t b = 0; b < H2H_ROW_STRIDE; ++b) d[b] = r[b];
            for (uint32_t b = 0; b < H2H_ROW_STRIDE; ++b) r[b] = tmp[b];
            d[4] = static_cast<uint8_t>(keep);
        }
        ++keep;
    }
    if (!any_bad) return;
    s[0x20] = static_cast<uint8_t>(keep);
    {
        uint8_t* settings = *reinterpret_cast<uint8_t**>(s + 0x24);
        if (is_plausible_ptr(settings) && static_cast<int8_t>(settings[0x0B]) > keep)
            settings[0x0B] = static_cast<uint8_t>(keep);
    }
    ++g_ls_sanitize_cnt;
    if (g_ls_sanitize_cnt <= 50u) {
        char uids[160];
        int pos = 0;
        uids[0] = 0;
        for (int i = 0; i < keep && i < 8 && pos < 140; ++i) {
            void* team = *reinterpret_cast<void**>(rows + static_cast<uint32_t>(i) * H2H_ROW_STRIDE);
            pos += snprintf(uids + pos, sizeof(uids) - pos, "%s%u", i ? "," : "",
                            static_cast<unsigned>(team_uid_guarded(team)));
        }
        const StageCompRec* sc = find_stage_comp(stg);
        log_newgame_diag("LS_TABLE_SANITIZE #%u: comp_uid=%u comp=\"%s\" stage=%p rows=%p count %d -> %d (real rows kept=%d, first bad value=0x%08X team_vt=0x%08X) kept_team_uids=[%s]",
                         static_cast<unsigned>(g_ls_sanitize_cnt),
                         sc ? static_cast<unsigned>(sc->comp_uid) : 0u, sc ? sc->name : "?",
                         stg, rows, n, keep, keep,
                         static_cast<unsigned>(first_bad_val), static_cast<unsigned>(ref_vt), uids);
        {
            // try to name the owner: words +0x04/+0x14/+0x18 of the stage may point to the competition
            static const int offs[3] = { 0x04, 0x14, 0x18 };
            for (int k = 0; k < 3; ++k) {
                void* obj = *reinterpret_cast<void**>(s + offs[k]);
                if (team_vtable_or_zero(obj) < 0x00DF0000u) continue;   // real vtables live in .rdata
                uint32_t uid = team_uid_guarded(obj);
                char nm[48]; nm[0] = 0;
                DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
                if (uid != 0xFFFFFFFFu && uid != 0u && is_plausible_ptr(comp_db)) {
                    LsOwnerNameArg na{ uid, nm };
                    run_guarded_call(&ls_owner_name_inner, &na);
                }
                log_newgame_diag("LS_TABLE_SANITIZE #%u owner? stage+0x%02X=%p vt=0x%08X uid=%u comp=\"%s\"",
                                 static_cast<unsigned>(g_ls_sanitize_cnt), offs[k], obj,
                                 static_cast<unsigned>(team_vtable_or_zero(obj)), static_cast<unsigned>(uid), nm);
            }
        }
        const uint32_t* w = reinterpret_cast<const uint32_t*>(s);
        log_newgame_diag("LS_TABLE_SANITIZE #%u stage dump: %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X",
                         static_cast<unsigned>(g_ls_sanitize_cnt),
                         w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11], w[12], w[13], w[14], w[15]);
    }
}

// LEAGUE_STAGE fixture builder 0x00B0D800 (__thiscall, no args; 2026-12-18 crash @ 0x00B07E55, Asia new game):
// it takes the number of teams from the stage settings ([[stage+0x24]+0x0B], the league size the mod asked for)
// and qsorts that many table rows by team uid. When the division has fewer real clubs than that size, the tail
// rows are unfilled heap garbage and the uid comparator 0x00B07E40 crashes.
// Guard: count the real rows (same rule as the table sanitizer) and, if fewer than the settings size,
// lower the settings size and the row count to the real number before the fixtures are built.
static constexpr uintptr_t VA_LS_BUILD_FIXTURES = 0x00B0D800;
using LsBuildFixturesFn = void (__thiscall*)(void* stg);
static LsBuildFixturesFn g_orig_ls_build_fixtures = nullptr;
static uint32_t g_ls_fix_cnt = 0;

struct LsFixArg { void* stg; int skip; };
static void __cdecl ls_fixture_guard_inner(void* raw) {
    LsFixArg* a = reinterpret_cast<LsFixArg*>(raw);
    uint8_t* s = reinterpret_cast<uint8_t*>(a->stg);
    uint8_t* settings = *reinterpret_cast<uint8_t**>(s + 0x24);
    uint8_t* rows = *reinterpret_cast<uint8_t**>(s + 0x1C);
    if (!is_plausible_ptr(settings) || !is_plausible_ptr(rows)) return;
    int n_set  = static_cast<int>(static_cast<int8_t>(settings[0x0B]));
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n_set <= 0) return;
    uintptr_t ref_vt = team_vtable_or_zero(*reinterpret_cast<void**>(rows));
    int valid = 0;
    if (ref_vt != 0) {
        for (valid = 1; valid < n_set; ++valid) {
            void* team = *reinterpret_cast<void**>(rows + static_cast<uint32_t>(valid) * H2H_ROW_STRIDE);
            if (team_vtable_or_zero(team) != ref_vt) break;
        }
    }
    if (n_rows > 0 && valid > n_rows) valid = n_rows;
    if (valid >= n_set) return;
    ++g_ls_fix_cnt;
    if (g_ls_fix_cnt <= 50u) {
        const StageCompRec* sc = find_stage_comp(a->stg);
        log_newgame_diag("LS_FIXTURE_GUARD #%u: comp_uid=%u comp=\"%s\" stage=%p first_team_uid=%u league size %d but only %d real teams (row_count=%d) -> size set to %d%s",
                         static_cast<unsigned>(g_ls_fix_cnt),
                         sc ? static_cast<unsigned>(sc->comp_uid) : 0u, sc ? sc->name : "?",
                         a->stg, valid > 0 ? static_cast<unsigned>(team_uid_guarded(*reinterpret_cast<void**>(rows))) : 0u,
                         n_set, valid, n_rows, valid, valid < 2 ? " (fixtures skipped)" : "");
    }
    settings[0x0B] = static_cast<uint8_t>(valid);
    if (n_rows > valid) s[0x20] = static_cast<uint8_t>(valid);
    if (valid < 2) a->skip = 1;
}

static void __fastcall hook_ls_build_fixtures(void* stg, void* /*edx*/) {
    if (is_plausible_ptr(stg)) {
        LsFixArg arg{ stg, 0 };
        run_guarded_call(&ls_fixture_guard_inner, &arg);
        if (arg.skip) return;
    }
    g_orig_ls_build_fixtures(stg);
}

// LEAGUE_STAGE row init 0x00B0D4D0 (__thiscall, no args; called from 0x00B19677 and 0x00B74DFA).
// 2026-12-18 crash @ 0x00B0D5CE (CONCACAF + Oceania new game): the stage settings object ([stage+0x24])
// had a tie-break rule vector (settings+0x1C: vtable, data, count word at +0x24) with a NULL vtable,
// and the loop over tie rules called through it. Guard: if that vector is not a valid engine object,
// set its count to 0 (the loop is skipped; default tie-breaks apply) and log the stage and its competition.
static constexpr uintptr_t VA_LS_INIT_ROWS = 0x00B0D4D0;
using LsInitRowsFn = void (__thiscall*)(void* stg);
static LsInitRowsFn g_orig_ls_init_rows = nullptr;
static uint32_t g_ls_tie_fix_cnt = 0;

static void __cdecl ls_tievec_guard_inner(void* stg) {
    uint8_t* s = reinterpret_cast<uint8_t*>(stg);
    uint8_t* settings = *reinterpret_cast<uint8_t**>(s + 0x24);
    if (!is_plausible_ptr(settings)) return;
    uintptr_t vt = *reinterpret_cast<uintptr_t*>(settings + 0x1C);
    // the engine loop tests the count as a signed BYTE (cmp byte [settings+0x24], 0 / jle)
    int cnt = static_cast<int>(static_cast<int8_t>(settings[0x24]));
    static uint32_t s_seen = 0;
    if (++s_seen == 1u) {
        log_newgame_diag("LS_TIEVEC_GUARD active: first stage=%p settings=%p tie_vec_vt=0x%08X count=%d",
                         stg, settings, static_cast<unsigned>(vt), cnt);
    }
    if (vt >= 0x00400000u && vt < 0x015B4000u) return;
    if (cnt <= 0) {
        if (g_ls_tie_fix_cnt < 50u) {
            ++g_ls_tie_fix_cnt;
            log_newgame_diag("LS_TIEVEC_GUARD note: stage=%p settings=%p tie_vec_vt=0x%08X count=%d (no tie rules, left as is)",
                             stg, settings, static_cast<unsigned>(vt), cnt);
        }
        return;
    }
    *reinterpret_cast<int16_t*>(settings + 0x24) = 0;
    ++g_ls_tie_fix_cnt;
    if (g_ls_tie_fix_cnt <= 50u) {
        const StageCompRec* sc = find_stage_comp(stg);
        const uint32_t* w = reinterpret_cast<const uint32_t*>(settings);
        log_newgame_diag("LS_TIEVEC_GUARD #%u: comp_uid=%u comp=\"%s\" stage=%p settings=%p tie_vec_vt=0x%08X count=%d -> 0 | teams=%d | settings: %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X",
                         static_cast<unsigned>(g_ls_tie_fix_cnt),
                         sc ? static_cast<unsigned>(sc->comp_uid) : 0u, sc ? sc->name : "?",
                         stg, settings, static_cast<unsigned>(vt), cnt,
                         static_cast<int>(static_cast<int8_t>(settings[0x0B])),
                         w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11]);
    }
}

// Unfilled table slots (e.g. a 5-team group where only 2 clubs were found) keep heap garbage in the
// row's TEAM* field. The engine treats a NULL team as "not decided yet" in many places (fixtures,
// nation checks), but garbage crashes. After the rows are (re)initialised, turn garbage TEAM* into NULL.
static uint32_t g_ls_null_rows_cnt = 0;
static void __cdecl ls_null_garbage_rows_inner(void* stg) {
    uint8_t* s = reinterpret_cast<uint8_t*>(stg);
    uint8_t* settings = *reinterpret_cast<uint8_t**>(s + 0x24);
    uint8_t* rows = *reinterpret_cast<uint8_t**>(s + 0x1C);
    if (!is_plausible_ptr(settings) || !is_plausible_ptr(rows)) return;
    int n = static_cast<int>(static_cast<int8_t>(settings[0x0B]));
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n_rows >= 0 && n > n_rows) n = n_rows;   // rows array holds only n_rows entries
    if (n <= 0 || n > 64) return;
    int nulled = 0;
    for (int i = 0; i < n; ++i) {
        void** slot = reinterpret_cast<void**>(rows + static_cast<uint32_t>(i) * H2H_ROW_STRIDE);
        if (*slot != nullptr && team_vtable_or_zero(*slot) == 0) { *slot = nullptr; ++nulled; }
    }
    if (nulled > 0 && ++g_ls_null_rows_cnt <= 50u) {
        const StageCompRec* sc = find_stage_comp(stg);
        log_newgame_diag("LS_EMPTY_SLOTS #%u: comp_uid=%u comp=\"%s\" stage=%p size=%d empty(garbage->NULL)=%d",
                         static_cast<unsigned>(g_ls_null_rows_cnt),
                         sc ? static_cast<unsigned>(sc->comp_uid) : 0u, sc ? sc->name : "?",
                         stg, n, nulled);
    }
}

// v10: the LEAGUE_STAGE constructor 0x00B16BC0 sizes the rows array from the team list it is given
// (row count byte [stage+0x20]), but row init 0x00B0D4D0 and the fixture code loop over the settings size
// ([[stage+0x24]+0x0B]). Settings objects are per stage (created in LEAGUE_STAGE::start, deleted in the
// destructor), so when a group got fewer clubs than its nominal size, the size is set to the real row count
// before anything reads it (otherwise init writes past the rows array and later code reads NULL/garbage teams).
static uint32_t g_ls_size_sync_cnt = 0;
static void __cdecl ls_size_sync_inner(void* stg) {
    uint8_t* s = reinterpret_cast<uint8_t*>(stg);
    uint8_t* settings = *reinterpret_cast<uint8_t**>(s + 0x24);
    if (!is_plausible_ptr(settings)) return;
    int rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    int cap  = static_cast<int>(static_cast<int8_t>(settings[0x0B]));
    if (rows < 0 || cap <= rows) return;
    int meets = static_cast<int>(static_cast<int8_t>(settings[0x0A]));
    int8_t m  = static_cast<int8_t>(settings[0x0E]);
    if (m != -1 && static_cast<int>(m) == (cap - 1) * meets) {
        settings[0x0E] = static_cast<uint8_t>(rows > 0 ? (rows - 1) * meets : 0);
    }
    settings[0x0B] = static_cast<uint8_t>(rows);
    if (++g_ls_size_sync_cnt <= 60u) {
        const StageCompRec* sc = find_stage_comp(stg);
        log_newgame_diag("LS_SIZE_SYNC #%u: comp_uid=%u comp=\"%s\" stage=%p nominal size %d -> %d (real clubs in this group/table)",
                         static_cast<unsigned>(g_ls_size_sync_cnt),
                         sc ? static_cast<unsigned>(sc->comp_uid) : 0u, sc ? sc->name : "?",
                         stg, cap, rows);
    }
}

// v10: GROUP_STAGE::draw 0x00B5B970 (__thiscall, no args, returns the array of group team lists).
// 2026-12-18 South America new game: "Bahia State" (BRA_STATE_BAHIA, uid 309678, 13 places in the stock
// Brazilian rules) had participant entries with NULL / unreadable TEAM* (places with no existing club).
// The draw copied them into the groups, and every LEAGUE_STAGE built from a group then carried them
// (crashes 0x00C55D9B, 0x00B07E55, 0x00AFFAC6, 0x00B4C3C6, 0x00A18CD0 were all this one group).
// Fix at the source: before the draw, drop entries whose TEAM* is NULL or not a readable engine object
// (and duplicates), so the groups contain only real clubs. Runs on every draw, every season; a no-op
// when all entries are real. Entry layout: [gs+0x20] = entries (16 bytes each, TEAM* at +8), [gs+0x24] = count.
// A participant is real only if it is a TEAM object and, for a club team (type byte +0x40 == 0),
// its club pointer (+0x38) is a readable engine object. (2026-12-18: a TEAM with club == NULL crashed
// TEAM::get_nation 0x00A18CE0 at 0x00A18CE9.)
static constexpr uintptr_t VA_TEAM_VT = 0x010EDF6Cu;
struct TeamRealArg { void* t; int ok; };
static void __cdecl team_real_inner(void* raw) {
    TeamRealArg* a = reinterpret_cast<TeamRealArg*>(raw);
    uint8_t* tb = reinterpret_cast<uint8_t*>(a->t);
    if (tb[0x40] != 0) { a->ok = 1; return; }
    void* club = *reinterpret_cast<void**>(tb + 0x38);
    a->ok = (club != nullptr && team_vtable_or_zero(club) != 0) ? 1 : 0;
}
static bool team_is_real(void* t) {
    if (t == nullptr || !is_team_vt(team_vtable_or_zero(t))) return false;
    TeamRealArg a{ t, 0 };
    if (!run_guarded_call(&team_real_inner, &a)) return false;
    return a.ok != 0;
}

static constexpr uintptr_t VA_GS_DRAW = 0x00B5B970;
using GsDrawFn = void* (__thiscall*)(void* gs);
static GsDrawFn g_orig_gs_draw = nullptr;
static uint32_t g_gs_compact_cnt = 0;
static uint32_t g_gs_backfill_cnt = 0;
static uint32_t g_gs_mode_guard_cnt = 0;

// Pure unit-testable GROUP_STAGE::draw (0x00B5B970) slot & mode safety analyzer:
//   - Mode 1 (0x00B569A0, cfg_flags & 0x0001) and Mode 2 (0x00B572D0, cfg_flags & 0x0002) allocate
//     temporary Entry12[gs->count] but unconditionally iterate groups * first_group_cap (e.g. 8 * 5 = 40).
//     If compaction lowers gs->count below required_total (e.g. 40 -> 39 after removing 1 duplicate in
//     UEFA Europa League), 0x00B569A0 reads past Entry12[39] -> garbage ptr 0xFFFFFF00 -> 0xC0000005 crash
//     in TEAM::get_nation (0x00A18CE0) or infinite loop at 0x00B56C80!
//   - Fix (2-tier):
//       1) Backfill missing unique real teams up to min(n_before, required_total) whenever strict seeded
//          draw (cfg_flags & 0x0003) OR duplicates were removed (keeps 40/40 in UEL 8x5, 32/32 in UCL 8x4).
//       2) If pool exhaustion still leaves w_final < required_total under flags & 0x0003, temporarily clear
//          bits 0x0003 on cfg+0x0A across g_orig_gs_draw so 0x00B5BBB5 runs safely within the allocated buffer
//          and gs_compact_groups_inner trims trailing NULLs.
struct GsDrawSlotPlan {
    int  required_total;
    int  target_backfill_n;
    bool strict_seeded_mode;
};

static inline GsDrawSlotPlan gs_draw_slot_plan_pure(uint16_t cfg_flags,
                                                    int      n_before,
                                                    int      w_after,
                                                    int      dups,
                                                    int      groups,
                                                    const int* group_caps) {
    GsDrawSlotPlan p{};
    p.strict_seeded_mode = ((cfg_flags & 0x0003u) != 0u);
    int sum_caps = 0;
    int first_cap = 0;
    if (groups > 0 && groups <= 64 && group_caps) {
        first_cap = (group_caps[0] > 0) ? group_caps[0] : 0;
        for (int g = 0; g < groups; ++g) {
            if (group_caps[g] > 0) sum_caps += group_caps[g];
        }
    }
    int uniform_tot = (groups > 0 && first_cap > 0) ? (groups * first_cap) : 0;
    p.required_total = (uniform_tot > sum_caps) ? uniform_tot : sum_caps;
    if ((p.strict_seeded_mode || dups > 0) && p.required_total > w_after && n_before > w_after) {
        p.target_backfill_n = (p.required_total < n_before) ? p.required_total : n_before;
    } else {
        p.target_backfill_n = w_after;
    }
    return p;
}

static inline bool gs_draw_needs_mode_guard_pure(uint16_t cfg_flags, int w_final, int required_total) {
    return ((cfg_flags & 0x0003u) != 0u) && (required_total > 0) && (w_final < required_total);
}

static inline uint16_t gs_draw_safe_flags_pure(uint16_t cfg_flags) {
    return static_cast<uint16_t>(cfg_flags & ~0x0003u);
}

struct GsDrawArg {
    void*    gs;
    int      changed;
    int      before;
    int      after;
    int      required_total;
    uint8_t* cfg_ptr;
    uint16_t orig_flags;
    bool     need_mode_guard;
};

static void gs_comp_name(void* gs, uint32_t* out_uid, char* out_nm) {
    out_nm[0] = 0; *out_uid = 0;
    void** gvt = *reinterpret_cast<void***>(gs);
    if (!is_plausible_ptr(gvt)) return;
    using GetCompFn = void* (__thiscall*)(void*);
    void* comp = reinterpret_cast<GetCompFn>(gvt[0x44 / 4])(gs);
    if (team_vtable_or_zero(comp) == 0) return;
    uint32_t uid = team_uid_guarded(comp);
    if (uid == 0xFFFFFFFFu) return;
    *out_uid = uid;
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (uid != 0u && is_plausible_ptr(comp_db)) {
        LsOwnerNameArg na{ uid, out_nm };
        run_guarded_call(&ls_owner_name_inner, &na);
    }
}

// Safely backfills missing real unique teams into gs->entries[w .. target_n-1] from the same
// nation (domestic cups) or continent (continental cups like UEFA Europa League / UCL),
// strictly preferring unassigned senior clubs (cont_comp == nullptr) sorted by reputation!
static int gs_backfill_missing_entries_live(void* gs, uint8_t* ent, int w, int target_n,
                                            char* out_added_uids, size_t out_added_cap) {
    if (out_added_uids && out_added_cap > 0u) out_added_uids[0] = '\0';
    if (!is_plausible_ptr(gs) || !is_plausible_ptr(ent) || w <= 0 || target_n <= w) return 0;
    const int need = target_n - w;
    if (need <= 0 || need > 64) return 0;

    void* sample_t = *reinterpret_cast<void**>(ent + 8);
    if (!is_plausible_ptr(sample_t)) return 0;
    const uint8_t* stb = reinterpret_cast<const uint8_t*>(sample_t);
    const bool is_nat_comp = (stb[0x40] != 0u);
    const int32_t want_ttype = *reinterpret_cast<const int32_t*>(stb + 0x3C);

    void* comp = nullptr;
    void** gvt = *reinterpret_cast<void***>(gs);
    if (is_plausible_ptr(gvt) && is_plausible_ptr(gvt[0x44 / 4])) {
        using GetCompFn = void* (__thiscall*)(void*);
        comp = reinterpret_cast<GetCompFn>(gvt[0x44 / 4])(gs);
    }
    void* comp_cont = (is_plausible_ptr(comp)) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x54) : nullptr;
    void* comp_nat  = (is_plausible_ptr(comp)) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x58) : nullptr;
    if (!is_plausible_ptr(comp_cont)) comp_cont = nullptr;
    if (!is_plausible_ptr(comp_nat))  comp_nat  = nullptr;

    // Fallback continent derivation from sample_t if comp->continent is NULL on a continental cup
    if (!comp_nat && !comp_cont) {
        void* snat = nullptr;
        if (is_nat_comp) {
            snat = *reinterpret_cast<void* const*>(stb + 0x38);
        } else {
            void* scl = *reinterpret_cast<void* const*>(stb + 0x38);
            if (is_plausible_ptr(scl)) snat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(scl) + 0xDC);
        }
        if (is_plausible_ptr(snat)) {
            void* c = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(snat) + 0xC8);
            if (is_plausible_ptr(c)) comp_cont = c;
        }
    }

    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) || !is_plausible_ptr(team_db->arr->data)) return 0;
    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    if (t_cnt <= 0 || t_cnt > 500000) return 0;

    auto already_in_ent = [&](void* cand, int cur_w) -> bool {
        for (int k = 0; k < cur_w; ++k) {
            if (*reinterpret_cast<void* const*>(ent + static_cast<uint32_t>(k) * 16u + 8) == cand) return true;
        }
        return false;
    };

    int cur_w = w;
    int pos_str = 0;
    const uint8_t* tmpl_e = ent + static_cast<uint32_t>(w - 1) * 16u;

    for (int pick = 0; pick < need; ++pick) {
        void*   best_t    = nullptr;
        int32_t best_tier = -1; // 2 = unassigned cont_comp + active div, 1 = any unassigned, 0 = fallback
        int16_t best_rep  = -32768;

        for (int32_t i = 0; i < t_cnt; ++i) {
            void* t = get_array_elem(tarr, i);
            if (!is_plausible_ptr(t)) continue;
            const uint8_t* tb = reinterpret_cast<const uint8_t*>(t);
            if (is_nat_comp) {
                if (tb[0x40] == 0u) continue;
                if (*reinterpret_cast<const int32_t*>(tb + 0x3C) != want_ttype) continue;
                void* nat = *reinterpret_cast<void* const*>(tb + 0x38);
                if (!is_plausible_ptr(nat)) continue;
                void* ncont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xC8);
                if (!is_plausible_ptr(ncont)) continue; // skips dormant nations (MNE/GIB/KOS pre-activation)
                if (comp_cont && ncont != comp_cont) continue;
                if (!team_is_real(t) || already_in_ent(t, cur_w)) continue;
                int16_t rep = *reinterpret_cast<const int16_t*>(tb + 0x6C);
                if (!best_t || rep > best_rep) { best_t = t; best_tier = 2; best_rep = rep; }
            } else {
                if (tb[0x40] != 0u) continue;
                if (*reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue; // Senior first team only
                void* cl = *reinterpret_cast<void* const*>(tb + 0x38);
                if (!is_plausible_ptr(cl)) continue;
                const uint8_t* cb = reinterpret_cast<const uint8_t*>(cl);
                if ((cb[0xEC] & 0x20u) != 0u) continue; // Never extinct club!
                void* nat = *reinterpret_cast<void* const*>(cb + 0xDC);
                if (!is_plausible_ptr(nat)) continue;
                if (comp_nat) {
                    if (nat != comp_nat) continue;
                } else if (comp_cont) {
                    void* ncont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xC8);
                    if (ncont != comp_cont) continue;
                }
                int16_t rep = *reinterpret_cast<const int16_t*>(tb + 0x6C);
                void* cc1 = *reinterpret_cast<void* const*>(tb + 0xAC);
                void* cc2 = *reinterpret_cast<void* const*>(tb + 0xB4);
                void* div = *reinterpret_cast<void* const*>(tb + 0x54);
                int32_t tier = (cc1 == nullptr && cc2 == nullptr && is_plausible_ptr(div)) ? 2
                             : (cc1 == nullptr && cc2 == nullptr) ? 1 : 0;
                if (tier < best_tier || (tier == best_tier && rep <= best_rep)) continue;
                if (!team_is_real(t) || already_in_ent(t, cur_w)) continue;
                best_t = t; best_tier = tier; best_rep = rep;
            }
        }
        if (!best_t) break;
        uint8_t* dst = ent + static_cast<uint32_t>(cur_w) * 16u;
        for (int b = 0; b < 16; ++b) dst[b] = tmpl_e[b];
        *reinterpret_cast<void**>(dst + 8) = best_t;
        ++cur_w;
        if (out_added_uids && pos_str + 16 < static_cast<int>(out_added_cap)) {
            pos_str += snprintf(out_added_uids + pos_str, out_added_cap - static_cast<size_t>(pos_str),
                                "%s%u", pick ? "," : "", static_cast<unsigned>(team_uid_guarded(best_t)));
        }
    }
    return cur_w - w;
}

static void __cdecl gs_compact_entries_inner(void* raw) {
    GsDrawArg* a = reinterpret_cast<GsDrawArg*>(raw);
    uint8_t* gs  = reinterpret_cast<uint8_t*>(a->gs);
    uint8_t* ent = *reinterpret_cast<uint8_t**>(gs + 0x20);
    int n = static_cast<int>(*reinterpret_cast<int16_t*>(gs + 0x24));
    if (n <= 0 || n > 512 || !is_plausible_ptr(ent)) return;
    {
        int real = 0;
        for (int i = 0; i < n; ++i) if (team_is_real(*reinterpret_cast<void**>(ent + static_cast<uint32_t>(i) * 16u + 8))) ++real;
        if (real == 0) return;   // nothing drawn yet / placeholders only: leave untouched
    }
    int w = 0, nulls = 0, garbage = 0, dups = 0;
    uint32_t first_garbage = 0;
    for (int i = 0; i < n; ++i) {
        uint8_t* e = ent + static_cast<uint32_t>(i) * 16u;
        void* t = *reinterpret_cast<void**>(e + 8);
        if (t == nullptr) { ++nulls; continue; }
        if (!team_is_real(t)) {
            if (!garbage) first_garbage = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(t));
            ++garbage; continue;
        }
        bool dup = false;
        for (int k = 0; k < w; ++k) {
            if (*reinterpret_cast<void**>(ent + static_cast<uint32_t>(k) * 16u + 8) == t) { dup = true; break; }
        }
        if (dup) { ++dups; continue; }
        if (w != i) {
            uint8_t tmp[16];
            for (int b = 0; b < 16; ++b) tmp[b] = e[b];
            uint8_t* d = ent + static_cast<uint32_t>(w) * 16u;
            for (int b = 0; b < 16; ++b) d[b] = tmp[b];
        }
        ++w;
    }

    // Read GROUP_STAGE_CONFIG (groups, per-group caps, draw flags) BEFORE committing count!
    int groups = -1;
    int group_caps[64] = {};
    char caps[96]; caps[0] = 0;
    uint16_t cfg_flags = 0u;
    uint8_t* cfg = *reinterpret_cast<uint8_t**>(gs + 0x1C);
    if (is_plausible_ptr(cfg)) {
        groups = static_cast<int>(static_cast<int8_t>(cfg[8]));
        cfg_flags = *reinterpret_cast<const uint16_t*>(cfg + 0x0A);
        void* carr = cfg + 0x0C;
        void** cvt = *reinterpret_cast<void***>(carr);
        int pos = 0;
        if (is_plausible_ptr(cvt) && groups > 0 && groups <= 64) {
            using GetAtFn = void* (__thiscall*)(void*, int32_t);
            for (int g = 0; g < groups; ++g) {
                uint8_t* gc = reinterpret_cast<uint8_t*>(reinterpret_cast<GetAtFn>(cvt[0x28 / 4])(carr, g));
                int cap = is_plausible_ptr(gc) ? static_cast<int>(static_cast<int8_t>(gc[0x0B])) : -1;
                group_caps[g] = cap;
                if (pos < 80) pos += snprintf(caps + pos, sizeof(caps) - pos, "%s%d", g ? "," : "", cap);
            }
        }
    }

    GsDrawSlotPlan plan = gs_draw_slot_plan_pure(cfg_flags, n, w, dups, (groups > 0) ? groups : 0, group_caps);
    a->before         = n;
    a->required_total = plan.required_total;
    a->cfg_ptr        = is_plausible_ptr(cfg) ? cfg : nullptr;
    a->orig_flags     = cfg_flags;

    if (w == n && !gs_draw_needs_mode_guard_pure(cfg_flags, w, plan.required_total)) {
        a->after = w;
        return;
    }

    // Tier 1 Fix: Backfill missing unique real teams up to plan.target_backfill_n (e.g. 39 -> 40 for UEL 8x5)
    int w_pre_bf = w;
    int added = 0;
    char added_uids[128] = {};
    if (plan.target_backfill_n > w) {
        added = gs_backfill_missing_entries_live(a->gs, ent, w, plan.target_backfill_n, added_uids, sizeof(added_uids));
        w += added;
    }

    // Clear the now-unused tail so nothing can read stale copies
    for (int i = w; i < n; ++i) *reinterpret_cast<void**>(ent + static_cast<uint32_t>(i) * 16u + 8) = nullptr;
    *reinterpret_cast<int16_t*>(gs + 0x24) = static_cast<int16_t>(w);
    a->after = w;
    a->changed = (w != n || added > 0) ? 1 : 0;
    // Tier 2 Safety Shield: if w is STILL < required_total under seeded/potted draw (0x00B569A0/0x00B572D0),
    // temporarily bypass bits 0x0003 across g_orig_gs_draw to prevent heap over-read / infinite loop!
    a->need_mode_guard = gs_draw_needs_mode_guard_pure(cfg_flags, w, plan.required_total);

    if (added > 0 && ++g_gs_backfill_cnt <= 60u) {
        uint32_t cuid = 0; char cname[48];
        gs_comp_name(a->gs, &cuid, cname);
        log_newgame_diag("GS_DRAW_BACKFILL #%u: comp_uid=%u comp=\"%s\" flags=0x%04X filled=%d (%d->%d/%d, dup=%d empty=%d) added_uids=[%s]",
                         static_cast<unsigned>(g_gs_backfill_cnt), static_cast<unsigned>(cuid), cname,
                         static_cast<unsigned>(cfg_flags), added, w_pre_bf, w, plan.required_total,
                         dups, nulls, added_uids);
    }
    if (a->changed && ++g_gs_compact_cnt <= 60u) {
        uint32_t cuid = 0; char cname[48];
        gs_comp_name(a->gs, &cuid, cname);
        char kept[200]; int pos = 0; kept[0] = 0;
        for (int i = 0; i < w && i < 16 && pos < 180; ++i) {
            void* t = *reinterpret_cast<void**>(ent + static_cast<uint32_t>(i) * 16u + 8);
            pos += snprintf(kept + pos, sizeof(kept) - pos, "%s%u", i ? "," : "", static_cast<unsigned>(team_uid_guarded(t)));
        }
        log_newgame_diag("GS_DRAW_COMPACT #%u: comp_uid=%u comp=\"%s\" places=%d real_clubs=%d (after_bf=%d empty=%d unreadable=%d first=0x%08X dup=%d) groups=%d nominal_sizes=[%s] kept_uids=[%s]%s",
                         static_cast<unsigned>(g_gs_compact_cnt), static_cast<unsigned>(cuid), cname,
                         n, w_pre_bf, w, nulls, garbage, static_cast<unsigned>(first_garbage), dups, groups, caps, kept,
                         (groups > 0 && w < 2 * groups) ? " WARNING: fewer than 2 clubs per group" : "");
    }
}

// v11: the draw's result is an array of TEAM_STEP_ARRAY (one per group: data +4 = TEAM*[], count word +8).
// 2026-12-18 log: the input list was clean, but a group list came back with 5 slots and only 2 real clubs
// (NULL / garbage / TEAM without club). So every group list is cleaned right after the draw, before any
// LEAGUE_STAGE is built from it: only real teams stay, in order, count lowered. Every draw, every season.
static uint32_t g_gs_group_fix_cnt = 0;
struct GsPostArg { void* gs; void* res; int pre_changed; };
static void __cdecl gs_compact_groups_inner(void* raw) {
    GsPostArg* a = reinterpret_cast<GsPostArg*>(raw);
    if (!is_plausible_ptr(a->res)) return;
    uint8_t* arr = reinterpret_cast<uint8_t*>(a->res);
    if (team_vtable_or_zero(arr) == 0) return;
    void** avt = *reinterpret_cast<void***>(arr);
    int g = static_cast<int>(static_cast<int8_t>(arr[8]));
    if (!is_plausible_ptr(avt) || g <= 0 || g > 64) return;
    using GetAtFn = void* (__thiscall*)(void*, int32_t);
    char before[128], after[128]; int pb = 0, pa = 0; before[0] = after[0] = 0;
    int removed = 0;
    for (int i = 0; i < g; ++i) {
        uint8_t* v = reinterpret_cast<uint8_t*>(reinterpret_cast<GetAtFn>(avt[0x28 / 4])(arr, i));
        int c = -1, w = -1;
        if (is_plausible_ptr(v) && team_vtable_or_zero(v) == 0x00EB4ECCu) {
            void** data = *reinterpret_cast<void***>(v + 4);
            c = static_cast<int>(*reinterpret_cast<uint16_t*>(v + 8));
            w = c;
            int real = 0;
            if (c > 0 && c <= 256 && is_plausible_ptr(data))
                for (int k = 0; k < c; ++k) if (team_is_real(data[k])) ++real;
            if (real > 0) {
                w = 0;
                for (int k = 0; k < c; ++k) {
                    void* t = data[k];
                    if (!team_is_real(t)) continue;
                    bool dup = false;
                    for (int j = 0; j < w; ++j) if (data[j] == t) { dup = true; break; }
                    if (dup) continue;
                    data[w++] = t;
                }
                for (int k = w; k < c; ++k) data[k] = nullptr;
                if (w != c) {
                    *reinterpret_cast<uint16_t*>(v + 8) = static_cast<uint16_t>(w);
                    removed += c - w;
                }
            }
        }
        if (pb < 110) pb += snprintf(before + pb, sizeof(before) - pb, "%s%d", i ? "," : "", c);
        if (pa < 110) pa += snprintf(after + pa, sizeof(after) - pa, "%s%d", i ? "," : "", w);
    }
    if ((removed > 0 || a->pre_changed) && ++g_gs_group_fix_cnt <= 60u) {
        uint32_t cuid = 0; char cname[48];
        gs_comp_name(a->gs, &cuid, cname);
        log_newgame_diag("GS_GROUPS_FIX #%u: comp_uid=%u comp=\"%s\" groups=%d slots per group=[%s] -> real clubs per group=[%s] (removed %d empty/invalid)%s",
                         static_cast<unsigned>(g_gs_group_fix_cnt), static_cast<unsigned>(cuid), cname,
                         g, before, after, removed,
                         removed > 0 ? "" : " (input list was already cleaned)");
    }
}

// v11: LEAGUE_STAGE constructor 0x00B16BC0 (__thiscall(this, int8 group_idx, TEAM_STEP_ARRAY* teams, GROUP_STAGE* parent), ret 0x0C).
// It sizes the table rows from teams->count and copies every element as a row TEAM*. Callers: 0x00B5D133
// (GROUP_STAGE::start), 0x00BB5A0D / 0x00BB5BFB (Brazilian state leagues). Cleaning the list here catches every
// path that builds a group/table from a team list, whatever draw mode produced it.
using LsGrpCtorFn = void* (__thiscall*)(void* self, int32_t idx, void* teams, void* parent);
static LsGrpCtorFn g_orig_ls_ctor = nullptr;
static uint32_t g_ls_ctor_fix_cnt = 0;
struct LsCtorArg { void* teams; void* parent; int idx; };
static void __cdecl ls_ctor_clean_inner(void* raw) {
    LsCtorArg* a = reinterpret_cast<LsCtorArg*>(raw);
    uint8_t* v = reinterpret_cast<uint8_t*>(a->teams);
    if (team_vtable_or_zero(v) != 0x00EB4ECCu) return;   // TEAM_STEP_ARRAY only
    void** data = *reinterpret_cast<void***>(v + 4);
    int c = static_cast<int>(*reinterpret_cast<uint16_t*>(v + 8));
    if (c <= 0 || c > 256 || !is_plausible_ptr(data)) return;
    // only lists that already hold real clubs are touched (an all-empty list may be a "filled later" table);
    // empty (NULL) places are removed only for groups of a GROUP_STAGE (they are drawn from known clubs),
    // elsewhere only unreadable pointers and teams without a club are removed.
    int real = 0;
    for (int k = 0; k < c; ++k) if (team_is_real(data[k])) ++real;
    if (real == 0) return;
    // v12: an empty (NULL) place in a table that already has real clubs is never filled later in these
    // competitions (2026-12-18: "Gaucho State" table of 15 with 14 real clubs + 1 empty place), and the
    // engine dereferences every row's team at start, so empty places are removed in every table.
    int w = 0;
    for (int k = 0; k < c; ++k) {
        void* t = data[k];
        if (!team_is_real(t)) continue;
        bool dup = false;
        for (int j = 0; j < w; ++j) if (data[j] == t) { dup = true; break; }
        if (dup) continue;
        data[w++] = t;
    }
    if (w == c) return;
    for (int k = w; k < c; ++k) data[k] = nullptr;
    *reinterpret_cast<uint16_t*>(v + 8) = static_cast<uint16_t>(w);
    if (++g_ls_ctor_fix_cnt <= 60u) {
        uint32_t cuid = 0; char cname[48]; cname[0] = 0;
        if (team_vtable_or_zero(a->parent) != 0) gs_comp_name(a->parent, &cuid, cname);
        char kept[160]; int pos = 0; kept[0] = 0;
        for (int k = 0; k < w && k < 12 && pos < 140; ++k)
            pos += snprintf(kept + pos, sizeof(kept) - pos, "%s%u", k ? "," : "", static_cast<unsigned>(team_uid_guarded(data[k])));
        log_newgame_diag("LS_BUILD_FIX #%u: comp_uid=%u comp=\"%s\" group %d: %d slots -> %d real clubs [%s]%s",
                         static_cast<unsigned>(g_ls_ctor_fix_cnt), static_cast<unsigned>(cuid), cname,
                         a->idx, c, w, kept, w < 2 ? " WARNING: group has fewer than 2 clubs" : "");
    }
}
static void* __fastcall hook_ls_ctor(void* self, void* /*edx*/, int32_t idx, void* teams, void* parent) {
    LsCtorArg a{ teams, parent, static_cast<int>(static_cast<int8_t>(idx & 0xFF)) };
    run_guarded_call(&ls_ctor_clean_inner, &a);
    return g_orig_ls_ctor(self, idx, teams, parent);
}

static void* __fastcall hook_gs_draw(void* gs, void* /*edx*/) {
    GsDrawArg arg{ gs, 0, 0, 0, 0, nullptr, 0u, false };
    if (is_plausible_ptr(gs)) run_guarded_call(&gs_compact_entries_inner, &arg);
    bool mode_guarded = false;
    if (arg.need_mode_guard && is_plausible_ptr(arg.cfg_ptr)) {
        uint16_t safe_f = gs_draw_safe_flags_pure(arg.orig_flags);
        *reinterpret_cast<uint16_t*>(arg.cfg_ptr + 0x0A) = safe_f;
        mode_guarded = true;
        if (++g_gs_mode_guard_cnt <= 30u) {
            uint32_t cuid = 0; char cname[48];
            gs_comp_name(gs, &cuid, cname);
            log_newgame_diag("GS_DRAW_MODE_GUARD #%u: comp_uid=%u comp=\"%s\" w=%d < required=%d -> bypassed seeded draw 0x%04X -> 0x%04X",
                             static_cast<unsigned>(g_gs_mode_guard_cnt), static_cast<unsigned>(cuid), cname,
                             arg.after, arg.required_total, static_cast<unsigned>(arg.orig_flags), static_cast<unsigned>(safe_f));
        }
    }
    void* res = g_orig_gs_draw(gs);
    if (mode_guarded && is_plausible_ptr(arg.cfg_ptr)) {
        *reinterpret_cast<uint16_t*>(arg.cfg_ptr + 0x0A) = arg.orig_flags;
    }
    GsPostArg pa{ gs, res, arg.changed || mode_guarded };
    run_guarded_call(&gs_compact_groups_inner, &pa);
    return res;
}

static void __fastcall hook_ls_init_rows(void* stg, void* /*edx*/) {
    if (is_plausible_ptr(stg)) run_guarded_call(&ls_size_sync_inner, stg);
    if (is_plausible_ptr(stg)) run_guarded_call(&ls_tievec_guard_inner, stg);
    g_orig_ls_init_rows(stg);
    if (is_plausible_ptr(stg)) run_guarded_call(&ls_null_garbage_rows_inner, stg);
}

// Match venue picker 0x00B4C3C0 (__thiscall, 3 args, ret 0x0C; called from 0x00B4D334 when a fixture gets
// its stadium). 2026-12-18 crash @ 0x00B4C3C6: the fixture's team was an unresolved slot value (0x80000170)
// from a group that has fewer real clubs than places. Guard: if the team is not a readable engine object,
// return NULL (the caller already handles "no venue found").
using VenuePickFn = void* (__thiscall*)(void*, void*, void*, void*);
static VenuePickFn g_orig_venue_pick = nullptr;
static uint32_t g_venue_guard_cnt = 0;
static void* __fastcall hook_venue_pick(void* self, void* /*edx*/, void* team, void* a2, void* a3) {
    if (team != nullptr && team_vtable_or_zero(team) == 0) {
        if (++g_venue_guard_cnt <= 30u) {
            log_newgame_diag("VENUE_GUARD #%u: fixture team %p is not a real team -> no venue (0x00B4C3C0)",
                             static_cast<unsigned>(g_venue_guard_cnt), team);
        }
        return nullptr;
    }
    return g_orig_venue_pick(self, team, a2, a3);
}

// Nation comparison helpers 0x00AFFA20 / 0x00AFFAA0 (__cdecl bool(NATION*, NATION*)), used by the
// fixture/region checks in 0x00B007C0. They already treat NULL as "no nation", but a garbage team gives
// a garbage nation (2026-12-18 crash @ 0x00AFFAC6). Guard: a non-NULL argument that is not a readable
// engine object is treated like NULL (result false).
using NatCmpFn = uint8_t (__cdecl*)(void*, void*);
static NatCmpFn g_orig_nat_cmp_a = nullptr;
static NatCmpFn g_orig_nat_cmp_b = nullptr;
static uint32_t g_nat_cmp_guard_cnt = 0;
static bool nat_arg_bad(void* p) { return p != nullptr && team_vtable_or_zero(p) == 0; }
static void note_nat_cmp(const char* which, void* a, void* b) {
    if (++g_nat_cmp_guard_cnt <= 30u) {
        log_newgame_diag("NAT_CMP_GUARD #%u (%s): bad nation pointer a=%p b=%p -> treated as no nation",
                         static_cast<unsigned>(g_nat_cmp_guard_cnt), which, a, b);
    }
}
static uint8_t __cdecl hook_nat_cmp_a(void* a, void* b) {
    if (nat_arg_bad(a) || nat_arg_bad(b)) { note_nat_cmp("0x00AFFA20", a, b); return 0; }
    return g_orig_nat_cmp_a(a, b);
}
static uint8_t __cdecl hook_nat_cmp_b(void* a, void* b) {
    if (nat_arg_bad(a) || nat_arg_bad(b)) { note_nat_cmp("0x00AFFAA0", a, b); return 0; }
    return g_orig_nat_cmp_b(a, b);
}

// v14: CLUB method 0x00A29E90 (__thiscall(CLUB*, int8 flag) -> bool; reads [club+0x6C] count and the team array at +0x64).
// 2026-12-18 crash @ 0x00A29E94 (CONCACAF + Oceania new game, ECX = NULL): called from the person valuation
// 0x00892540 (block at 0x008925AF only checks the person's team, not the club argument). Later code in that function
// already treats a NULL club as "no club", so a NULL / unreadable club answers false here. ~60 callers share the guard.
using ClubFlagFn = uint8_t (__thiscall*)(void* club, int32_t flag);
static ClubFlagFn g_orig_club_flag = nullptr;
static uint32_t g_club_null_cnt = 0;
static uint8_t __fastcall hook_club_flag(void* club, void* /*edx*/, int32_t flag) {
    if (club == nullptr || team_vtable_or_zero(club) == 0) {
        if (++g_club_null_cnt <= 30u) {
            log_newgame_diag("CLUB_NULL_GUARD #%u: 0x00A29E90 called with club=%p from 0x%08X -> false",
                             static_cast<unsigned>(g_club_null_cnt), club,
                             static_cast<unsigned>(reinterpret_cast<uintptr_t>(__builtin_return_address(0))));
        }
        return 0;
    }
    return g_orig_club_flag(club, flag);
}

// v15: nation adjustment 0x00A7B300 (__thiscall(this, int* value, DIVISION* div, NATION* nat, a4, a5, a6), ret 0x18).
// It reads *value, applies nation-specific rules (several read the division, e.g. Denmark checks div uid 7) and
// writes *value back; with nat == NULL it returns at once and leaves *value unchanged.
// 2026-12-18 crash @ 0x00A7BB83 (Europe new game): div == NULL for a person whose team has no club / division
// (same person as the CLUB_NULL_GUARD just before). Guard: no division -> call with nat = NULL (no nation adjustment).
using NatAdjFn = uint32_t (__thiscall*)(void* self, void* value, void* div, void* nat, uint32_t a4, uint32_t a5, uint32_t a6);
static NatAdjFn g_orig_nat_adj = nullptr;
static uint32_t g_nat_adj_guard_cnt = 0;
static uint32_t __fastcall hook_nat_adj(void* self, void* /*edx*/, void* value, void* div, void* nat,
                                        uint32_t a4, uint32_t a5, uint32_t a6) {
    if (nat != nullptr && (div == nullptr || team_vtable_or_zero(div) == 0)) {
        if (++g_nat_adj_guard_cnt <= 30u) {
            log_newgame_diag("NAT_ADJ_GUARD #%u: 0x00A7B300 division=%p nation_uid=%u from 0x%08X -> no nation adjustment",
                             static_cast<unsigned>(g_nat_adj_guard_cnt), div,
                             static_cast<unsigned>(team_uid_guarded(nat)),
                             static_cast<unsigned>(reinterpret_cast<uintptr_t>(__builtin_return_address(0))));
        }
        nat = nullptr;
    }
    return g_orig_nat_adj(self, value, div, nat, a4, a5, a6);
}

static uint32_t __fastcall hook_ls_sort_table(void* stg, void* /*edx*/, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4) {
    // v12: 2026-12-18 crash @ 0x00B0EA5E: the sort also loops over the tie-rule vector ([settings+0x1C], count byte
    // +0x24) and called through a NULL vtable (a "Gaucho State" table). Same guard as at row init.
    if (is_plausible_ptr(stg)) run_guarded_call(&ls_tievec_guard_inner, stg);
    sanitize_league_stage_rows(stg);
    return g_orig_ls_sort_table(stg, a1, a2, a3, a4);
}

static void* __fastcall hook_team_get_nation(void* team);
static bool install_club_nation_89651e_guard();
static void install_germany_pyramid();
static void install_italy_pyramid();
static void install_serbia_pyramid();
static void install_ukraine_pyramid();
static void install_russia_pyramid_hooks();
static void install_fra_esp_modern_hooks();
static void install_league_stage_sanitizer() {
    static const uint8_t exp_ls_sort[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    g_orig_ls_sort_table = reinterpret_cast<LsSortTableFn>(
        install_hook(VA_LS_SORT_TABLE, exp_ls_sort, sizeof(exp_ls_sort),
                     reinterpret_cast<void*>(&hook_ls_sort_table), true));
    static const uint8_t exp_venue[6] = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C };
    g_orig_venue_pick = reinterpret_cast<VenuePickFn>(install_hook(0x00B4C3C0u, exp_venue, sizeof(exp_venue),
                                                                   reinterpret_cast<void*>(&hook_venue_pick), true));
    log_newgame_diag("Venue guard installed: 0x00B4C3C0=%d", g_orig_venue_pick != nullptr);
    static const uint8_t exp_nat_cmp[6] = { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x57 };
    g_orig_nat_cmp_a = reinterpret_cast<NatCmpFn>(install_hook(0x00AFFA20u, exp_nat_cmp, sizeof(exp_nat_cmp),
                                                               reinterpret_cast<void*>(&hook_nat_cmp_a), true));
    g_orig_nat_cmp_b = reinterpret_cast<NatCmpFn>(install_hook(0x00AFFAA0u, exp_nat_cmp, sizeof(exp_nat_cmp),
                                                               reinterpret_cast<void*>(&hook_nat_cmp_b), true));
    log_newgame_diag("Nation-compare guards installed: 0x00AFFA20=%d 0x00AFFAA0=%d",
                     g_orig_nat_cmp_a != nullptr, g_orig_nat_cmp_b != nullptr);
    static const uint8_t exp_ls_init[7] = { 0x83, 0xEC, 0x08, 0x53, 0x57, 0x8B, 0xF9 };
    g_orig_ls_init_rows = reinterpret_cast<LsInitRowsFn>(
        install_hook(VA_LS_INIT_ROWS, exp_ls_init, sizeof(exp_ls_init),
                     reinterpret_cast<void*>(&hook_ls_init_rows), true));
    if (g_orig_ls_init_rows) {
        log_newgame_diag("LEAGUE_STAGE tie-rule guard installed (0x00B0D4D0)");
    } else {
        log_gfx_error("LEAGUE_STAGE tie-rule guard hook failed (0x00B0D4D0 bytes mismatch)");
    }
    static const uint8_t exp_club_flag[8] = { 0x56, 0x57, 0x8B, 0xF9, 0x80, 0x7F, 0x6C, 0x00 };
    g_orig_club_flag = reinterpret_cast<ClubFlagFn>(
        install_hook(0x00A29E90u, exp_club_flag, sizeof(exp_club_flag),
                     reinterpret_cast<void*>(&hook_club_flag), true));
    static const uint8_t exp_nat_adj[8] = { 0x83, 0xEC, 0x08, 0x0F, 0xBF, 0x44, 0x24, 0x18 };
    g_orig_nat_adj = reinterpret_cast<NatAdjFn>(
        install_hook(0x00A7B300u, exp_nat_adj, sizeof(exp_nat_adj),
                     reinterpret_cast<void*>(&hook_nat_adj), true));
    bool ok_89651e = install_club_nation_89651e_guard();
    log_newgame_diag("CLUB null guard installed: 0x00A29E90=%d | nation-adjust guard 0x00A7B300=%d | club+0xDC guard 0x0089651E=%d",
                     g_orig_club_flag != nullptr, g_orig_nat_adj != nullptr, ok_89651e ? 1 : 0);
    static const uint8_t exp_team_nat[7] = { 0x80, 0x79, 0x40, 0x00, 0x8B, 0x41, 0x38 };
    void* tn_ok = install_hook(0x00A18CE0u, exp_team_nat, sizeof(exp_team_nat),
                               reinterpret_cast<void*>(&hook_team_get_nation), false);
    log_newgame_diag("TEAM::get_nation guard installed: 0x00A18CE0=%d", tn_ok != nullptr);
    static const uint8_t exp_gs_draw[5] = { 0x83, 0xEC, 0x10, 0x53, 0x55 };
    g_orig_gs_draw = reinterpret_cast<GsDrawFn>(
        install_hook(VA_GS_DRAW, exp_gs_draw, sizeof(exp_gs_draw),
                     reinterpret_cast<void*>(&hook_gs_draw), true));
    static const uint8_t exp_ls_ctor[7] = { 0x6A, 0xFF, 0x68, 0x14, 0xCE, 0xDE, 0x00 };
    g_orig_ls_ctor = reinterpret_cast<LsGrpCtorFn>(
        install_hook(0x00B16BC0u, exp_ls_ctor, sizeof(exp_ls_ctor),
                     reinterpret_cast<void*>(&hook_ls_ctor), true));
    log_newgame_diag("GROUP_STAGE draw compaction installed: 0x00B5B970=%d | LEAGUE_STAGE build clean 0x00B16BC0=%d",
                     g_orig_gs_draw != nullptr, g_orig_ls_ctor != nullptr);
    static const uint8_t exp_ls_fix[7] = { 0x6A, 0xFF, 0x68, 0x1B, 0xC7, 0xDE, 0x00 };
    g_orig_ls_build_fixtures = reinterpret_cast<LsBuildFixturesFn>(
        install_hook(VA_LS_BUILD_FIXTURES, exp_ls_fix, sizeof(exp_ls_fix),
                     reinterpret_cast<void*>(&hook_ls_build_fixtures), true));
    if (g_orig_ls_build_fixtures) {
        log_newgame_diag("LEAGUE_STAGE fixture guard installed (0x00B0D800)");
    } else {
        log_gfx_error("LEAGUE_STAGE fixture guard hook failed (0x00B0D800 bytes mismatch)");
    }
    if (g_orig_ls_sort_table) {
        log_newgame_diag("LEAGUE_STAGE table sanitizer installed (0x00B0E9C0)");
    } else {
        log_gfx_error("LEAGUE_STAGE table sanitizer hook failed (0x00B0E9C0 bytes mismatch)");
    }
}

static void install_table_h2h_sort_guard() {
    static const uint8_t exp_h2h[7] = { 0x6A, 0xFF, 0x68, 0x4B, 0xC6, 0xDE, 0x00 };
    g_orig_table_h2h_sort = reinterpret_cast<TableH2hSortFn>(
        install_hook(VA_TABLE_H2H_SORT, exp_h2h, sizeof(exp_h2h),
                     reinterpret_cast<void*>(&hook_table_h2h_sort), true));
    if (g_orig_table_h2h_sort) {
        log_newgame_diag("H2H sort guard installed (0x00B0BB00)");
    } else {
        log_gfx_error("H2H sort guard hook failed (0x00B0BB00 bytes mismatch)");
    }
}

static void install_group_draw_and_asi_safety_hooks() {
    static const uint8_t exp_asi_load[8] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFF };
    static const uint8_t exp_gs_4000[7]  = { 0x6A, 0xFF, 0x68, 0x90, 0x01, 0xDF, 0x00 };
    static const uint8_t exp_exp_loan[7] = { 0x6A, 0xFF, 0x68, 0xA6, 0x8F, 0xDC, 0x00 };

    g_orig_asi_seed_load = reinterpret_cast<AsiSeedLoadFn>(
        install_hook(VA_ASI_SEED_LOAD, exp_asi_load, sizeof(exp_asi_load),
                     reinterpret_cast<void*>(&hook_asi_seed_load), true));
    g_orig_group_stage_draw_4000 = reinterpret_cast<GroupStageDraw4kFn>(
        install_hook(VA_GROUP_STAGE_DRAW_4000, exp_gs_4000, sizeof(exp_gs_4000),
                     reinterpret_cast<void*>(&hook_group_stage_draw_4000), true));
    g_orig_tm_expire_loan_contract = reinterpret_cast<ExpireLoanContractFn>(
        install_hook(VA_TM_EXPIRE_LOAN_CONTRACT, exp_exp_loan, sizeof(exp_exp_loan),
                     reinterpret_cast<void*>(&hook_tm_expire_loan_contract), true));

    if (!g_orig_asi_seed_load || !g_orig_group_stage_draw_4000 || !g_orig_tm_expire_loan_contract) {
        log_gfx_error("Safety hook failed (asi_load=%d gs_draw4k=%d tm_exp_loan=%d)",
                      g_orig_asi_seed_load != nullptr,
                      g_orig_group_stage_draw_4000 != nullptr,
                      g_orig_tm_expire_loan_contract != nullptr);
    } else {
        log_newgame_diag("Safety hooks installed (ASI_SEEDING::load @ 0x00C1B940, GROUP_STAGE::draw_4000 @ 0x00B5A4D0, TM::expire_loan_contract @ 0x007C5F10)");
    }
    install_table_h2h_sort_guard();
    install_league_stage_sanitizer();
    install_germany_pyramid();
    install_italy_pyramid();
    install_serbia_pyramid();
    install_ukraine_pyramid();
    install_russia_pyramid_hooks();
    install_fra_esp_modern_hooks();
}

static void __fastcall hook_asi_region_ctor(void* asi_reg, void* /*edx*/) {
    // VA_ASI_REGION_CTOR (0x00C1AD40) is void __thiscall init() — always operate on asi_reg, never EAX!
    if (g_orig_asi_region_ctor) g_orig_asi_region_ctor(asi_reg);
    if (g_no_cont_cups || !is_plausible_ptr(asi_reg)) return;

    uint8_t* base = reinterpret_cast<uint8_t*>(asi_reg);
    uint32_t added = 0;
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        const WorldLeagueEntry& e = g_world_leagues[i];
        if (e.cont_rid != 1 || e.d1_uid == 0) continue;
        bool present =
            u32_vec_contains(base + 0x40, e.nat_uid) ||
            u32_vec_contains(base + 0x50, e.nat_uid) ||
            u32_vec_contains(base + 0x60, e.nat_uid) ||
            u32_vec_contains(base + 0x70, e.nat_uid) ||
            u32_vec_contains(base + 0x80, e.nat_uid) ||
            u32_vec_contains(base + 0x90, e.nat_uid);
        if (!present) {
            u32_vec_push(base + 0x80, e.nat_uid);
            ++added;
        }
    }
    log_newgame_diag("asi_region_init(0x00C1AD40): added=%u", added);
}

static void* find_nation_by_uid(uint32_t nat_uid) {
    void* tbl = *reinterpret_cast<void**>(VA_NATIONS_TABLE_PTR);
    if (!is_plausible_ptr(tbl)) return nullptr;
    using FindNatFn = void* (__thiscall*)(void*, uint32_t);
    return reinterpret_cast<FindNatFn>(VA_FIND_BY_UID)(tbl, nat_uid);
}

// Fallback scanner over AFR_SEEDING::club_entries ([afr_seed+4]: STEP_ARRAY at +0x08=data, +0x0C=u16 count)
// Verified in 0x00B6EB03..0x00B6EB59 & 0x00B6E820: entry[0]=CLUB*, entry[1]=NATION*, [club+0xAC]==0 means unassigned.
static uint16_t afr_fill_fallback_from_pool(void* afr_seed, void* target_comp, uint8_t mode,
                                            uint16_t* p_slot_cnt, uint16_t target_total) {
    if (!is_plausible_ptr(afr_seed) || !is_plausible_ptr(target_comp) || !p_slot_cnt) return 0;
    auto add_club = reinterpret_cast<AfrAddClubFn>(VA_AFR_ADD_CLUB);
    uint8_t* base = reinterpret_cast<uint8_t*>(afr_seed);
    void** entries = *reinterpret_cast<void***>(base + 0x08);
    uint16_t total = *reinterpret_cast<const uint16_t*>(base + 0x0C);
    if (!is_plausible_ptr(entries) || total == 0 || total > 8192) return 0;

    uint16_t added = 0;
    for (uint16_t i = 0; i < total && *p_slot_cnt < target_total; ++i) {
        void** entry = reinterpret_cast<void**>(entries[i]);
        if (!is_plausible_ptr(entry)) continue;
        void* club = entry[0];
        void* nat  = entry[1];
        if (!is_plausible_ptr(club)) continue;
        if (*reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xAC) != nullptr) continue;
        if (add_club(afr_seed, club, p_slot_cnt, target_comp, mode, is_plausible_ptr(nat) ? nat : nullptr)) {
            ++added;
        }
    }
    return added;
}

static void __cdecl afr_cl_seeding_inner(void* raw_arg) {
    void* afr_seed = raw_arg;
    if (!is_plausible_ptr(afr_seed)) return;
    void* cl_comp = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(afr_seed) + 0x24);
    if (!is_plausible_ptr(cl_comp)) return;

    // CAF_CL::setup_stages (0x00C1F5E0) pulls (0x1f143, mode=1) + (0x1f143, mode=0),
    // and Stage 0 Round 0 (0x00C1FF0B..0x00C1FF25) strictly requires EXACTLY 64 clubs (32 ties).
    // Stock split (0x00C1E810): 47 clubs in mode=0 (incl. holder) + 17 clubs in mode=1 = 64 total.
    static constexpr uint16_t kTargetTotal = 64u;
    static constexpr uint16_t kMode0Cap    = 47u;

    auto pick_club = reinterpret_cast<AfrPickClubFn>(VA_AFR_PICK_CLUB);
    auto add_club  = reinterpret_cast<AfrAddClubFn>(VA_AFR_ADD_CLUB);
    uint16_t slot_cnt = 0;
    uint16_t cnt_m0   = 0;
    uint16_t cnt_m1   = 0;

    // Preserve previous CAF CL winner if available
    uint8_t* cl_hist = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cl_comp) + 0x1C);
    if (is_plausible_ptr(cl_hist)) {
        void* holder = *reinterpret_cast<void**>(cl_hist + 0x24);
        if (is_plausible_ptr(holder)) {
            if (add_club(afr_seed, holder, &slot_cnt, cl_comp, 0, nullptr)) {
                ++cnt_m0;
            }
        }
    }

    void* dummy_out = nullptr;
    // Multi-pass fill: Pass 0 gives 1 champion to every active CAF nation; subsequent passes
    // add runners-up from top CAF nations until exactly 64 clubs are seeded.
    for (uint32_t pass = 0; pass < 6u && slot_cnt < kTargetTotal; ++pass) {
        uint16_t before_pass = slot_cnt;
        for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT && slot_cnt < kTargetTotal; ++i) {
            const WorldLeagueEntry& e = g_world_leagues[i];
            if (e.cont_rid != 0 || e.d1_uid == 0) continue;
            void* nat = find_nation_by_uid(e.nat_uid);
            if (!is_plausible_ptr(nat)) continue;
            uint8_t mode = (cnt_m0 < kMode0Cap) ? 0u : 1u;
            void* club = pick_club(afr_seed, nat, 0, 1, cl_comp, 0, &dummy_out);
            if (is_plausible_ptr(club) && add_club(afr_seed, club, &slot_cnt, cl_comp, mode, nat)) {
                if (mode == 0u) ++cnt_m0; else ++cnt_m1;
            }
        }
        if (slot_cnt == before_pass) break;
    }

    // Ultimate invariant guarantee: fill any remaining slots directly from AFR club pool
    if (slot_cnt < kTargetTotal) {
        uint16_t fb = afr_fill_fallback_from_pool(afr_seed, cl_comp, 1u, &slot_cnt, kTargetTotal);
        cnt_m1 += fb;
    }

    log_newgame_diag("afr_cl_seeding: slot_cnt=%u m0=%u m1=%u",
                     static_cast<unsigned>(slot_cnt),
                     static_cast<unsigned>(cnt_m0),
                     static_cast<unsigned>(cnt_m1));

    void** vt = *reinterpret_cast<void***>(cl_comp);
    if (is_plausible_ptr(vt)) {
        reinterpret_cast<CompVirt220Fn>(vt[0x220 / 4])(cl_comp, -1);
    }
}

static void __fastcall hook_afr_cl_seeding(void* afr_seed, void* /*edx*/) {
    if (g_no_cont_cups) {
        if (g_orig_afr_cl_seeding) g_orig_afr_cl_seeding(afr_seed);
        return;
    }
    if (!run_guarded_call(&afr_cl_seeding_inner, afr_seed)) {
        if (g_orig_afr_cl_seeding) g_orig_afr_cl_seeding(afr_seed);
    }
}

static void __cdecl afr_conf_seeding_inner(void* raw_arg) {
    void* afr_seed = raw_arg;
    if (!is_plausible_ptr(afr_seed)) return;
    uint8_t* base = reinterpret_cast<uint8_t*>(afr_seed);
    void* conf_comp = *reinterpret_cast<void**>(base + 0x28); // 0x200c8 (CAF Confederation Cup)
    void* cwc_comp  = *reinterpret_cast<void**>(base + 0x2C); // 0x200ac (African CWC bucket used as mode=2)
    if (!is_plausible_ptr(conf_comp)) return;

    // CAF_CONF::setup_stages (0x00C1F220) pulls 3 pools into one 64-team Stage 0 (32 ties, 0x00C1FA39):
    //   1) get_seeded_clubs(0x200c8, mode=0) -> stock: 23 (+1 holder = 24)
    //   2) get_seeded_clubs(0x200c8, mode=1) -> stock: 17
    //   3) get_seeded_clubs(0x200ac, mode=2) -> stock: 24 (or 23 if holder added)
    // Total MUST be EXACTLY 64 clubs; fewer than 64 causes OOB read in CUP_STAGE::draw_round (0x00B3F3BC)!
    static constexpr uint16_t kTargetTotal = 64u;
    uint16_t rem_m0 = 23u;
    uint16_t rem_m1 = 17u;
    uint16_t rem_m2 = 24u;

    auto pick_club = reinterpret_cast<AfrPickClubFn>(VA_AFR_PICK_CLUB);
    auto add_club  = reinterpret_cast<AfrAddClubFn>(VA_AFR_ADD_CLUB);
    uint16_t slot_cnt = 0;
    uint16_t cnt_m0 = 0, cnt_m1 = 0, cnt_m2 = 0;

    // Preserve previous CAF Confederation Cup winner if available (matches 0x00C1EC74..0x00C1EC8E)
    uint8_t* ch_hist = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(conf_comp) + 0x1C);
    if (is_plausible_ptr(ch_hist)) {
        void* holder = *reinterpret_cast<void**>(ch_hist + 0x24);
        if (is_plausible_ptr(holder)) {
            if (add_club(afr_seed, holder, &slot_cnt, conf_comp, 0, nullptr)) {
                ++cnt_m0;
                if (rem_m2 > 0) --rem_m2;
            }
        }
    }

    const bool has_cwc = is_plausible_ptr(cwc_comp);
    void* dummy_out = nullptr;
    // Multi-pass fill across all 55 CAF nations (then top nations) until exactly 64 clubs are seeded.
    for (uint32_t pass = 0; pass < 6u && slot_cnt < kTargetTotal; ++pass) {
        uint16_t before_pass = slot_cnt;
        for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT && slot_cnt < kTargetTotal; ++i) {
            const WorldLeagueEntry& e = g_world_leagues[i];
            if (e.cont_rid != 0 || e.d1_uid == 0) continue;
            void* nat = find_nation_by_uid(e.nat_uid);
            if (!is_plausible_ptr(nat)) continue;

            void*   dst_comp = conf_comp;
            uint8_t mode     = 0u;
            if (rem_m0 > 0) {
                dst_comp = conf_comp;
                mode     = 0u;
            } else if (rem_m1 > 0) {
                dst_comp = conf_comp;
                mode     = 1u;
            } else {
                dst_comp = has_cwc ? cwc_comp : conf_comp;
                mode     = has_cwc ? 2u : 1u;
            }

            void* club = pick_club(afr_seed, nat, 0, 1, dst_comp, 0, &dummy_out);
            if (is_plausible_ptr(club) && add_club(afr_seed, club, &slot_cnt, dst_comp, mode, nat)) {
                if (rem_m0 > 0)      { --rem_m0; ++cnt_m0; }
                else if (rem_m1 > 0) { --rem_m1; ++cnt_m1; }
                else                 { if (rem_m2 > 0) --rem_m2; ++cnt_m2; }
            }
        }
        if (slot_cnt == before_pass) break;
    }

    // Ultimate invariant guarantee: fill any remaining slots directly from AFR club pool
    if (slot_cnt < kTargetTotal) {
        void*   dst_comp = has_cwc ? cwc_comp : conf_comp;
        uint8_t mode     = has_cwc ? 2u : 1u;
        uint16_t fb = afr_fill_fallback_from_pool(afr_seed, dst_comp, mode, &slot_cnt, kTargetTotal);
        cnt_m2 += fb;
    }

    log_newgame_diag("afr_conf_seeding: slot_cnt=%u m0=%u m1=%u m2=%u cwc=%p",
                     static_cast<unsigned>(slot_cnt),
                     static_cast<unsigned>(cnt_m0),
                     static_cast<unsigned>(cnt_m1),
                     static_cast<unsigned>(cnt_m2),
                     cwc_comp);

    void** vt = *reinterpret_cast<void***>(conf_comp);
    if (is_plausible_ptr(vt)) {
        reinterpret_cast<CompVirt220Fn>(vt[0x220 / 4])(conf_comp, -1);
    }
}

static void __fastcall hook_afr_conf_seeding(void* afr_seed, void* /*edx*/) {
    if (g_no_cont_cups) {
        if (g_orig_afr_conf_seeding) g_orig_afr_conf_seeding(afr_seed);
        return;
    }
    if (!run_guarded_call(&afr_conf_seeding_inner, afr_seed)) {
        if (g_orig_afr_conf_seeding) g_orig_afr_conf_seeding(afr_seed);
    }
}

static void __fastcall hook_nam_uncaf(void* nam_cc, void* /*edx*/, void* vec, uint8_t req) {
    uint16_t before = is_plausible_ptr(vec) ? *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8) : 0;
    if (g_orig_nam_uncaf) g_orig_nam_uncaf(nam_cc, vec, req);
    if (g_no_cont_cups || !is_plausible_ptr(vec)) return;
    uint16_t after = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8);
    if (after < before + req) {
        auto pick_nat = reinterpret_cast<PickNatTeamsFn>(VA_PICK_NAT_TEAMS);
        for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT && (after < before + req); ++i) {
            const WorldLeagueEntry& e = g_world_leagues[i];
            if (e.cont_rid != 3 || e.d1_uid == 0 || e.nat_uid == 379u || e.nat_uid == 390u) continue;
            pick_nat(-1, vec, 1, e.nat_uid, 1, -1, 1);
            after = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8);
        }
    }
}

static void __fastcall hook_nam_cfu(void* nam_cc, void* /*edx*/, void* vec, uint8_t req) {
    uint16_t before = is_plausible_ptr(vec) ? *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8) : 0;
    if (g_orig_nam_cfu) g_orig_nam_cfu(nam_cc, vec, req);
    if (g_no_cont_cups || !is_plausible_ptr(vec)) return;
    uint16_t after = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8);
    if (after < before + req) {
        auto pick_nat = reinterpret_cast<PickNatTeamsFn>(VA_PICK_NAT_TEAMS);
        for (uint32_t i = WORLD_LEAGUE_COUNT; i > 0 && (after < before + req); --i) {
            const WorldLeagueEntry& e = g_world_leagues[i - 1];
            if (e.cont_rid != 3 || e.d1_uid == 0 || e.nat_uid == 379u || e.nat_uid == 390u) continue;
            pick_nat(-1, vec, 1, e.nat_uid, 1, -1, 1);
            after = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(vec) + 8);
        }
    }
}

using EurSetContCupFn = uint8_t (__thiscall*)(void* eur_seed, void* team, uint16_t* cnt, void* comp, uint8_t rnd, void* nat_seed);
static EurSetContCupFn g_orig_eur_set_cont_cup = nullptr;

// Pure testable decision helper for EUR_SEEDING::set_continental_cup(0x00B5EC00) modal warning guard:
// When team == nullptr and the nation does not have an active rule group (e.g. Small DB club pruning
// exhausted an inactive UEFA nation's clubs), vanilla 0x00B5EC65 pops a blocking modal Warning dialog
// "EUR_SEEDING::set_continental_cup() - team should have active rule group" and returns 0.
// Every caller (0x00B6555E, 0x00B65886, 0x00B6592B, 0x00B65BB2) handles al==0 cleanly.
static inline bool should_suppress_eur_seeding_empty_warning(bool team_is_null, bool nat_has_active_rg) {
    return team_is_null && !nat_has_active_rg;
}

static uint8_t __fastcall hook_eur_set_cont_cup(
    void* eur_seed, void* /*edx*/, void* team, uint16_t* cnt, void* comp, uint8_t rnd, void* nat_seed) {
    if (team != nullptr && bteams_should_block_euro_team(team)) {
        return 0u;
    }
    if (team == nullptr) {
        void* nat = is_plausible_ptr(nat_seed) ? *reinterpret_cast<void* const*>(nat_seed) : nullptr;
        bool has_active_rg = false;
        if (is_plausible_ptr(nat)) {
            using NatHasActRgFn = uint8_t (__thiscall*)(void*);
            has_active_rg = (reinterpret_cast<NatHasActRgFn>(0x008B3620u)(nat) != 0);
        }
        if (should_suppress_eur_seeding_empty_warning(true, has_active_rg)) {
            uint32_t nat_uid  = is_plausible_ptr(nat)  ? static_cast<uint32_t>(call_get_uid(nat))  : 0u;
            uint32_t comp_uid = is_plausible_ptr(comp) ? static_cast<uint32_t>(call_get_uid(comp)) : 0u;
            log_newgame_diag("EUR_SEEDING_EMPTY_SLOT_GUARD: team=NULL nat_uid=%u comp_uid=%u rnd=%u (suppressed modal warning)",
                             nat_uid, comp_uid, static_cast<unsigned>(rnd));
            return 0u;
        }
    }
    return g_orig_eur_set_cont_cup ? g_orig_eur_set_cont_cup(eur_seed, team, cnt, comp, rnd, nat_seed) : 0u;
}

static void install_world_leagues() {
    static const uint8_t exp_get3let[11] = {
        0x80, 0x7C, 0x24, 0x04, 0x00, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00
    };
    g_orig_nation_get_3let = reinterpret_cast<NationGet3LetFn>(
        install_hook(VA_NATION_GET_3LET_FN, exp_get3let, sizeof(exp_get3let),
                     reinterpret_cast<void*>(&hook_nation_get_3let), true));
    if (!g_orig_nation_get_3let) {
        log_gfx_error("Failed to hook VA_NATION_GET_3LET_FN (0x00A4AB20)");
    }

    // Preserve French overseas territories' D1/D2 divisions (Tahiti, New Caledonia, French Guiana,
    // Guadeloupe, Martinique, Reunion, Mayotte): DATABASE::post_load_fixups @ 0x009F78A6..0x009F78BE
    // overwrote team->div = Lower Division (0x13DBB8) for every club in those 7 territories, hiding
    // all 7 from New Game -> Nations. All 7 already keep >=1 unassigned club in server_db.dat for
    // France's Coupe de France, so skipping the unconditional overwrite keeps BOTH France and all 7 playable!
    static const uint8_t exp_fr_ov[9] = { 0xE8, 0x35, 0x1F, 0x05, 0x00, 0x84, 0xC0, 0x74, 0x14 };
    static const uint8_t pat_fr_ov[2] = { 0xEB, 0x14 }; // je 0x9f78c3 -> jmp 0x9f78c3
    if (verify_bytes(0x009F78A6u, exp_fr_ov, sizeof(exp_fr_ov))) {
        if (patch_code_bytes(0x009F78ADu, pat_fr_ov, sizeof(pat_fr_ov))) {
            log_newgame_diag("Patched DATABASE::post_load_fixups @ 0x009F78AD (preserved 7 French overseas D1/D2 divisions)");
        }
    }

    // Guard EUR_SEEDING::set_continental_cup (0x00B5EC00) against blocking modal Warning dialog
    // when Small DB pruning exhausts clubs of an inactive UEFA nation.
    static const uint8_t exp_eur_scc[6] = { 0x51, 0x56, 0x8B, 0x74, 0x24, 0x0C };
    g_orig_eur_set_cont_cup = reinterpret_cast<EurSetContCupFn>(
        install_hook(0x00B5EC00u, exp_eur_scc, sizeof(exp_eur_scc),
                     reinterpret_cast<void*>(&hook_eur_set_cont_cup), true));
    if (g_orig_eur_set_cont_cup) {
        log_newgame_diag("Hooked EUR_SEEDING::set_continental_cup @ 0x00B5EC00 (Small DB empty-slot guard)");
    }

    // Restore original stock call 0x00AE6BE0 (__thiscall ret 4 consuming `push edx` at 0x00AEEA4C)
    // instead of the Balkans 0x00E30460 cave (NOP'ing a ret-4 call corrupts stack/EDI in 0x00AE6D00!)
    static const uint8_t exp_blk[5]      = { 0xE8, 0x0C, 0x1A, 0x34, 0x00 };
    static const uint8_t call_ae6be0[5]  = { 0xE8, 0x8C, 0x81, 0xFF, 0xFF };
    if (verify_bytes(VA_BALKANS_REG_CALL, exp_blk, sizeof(exp_blk))) {
        patch_code_bytes(VA_BALKANS_REG_CALL, call_ae6be0, sizeof(call_ae6be0));
    }

    // Cap Recommended Setup auto-selector (0x00832A00 -> sole caller 0x008340D1) at 4 leagues instead of 0x7FFF
    // so clicking Recommended Setup doesn't auto-check dozens of world leagues (manual selection remains unlimited).
    static const uint8_t exp_rec7fff[6] = { 0xB8, 0xFF, 0x7F, 0x00, 0x00, 0xC3 };
    static const uint8_t rep_rec4[6]    = { 0xB8, 0x04, 0x00, 0x00, 0x00, 0xC3 };
    if (verify_bytes(0x00832A00u, exp_rec7fff, sizeof(exp_rec7fff))) {
        patch_code_bytes(0x00832A00u, rep_rec4, sizeof(rep_rec4));
    }

    patch_rg_list_u8_limits();

    static const uint8_t exp_pref[8]    = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFF };
    static const uint8_t exp_lkp[7]     = { 0x6A, 0xFF, 0x68, 0x10, 0x8C, 0xDE, 0x00 };
    static const uint8_t exp_rgm[7]     = { 0x6A, 0xFF, 0x68, 0x16, 0xAF, 0xDE, 0x00 };
    static const uint8_t exp_rgm_ld[7]  = { 0x6A, 0xFF, 0x68, 0x38, 0xAF, 0xDE, 0x00 };
    static const uint8_t exp_ui[7]      = { 0x83, 0xEC, 0x1C, 0x8B, 0x44, 0x24, 0x20 };
    static const uint8_t exp_ui_init[7] = { 0x6A, 0xFF, 0x68, 0xF8, 0x18, 0xDD, 0x00 };
    g_orig_has_prefix = reinterpret_cast<RgHasPrefixFn>(
        install_hook(VA_SI_REG_HAS_PREFIX, exp_pref, sizeof(exp_pref),
                     reinterpret_cast<void*>(&hook_si_reg_has_prefix), true));
    g_orig_cfee_has_prefix = reinterpret_cast<RgHasPrefixFn>(
        install_hook(VA_SI_REG_HAS_PREFIX_2, exp_pref, sizeof(exp_pref),
                     reinterpret_cast<void*>(&hook_cfee_has_prefix), true));
    g_orig_rg_lookup = reinterpret_cast<RgLookupFn>(
        install_hook(VA_RG_LOOKUP_FN, exp_lkp, sizeof(exp_lkp),
                     reinterpret_cast<void*>(&hook_rg_lookup_fn), true));
    g_orig_rgm_build_list = reinterpret_cast<RgmBuildListFn>(
        install_hook(VA_RGM_BUILD_LIST, exp_rgm, sizeof(exp_rgm),
                     reinterpret_cast<void*>(&hook_rgm_build_list), true));
    g_orig_rgm_load = reinterpret_cast<RgmLoadFn>(
        install_hook(VA_RGM_LOAD, exp_rgm_ld, sizeof(exp_rgm_ld),
                     reinterpret_cast<void*>(&hook_rgm_load), true));
    g_orig_ui_fill_countries = reinterpret_cast<UiFillCountriesFn>(
        install_hook(VA_UI_FILL_COUNTRIES, exp_ui, sizeof(exp_ui),
                     reinterpret_cast<void*>(&hook_ui_fill_countries), true));
    g_orig_ui_init_nations = reinterpret_cast<UiInitNationsFn>(
        install_hook(VA_UI_INIT_NATIONS, exp_ui_init, sizeof(exp_ui_init),
                     reinterpret_cast<void*>(&hook_ui_init_nations), true));
    if (!g_orig_has_prefix || !g_orig_cfee_has_prefix || !g_orig_rg_lookup ||
        !g_orig_rgm_build_list || !g_orig_rgm_load || !g_orig_ui_fill_countries || !g_orig_ui_init_nations) {
        log_gfx_error("Failed to install WORLD_LEAGUES RGM hooks");
    }
}

static void install_continental_cups_expansion() {
    static const uint8_t exp_asi[7]  = { 0x6A, 0xFF, 0x68, 0xA0, 0xA2, 0xDF, 0x00 };
    static const uint8_t exp_acl[6]  = { 0x81, 0xEC, 0xB4, 0x00, 0x00, 0x00 };
    static const uint8_t exp_acnf[6] = { 0x81, 0xEC, 0xB8, 0x00, 0x00, 0x00 };
    static const uint8_t exp_unc[7]  = { 0x6A, 0xFF, 0x68, 0xF8, 0x94, 0xDF, 0x00 };
    static const uint8_t exp_cfu[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };

    g_orig_asi_region_ctor = reinterpret_cast<AsiRegionCtorFn>(
        install_hook(VA_ASI_REGION_CTOR, exp_asi, sizeof(exp_asi),
                     reinterpret_cast<void*>(&hook_asi_region_ctor), true));
    g_orig_afr_cl_seeding = reinterpret_cast<AfrSeedingFn>(
        install_hook(VA_AFR_CL_SEEDING, exp_acl, sizeof(exp_acl),
                     reinterpret_cast<void*>(&hook_afr_cl_seeding), true));
    g_orig_afr_conf_seeding = reinterpret_cast<AfrSeedingFn>(
        install_hook(VA_AFR_CONF_SEEDING, exp_acnf, sizeof(exp_acnf),
                     reinterpret_cast<void*>(&hook_afr_conf_seeding), true));
    g_orig_nam_uncaf = reinterpret_cast<NamSubSeedFn>(
        install_hook(VA_NAM_CC_UNCAF, exp_unc, sizeof(exp_unc),
                     reinterpret_cast<void*>(&hook_nam_uncaf), true));
    g_orig_nam_cfu = reinterpret_cast<NamSubSeedFn>(
        install_hook(VA_NAM_CC_CFU, exp_cfu, sizeof(exp_cfu),
                     reinterpret_cast<void*>(&hook_nam_cfu), true));
}

// ============================================================================
// Module 13: Fair Inactive-League Rotation & Live UEFA/Confederation Coefficients
//   1. Lightweight deterministic per-season virtual league simulation for
//      INACTIVE top divisions across all 6 confederations (UEFA, CAF, AFC,
//      CONCACAF, CONMEBOL, OFC), starting from season_year >= 2025 so Season 1
//      (2024/25) preserves authentic db_2024 qualifiers.
//      - NEVER modifies active/loaded nations (verified via [nat+0x154]->[+0x14]).
//      - Blends 65% club reputation + 35% top-14 squad CA + Irwin-Hall Gaussian
//        seasonal variance + mild title-fatigue/challenger push + bounded rep drift.
//      - Feeds ContinentalSeedEntry (UEFA/CAF/AFC via last_division/last_position)
//        and PICK_NAT_TEAMS (CONCACAF/CONMEBOL/OFC via scoped comparator hook).
//   2. Live UEFA Club & Nation Coefficient Fixes:
//      - Post-hook EUR_UPD_CLUB_COEF (0x00B5FF20): re-sorts [eur_seed+0x74]
//        with VA_CLUB_COEFF_CMP (0x00A1D220) AFTER Loop 2 rolls forward club
//        5-year points + 33% nation share (fixing FM 2006's 1-season pot lag).
//      - Post-hook EUR_UPD_COEFF (0x00B63AA0): NaN-guards all ~54 UEFA nation
//        entries in [eur_seed+0x48] and logs live totals (ENG/UKR/KAZ/MNE/KOS/GIB).
// ============================================================================
using SeedAllFn         = void    (__thiscall*)(void* seed_obj);
using EurUpdCoeffFn     = void    (__thiscall*)(void* eur_seed, uint8_t flag);
using EurUpdClubCoefFn  = void    (__thiscall*)(void* eur_seed);
using PickNatTeamsRetFn = int16_t (__cdecl*)(int32_t neg1, void* vec, int32_t cnt, uint32_t nat_uid,
                                             int32_t one, int32_t neg1b, uint8_t flg);
using TeamRepCmpFn      = int     (__cdecl*)(const void* a, const void* b);
using GameQsortFn       = void    (__cdecl*)(void* base, size_t num, size_t width, const void* cmp);

static SeedAllFn         g_orig_eur_seed_all     = nullptr;
static SeedAllFn         g_orig_afr_seed_all     = nullptr;
static SeedAllFn         g_orig_asi_seed_all     = nullptr;
static EurUpdCoeffFn     g_orig_eur_upd_coeff    = nullptr;
static EurUpdClubCoefFn  g_orig_eur_upd_club_cf  = nullptr;
static PickNatTeamsRetFn g_orig_pick_nat_teams   = nullptr;
static TeamRepCmpFn      g_orig_team_rep_cmp     = nullptr;

static uint16_t g_vsim_nat_year[WORLD_LEAGUE_COUNT]       = {};
static uint16_t g_lowest_swap_done_year[WORLD_LEAGUE_COUNT] = {};
static uint16_t g_vsim_last_seen_year = 0;

// Scoped context while PICK_NAT_TEAMS sorts an inactive nation's clubs
static DWORD    g_vsim_pick_tid     = 0;
static int32_t  g_vsim_pick_depth   = 0;
static void*    g_vsim_pick_d1_comp = nullptr;

static void reset_season_audit_state();

static void reset_virtual_league_state() {
    memset(g_vsim_nat_year, 0, sizeof(g_vsim_nat_year));
    memset(g_lowest_swap_done_year, 0, sizeof(g_lowest_swap_done_year));
    g_vsim_last_seen_year = 0;
    g_vsim_pick_tid       = 0;
    g_vsim_pick_depth     = 0;
    g_vsim_pick_d1_comp   = nullptr;
    reset_season_audit_state();
}

static inline uint64_t vsim_splitmix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// Approximate standard normal N(0,1) via sum of 6 independent U(-1,1) / sqrt(2)
// Mean = 0, Var = 6*(1/3)/2 = 1.0, strictly bounded in [-4.24, +4.24].
static double vsim_normal_z(uint32_t nat_uid, uint32_t club_uid, uint16_t season_year) {
    uint64_t st = (static_cast<uint64_t>(nat_uid) << 32) ^
                  (static_cast<uint64_t>(club_uid) * 0x9E3779B1ULL) ^
                  (static_cast<uint64_t>(season_year) * 0x85EBCA77C2B2AE63ULL);
    double sum = 0.0;
    for (int k = 0; k < 6; ++k) {
        st = vsim_splitmix64(st + static_cast<uint64_t>(k) * 0xD1B54A32D192ED03ULL);
        // Map top 53 bits to [-1.0, +1.0)
        double u = static_cast<double>(st >> 11) * (1.0 / 4503599627370496.0) - 1.0;
        sum += u;
    }
    return sum * 0.7071067811865475; // 1 / sqrt(2)
}

static bool simulate_virtual_league_table(
    uint32_t nat_uid, uint16_t season_year, int count,
    const uint32_t* club_uids, const int16_t* reps, const float* avg_cas,
    const uint8_t* prev_pos, uint8_t* out_pos, int16_t* out_new_rep) {
    if (count < 2 || count > 64 || !club_uids || !reps || !out_pos || !out_new_rep) {
        return false;
    }

    int16_t max_rep = 1500;
    for (int i = 0; i < count; ++i) {
        if (reps[i] > max_rep) max_rep = reps[i];
    }

    double sigma = static_cast<double>(max_rep) * 0.11;
    if (sigma < 280.0) sigma = 280.0;
    if (sigma > 720.0) sigma = 720.0;

    struct SimItem {
        int      orig_idx;
        uint32_t club_uid;
        int16_t  rep;
        double   score;
    };
    SimItem items[64];
    int     rep_order[64];
    int     exp_rank[64];

    for (int i = 0; i < count; ++i) {
        double rep_d   = static_cast<double>(reps[i]);
        double squad_d = (avg_cas && avg_cas[i] >= 1.0f)
                       ? (static_cast<double>(avg_cas[i]) * 50.0)
                       : rep_d;
        double base = 0.65 * rep_d + 0.35 * squad_d;

        if (prev_pos) {
            if (prev_pos[i] == 1u) {
                base -= 120.0; // mild title-defense fatigue
            } else if (prev_pos[i] == 2u || prev_pos[i] == 3u) {
                base += 60.0;  // challenger push
            }
        }

        double z = vsim_normal_z(nat_uid, club_uids[i], season_year);
        items[i].orig_idx = i;
        items[i].club_uid = club_uids[i];
        items[i].rep      = reps[i];
        items[i].score    = base + z * sigma;
        rep_order[i]      = i;
    }

    // Expected rank by pre-season reputation DESC (tiebreak club_uid ASC)
    for (int i = 1; i < count; ++i) {
        int key = rep_order[i];
        int j = i - 1;
        while (j >= 0) {
            int cur = rep_order[j];
            bool better = (reps[key] > reps[cur]) ||
                          (reps[key] == reps[cur] && club_uids[key] < club_uids[cur]);
            if (!better) break;
            rep_order[j + 1] = cur;
            --j;
        }
        rep_order[j + 1] = key;
    }
    for (int r = 0; r < count; ++r) {
        exp_rank[rep_order[r]] = r + 1;
    }

    // Actual virtual table order by season score DESC (tiebreak rep DESC, club_uid ASC)
    for (int i = 1; i < count; ++i) {
        SimItem key = items[i];
        int j = i - 1;
        while (j >= 0) {
            const SimItem& cur = items[j];
            bool better = (key.score > cur.score) ||
                          (key.score == cur.score && (key.rep > cur.rep ||
                          (key.rep == cur.rep && key.club_uid < cur.club_uid)));
            if (!better) break;
            items[j + 1] = cur;
            --j;
        }
        items[j + 1] = key;
    }

    for (int r = 0; r < count; ++r) {
        int idx        = items[r].orig_idx;
        int actual_rk  = r + 1;
        out_pos[idx]   = static_cast<uint8_t>(actual_rk);

        int rank_diff  = exp_rank[idx] - actual_rk;
        int delta      = rank_diff * 12;
        if (actual_rk == 1) delta += 20;
        if (actual_rk == count) delta -= 15;
        if (delta > 45) delta = 45;
        if (delta < -35) delta = -35;

        int nr = static_cast<int>(reps[idx]) + delta;
        if (nr < 300)  nr = 300;
        if (nr > 9500) nr = 9500;
        out_new_rep[idx] = static_cast<int16_t>(nr);
    }
    return true;
}

// Pure mirror of FM 2006's UEFA nation (0x00B63AA0) + club (0x00B5FF20) coefficient step
static bool compute_uefa_coeff_step(
    int16_t season_half_pts, uint8_t num_teams, const float* prev4_years,
    float club_season_pts, const int32_t* club_prev4_milli,
    float* out_nat_season, float* out_nat_5yr, int32_t* out_club_5yr_milli) {
    if (!prev4_years || !club_prev4_milli || !out_nat_season || !out_nat_5yr || !out_club_5yr_milli) {
        return false;
    }
    float nat_s = (num_teams > 0 && season_half_pts > 0)
                ? (static_cast<float>(season_half_pts) / static_cast<float>(static_cast<int>(num_teams) * 2))
                : 0.0f;
    float nat_5 = nat_s;
    for (int i = 0; i < 4; ++i) {
        float y = prev4_years[i];
        if (y >= 0.0f) nat_5 += y;
    }
    // 0x00B60064 adds 33% of nation's current-season coefficient to each European club
    double club_s = static_cast<double>(club_season_pts >= 0.0f ? club_season_pts : 0.0f) +
                    static_cast<double>(nat_s) * 0.33;
    int32_t club_s_milli = static_cast<int32_t>(club_s * 1000.0 + 0.5);
    int32_t club_5 = club_s_milli;
    for (int i = 0; i < 4; ++i) {
        if (club_prev4_milli[i] > 0) club_5 += club_prev4_milli[i];
    }
    *out_nat_season     = nat_s;
    *out_nat_5yr        = nat_5;
    *out_club_5yr_milli = club_5;
    return true;
}

static void* find_comp_by_uid(uint32_t comp_uid) {
    void* tbl = *reinterpret_cast<void**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(tbl)) return nullptr;
    using FindCompFn = void* (__thiscall*)(void*, uint32_t);
    return reinterpret_cast<FindCompFn>(VA_FIND_BY_UID)(tbl, comp_uid);
}

// Mirrors VA_NAT_HAS_RG (0x008B3620): [nat+0x154] -> RULE_GROUP*, [+0x0C] != 0, [+0x14] != 0
static bool is_nation_active_ptr(void* nat) {
    if (!is_plausible_ptr(nat)) return false;
    uint8_t* rg = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(nat) + 0x154);
    if (!is_plausible_ptr(rg)) return false;
    void* comps = *reinterpret_cast<void**>(rg + 0x0C);
    if (!is_plausible_ptr(comps)) return false;
    return rg[0x14] != 0;
}

static float compute_team_top14_avg_ca(void* team) {
    if (!is_plausible_ptr(team)) return 0.0f;
    uint8_t* tb  = reinterpret_cast<uint8_t*>(team);
    int16_t  cnt = *reinterpret_cast<const int16_t*>(tb + 0x88);
    void**   arr = *reinterpret_cast<void***>(tb + 0x84);
    if (cnt < 5 || cnt > 200 || !is_plausible_ptr(arr)) return 0.0f;

    int16_t cas[64];
    int     n_valid = 0;
    for (int16_t i = 0; i < cnt && n_valid < 64; ++i) {
        void* p = arr[i];
        if (!is_plausible_ptr(p)) continue;
        int16_t ca = *reinterpret_cast<const int16_t*>(reinterpret_cast<uint8_t*>(p) + 0x14);
        if (ca >= 1 && ca <= 200) {
            cas[n_valid++] = ca;
        }
    }
    if (n_valid < 5) return 0.0f;

    for (int i = 1; i < n_valid; ++i) {
        int16_t key = cas[i];
        int j = i - 1;
        while (j >= 0 && cas[j] < key) {
            cas[j + 1] = cas[j];
            --j;
        }
        cas[j + 1] = key;
    }
    int use_n = (n_valid < 14) ? n_valid : 14;
    int sum = 0;
    for (int i = 0; i < use_n; ++i) sum += cas[i];
    return static_cast<float>(sum) / static_cast<float>(use_n);
}

static void __cdecl simulate_inactive_confed_inner(void* raw_cont) {
    int target_cont = static_cast<int>(reinterpret_cast<intptr_t>(raw_cont));
    uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    if (year < era_season2_year()) return; // Season 1 preserves authentic starting qualifiers
    if (year < g_vsim_last_seen_year) {
        reset_virtual_league_state();
    }
    g_vsim_last_seen_year = year;

    struct PendingNat {
        uint32_t wl_idx;
        uint32_t nat_uid;
        void*    d1_comp;
        void*    teams[48];
        int      n_teams;
    };
    PendingNat* pending = reinterpret_cast<PendingNat*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 64u * sizeof(PendingNat)));
    if (!pending) return;

    int n_pend = 0;
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT && n_pend < 64; ++i) {
        const WorldLeagueEntry& e = g_world_leagues[i];
        if (static_cast<int>(e.cont_rid) != target_cont || e.d1_uid == 0) continue;
        if (g_vsim_nat_year[i] == year) continue;
        void* nat = find_nation_by_uid(e.nat_uid);
        if (!is_plausible_ptr(nat) || is_nation_active_ptr(nat)) continue;
        void* d1 = find_comp_by_uid(e.d1_uid);
        if (!is_plausible_ptr(d1)) continue;
        pending[n_pend].wl_idx  = i;
        pending[n_pend].nat_uid = e.nat_uid;
        pending[n_pend].d1_comp = d1;
        pending[n_pend].n_teams = 0;
        ++n_pend;
    }
    if (n_pend == 0) {
        HeapFree(GetProcessHeap(), 0, pending);
        return;
    }

    // Single pass over TEAM_DB to bucket all first-team clubs in pending inactive D1 leagues
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (is_plausible_ptr(team_db) && is_plausible_ptr(team_db->arr)) {
        StepArray* tarr = team_db->arr;
        int32_t tcnt = tarr->count;
        if (tcnt > 0 && tcnt <= 500000 && is_plausible_ptr(tarr->data)) {
            for (int32_t i = 0; i < tcnt; ++i) {
                void* team = get_array_elem(tarr, i);
                if (!is_plausible_ptr(team)) continue;
                uint8_t* tb = reinterpret_cast<uint8_t*>(team);
                if (tb[0x40] != 0) continue;                                    // skip national teams
                if (*reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;      // first team only
                void* div = *reinterpret_cast<void**>(tb + 0x54);
                if (!is_plausible_ptr(div)) continue;

                for (int p = 0; p < n_pend; ++p) {
                    if (pending[p].d1_comp == div) {
                        if (pending[p].n_teams < 48) {
                            pending[p].teams[pending[p].n_teams++] = team;
                        }
                        break;
                    }
                }
            }
        }
    }

    uint32_t sim_nations = 0;
    uint32_t sim_teams   = 0;
    for (int p = 0; p < n_pend; ++p) {
        g_vsim_nat_year[pending[p].wl_idx] = year;
        int nt = pending[p].n_teams;
        if (nt < 4) continue;

        uint32_t club_uids[48];
        int16_t  reps[48];
        float    avg_cas[48];
        uint8_t  prev_pos[48];
        uint8_t  out_pos[48];
        int16_t  out_rep[48];

        for (int k = 0; k < nt; ++k) {
            uint8_t* tb   = reinterpret_cast<uint8_t*>(pending[p].teams[k]);
            void*    club = *reinterpret_cast<void**>(tb + 0x38);
            int32_t  cuid = is_plausible_ptr(club) ? safe_get_uid(club) : 0;
            club_uids[k]  = (cuid > 0) ? static_cast<uint32_t>(cuid) : static_cast<uint32_t>(k + 1);
            int16_t rep   = *reinterpret_cast<int16_t*>(tb + 0x6C);
            if (rep < 300) rep = 300;
            reps[k]       = rep;
            avg_cas[k]    = compute_team_top14_avg_ca(pending[p].teams[k]);
            void* ldiv    = *reinterpret_cast<void**>(tb + 0x5C);
            int8_t lpos   = *reinterpret_cast<int8_t*>(tb + 0x60);
            prev_pos[k]   = (ldiv == pending[p].d1_comp && lpos >= 1 && lpos <= 48)
                          ? static_cast<uint8_t>(lpos) : 0u;
        }

        if (simulate_virtual_league_table(pending[p].nat_uid, year, nt,
                                          club_uids, reps, avg_cas, prev_pos,
                                          out_pos, out_rep)) {
            for (int k = 0; k < nt; ++k) {
                uint8_t* tb = reinterpret_cast<uint8_t*>(pending[p].teams[k]);
                *reinterpret_cast<void**>(tb + 0x5C)   = pending[p].d1_comp;
                *reinterpret_cast<int8_t*>(tb + 0x60)  = static_cast<int8_t>(out_pos[k]);
                *reinterpret_cast<int16_t*>(tb + 0x6C) = out_rep[k];
            }
            ++sim_nations;
            sim_teams += static_cast<uint32_t>(nt);
        }
    }

    HeapFree(GetProcessHeap(), 0, pending);
    if (sim_nations > 0) {
        log_newgame_diag("vsim confed=%d year=%u simulated=%u inactive nations (%u clubs)",
                         target_cont, static_cast<unsigned>(year), sim_nations, sim_teams);
    }
}

// Shared callbacks for Module 48 (EraTimelineRules) & Module 25 (UECL) — eliminates 0x00B662D0 hook collision!
static void (*g_hook_eur_seed_post_cb)(void* eur_seed) = nullptr;
static void (*g_hook_eur_upd_coeff_pre_cb)(void* eur_seed) = nullptr;

static void __fastcall hook_eur_seed_all(void* eur_seed, void* /*edx*/) {
    if (g_hook_eur_upd_coeff_pre_cb) {
        g_hook_eur_upd_coeff_pre_cb(eur_seed);
    }
    if (!g_no_inactive_rot) {
        run_guarded_call(&simulate_inactive_confed_inner, reinterpret_cast<void*>(static_cast<intptr_t>(2)));
    }
    if (g_orig_eur_seed_all) g_orig_eur_seed_all(eur_seed);
    if (g_hook_eur_seed_post_cb) {
        g_hook_eur_seed_post_cb(eur_seed);
    }
}

static void __fastcall hook_afr_seed_all(void* afr_seed, void* /*edx*/) {
    if (!g_no_inactive_rot) {
        run_guarded_call(&simulate_inactive_confed_inner, reinterpret_cast<void*>(static_cast<intptr_t>(0)));
    }
    if (g_orig_afr_seed_all) g_orig_afr_seed_all(afr_seed);
}

static void __fastcall hook_asi_seed_all(void* asi_seed, void* /*edx*/) {
    if (!g_no_inactive_rot) {
        run_guarded_call(&simulate_inactive_confed_inner, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
    }
    run_guarded_call(&sanitize_asi_seeding_zones_inner, asi_seed);
    if (g_orig_asi_seed_all) g_orig_asi_seed_all(asi_seed);
    run_guarded_call(&sanitize_asi_seeding_zones_inner, asi_seed);
}

static int16_t __cdecl hook_pick_nat_teams(int32_t neg1, void* vec, int32_t cnt, uint32_t nat_uid,
                                           int32_t one, int32_t neg1b, uint8_t flg) {
    bool   scoped      = false;
    DWORD  prev_tid    = 0;
    void*  prev_d1     = nullptr;

    if (!g_no_inactive_rot && nat_uid != 0) {
        uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
        if (year >= era_season2_year()) {
            const WorldLeagueEntry* e = find_wl_by_nat(nat_uid);
            if (e && e->d1_uid != 0) {
                void* nat = find_nation_by_uid(nat_uid);
                if (is_plausible_ptr(nat) && !is_nation_active_ptr(nat)) {
                    run_guarded_call(&simulate_inactive_confed_inner,
                                     reinterpret_cast<void*>(static_cast<intptr_t>(e->cont_rid)));
                    void* d1 = find_comp_by_uid(e->d1_uid);
                    if (is_plausible_ptr(d1)) {
                        scoped              = true;
                        prev_tid            = g_vsim_pick_tid;
                        prev_d1             = g_vsim_pick_d1_comp;
                        g_vsim_pick_tid     = GetCurrentThreadId();
                        g_vsim_pick_d1_comp = d1;
                        ++g_vsim_pick_depth;
                    }
                }
            }
        }
    }

    int16_t ret = g_orig_pick_nat_teams
                ? g_orig_pick_nat_teams(neg1, vec, cnt, nat_uid, one, neg1b, flg)
                : 0;

    if (scoped) {
        --g_vsim_pick_depth;
        g_vsim_pick_tid     = prev_tid;
        g_vsim_pick_d1_comp = prev_d1;
    }
    return ret;
}

static int __cdecl hook_team_rep_cmp(const void* a, const void* b) {
    if (g_vsim_pick_depth > 0 && g_vsim_pick_d1_comp != nullptr &&
        GetCurrentThreadId() == g_vsim_pick_tid && a && b) {
        const uint8_t* t1 = *reinterpret_cast<const uint8_t* const*>(a);
        const uint8_t* t2 = *reinterpret_cast<const uint8_t* const*>(b);
        if (is_plausible_ptr(t1) && is_plausible_ptr(t2)) {
            void*  d1  = g_vsim_pick_d1_comp;
            int8_t p1  = *reinterpret_cast<const int8_t*>(t1 + 0x60);
            int8_t p2  = *reinterpret_cast<const int8_t*>(t2 + 0x60);
            bool   in1 = (*reinterpret_cast<void* const*>(t1 + 0x5C) == d1) && (p1 >= 1 && p1 <= 48);
            bool   in2 = (*reinterpret_cast<void* const*>(t2 + 0x5C) == d1) && (p2 >= 1 && p2 <= 48);
            if (in1 != in2) return in1 ? -1 : 1;
            if (in1 && p1 != p2) return static_cast<int>(p1) - static_cast<int>(p2);
            int16_t r1 = *reinterpret_cast<const int16_t*>(t1 + 0x6C);
            int16_t r2 = *reinterpret_cast<const int16_t*>(t2 + 0x6C);
            return static_cast<int>(r2) - static_cast<int>(r1);
        }
    }
    return g_orig_team_rep_cmp ? g_orig_team_rep_cmp(a, b) : 0;
}

// Post-hook for EUR_UPD_CLUB_COEF (0x00B5FF20):
// Fixes stock FM 2006 bug where [eur_seed+0x74] was qsorted at 0x00B5FFE8 BEFORE
// Loop 2 (0x00B60005..0x00B600A5) rolled forward each club's new season points.
static void __cdecl resort_eur_club_coeff_list_inner(void* eur_seed) {
    if (!is_plausible_ptr(eur_seed)) return;
    uint8_t* base = reinterpret_cast<uint8_t*>(eur_seed);
    void**   data = *reinterpret_cast<void***>(base + 0x78);
    int32_t  cnt  = *reinterpret_cast<const int32_t*>(base + 0x7C);
    if (!is_plausible_ptr(data) || cnt < 2 || cnt > 8192) return;
    reinterpret_cast<GameQsortFn>(VA_GAME_QSORT)(
        data, static_cast<size_t>(cnt), sizeof(void*),
        reinterpret_cast<const void*>(VA_CLUB_COEFF_CMP));
    uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    log_newgame_diag("eur_upd_club_coef: re-sorted %ld clubs after Loop 2 (year=%u)",
                     static_cast<long>(cnt), static_cast<unsigned>(year));
}

static void __fastcall hook_eur_upd_club_coef(void* eur_seed, void* /*edx*/) {
    if (g_orig_eur_upd_club_cf) g_orig_eur_upd_club_cf(eur_seed);
    if (!g_no_inactive_rot) {
        run_guarded_call(&resort_eur_club_coeff_list_inner, eur_seed);
    }
}

// Post-hook for EUR_UPD_COEFF (0x00B63AA0):
// Sanitizes all ~54 UEFA_NATION_COEFF entries in [eur_seed+0x48] against NaN/negatives
// and logs key nations (ENG, UKR, KAZ, MNE, KOS, GIB) to verify live coefficient movement.
static void __cdecl audit_eur_nation_coeffs_inner(void* eur_seed) {
    if (!is_plausible_ptr(eur_seed)) return;
    uint8_t* base = reinterpret_cast<uint8_t*>(eur_seed);
    void**   data = *reinterpret_cast<void***>(base + 0x4C);
    int16_t  cnt  = *reinterpret_cast<const int16_t*>(base + 0x50);
    if (!is_plausible_ptr(data) || cnt <= 0 || cnt > 128) return;

    float v_eng = -1.f, v_ukr = -1.f, v_kaz = -1.f, v_mne = -1.f, v_kos = -1.f, v_gib = -1.f;
    int   sanitized = 0;
    int   nonzero   = 0;

    for (int16_t i = 0; i < cnt; ++i) {
        uint8_t* ent = reinterpret_cast<uint8_t*>(data[i]);
        if (!is_plausible_ptr(ent)) continue;
        float* p_tot  = reinterpret_cast<float*>(ent + 0x10);
        float* p_prev = reinterpret_cast<float*>(ent + 0x1C);
        if (!(*p_tot >= 0.0f && *p_tot <= 500.0f)) { *p_tot = 0.0f; ++sanitized; }
        if (!(*p_prev >= 0.0f && *p_prev <= 500.0f)) { *p_prev = 0.0f; ++sanitized; }
        if (*p_tot > 0.0f) ++nonzero;

        void* nat = *reinterpret_cast<void**>(ent + 0x00);
        int32_t nuid = is_plausible_ptr(nat) ? safe_get_uid(nat) : 0;
        switch (static_cast<uint32_t>(nuid)) {
            case 765u:      v_eng = *p_tot; break;
            case 799u:      v_ukr = *p_tot; break;
            case 119u:      v_kaz = *p_tot; break;
            case 68002127u: v_mne = *p_tot; break;
            case 68002128u: v_kos = *p_tot; break;
            case 68002129u: v_gib = *p_tot; break;
            default: break;
        }
    }

    uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    log_newgame_diag(
        "eur_upd_coeff year=%u nations=%d nonzero=%d san=%d | ENG=%.3f UKR=%.3f KAZ=%.3f MNE=%.3f KOS=%.3f GIB=%.3f",
        static_cast<unsigned>(year), static_cast<int>(cnt), nonzero, sanitized,
        v_eng, v_ukr, v_kaz, v_mne, v_kos, v_gib);
}

static void __fastcall hook_eur_upd_coeff(void* eur_seed, void* /*edx*/, uint8_t flag) {
    if (g_hook_eur_upd_coeff_pre_cb) {
        g_hook_eur_upd_coeff_pre_cb(eur_seed);
    }
    if (g_orig_eur_upd_coeff) g_orig_eur_upd_coeff(eur_seed, flag);
    if (!g_no_inactive_rot) {
        run_guarded_call(&audit_eur_nation_coeffs_inner, eur_seed);
    }
}

static void install_inactive_rotation_and_uefa_coeffs() {
    static const uint8_t exp_eur_seed[7] = { 0x6A, 0xFF, 0x68, 0xEB, 0x09, 0xDF, 0x00 };
    static const uint8_t exp_afr_seed[7] = { 0x6A, 0xFF, 0x68, 0x8B, 0xA5, 0xDF, 0x00 };
    static const uint8_t exp_asi_seed[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_eur_coef[8] = { 0x83, 0xEC, 0x10, 0x80, 0x7C, 0x24, 0x14, 0x00 };
    static const uint8_t exp_club_cf[6]  = { 0x51, 0x8B, 0x41, 0x74, 0x53, 0x56 };
    static const uint8_t exp_pick_nat[7] = { 0x6A, 0xFF, 0x68, 0xB8, 0x87, 0xDE, 0x00 };
    static const uint8_t exp_rep_cmp[6]  = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x08 };

    g_orig_eur_seed_all = reinterpret_cast<SeedAllFn>(
        install_hook(VA_EUR_SEED_ALL, exp_eur_seed, sizeof(exp_eur_seed),
                     reinterpret_cast<void*>(&hook_eur_seed_all), true));
    g_orig_afr_seed_all = reinterpret_cast<SeedAllFn>(
        install_hook(VA_AFR_SEED_ALL, exp_afr_seed, sizeof(exp_afr_seed),
                     reinterpret_cast<void*>(&hook_afr_seed_all), true));
    g_orig_asi_seed_all = reinterpret_cast<SeedAllFn>(
        install_hook(VA_ASI_SEED_ALL, exp_asi_seed, sizeof(exp_asi_seed),
                     reinterpret_cast<void*>(&hook_asi_seed_all), true));
    g_orig_eur_upd_coeff = reinterpret_cast<EurUpdCoeffFn>(
        install_hook(VA_EUR_UPD_COEFF, exp_eur_coef, sizeof(exp_eur_coef),
                     reinterpret_cast<void*>(&hook_eur_upd_coeff), true));
    g_orig_eur_upd_club_cf = reinterpret_cast<EurUpdClubCoefFn>(
        install_hook(VA_EUR_UPD_CLUB_COEF, exp_club_cf, sizeof(exp_club_cf),
                     reinterpret_cast<void*>(&hook_eur_upd_club_coef), true));
    g_orig_pick_nat_teams = reinterpret_cast<PickNatTeamsRetFn>(
        install_hook(VA_PICK_NAT_TEAMS, exp_pick_nat, sizeof(exp_pick_nat),
                     reinterpret_cast<void*>(&hook_pick_nat_teams), true));
    g_orig_team_rep_cmp = reinterpret_cast<TeamRepCmpFn>(
        install_hook(VA_TEAM_REP_CMP, exp_rep_cmp, sizeof(exp_rep_cmp),
                     reinterpret_cast<void*>(&hook_team_rep_cmp), true));

    if (!g_orig_eur_seed_all || !g_orig_afr_seed_all || !g_orig_asi_seed_all ||
        !g_orig_eur_upd_coeff || !g_orig_eur_upd_club_cf ||
        !g_orig_pick_nat_teams || !g_orig_team_rep_cmp) {
        log_gfx_error("Module 13 hook install partial failure (eur=%d afr=%d asi=%d ucoef=%d ccoef=%d pick=%d cmp=%d)",
                      g_orig_eur_seed_all != nullptr, g_orig_afr_seed_all != nullptr,
                      g_orig_asi_seed_all != nullptr, g_orig_eur_upd_coeff != nullptr,
                      g_orig_eur_upd_club_cf != nullptr, g_orig_pick_nat_teams != nullptr,
                      g_orig_team_rep_cmp != nullptr);
    } else {
        log_newgame_diag("Module 13 installed (7/7 hooks: EUR/AFR/ASI seed + PICK_NAT/CMP + UEFA club/nat coeff)");
    }
}

// ============================================================================
// Module 14: Post-DB-Load Zombie Free-Agent Retirement Filter
//   Hooks DATABASE::load_people_db_file (0x00A11060, sole caller 0x004634C0
//   during New Game setup only; never invoked on Load Savegame).
//   Reads pl_hist_index.dat / pl_hist_id.dat / pl_hist_dt.dat read-only via
//   memory-mapped files and O(log N) binary search, then retires qualifying
//   zombie free-agent pure players via FM 2006's native RETIRED_PERSON (0x00A96720)
//   + DATABASE::replace_person (0x009EF7A0) + DATABASE::rebuild_all_players (0x009E5530).
//
//   Strict Rules:
//     - Non-playing staff (managers, coaches, scouts, physios, chairmen, officials,
//       player-staff with get_non_player() != NULL) are NEVER touched.
//     - Players with a current club or loan club are NEVER touched.
//     - Free agents with Career Stats entry for 2022-23, 2023-24, 2023, or 2024
//       (pl_hist start_year >= 2022, i.e. season ending >= 2023) -> KEPT ACTIVE.
//     - Free agents with empty Career Stats & birth_year >= 2003 -> KEPT ACTIVE.
//     - Free agents with last Career Stats <= 2021-22 (start_year in 1..2021,
//       i.e. season ended <= 2022, e.g. Kevin Kuranyi 2004-05) -> RETIRED.
//     - Free agents with empty Career Stats & birth_year in 1900..2002 -> RETIRED.
// ============================================================================
enum ZombieVerdict : int {
    ZOMBIE_KEEP_NON_PLAYER   = 0,
    ZOMBIE_KEEP_HAS_CLUB     = 1,
    ZOMBIE_KEEP_RECENT_HIST  = 2,
    ZOMBIE_KEEP_YOUNG_EMPTY  = 3,
    ZOMBIE_RETIRE_STALE_HIST = 4,
    ZOMBIE_RETIRE_EMPTY_OLD  = 5,
    ZOMBIE_RETIRE_AGE_43PLUS = 6,
};

static int classify_zombie_free_agent(bool is_pure_player, bool has_club,
                                      uint16_t max_hist_start_yr, uint16_t birth_year) {
    if (!is_pure_player) return ZOMBIE_KEEP_NON_PLAYER;
    // Universal age 43+ retirement cutoff on summer 2024 (birth_year <= 1981), regardless of club contract!
    if (birth_year > 0u && birth_year <= era_stale_age_birth_cutoff()) {
        return ZOMBIE_RETIRE_AGE_43PLUS;
    }
    if (has_club)        return ZOMBIE_KEEP_HAS_CLUB;
    if (max_hist_start_yr > 0u) {
        // FM 2006 pl_hist_dt.dat stores season START year:
        //   2022 = season 2022-23 (ended 2023, e.g. David De Gea) -> KEEP
        //   2023 = season 2023-24 / 2023                          -> KEEP
        //   2024 = season 2024                                    -> KEEP
        //   <= 2021 = season 2021-22 (ended 2022) or older        -> RETIRE
        return (max_hist_start_yr >= 2022u) ? ZOMBIE_KEEP_RECENT_HIST : ZOMBIE_RETIRE_STALE_HIST;
    }
    // Empty Career Stats (0 rows): retire adults born <= 2002; keep youth >= 2003 (and guard invalid 0)
    if (birth_year >= 1900u && birth_year <= 2002u) {
        return ZOMBIE_RETIRE_EMPTY_OLD;
    }
    return ZOMBIE_KEEP_YOUNG_EMPTY;
}

// Pure testable classifiers for 206-league stale-club diagnostic scan & protected 1-for-1 swaps
static bool is_club_diag_stale_age(int squad_cnt, int sum_age_2024, int cnt_le_1982, bool is_ext) {
    if (is_ext) return true;
    if (squad_cnt <= 0) return false;
    // avg_age >= 33.0 OR > 40% born <= 1982
    return (sum_age_2024 >= squad_cnt * 33) || (cnt_le_1982 * 10 > squad_cnt * 4);
}

// Whitelist of verified bankrupt/defunct 2005 ghost clubs stuck in active European divisions.
// Always gated by an age/birth-year check so revived namesake clubs with modern squads are NEVER swapped.
static bool is_whitelisted_2005_ghost_club(uint32_t nat_uid, uint32_t div_uid, uint32_t club_uid) {
    if (nat_uid == 757u && div_uid == 1u      && (club_uid == 265u || club_uid == 6600031u)) return true; // Belgium D1: KSC Lokeren, Germinal Beerschot
    if (nat_uid == 784u && div_uid == 30u     && (club_uid == 1016u || club_uid == 1045u))   return true; // Netherlands D2: HFC Haarlem, BV Veendam
    if (nat_uid == 761u && div_uid == 129645u &&  club_uid == 129829u)                       return true; // Croatia D1: Kamen Ingrad
    if (nat_uid == 769u && div_uid == 18u     && (club_uid == 885u || club_uid == 2015u))    return true; // France D3: Sporting Toulon Var, Gazelec Ajaccio
    if (nat_uid == 793u && div_uid == 47u     &&  club_uid == 5100045u)                      return true; // Scotland D3: Gretna
    if (nat_uid == 801u && div_uid == 130672u && (club_uid == 1939u || club_uid == 1945u || club_uid == 350022u)) return true; // Wales D1: Llanelli, Rhyl, Cefn Druids
    return false;
}

// Whitelist of 2005-frozen divisions with large modern replacement pools (verified via audit_stale_clubs_report.txt).
// Always gated by an age/birth-year check so live modern clubs in these divisions are NEVER swapped.
static bool is_whitelisted_2005_stale_div(uint32_t nat_uid, uint32_t div_uid) {
    // Note: former Montenegrin group 5745020 (Serbia) removed (0 teams; modern Serbia D2 is 5776050 via serbia_pyramid.h)
    if (nat_uid == 1438u && div_uid == 432262u)  return true; // New Zealand Premiership
    if (nat_uid == 790u  && div_uid == 7540080u) return true; // Romania Liga II - Seria I
    if (nat_uid == 772u  && div_uid == 129651u)  return true; // Greece Super League 2
    if (nat_uid == 379u  && div_uid == 135974u)  return true; // Mexico Liga de Expansion MX
    if (nat_uid == 390u  && div_uid == 42u)      return true; // U.S.A. NASL
    if (nat_uid == 761u  && div_uid == 129987u)  return true; // Croatia Second League North
    return false;
}

// STRICT live-club protection rule:
//   - NEVER touch Germany (nat_uid == 771: Bundesliga / 2. Bundesliga / Regionalliga).
//   - Auto-swap 1-for-1 ONLY for:
//       1) Explicitly defunct/extinct clubs (is_ext == true) in any playable division outside Germany;
//       2) Ukrainian Persha Liha (nat=800, div=5314302): >= 50% born <= 1981 OR avg_age >= 36.0;
//       3) Explicit European bankrupt 2005 ghost clubs (Belgium/Netherlands/Croatia/France/Scotland/Wales):
//          avg_age >= 35.0 OR > 40% born <= 1982 (protects revived clubs with young squads);
//       4) Whitelisted 2005-frozen divisions (Serbia/NZ/Romania/Greece/Mexico/USA/Croatia D2):
//          avg_age >= 35.0 OR >= 50% born <= 1982 (protects modern clubs in those divisions).
//   - All other live clubs with high avg age are ONLY logged for visual review (NEVER auto-swapped!).
static bool should_auto_swap_stale_club(uint32_t nat_uid, uint32_t div_uid, uint32_t club_uid,
                                        int squad_cnt, int sum_age_2024,
                                        int cnt_le_1981, int cnt_le_1982,
                                        bool is_ext) {
    if (nat_uid == 771u) return false; // Protect Germany division structure strictly
    if (is_ext)          return true;  // Explicitly defunct/extinct (EXT) club
    if (squad_cnt < 3)   return false; // Never swap empty/undersized non-EXT club

    if (nat_uid == 800u && div_uid == 5314302u) {
        return (cnt_le_1981 * 2 >= squad_cnt || sum_age_2024 >= squad_cnt * 36);
    }
    if (is_whitelisted_2005_ghost_club(nat_uid, div_uid, club_uid)) {
        return (sum_age_2024 >= squad_cnt * 35 || cnt_le_1982 * 5 > squad_cnt * 2);
    }
    if (is_whitelisted_2005_stale_div(nat_uid, div_uid)) {
        return (sum_age_2024 >= squad_cnt * 35 || cnt_le_1982 * 2 >= squad_cnt);
    }
    return false;
}

static bool is_modern_replacement_candidate(int squad_cnt, int sum_age_2024,
                                            int cnt_le_1981, int cnt_ge_1985,
                                            bool is_ext, bool is_reserve) {
    if (is_ext || is_reserve) return false;
    if (squad_cnt < 8 || cnt_ge_1985 < 6) return false;
    // Strictly modern 2024 squad: < 20% born <= 1981 AND avg_age < 31.5
    if (cnt_le_1981 * 5 >= squad_cnt) return false;
    if (sum_age_2024 * 2 >= squad_cnt * 63) return false;
    return true;
}

// Runtime telemetry shared between Step 1/2/3 and season_audit.log [STALE_CLUB_AUDIT]
static uint32_t g_audit_retired_43plus_club = 0;
static uint32_t g_audit_retired_43plus_fa   = 0;
static uint32_t g_stale_scan_divs_checked   = 0;
static uint32_t g_stale_scan_flagged_total  = 0;
static uint32_t g_stale_scan_divs_flagged   = 0;
static uint32_t g_stale_swaps_done_total    = 0;
static uint32_t g_stale_swaps_unfilled      = 0;

struct StaleAuditSwapRec {
    uint32_t nat_uid;
    uint32_t div_uid;
    uint32_t out_uid;
    uint32_t in_uid;
    int16_t  in_rep;
    float    out_avg;
    float    in_avg;
    uint16_t out_le81;
    uint16_t out_sq;
    uint16_t in_sq;
    uint8_t  out_is_bteam;
    uint8_t  out_is_ext;
    char     nat_name[36];
    char     div_name[48];
    char     out_name[48];
    char     in_name[48];
};

struct StaleAuditDivSummary {
    uint32_t nat_uid;
    uint32_t div_uid;
    uint16_t teams_cnt;
    uint16_t flagged_cnt;
    uint16_t stale50_cnt;
    uint16_t ext_cnt;
    char     nat_name[36];
    char     div_name[48];
};

static constexpr uint32_t MAX_STALE_AUDIT_SWAPS = 256u;
static constexpr uint32_t MAX_STALE_AUDIT_DIVS  = 256u;
static StaleAuditSwapRec    g_stale_audit_swaps[MAX_STALE_AUDIT_SWAPS] = {};
static uint32_t             g_stale_audit_swap_cnt = 0;
static StaleAuditDivSummary g_stale_audit_divs[MAX_STALE_AUDIT_DIVS] = {};
static uint32_t             g_stale_audit_div_cnt = 0;

// Captured live from VA_RGS_ADD_DIV (0x00AD0050) during RGM_build_list (all 49 stock + 153 non-stock nations)
struct RgsPlayableCall {
    uint32_t div_uid;
    uint8_t  arg_lvl;
};
static constexpr uint32_t MAX_RGS_PLAYABLE_CALLS = 512u;
static RgsPlayableCall g_rgs_playable_calls[MAX_RGS_PLAYABLE_CALLS] = {};
static uint32_t        g_rgs_playable_call_cnt = 0;

using RgsAddDivHookFn = void (__thiscall*)(void* rgs, uint32_t div_uid, uint8_t lvl, uint8_t flg);
static RgsAddDivHookFn g_orig_rgs_add_div = nullptr;

static void __fastcall hook_rgs_add_div(void* rgs, void* /*edx*/, uint32_t div_uid, uint8_t lvl, uint8_t flg) {
    if (div_uid != 0u) {
        bool seen = false;
        for (uint32_t i = 0; i < g_rgs_playable_call_cnt; ++i) {
            if (g_rgs_playable_calls[i].div_uid == div_uid) {
                if (lvl > g_rgs_playable_calls[i].arg_lvl) g_rgs_playable_calls[i].arg_lvl = lvl;
                seen = true;
                break;
            }
        }
        if (!seen && g_rgs_playable_call_cnt < MAX_RGS_PLAYABLE_CALLS) {
            g_rgs_playable_calls[g_rgs_playable_call_cnt++] = { div_uid, lvl };
        }
    }
    if (g_orig_rgs_add_div) {
        g_orig_rgs_add_div(rgs, div_uid, lvl, flg);
    }
}

struct PlHistMaxYearReader {
    struct MappedFile {
        HANDLE         hFile = INVALID_HANDLE_VALUE;
        HANDLE         hMap  = nullptr;
        const uint8_t* ptr   = nullptr;
        size_t         size  = 0;

        bool open(const char* path) {
            hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hFile == INVALID_HANDLE_VALUE) return false;
            LARGE_INTEGER li;
            if (!GetFileSizeEx(hFile, &li) || li.QuadPart < 13 || li.QuadPart > 512LL * 1024 * 1024) {
                close();
                return false;
            }
            size = static_cast<size_t>(li.QuadPart);
            hMap = CreateFileMappingA(hFile, nullptr, PAGE_READONLY, 0, 0, nullptr);
            if (!hMap) { close(); return false; }
            ptr = reinterpret_cast<const uint8_t*>(MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0));
            if (!ptr) { close(); return false; }
            return true;
        }
        void close() {
            if (ptr)   { UnmapViewOfFile(ptr); ptr = nullptr; }
            if (hMap)  { CloseHandle(hMap); hMap = nullptr; }
            if (hFile != INVALID_HANDLE_VALUE) { CloseHandle(hFile); hFile = INVALID_HANDLE_VALUE; }
            size = 0;
        }
    };

    MappedFile f_idx;
    MappedFile f_id;
    MappedFile f_dt;
    int32_t    n_idx = 0;

    bool open(const char* db_dir) {
        if (!db_dir || !db_dir[0]) return false;
        char p_idx[MAX_PATH * 2], p_id[MAX_PATH * 2], p_dt[MAX_PATH * 2];
        snprintf(p_idx, sizeof(p_idx), "%s\\pl_hist_index.dat", db_dir);
        snprintf(p_id,  sizeof(p_id),  "%s\\pl_hist_id.dat",    db_dir);
        snprintf(p_dt,  sizeof(p_dt),  "%s\\pl_hist_dt.dat",    db_dir);
        if (!f_idx.open(p_idx) || !f_id.open(p_id) || !f_dt.open(p_dt)) {
            close();
            return false;
        }
        int32_t cnt = 0;
        memcpy(&cnt, f_idx.ptr + 9, 4);
        if (cnt <= 0 || static_cast<size_t>(cnt) * 8u + 13u > f_idx.size) {
            close();
            return false;
        }
        n_idx = cnt;
        return true;
    }

    void close() {
        f_idx.close();
        f_id.close();
        f_dt.close();
        n_idx = 0;
    }

    uint16_t get_max_year(int32_t person_uid) const {
        if (n_idx <= 0 || !f_idx.ptr || !f_id.ptr || !f_dt.ptr) return 0u;
        const uint8_t* base = f_idx.ptr + 13;
        int32_t lo = 0, hi = n_idx - 1;
        int32_t found_slot = -1;
        while (lo <= hi) {
            int32_t mid = lo + ((hi - lo) >> 1);
            int32_t u = 0;
            memcpy(&u, base + static_cast<size_t>(mid) * 8u, 4);
            if (u == person_uid) {
                memcpy(&found_slot, base + static_cast<size_t>(mid) * 8u + 4u, 4);
                break;
            }
            if (u < person_uid) lo = mid + 1;
            else                hi = mid - 1;
        }
        if (found_slot < 0) return 0u;

        size_t id_off = 9u + static_cast<size_t>(found_slot) * 8u;
        if (id_off + 8u > f_id.size) return 0u;
        int32_t s_off = -1, e_off = -1;
        memcpy(&s_off, f_id.ptr + id_off,     4);
        memcpy(&e_off, f_id.ptr + id_off + 4, 4);

        uint16_t max_yr = 0u;
        int32_t cur = s_off;
        for (int guard = 0; cur >= 0 && guard < 120; ++guard) {
            size_t dt_off = 9u + static_cast<size_t>(cur);
            if (dt_off + 17u > f_dt.size) break;
            uint16_t yr = 0u;
            int32_t nxt = -1;
            memcpy(&yr,  f_dt.ptr + dt_off,      2);
            memcpy(&nxt, f_dt.ptr + dt_off + 13, 4);
            if (yr >= 1940u && yr <= static_cast<uint16_t>(era_start_year() + 2u) && yr > max_yr) {
                max_yr = yr;
            }
            if (cur == e_off) break;
            cur = nxt;
        }
        return max_yr;
    }
};

static void extract_fm_str_utf8(const void* fm_str, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(fm_str)) return;
    // Verified SI_STRING layout (0x00C4FA90): [fm_str+8] -> StringData*, [sd+4] -> u16 len, [sd+8] -> const wchar_t*
    void* sd = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fm_str) + 0x08);
    if (!is_plausible_ptr(sd)) return;
    uint16_t len = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(sd) + 4);
    if (len == 0 || len > 512) return;
    const wchar_t* wchars = *reinterpret_cast<const wchar_t* const*>(reinterpret_cast<const uint8_t*>(sd) + 8);
    uintptr_t wv = reinterpret_cast<uintptr_t>(wchars);
    if (wv < 0x00010000u || wv >= 0xFFFE0000u || (wv & 1u) != 0u) return;
    int n = WideCharToMultiByte(CP_UTF8, 0, wchars, static_cast<int>(len),
                                out, static_cast<int>(cap - 1), nullptr, nullptr);
    if (n > 0 && static_cast<size_t>(n) < cap) out[n] = '\0';
    else out[0] = '\0';
}

static void format_person_display_name(void* fn_rec, void* sn_rec, void* cn_rec, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    char cn[128] = {0}, fn[128] = {0}, sn[128] = {0};
    if (is_plausible_ptr(cn_rec)) extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(cn_rec) + 0x1C, cn, sizeof(cn));
    if (cn[0]) {
        snprintf(out, cap, "%s", cn);
        return;
    }
    if (is_plausible_ptr(fn_rec)) extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(fn_rec) + 0x1C, fn, sizeof(fn));
    if (is_plausible_ptr(sn_rec)) extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(sn_rec) + 0x1C, sn, sizeof(sn));
    if (fn[0] && sn[0])      snprintf(out, cap, "%s %s", fn, sn);
    else if (sn[0])          snprintf(out, cap, "%s", sn);
    else if (fn[0])          snprintf(out, cap, "%s", fn);
    else                     snprintf(out, cap, "<unnamed>");
}

using LoadPeopleDbFileFn  = bool  (__thiscall*)(void* db, void* path_obj, uint8_t f1, uint8_t f2, void* cb);
using RebuildAllPlayersFn = void  (__thiscall*)(void* db);
using DbReplacePersonFn   = void  (__thiscall*)(void* db, void* new_person, int32_t person_rid);
using RetiredPersonCtorFn = void* (__thiscall*)(void* rp, int32_t uid, void* fn_str, void* sn_str, void* cn_str);
using StepArrClearFn      = void  (__thiscall*)(void* arr, uint8_t a, uint8_t b);
using PersonGetPtrFn      = void* (__thiscall*)(void* person);
using PersonGetNameRecFn  = void* (__thiscall*)(void* person, uint8_t flag);

static LoadPeopleDbFileFn g_orig_load_people_db_file = nullptr;

static void __cdecl retire_zombies_after_db_load_inner(void* raw_db) {
    if (!is_plausible_ptr(raw_db)) return;
    // Classic historical profiles (e.g. 2005/06) come directly from stock FM 2006 DB and have
    // ZERO 20-year-old leftover 2024/25 zombies — never retire authentic 2005 players/managers!
    if (era_start_year() < 2024u) {
        log_newgame_diag("zombie_retire: SKIPPED (classic era start_year=%u; authentic players/staff preserved)",
                         static_cast<unsigned>(era_start_year()));
        return;
    }
    uint8_t* db = reinterpret_cast<uint8_t*>(raw_db);
    DbTable* person_db = *reinterpret_cast<DbTable**>(db + 0x34);
    if (!is_plausible_ptr(person_db) || !is_plausible_ptr(person_db->arr)) return;
    StepArray* arr = person_db->arr;
    int32_t count = arr->count;
    if (count <= 0 || count > 2000000 || !is_plausible_ptr(arr->data)) return;

    DWORD t0 = GetTickCount();

    // Open pl_hist_*.dat read-only from active DB folder (try VA_DB_DIR_FM_STR, then data\db, then data\db_2024)
    PlHistMaxYearReader hist;
    char used_db_dir[MAX_PATH * 2] = {0};
    bool hist_ok = false;

    char gm_dir[MAX_PATH * 2] = {0};
    extract_fm_str_utf8(reinterpret_cast<const void*>(VA_DB_DIR_FM_STR), gm_dir, sizeof(gm_dir));
    init_exe_dir_only();
    // Module 47: Always prefer active season profile DB folder first when non-default profile is active!
    char era_db_a[MAX_PATH] = {0};
    if (era_get_active_db_dir_a(era_db_a, sizeof(era_db_a)) && hist.open(era_db_a)) {
        snprintf(used_db_dir, sizeof(used_db_dir), "%s", era_db_a);
        hist_ok = true;
    }
    if (!hist_ok && gm_dir[0] && hist.open(gm_dir)) {
        snprintf(used_db_dir, sizeof(used_db_dir), "%s", gm_dir);
        hist_ok = true;
    }
    if (!hist_ok && gm_dir[0] && g_exe_dir[0]) {
        char cand[MAX_PATH * 2];
        snprintf(cand, sizeof(cand), "%s\\%s", g_exe_dir, gm_dir);
        if (hist.open(cand)) {
            snprintf(used_db_dir, sizeof(used_db_dir), "%s", cand);
            hist_ok = true;
        }
    }
    if (!hist_ok) {
        const char* rels[2] = { "data\\db", "data\\db_2024" };
        for (int i = 0; i < 2 && !hist_ok; ++i) {
            char cand[MAX_PATH * 2];
            snprintf(cand, sizeof(cand), "%s\\%s", g_exe_dir, rels[i]);
            if (hist.open(cand)) {
                snprintf(used_db_dir, sizeof(used_db_dir), "%s", cand);
                hist_ok = true;
            }
        }
    }
    if (!hist_ok) {
        log_newgame_diag("zombie_retire: SKIPPED (could not open pl_hist_index/id/dt.dat; gm_dir='%s')", gm_dir);
        return;
    }

    // Clear DATABASE::all_players ([db+0x74]) before batch so DATABASE::replace_person runs in O(1)
    void* all_pl_arr = db + 0x74;
    void** all_pl_vt = *reinterpret_cast<void***>(all_pl_arr);
    if (is_plausible_ptr(all_pl_vt)) {
        reinterpret_cast<StepArrClearFn>(all_pl_vt[0x14 / 4])(all_pl_arr, 1u, 1u);
    }

    auto alloc_mem    = reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_COMP_ALLOC_190);
    auto rp_ctor      = reinterpret_cast<RetiredPersonCtorFn>(VA_RETIRED_PERSON_CTOR);
    auto replace_pers = reinterpret_cast<DbReplacePersonFn>(VA_DB_REPLACE_PERSON);
    void* empty_str   = reinterpret_cast<void*>(VA_EMPTY_FM_STR);

    uint32_t cnt_non_player    = 0;
    uint32_t cnt_player_staff  = 0;
    uint32_t cnt_with_club     = 0;
    uint32_t cnt_kept_recent22 = 0; // season 2022-23
    uint32_t cnt_kept_recent23 = 0; // season 2023-24 / 2023 / 2024
    uint32_t cnt_kept_young    = 0; // empty history, birth_year >= 2003
    uint32_t cnt_ret_stale     = 0; // last Career Stats <= 2021-22 (ended <= 2022)
    uint32_t cnt_ret_empty_old = 0; // empty Career Stats, birth_year <= 2002
    uint32_t cnt_ret_age43_clb = 0; // birth_year <= 1981 (43+ yrs) WITH club contract
    uint32_t cnt_ret_age43_fa  = 0; // birth_year <= 1981 (43+ yrs) free agent
    uint32_t cnt_logged_sample = 0;
    uint32_t cnt_logged_43clb  = 0;

    bool kuranyi_seen = false;
    bool degea_seen   = false;

    auto remove_from_team_squad = [](void* tm, void* person, void* pl_sub, void* pl_base) {
        if (!is_plausible_ptr(tm)) return;
        uint8_t* sq_arr = reinterpret_cast<uint8_t*>(tm) + 0x80;
        int16_t sq_cnt  = *reinterpret_cast<int16_t*>(sq_arr + 8);
        void** sq_vt    = *reinterpret_cast<void***>(sq_arr);
        if (sq_cnt > 0 && sq_cnt <= 2000 && is_plausible_ptr(sq_vt)) {
            using LocalGetAtFn = void* (__thiscall*)(void*, int32_t);
            using LocalRemAtFn = void  (__thiscall*)(void*, int32_t, uint8_t, uint8_t);
            auto sq_get = reinterpret_cast<LocalGetAtFn>(sq_vt[0x28 / 4]);
            auto sq_rem = reinterpret_cast<LocalRemAtFn>(sq_vt[0x0C / 4]);
            for (int32_t s = sq_cnt - 1; s >= 0; --s) {
                void* el = sq_get(sq_arr, s);
                if (el == person || el == pl_sub || el == pl_base) {
                    sq_rem(sq_arr, s, 1u, 0u);
                }
            }
        }
    };

    for (int32_t rid = 0; rid < count; ++rid) {
        void* person = get_array_elem(arr, rid);
        if (!is_plausible_ptr(person)) continue;
        void** vt = *reinterpret_cast<void***>(person);
        if (!is_plausible_ptr(vt)) continue;

        void* pl_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x26C / 4])(person);
        void* pl_base = reinterpret_cast<PersonGetPtrFn>(vt[0x278 / 4])(person);
        void* np_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x284 / 4])(person);
        if (!pl_sub || !pl_base) {
            // v30 Block 1.4: retire unemployed veteran legend non-players (age >= 73, dob_yr <= 1951,
            // e.g. Lippi/Irureta/Wenger/Ferguson protected on disk by CLUB.n70) into live RETIRED_PERSON (flag=1)
            // so club-legend pointers stay valid while they never re-enter the 2024 manager job market!
            // CRITICAL (v0.7.5): MUST ALSO check vt[0x0E0/4] (get_nt_team())! Previously omitting NT employment
            // falsely retired ~10 active European national-team-only staff born <= 1951 (e.g. Josef Schmitt, GER Physio,
            // dob=1944, cl_rid=-1, nt_rid=682, nt_job=12) into RETIRED_PERSON while leaving them in TEAM_NAT's physios/staff vectors!
            if (np_sub) {
                bool has_club_or_contract =
                    reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x0F0 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x0F4 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x150 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x154 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x158 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x160 / 4])(person) != nullptr ||
                    reinterpret_cast<PersonGetPtrFn>(vt[0x164 / 4])(person) != nullptr;
                bool has_nt_job =
                    reinterpret_cast<PersonGetPtrFn>(vt[0x0E0 / 4])(person) != nullptr;
                bool employed = (has_club_or_contract || has_nt_job);
                if (!employed) {
                    const uint8_t* np_dob = reinterpret_cast<const uint8_t*>(
                        reinterpret_cast<PersonGetPtrFn>(vt[0x0AC / 4])(person));
                    uint16_t np_dob_yr = is_plausible_ptr(np_dob)
                        ? *reinterpret_cast<const uint16_t*>(np_dob + 6) : 0u;
                    if (np_dob_yr > 0u && np_dob_yr <= 1951u) {
                        void* rp = alloc_mem(0x44u);
                        if (rp) {
                            int32_t np_uid = call_get_uid(person);
                            void* fn_r = reinterpret_cast<PersonGetNameRecFn>(vt[0x074 / 4])(person, 0u);
                            void* sn_r = reinterpret_cast<PersonGetNameRecFn>(vt[0x078 / 4])(person, 0u);
                            void* cn_r = reinterpret_cast<PersonGetNameRecFn>(vt[0x07C / 4])(person, 0u);
                            void* fn_s = is_plausible_ptr(fn_r) ? (reinterpret_cast<uint8_t*>(fn_r) + 0x1C) : empty_str;
                            void* sn_s = is_plausible_ptr(sn_r) ? (reinterpret_cast<uint8_t*>(sn_r) + 0x1C) : empty_str;
                            void* cn_s = is_plausible_ptr(cn_r) ? (reinterpret_cast<uint8_t*>(cn_r) + 0x1C) : empty_str;
                            rp_ctor(rp, np_uid, fn_s, sn_s, cn_s);
                            reinterpret_cast<uint8_t*>(rp)[0x40] = 1u; // retired non-player
                            replace_pers(db, rp, rid);
                            ++cnt_ret_empty_old;
                            continue;
                        }
                    }
                }
            }
            ++cnt_non_player;
            continue;
        }
        if (np_sub) {
            // Preserve player-staff (coaches/managers/scouts) strictly per staff safety rule
            ++cnt_player_staff;
            continue;
        }

        void* cl_team   = reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person);
        void* loan_team = reinterpret_cast<PersonGetPtrFn>(vt[0x164 / 4])(person);
        bool  has_club  = (cl_team != nullptr || loan_team != nullptr);

        int32_t  uid = call_get_uid(person);
        uint16_t dob_yr = 0u;
        const uint8_t* dob_obj = reinterpret_cast<const uint8_t*>(
            reinterpret_cast<PersonGetPtrFn>(vt[0x0AC / 4])(person));
        if (is_plausible_ptr(dob_obj)) {
            dob_yr = *reinterpret_cast<const uint16_t*>(dob_obj + 6);
        }

        bool force_43plus = (dob_yr > 0u && dob_yr <= era_stale_age_birth_cutoff());
        if (has_club && !force_43plus) {
            ++cnt_with_club;
            continue;
        }

        uint16_t max_yr = force_43plus ? 0u : hist.get_max_year(uid);
        int verdict = classify_zombie_free_agent(true, has_club, max_yr, dob_yr);

        if (verdict == ZOMBIE_KEEP_HAS_CLUB) {
            ++cnt_with_club;
            continue;
        }
        if (verdict == ZOMBIE_KEEP_RECENT_HIST) {
            if (max_yr == 2022u) ++cnt_kept_recent22;
            else                 ++cnt_kept_recent23;
            if (uid == 1867030171 && !degea_seen) {
                degea_seen = true;
                log_newgame_diag("zombie_retire CHECK: David De Gea (uid=%d dob=%u max_hist_yr=%u [2022-23]) -> KEPT ACTIVE",
                                 uid, static_cast<unsigned>(dob_yr), static_cast<unsigned>(max_yr));
            }
            continue;
        }
        if (verdict == ZOMBIE_KEEP_YOUNG_EMPTY) {
            ++cnt_kept_young;
            continue;
        }

        // If retiring a contracted 43+ player (birth_year <= 1981), cleanly strip contracts & TEAM::squad first!
        if (has_club) {
            using LocalSetPtrFn = void (__thiscall*)(void*, void*);
            using LocalSetU8Fn  = void (__thiscall*)(void*, uint8_t);
            auto remove_ct = reinterpret_cast<LocalSetPtrFn>(vt[0x16C / 4]);
            for (int guard = 0; guard < 4; ++guard) {
                void* lc = reinterpret_cast<PersonGetPtrFn>(vt[0x154 / 4])(person);
                if (!is_plausible_ptr(lc)) break;
                remove_ct(person, lc);
            }
            for (int guard = 0; guard < 4; ++guard) {
                void* cc = reinterpret_cast<PersonGetPtrFn>(vt[0x158 / 4])(person);
                if (!is_plausible_ptr(cc)) break;
                remove_ct(person, cc);
            }
            remove_from_team_squad(cl_team, person, pl_sub, pl_base);
            if (loan_team && loan_team != cl_team) {
                remove_from_team_squad(loan_team, person, pl_sub, pl_base);
            }
            reinterpret_cast<LocalSetPtrFn>(vt[0x2AC / 4])(person, nullptr);
            reinterpret_cast<LocalSetU8Fn>(vt[0x2B0 / 4])(person, 0u);
        }

        // Retire this player cleanly into RETIRED_PERSON
        void* fn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x074 / 4])(person, 0u);
        void* sn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x078 / 4])(person, 0u);
        void* cn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x07C / 4])(person, 0u);

        bool is_kuranyi = (uid == 885107);
        bool log_43_club = (verdict == ZOMBIE_RETIRE_AGE_43PLUS && has_club && cnt_logged_43clb < 12u);
        if (cnt_logged_sample < 15u || log_43_club || (is_kuranyi && !kuranyi_seen)) {
            char pname[160];
            format_person_display_name(fn_rec, sn_rec, cn_rec, pname, sizeof(pname));
            const char* reason = (verdict == ZOMBIE_RETIRE_AGE_43PLUS)
                ? (has_club ? "age43+_club" : "age43+_fa")
                : ((verdict == ZOMBIE_RETIRE_STALE_HIST) ? "stale_hist" : "empty_old");
            if (is_kuranyi)       kuranyi_seen = true;
            else if (log_43_club) ++cnt_logged_43clb;
            else                  ++cnt_logged_sample;
            log_newgame_diag("  zombie_retire[%s] #%u: %s (uid=%d rid=%d dob=%u last_hist_yr=%u)",
                             reason, is_kuranyi ? 0u : (log_43_club ? cnt_logged_43clb : cnt_logged_sample),
                             pname, uid, rid, static_cast<unsigned>(dob_yr), static_cast<unsigned>(max_yr));
        }

        void* rp = alloc_mem(0x44u);
        if (!rp) continue;

        void* fn_str = is_plausible_ptr(fn_rec) ? (reinterpret_cast<uint8_t*>(fn_rec) + 0x1C) : empty_str;
        void* sn_str = is_plausible_ptr(sn_rec) ? (reinterpret_cast<uint8_t*>(sn_rec) + 0x1C) : empty_str;
        void* cn_str = is_plausible_ptr(cn_rec) ? (reinterpret_cast<uint8_t*>(cn_rec) + 0x1C) : empty_str;

        rp_ctor(rp, uid, fn_str, sn_str, cn_str);
        reinterpret_cast<uint8_t*>(rp)[0x40] = 2u; // retired player flag (verified @ 0x0077B9D9)
        replace_pers(db, rp, rid);

        if (verdict == ZOMBIE_RETIRE_AGE_43PLUS) {
            if (has_club) ++cnt_ret_age43_clb;
            else          ++cnt_ret_age43_fa;
        } else if (verdict == ZOMBIE_RETIRE_STALE_HIST) {
            ++cnt_ret_stale;
        } else {
            ++cnt_ret_empty_old;
        }
    }

    int32_t pl_hist_count = hist.n_idx;
    hist.close();

    // Invalidate PERSON_DB hash cache and rebuild DATABASE::all_players cleanly
    invalidate_array_cache(arr);
    reinterpret_cast<RebuildAllPlayersFn>(VA_REBUILD_ALL_PLAYERS)(db);

    DWORD dt_ms = GetTickCount() - t0;
    int32_t final_all_players = *reinterpret_cast<const int32_t*>(db + 0x7C);
    uint32_t total_kept_fa = cnt_kept_recent22 + cnt_kept_recent23 + cnt_kept_young;
    uint32_t total_ret_43  = cnt_ret_age43_clb + cnt_ret_age43_fa;
    uint32_t total_retired = cnt_ret_stale + cnt_ret_empty_old + total_ret_43;

    g_audit_retired_43plus_club = cnt_ret_age43_clb;
    g_audit_retired_43plus_fa   = cnt_ret_age43_fa;

    log_newgame_diag(
        "zombie_retire SUMMARY (%lums, hist='%s', pl_hist=%d): scanned=%d | untouched(non_pl=%u, pl_staff=%u, with_club=%u) | "
        "FA_KEPT=%u (2022-23=%u, 2023-24=%u, young_empty_dob>=2003=%u) | "
        "ZOMBIES_RETIRED=%u (age43+_club=%u, age43+_fa=%u, stale_hist<=2021=%u, empty_dob<=2002=%u) | final_all_players=%d | kuranyi_retired=%d",
        static_cast<unsigned long>(dt_ms), used_db_dir, static_cast<int>(pl_hist_count), static_cast<int>(count),
        cnt_non_player, cnt_player_staff, cnt_with_club,
        total_kept_fa, cnt_kept_recent22, cnt_kept_recent23, cnt_kept_young,
        total_retired, cnt_ret_age43_clb, cnt_ret_age43_fa, cnt_ret_stale, cnt_ret_empty_old,
        static_cast<int>(final_all_players), kuranyi_seen ? 1 : 0);
}

static void __cdecl rebuild_all_players_guarded(void* raw_db) {
    if (is_plausible_ptr(raw_db)) {
        reinterpret_cast<RebuildAllPlayersFn>(VA_REBUILD_ALL_PLAYERS)(raw_db);
    }
}

// ============================================================================
// Module 15:
//   1. EXT (Extinct) Club Archiving & Active Player Release (preserves history/UIDs)
//   2. Balanced Two-Way Lowest-Division Rotation & Weighted Random Lottery
//      (strictly for the 154 non-stock nations in g_world_leagues; NEVER stock nations)
//   3. Board / Titlebar Colors Mini-Patch for Gibraltar, Kosovo, Montenegro & Serbia
// ============================================================================
static inline uint32_t make_fm_colour(uint8_t r, uint8_t g, uint8_t b) {
    // Verified via COLOUR::load (0x00CB13E0) & server_db.dat: BGRA 0xAARRGGBB (byte0=B, byte1=G, byte2=R, byte3=A)
    return 0xFF000000u |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8)  |
           static_cast<uint32_t>(b);
}

struct BalkanBoardColorSpec {
    uint32_t    nat_uid;
    const char* name;
    uint32_t    bg;
    uint32_t    fg;
};

static const BalkanBoardColorSpec kBalkanGibraltarBoardColors[4] = {
    { 68002129u, "Gibraltar",  0xFFB40F19u, 0xFFFFFFFFu }, // RGB(180, 15, 25) / RGB(255, 255, 255)
    { 68002128u, "Kosovo",     0xFF194191u, 0xFFF0C337u }, // RGB(25, 65, 145) / RGB(240, 195, 55)
    { 68002127u, "Montenegro", 0xFFA5141Eu, 0xFFEBBE3Cu }, // RGB(165, 20, 30) / RGB(235, 190, 60)
    {      802u, "Serbia",     0xFFAF1423u, 0xFFFFFFFFu }, // RGB(175, 20, 35) / RGB(255, 255, 255)
};

static bool lookup_balkan_gibraltar_board_color(uint32_t nat_uid, uint32_t* out_bg, uint32_t* out_fg) {
    for (size_t i = 0; i < 4u; ++i) {
        if (kBalkanGibraltarBoardColors[i].nat_uid == nat_uid) {
            if (out_bg) *out_bg = kBalkanGibraltarBoardColors[i].bg;
            if (out_fg) *out_fg = kBalkanGibraltarBoardColors[i].fg;
            return true;
        }
    }
    return false;
}

static inline char ascii_to_upper_ch(char c) {
    return (c >= 'a' && c <= 'z') ? static_cast<char>(c - ('a' - 'A')) : c;
}

static bool ascii_ieq_n(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (ascii_to_upper_ch(a[i]) != ascii_to_upper_ch(b[i])) return false;
    }
    return true;
}

static bool ascii_ieq(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (ascii_to_upper_ch(*a) != ascii_to_upper_ch(*b)) return false;
        ++a;
        ++b;
    }
    return (*a == '\0' && *b == '\0');
}

// Case-insensitive match for "(EXT)", "[EXT]", " - EXT", or trailing " EXT".
// Never false-positives on substrings inside real words like "Extremadura" or "Textil".
static bool is_ext_club_name_utf8(const char* name) {
    if (!name || !name[0]) return false;
    size_t len = strlen(name);
    while (len > 0 && (name[len - 1] == ' ' || name[len - 1] == '\t' ||
                       name[len - 1] == '\r' || name[len - 1] == '\n')) {
        --len;
    }
    if (len < 4u) return false;

    for (size_t i = 0; i + 5u <= len; ++i) {
        if (ascii_ieq_n(name + i, "(EXT)", 5u)) return true;
        if (ascii_ieq_n(name + i, "[EXT]", 5u)) return true;
    }
    for (size_t i = 0; i + 6u <= len; ++i) {
        if (ascii_ieq_n(name + i, " - EXT", 6u)) {
            if (i + 6u == len || name[i + 6u] == ' ' || name[i + 6u] == '(' || name[i + 6u] == ')') {
                return true;
            }
        }
    }
    if (len >= 4u && (name[len - 4u] == ' ' || name[len - 4u] == '\t') &&
        ascii_ieq_n(name + len - 3u, "EXT", 3u)) {
        return true;
    }
    return false;
}

// Filter 4 helper: detect reserve / B / II / III / U21 / U19 / farm clubs.
// Returns:
//   2 = unambiguous youth/reserve club (U23/U21/U19/Reserves/Jong/Amateure) -> ALWAYS reject
//   1 = B/II/III/-2/2 suffix -> stripped base name written to out_base (reject if parent matches active club)
//   0 = normal standalone club
static int parse_reserve_club_name_utf8(const char* name, char* out_base, size_t base_cap) {
    if (out_base && base_cap > 0) out_base[0] = '\0';
    if (!name || !name[0]) return 0;

    size_t len = strlen(name);
    while (len > 0 && (name[len - 1] == ' ' || name[len - 1] == '\t')) --len;
    if (len < 3u) return 0;

    // Prefix: Dutch/Belgian style "Jong <Club>"
    if (len > 5u && ascii_ieq_n(name, "Jong ", 5u)) {
        if (out_base && base_cap > 0) {
            size_t blen = len - 5u;
            if (blen >= base_cap) blen = base_cap - 1u;
            memcpy(out_base, name + 5u, blen);
            out_base[blen] = '\0';
        }
        return 2;
    }

    static const char* const kUnambigSuffixes[] = {
        " U23", " U21", " U20", " U19", " U18",
        " U-23", " U-21", " U-20", " U-19", " U-18",
        " Reserves", " Reserve", " Res.", " Res",
        " (Reserves)", " (Res)", " Youth", " B-Team", " Amateure", " Am."
    };
    for (size_t i = 0; i < sizeof(kUnambigSuffixes) / sizeof(kUnambigSuffixes[0]); ++i) {
        size_t slen = strlen(kUnambigSuffixes[i]);
        if (len > slen && ascii_ieq_n(name + len - slen, kUnambigSuffixes[i], slen)) {
            if (out_base && base_cap > 0) {
                size_t blen = len - slen;
                while (blen > 0 && name[blen - 1] == ' ') --blen;
                if (blen >= base_cap) blen = base_cap - 1u;
                memcpy(out_base, name, blen);
                out_base[blen] = '\0';
            }
            return 2;
        }
    }

    static const char* const kParentSuffixes[] = {
        " (B)", " (II)", " (III)", " (C)",
        " III", " II", " B", " B.", " -2", "-2", " 2", " C"
    };
    for (size_t i = 0; i < sizeof(kParentSuffixes) / sizeof(kParentSuffixes[0]); ++i) {
        size_t slen = strlen(kParentSuffixes[i]);
        if (len > slen + 2u && ascii_ieq_n(name + len - slen, kParentSuffixes[i], slen)) {
            size_t blen = len - slen;
            while (blen > 0 && (name[blen - 1] == ' ' || name[blen - 1] == '-')) --blen;
            if (blen >= 3u) {
                if (out_base && base_cap > 0) {
                    if (blen >= base_cap) blen = base_cap - 1u;
                    memcpy(out_base, name, blen);
                    out_base[blen] = '\0';
                }
                return 1;
            }
        }
    }
    return 0;
}

static bool club_base_matches_name(const char* base, const char* active_name) {
    if (!base || !active_name || !base[0] || !active_name[0]) return false;
    if (ascii_ieq(base, active_name)) return true;
    size_t bl = strlen(base);
    size_t al = strlen(active_name);
    if (bl >= 4u && al > bl && ascii_ieq_n(active_name, base, bl) &&
        (active_name[bl] == ' ' || active_name[bl] == '-')) {
        return true;
    }
    if (al >= 4u && bl > al && ascii_ieq_n(base, active_name, al) &&
        (base[al] == ' ' || base[al] == '-')) {
        return true;
    }
    return false;
}

static bool is_reserve_or_farm_name_match(const char* name, const char* active_main_club) {
    char base[128] = {0};
    int kind = parse_reserve_club_name_utf8(name, base, sizeof(base));
    if (kind == 2) return true;
    if (kind == 1) {
        if (!active_main_club || !active_main_club[0]) return false;
        return club_base_matches_name(base, active_main_club);
    }
    return false;
}

// D1 <-> D2 strict parity formula for two-division non-stock countries:
//   min(D1_teams, D2_teams) >= 16 -> 3
//   10..15                        -> 2
//   < 10                          -> 1
static uint8_t calc_d1_d2_parity_releg(uint8_t d1_cnt, uint8_t d2_cnt) {
    uint8_t mn = (d1_cnt < d2_cnt) ? d1_cnt : d2_cnt;
    if (mn >= 16u) return 3u;
    if (mn >= 10u) return 2u;
    return 1u;
}

// Lowest active division <-> same-nation inactive pool swap_count formula:
//   inactive_clubs == 0                          -> 0
//   inactive_clubs in [1..2] OR lowest <= 10     -> 1
//   inactive_clubs in [3..6] OR lowest in 11..15 -> 2
//   inactive_clubs >= 7 AND lowest >= 16         -> 3
//   Always clamped to <= inactive_clubs and < lowest_div_teams.
static int calc_lowest_div_swap_count(int lowest_div_teams, int inactive_clubs) {
    if (inactive_clubs <= 0 || lowest_div_teams <= 1) return 0;
    int s = 0;
    if (inactive_clubs <= 2 || lowest_div_teams <= 10)      s = 1;
    else if (inactive_clubs <= 6 || lowest_div_teams <= 15) s = 2;
    else                                                    s = 3;
    if (s > inactive_clubs)    s = inactive_clubs;
    if (s >= lowest_div_teams) s = lowest_div_teams - 1;
    if (s < 0) s = 0;
    return s;
}

// Soft reputation boost for underdog clubs promoted from the inactive pool
static int16_t boost_promoted_reputation(int16_t rep) {
    if (rep < 600) {
        int32_t r = static_cast<int32_t>(rep) + 250;
        if (r > 10000) r = 10000;
        if (r < 0) r = 0;
        return static_cast<int16_t>(r);
    }
    return rep;
}

// Weighted random lottery WITHOUT replacement:
//   weight = 250 + clamp(rep, 0, 4000)
// Deterministic per (nat_uid, year, candidate pool) using SplitMix64.
static int weighted_lottery_pick_without_replacement(
    uint32_t nat_uid, uint16_t year, int n_cand,
    const uint32_t* uids, const int16_t* reps, int swap_count, int* out_indices) {
    if (!uids || !reps || !out_indices || n_cand <= 0 || swap_count <= 0) return 0;
    int k_need = (swap_count < n_cand) ? swap_count : n_cand;
    if (k_need > 16) k_need = 16;

    // Seed PRNG from (nat_uid, year, n_cand, XOR-hash of candidate UIDs)
    uint64_t seed = (static_cast<uint64_t>(nat_uid) << 32) ^
                    (static_cast<uint64_t>(year) * 0x9E3779B97F4A7C15ULL) ^
                    (static_cast<uint64_t>(n_cand) * 0xBF58476D1CE4E5B9ULL);
    for (int i = 0; i < n_cand; ++i) {
        seed = vsim_splitmix64(seed ^ static_cast<uint64_t>(uids[i]));
    }

    int picked = 0;
    bool used_stack[512];
    bool* used = used_stack;
    if (n_cand > 512) {
        used = reinterpret_cast<bool*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, static_cast<size_t>(n_cand)));
        if (!used) return 0;
    } else {
        memset(used_stack, 0, static_cast<size_t>(n_cand));
    }

    for (int p = 0; p < k_need; ++p) {
        uint64_t total_w = 0;
        for (int i = 0; i < n_cand; ++i) {
            if (used[i]) continue;
            int32_t r = reps[i];
            if (r < 0)    r = 0;
            if (r > 4000) r = 4000;
            total_w += static_cast<uint64_t>(250 + r);
        }
        if (total_w == 0) break;

        seed = vsim_splitmix64(seed + static_cast<uint64_t>(p) * 0xD1B54A32D192ED03ULL);
        uint64_t roll = seed % total_w;
        uint64_t acc  = 0;
        int chosen = -1;
        for (int i = 0; i < n_cand; ++i) {
            if (used[i]) continue;
            int32_t r = reps[i];
            if (r < 0)    r = 0;
            if (r > 4000) r = 4000;
            acc += static_cast<uint64_t>(250 + r);
            if (roll < acc) {
                chosen = i;
                break;
            }
        }
        if (chosen < 0) {
            for (int i = 0; i < n_cand; ++i) {
                if (!used[i]) { chosen = i; break; }
            }
        }
        if (chosen < 0) break;
        used[chosen] = true;
        out_indices[picked++] = chosen;
    }

    if (used != used_stack) {
        HeapFree(GetProcessHeap(), 0, used);
    }
    return picked;
}

static bool is_active_world_div_uid(uint32_t comp_uid) {
    if (comp_uid == 0u) return false;
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        if (g_world_leagues[i].d1_uid == comp_uid) return true;
        if (g_world_leagues[i].d2_uid != 0u && g_world_leagues[i].d2_cnt >= 6u &&
            g_world_leagues[i].d2_uid == comp_uid) return true;
        if (g_world_leagues[i].d3_uid != 0u && g_world_leagues[i].d3_cnt >= 6u &&
            g_world_leagues[i].d3_uid == comp_uid) return true;
    }
    return false;
}

static bool is_stock_world_div_uid(uint32_t comp_uid) {
    if (comp_uid == 0u) return false;
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        if (g_world_leagues[i].is_stock == 0) continue;
        if (g_world_leagues[i].d1_uid == comp_uid) return true;
        if (g_world_leagues[i].d2_uid != 0u && g_world_leagues[i].d2_uid == comp_uid) return true;
    }
    return false;
}

// Verified TEAM_CONTAINER / CLUB FM_STRING offsets (from 0x009E11C0 & CLUB::load 0x00A31C70):
//   [tc + 0x20] = long/full name, [tc + 0x30] = short name
//   [club + 0xBC] = club nickname/alt 1, [club + 0xCC] = club nickname/alt 2
static void read_club_best_name(const void* club, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(club)) return;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    static const size_t kOffs[4] = { 0x30u, 0x20u, 0xCCu, 0xBCu };
    for (size_t i = 0; i < 4u; ++i) {
        extract_fm_str_utf8(cb + kOffs[i], out, cap);
        if (out[0]) return;
    }
}

static void read_nation_best_name(const void* nat, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(nat)) return;
    const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
    extract_fm_str_utf8(nb + 0x30u, out, cap);
    if (out[0]) return;
    extract_fm_str_utf8(nb + 0x20u, out, cap);
}

static bool is_ext_club_obj(const void* club, bool* out_native_flag = nullptr, bool* out_name_marker = nullptr) {
    if (out_native_flag) *out_native_flag = false;
    if (out_name_marker) *out_name_marker = false;
    if (!is_plausible_ptr(club)) return false;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    bool nf = (cb[0xEC] & 0x20u) != 0;
    if (out_native_flag) *out_native_flag = nf;
    static const size_t kOffs[4] = { 0x20u, 0x30u, 0xBCu, 0xCCu };
    char buf[160];
    bool nm = false;
    for (size_t i = 0; i < 4u; ++i) {
        extract_fm_str_utf8(cb + kOffs[i], buf, sizeof(buf));
        if (buf[0] && is_ext_club_name_utf8(buf)) {
            nm = true;
            break;
        }
    }
    if (out_name_marker) *out_name_marker = nm;
    return nf || nm;
}

static bool club_ptr_in_sorted(void* const* arr, size_t n, void* key) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = lo + ((hi - lo) >> 1);
        uintptr_t v = reinterpret_cast<uintptr_t>(arr[mid]);
        uintptr_t k = reinterpret_cast<uintptr_t>(key);
        if (v == k) return true;
        if (v < k) lo = mid + 1u;
        else       hi = mid;
    }
    return false;
}

static void sort_ptr_array(void** arr, size_t n) {
    // Simple shell sort (tiny M <= ~500 pointers, zero recursion/CRT deps)
    for (size_t gap = n >> 1; gap > 0; gap >>= 1) {
        for (size_t i = gap; i < n; ++i) {
            void* tmp = arr[i];
            uintptr_t tv = reinterpret_cast<uintptr_t>(tmp);
            size_t j = i;
            while (j >= gap && reinterpret_cast<uintptr_t>(arr[j - gap]) > tv) {
                arr[j] = arr[j - gap];
                j -= gap;
            }
            arr[j] = tmp;
        }
    }
}

using PersonSetPtrFn     = void  (__thiscall*)(void* person, void* ptr);
using PersonSetU8Fn      = void  (__thiscall*)(void* person, uint8_t val);
using StepArrRemoveAtFn  = void  (__thiscall*)(void* arr, int32_t idx, uint8_t count, uint8_t free_elem);
using TcFindColourFn     = void* (__thiscall*)(void* tc, uint8_t idx, uint8_t flag);
using ClubIsSpecialFn    = bool  (__thiscall*)(void* club);

// Part 1 Runtime: Archive EXT clubs (WITHOUT deleting CLUB/TEAM!) & release their active players
static void remember_cleared_club_nation(void* club, void* nat);
static void* lookup_cleared_club_nation_linear(const void* club);
static void finish_cleared_club_nations();
// v16: PERSON-interface vtables (the people DB stores the PERSON sub-object; RTTI checked 2026-12-18).
static constexpr uintptr_t VA_PVT_ACTUAL_PLAYER        = 0x010F1034u;
static constexpr uintptr_t VA_PVT_ACTUAL_NON_PLAYER    = 0x010F851Cu;
static constexpr uintptr_t VA_PVT_ACTUAL_PLAYER_AND_NP = 0x0110ABF4u;
static constexpr uintptr_t VA_PVT_HUMAN_NON_PLAYER     = 0x010F6F8Cu;
static void __cdecl process_ext_clubs_and_release_players_inner(void* raw_db) {
    if (!is_plausible_ptr(raw_db)) return;
    DWORD t0 = GetTickCount();

    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    uint8_t* db      = reinterpret_cast<uint8_t*>(raw_db);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db + 0x34);
    if (!is_plausible_ptr(club_db) || !is_plausible_ptr(club_db->arr) ||
        !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) {
        return;
    }

    StepArray* carr = club_db->arr;
    int32_t c_cnt = carr->count;
    if (c_cnt <= 0 || c_cnt > 500000 || !is_plausible_ptr(carr->data)) return;

    size_t ext_cap = 2048u;
    void** ext_ptrs = reinterpret_cast<void**>(HeapAlloc(GetProcessHeap(), 0, ext_cap * sizeof(void*)));
    if (!ext_ptrs) return;
    size_t ext_cnt = 0;

    uint32_t cnt_native = 0, cnt_marker = 0, cnt_logged_clubs = 0;
    for (int32_t i = 0; i < c_cnt; ++i) {
        void* club = get_array_elem(carr, i);
        if (!is_plausible_ptr(club)) continue;
        bool nf = false, nm = false;
        if (!is_ext_club_obj(club, &nf, &nm)) continue;

        // Do NOT delete CLUB or TEAM from memory/UID tables — preserves History & Career Stats links!
        reinterpret_cast<uint8_t*>(club)[0xEC] |= 0x20u; // native FM 2006 extinct = 1

        if (nf) ++cnt_native;
        if (nm) ++cnt_marker;
        if (cnt_logged_clubs < 8u) {
            char cname[128] = {0};
            read_club_best_name(club, cname, sizeof(cname));
            log_newgame_diag("  ext_club #%u: %s (uid=%d native_flag=%d name_marker=%d)",
                             ++cnt_logged_clubs, cname[0] ? cname : "<unnamed>",
                             static_cast<int>(call_get_uid(club)), nf ? 1 : 0, nm ? 1 : 0);
        }

        if (ext_cnt >= ext_cap) {
            size_t new_cap = ext_cap * 2u;
            void** grown = reinterpret_cast<void**>(HeapReAlloc(GetProcessHeap(), 0, ext_ptrs, new_cap * sizeof(void*)));
            if (!grown) break;
            ext_ptrs = grown;
            ext_cap  = new_cap;
        }
        ext_ptrs[ext_cnt++] = club;
    }

    if (ext_cnt == 0) {
        HeapFree(GetProcessHeap(), 0, ext_ptrs);
        log_newgame_diag("ext_clubs SUMMARY: ext_clubs_archived=0 active_players_released=0");
        return;
    }
    sort_ptr_array(ext_ptrs, ext_cnt);

    // Clear division (+0x54) and reputation (+0x6C) on every TEAM belonging to an EXT club
    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    uint32_t ext_teams_cleared = 0;
    uint32_t ext_teams_in_stock_div = 0;
    uint32_t ext_nat_remembered = 0;
    if (t_cnt > 0 && t_cnt <= 500000 && is_plausible_ptr(tarr->data)) {
        for (int32_t i = 0; i < t_cnt; ++i) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tb)) continue;
            if (tb[0x40] != 0) continue; // club teams only
            void* club = *reinterpret_cast<void**>(tb + 0x38);
            if (!is_plausible_ptr(club) || !club_ptr_in_sorted(ext_ptrs, ext_cnt, club)) continue;

            void* cur_div = *reinterpret_cast<void**>(tb + 0x54);
            // v17: an EXT club often has no nation of its own; its league ([div+0x58]) is its real country.
            // Keep it before the division is cleared, so TEAM::get_nation can still answer if the team
            // ever shows up in a fixture (2026-12-18 crash @ 0x00637E8E, v16 log: 6252 such teams).
            if (is_plausible_ptr(cur_div) && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xDC) == nullptr) {
                void* dn = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(cur_div) + 0x58);
                if (is_plausible_ptr(dn) && team_vtable_or_zero(dn) != 0 &&
                    lookup_cleared_club_nation_linear(club) == nullptr) {
                    remember_cleared_club_nation(club, dn);
                    ++ext_nat_remembered;
                }
            }
            bool protect_stock = false;
            if (is_plausible_ptr(cur_div)) {
                uint32_t duid = static_cast<uint32_t>(call_get_uid(cur_div));
                if (is_stock_world_div_uid(duid)) {
                    protect_stock = true;
                    ++ext_teams_in_stock_div;
                    if (ext_teams_in_stock_div <= 8u) {
                        char cname[128] = {0};
                        read_club_best_name(club, cname, sizeof(cname));
                        log_newgame_diag("  ext_club WARNING: %s (uid=%d) sits in stock div_uid=%u; preserving div ptr",
                                         cname[0] ? cname : "<EXT>", static_cast<int>(call_get_uid(club)), duid);
                    }
                }
            }
            if (!protect_stock) {
                *reinterpret_cast<void**>(tb + 0x54) = nullptr; // division = nullptr
            }
            *reinterpret_cast<int16_t*>(tb + 0x6C) = 0;         // reputation = 0
            ++ext_teams_cleared;
        }
    }

    finish_cleared_club_nations();
    log_newgame_diag("ext_clubs: real nation kept for %u EXT clubs without own nation (from their league)", ext_nat_remembered);

    // Release active (non-retired) players whose club_team or loan_team belongs to an EXT club
    uint32_t players_released = 0;
    uint32_t staff_released   = 0;
    uint32_t unknown_class_seen = 0;
    uint32_t loans_cleared    = 0;
    uint32_t sample_logged    = 0;

    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) &&
        is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
            void* person = get_array_elem(parr, rid);
            if (!is_plausible_ptr(person)) continue;
            void** vt = *reinterpret_cast<void***>(person);
            if (!is_plausible_ptr(vt)) continue;

            // v16: people DB holds the PERSON sub-object; its vtable tells the class. ACTUAL_PLAYER,
            // ACTUAL_NON_PLAYER (coaches, scouts, physios, directors...) and ACTUAL_PLAYER_AND_NON_PLAYER share
            // the ACTUAL_PERSON contract / team code at vt+0xEC/0x154/0x158/0x164/0x16C/0x2AC/0x2B0, so staff are
            // released the same way as players. Not touched: HUMAN_NON_PLAYER (the user's own manager),
            // RETIRED_PERSON, YOUTH_PLAYER, VIRTUAL_*, OFFICIAL (their slots are stubs or other code).
            const uintptr_t pvt = reinterpret_cast<uintptr_t>(vt);
            const bool known     = (pvt == VA_PVT_ACTUAL_PLAYER || pvt == VA_PVT_ACTUAL_NON_PLAYER ||
                                    pvt == VA_PVT_ACTUAL_PLAYER_AND_NP || pvt == VA_PVT_HUMAN_NON_PLAYER);
            // any other class keeps the pre-v16 rule (released only if it has both player blocks)
            const bool is_player = (pvt == VA_PVT_ACTUAL_PLAYER) || (!known);
            const bool is_staff  = (pvt == VA_PVT_ACTUAL_NON_PLAYER);
            const bool is_both   = (pvt == VA_PVT_ACTUAL_PLAYER_AND_NP);
            if (pvt == VA_PVT_HUMAN_NON_PLAYER) continue;
            if (!known) ++unknown_class_seen;
            void* pl_sub  = nullptr;
            void* pl_base = nullptr;
            if (is_player || is_both) {
                pl_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x26C / 4])(person);
                pl_base = reinterpret_cast<PersonGetPtrFn>(vt[0x278 / 4])(person);
                if (is_player && (!pl_sub || !pl_base)) continue;   // same rule as before for plain players
            }

            void* cl_team   = reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person);
            void* loan_team = reinterpret_cast<PersonGetPtrFn>(vt[0x164 / 4])(person);
            void* club_ct   = reinterpret_cast<PersonGetPtrFn>(vt[0x158 / 4])(person);
            void* loan_ct   = reinterpret_cast<PersonGetPtrFn>(vt[0x154 / 4])(person);

            auto team_is_ext = [&](void* tm) -> void* {
                if (!is_plausible_ptr(tm)) return nullptr;
                uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
                if (tb[0x40] != 0) return nullptr;
                void* c = *reinterpret_cast<void**>(tb + 0x38);
                return (is_plausible_ptr(c) && club_ptr_in_sorted(ext_ptrs, ext_cnt, c)) ? c : nullptr;
            };
            auto ct_is_ext = [&](void* ct) -> void* {
                if (!is_plausible_ptr(ct)) return nullptr;
                void* c = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(ct) + 8);
                return (is_plausible_ptr(c) && club_ptr_in_sorted(ext_ptrs, ext_cnt, c)) ? c : nullptr;
            };

            void* ext_main = team_is_ext(cl_team);
            if (!ext_main) ext_main = ct_is_ext(club_ct);
            void* ext_loan = team_is_ext(loan_team);
            if (!ext_loan) ext_loan = ct_is_ext(loan_ct);

            if (!ext_main && !ext_loan) continue;

            auto remove_ct = reinterpret_cast<PersonSetPtrFn>(vt[0x16C / 4]);

            // Remove loan contract if loan is to/from an EXT club
            if (ext_loan || (ext_main && is_plausible_ptr(loan_ct))) {
                for (int guard = 0; guard < 4; ++guard) {
                    void* lc = reinterpret_cast<PersonGetPtrFn>(vt[0x154 / 4])(person);
                    if (!is_plausible_ptr(lc)) break;
                    if (!ext_main && !ct_is_ext(lc)) break;
                    remove_ct(person, lc);
                    ++loans_cleared;
                }
            }

            if (ext_main) {
                // Remove club contract(s) with the EXT club
                for (int guard = 0; guard < 4; ++guard) {
                    void* cc = reinterpret_cast<PersonGetPtrFn>(vt[0x158 / 4])(person);
                    if (!is_plausible_ptr(cc)) break;
                    if (!ct_is_ext(cc)) break;
                    remove_ct(person, cc);
                }

                // If TEAM::squad ([team+0x80]) already references this player, remove without freeing person
                if ((is_player || is_both) && is_plausible_ptr(cl_team)) {
                    uint8_t* sq_arr = reinterpret_cast<uint8_t*>(cl_team) + 0x80;
                    int16_t sq_cnt  = *reinterpret_cast<int16_t*>(sq_arr + 8);
                    void** sq_vt    = *reinterpret_cast<void***>(sq_arr);
                    if (sq_cnt > 0 && sq_cnt <= 2000 && is_plausible_ptr(sq_vt)) {
                        auto sq_get = reinterpret_cast<DbArrGetAtFn>(sq_vt[0x28 / 4]);
                        auto sq_rem = reinterpret_cast<StepArrRemoveAtFn>(sq_vt[0x0C / 4]);
                        for (int32_t s = sq_cnt - 1; s >= 0; --s) {
                            void* el = sq_get(sq_arr, s);
                            if (el == person || el == pl_sub || el == pl_base) {
                                sq_rem(sq_arr, s, 1u, 0u);
                            }
                        }
                    }
                }

                // Detach player into Free Agent pool (verified slots: vt+0x2AC set_club_team, vt+0x2B0 set_club_job)
                reinterpret_cast<PersonSetPtrFn>(vt[0x2AC / 4])(person, nullptr);
                reinterpret_cast<PersonSetU8Fn>(vt[0x2B0 / 4])(person, 0u);
                if (is_staff) ++staff_released; else ++players_released;

                if (sample_logged < 12u) {
                    void* fn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x074 / 4])(person, 0u);
                    void* sn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x078 / 4])(person, 0u);
                    void* cn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x07C / 4])(person, 0u);
                    char pname[128] = {0}, cname[128] = {0};
                    format_person_display_name(fn_rec, sn_rec, cn_rec, pname, sizeof(pname));
                    read_club_best_name(ext_main, cname, sizeof(cname));
                    log_newgame_diag("  ext_release_%s #%u: %s (uid=%d) freed from %s (club_uid=%d)",
                                     is_staff ? "staff" : (is_both ? "player_staff" : "player"),
                                     ++sample_logged, pname, static_cast<int>(call_get_uid(person)),
                                     cname[0] ? cname : "<EXT>", static_cast<int>(call_get_uid(ext_main)));
                }
            }
        }
    }

    // v16 verification: after the release nobody may still point at an EXT club's team or contract,
    // and no EXT team may keep people in its squad list. Read-only; leftovers are logged by name.
    uint32_t left_people = 0, left_human = 0, left_logged = 0, left_squad = 0;
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
            void* person = get_array_elem(parr, rid);
            if (!is_plausible_ptr(person)) continue;
            void** vt = *reinterpret_cast<void***>(person);
            const uintptr_t pvt = reinterpret_cast<uintptr_t>(vt);
            const bool human = (pvt == VA_PVT_HUMAN_NON_PLAYER);
            if (!human && pvt != VA_PVT_ACTUAL_PLAYER && pvt != VA_PVT_ACTUAL_NON_PLAYER && pvt != VA_PVT_ACTUAL_PLAYER_AND_NP) continue;
            void* refs[4] = {
                reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person),
                reinterpret_cast<PersonGetPtrFn>(vt[0x164 / 4])(person),
                reinterpret_cast<PersonGetPtrFn>(vt[0x158 / 4])(person),
                reinterpret_cast<PersonGetPtrFn>(vt[0x154 / 4])(person) };
            void* hit = nullptr;
            for (int k = 0; k < 4 && !hit; ++k) {
                if (!is_plausible_ptr(refs[k])) continue;
                uint8_t* o = reinterpret_cast<uint8_t*>(refs[k]);
                void* c = (k < 2) ? (o[0x40] == 0 ? *reinterpret_cast<void**>(o + 0x38) : nullptr)
                                  : *reinterpret_cast<void**>(o + 8);
                if (is_plausible_ptr(c) && club_ptr_in_sorted(ext_ptrs, ext_cnt, c)) hit = c;
            }
            if (!hit) continue;
            if (human) ++left_human; else ++left_people;
            if (left_logged < 10u) {
                ++left_logged;
                void* fn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x074 / 4])(person, 0u);
                void* sn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x078 / 4])(person, 0u);
                void* cn_rec = reinterpret_cast<PersonGetNameRecFn>(vt[0x07C / 4])(person, 0u);
                char pname[128] = {0}, cname[128] = {0};
                format_person_display_name(fn_rec, sn_rec, cn_rec, pname, sizeof(pname));
                read_club_best_name(hit, cname, sizeof(cname));
                log_newgame_diag("  ext_verify LEFTOVER%s: %s (uid=%d) still linked to %s (club_uid=%d)",
                                 human ? " (human manager, not changed)" : "", pname,
                                 static_cast<int>(call_get_uid(person)), cname[0] ? cname : "<EXT>",
                                 static_cast<int>(call_get_uid(hit)));
            }
        }
    }
    if (t_cnt > 0 && t_cnt <= 500000 && is_plausible_ptr(tarr->data)) {
        for (int32_t i = 0; i < t_cnt; ++i) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tb) || tb[0x40] != 0) continue;
            void* club = *reinterpret_cast<void**>(tb + 0x38);
            if (!is_plausible_ptr(club) || !club_ptr_in_sorted(ext_ptrs, ext_cnt, club)) continue;
            int16_t sq_cnt = *reinterpret_cast<int16_t*>(tb + 0x80 + 8);
            if (sq_cnt > 0 && sq_cnt <= 2000) left_squad += static_cast<uint32_t>(sq_cnt);
        }
    }
    log_newgame_diag("ext_verify: people_still_linked_to_ext=%u human_managers_linked=%u squad_entries_left_in_ext_teams=%u "
                     "(people of other classes checked by the old player rule: %u)",
                     left_people, left_human, left_squad, unknown_class_seen);

    HeapFree(GetProcessHeap(), 0, ext_ptrs);
    DWORD dt_ms = GetTickCount() - t0;
    log_newgame_diag(
        "ext_clubs SUMMARY (%lums): ext_clubs_archived=%u (native_flag=%u name_marker=%u) "
        "ext_teams_cleared=%u active_players_released=%u staff_released=%u loans_from_ext_cleared=%u",
        static_cast<unsigned long>(dt_ms), static_cast<unsigned>(ext_cnt),
        cnt_native, cnt_marker, ext_teams_cleared, players_released, staff_released, loans_cleared);
}

// Part 3 Runtime: Titlebar/board colors mini-patch for Gibraltar, Kosovo, Montenegro & Serbia
static void __cdecl apply_balkan_gibraltar_board_colors_inner(void* /*raw_db*/) {
    DbTable* nat_db  = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(nat_db->arr) ||
        !is_plausible_ptr(nat_db->arr->data)) {
        return;
    }

    auto find_col = reinterpret_cast<TcFindColourFn>(VA_TC_FIND_COLOUR);
    void* nat_ptrs[4] = { nullptr, nullptr, nullptr, nullptr };
    bool  nat_ok[4]   = { false, false, false, false };

    StepArray* narr = nat_db->arr;
    int32_t n_cnt = narr->count;
    for (int32_t i = 0; i < n_cnt && n_cnt <= 2000; ++i) {
        void* nat = get_array_elem(narr, i);
        if (!is_plausible_ptr(nat)) continue;
        uint32_t uid = static_cast<uint32_t>(call_get_uid(nat));
        for (size_t k = 0; k < 4u; ++k) {
            if (uid == kBalkanGibraltarBoardColors[k].nat_uid) {
                nat_ptrs[k] = nat;
                // Update primary COLOUR_TRIPLE (idx=0): [+0]=fg, [+4]=bg, [+8]=outline
                uint32_t* ct = reinterpret_cast<uint32_t*>(find_col(nat, 0u, 0u));
                if (is_plausible_ptr(ct)) {
                    ct[0] = kBalkanGibraltarBoardColors[k].fg;
                    ct[1] = kBalkanGibraltarBoardColors[k].bg;
                    ct[2] = kBalkanGibraltarBoardColors[k].fg;
                    nat_ok[k] = true;
                }
                break;
            }
        }
    }

    // NOTE (v0.7.3 hotfix): NEVER write ARGB colors to TEAM_NAT+0x4C / TEAM_NAT+0x50!
    // Binary-verified TEAM_NAT layout: +0x48..+0x4F is a double (1.0 -> high word 0x3FF00000 at +0x4C)
    // and +0x50..+0x53 are runtime TEAM_NAT flags (with +0x52 bit 0 checked at 0x00B21C18 & 0x00B1AAFA
    // to skip AI squad selection & pre-match call-ups!). Writing 0xFFRRGGBB to +0x50 placed the red byte
    // (SRB 0xAF, MNE 0xA5, KOS 0x19 -> odd -> bit 0 = 1!) onto +0x52, permanently leaving Serbia,
    // Montenegro, and Kosovo with 0-player senior squads. Primary nation colors are already cleanly
    // updated above via NATION COLOUR_TRIPLE (find_col) and below on national COMP objects.
    (void)team_db;

    // Update all national COMP objects (leagues & cups where [comp + 0x58] == nat)
    uint32_t comp_cnt[4]      = { 0, 0, 0, 0 };
    uint32_t sample_comps[4][4] = {};
    if (is_plausible_ptr(comp_db) && is_plausible_ptr(comp_db->arr) && is_plausible_ptr(comp_db->arr->data)) {
        StepArray* carr = comp_db->arr;
        int32_t c_cnt = carr->count;
        for (int32_t i = 0; i < c_cnt && c_cnt <= 500000; ++i) {
            uint8_t* cb = reinterpret_cast<uint8_t*>(get_array_elem(carr, i));
            if (!is_plausible_ptr(cb)) continue;
            void* cnat = *reinterpret_cast<void**>(cb + 0x58);
            if (!is_plausible_ptr(cnat)) continue;
            for (size_t k = 0; k < 4u; ++k) {
                if (nat_ptrs[k] && cnat == nat_ptrs[k]) {
                    *reinterpret_cast<uint32_t*>(cb + 0x60) = kBalkanGibraltarBoardColors[k].fg;
                    *reinterpret_cast<uint32_t*>(cb + 0x64) = kBalkanGibraltarBoardColors[k].bg;
                    *reinterpret_cast<uint32_t*>(cb + 0x68) = kBalkanGibraltarBoardColors[k].fg;
                    if (comp_cnt[k] < 4u) {
                        sample_comps[k][comp_cnt[k]] = static_cast<uint32_t>(call_get_uid(cb));
                    }
                    if (comp_cnt[k] < 30u) {
                        // v16: names as the game shows them (after .lnc renames) - to check the real names
                        char ln[96] = {0}, sn[64] = {0};
                        extract_fm_str_utf8(cb + 0x34u, ln, sizeof(ln));
                        extract_fm_str_utf8(cb + 0x24u, sn, sizeof(sn));
                        log_newgame_diag("  comp_names %s: uid=%u long=\"%s\" short=\"%s\"",
                                         kBalkanGibraltarBoardColors[k].name,
                                         static_cast<unsigned>(call_get_uid(cb)), ln, sn);
                    }
                    ++comp_cnt[k];
                    break;
                }
            }
        }
    }

    for (size_t k = 0; k < 4u; ++k) {
        const BalkanBoardColorSpec& s = kBalkanGibraltarBoardColors[k];
        log_newgame_diag(
            "board_colors APPLIED: %s (nat_uid=%u) bg=0x%08X fg=0x%08X nat_ok=%d comps_updated=%u sample_comps=[%u,%u,%u]",
            s.name, s.nat_uid, s.bg, s.fg, nat_ok[k] ? 1 : 0, comp_cnt[k],
            sample_comps[k][0], sample_comps[k][1], sample_comps[k][2]);
    }
}

// Helper: Collect eligible inactive clubs for non-stock nation `e` using ALL 5 IRONCLAD FILTERS.
struct InactiveClubCandidate {
    void*    team;
    void*    club;
    uint32_t club_uid;
    int16_t  rep;
    char     name[96];
};

static int collect_eligible_inactive_clubs(
    const WorldLeagueEntry* e, void* lowest_div_comp,
    InactiveClubCandidate* out_cands, int max_cands) {
    if (!e || e->is_stock != 0 || !out_cands || max_cands <= 0) return 0;

    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) ||
        !is_plausible_ptr(team_db->arr->data)) {
        return 0;
    }

    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    if (t_cnt <= 0 || t_cnt > 500000) return 0;

    // Pass 1: Collect names of active clubs in D1/D2 of this nation (for Filter 4 parent/reserve check)
    static constexpr int MAX_ACT_NAMES = 64;
    char active_names[MAX_ACT_NAMES][96];
    int  active_name_cnt = 0;
    for (int32_t i = 0; i < t_cnt && active_name_cnt < MAX_ACT_NAMES; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb) || tb[0x40] != 0 || *reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;
        void* club = *reinterpret_cast<void**>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* nat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xDC);
        if (!is_plausible_ptr(nat) || static_cast<uint32_t>(call_get_uid(nat)) != e->nat_uid) continue;

        void* div = *reinterpret_cast<void**>(tb + 0x54);
        if (!is_plausible_ptr(div)) continue;
        uint32_t duid = static_cast<uint32_t>(call_get_uid(div));
        if (div == lowest_div_comp || duid == e->d1_uid || (e->d2_uid != 0u && duid == e->d2_uid) || (e->d3_uid != 0u && duid == e->d3_uid)) {
            read_club_best_name(club, active_names[active_name_cnt], sizeof(active_names[0]));
            if (active_names[active_name_cnt][0]) ++active_name_cnt;
        }
    }

    // Pass 2: Collect eligible inactive first-team clubs strictly passing ALL 5 IRONCLAD FILTERS
    auto club_is_special = reinterpret_cast<ClubIsSpecialFn>(VA_CLUB_IS_SPECIAL);
    int out_cnt = 0;

    for (int32_t i = 0; i < t_cnt && out_cnt < max_cands; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb)) continue;

        // Filter 5 (live first-team club TEAM): club team (0x40==0) & first team (0x3C==0)
        if (tb[0x40] != 0) continue;
        if (*reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;

        void* club = *reinterpret_cast<void**>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        int32_t cuid_signed = call_get_uid(club);
        if (cuid_signed <= 0) continue;
        uint32_t cuid = static_cast<uint32_t>(cuid_signed);
        if (club_is_special(club)) continue; // skip All-Star / Trialist special clubs

        // Filter 1 (STRICT nation match): club->nation_uid == e->nat_uid (never null or foreign)
        void* nat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xDC);
        if (!is_plausible_ptr(nat)) continue;
        if (static_cast<uint32_t>(call_get_uid(nat)) != e->nat_uid) continue;

        // Filter 2 (NOT extinct / NOT EXT)
        if (is_ext_club_obj(club)) continue;

        // Filter 3 (NOT playing in active D1/D2 of this nation, any active league, or foreign pyramid)
        void* div = *reinterpret_cast<void**>(tb + 0x54);
        if (is_plausible_ptr(div)) {
            if (div == lowest_div_comp) continue;
            uint32_t duid = static_cast<uint32_t>(call_get_uid(div));
            if (duid == e->d1_uid || (e->d2_uid != 0u && duid == e->d2_uid) || (e->d3_uid != 0u && duid == e->d3_uid)) continue;
            if (is_active_world_div_uid(duid)) continue;
            // Also protect cross-border clubs playing inside a foreign nation's pyramid (e.g. Vaduz/Andorra/San Marino)
            void* dnat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(div) + 0x58);
            if (is_plausible_ptr(dnat)) {
                uint32_t dnat_uid = static_cast<uint32_t>(call_get_uid(dnat));
                if (dnat_uid != 0u && dnat_uid != e->nat_uid) continue;
            }
        }

        // Deduplicate by club pointer (at most 1 entry per club)
        bool dup = false;
        for (int k = 0; k < out_cnt; ++k) {
            if (out_cands[k].club == club) { dup = true; break; }
        }
        if (dup) continue;

        // Filter 4 (NOT a reserve / B / II / U21 / U19 / farm team of an active club)
        char cname[96] = {0};
        read_club_best_name(club, cname, sizeof(cname));
        char rbase[96] = {0};
        int rkind = parse_reserve_club_name_utf8(cname, rbase, sizeof(rbase));
        if (rkind == 2) continue; // unambiguous youth/reserve club
        if (rkind == 1) {
            bool has_active_parent = false;
            for (int k = 0; k < active_name_cnt; ++k) {
                if (club_base_matches_name(rbase, active_names[k])) {
                    has_active_parent = true;
                    break;
                }
            }
            if (has_active_parent) continue;
        }

        InactiveClubCandidate& dst = out_cands[out_cnt++];
        dst.team     = tb;
        dst.club     = club;
        dst.club_uid = cuid;
        dst.rep      = *reinterpret_cast<int16_t*>(tb + 0x6C);
        snprintf(dst.name, sizeof(dst.name), "%s", cname[0] ? cname : "<club>");
    }
    return out_cnt;
}

// Part 2 Startup Diagnostic: Log swap_count (0/1/2/3) distribution across all 154 non-stock nations
static void __cdecl log_nonstock_swap_distribution_inner(void* /*raw_db*/) {
    DWORD t0 = GetTickCount();
    uint32_t dist[4] = { 0, 0, 0, 0 };
    uint32_t total_nonstock = 0;
    uint32_t two_div_cnt    = 0;

    InactiveClubCandidate* buf = reinterpret_cast<InactiveClubCandidate*>(
        HeapAlloc(GetProcessHeap(), 0, 256u * sizeof(InactiveClubCandidate)));
    if (!buf) return;

    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        const WorldLeagueEntry& e = g_world_leagues[i];
        if (e.is_stock != 0 || e.d1_uid == 0u) continue;
        ++total_nonstock;
        bool has_d2 = (e.d2_uid != 0u && e.d2_cnt >= 6u);
        if (has_d2) ++two_div_cnt;
        int low_teams = has_d2 ? static_cast<int>(e.d2_cnt) : static_cast<int>(e.d1_cnt);
        int inact_cnt = collect_eligible_inactive_clubs(&e, nullptr, buf, 256);
        int sc = calc_lowest_div_swap_count(low_teams, inact_cnt);
        if (sc >= 0 && sc <= 3) ++dist[sc];

        if (e.nat_uid == 68002129u || e.nat_uid == 68002128u || e.nat_uid == 68002127u ||
            e.nat_uid == 119u || e.nat_uid == 38u || e.nat_uid == 16u) {
            uint8_t parity = has_d2 ? calc_d1_d2_parity_releg(e.d1_cnt, e.d2_cnt) : 0u;
            log_newgame_diag(
                "  balanced_releg KEY nat_uid=%u: d1=%u d2=%u d1_d2_parity=%u lowest_teams=%d inactive_pool=%d -> swap_count=%d",
                e.nat_uid, static_cast<unsigned>(e.d1_cnt), static_cast<unsigned>(e.d2_cnt),
                static_cast<unsigned>(parity), low_teams, inact_cnt, sc);
        }
    }

    HeapFree(GetProcessHeap(), 0, buf);
    DWORD dt_ms = GetTickCount() - t0;
    log_newgame_diag(
        "balanced_releg DISTRIBUTION (%lums): non_stock_nations=%u (two_div=%u one_div=%u) | "
        "swap_0=%u swap_1=%u swap_2=%u swap_3=%u (stock nations untouched)",
        static_cast<unsigned long>(dt_ms), total_nonstock, two_div_cnt, total_nonstock - two_div_cnt,
        dist[0], dist[1], dist[2], dist[3]);
}

// Part 2 Summer Rollover: Balanced two-way swap between lowest active division and same-nation inactive pool
struct LowestDivSwapArg {
    void*                   comp;
    const WorldLeagueEntry* e;
    uint32_t                wl_idx;
    uint16_t                year;
};

struct LowestDivIncumbent {
    uint8_t* team;
    void*    club;
    uint32_t club_uid;
    int8_t   last_pos;
    int16_t  rep;
    char     name[96];
};

static void record_season_rotation_swap(
    uint32_t target_nat_uid, const char* nat_name, uint32_t comp_uid, uint16_t year,
    uint32_t out_uid, uint32_t out_nat_uid, int8_t out_pos, int16_t out_rep, const char* out_name,
    uint32_t in_uid,  uint32_t in_nat_uid,  int16_t in_rep_before, int16_t in_rep_after, const char* in_name);

static void __cdecl swap_lowest_div_with_inactive_inner(void* raw_arg) {
    LowestDivSwapArg* a = reinterpret_cast<LowestDivSwapArg*>(raw_arg);
    if (!a || !is_plausible_ptr(a->comp) || !a->e || a->e->is_stock != 0) return;
    const WorldLeagueEntry* e = a->e;

    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) ||
        !is_plausible_ptr(team_db->arr->data)) {
        return;
    }

    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    if (t_cnt <= 0 || t_cnt > 500000) return;

    LowestDivIncumbent inc_strict[64];
    LowestDivIncumbent inc_fallback[64];
    int n_strict   = 0;
    int n_fallback = 0;
    int total_in_lowest = 0;
    void* nat_ptr = nullptr;

    for (int32_t i = 0; i < t_cnt; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb) || tb[0x40] != 0 || *reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;
        if (*reinterpret_cast<void**>(tb + 0x54) != a->comp) continue;

        void* club = *reinterpret_cast<void**>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* nat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xDC);
        if (!is_plausible_ptr(nat) || static_cast<uint32_t>(call_get_uid(nat)) != e->nat_uid) continue;

        if (!nat_ptr) nat_ptr = nat;
        ++total_in_lowest;

        void*   ldiv = *reinterpret_cast<void**>(tb + 0x5C);
        int8_t  lpos = *reinterpret_cast<int8_t*>(tb + 0x60);
        int16_t rep  = *reinterpret_cast<int16_t*>(tb + 0x6C);

        // Exclude clubs freshly relegated from D1 this summer (never double-relegate them!)
        bool came_from_d1 = false;
        if (is_plausible_ptr(ldiv) && e->d2_uid != 0u && e->d2_cnt >= 6u &&
            static_cast<uint32_t>(call_get_uid(ldiv)) == e->d1_uid) {
            came_from_d1 = true;
        }
        if (came_from_d1) continue;

        LowestDivIncumbent item;
        item.team     = tb;
        item.club     = club;
        item.club_uid = static_cast<uint32_t>(call_get_uid(club));
        item.last_pos = lpos;
        item.rep      = rep;
        read_club_best_name(club, item.name, sizeof(item.name));
        if (!item.name[0]) snprintf(item.name, sizeof(item.name), "<club_%u>", item.club_uid);

        if (ldiv == a->comp && lpos > 0) {
            if (n_strict < 64) inc_strict[n_strict++] = item;
        } else {
            if (n_fallback < 64) inc_fallback[n_fallback++] = item;
        }
    }

    LowestDivIncumbent* inc = (n_strict > 0) ? inc_strict : inc_fallback;
    int n_inc = (n_strict > 0) ? n_strict : n_fallback;
    if (total_in_lowest <= 1 || n_inc <= 0) return;

    // Sort incumbents: bottom of table first (last_pos DESC; tie-break rep ASC, club_uid DESC)
    for (int i = 1; i < n_inc; ++i) {
        LowestDivIncumbent key = inc[i];
        int j = i - 1;
        while (j >= 0) {
            bool better = false;
            if (key.last_pos != inc[j].last_pos)      better = (key.last_pos > inc[j].last_pos);
            else if (key.rep != inc[j].rep)           better = (key.rep < inc[j].rep);
            else                                      better = (key.club_uid > inc[j].club_uid);
            if (!better) break;
            inc[j + 1] = inc[j];
            --j;
        }
        inc[j + 1] = key;
    }

    // Collect eligible inactive clubs strictly from the SAME nation (all 5 ironclad filters)
    InactiveClubCandidate* cands = reinterpret_cast<InactiveClubCandidate*>(
        HeapAlloc(GetProcessHeap(), 0, 256u * sizeof(InactiveClubCandidate)));
    if (!cands) return;
    int n_cand = collect_eligible_inactive_clubs(e, a->comp, cands, 256);

    int swap_count = calc_lowest_div_swap_count(total_in_lowest, n_cand);
    if (swap_count > n_inc)  swap_count = n_inc;
    if (swap_count > n_cand) swap_count = n_cand;
    if (swap_count <= 0) {
        HeapFree(GetProcessHeap(), 0, cands);
        return;
    }

    uint32_t cand_uids[256];
    int16_t  cand_reps[256];
    for (int i = 0; i < n_cand; ++i) {
        cand_uids[i] = cands[i].club_uid;
        cand_reps[i] = cands[i].rep;
    }

    int picked_idx[16] = {};
    int picked = weighted_lottery_pick_without_replacement(
        e->nat_uid, a->year, n_cand, cand_uids, cand_reps, swap_count, picked_idx);
    if (picked > n_inc) picked = n_inc;

    char nat_name[96] = {0};
    read_nation_best_name(nat_ptr, nat_name, sizeof(nat_name));
    if (!nat_name[0]) snprintf(nat_name, sizeof(nat_name), "nat_%u", e->nat_uid);

    // Atomic two-way swap: strictly out == in == picked
    for (int k = 0; k < picked; ++k) {
        LowestDivIncumbent&    out_c = inc[k];
        InactiveClubCandidate& in_c  = cands[picked_idx[k]];

        // Relegate out_c to inactive pool of e->nat_uid
        *reinterpret_cast<void**>(out_c.team + 0x54) = nullptr;

        // Promote in_c into lowest_div + apply soft reputation boost if rep < 600
        int16_t old_rep_in = in_c.rep;
        int16_t new_rep_in = boost_promoted_reputation(old_rep_in);
        uint8_t* in_tb = reinterpret_cast<uint8_t*>(in_c.team);
        *reinterpret_cast<void**>(in_tb + 0x54)   = a->comp;
        *reinterpret_cast<void**>(in_tb + 0x5C)   = nullptr;
        *reinterpret_cast<int8_t*>(in_tb + 0x60)  = 0;
        *reinterpret_cast<int16_t*>(in_tb + 0x6C) = new_rep_in;

        uint32_t out_club_nat_uid = 0u;
        {
            void* on = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(out_c.club) + 0xDC);
            if (is_plausible_ptr(on)) out_club_nat_uid = static_cast<uint32_t>(call_get_uid(on));
        }
        uint32_t in_club_nat_uid = 0u;
        {
            void* in_n = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(in_c.club) + 0xDC);
            if (is_plausible_ptr(in_n)) in_club_nat_uid = static_cast<uint32_t>(call_get_uid(in_n));
        }
        record_season_rotation_swap(
            e->nat_uid, nat_name, static_cast<uint32_t>(call_get_uid(a->comp)), a->year,
            out_c.club_uid, out_club_nat_uid, out_c.last_pos, out_c.rep, out_c.name,
            in_c.club_uid, in_club_nat_uid, old_rep_in, new_rep_in, in_c.name);

        log_newgame_diag(
            "lowest_div_swap [%u / %s] year=%u (%d/%d, div_teams=%d, pool=%d): "
            "out: %s (uid=%u pos=%d rep=%d) <-> in: %s (uid=%u rep=%d->%d)",
            e->nat_uid, nat_name, static_cast<unsigned>(a->year),
            k + 1, picked, total_in_lowest, n_cand,
            out_c.name, out_c.club_uid, static_cast<int>(out_c.last_pos), static_cast<int>(out_c.rep),
            in_c.name, in_c.club_uid, static_cast<int>(old_rep_in), static_cast<int>(new_rep_in));
    }

    HeapFree(GetProcessHeap(), 0, cands);
}

static void maybe_swap_lowest_div_with_inactive(void* comp, const WorldLeagueEntry* e) {
    if (g_no_balanced_releg || !is_plausible_ptr(comp) || !e || e->is_stock != 0) return;

    // Check that comp is strictly the LOWEST active division of this non-stock nation
    uint32_t comp_uid = static_cast<uint32_t>(call_get_uid(comp));
    bool has_d2 = (e->d2_uid != 0u && e->d2_cnt >= 6u);
    bool has_d3 = (has_d2 && e->d3_uid != 0u && e->d3_cnt >= 6u);
    uint32_t lowest_uid = has_d3 ? e->d3_uid : (has_d2 ? e->d2_uid : e->d1_uid);
    if (comp_uid == 0u || comp_uid != lowest_uid) return;

    // Trigger ONLY on summer rollovers starting year >= 2025 (never alter Season 1 2024/25)
    uint16_t cur_year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    if (cur_year < era_season2_year() || cur_year > 2500u) return;

    uint32_t wl_idx = static_cast<uint32_t>(e - g_world_leagues);
    if (wl_idx >= WORLD_LEAGUE_COUNT) return;
    if (g_lowest_swap_done_year[wl_idx] == cur_year) return;
    g_lowest_swap_done_year[wl_idx] = cur_year;

    LowestDivSwapArg arg{ comp, e, wl_idx, cur_year };
    if (!run_guarded_call(&swap_lowest_div_with_inactive_inner, &arg)) {
        log_newgame_diag("lowest_div_swap: VEH caught fault for nat_uid=%u comp_uid=%u year=%u",
                         e->nat_uid, comp_uid, static_cast<unsigned>(cur_year));
    }
}

static void read_comp_best_name(const void* comp_db_rec, char* out, size_t cap);

static bool is_stock_nation_uid(uint32_t nat_uid) {
    for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
        if (g_world_leagues[i].nat_uid == nat_uid) {
            return g_world_leagues[i].is_stock != 0;
        }
    }
    return false;
}

static bool is_rgs_registered_div_uid(uint32_t div_uid) {
    for (uint32_t i = 0; i < g_rgs_playable_call_cnt; ++i) {
        if (g_rgs_playable_calls[i].div_uid == div_uid) return true;
    }
    return false;
}

// Pure testable helpers for:
//   (1) Restoring FM 2006's native DB invariant: clubs with 0 teams MUST have nation == nullptr
//       (matches db_orig_2006: 516/516 0-team clubs had nation==NULL; prevents NULL TEAM* crashes
//        in EUR_SEEDING::reseed_european_cups @ 0x00B6636C -> 0x00B6E820 -> TEAM::get_nation @ 0x00A18CE0).
//   (2) Exact O(log N) TEAM* -> TEAM_DB index lookup (avoids reading [team+0x10], which is vtable #4 0x010EDF14!).
static bool sanitize_zero_team_club_nation_slot(int8_t teams_count, void** club_nation_slot) {
    if (!club_nation_slot) return false;
    if (teams_count <= 0 && *club_nation_slot != nullptr) {
        *club_nation_slot = nullptr;
        return true;
    }
    return false;
}

struct TeamPtrSlot {
    uintptr_t ptr;
    int32_t   idx;
};

static void sort_team_ptr_slots(TeamPtrSlot* arr, int32_t cnt) {
    for (int32_t gap = cnt >> 1; gap > 0; gap >>= 1) {
        for (int32_t i = gap; i < cnt; ++i) {
            TeamPtrSlot tmp = arr[i];
            int32_t j = i;
            while (j >= gap && arr[j - gap].ptr > tmp.ptr) {
                arr[j] = arr[j - gap];
                j -= gap;
            }
            arr[j] = tmp;
        }
    }
}

static int32_t find_team_ptr_idx(const TeamPtrSlot* arr, int32_t cnt, const void* tm) {
    uintptr_t key = reinterpret_cast<uintptr_t>(tm);
    int32_t lo = 0, hi = cnt;
    while (lo < hi) {
        int32_t mid = lo + ((hi - lo) >> 1);
        uintptr_t mv = arr[mid].ptr;
        if (mv == key) return arr[mid].idx;
        if (mv < key)  lo = mid + 1;
        else           hi = mid;
    }
    return -1;
}

// Runtime DB Sanitizer (Layer 1): Clear club->nation (+0xDC) on any 0-team shell club ([club+0x6C] <= 0)
// without deleting the CLUB record, restoring FM 2006's exact db_orig_2006 invariant while preserving History/UIDs.
// v16: nations the zero-team sanitizer removed from clubs with an empty team list (club -> nation it had).
// The sanitizer keeps the db_orig_2006 invariant for club scans (seeders), but a TEAM object may still point
// at such a club ([team+0x38]) and play matches. 2026-12-18 crash @ 0x00637E8E (match setup, ~10 min into a
// Europe game): TEAM::get_nation 0x00A18CE0 returned NULL for such a team. The real nation is kept here and
// TEAM::get_nation answers with it (the club itself stays without nation, so seeders are unchanged).
struct ClearedClubNat { uintptr_t club; void* nat; };
static ClearedClubNat* g_cleared_nat = nullptr;
static uint32_t g_cleared_nat_cnt = 0;
static uint32_t g_cleared_nat_cap = 0;
static void remember_cleared_club_nation(void* club, void* nat) {
    if (!club || !nat) return;
    for (uint32_t i = 0; i < g_cleared_nat_cnt; ++i) if (g_cleared_nat[i].club == reinterpret_cast<uintptr_t>(club)) { g_cleared_nat[i].nat = nat; return; }
    if (g_cleared_nat_cnt >= g_cleared_nat_cap) {
        uint32_t nc = g_cleared_nat_cap ? g_cleared_nat_cap * 2u : 1024u;
        void* mem = g_cleared_nat ? HeapReAlloc(GetProcessHeap(), 0, g_cleared_nat, nc * sizeof(ClearedClubNat))
                                  : HeapAlloc(GetProcessHeap(), 0, nc * sizeof(ClearedClubNat));
        if (!mem) return;
        g_cleared_nat = reinterpret_cast<ClearedClubNat*>(mem);
        g_cleared_nat_cap = nc;
    }
    g_cleared_nat[g_cleared_nat_cnt].club = reinterpret_cast<uintptr_t>(club);
    g_cleared_nat[g_cleared_nat_cnt].nat  = nat;
    ++g_cleared_nat_cnt;
}
static void* lookup_cleared_club_nation_linear(const void* club) {
    for (uint32_t i = 0; i < g_cleared_nat_cnt; ++i)
        if (g_cleared_nat[i].club == reinterpret_cast<uintptr_t>(club)) return g_cleared_nat[i].nat;
    return nullptr;
}
static void finish_cleared_club_nations() {
    // insertion sort by club pointer (a few hundred entries, runs once per load)
    for (uint32_t i = 1; i < g_cleared_nat_cnt; ++i) {
        ClearedClubNat k = g_cleared_nat[i];
        uint32_t j = i;
        while (j > 0 && g_cleared_nat[j - 1].club > k.club) { g_cleared_nat[j] = g_cleared_nat[j - 1]; --j; }
        g_cleared_nat[j] = k;
    }
}
static void* lookup_cleared_club_nation(const void* club) {
    uintptr_t key = reinterpret_cast<uintptr_t>(club);
    uint32_t lo = 0, hi = g_cleared_nat_cnt;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2u;
        if (g_cleared_nat[mid].club < key) lo = mid + 1u; else hi = mid;
    }
    return (lo < g_cleared_nat_cnt && g_cleared_nat[lo].club == key) ? g_cleared_nat[lo].nat : nullptr;
}
// Pure policy helper: heal [club+0xDC] ONLY for live playing clubs (team_count > 0) whose real nation
// comes from their active/previous division (fb_src == 2). NEVER undo 0-team sanitizer clears (fb_src == 1)!
static inline bool club_should_heal_null_nation_pure(const void* cur_nat, int8_t team_count,
                                                     const void* resolved_nat, int fb_src) {
    return (cur_nat == nullptr && resolved_nat != nullptr && fb_src == 2 && team_count > 0);
}

// Binary NULL-guard trampoline at 0x0089651E (5 bytes: 8B 01 FF 50 10 = mov eax,[ecx]; call [eax+0x10]):
// Guards direct [ebx+0xDC]->get_uid() dereference (e.g. club_uid=1451 when club+0xDC is NULL).
// If ECX == NULL, skips the 4 Nordic nation-UID checks cleanly to 0x00896594.
static bool g_club_nat_89651e_patched = false;
static bool install_club_nation_89651e_guard() {
    if (!g_in_fm2006_host) return false;
    if (g_club_nat_89651e_patched) return true;
    static constexpr uintptr_t VA_SITE = 0x0089651Eu;
    static constexpr uintptr_t VA_CONT = 0x00896523u;
    static constexpr uintptr_t VA_SKIP = 0x00896594u;
    static const uint8_t exp5[5] = { 0x8B, 0x01, 0xFF, 0x50, 0x10 };
    if (!verify_bytes(VA_SITE, exp5, sizeof(exp5))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 32u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t p = 0u;
    // test ecx, ecx
    stub[p++] = 0x85; stub[p++] = 0xC9;
    // jz VA_SKIP (0F 84 rel32)
    stub[p++] = 0x0F; stub[p++] = 0x84;
    int32_t rel_skip = static_cast<int32_t>(VA_SKIP - (reinterpret_cast<uintptr_t>(stub + p) + 4u));
    memcpy(stub + p, &rel_skip, 4u); p += 4u;
    // mov eax, [ecx]; call dword ptr [eax + 0x10]
    stub[p++] = 0x8B; stub[p++] = 0x01;
    stub[p++] = 0xFF; stub[p++] = 0x50; stub[p++] = 0x10;
    // jmp VA_CONT (E9 rel32)
    stub[p++] = 0xE9;
    int32_t rel_cont = static_cast<int32_t>(VA_CONT - (reinterpret_cast<uintptr_t>(stub + p) + 4u));
    memcpy(stub + p, &rel_cont, 4u); p += 4u;
    g_tramp_used += (p + 15u) & ~static_cast<size_t>(15u);

    uint8_t jmp5[5] = { 0xE9, 0, 0, 0, 0 };
    int32_t rel_to_stub = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (VA_SITE + 5u));
    memcpy(jmp5 + 1, &rel_to_stub, 4u);
    DWORD old_p = 0u;
    void* site_ptr = reinterpret_cast<void*>(VA_SITE);
    if (!VirtualProtect(site_ptr, sizeof(jmp5), PAGE_EXECUTE_READWRITE, &old_p)) return false;
    memcpy(site_ptr, jmp5, sizeof(jmp5));
    VirtualProtect(site_ptr, sizeof(jmp5), old_p, &old_p);
    FlushInstructionCache(GetCurrentProcess(), site_ptr, sizeof(jmp5));
    g_club_nat_89651e_patched = true;
    return true;
}

// Nation of a club team whose club has none: 1) the nation the sanitizer removed, 2) the nation of the team's
// active division ([team+0x54]) or previous division ([team+0x58], comp nation at +0x58). Never a guess.
static void* club_team_nation_fallback(const uint8_t* tb, const uint8_t* club, int* src) {
    *src = 0;
    if (club) { void* n = lookup_cleared_club_nation(club); if (n) { *src = 1; return n; } }
    static const size_t kDivOffs[2] = { 0x54u, 0x58u };
    for (int di = 0; di < 2; ++di) {
        const uint8_t* div = *reinterpret_cast<const uint8_t* const*>(tb + kDivOffs[di]);
        if (is_plausible_ptr(div) && team_vtable_or_zero(const_cast<uint8_t*>(div)) != 0) {
            void* n = *reinterpret_cast<void* const*>(div + 0x58);
            if (is_plausible_ptr(n) && team_vtable_or_zero(n) != 0) { *src = 2; return n; }
        }
    }
    return nullptr;
}

// v16/v50: TEAM::get_nation 0x00A18CE0 (cmp byte [ecx+0x40],0 / mov eax,[ecx+0x38] / jne / mov eax,[eax+0xDC] / ret),
// ~1580 callers. v50 splits the cold fallback/logging path into a noinline helper so the hot path compiles to a
// frameless ~6-instruction leaf (zero callee-saved register spills on hundreds of millions of calls).
static uint32_t g_team_nat_fb_cnt = 0;
static uint32_t g_team_nat_null_cnt = 0;
static uint32_t g_team_nat_healed_cnt = 0;
__attribute__((noinline))
static void* __fastcall hook_team_get_nation_slow(uint8_t* tb, uint8_t* club, void* ret_addr) {
    int src = 0;
    void* nat = club_team_nation_fallback(tb, club, &src);
    if (nat) {
        if (club && club_should_heal_null_nation_pure(*reinterpret_cast<void* const*>(club + 0xDC),
                                                      static_cast<int8_t>(club[0x6C]), nat, src)) {
            *reinterpret_cast<void**>(club + 0xDC) = nat;
            ++g_team_nat_healed_cnt;
        }
        if (++g_team_nat_fb_cnt <= 20u) {
            log_newgame_diag("TEAM_NATION_FALLBACK #%u: team=%p club=%p club_uid=%d -> nation_uid=%u (%s) from 0x%08X",
                             static_cast<unsigned>(g_team_nat_fb_cnt), tb, club,
                             club ? static_cast<int>(team_uid_guarded(club)) : -1,
                             static_cast<unsigned>(team_uid_guarded(nat)),
                             src == 1 ? "nation removed by zero-team sanitizer" : "nation of the team's league",
                             static_cast<unsigned>(reinterpret_cast<uintptr_t>(ret_addr)));
        }
        return nat;
    }
    if (++g_team_nat_null_cnt <= 40u) {
        log_newgame_diag("TEAM_NATION_NULL #%u: team=%p club=%p club_uid=%d ext=%d has no nation and no fallback, from 0x%08X",
                         static_cast<unsigned>(g_team_nat_null_cnt), tb, club,
                         club ? static_cast<int>(team_uid_guarded(club)) : -1,
                         (club && (club[0xEC] & 0x20u)) ? 1 : 0,
                         static_cast<unsigned>(reinterpret_cast<uintptr_t>(ret_addr)));
    }
    return nullptr;
}
static void* __fastcall hook_team_get_nation(void* team) {
    // v0.9.8 Pointer Guard: reject NULL / 0xFFFFFF00 / corrupt heap pointers before [team+0x38] deref!
    if (__builtin_expect(!is_plausible_ptr(team), 0)) return nullptr;
    uint8_t* tb = reinterpret_cast<uint8_t*>(team);
    uint8_t* club = *reinterpret_cast<uint8_t**>(tb + 0x38);
    if (tb[0x40] != 0) return is_plausible_ptr(club) ? club : nullptr; // national team: +0x38 is the nation
    if (__builtin_expect(is_plausible_ptr(club), 1)) {
        void* nat = *reinterpret_cast<void**>(club + 0xDC);
        if (__builtin_expect(nat != nullptr, 1)) return nat;
        return hook_team_get_nation_slow(tb, club, __builtin_return_address(0));
    }
    return hook_team_get_nation_slow(tb, nullptr, __builtin_return_address(0));
}

// v16 audit + v0.8.4 active-league CLUB+0xDC heal:
// Stock FM 2006 / classic DBs have ~337-385 clubs playing in real divisions whose [club+0xDC] was left NULL
// (e.g. club_uid=1451 in Poland). Direct [club+0xDC] callers (0x0089651E etc.) bypass TEAM::get_nation and
// crash with 0xC0000005 unless [club+0xDC] is healed for live playing clubs (team_count > 0, fb_src == 2).
static void __cdecl audit_teams_without_nation_inner(void* /*raw_db*/) {
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) || !is_plausible_ptr(team_db->arr->data)) return;
    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    if (t_cnt <= 0 || t_cnt > 500000) return;
    uint32_t no_club = 0, no_nation = 0, logged = 0, covered = 0, healed = 0;
    for (int32_t i = 0; i < t_cnt; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb) || tb[0x40] != 0) continue;
        uint8_t* club = *reinterpret_cast<uint8_t**>(tb + 0x38);
        if (!is_plausible_ptr(club)) { ++no_club; continue; }
        if (*reinterpret_cast<void**>(club + 0xDC) != nullptr) continue;
        ++no_nation;
        int src = 0;
        void* nat = club_team_nation_fallback(tb, club, &src);
        if (nat) {
            ++covered;
            if (club_should_heal_null_nation_pure(nullptr, static_cast<int8_t>(club[0x6C]), nat, src)) {
                *reinterpret_cast<void**>(club + 0xDC) = nat;
                ++healed;
                continue;
            }
        }
        if (logged < 12u) {
            ++logged;
            char nm[96] = {0};
            read_club_best_name(club, nm, sizeof(nm));
            void* div = *reinterpret_cast<void**>(tb + 0x54);
            log_newgame_diag("  team_nation_audit: club %s (uid=%d, teams=%d, ext=%d) has no nation; team division=%u",
                             nm[0] ? nm : "<unnamed>", static_cast<int>(call_get_uid(club)),
                             static_cast<int>(static_cast<int8_t>(club[0x6C])), (club[0xEC] & 0x20u) ? 1 : 0,
                             is_plausible_ptr(div) ? static_cast<unsigned>(call_get_uid(div)) : 0u);
        }
    }
    log_newgame_diag("team_nation_audit: club_teams_without_club=%u club_teams_whose_club_has_no_nation=%u (real nation known for %u, healed_club_dc=%u, runtime_healed=%u)",
                     no_club, no_nation, covered, healed, static_cast<unsigned>(g_team_nat_healed_cnt));
    g_team_nat_null_cnt = 0;   // v17: log the in-game cases too (load-time ones used up the limit in v16)
    g_team_nat_fb_cnt = 0;
}

static void __cdecl sanitize_zero_team_clubs_inner(void* /*raw_db*/) {
    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db) || !is_plausible_ptr(club_db->arr) ||
        !is_plausible_ptr(club_db->arr->data)) {
        return;
    }
    StepArray* carr = club_db->arr;
    int32_t c_cnt = carr->count;
    if (c_cnt <= 0 || c_cnt > 500000) return;

    uint32_t total_zero_teams = 0;
    uint32_t cleared_nation   = 0;
    for (int32_t i = 0; i < c_cnt; ++i) {
        uint8_t* cb = reinterpret_cast<uint8_t*>(get_array_elem(carr, i));
        if (!is_plausible_ptr(cb)) continue;
        int8_t tcnt = static_cast<int8_t>(cb[0x6C]);
        if (tcnt <= 0) {
            ++total_zero_teams;
            void** nat_slot = reinterpret_cast<void**>(cb + 0xDC);
            void* old_nat = *nat_slot;
            if (sanitize_zero_team_club_nation_slot(tcnt, nat_slot)) {
                ++cleared_nation;
                remember_cleared_club_nation(cb, old_nat);   // v16: TEAM::get_nation can still answer for its TEAMs
            }
        }
    }
    finish_cleared_club_nations();
    log_newgame_diag("zero_team_club_sanitize: total_clubs=%d zero_team_clubs=%u nation_cleared=%u remembered=%u (restores db_orig_2006 invariant)",
                     static_cast<int>(c_cnt), total_zero_teams, cleared_nation, static_cast<unsigned>(g_cleared_nat_cnt));
}

// Defense-in-depth binary guards (Layer 2) for FM 2006's 3 unchecked 0-team club derefs in continental seeders:
//   1) 0x00B6636C (EUR_SEEDING::reseed_european_cups): 38 5E 6C 7E 0E -> 7E 47 (jle 0x00B663B8 continue, skips NULL TEAM* -> 0x00A18CE0 crash)
//   2) 0x00B69A47 (EUR_SEEDING::setup_nation_seeding): 80 78 6C 00 7E 10 -> 7E 62 (jle 0x00B69AAF continue, skips [0xB4] NULL crash)
//   3) 0x00C1F4B5 (NON_EUR_SEEDING continent loop):    80 78 6C 00 7E 0F -> 7E 5C (jle 0x00C1F517 continue, skips [0xAC] NULL crash)
// ASI (AFC) stage builder 0x00BC8F60 (2026-12-17 crash @ 0x00BC933F, Oceania-only new game):
// for every picked team it reads team->[+0x54]->get_uid() to compare with 129985 (A-League)
// and crashes when a team has no division ([team+0x54] == NULL).
// Code cave at 0x00BC933C (8B 48 54 8B 01 FF 50 10 -> jmp stub; nop x3): a NULL team or NULL division
// is treated as "not A-League" (same flag value as any other club), then execution continues at 0x00BC9344.
extern "C" {
volatile uint32_t g_asi_null_div_cnt = 0;
void __cdecl asi_null_div_note(void) {
    ++g_asi_null_div_cnt;
    if (g_asi_null_div_cnt <= 20u) {
        log_newgame_diag("ASI_NULL_DIV_GUARD #%u: team without division in AFC stage builder (0x00BC933C) treated as non-A-League",
                         static_cast<unsigned>(g_asi_null_div_cnt));
    }
}
__attribute__((naked)) void asi_null_div_stub(void) {
    __asm__ volatile(
        "testl %eax, %eax\n\t"
        "jz 1f\n\t"
        "movl 0x54(%eax), %ecx\n\t"
        "testl %ecx, %ecx\n\t"
        "jz 1f\n\t"
        "movl (%ecx), %eax\n\t"
        "calll *0x10(%eax)\n\t"
        "pushl $0x00BC9344\n\t"
        "ret\n"
        "1:\n\t"
        "pushal\n\t"
        "calll _asi_null_div_note\n\t"
        "popal\n\t"
        "xorl %eax, %eax\n\t"
        "pushl $0x00BC9344\n\t"
        "ret\n\t");
}
}

static void install_asi_null_div_guard() {
    static const uint8_t exp[8] = { 0x8B, 0x48, 0x54, 0x8B, 0x01, 0xFF, 0x50, 0x10 };
    uint8_t pat[8] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90 };
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&asi_null_div_stub) - (0x00BC933Cu + 5u));
    memcpy(pat + 1, &rel, 4);
    bool ok = verify_bytes(0x00BC933Cu, exp, sizeof(exp)) && patch_code_bytes(0x00BC933Cu, pat, sizeof(pat));
    if (ok) log_newgame_diag("ASI null-division guard installed (0x00BC933C)");
    else    log_gfx_error("ASI null-division guard NOT installed (0x00BC933C bytes mismatch)");
}

// v34 fix (2026-12-20 crash @ EIP=0x00A53816, EDX=0x00000001):
// Native FM 2006 Use-After-Free in DATABASE::prune_unused_clubs (0x009FC720).
// When an .edt file uses "FAKE_TEAM" (e.g. stock harchester.edt -> "FAKE_TEAM" "151988"),
// DATABASE::make_fake_team (0x009E3290) clones the club's players into [DATABASE + 0x84]
// (VIRTUAL_PLAYERS) and replaces them in [DATABASE + 0x34] with FAKE_PLAYER proxies.
// If that club is later pruned by DATABASE::prune_unused_clubs (0x009FC720) — e.g. because
// Harchester United (uid=151988) has nation=NULL/extinct in db_2024 or Small DB — the engine
// runs person->vf[+0xA4]() (0x00A53680) on [DATABASE + 0x34] to strip references to pruned
// clubs/teams ([obj + 0x18] == -1), but FORGETS [DATABASE + 0x84] (and FAKE_PLAYER::vf[+0xA4]
// is a no-op ret at 0x004A9D00 leaving [FAKE_PLAYER + 0x0C] dangling). At 0x009FCC1C..0x009FCC2F
// old_clubs & old_teams are freed, and immediately afterwards DATABASE::init_entities (0x009E74F0
// -> 0x009E76CA) iterates [DATABASE + 0x84], dereferences the freed CLUB* in PERSON::get_club_contract
// (0x00A537E0 -> 0x00A53816, [EDI]==0x00000001), and crashes with 0xC0000005.
// Hook at 0x009FC9E8 (right after the [db+0x34] loop and BEFORE old_clubs/old_teams are freed):
//   1) Call person->vf[+0xA4]() on every PLAYER* in [db + 0x84] (exact native 0x00A53680 cleanup).
//   2) Clear dangling [FAKE_PLAYER + 0x0C] TEAM* on any FAKE_PLAYER in [db + 0x34] if [tm+0x18] < 0.
static constexpr uintptr_t VA_PVT_FAKE_PLAYER_PERSON = 0x010F7524u;
static constexpr uintptr_t VA_VT_FAKE_PLAYER_BASE    = 0x010F77E4u;
static constexpr uintptr_t VA_PVT_ACTUAL_PERSON      = 0x010E4D6Cu;
static constexpr uintptr_t VA_PVT_YOUTH_PLAYER       = 0x010E526Cu;
static constexpr uintptr_t VA_PVT_OFFICIAL           = 0x010F8FBCu;
static constexpr uintptr_t VA_FM06_VTBL_MIN          = 0x00E30000u;
static constexpr uintptr_t VA_FM06_VTBL_MAX          = 0x01250000u;
static constexpr uintptr_t VA_FM06_TEXT_MIN          = 0x00401000u;
static constexpr uintptr_t VA_FM06_TEXT_MAX          = 0x00E2FFFFu;

// Pure order-preserving scrubber for FM 2006 8-byte RELATIONSHIP arrays:
//   [+0..+3] void* target, [+4] u8 kind (1=CLUB, 4=TEAM), [+5] u8 rtype, [+6] u8 rating, [+7] u8 flags.
// Removes any slot whose target is NULL, non-plausible, lacks a valid FM 2006 .rdata vtable
// (e.g. freed CLUB pool marker 0x00000001), or is a pruned CLUB/TEAM ([target+0x18] < 0).
static inline uint32_t prune_scrub_rel_array_pure(uint8_t* data, int32_t* io_count,
                                                  int32_t max_count, bool check_fm06_vtbl) {
    if (!data || !io_count) return 0u;
    int32_t cnt = *io_count;
    if (cnt <= 0 || cnt > max_count) return 0u;
    int32_t w = 0;
    uint32_t removed = 0u;
    for (int32_t i = 0; i < cnt; ++i) {
        const uint8_t* rec = data + static_cast<size_t>(i) * 8u;
        const void* target = *reinterpret_cast<const void* const*>(rec);
        uint8_t kind = rec[4];
        bool drop = false;
        if (!target || !is_plausible_ptr(target)) {
            drop = true;
        } else {
            uintptr_t vt = *reinterpret_cast<const uintptr_t*>(target);
            if (check_fm06_vtbl && (vt < VA_FM06_VTBL_MIN || vt > VA_FM06_VTBL_MAX)) {
                drop = true;
            } else if (!check_fm06_vtbl && vt < 0x10000u) {
                drop = true;
            } else if (kind == 1u || kind == 4u) {
                int32_t rid = *reinterpret_cast<const int32_t*>(
                    reinterpret_cast<const uint8_t*>(target) + 0x18u);
                if (rid < 0) drop = true;
            }
        }
        if (drop) {
            ++removed;
            continue;
        }
        if (w != i) {
            memcpy(data + static_cast<size_t>(w) * 8u, rec, 8u);
        }
        ++w;
    }
    *io_count = w;
    return removed;
}

static inline uint8_t* prune_resolve_person_rel_obj(void* person) {
    if (!g_in_fm2006_host || !is_plausible_ptr(person)) return nullptr;
    uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
    int32_t adj = 0;
    if (pvt == VA_PVT_ACTUAL_PLAYER || pvt == VA_PVT_ACTUAL_NON_PLAYER ||
        pvt == VA_PVT_ACTUAL_PLAYER_AND_NP || pvt == VA_PVT_HUMAN_NON_PLAYER) {
        adj = 0x100;
    } else if (pvt == VA_PVT_ACTUAL_PERSON) {
        adj = 0;
    } else if (pvt == VA_PVT_YOUTH_PLAYER) {
        adj = -0x1C;
    } else if (pvt == VA_PVT_OFFICIAL) {
        adj = -0x2C;
    } else {
        return nullptr;
    }
    const uint8_t* pb = reinterpret_cast<const uint8_t*>(person);
    int32_t vtordisp = *reinterpret_cast<const int32_t*>(pb - 4u);
    if (vtordisp < -0x400 || vtordisp > 0x400) return nullptr;
    const uint8_t* esi = pb - vtordisp + adj;
    if (!is_plausible_ptr(esi - 0x34u)) return nullptr;
    uint8_t* rel_obj = *reinterpret_cast<uint8_t* const*>(esi - 0x34u);
    if (!is_plausible_ptr(rel_obj)) return nullptr;
    // Binary-verified RELATIONSHIPS primary vtable (0x00A9DC14: mov [eax], 0x10dee58)
    if (*reinterpret_cast<const uintptr_t*>(rel_obj) != 0x010DEE58u) return nullptr;
    return rel_obj;
}

static inline uint32_t prune_scrub_person_relationships(void* person) {
    uint8_t* rel_obj = prune_resolve_person_rel_obj(person);
    if (!rel_obj) return 0u;
    uint32_t removed = 0u;
    // Array 1: TINY_ARRAY<RELATIONSHIP> at rel_obj + 0x00 (+0x04 data, +0x08 int8 count)
    uint8_t* d1 = *reinterpret_cast<uint8_t**>(rel_obj + 0x04u);
    int32_t c1 = static_cast<int32_t>(*reinterpret_cast<int8_t*>(rel_obj + 0x08u));
    if (is_plausible_ptr(d1) && c1 > 0 && c1 <= 125) {
        int32_t new_c1 = c1;
        removed += prune_scrub_rel_array_pure(d1, &new_c1, 125, true);
        if (new_c1 != c1) *reinterpret_cast<int8_t*>(rel_obj + 0x08u) = static_cast<int8_t>(new_c1);
    }
    // Array 2: STEP_ARRAY<RELATIONSHIP> at rel_obj + 0x0C (+0x10 data, +0x14 int32 count)
    uint8_t* d2 = *reinterpret_cast<uint8_t**>(rel_obj + 0x10u);
    int32_t c2 = *reinterpret_cast<int32_t*>(rel_obj + 0x14u);
    if (is_plausible_ptr(d2) && c2 > 0 && c2 <= 512) {
        int32_t new_c2 = c2;
        removed += prune_scrub_rel_array_pure(d2, &new_c2, 512, true);
        if (new_c2 != c2) *reinterpret_cast<int32_t*>(rel_obj + 0x14u) = new_c2;
    }
    return removed;
}

struct PruneVpCleanupResult {
    void*    raw_db;
    uint32_t vp_cleaned;
    uint32_t fp_cleared;
    uint32_t rels_scrubbed;
};

static void __cdecl prune_clubs_clean_virtual_players_inner(void* raw_arg) {
    PruneVpCleanupResult* res = reinterpret_cast<PruneVpCleanupResult*>(raw_arg);
    if (!res || !is_plausible_ptr(res->raw_db)) return;
    uint8_t* db = reinterpret_cast<uint8_t*>(res->raw_db);

    // Pass 1: [DATABASE + 0x84] VIRTUAL_PLAYERS (each element is PLAYER*, PERSON* at pl + 4 + vbtable[1])
    DbTable* vp_db = *reinterpret_cast<DbTable**>(db + 0x84);
    if (is_plausible_ptr(vp_db) && is_plausible_ptr(vp_db->arr) && is_plausible_ptr(vp_db->arr->data)) {
        StepArray* varr = vp_db->arr;
        int32_t v_cnt = varr->count;
        if (v_cnt > 0 && v_cnt <= 500000) {
            for (int32_t i = 0; i < v_cnt; ++i) {
                void* pl = get_array_elem(varr, i);
                if (!is_plausible_ptr(pl)) continue;
                const int32_t* vb = *reinterpret_cast<const int32_t* const*>(reinterpret_cast<uint8_t*>(pl) + 4u);
                if (!is_plausible_ptr(vb)) continue;
                int32_t person_off = vb[1]; // 0xC8 for ACTUAL_PLAYER -> pl + 0xCC
                if (person_off < 0 || person_off > 0x400) continue;
                void* person = reinterpret_cast<uint8_t*>(pl) + 4u + static_cast<size_t>(person_off);
                void** pvt = *reinterpret_cast<void***>(person);
                if (!is_plausible_ptr(pvt)) continue;
                void* fn_a4 = pvt[0xA4u / 4u];
                if (!is_plausible_ptr(fn_a4)) continue;
                reinterpret_cast<void(__thiscall*)(void*)>(fn_a4)(person);
                res->rels_scrubbed += prune_scrub_person_relationships(person);
                ++res->vp_cleaned;
            }
        }
    }

    // Pass 2 & Pass 3: [DATABASE + 0x34] FAKE_PLAYER proxies + exhaustive RELATIONSHIP scrub across ALL PERSONs
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db + 0x34);
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        if (p_cnt > 0 && p_cnt <= 2000000) {
            for (int32_t i = 0; i < p_cnt; ++i) {
                void* person = get_array_elem(parr, i);
                if (!is_plausible_ptr(person)) continue;
                if (*reinterpret_cast<const uintptr_t*>(person) == VA_PVT_FAKE_PLAYER_PERSON) {
                    uint8_t* fp = reinterpret_cast<uint8_t*>(person) - 0x2Cu;
                    if (is_plausible_ptr(fp) && *reinterpret_cast<const uintptr_t*>(fp) == VA_VT_FAKE_PLAYER_BASE) {
                        void** tm_slot = reinterpret_cast<void**>(fp + 0x0Cu);
                        void* tm = *tm_slot;
                        if (is_plausible_ptr(tm) && *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(tm) + 0x18u) < 0) {
                            *tm_slot = nullptr;
                            ++res->fp_cleared;
                        }
                    }
                    continue;
                }
                res->rels_scrubbed += prune_scrub_person_relationships(person);
            }
        }
    }

    // Pass 4: [DATABASE + 0x10] kept CLUB::relationships ([club+0x70] TINY_ARRAY) scrub before freeing pruned clubs
    DbTable* club_db = g_in_fm2006_host ? *reinterpret_cast<DbTable**>(db + 0x10) : nullptr;
    if (is_plausible_ptr(club_db) && is_plausible_ptr(club_db->arr) && is_plausible_ptr(club_db->arr->data)) {
        StepArray* carr = club_db->arr;
        int32_t c_cnt = carr->count;
        if (c_cnt > 0 && c_cnt <= 500000) {
            for (int32_t i = 0; i < c_cnt; ++i) {
                uint8_t* cb = reinterpret_cast<uint8_t*>(get_array_elem(carr, i));
                if (!is_plausible_ptr(cb)) continue;
                uint8_t* cd = *reinterpret_cast<uint8_t**>(cb + 0x74u);
                int32_t cc = static_cast<int32_t>(*reinterpret_cast<int8_t*>(cb + 0x78u));
                if (is_plausible_ptr(cd) && cc > 0 && cc <= 125) {
                    int32_t new_cc = cc;
                    res->rels_scrubbed += prune_scrub_rel_array_pure(cd, &new_cc, 125, true);
                    if (new_cc != cc) *reinterpret_cast<int8_t*>(cb + 0x78u) = static_cast<int8_t>(new_cc);
                }
            }
        }
    }
}

extern "C" {
void __cdecl prune_clubs_clean_virtual_players(void* raw_db) {
    PruneVpCleanupResult res{ raw_db, 0u, 0u, 0u };
    bool ok = run_guarded_call(&prune_clubs_clean_virtual_players_inner, &res);
    if (!ok) {
        log_newgame_diag("prune_clubs_vp_guard (0x009FC9E8): VEH caught fault (vp=%u fp=%u rels=%u)",
                         static_cast<unsigned>(res.vp_cleaned), static_cast<unsigned>(res.fp_cleared),
                         static_cast<unsigned>(res.rels_scrubbed));
    } else if (res.vp_cleaned > 0u || res.fp_cleared > 0u || res.rels_scrubbed > 0u) {
        log_newgame_diag("prune_clubs_vp_guard (0x009FC9E8): cleaned %u virtual_players (db+0x84), %u fake_players (db+0x34), scrubbed %u dangling relationships before freeing pruned clubs/teams",
                         static_cast<unsigned>(res.vp_cleaned), static_cast<unsigned>(res.fp_cleared),
                         static_cast<unsigned>(res.rels_scrubbed));
    }
}
__attribute__((naked)) void prune_clubs_vp_stub(void) {
    __asm__ volatile(
        "pushfl\n\t"
        "pushal\n\t"
        "pushl %esi\n\t"
        "calll _prune_clubs_clean_virtual_players\n\t"
        "addl $4, %esp\n\t"
        "popal\n\t"
        "popfl\n\t"
        "movl 0x8C(%esi), %eax\n\t"
        "pushl $0x009FC9EE\n\t"
        "ret\n\t");
}
}

static void install_prune_clubs_vp_guard() {
    static const uint8_t exp[6] = { 0x8B, 0x86, 0x8C, 0x00, 0x00, 0x00 };
    uint8_t pat[6] = { 0xE9, 0, 0, 0, 0, 0x90 };
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&prune_clubs_vp_stub) - (0x009FC9E8u + 5u));
    memcpy(pat + 1, &rel, 4);
    bool ok = verify_bytes(0x009FC9E8u, exp, sizeof(exp)) && patch_code_bytes(0x009FC9E8u, pat, sizeof(pat));
    if (ok) log_newgame_diag("Prune-clubs virtual-player UAF guard installed (0x009FC9E8 -> db+0x84 + FAKE_PLAYER)");
    else    log_gfx_error("Prune-clubs virtual-player UAF guard NOT installed (0x009FC9E8 bytes mismatch)");
}

// v35 fix (2026-12-20 crash @ EIP=0x01113588, info1=0x40006F85):
// Vanilla FM 2006 uninitialized-stack-pointer + ignored-return-value bug in
// CLUB_MANAGER_DETAILS::appoint_manager (0x0043B200) and MANAGER_APPOINTED_NEWS (0x00437280):
//   1) MANAGER_APPOINTED_NEWS default ctor (0x00437280, size 0x180) does NOT zero 7 raw pointers
//      (+0x130 NATION*, +0x13C CLUB*, +0x140 NATION*, +0x148 PERSON*, +0x158 CLUB*, +0x164 TEAM*,
//      +0x170 PERSON*) or scalar flags in +0x128..+0x14B, +0x154..+0x15B, +0x164..+0x177.
//      Similarly, MANAGER_APPOINTED_PERSONAL_NEWS ctor (0x004373E0) leaves +0x128..+0x137
//      (+0x12C NATION*, +0x134 PERSON*) and +0x139..+0x13B uninitialized.
//   2) In CLUB_MANAGER_DETAILS::appoint_manager (0x0043B352), vf[+0x74] (0x0043DB20 fill_job_data)
//      calls comp->get_league_stage_for_team(team) (vf[+0x218]). During pre-season / off-season
//      (e.g. June 23 2024 before 2024/25 Stage 0 exists), vf[+0x218] returns NULL, so 0x0043DB20
//      returns al=0 leaving job_data empty ([job_data+0x0C] == NULL).
//   3) 0x0043B352 ignores al==0 and still calls MANAGER_APPOINTED_NEWS::setup (0x005A7B50, which
//      bails out at 0x005A7B61 without initializing any fields) and NEWS_MANAGER::send_news (0x00754550
//      -> 0x005A1A19 write_nation([news+0x130])) -> dereferences stack garbage (0x001AF1C4) -> crash!
//      And for human managers, 0x0043B3F9 -> 0x005A6C20 would dereference NULL [job_data+0x04].
// Defense-in-depth 3-point fix:
//   - Hook 0x00437280 (MANAGER_APPOINTED_NEWS ctor): zero uninitialized tail fields while preserving
//     POSITION_MASK (+0x14C..+0x153) and both SI_DATE (+0x15C..+0x163, +0x178..+0x17F).
//   - Hook 0x004373E0 (MANAGER_APPOINTED_PERSONAL_NEWS ctor): zero uninitialized +0x128..+0x137 & +0x139..+0x13B.
//   - Guard 0x0043B355 (right after fill_job_data): if al==0 or job_data.team/manager==NULL,
//     skip broken MANAGER_APPOINTED_NEWS / PERSONAL_NEWS broadcasts cleanly to 0x0043B47C.
using NewsDefaultCtorFn = void* (__thiscall*)(void* self);
static NewsDefaultCtorFn g_orig_mgr_appointed_news_ctor          = nullptr;
static NewsDefaultCtorFn g_orig_mgr_appointed_personal_news_ctor = nullptr;

static void sanitize_mgr_appointed_news_tail(void* obj) {
    if (!obj) return;
    uint8_t* b = reinterpret_cast<uint8_t*>(obj);
    memset(b + 0x128, 0, 0x14C - 0x128);          // 0x128..0x14B (36 bytes, incl. +0x130/+0x13C/+0x140/+0x148)
    *reinterpret_cast<int32_t*>(b + 0x138) = -1;  // default in 0x005A7BCA
    memset(b + 0x154, 0, 0x15C - 0x154);          // 0x154..0x15B (8 bytes, incl. +0x158)
    memset(b + 0x164, 0, 0x178 - 0x164);          // 0x164..0x177 (20 bytes, incl. +0x164/+0x170)
}

static void sanitize_mgr_appointed_personal_news_tail(void* obj) {
    if (!obj) return;
    uint8_t* b = reinterpret_cast<uint8_t*>(obj);
    memset(b + 0x128, 0, 0x138 - 0x128);          // 0x128..0x137 (16 bytes, incl. +0x12C/+0x134)
    *reinterpret_cast<int32_t*>(b + 0x128) = -1;  // default in 0x005A6C4E
    b[0x139] = 0; b[0x13A] = 0; b[0x13B] = 0;
}

static void* __fastcall hook_mgr_appointed_news_ctor(void* self, void*) {
    void* res = g_orig_mgr_appointed_news_ctor ? g_orig_mgr_appointed_news_ctor(self) : self;
    if (is_plausible_ptr(res)) sanitize_mgr_appointed_news_tail(res);
    return res;
}

static void* __fastcall hook_mgr_appointed_personal_news_ctor(void* self, void*) {
    void* res = g_orig_mgr_appointed_personal_news_ctor ? g_orig_mgr_appointed_personal_news_ctor(self) : self;
    if (is_plausible_ptr(res)) sanitize_mgr_appointed_personal_news_tail(res);
    return res;
}

extern "C" {
volatile uint32_t g_mgr_appoint_empty_jobdata_cnt = 0;
void __cdecl mgr_appoint_empty_jobdata_note(void* cmd) {
    uint32_t c = ++g_mgr_appoint_empty_jobdata_cnt;
    if (c <= 16u) {
        int32_t team_uid = -1, div_uid = -1;
        if (is_plausible_ptr(cmd)) {
            void* tm = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(cmd) + 0x1Cu);
            if (is_plausible_ptr(tm)) {
                team_uid = call_get_uid(tm);
                void* div = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(tm) + 0x54u);
                if (is_plausible_ptr(div)) div_uid = call_get_uid(div);
            }
        }
        log_newgame_diag("mgr_appoint_news_guard #%u (0x0043B355): fill_job_data returned empty for team_uid=%d div_uid=%d; skipped uninitialized MANAGER_APPOINTED_NEWS",
                         static_cast<unsigned>(c), static_cast<int>(team_uid), static_cast<int>(div_uid));
    }
}
__attribute__((naked)) void mgr_appoint_jobdata_stub(void) {
    __asm__ volatile(
        "testb %al, %al\n\t"
        "jz 1f\n\t"
        "cmpl $0, 0x7C(%esp)\n\t"
        "jz 1f\n\t"
        "cmpl $0, 0x84(%esp)\n\t"
        "jz 1f\n\t"
        "movl 0x468(%esp), %ebx\n\t"
        "pushl $0x0043B35C\n\t"
        "ret\n"
        "1:\n\t"
        "pushfl\n\t"
        "pushal\n\t"
        "pushl %esi\n\t"
        "calll _mgr_appoint_empty_jobdata_note\n\t"
        "addl $4, %esp\n\t"
        "popal\n\t"
        "popfl\n\t"
        "movl 0x464(%esp), %ebp\n\t"
        "pushl $0x0043B47C\n\t"
        "ret\n\t");
}
}

static void install_manager_appointed_news_guards() {
    static const uint8_t exp_ctor1[7] = { 0x6A, 0xFF, 0x68, 0x9F, 0x3B, 0xD9, 0x00 };
    static const uint8_t exp_ctor2[7] = { 0x6A, 0xFF, 0x68, 0xE3, 0x3B, 0xD9, 0x00 };
    static const uint8_t exp_site[7]  = { 0x8B, 0x9C, 0x24, 0x68, 0x04, 0x00, 0x00 };

    g_orig_mgr_appointed_news_ctor = reinterpret_cast<NewsDefaultCtorFn>(
        install_hook(0x00437280u, exp_ctor1, sizeof(exp_ctor1),
                     reinterpret_cast<void*>(&hook_mgr_appointed_news_ctor), true));
    g_orig_mgr_appointed_personal_news_ctor = reinterpret_cast<NewsDefaultCtorFn>(
        install_hook(0x004373E0u, exp_ctor2, sizeof(exp_ctor2),
                     reinterpret_cast<void*>(&hook_mgr_appointed_personal_news_ctor), true));

    uint8_t pat[7] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90 };
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&mgr_appoint_jobdata_stub) - (0x0043B355u + 5u));
    memcpy(pat + 1, &rel, 4);
    bool site_ok = verify_bytes(0x0043B355u, exp_site, sizeof(exp_site)) && patch_code_bytes(0x0043B355u, pat, sizeof(pat));

    int ok_cnt = (g_orig_mgr_appointed_news_ctor ? 1 : 0) +
                 (g_orig_mgr_appointed_personal_news_ctor ? 1 : 0) +
                 (site_ok ? 1 : 0);
    if (ok_cnt == 3) {
        log_newgame_diag("Manager-appointed news guards installed (3/3: 0x00437280, 0x004373E0, 0x0043B355)");
    } else {
        log_gfx_error("Manager-appointed news guards partial (%d/3: c1=%d c2=%d site=%d)",
                      ok_cnt, g_orig_mgr_appointed_news_ctor != nullptr,
                      g_orig_mgr_appointed_personal_news_ctor != nullptr, site_ok ? 1 : 0);
    }
}

// v44 + v45 fix (2026-12-20 live crashes in Music\FM2006sg @ EIP=0x00637E8E and EIP=0x00635553):
// Two-part root cause on New Game preseason sim (e.g., day=149 year=2024, IRE_LEAGUE_CUP):
//   1) Hardcoded 2005 club UIDs in IRL/WAL/CHN/ESP/BRA rule groups both retain dissolved clubs via
//      MIN_DIV_TEAMS::retain_club_uid (0x00AA7C90) AND query g_team_db->find_by_uid (0x00582440)
//      directly inside live cups (IRE_LEAGUE_CUP @ 0x00BAF800, WAL_CUP @ 0x00B98F8F,
//      BRA_STATE_SANTA @ 0x00BBA010). Even when retain_club_uid skips them, clubs referenced by
//      player history/favourites (e.g., Kildare County uid=560759, nat=NULL, ec=0x20) survive
//      DATABASE::prune_unused_clubs and still enter IRE_LEAGUE_CUP, bypassing its 0x00BAFB23 backfill!
//   2) Three unchecked TEAM::get_nation (0x00A18CE0) dereferences in the Match Engine (0x0060..0x0068):
//      - MATCH_TEAM::setup (0x00637E89, 0x00637EAA) -> crashed @ 0x00637E8E (fixed v44)
//      - MATCH_PLAYER::setup_person real-player branch (0x0063538A) -> [eax+0xDC] (fixed v45)
//      - MATCH_PLAYER::setup_person virtual-player branch (0x0063554E, 0x00635571) -> crashed @ 0x00635553 (fixed v45)
// Complete defense-in-depth (kill-switch: FM2006_NO_EXTINCT_MATCH_GUARD=1):
//   Layer 1 (4 hooks, zero hot-path overhead):
//     1A) 0x00AA7C90 MIN_DIV_TEAMS::retain_club_uid: skip retaining extinct/nationless clubs.
//     1B) 0x00BAFB1A IRE_LEAGUE_CUP: null extinct/nationless clubs before native 0x00BAFB23 strip+backfill.
//     1C) 0x00B98F8F WAL_CUP: return NULL for extinct Merthyr Tydfil (684) -> native skip.
//     1D) 0x00BBA0B8 BRA_STATE_SANTA: strip extinct clubs from [comp+0x1C4] before 0x00BB7430.
//   Layer 2 (3 hooks, 100% of unchecked TEAM::get_nation sites in 0x00600000..0x00680000):
//     2A) 0x00637E89->0x00637EDC (MATCH_TEAM::setup)
//     2B) 0x0063538A->0x0063538F/0x006353BA (MATCH_PLAYER::setup_person real player)
//     2C) 0x00635546->0x006355A2 (MATCH_PLAYER::setup_person virtual player)
using RetainClubUidFn = void (__thiscall*)(void* self, int32_t club_uid);
using TeamArrShuffleFn = void (__thiscall*)(void* arr, int32_t start_idx, int32_t end_idx);
using BraSantaSetupFn  = void (__thiscall*)(void* comp);
static RetainClubUidFn  g_orig_retain_club_uid = nullptr;
static volatile uint32_t g_retain_extinct_skipped    = 0;
static volatile uint32_t g_extinct_cup_stripped      = 0;
static volatile uint32_t g_match_team_nat_guard_hits = 0;
static volatile uint32_t g_match_pl_nat_guard_hits   = 0;

static inline bool should_skip_retain_extinct_club(const void* club_nation, uint8_t club_ec_flags) {
    return (club_nation == nullptr) || ((club_ec_flags & 0x20u) != 0u);
}

static inline bool is_extinct_or_nationless_club_team(const void* team) {
    if (!is_plausible_ptr(team)) return false;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    if (tb[0x40] != 0u) return false; // national team
    const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return true;
    const void* nat = *reinterpret_cast<const void* const*>(club + 0xDC);
    return should_skip_retain_extinct_club(nat, club[0xEC]);
}

static inline uint32_t sanitize_extinct_club_teams_in_array(void** data, uint16_t count,
                                                            bool compact_in_place, uint16_t* out_new_count) {
    if (!data || count == 0u) {
        if (out_new_count) *out_new_count = count;
        return 0u;
    }
    uint32_t stripped = 0u;
    if (!compact_in_place) {
        for (uint16_t i = 0u; i < count; ++i) {
            if (data[i] && is_extinct_or_nationless_club_team(data[i])) {
                data[i] = nullptr;
                ++stripped;
            }
        }
        if (out_new_count) *out_new_count = count;
        return stripped;
    }
    uint16_t w = 0u;
    for (uint16_t i = 0u; i < count; ++i) {
        void* tm = data[i];
        if (!tm || is_extinct_or_nationless_club_team(tm)) {
            ++stripped;
            continue;
        }
        data[w++] = tm;
    }
    if (out_new_count) *out_new_count = w;
    return stripped;
}

struct RetainCheckCtx {
    int32_t club_uid;
    bool    skip;
    void*   club_ptr;
    void*   nat_ptr;
    uint8_t ec_flags;
    char    name[64];
};

static void __cdecl retain_club_check_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<RetainCheckCtx*>(raw_arg);
    ctx->skip = false;
    ctx->club_ptr = nullptr;
    ctx->nat_ptr = nullptr;
    ctx->ec_flags = 0u;
    ctx->name[0] = '\0';
    if (ctx->club_uid == -1) return;

    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db)) return;
    void* club = hook_find_by_uid(club_db, nullptr, ctx->club_uid);
    if (!is_plausible_ptr(club)) return;

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    void*   nat = *reinterpret_cast<void* const*>(cb + 0xDC);
    uint8_t ec  = cb[0xEC];
    ctx->club_ptr = club;
    ctx->nat_ptr  = nat;
    ctx->ec_flags = ec;
    if (should_skip_retain_extinct_club(nat, ec)) {
        ctx->skip = true;
        read_club_best_name(club, ctx->name, sizeof(ctx->name));
    }
}

static void __fastcall hook_retain_club_uid(void* self, void* /*edx*/, int32_t club_uid) {
    if (club_uid != -1) {
        RetainCheckCtx ctx{};
        ctx.club_uid = club_uid;
        if (run_guarded_call(&retain_club_check_inner, &ctx) && ctx.skip) {
            uint32_t n = ++g_retain_extinct_skipped;
            if (n <= 32u) {
                log_newgame_diag("retain_club_uid_guard #%u (0x00AA7C90): skipped extinct/nationless hardcoded club '%s' (uid=%d nat=%p ec=0x%02X) from 0x%08X",
                                 static_cast<unsigned>(n), ctx.name[0] ? ctx.name : "<unnamed>",
                                 static_cast<int>(club_uid), ctx.nat_ptr, static_cast<unsigned>(ctx.ec_flags),
                                 static_cast<unsigned>(reinterpret_cast<uintptr_t>(__builtin_return_address(0))));
            }
            return;
        }
    }
    if (g_orig_retain_club_uid) g_orig_retain_club_uid(self, club_uid);
}

struct CupArrSanitizeCtx {
    void*       arr;
    const char* tag;
    bool        compact;
    uint32_t    stripped;
    uint16_t    orig_cnt;
    int32_t     sample_uids[8];
    uint32_t    sample_cnt;
};

static void __cdecl cup_arr_sanitize_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<CupArrSanitizeCtx*>(raw_arg);
    ctx->stripped = 0u;
    ctx->orig_cnt = 0u;
    ctx->sample_cnt = 0u;
    if (!is_plausible_ptr(ctx->arr)) return;
    uint8_t* ab = reinterpret_cast<uint8_t*>(ctx->arr);
    void**   data = *reinterpret_cast<void***>(ab + 0x04);
    uint16_t cnt  = *reinterpret_cast<const uint16_t*>(ab + 0x08);
    ctx->orig_cnt = cnt;
    if (!is_plausible_ptr(data) || cnt == 0u || cnt > 1024u) return;

    for (uint16_t i = 0u; i < cnt && ctx->sample_cnt < 8u; ++i) {
        if (data[i] && is_extinct_or_nationless_club_team(data[i])) {
            ctx->sample_uids[ctx->sample_cnt++] = call_get_uid(data[i]);
        }
    }
    uint16_t new_cnt = cnt;
    ctx->stripped = sanitize_extinct_club_teams_in_array(data, cnt, ctx->compact, &new_cnt);
    if (ctx->compact && new_cnt != cnt) {
        *reinterpret_cast<uint16_t*>(ab + 0x08) = new_cnt;
    }
}

static void sanitize_cup_team_array_guarded(void* arr, const char* tag, bool compact) {
    CupArrSanitizeCtx ctx{};
    ctx.arr = arr;
    ctx.tag = tag;
    ctx.compact = compact;
    if (run_guarded_call(&cup_arr_sanitize_inner, &ctx) && ctx.stripped > 0u) {
        uint32_t n = ++g_extinct_cup_stripped;
        if (n <= 32u) {
            char uids_buf[128] = {0};
            size_t pos = 0;
            for (uint32_t i = 0; i < ctx.sample_cnt && pos + 16 < sizeof(uids_buf); ++i) {
                pos += static_cast<size_t>(snprintf(uids_buf + pos, sizeof(uids_buf) - pos,
                                                    "%s%d", i ? "," : "", static_cast<int>(ctx.sample_uids[i])));
            }
            log_newgame_diag("extinct_cup_team_guard #%u [%s]: stripped %u extinct/nationless club(s) from %u-team list (uids=[%s], mode=%s)",
                             static_cast<unsigned>(n), tag ? tag : "?", static_cast<unsigned>(ctx.stripped),
                             static_cast<unsigned>(ctx.orig_cnt), uids_buf, compact ? "compact" : "null+backfill");
        }
    }
}

static void __fastcall hook_ire_league_cup_shuffle_and_strip_extinct(void* team_arr, void* /*edx*/,
                                                                     int32_t start_idx, int32_t end_idx) {
    reinterpret_cast<TeamArrShuffleFn>(0x00B30120u)(team_arr, start_idx, end_idx);
    sanitize_cup_team_array_guarded(team_arr, "IRE_LEAGUE_CUP", false);
}

struct TeamLiveCheckCtx {
    void* team;
    bool  is_extinct;
    int32_t uid;
};

static void __cdecl team_live_check_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<TeamLiveCheckCtx*>(raw_arg);
    ctx->is_extinct = false;
    ctx->uid = -1;
    if (!is_plausible_ptr(ctx->team)) return;
    ctx->is_extinct = is_extinct_or_nationless_club_team(ctx->team);
    if (ctx->is_extinct) ctx->uid = call_get_uid(ctx->team);
}

static void* __fastcall hook_wal_cup_find_live_team_by_uid(void* team_db, void* /*edx*/, int32_t uid) {
    void* tm = hook_find_by_uid(reinterpret_cast<DbTable*>(team_db), nullptr, uid);
    if (!tm) return nullptr;
    TeamLiveCheckCtx ctx{ tm, false, -1 };
    if (run_guarded_call(&team_live_check_inner, &ctx) && ctx.is_extinct) {
        uint32_t n = ++g_extinct_cup_stripped;
        if (n <= 32u) {
            log_newgame_diag("extinct_cup_team_guard #%u [WAL_CUP]: blocked extinct/nationless club team uid=%d",
                             static_cast<unsigned>(n), static_cast<int>(ctx.uid));
        }
        return nullptr;
    }
    return tm;
}

static void __fastcall hook_bra_santa_strip_extinct_and_setup(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp)) {
        sanitize_cup_team_array_guarded(reinterpret_cast<uint8_t*>(comp) + 0x1C4, "BRA_STATE_SANTA", true);
    }
    reinterpret_cast<BraSantaSetupFn>(0x00BB7430u)(comp);
}

// v0.5.10 Brazil State Championships hard-bound crash & backfill guard:
// Root cause (2026-12-28 live crash @ EIP=0x00BB7490 when starting Brazil lowest tier):
//   BRA_STATE_SANTA (0x00BB7430) calls 0x00AC6F70 (collect_sec_div_teams) for Santa Catarina (309688)
//   and then loops `for (si = 0; si < 12; ++si)` calling STEP_ARRAY::operator[](si) and dereferencing
//   [eax] WITHOUT checking `team_arr.count >= 12` (unlike sibling Paraná 0x00BB6CEC and Rio 0x00BB8AAC).
//   In the 2024/25 DB, extinct 2005 clubs left Santa Catarina with 7 live clubs (< 12), causing NULL
//   dereference at 0x00BB7490, and Paraná with 9 live clubs (< 16), silently skipping the competition.
// Defense-in-depth:
//   1) Hook 0x00AC6F70 (collect_sec_div_teams): if a Brazilian state championship collects fewer than
//      its native expected team count, backfill with live non-extinct clubs (same-state Lower Division
//      first, then unassigned / lower-tier Brazilian clubs, sorted by reputation descending, deduplicated).
//   2) Binary NULL-guard at 0x00BB748D..0x00BB7492 (BRA_STATE_SANTA): test eax, eax after operator[]
//      so 0x00BB7490 can never dereference NULL even on an extreme minimal/custom DB.
struct BraStateTarget {
    uint32_t comp_uid;
    uint32_t lower_div_uid;
    uint16_t min_teams;
};
static constexpr BraStateTarget kBraStateTargets[] = {
    { 309688u, 309689u, 12u }, // Santa Catarina (0x00BB7430 hardcodes 12!)
    { 309686u, 309687u, 16u }, // Parana (0x00BB6CEC requires == 16)
    { 102424u, 314731u, 12u }, // Rio de Janeiro (0x00BB8AAC requires == 12)
    { 309678u, 309679u, 13u }, // Bahia (4+4+5 group stage)
    { 302205u, 302206u, 18u }, // Gaucho
    { 309680u, 309681u, 12u }, // Goias
    { 309682u, 309683u, 12u }, // Minas Gerais
    { 309684u, 309685u, 10u }, // Pernambuco
    { 102426u, 314732u, 20u }, // Sao Paulo
    { 313194u, 313195u, 10u }, // Ceara
    { 313196u, 313197u, 12u }, // Brasiliense
    { 313198u, 313199u, 10u }, // Espirito Santo
    { 313200u, 313201u,  8u }, // Maranhao
    { 313202u, 313203u,  8u }, // Mato Grosso do Sul
    { 313204u, 313205u, 14u }, // Mato Grosso (0x00BB2964 = 14)
    { 313206u, 313207u, 10u }, // Paraiba
    { 313208u, 313209u,  8u }, // Piaui
    { 313210u, 313211u, 14u }, // Potiguar (0x00BB2A04 = 14)
    { 313212u, 313213u,  8u }, // Rondonia
    { 313214u, 313215u,  8u }, // Roraima
    { 313216u, 313217u, 10u }, // Sergipe
    { 313218u, 313219u, 10u }, // Tocantins
    { 313220u, 313221u, 14u }, // Para (0x00BB29A0 = 14)
    { 107185u, 107187u, 10u }, // Alagoas
    { 107186u, 107188u,  6u }, // Acre
    { 302207u, 302208u,  8u }, // Amazonas
    { 313192u, 313193u,  8u }, // Amapa
};

static inline const BraStateTarget* find_bra_state_target(uint32_t comp_uid) {
    for (size_t i = 0; i < sizeof(kBraStateTargets) / sizeof(kBraStateTargets[0]); ++i) {
        if (kBraStateTargets[i].comp_uid == comp_uid) return &kBraStateTargets[i];
    }
    return nullptr;
}

static inline bool is_bra_top_state_comp_uid(uint32_t comp_uid) {
    return find_bra_state_target(comp_uid) != nullptr;
}

struct BraBackfillCand {
    void*    team;
    uint32_t uid;
    uint8_t  tier; // 0 = same-state lower div, 1 = no sec_div, 2 = other lower div, 3 = other live BRA club
    int32_t  rep;
};

// Pure deterministic candidate selector (also exercised directly by x86 regression test #188)
static inline uint32_t bra_state_select_backfill_candidates(
    const BraBackfillCand* pool, uint32_t pool_cnt,
    const uint32_t* existing_uids, uint32_t existing_cnt,
    uint32_t needed, BraBackfillCand* out_picked, uint32_t out_cap) {
    if (!pool || pool_cnt == 0u || needed == 0u || !out_picked || out_cap == 0u) return 0u;
    uint32_t want = (needed < out_cap) ? needed : out_cap;
    uint32_t picked = 0u;
    bool used[512] = {};
    uint32_t lim = (pool_cnt < 512u) ? pool_cnt : 512u;
    while (picked < want) {
        int best_idx = -1;
        for (uint32_t i = 0; i < lim; ++i) {
            if (used[i]) continue;
            bool dup = false;
            for (uint32_t e = 0; e < existing_cnt; ++e) {
                if (existing_uids[e] == pool[i].uid) { dup = true; break; }
            }
            if (!dup) {
                for (uint32_t p = 0; p < picked; ++p) {
                    if (out_picked[p].uid == pool[i].uid) { dup = true; break; }
                }
            }
            if (dup) { used[i] = true; continue; }
            if (best_idx < 0 ||
                pool[i].tier < pool[best_idx].tier ||
                (pool[i].tier == pool[best_idx].tier && pool[i].rep > pool[best_idx].rep)) {
                best_idx = static_cast<int>(i);
            }
        }
        if (best_idx < 0) break;
        used[best_idx] = true;
        out_picked[picked++] = pool[best_idx];
    }
    return picked;
}

using CollectSecDivTeamsFn = uint16_t (__cdecl*)(uint32_t comp_uid, void* team_arr);
static CollectSecDivTeamsFn g_orig_collect_sec_div_teams = nullptr;
static volatile uint32_t    g_bra_state_backfill_hits    = 0;

struct BraStateBackfillCtx {
    uint32_t              comp_uid;
    const BraStateTarget* target;
    void*                 team_arr;
    uint16_t              before_cnt;
    uint16_t              after_cnt;
    uint32_t              added;
};

static void __cdecl bra_state_backfill_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<BraStateBackfillCtx*>(raw_arg);
    ctx->after_cnt = ctx->before_cnt;
    ctx->added = 0u;
    if (!ctx->target || !is_plausible_ptr(ctx->team_arr)) return;
    uint8_t* ab = reinterpret_cast<uint8_t*>(ctx->team_arr);
    void** arr_vt = *reinterpret_cast<void***>(ab);
    if (!is_plausible_ptr(arr_vt)) return;
    uint16_t cur = *reinterpret_cast<const uint16_t*>(ab + 0x08);
    ctx->before_cnt = cur;
    ctx->after_cnt  = cur;
    if (cur >= ctx->target->min_teams) return;

    uint32_t existing_uids[64] = {};
    uint32_t existing_cnt = 0u;
    void** data = *reinterpret_cast<void***>(ab + 0x04);
    if (is_plausible_ptr(data) && cur <= 64u) {
        for (uint16_t i = 0; i < cur; ++i) {
            if (is_plausible_ptr(data[i]) && existing_cnt < 64u) {
                existing_uids[existing_cnt++] = static_cast<uint32_t>(call_get_uid(data[i]));
            }
        }
    }

    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) || !is_plausible_ptr(team_db->arr->data)) return;
    uint32_t tcnt = static_cast<uint32_t>(team_db->arr->count);
    void** tdata = team_db->arr->data;

    BraBackfillCand pool[512];
    uint32_t pool_cnt = 0u;
    for (uint32_t i = 0; i < tcnt && pool_cnt < 512u; ++i) {
        void* tm = tdata[i];
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u) continue; // skip national teams
        if (is_extinct_or_nationless_club_team(tm)) continue;
        const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* nat = *reinterpret_cast<void* const*>(club + 0xDC);
        if (!is_plausible_ptr(nat)) continue;
        if (static_cast<uint32_t>(call_get_uid(nat)) != 1651u) continue; // Brazil only

        void* sec_comp = *reinterpret_cast<void* const*>(tb + 0x64);
        uint32_t sec_uid = is_plausible_ptr(sec_comp) ? static_cast<uint32_t>(call_get_uid(sec_comp)) : 0u;
        uint8_t tier = 3u;
        if (sec_uid == ctx->target->lower_div_uid) tier = 0u;
        else if (sec_uid == 0u) tier = 1u;
        else if (!is_bra_top_state_comp_uid(sec_uid)) tier = 2u;
        else tier = 3u;

        int32_t rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(tb + 0x4E));
        uint32_t tuid = static_cast<uint32_t>(call_get_uid(tm));
        pool[pool_cnt++] = { tm, tuid, tier, rep };
    }

    uint32_t needed = static_cast<uint32_t>(ctx->target->min_teams - cur);
    BraBackfillCand picked[32];
    uint32_t npick = bra_state_select_backfill_candidates(pool, pool_cnt, existing_uids, existing_cnt, needed, picked, 32u);

    using ArrPushFn = void (__thiscall*)(void* arr, void* elem);
    auto push_fn = reinterpret_cast<ArrPushFn>(arr_vt[0]);
    for (uint32_t k = 0; k < npick; ++k) {
        push_fn(ctx->team_arr, picked[k].team);
        ++ctx->added;
    }
    ctx->after_cnt = *reinterpret_cast<const uint16_t*>(ab + 0x08);
}

static uint16_t __cdecl hook_collect_sec_div_teams(uint32_t comp_uid, void* team_arr) {
    uint16_t cnt = g_orig_collect_sec_div_teams ? g_orig_collect_sec_div_teams(comp_uid, team_arr) : 0u;
    const BraStateTarget* target = find_bra_state_target(comp_uid);
    if (target && cnt < target->min_teams && is_plausible_ptr(team_arr)) {
        BraStateBackfillCtx ctx{ comp_uid, target, team_arr, cnt, cnt, 0u };
        if (run_guarded_call(&bra_state_backfill_inner, &ctx) && ctx.added > 0u) {
            uint32_t n = ++g_bra_state_backfill_hits;
            if (n <= 64u) {
                log_newgame_diag("BRA_STATE_BACKFILL #%u: comp_uid=%u count=%u->%u (added=%u, target=%u)",
                                 static_cast<unsigned>(n), static_cast<unsigned>(comp_uid),
                                 static_cast<unsigned>(ctx.before_cnt), static_cast<unsigned>(ctx.after_cnt),
                                 static_cast<unsigned>(ctx.added), static_cast<unsigned>(target->min_teams));
            }
            return ctx.after_cnt;
        }
    }
    return cnt;
}

extern "C" __attribute__((naked)) void bra_santa_elem_guard_stub(void) {
    __asm__ volatile(
        "calll *0x28(%eax)\n\t"
        "testl %eax, %eax\n\t"
        "jz 1f\n\t"
        "movl (%eax), %edx\n\t"
        "pushl $0x00BB7492\n\t"
        "ret\n"
        "1:\n\t"
        "pushl $0x00BB74B5\n\t"
        "ret\n\t");
}

static inline void* resolve_comp_nation_from_match_team(const void* match_team, const void* match_obj_opt) {
    const void* m = match_obj_opt;
    if (!is_plausible_ptr(m) && is_plausible_ptr(match_team)) {
        m = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(match_team) + 0x760);
    }
    if (!is_plausible_ptr(m)) return nullptr;
    const void* comp = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(m) + 0x20);
    if (!is_plausible_ptr(comp)) return nullptr;
    void* cnat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x58);
    return is_plausible_ptr(cnat) ? cnat : nullptr;
}

static inline int match_team_fill_nation_core(uint8_t* match_team, const uint8_t* team,
                                              void* primary_nat, void* fallback_comp_nat) {
    if (!match_team || !team) return -1;
    void* nat = primary_nat;
    int mode = 0;
    if (!nat) {
        if (fallback_comp_nat) {
            nat = fallback_comp_nat;
            mode = 1;
        } else {
            mode = 2;
        }
    }
    int32_t nat_uid  = -1;
    int32_t cont_uid = -1;
    if (is_plausible_ptr(nat)) {
        nat_uid = call_get_uid(nat);
        void* cont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xCC);
        if (is_plausible_ptr(cont)) {
            cont_uid = call_get_uid(cont);
        }
    }
    *reinterpret_cast<int32_t*>(match_team + 0x768) = nat_uid;
    match_team[0x764] = (team[0x40] == 1u) ? 1u : 0u;
    *reinterpret_cast<int32_t*>(match_team + 0x76C) = cont_uid;
    return mode;
}

static inline void match_player_fill_virtual_nation_core(uint8_t* match_player, void* nat) {
    if (!match_player) return;
    int32_t rep_val  = 0;
    int32_t cont_uid = -1;
    if (is_plausible_ptr(nat)) {
        const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
        rep_val = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(nb + 0xFC));
        void* cont = *reinterpret_cast<void* const*>(nb + 0xCC);
        if (is_plausible_ptr(cont)) {
            cont_uid = call_get_uid(cont);
        }
    }
    *reinterpret_cast<int32_t*>(match_player + 0x388) = rep_val;
    *reinterpret_cast<int32_t*>(match_player + 0x38C) = cont_uid;
}

struct MatchTeamNatCtx {
    void* match_team;
    void* team;
    void* match_obj;
    int   mode;
    int32_t nat_uid;
    int32_t cont_uid;
    int32_t team_uid;
    int32_t club_uid;
};

static void __cdecl match_team_fill_nation_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<MatchTeamNatCtx*>(raw_arg);
    ctx->mode     = -1;
    ctx->nat_uid  = -1;
    ctx->cont_uid = -1;
    ctx->team_uid = -1;
    ctx->club_uid = -1;
    if (!is_plausible_ptr(ctx->match_team) || !is_plausible_ptr(ctx->team)) return;

    uint8_t* mt = reinterpret_cast<uint8_t*>(ctx->match_team);
    uint8_t* tb = reinterpret_cast<uint8_t*>(ctx->team);
    // Pre-seed safe defaults in case a nested virtual call faults under VEH
    *reinterpret_cast<int32_t*>(mt + 0x768) = -1;
    mt[0x764] = (tb[0x40] == 1u) ? 1u : 0u;
    *reinterpret_cast<int32_t*>(mt + 0x76C) = -1;

    void* primary_nat = hook_team_get_nation(ctx->team);
    void* fallback_nat = primary_nat ? nullptr : resolve_comp_nation_from_match_team(mt, ctx->match_obj);

    ctx->mode     = match_team_fill_nation_core(mt, tb, primary_nat, fallback_nat);
    ctx->nat_uid  = *reinterpret_cast<const int32_t*>(mt + 0x768);
    ctx->cont_uid = *reinterpret_cast<const int32_t*>(mt + 0x76C);
    if (ctx->mode > 0) {
        ctx->team_uid = call_get_uid(ctx->team);
        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        if (tb[0x40] == 0u && is_plausible_ptr(club)) ctx->club_uid = call_get_uid(club);
    }
}

struct MatchPlNatResolveCtx {
    void* match_team;
    void* team;
    void* out_nat;
    int   mode;
    int32_t team_uid;
};

static void __cdecl match_player_resolve_nation_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<MatchPlNatResolveCtx*>(raw_arg);
    ctx->out_nat  = nullptr;
    ctx->mode     = 2;
    ctx->team_uid = -1;
    if (!is_plausible_ptr(ctx->team)) return;
    void* nat = hook_team_get_nation(ctx->team);
    if (is_plausible_ptr(nat)) {
        ctx->out_nat = nat;
        ctx->mode = 0;
        return;
    }
    ctx->team_uid = call_get_uid(ctx->team);
    void* fb = resolve_comp_nation_from_match_team(ctx->match_team, nullptr);
    if (is_plausible_ptr(fb)) {
        ctx->out_nat = fb;
        ctx->mode = 1;
    }
}

struct MatchPlVirtNatCtx {
    void* match_player;
    int   mode;
    int32_t team_uid;
    int32_t rep_val;
    int32_t cont_uid;
};

static void __cdecl match_player_fill_virtual_nation_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<MatchPlVirtNatCtx*>(raw_arg);
    ctx->mode     = 0;
    ctx->team_uid = -1;
    ctx->rep_val  = 0;
    ctx->cont_uid = -1;
    if (!is_plausible_ptr(ctx->match_player)) return;
    uint8_t* mp = reinterpret_cast<uint8_t*>(ctx->match_player);
    // Pre-seed safe defaults matching vanilla NULL-match_team path
    *reinterpret_cast<int32_t*>(mp + 0x388) = 0;
    *reinterpret_cast<int32_t*>(mp + 0x38C) = -1;

    uint8_t* mt = *reinterpret_cast<uint8_t**>(mp + 0x68);
    if (!is_plausible_ptr(mt)) return;
    void* team = *reinterpret_cast<void* const*>(mt + 0x590);
    if (!is_plausible_ptr(team)) return;

    void* nat = hook_team_get_nation(team);
    if (!is_plausible_ptr(nat)) {
        ctx->team_uid = call_get_uid(team);
        void* fb = resolve_comp_nation_from_match_team(mt, nullptr);
        if (is_plausible_ptr(fb)) {
            nat = fb;
            ctx->mode = 1;
        } else {
            nat = nullptr;
            ctx->mode = 2;
        }
    }
    match_player_fill_virtual_nation_core(mp, nat);
    ctx->rep_val  = *reinterpret_cast<const int32_t*>(mp + 0x388);
    ctx->cont_uid = *reinterpret_cast<const int32_t*>(mp + 0x38C);
}

extern "C" {
void __cdecl match_team_fill_nation_c(void* match_team, void* team, void* match_obj) {
    MatchTeamNatCtx ctx{ match_team, team, match_obj, -1, -1, -1, -1, -1 };
    bool ok = run_guarded_call(&match_team_fill_nation_inner, &ctx);
    if (!ok) {
        uint32_t n = ++g_match_team_nat_guard_hits;
        if (n <= 32u) {
            log_newgame_diag("MATCH_TEAM_NATION_GUARD #%u (0x00637E89): VEH caught fault (mt=%p team=%p match=%p)",
                             static_cast<unsigned>(n), match_team, team, match_obj);
        }
    } else if (ctx.mode > 0) {
        uint32_t n = ++g_match_team_nat_guard_hits;
        if (n <= 32u) {
            log_newgame_diag("MATCH_TEAM_NATION_GUARD #%u (0x00637E89): prevented NULL nation crash! team_uid=%d club_uid=%d fallback=%s -> nat_uid=%d cont_uid=%d",
                             static_cast<unsigned>(n), static_cast<int>(ctx.team_uid), static_cast<int>(ctx.club_uid),
                             ctx.mode == 1 ? "comp_nation" : "none(-1)",
                             static_cast<int>(ctx.nat_uid), static_cast<int>(ctx.cont_uid));
        }
    }
}

void* __cdecl match_player_resolve_nation_c(void* match_team, void* team) {
    MatchPlNatResolveCtx ctx{ match_team, team, nullptr, 2, -1 };
    bool ok = run_guarded_call(&match_player_resolve_nation_inner, &ctx);
    if (!ok || ctx.mode > 0) {
        uint32_t n = ++g_match_pl_nat_guard_hits;
        if (n <= 32u) {
            log_newgame_diag("MATCH_PLAYER_NATION_GUARD #%u (0x0063538A): prevented NULL nation crash! ok=%d team_uid=%d fallback=%s",
                             static_cast<unsigned>(n), ok ? 1 : 0, static_cast<int>(ctx.team_uid),
                             ctx.mode == 1 ? "comp_nation" : "none(skip)");
        }
    }
    return ok ? ctx.out_nat : nullptr;
}

void __cdecl match_player_fill_virtual_nation_c(void* match_player) {
    MatchPlVirtNatCtx ctx{ match_player, 0, -1, 0, -1 };
    bool ok = run_guarded_call(&match_player_fill_virtual_nation_inner, &ctx);
    if (!ok || ctx.mode > 0) {
        uint32_t n = ++g_match_pl_nat_guard_hits;
        if (n <= 32u) {
            log_newgame_diag("MATCH_PLAYER_NATION_GUARD #%u (0x00635546): prevented NULL nation crash! ok=%d team_uid=%d fallback=%s -> rep=%d cont_uid=%d",
                             static_cast<unsigned>(n), ok ? 1 : 0, static_cast<int>(ctx.team_uid),
                             ctx.mode == 1 ? "comp_nation" : "none(0/-1)",
                             static_cast<int>(ctx.rep_val), static_cast<int>(ctx.cont_uid));
        }
    }
}

__attribute__((naked)) void match_team_nation_guard_stub(void) {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "pushl %edi\n\t"
        "pushl %esi\n\t"
        "calll _match_team_fill_nation_c\n\t"
        "addl $12, %esp\n\t"
        "pushl $0x00637EDC\n\t"
        "ret\n\t");
}

__attribute__((naked)) void match_player_real_nat_guard_stub(void) {
    __asm__ volatile(
        "pushl %ecx\n\t"
        "pushl 0x68(%esi)\n\t"
        "calll _match_player_resolve_nation_c\n\t"
        "addl $8, %esp\n\t"
        "testl %eax, %eax\n\t"
        "jz 1f\n\t"
        "pushl $0x0063538F\n\t"
        "ret\n"
        "1:\n\t"
        "pushl $0x006353BA\n\t"
        "ret\n\t");
}

// ============================================================================
// v0.8.1 Fix (2026-12-30 live crash @ EIP=0x0063567D, info1=0x00000011):
// Match Engine Relationship Vtable/Target Safety Guard for ALL 3 sites that
// dereference RELATIONSHIP::target->get_uid() ([ecx]->vtbl[+0x10]):
//   - 0x00635678 (MATCH_PLAYER/MANAGER::init Loop 1 — exact crash site 0x0063567D)
//   - 0x00635759 (MATCH_PLAYER/MANAGER::init Loop 2)
//   - 0x00638485 (MATCH_TEAM::init club relationships)
// If target is NULL, unmapped, or freed back to FM06's SI pool allocator
// (where [target+0x00] == 0x00000001 instead of a valid .rdata vtable),
// self-heals the dangling relationship slot and cleanly skips the entry!
// ============================================================================
static volatile uint32_t g_match_rel_dangling_guard_hits = 0u;

static inline bool match_rel_validate_and_get_uid_pure(void* rel_entry, int32_t* out_uid, bool allow_test_vtbl) {
    if (out_uid) *out_uid = -1;
    if (!rel_entry || !is_plausible_ptr(rel_entry)) return false;
    uint8_t* rb = reinterpret_cast<uint8_t*>(rel_entry);
    void* target = *reinterpret_cast<void**>(rb);
    if (!target || !is_plausible_ptr(target)) {
        *reinterpret_cast<void**>(rb) = nullptr;
        rb[4] = 0u;
        return false;
    }
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(target);
    bool vt_ok = allow_test_vtbl
        ? (vt >= 0x10000u && is_plausible_ptr(reinterpret_cast<const void*>(vt)))
        : (vt >= VA_FM06_VTBL_MIN && vt <= VA_FM06_VTBL_MAX);
    if (!vt_ok) {
        *reinterpret_cast<void**>(rb) = nullptr;
        rb[4] = 0u;
        return false;
    }
    uintptr_t fn10 = *reinterpret_cast<const uintptr_t*>(vt + 0x10u);
    bool fn_ok = allow_test_vtbl
        ? (fn10 >= 0x10000u && is_plausible_ptr(reinterpret_cast<const void*>(fn10)))
        : (fn10 >= VA_FM06_TEXT_MIN && fn10 <= VA_FM06_TEXT_MAX);
    if (!fn_ok) {
        *reinterpret_cast<void**>(rb) = nullptr;
        rb[4] = 0u;
        return false;
    }
    using GetUidFn = int32_t (__thiscall*)(void*);
    int32_t uid = reinterpret_cast<GetUidFn>(fn10)(target);
    if (out_uid) *out_uid = uid;
    return true;
}

struct MatchRelGuardCtx {
    void*    rel_entry;
    uint32_t site_va;
    int32_t  out_uid;
    bool     valid;
    void*    bad_target;
    uintptr_t bad_vt;
    uint8_t  kind;
    uint8_t  rtype;
    uint8_t  rating;
};

static void __cdecl match_rel_guard_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<MatchRelGuardCtx*>(raw_arg);
    ctx->valid = false;
    ctx->out_uid = -1;
    if (!is_plausible_ptr(ctx->rel_entry)) return;
    const uint8_t* rb = reinterpret_cast<const uint8_t*>(ctx->rel_entry);
    ctx->bad_target = *reinterpret_cast<void* const*>(rb);
    ctx->kind       = rb[4];
    ctx->rtype      = rb[5];
    ctx->rating     = rb[6];
    ctx->bad_vt     = is_plausible_ptr(ctx->bad_target)
                        ? *reinterpret_cast<const uintptr_t*>(ctx->bad_target) : 0u;
    ctx->valid = match_rel_validate_and_get_uid_pure(ctx->rel_entry, &ctx->out_uid, false);
}

extern "C" {
int32_t __cdecl match_rel_safe_get_uid_c(void* rel_entry, uint32_t site_va, int32_t* out_valid) {
    MatchRelGuardCtx ctx{ rel_entry, site_va, -1, false, nullptr, 0u, 0u, 0u, 0u };
    bool no_veh = run_guarded_call(&match_rel_guard_inner, &ctx);
    if (no_veh && ctx.valid) {
        if (out_valid) *out_valid = 1;
        return ctx.out_uid;
    }
    if (out_valid) *out_valid = 0;
    uint32_t n = ++g_match_rel_dangling_guard_hits;
    if (n <= 32u) {
        log_newgame_diag("MATCH_REL_DANGLING_GUARD #%u (site=0x%08X): prevented AV on freed/corrupt RELATIONSHIP target=%p vt=0x%08X kind=%u rtype=%u rating=%u veh=%d (self-healed)",
                         static_cast<unsigned>(n), static_cast<unsigned>(site_va),
                         ctx.bad_target, static_cast<unsigned>(ctx.bad_vt),
                         static_cast<unsigned>(ctx.kind), static_cast<unsigned>(ctx.rtype),
                         static_cast<unsigned>(ctx.rating), no_veh ? 0 : 1);
    }
    return -1;
}

__attribute__((naked)) void match_rel_guard_635678_stub(void) {
    __asm__ volatile(
        "subl $4, %esp\n\t"
        "movl %esp, %eax\n\t"
        "pushl %eax\n\t"
        "pushl $0x00635678\n\t"
        "pushl %ebp\n\t"
        "calll _match_rel_safe_get_uid_c\n\t"
        "addl $12, %esp\n\t"
        "popl %edx\n\t"
        "testl %edx, %edx\n\t"
        "jz 1f\n\t"
        "pushl $0x00635680\n\t"
        "ret\n"
        "1:\n\t"
        "pushl $0x00635698\n\t"
        "ret\n\t");
}

__attribute__((naked)) void match_rel_guard_635759_stub(void) {
    __asm__ volatile(
        "subl $4, %esp\n\t"
        "movl %esp, %eax\n\t"
        "pushl %eax\n\t"
        "pushl $0x00635759\n\t"
        "pushl %ebp\n\t"
        "calll _match_rel_safe_get_uid_c\n\t"
        "addl $12, %esp\n\t"
        "popl %edx\n\t"
        "testl %edx, %edx\n\t"
        "jz 1f\n\t"
        "pushl $0x00635761\n\t"
        "ret\n"
        "1:\n\t"
        "pushl $0x00635779\n\t"
        "ret\n\t");
}

__attribute__((naked)) void match_rel_guard_638485_stub(void) {
    __asm__ volatile(
        "subl $4, %esp\n\t"
        "movl %esp, %eax\n\t"
        "pushl %eax\n\t"
        "pushl $0x00638485\n\t"
        "pushl %ebp\n\t"
        "calll _match_rel_safe_get_uid_c\n\t"
        "addl $12, %esp\n\t"
        "popl %edx\n\t"
        "testl %edx, %edx\n\t"
        "jz 1f\n\t"
        "pushl $0x0063848D\n\t"
        "ret\n"
        "1:\n\t"
        "pushl $0x0063849C\n\t"
        "ret\n\t");
}
}

__attribute__((naked)) void match_player_virt_nat_guard_stub(void) {
    __asm__ volatile(
        "pushl %esi\n\t"
        "calll _match_player_fill_virtual_nation_c\n\t"
        "addl $4, %esp\n\t"
        "pushl $0x006355A2\n\t"
        "ret\n\t");
}
}

static bool patch_rel32_call(uintptr_t site, const uint8_t expected[5], void* target_fn) {
    if (!verify_bytes(site, expected, 5u)) return false;
    uint8_t pat[5] = { 0xE8, 0, 0, 0, 0 };
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(target_fn) - (site + 5u));
    memcpy(pat + 1, &rel, 4);
    return patch_code_bytes(site, pat, 5u);
}

static void install_extinct_club_and_match_nation_guards() {
    if (getenv("FM2006_NO_EXTINCT_MATCH_GUARD") != nullptr) {
        log_newgame_diag("Extinct-club & Match Engine nation guards v45 disabled via FM2006_NO_EXTINCT_MATCH_GUARD");
        return;
    }
    // Layer 1A: 0x00AA7C90 MIN_DIV_TEAMS::retain_club_uid
    static const uint8_t exp_retain[7] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xF8, 0xFF };
    g_orig_retain_club_uid = reinterpret_cast<RetainClubUidFn>(
        install_hook(0x00AA7C90u, exp_retain, sizeof(exp_retain),
                     reinterpret_cast<void*>(&hook_retain_club_uid), true));

    // Layer 1B: 0x00BAFB1A IRE_LEAGUE_CUP shuffle -> null extinct/nationless clubs before native 0x00BAFB23 backfill
    static const uint8_t exp_ire[5] = { 0xE8, 0x01, 0x06, 0xF8, 0xFF };
    bool ire_ok = patch_rel32_call(0x00BAFB1Au, exp_ire,
                                   reinterpret_cast<void*>(&hook_ire_league_cup_shuffle_and_strip_extinct));

    // Layer 1C: 0x00B98F8F WAL_CUP Merthyr Tydfil (684) lookup -> return NULL if extinct
    static const uint8_t exp_wal[5] = { 0xE8, 0xAC, 0x94, 0x9E, 0xFF };
    bool wal_ok = patch_rel32_call(0x00B98F8Fu, exp_wal,
                                   reinterpret_cast<void*>(&hook_wal_cup_find_live_team_by_uid));

    // Layer 1D: 0x00BBA0B8 BRA_STATE_SANTA -> strip extinct clubs from [comp+0x1C4] before 0x00BB7430
    static const uint8_t exp_bra[5] = { 0xE8, 0x73, 0xD3, 0xFF, 0xFF };
    bool bra_ok = patch_rel32_call(0x00BBA0B8u, exp_bra,
                                   reinterpret_cast<void*>(&hook_bra_santa_strip_extinct_and_setup));

    // Layer 1E: 0x00AC6F70 collect_sec_div_teams -> backfill Brazilian state championships up to native team count
    static const uint8_t exp_sec_collect[8] = { 0x83, 0xEC, 0x08, 0xA1, 0x84, 0xAA, 0x4E, 0x01 };
    g_orig_collect_sec_div_teams = reinterpret_cast<CollectSecDivTeamsFn>(
        install_hook(0x00AC6F70u, exp_sec_collect, sizeof(exp_sec_collect),
                     reinterpret_cast<void*>(&hook_collect_sec_div_teams), true));
    bool bra_sec_ok = (g_orig_collect_sec_div_teams != nullptr);

    // Layer 1F: 0x00BB748D BRA_STATE_SANTA NULL-deref guard (defends 0x00BB7490 even if < 12 teams exist)
    static const uint8_t exp_santa_el[5] = { 0xFF, 0x50, 0x28, 0x8B, 0x10 };
    uint8_t pat_santa_el[5] = { 0xE9, 0, 0, 0, 0 };
    int32_t rel_santa_el = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&bra_santa_elem_guard_stub) - (0x00BB748Du + 5u));
    memcpy(pat_santa_el + 1, &rel_santa_el, 4);
    bool bra_null_ok = verify_bytes(0x00BB748Du, exp_santa_el, sizeof(exp_santa_el)) &&
                       patch_code_bytes(0x00BB748Du, pat_santa_el, sizeof(pat_santa_el));

    // Layer 2A: 0x00637E89 -> 0x00637EDC (MATCH_TEAM::setup)
    static const uint8_t exp_mt_call[5] = { 0xE8, 0x52, 0x0E, 0x3E, 0x00 };
    static const uint8_t exp_mt_res[5]  = { 0x8B, 0x47, 0x10, 0x55, 0x68 };
    uint8_t pat_mt[5] = { 0xE9, 0, 0, 0, 0 };
    int32_t rel_mt = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&match_team_nation_guard_stub) - (0x00637E89u + 5u));
    memcpy(pat_mt + 1, &rel_mt, 4);
    bool mt_ok = verify_bytes(0x00637E89u, exp_mt_call, sizeof(exp_mt_call)) &&
                 verify_bytes(0x00637EDCu, exp_mt_res,  sizeof(exp_mt_res)) &&
                 patch_code_bytes(0x00637E89u, pat_mt, sizeof(pat_mt));

    // Layer 2B: 0x0063538A -> 0x0063538F / 0x006353BA (MATCH_PLAYER::setup_person real-player branch)
    static const uint8_t exp_mp1[12] = { 0xE8, 0x51, 0x39, 0x3E, 0x00, 0x80, 0xB8, 0xDC, 0x00, 0x00, 0x00, 0x00 };
    uint8_t pat_mp1[5] = { 0xE9, 0, 0, 0, 0 };
    int32_t rel_mp1 = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&match_player_real_nat_guard_stub) - (0x0063538Au + 5u));
    memcpy(pat_mp1 + 1, &rel_mp1, 4);
    bool mp1_ok = verify_bytes(0x0063538Au, exp_mp1, sizeof(exp_mp1)) &&
                  patch_code_bytes(0x0063538Au, pat_mp1, sizeof(pat_mp1));

    // Layer 2C: 0x00635546 -> 0x006355A2 (MATCH_PLAYER::setup_person virtual-player branch, crash @ 0x00635553)
    static const uint8_t exp_mp2[8]     = { 0x74, 0x14, 0x8B, 0x88, 0x90, 0x05, 0x00, 0x00 };
    static const uint8_t exp_mp2_res[6] = { 0x89, 0x9E, 0x94, 0x03, 0x00, 0x00 };
    uint8_t pat_mp2[8] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90 };
    int32_t rel_mp2 = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&match_player_virt_nat_guard_stub) - (0x00635546u + 5u));
    memcpy(pat_mp2 + 1, &rel_mp2, 4);
    bool mp2_ok = verify_bytes(0x00635546u, exp_mp2, sizeof(exp_mp2)) &&
                  verify_bytes(0x006355A2u, exp_mp2_res, sizeof(exp_mp2_res)) &&
                  patch_code_bytes(0x00635546u, pat_mp2, sizeof(pat_mp2));

    int ok_cnt = (g_orig_retain_club_uid ? 1 : 0) + (ire_ok ? 1 : 0) + (wal_ok ? 1 : 0) + (bra_ok ? 1 : 0) +
                 (bra_sec_ok ? 1 : 0) + (bra_null_ok ? 1 : 0) +
                 (mt_ok ? 1 : 0) + (mp1_ok ? 1 : 0) + (mp2_ok ? 1 : 0);

    // Layer 2D: Match Engine Relationship Dangling-Target Guards (0x00635678, 0x00635759, 0x00638485)
    static const uint8_t exp_rel1[8] = { 0x8B, 0x4D, 0x00, 0x8B, 0x01, 0xFF, 0x50, 0x10 };
    static const uint8_t exp_rel2[8] = { 0x8B, 0x4D, 0x00, 0x8B, 0x11, 0xFF, 0x52, 0x10 };
    static const uint8_t exp_rel3[8] = { 0x8B, 0x4D, 0x00, 0x8B, 0x01, 0xFF, 0x50, 0x10 };
    auto patch_jmp8 = [](uintptr_t site, const uint8_t exp[8], void* stub) -> bool {
        if (!verify_bytes(site, exp, 8u)) return false;
        uint8_t pat[8] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90 };
        int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (site + 5u));
        memcpy(pat + 1, &rel, 4);
        return patch_code_bytes(site, pat, 8u);
    };
    bool rel1_ok = patch_jmp8(0x00635678u, exp_rel1, reinterpret_cast<void*>(&match_rel_guard_635678_stub));
    bool rel2_ok = patch_jmp8(0x00635759u, exp_rel2, reinterpret_cast<void*>(&match_rel_guard_635759_stub));
    bool rel3_ok = patch_jmp8(0x00638485u, exp_rel3, reinterpret_cast<void*>(&match_rel_guard_638485_stub));
    int rel_ok_cnt = (rel1_ok ? 1 : 0) + (rel2_ok ? 1 : 0) + (rel3_ok ? 1 : 0);

    if (ok_cnt == 9 && rel_ok_cnt == 3) {
        log_newgame_diag("Extinct-club & Match Engine nation+rel guards v47 installed (12/12: retain=0x00AA7C90 ire=0x00BAFB1A wal=0x00B98F8F bra=0x00BBA0B8 sec=0x00AC6F70 santa_null=0x00BB748D mt=0x00637E89 mp1=0x0063538A mp2=0x00635546 rel=0x00635678/0x00635759/0x00638485)");
    } else {
        log_gfx_error("Extinct-club & Match Engine guards v47 partial (%d/9 nat, %d/3 rel: rel1=%d rel2=%d rel3=%d)",
                      ok_cnt, rel_ok_cnt, rel1_ok ? 1 : 0, rel2_ok ? 1 : 0, rel3_ok ? 1 : 0);
    }
}

static void install_continental_seeder_null_team_guards() {
    static const uint8_t exp1[8] = { 0x38, 0x5E, 0x6C, 0x7E, 0x0E, 0x8B, 0x46, 0x64 };
    static const uint8_t pat1[2] = { 0x7E, 0x47 };
    static const uint8_t exp2[8] = { 0x80, 0x78, 0x6C, 0x00, 0x7E, 0x10, 0x8B, 0x50 };
    static const uint8_t pat2[2] = { 0x7E, 0x62 };
    static const uint8_t exp3[8] = { 0x80, 0x78, 0x6C, 0x00, 0x7E, 0x0F, 0x8B, 0x50 };
    static const uint8_t pat3[2] = { 0x7E, 0x5C };

    int ok = 0;
    if (verify_bytes(0x00B6636Cu, exp1, sizeof(exp1)) && patch_code_bytes(0x00B6636Fu, pat1, sizeof(pat1))) ++ok;
    if (verify_bytes(0x00B69A47u, exp2, sizeof(exp2)) && patch_code_bytes(0x00B69A4Bu, pat2, sizeof(pat2))) ++ok;
    if (verify_bytes(0x00C1F4B5u, exp3, sizeof(exp3)) && patch_code_bytes(0x00C1F4B9u, pat3, sizeof(pat3))) ++ok;
    log_newgame_diag("seeder_null_team_guards: patched=%d/3 (0x00B6636F, 0x00B69A4B, 0x00C1F4B9)", ok);
}

// Step 1 (206-League Stale-Club Diagnostic Scan) + Step 3 (Protected 1-for-1 Swap for EXT & Ukraine Persha Liha)
// Runs BEFORE zombie_retire so pre-retirement squad age & birth_year <= 1981 counts are 100% intact!
static void __cdecl scan_and_clean_stale_clubs_inner(void* raw_db) {
    if (!is_plausible_ptr(raw_db)) return;
    DWORD t0 = GetTickCount();

    g_stale_scan_divs_checked  = 0;
    g_stale_scan_flagged_total = 0;
    g_stale_scan_divs_flagged  = 0;
    g_stale_swaps_done_total   = 0;
    g_stale_swaps_unfilled     = 0;
    g_stale_audit_swap_cnt     = 0;
    g_stale_audit_div_cnt      = 0;

    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    uint8_t* db      = reinterpret_cast<uint8_t*>(raw_db);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db + 0x34);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr) || !is_plausible_ptr(team_db->arr->data) ||
        !is_plausible_ptr(comp_db) || !is_plausible_ptr(pers_db) || !is_plausible_ptr(pers_db->arr) ||
        !is_plausible_ptr(pers_db->arr->data)) {
        return;
    }

    StepArray* tarr = team_db->arr;
    int32_t t_cnt = tarr->count;
    if (t_cnt <= 0 || t_cnt > 500000) return;

    // 1. Pre-retirement Squad Age Census across ALL teams in O(N_people * log N_teams)
    //    Uses an exact sorted TEAM* -> team_idx map built directly from TEAM_DB (never assumes [team+0x10] == rid,
    //    because TEAM::TEAM() @ 0x00A223F1 stores multiple-inheritance vtable #4 0x010EDF14 at [team+0x10]!).
    struct TeamAgeStats {
        uint16_t tot;
        uint32_t sum_age;
        uint16_t le81;
        uint16_t le82;
        uint16_t ge85;
    };
    TeamAgeStats* tstats = reinterpret_cast<TeamAgeStats*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, static_cast<size_t>(t_cnt) * sizeof(TeamAgeStats)));
    TeamPtrSlot* ptr_map = reinterpret_cast<TeamPtrSlot*>(
        HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(t_cnt) * sizeof(TeamPtrSlot)));
    if (!tstats || !ptr_map) {
        if (tstats)  HeapFree(GetProcessHeap(), 0, tstats);
        if (ptr_map) HeapFree(GetProcessHeap(), 0, ptr_map);
        return;
    }

    int32_t ptr_cnt = 0;
    for (int32_t i = 0; i < t_cnt; ++i) {
        void* tm = get_array_elem(tarr, i);
        if (is_plausible_ptr(tm)) {
            ptr_map[ptr_cnt].ptr = reinterpret_cast<uintptr_t>(tm);
            ptr_map[ptr_cnt].idx = i;
            ++ptr_cnt;
        }
    }
    sort_team_ptr_slots(ptr_map, ptr_cnt);

    uint32_t census_players_mapped = 0;
    uint32_t census_teams_populated = 0;
    StepArray* parr = pers_db->arr;
    int32_t p_cnt = parr->count;
    for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
        void* person = get_array_elem(parr, rid);
        if (!is_plausible_ptr(person)) continue;
        void** vt = *reinterpret_cast<void***>(person);
        if (!is_plausible_ptr(vt)) continue;

        void* pl_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x26C / 4])(person);
        void* pl_base = reinterpret_cast<PersonGetPtrFn>(vt[0x278 / 4])(person);
        if (!pl_sub || !pl_base) continue;

        void* cl_team = reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person);
        if (!is_plausible_ptr(cl_team)) continue;

        int32_t trid = find_team_ptr_idx(ptr_map, ptr_cnt, cl_team);
        if (trid < 0 || trid >= t_cnt) continue;

        uint16_t dob_yr = 0u;
        const uint8_t* dob_obj = reinterpret_cast<const uint8_t*>(
            reinterpret_cast<PersonGetPtrFn>(vt[0x0AC / 4])(person));
        if (is_plausible_ptr(dob_obj)) {
            dob_yr = *reinterpret_cast<const uint16_t*>(dob_obj + 6);
        }
        if (dob_yr <= 1900u || dob_yr > 2020u) continue;

        TeamAgeStats& st = tstats[trid];
        if (st.tot == 0u) ++census_teams_populated;
        if (st.tot < 500u) {
            st.tot     += 1u;
            const uint16_t sy = era_start_year();
            st.sum_age += static_cast<uint32_t>((sy > dob_yr) ? (sy - dob_yr) : 0u);
            if (dob_yr <= static_cast<uint16_t>(sy - 43u)) st.le81 += 1u;
            if (dob_yr <= static_cast<uint16_t>(sy - 42u)) st.le82 += 1u;
            if (dob_yr >= 1985u) st.ge85 += 1u;
            ++census_players_mapped;
        }
    }
    HeapFree(GetProcessHeap(), 0, ptr_map);

    // 2. Build per-stock-nation max_playable_lvl from captured VA_RGS_ADD_DIV (0x00AD0050) calls
    struct NatMaxLvl { uint32_t nat_uid; int16_t max_lvl; };
    NatMaxLvl nat_lvls[128] = {};
    uint32_t nat_lvl_cnt = 0;

    auto update_nat_max_lvl = [&](uint32_t nuid, int16_t lv) {
        if (nuid == 0u || lv < 0) return;
        for (uint32_t i = 0; i < nat_lvl_cnt; ++i) {
            if (nat_lvls[i].nat_uid == nuid) {
                if (lv > nat_lvls[i].max_lvl) nat_lvls[i].max_lvl = lv;
                return;
            }
        }
        if (nat_lvl_cnt < 128u) {
            nat_lvls[nat_lvl_cnt++] = { nuid, lv };
        }
    };
    auto get_nat_max_lvl = [&](uint32_t nuid) -> int16_t {
        for (uint32_t i = 0; i < nat_lvl_cnt; ++i) {
            if (nat_lvls[i].nat_uid == nuid) return nat_lvls[i].max_lvl;
        }
        return -1;
    };

    for (uint32_t i = 0; i < g_rgs_playable_call_cnt; ++i) {
        void* dc = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(g_rgs_playable_calls[i].div_uid));
        if (!is_plausible_ptr(dc)) continue;
        uint8_t* dcb = reinterpret_cast<uint8_t*>(dc);
        void* dnat = *reinterpret_cast<void**>(dcb + 0x58);
        if (!is_plausible_ptr(dnat)) continue;
        uint32_t nuid = static_cast<uint32_t>(call_get_uid(dnat));
        if (!is_stock_nation_uid(nuid)) continue;
        uint8_t clv = fm_read_comp_div_level_0based(dc);
        int16_t lv = (clv < 50u) ? static_cast<int16_t>(clv) : static_cast<int16_t>(g_rgs_playable_calls[i].arg_lvl);
        update_nat_max_lvl(nuid, lv);
    }

    // 3. Collect all divisions present in TEAM_DB
    struct DivBucket {
        void*    div_ptr;
        uint32_t div_uid;
        uint32_t nat_uid;
        void*    nat_ptr;
        uint8_t  comp_lvl;
        bool     is_stock_nat;
        bool     is_playable;
        uint16_t team_cnt;
    };
    static constexpr uint32_t MAX_DIV_BUCKETS = 1536u;
    DivBucket* buckets = reinterpret_cast<DivBucket*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, MAX_DIV_BUCKETS * sizeof(DivBucket)));
    if (!buckets) {
        HeapFree(GetProcessHeap(), 0, tstats);
        return;
    }
    uint32_t n_buckets = 0;

    for (int32_t i = 0; i < t_cnt; ++i) {
        uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(tb) || tb[0x40] != 0) continue;
        void* div = *reinterpret_cast<void**>(tb + 0x54);
        if (!is_plausible_ptr(div)) continue;

        DivBucket* bk = nullptr;
        for (uint32_t b = 0; b < n_buckets; ++b) {
            if (buckets[b].div_ptr == div) { bk = &buckets[b]; break; }
        }
        if (!bk) {
            if (n_buckets >= MAX_DIV_BUCKETS) continue;
            bk = &buckets[n_buckets++];
            bk->div_ptr  = div;
            bk->div_uid  = static_cast<uint32_t>(call_get_uid(div));
            bk->comp_lvl = fm_read_comp_div_level_0based(div);
            void* dnat   = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(div) + 0x58);
            if (!is_plausible_ptr(dnat)) {
                void* cl = *reinterpret_cast<void**>(tb + 0x38);
                if (is_plausible_ptr(cl)) {
                    dnat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(cl) + 0xDC);
                }
            }
            bk->nat_ptr      = is_plausible_ptr(dnat) ? dnat : nullptr;
            bk->nat_uid      = bk->nat_ptr ? static_cast<uint32_t>(call_get_uid(bk->nat_ptr)) : 0u;
            bk->is_stock_nat = is_stock_nation_uid(bk->nat_uid);
        }
        if (bk->team_cnt < 65000u) ++bk->team_cnt;
    }

    auto is_div_ptr_playable = [&](void* div) -> bool {
        if (!is_plausible_ptr(div)) return false;
        for (uint32_t b = 0; b < n_buckets; ++b) {
            if (buckets[b].div_ptr == div) return buckets[b].is_playable;
        }
        uint32_t duid = static_cast<uint32_t>(call_get_uid(div));
        return is_active_world_div_uid(duid) || is_rgs_registered_div_uid(duid);
    };

    for (uint32_t b = 0; b < n_buckets; ++b) {
        DivBucket& bk = buckets[b];
        if (is_active_world_div_uid(bk.div_uid) || bk.div_uid == 18u || bk.div_uid == 47u) {
            bk.is_playable = true;
        } else if (bk.is_stock_nat) {
            int16_t mlv = get_nat_max_lvl(bk.nat_uid);
            bool in_rgs = is_rgs_registered_div_uid(bk.div_uid);
            bool in_lvl = (mlv >= 0 && bk.comp_lvl <= static_cast<uint8_t>(mlv) &&
                           bk.team_cnt >= 4u && bk.team_cnt <= 36u);
            bk.is_playable = (in_rgs || in_lvl);
        } else {
            bk.is_playable = false;
        }
    }

    // Sort buckets by (comp_lvl ASC, div_uid ASC) so D1 is processed before D2, then D3...
    for (uint32_t i = 1; i < n_buckets; ++i) {
        DivBucket key = buckets[i];
        int32_t j = static_cast<int32_t>(i) - 1;
        while (j >= 0 && (buckets[j].comp_lvl > key.comp_lvl ||
                          (buckets[j].comp_lvl == key.comp_lvl && buckets[j].div_uid > key.div_uid))) {
            buckets[j + 1] = buckets[j];
            --j;
        }
        buckets[j + 1] = key;
    }

    // 4. Step 1 (Diagnostic Scan across ALL 206 playable leagues) + Step 3 (Protected 1-for-1 Swap)
    auto club_is_special = reinterpret_cast<ClubIsSpecialFn>(VA_CLUB_IS_SPECIAL);

    struct SwapTeamSlot {
        uint8_t* tb;
        void*    club;
        uint32_t club_uid;
        int16_t  rep;
        bool     is_main;
        bool     is_ext;
        bool     need_swap;
        TeamAgeStats st;
        char     name[64];
    };
    struct ModernCand {
        uint8_t* tb;
        void*    club;
        uint32_t club_uid;
        int16_t  rep;
        uint16_t ge85;
        uint16_t tot;
        float    avg;
        char     name[64];
    };

    ModernCand* pool = reinterpret_cast<ModernCand*>(
        HeapAlloc(GetProcessHeap(), 0, 256u * sizeof(ModernCand)));

    for (uint32_t b = 0; b < n_buckets; ++b) {
        DivBucket& bk = buckets[b];
        if (!bk.is_playable || bk.team_cnt < 4u || bk.team_cnt > 40u) continue;
        ++g_stale_scan_divs_checked;

        SwapTeamSlot slots[48];
        int n_slots = 0;
        uint16_t div_flagged = 0, div_stale50 = 0, div_ext = 0;
        bool any_swap_needed = false;

        for (int32_t i = 0; i < t_cnt && n_slots < 48; ++i) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tb) || tb[0x40] != 0) continue;
            if (*reinterpret_cast<void**>(tb + 0x54) != bk.div_ptr) continue;
            void* club = *reinterpret_cast<void**>(tb + 0x38);
            if (!is_plausible_ptr(club)) continue;

            SwapTeamSlot& sl = slots[n_slots++];
            sl.tb       = tb;
            sl.club     = club;
            sl.club_uid = static_cast<uint32_t>(call_get_uid(club));
            sl.rep      = *reinterpret_cast<int16_t*>(tb + 0x6C);
            sl.is_main  = (*reinterpret_cast<int32_t*>(tb + 0x3C) == 0);
            sl.is_ext   = is_ext_club_obj(club);
            sl.st       = tstats[i];
            sl.name[0]  = '\0';
            read_club_best_name(club, sl.name, sizeof(sl.name));
            if (!sl.name[0]) snprintf(sl.name, sizeof(sl.name), "Club_%u", sl.club_uid);

            bool diag_hit = is_club_diag_stale_age(sl.st.tot, static_cast<int>(sl.st.sum_age),
                                                   sl.st.le82, sl.is_ext);
            bool stale50  = (sl.st.tot >= 3u && sl.st.le81 * 2u >= sl.st.tot);
            sl.need_swap  = should_auto_swap_stale_club(bk.nat_uid, bk.div_uid, sl.club_uid,
                                                        sl.st.tot, static_cast<int>(sl.st.sum_age),
                                                        sl.st.le81, sl.st.le82, sl.is_ext);
            if (diag_hit) ++div_flagged;
            if (stale50)  ++div_stale50;
            if (sl.is_ext) ++div_ext;
            if (sl.need_swap) any_swap_needed = true;
        }

        if (div_flagged == 0u && !any_swap_needed) continue;

        char nat_nm[64] = {0}, div_nm[64] = {0};
        read_nation_best_name(bk.nat_ptr, nat_nm, sizeof(nat_nm));
        read_comp_best_name(bk.div_ptr, div_nm, sizeof(div_nm));
        if (!nat_nm[0]) snprintf(nat_nm, sizeof(nat_nm), "Nat_%u", bk.nat_uid);
        if (!div_nm[0]) snprintf(div_nm, sizeof(div_nm), "Div_%u", bk.div_uid);

        if (div_flagged > 0u) {
            ++g_stale_scan_divs_flagged;
            g_stale_scan_flagged_total += div_flagged;
            if (g_stale_audit_div_cnt < MAX_STALE_AUDIT_DIVS) {
                StaleAuditDivSummary& ds = g_stale_audit_divs[g_stale_audit_div_cnt++];
                ds.nat_uid     = bk.nat_uid;
                ds.div_uid     = bk.div_uid;
                ds.teams_cnt   = static_cast<uint16_t>(n_slots);
                ds.flagged_cnt = div_flagged;
                ds.stale50_cnt = div_stale50;
                ds.ext_cnt     = div_ext;
                snprintf(ds.nat_name, sizeof(ds.nat_name), "%s", nat_nm);
                snprintf(ds.div_name, sizeof(ds.div_name), "%s", div_nm);
            }
            for (int k = 0; k < n_slots; ++k) {
                const SwapTeamSlot& sl = slots[k];
                if (!is_club_diag_stale_age(sl.st.tot, static_cast<int>(sl.st.sum_age), sl.st.le82, sl.is_ext)) {
                    continue;
                }
                float avg = (sl.st.tot > 0u) ? (static_cast<float>(sl.st.sum_age) / static_cast<float>(sl.st.tot)) : 0.0f;
                log_newgame_diag(
                    "[stale_scan] Nation=%s (uid=%u) Div=%s (uid=%u, %dt) Club=%s (uid=%u, rep=%d, sq=%u, avg_age=%.1f, le82=%u/%u, le81=%u/%u, ext=%d%s)",
                    nat_nm, bk.nat_uid, div_nm, bk.div_uid, n_slots,
                    sl.name, sl.club_uid, static_cast<int>(sl.rep), static_cast<unsigned>(sl.st.tot),
                    avg, static_cast<unsigned>(sl.st.le82), static_cast<unsigned>(sl.st.tot),
                    static_cast<unsigned>(sl.st.le81), static_cast<unsigned>(sl.st.tot),
                    sl.is_ext ? 1 : 0, sl.is_main ? "" : ", B-TEAM");
            }
        }

        if (!any_swap_needed || !pool || bk.nat_uid == 771u) continue;

        // Collect live modern replacement candidates strictly from the SAME nation's inactive pool
        int n_pool = 0;
        for (int32_t i = 0; i < t_cnt && n_pool < 256; ++i) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tb) || tb[0x40] != 0) continue;
            if (*reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue; // main first team only

            void* club = *reinterpret_cast<void**>(tb + 0x38);
            if (!is_plausible_ptr(club) || club_is_special(club)) continue;
            void* cnat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club) + 0xDC);
            if (!is_plausible_ptr(cnat) || static_cast<uint32_t>(call_get_uid(cnat)) != bk.nat_uid) continue;

            if (is_ext_club_obj(club)) continue;

            void* cdiv = *reinterpret_cast<void**>(tb + 0x54);
            if (is_plausible_ptr(cdiv)) {
                if (cdiv == bk.div_ptr || is_div_ptr_playable(cdiv)) continue;
                void* cdnat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(cdiv) + 0x58);
                if (is_plausible_ptr(cdnat)) {
                    uint32_t cdnu = static_cast<uint32_t>(call_get_uid(cdnat));
                    if (cdnu != 0u && cdnu != bk.nat_uid) continue;
                }
            }

            char cname[64] = {0}, rbase[64] = {0};
            read_club_best_name(club, cname, sizeof(cname));
            if (!cname[0]) continue;
            int rkind = parse_reserve_club_name_utf8(cname, rbase, sizeof(rbase));
            bool is_res = (rkind != 0);

            const TeamAgeStats& cst = tstats[i];
            if (!is_modern_replacement_candidate(cst.tot, static_cast<int>(cst.sum_age),
                                                 cst.le81, cst.ge85, false, is_res)) {
                continue;
            }

            // Avoid duplicate club ptr in pool
            bool dup = false;
            for (int p = 0; p < n_pool; ++p) {
                if (pool[p].club == club) { dup = true; break; }
            }
            if (dup) continue;

            ModernCand& mc = pool[n_pool++];
            mc.tb       = tb;
            mc.club     = club;
            mc.club_uid = static_cast<uint32_t>(call_get_uid(club));
            mc.rep      = *reinterpret_cast<int16_t*>(tb + 0x6C);
            mc.ge85     = cst.ge85;
            mc.tot      = cst.tot;
            mc.avg      = (cst.tot > 0u) ? (static_cast<float>(cst.sum_age) / static_cast<float>(cst.tot)) : 0.0f;
            snprintf(mc.name, sizeof(mc.name), "%s", cname);
        }

        // Sort pool by (rep DESC, ge85 DESC, club_uid ASC)
        for (int i = 1; i < n_pool; ++i) {
            ModernCand key = pool[i];
            int j = i - 1;
            while (j >= 0) {
                bool better = false;
                if (pool[j].rep != key.rep)        better = (pool[j].rep < key.rep);
                else if (pool[j].ge85 != key.ge85) better = (pool[j].ge85 < key.ge85);
                else                               better = (pool[j].club_uid > key.club_uid);
                if (!better) break;
                pool[j + 1] = pool[j];
                --j;
            }
            pool[j + 1] = key;
        }

        // Track active club names that remain in bk.div_ptr to prevent duplicate club names (e.g. two Karpaty)
        char kept_names[64][64];
        int  n_kept_names = 0;
        for (int k = 0; k < n_slots && n_kept_names < 64; ++k) {
            if (!slots[k].need_swap) {
                snprintf(kept_names[n_kept_names++], sizeof(kept_names[0]), "%s", slots[k].name);
            }
        }

        // Prioritize explicit EXT clubs first, then oldest avg_age descending, so top replacements go to worst ghosts
        int swap_order[48];
        int n_swap_order = 0;
        for (int k = 0; k < n_slots; ++k) {
            if (slots[k].need_swap) swap_order[n_swap_order++] = k;
        }
        for (int i = 1; i < n_swap_order; ++i) {
            int key_idx = swap_order[i];
            const SwapTeamSlot& ks = slots[key_idx];
            float k_avg = (ks.st.tot > 0u) ? (static_cast<float>(ks.st.sum_age) / static_cast<float>(ks.st.tot)) : 0.0f;
            int j = i - 1;
            while (j >= 0) {
                const SwapTeamSlot& js = slots[swap_order[j]];
                float j_avg = (js.st.tot > 0u) ? (static_cast<float>(js.st.sum_age) / static_cast<float>(js.st.tot)) : 0.0f;
                bool key_before = (ks.is_ext != js.is_ext) ? ks.is_ext : (k_avg > j_avg);
                if (!key_before) break;
                swap_order[j + 1] = swap_order[j];
                --j;
            }
            swap_order[j + 1] = key_idx;
        }

        bool pool_used[256] = {};
        int swapped_in_div = 0;
        for (int oi = 0; oi < n_swap_order; ++oi) {
            SwapTeamSlot& sl = slots[swap_order[oi]];

            int pick = -1;
            for (int p = 0; p < n_pool; ++p) {
                if (pool_used[p]) continue;
                bool name_clash = false;
                for (int m = 0; m < n_kept_names; ++m) {
                    if (ascii_ieq(pool[p].name, kept_names[m])) { name_clash = true; break; }
                }
                if (name_clash) continue;
                pick = p;
                break;
            }

            if (pick < 0) {
                ++g_stale_swaps_unfilled;
                log_newgame_diag("[stale_club_keep_for_count] Nation=%s Div=%s Club=%s (uid=%u): no modern inactive replacement; kept to preserve teams_count=%d",
                                 nat_nm, div_nm, sl.name, sl.club_uid, n_slots);
                continue;
            }

            pool_used[pick] = true;
            const ModernCand& mc = pool[pick];
            if (n_kept_names < 64) {
                snprintf(kept_names[n_kept_names++], sizeof(kept_names[0]), "%s", mc.name);
            }

            // Strict 1-for-1 atomic swap inside bk.div_ptr (preserves teams_count 100%!)
            *reinterpret_cast<void**>(mc.tb + 0x54) = bk.div_ptr; // division = active div
            *reinterpret_cast<void**>(mc.tb + 0x5C) = nullptr;    // last_division = nullptr
            *reinterpret_cast<int8_t*>(mc.tb + 0x60) = 0;         // last_position = 0

            *reinterpret_cast<void**>(sl.tb + 0x54) = nullptr;    // detach old club from active div
            *reinterpret_cast<int16_t*>(sl.tb + 0x6C) = 0;        // rep = 0
            // CRITICAL B-TEAM PROTECTION: ONLY mark old_club as EXT when detaching its MAIN first team (team_type==0)!
            if (sl.is_main) {
                reinterpret_cast<uint8_t*>(sl.club)[0xEC] |= 0x20u;
            }

            float out_avg = (sl.st.tot > 0u) ? (static_cast<float>(sl.st.sum_age) / static_cast<float>(sl.st.tot)) : 0.0f;
            log_newgame_diag(
                "[stale_club_swap] Nation=%s (uid=%u) Div=%s (uid=%u) out=%s (uid=%u, avg=%.1f, le81=%u/%u%s%s) -> in=%s (uid=%u, rep=%d, avg=%.1f, sq=%u)",
                nat_nm, bk.nat_uid, div_nm, bk.div_uid,
                sl.name, sl.club_uid, out_avg, static_cast<unsigned>(sl.st.le81), static_cast<unsigned>(sl.st.tot),
                sl.is_ext ? ", EXT" : "", sl.is_main ? "" : ", B-TEAM",
                mc.name, mc.club_uid, static_cast<int>(mc.rep), mc.avg, static_cast<unsigned>(mc.tot));

            if (g_stale_audit_swap_cnt < MAX_STALE_AUDIT_SWAPS) {
                StaleAuditSwapRec& ar = g_stale_audit_swaps[g_stale_audit_swap_cnt++];
                ar.nat_uid      = bk.nat_uid;
                ar.div_uid      = bk.div_uid;
                ar.out_uid      = sl.club_uid;
                ar.in_uid       = mc.club_uid;
                ar.in_rep       = mc.rep;
                ar.out_avg      = out_avg;
                ar.in_avg       = mc.avg;
                ar.out_le81     = sl.st.le81;
                ar.out_sq       = sl.st.tot;
                ar.in_sq        = mc.tot;
                ar.out_is_bteam = sl.is_main ? 0u : 1u;
                ar.out_is_ext   = sl.is_ext ? 1u : 0u;
                snprintf(ar.nat_name, sizeof(ar.nat_name), "%s", nat_nm);
                snprintf(ar.div_name, sizeof(ar.div_name), "%s", div_nm);
                snprintf(ar.out_name, sizeof(ar.out_name), "%s", sl.name);
                snprintf(ar.in_name,  sizeof(ar.in_name),  "%s", mc.name);
            }
            ++g_stale_swaps_done_total;
            ++swapped_in_div;
        }

        // Verify strict teams_count invariant after swaps
        if (swapped_in_div > 0) {
            int after_cnt = 0;
            for (int32_t i = 0; i < t_cnt; ++i) {
                uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
                if (is_plausible_ptr(tb) && tb[0x40] == 0 && *reinterpret_cast<void**>(tb + 0x54) == bk.div_ptr) {
                    ++after_cnt;
                }
            }
            log_newgame_diag("[stale_club_swap_verify] %s | %s (uid=%u): swaps=%d teams_before=%d teams_after=%d (%s)",
                             nat_nm, div_nm, bk.div_uid, swapped_in_div, n_slots, after_cnt,
                             (after_cnt == n_slots) ? "EXACT_MATCH" : "MISMATCH!");
        }
    }

    if (pool) HeapFree(GetProcessHeap(), 0, pool);
    HeapFree(GetProcessHeap(), 0, buckets);
    HeapFree(GetProcessHeap(), 0, tstats);

    DWORD dt_ms = GetTickCount() - t0;
    log_newgame_diag(
        "stale_club_audit SUMMARY (%lums): players_mapped=%u teams_populated=%u | playable_divs_scanned=%u | "
        "divs_with_old_clubs=%u | total_clubs_flagged=%u | swaps_executed=%u (EXT + whitelisted 2005 ghosts/divs + Ukraine; Germany untouched) | swaps_unfilled=%u",
        static_cast<unsigned long>(dt_ms), census_players_mapped, census_teams_populated,
        g_stale_scan_divs_checked, g_stale_scan_divs_flagged,
        g_stale_scan_flagged_total, g_stale_swaps_done_total, g_stale_swaps_unfilled);
}

static bool __fastcall hook_load_people_db_file(void* db, void* /*edx*/, void* path_obj,
                                                uint8_t f1, uint8_t f2, void* cb) {
    uint64_t t_pdb = perf_phase_enter(4 /*PHASE_PEOPLE_DB*/);
    bool ok = g_orig_load_people_db_file ? g_orig_load_people_db_file(db, path_obj, f1, f2, cb) : false;
    perf_phase_leave(4 /*PHASE_PEOPLE_DB*/, t_pdb);
    uint64_t t_mod = perf_phase_enter(5 /*PHASE_POST_LOAD_MOD*/);
    log_newgame_diag("post_load_people_db: ok=%d (entering Modules 14/15)", ok ? 1 : 0);
    if (ok) {
        if (!run_guarded_call(&sanitize_zero_team_clubs_inner, db)) {
            log_newgame_diag("zero_team_club_sanitize: VEH caught fault");
        }
    }
    if (ok && !g_no_balanced_releg) {
        log_newgame_diag("post_load_people_db: [step 1/5] stale_club_scan_and_swap begin (pre-retirement)");
        if (!run_guarded_call(&scan_and_clean_stale_clubs_inner, db)) {
            log_newgame_diag("stale_club_audit: VEH caught fault during pre-retirement scan/swap pass");
        }
    }
    if (ok && !g_no_zombie_retire) {
        log_newgame_diag("post_load_people_db: [step 2/5] zombie_retire (incl. universal 43+ <=1981) begin");
        if (!run_guarded_call(&retire_zombies_after_db_load_inner, db)) {
            log_newgame_diag("zombie_retire: VEH caught fault during post-load pass; rebuilding all_players cleanly");
            run_guarded_call(&rebuild_all_players_guarded, db);
        }
    }
    if (ok && !g_no_balanced_releg) {
        log_newgame_diag("post_load_people_db: [step 3/5] ext_clubs begin");
        if (!run_guarded_call(&process_ext_clubs_and_release_players_inner, db)) {
            log_newgame_diag("ext_clubs: VEH caught fault during post-load EXT pass");
        }
        log_newgame_diag("post_load_people_db: [step 4/5] board_colors begin");
        if (!run_guarded_call(&apply_balkan_gibraltar_board_colors_inner, db)) {
            log_newgame_diag("board_colors: VEH caught fault during 4-nation board color pass");
        }
        log_newgame_diag("post_load_people_db: [step 5/5] balanced_releg distribution begin");
        if (!run_guarded_call(&log_nonstock_swap_distribution_inner, db)) {
            log_newgame_diag("balanced_releg: VEH caught fault during swap_count distribution audit");
        }
    }
    run_guarded_call(&audit_teams_without_nation_inner, db);
    log_newgame_diag("post_load_people_db: all steps finished cleanly");
    perf_phase_leave(5 /*PHASE_POST_LOAD_MOD*/, t_mod);
    return ok;
}

static void install_zombie_retirement_filter() {
    static const uint8_t exp_load_pdb[7] = { 0x6A, 0xFF, 0x68, 0xDE, 0x25, 0xDE, 0x00 };
    static const uint8_t exp_rgs_div[7]  = { 0x83, 0xEC, 0x0C, 0x8B, 0x44, 0x24, 0x10 };
    g_orig_load_people_db_file = reinterpret_cast<LoadPeopleDbFileFn>(
        install_hook(VA_LOAD_PEOPLE_DB_FILE, exp_load_pdb, sizeof(exp_load_pdb),
                     reinterpret_cast<void*>(&hook_load_people_db_file), true));
    g_orig_rgs_add_div = reinterpret_cast<RgsAddDivHookFn>(
        install_hook(VA_RGS_ADD_DIV, exp_rgs_div, sizeof(exp_rgs_div),
                     reinterpret_cast<void*>(&hook_rgs_add_div), true));
    install_continental_seeder_null_team_guards();
    install_asi_null_div_guard();
    if (!g_orig_load_people_db_file || !g_orig_rgs_add_div) {
        log_gfx_error("Module 14/15 hook failed (load_pdb=%d rgs_add_div=%d)",
                      g_orig_load_people_db_file != nullptr, g_orig_rgs_add_div != nullptr);
    } else {
        log_newgame_diag("Module 14/15 installed (2/2 hooks: load_people_db @ 0x00A11060, RGS::add_div @ 0x00AD0050; zombie=%d balanced_releg=%d)",
                         g_no_zombie_retire ? 0 : 1, g_no_balanced_releg ? 0 : 1);
    }
}

// ============================================================================
// Module 16: Automatic Season Audit Log (season_audit.log)
//   Appends a structured audit report to <game_root>\season_audit.log:
//     - On every New Game start (post RGM::setup_new_game @ 0x00AE2A00)
//     - On every annual June-July rollover (post rotation + schedule + continental
//       stage attach via COMP::attach_stage @ 0x00AC5150 & post-save check)
//   Sections:
//     [LEAGUE_INTEGRITY]  All 206 active leagues (D1 + D2): expected==actual,
//                         duplicate UIDs, reserve/B clashes, EXT clubs
//     [ROTATION_AUDIT]    All non-stock lowest-div swaps, [UPSET] (<150 rep),
//                         and [CRITICAL_NAT_MISMATCH] guard
//     [CONTINENTAL_AUDIT] All started continental club competitions across all
//                         6 confederations (UEFA/CONMEBOL/AFC/CAF/CONCACAF/OFC),
//                         checking empty/NULL slots and EXT clubs
//     [WORLD_HEALTH]      Active players, free agents, retired/season, new regens,
//                         and last zlib-ng save size & duration
//     AUDIT_SUMMARY:      CRITICAL_ERRORS=... | WARNINGS=...
// ============================================================================
struct SeasonSwapRecord {
    uint32_t target_nat_uid;
    uint32_t comp_uid;
    uint16_t year;
    uint32_t out_uid;
    uint32_t out_nat_uid;
    int8_t   out_pos;
    int16_t  out_rep;
    uint32_t in_uid;
    uint32_t in_nat_uid;
    int16_t  in_rep_before;
    int16_t  in_rep_after;
    char     nat_name[48];
    char     out_name[64];
    char     in_name[64];
};

static constexpr uint32_t MAX_SEASON_SWAPS = 512u;
static SeasonSwapRecord g_season_swaps[MAX_SEASON_SWAPS] = {};
static uint32_t         g_season_swap_cnt = 0;

struct ContAuditEntry {
    uint32_t comp_uid;
    uint16_t year;
    uint8_t  confed_rid; // 0=CAF, 1=AFC, 2=UEFA, 3=CONCACAF, 4=OFC, 5=CONMEBOL
    uint16_t stages_seen;
    uint16_t unique_club_cnt;
    uint16_t null_slots;
    uint16_t ext_slots;
    uint32_t seen_club_uids[128];
    char     comp_name[72];
};

static constexpr uint32_t MAX_CONT_AUDIT_COMPS = 48u;
static ContAuditEntry g_cont_audit_comps[MAX_CONT_AUDIT_COMPS] = {};
static uint32_t       g_cont_audit_cnt = 0;

// Previous season's active team counts for all 206 entries (D1 and D2)
static uint16_t g_audit_prev_d1_teams[WORLD_LEAGUE_COUNT] = {};
static uint16_t g_audit_prev_d2_teams[WORLD_LEAGUE_COUNT] = {};
static bool     g_audit_prev_teams_valid = false;

static uint16_t g_audit_last_year        = 0;
static bool     g_audit_newgame_pending  = false;
static bool     g_audit_baseline_init    = false;
static uint32_t g_audit_prev_retired     = 0;
static int32_t  g_audit_prev_max_puid    = 0;

static void reset_season_audit_state() {
    g_season_swap_cnt        = 0;
    g_cont_audit_cnt         = 0;
    memset(g_audit_prev_d1_teams, 0, sizeof(g_audit_prev_d1_teams));
    memset(g_audit_prev_d2_teams, 0, sizeof(g_audit_prev_d2_teams));
    g_audit_prev_teams_valid = false;
    g_audit_last_year        = 0;
    g_audit_newgame_pending  = false;
    g_audit_baseline_init    = false;
    g_audit_prev_retired     = 0;
    g_audit_prev_max_puid    = 0;
}

static void record_season_rotation_swap(
    uint32_t target_nat_uid, const char* nat_name, uint32_t comp_uid, uint16_t year,
    uint32_t out_uid, uint32_t out_nat_uid, int8_t out_pos, int16_t out_rep, const char* out_name,
    uint32_t in_uid,  uint32_t in_nat_uid,  int16_t in_rep_before, int16_t in_rep_after, const char* in_name) {
    if (g_season_swap_cnt >= MAX_SEASON_SWAPS) return;
    SeasonSwapRecord& r = g_season_swaps[g_season_swap_cnt++];
    r.target_nat_uid = target_nat_uid;
    r.comp_uid       = comp_uid;
    r.year           = year;
    r.out_uid        = out_uid;
    r.out_nat_uid    = out_nat_uid;
    r.out_pos        = out_pos;
    r.out_rep        = out_rep;
    r.in_uid         = in_uid;
    r.in_nat_uid     = in_nat_uid;
    r.in_rep_before  = in_rep_before;
    r.in_rep_after   = in_rep_after;
    snprintf(r.nat_name, sizeof(r.nat_name), "%s", (nat_name && nat_name[0]) ? nat_name : "?");
    snprintf(r.out_name, sizeof(r.out_name), "%s", (out_name && out_name[0]) ? out_name : "?");
    snprintf(r.in_name,  sizeof(r.in_name),  "%s", (in_name  && in_name[0])  ? in_name  : "?");
}

static const char* confed_name_from_rid(uint8_t rid) {
    switch (rid) {
        case 0u: return "CAF";
        case 1u: return "AFC";
        case 2u: return "UEFA";
        case 3u: return "CONCACAF";
        case 4u: return "OFC";
        case 5u: return "CONMEBOL";
        default: return "OTHER";
    }
}

static void read_comp_best_name(const void* comp_db_rec, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(comp_db_rec)) return;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp_db_rec);
    // Verified in COMP::load (0x00A8C254..0x00A8C272): +0x34 = long name, +0x24 = short name
    extract_fm_str_utf8(cb + 0x34u, out, cap);
    if (out[0]) return;
    extract_fm_str_utf8(cb + 0x24u, out, cap);
}

static void format_day_of_year_ymd(uint16_t yr, uint16_t doy, char* out, size_t cap) {
    static const uint16_t kMonDaysNorm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    static const uint16_t kMonDaysLeap[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leap = ((yr % 4u) == 0u && ((yr % 100u) != 0u || (yr % 400u) == 0u));
    const uint16_t* md = leap ? kMonDaysLeap : kMonDaysNorm;
    uint16_t rem = doy;
    uint16_t mon = 1u;
    for (int m = 0; m < 12; ++m) {
        if (rem < md[m]) { mon = static_cast<uint16_t>(m + 1); break; }
        rem = static_cast<uint16_t>(rem - md[m]);
        mon = 12u;
    }
    uint16_t day = static_cast<uint16_t>(rem + 1u);
    if (day > 31u) day = 31u;
    snprintf(out, cap, "%04u-%02u-%02u", static_cast<unsigned>(yr), static_cast<unsigned>(mon), static_cast<unsigned>(day));
}

// Buffered writer for appending one complete season block cleanly to season_audit.log
struct AuditLogBuf {
    char*  data = nullptr;
    size_t len  = 0;
    size_t cap  = 0;

    bool init(size_t initial_cap = 32768u) {
        data = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, initial_cap));
        if (!data) return false;
        len = 0;
        cap = initial_cap;
        data[0] = '\0';
        return true;
    }
    void destroy() {
        if (data) { HeapFree(GetProcessHeap(), 0, data); data = nullptr; }
        len = cap = 0;
    }
    void append_raw(const char* str) {
        if (!data || !str || !str[0]) return;
        size_t add = strlen(str);
        if (len + add + 4u > cap) {
            size_t ncap = (cap * 2u > len + add + 4096u) ? (cap * 2u) : (len + add + 4096u);
            char* grown = reinterpret_cast<char*>(HeapReAlloc(GetProcessHeap(), 0, data, ncap));
            if (!grown) return;
            data = grown;
            cap  = ncap;
        }
        memcpy(data + len, str, add);
        len += add;
        data[len] = '\0';
    }
    void appendf(const char* fmt, ...) {
        if (!data) return;
        char tmp[1024];
        va_list ap;
        va_start(ap, fmt);
        int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
        va_end(ap);
        if (n <= 0) return;
        size_t add = static_cast<size_t>(n);
        if (add >= sizeof(tmp)) add = sizeof(tmp) - 1u;
        if (len + add + 4u > cap) {
            size_t ncap = (cap * 2u > len + add + 4096u) ? (cap * 2u) : (len + add + 4096u);
            char* grown = reinterpret_cast<char*>(HeapReAlloc(GetProcessHeap(), 0, data, ncap));
            if (!grown) return;
            data = grown;
            cap  = ncap;
        }
        memcpy(data + len, tmp, add);
        len += add;
        data[len] = '\0';
    }
    bool flush_to_file(const char* path) const {
        if (!data || len == 0 || !path || !path[0]) return false;
        HANDLE h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        BOOL ok = WriteFile(h, data, static_cast<DWORD>(len), &written, nullptr);
        FlushFileBuffers(h);
        CloseHandle(h);
        return ok != FALSE && written == static_cast<DWORD>(len);
    }
};

// Track started continental club competitions when COMP::attach_stage (0x00AC5150) fires
struct AttachStageAuditArg {
    void*    comp_inst;
    void*    stage;
    uint16_t cur_year;
};

static void __cdecl audit_record_attached_stage_inner(void* raw_arg) {
    AttachStageAuditArg* a = reinterpret_cast<AttachStageAuditArg*>(raw_arg);
    if (!a || !is_plausible_ptr(a->comp_inst) || !is_plausible_ptr(a->stage)) return;

    int32_t comp_uid_s = call_get_uid(a->comp_inst);
    if (comp_uid_s <= 0) return;
    uint32_t comp_uid = static_cast<uint32_t>(comp_uid_s);

    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(comp_db)) return;
    void* db_comp = hook_find_by_uid(comp_db, nullptr, comp_uid_s);
    if (!is_plausible_ptr(db_comp)) return;

    // Continental competitions have continent (+0x54) != NULL and nation (+0x58) == NULL
    uint8_t* cb = reinterpret_cast<uint8_t*>(db_comp);
    void* cont = *reinterpret_cast<void**>(cb + 0x54);
    void* nat  = *reinterpret_cast<void**>(cb + 0x58);
    if (!is_plausible_ptr(cont) || nat != nullptr) return;

    // Inspect stage participants: LEAGUE_STAGE (vt == VA_LEAGUE_STAGE_VT) or CUP_STAGE (vt == VA_CUP_STAGE_VT)
    uintptr_t stg_vt = *reinterpret_cast<const uintptr_t*>(a->stage);
    uint8_t*  sb     = reinterpret_cast<uint8_t*>(a->stage);

    void* stage_teams[128];
    int   n_slots = 0;
    if (stg_vt == VA_LEAGUE_STAGE_VT) {
        int8_t nrows = *reinterpret_cast<const int8_t*>(sb + 0x20);
        uint8_t* rows = *reinterpret_cast<uint8_t**>(sb + 0x1C);
        if (nrows <= 0 || !is_plausible_ptr(rows)) return;
        for (int i = 0; i < nrows && n_slots < 128; ++i) {
            stage_teams[n_slots++] = *reinterpret_cast<void**>(rows + static_cast<size_t>(i) * 0x4Cu);
        }
    } else if (stg_vt == VA_CUP_STAGE_VT) {
        int16_t ncups = *reinterpret_cast<const int16_t*>(sb + 0x24);
        uint8_t* slots = *reinterpret_cast<uint8_t**>(sb + 0x20);
        if (ncups <= 0 || ncups > 128 || !is_plausible_ptr(slots)) return;
        for (int i = 0; i < ncups && n_slots < 128; ++i) {
            stage_teams[n_slots++] = *reinterpret_cast<void**>(slots + static_cast<size_t>(i) * 8u);
        }
    } else {
        return;
    }
    if (n_slots <= 0) return;

    // Filter strictly to CLUB continental competitions (skip national-team tournaments like Euro/AFCON/WC)
    int club_teams = 0, nat_teams = 0;
    for (int i = 0; i < n_slots; ++i) {
        if (!is_plausible_ptr(stage_teams[i])) continue;
        uint8_t is_nat = reinterpret_cast<const uint8_t*>(stage_teams[i])[0x40];
        if (is_nat == 0) ++club_teams;
        else             ++nat_teams;
    }
    if (nat_teams > 0 && club_teams == 0) return;

    // Find or allocate entry in g_cont_audit_comps for (comp_uid, cur_year)
    ContAuditEntry* ent = nullptr;
    for (uint32_t i = 0; i < g_cont_audit_cnt; ++i) {
        if (g_cont_audit_comps[i].comp_uid == comp_uid && g_cont_audit_comps[i].year == a->cur_year) {
            ent = &g_cont_audit_comps[i];
            break;
        }
    }
    if (!ent) {
        if (g_cont_audit_cnt >= MAX_CONT_AUDIT_COMPS) return;
        ent = &g_cont_audit_comps[g_cont_audit_cnt++];
        memset(ent, 0, sizeof(*ent));
        ent->comp_uid   = comp_uid;
        ent->year       = a->cur_year;
        int32_t crid    = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(cont) + 0x10);
        ent->confed_rid = (crid >= 0 && crid <= 5) ? static_cast<uint8_t>(crid) : 0xFFu;
        read_comp_best_name(db_comp, ent->comp_name, sizeof(ent->comp_name));
        if (!ent->comp_name[0]) snprintf(ent->comp_name, sizeof(ent->comp_name), "Comp_%u", comp_uid);
    }

    ++ent->stages_seen;
    for (int i = 0; i < n_slots; ++i) {
        if (!is_plausible_ptr(stage_teams[i])) {
            ++ent->null_slots;
            continue;
        }
        uint8_t* tb = reinterpret_cast<uint8_t*>(stage_teams[i]);
        if (tb[0x40] != 0) continue;
        void* club = *reinterpret_cast<void**>(tb + 0x38);
        if (!is_plausible_ptr(club)) {
            ++ent->null_slots;
            continue;
        }
        if (is_ext_club_obj(club)) {
            ++ent->ext_slots;
        }
        uint32_t cuid = static_cast<uint32_t>(call_get_uid(club));
        bool seen = false;
        for (uint16_t k = 0; k < ent->unique_club_cnt; ++k) {
            if (ent->seen_club_uids[k] == cuid) { seen = true; break; }
        }
        if (!seen && ent->unique_club_cnt < 128u) {
            ent->seen_club_uids[ent->unique_club_cnt++] = cuid;
        }
    }
}

struct SeasonAuditArg {
    uint16_t    year;
    uint16_t    doy;
    const char* trigger;
};

// Core annual / startup season audit generator
static void ger_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap);
static void ita_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap);
static void ger_refresh_flags();
static void ger_on_save_load();
static void ita_on_save_load();
static void ita_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap);
static void ukr_refresh_flags();
static void ukr_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap, uint32_t* out_crit_errors);
static void rus_refresh_flags();
static void fra_esp_refresh_flags();
static void rus_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap, uint32_t* out_crit_errors);
static inline int inactive_sim_format_audit(char* buf, int cap);

static void __cdecl generate_season_audit_inner(void* raw_arg) {
    SeasonAuditArg* a = reinterpret_cast<SeasonAuditArg*>(raw_arg);
    if (!a) return;
    DWORD t0 = GetTickCount();

    AuditLogBuf log;
    if (!log.init(65536u)) return;

    char ymd[32] = {0};
    format_day_of_year_ymd(a->year, a->doy, ymd, sizeof(ymd));

    uint32_t critical_errors = 0;
    uint32_t warnings        = 0;

    log.appendf("================================================================================\r\n");
    log.appendf("SEASON AUDIT | Season %u/%02u | Trigger: %s | GameDate: %s (day=%u)\r\n",
                static_cast<unsigned>(a->year), static_cast<unsigned>((a->year + 1u) % 100u),
                a->trigger ? a->trigger : "UNKNOWN", ymd, static_cast<unsigned>(a->doy));
    log.appendf("================================================================================\r\n");

    // ------------------------------------------------------------------------
    // 1. [LEAGUE_INTEGRITY] -- Check ALL 206 active leagues (D1 + D2)
    // ------------------------------------------------------------------------
    log.appendf("[LEAGUE_INTEGRITY]\r\n");
    struct DivSlot {
        uint32_t wl_idx;
        bool     is_d2;
        bool     is_stock;
        uint32_t nat_uid;
        uint32_t comp_uid;
        uint16_t manifest_cnt;
        uint16_t actual_cnt;
        uint16_t dup_uids;
        uint16_t ext_clubs;
        uint16_t reserve_clashes;
        uint32_t club_uids[48];
        char     club_names[48][48];
        char     div_name[64];
    };

    DivSlot* divs = reinterpret_cast<DivSlot*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (WORLD_LEAGUE_COUNT * 2u) * sizeof(DivSlot)));
    uint32_t n_divs = 0;

    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);

    if (divs && is_plausible_ptr(comp_db) && is_plausible_ptr(team_db) &&
        is_plausible_ptr(team_db->arr) && is_plausible_ptr(team_db->arr->data)) {
        for (uint32_t i = 0; i < WORLD_LEAGUE_COUNT; ++i) {
            const WorldLeagueEntry& e = g_world_leagues[i];
            if (e.d1_uid != 0u) {
                DivSlot& d = divs[n_divs++];
                d.wl_idx       = i;
                d.is_d2        = false;
                d.is_stock     = (e.is_stock != 0);
                d.nat_uid      = e.nat_uid;
                d.comp_uid     = e.d1_uid;
                d.manifest_cnt = e.d1_cnt;
                void* dc = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.d1_uid));
                read_comp_best_name(dc, d.div_name, sizeof(d.div_name));
                if (!d.div_name[0]) snprintf(d.div_name, sizeof(d.div_name), "D1_nat%u_uid%u", e.nat_uid, e.d1_uid);
            }
            if (e.d2_uid != 0u && e.d2_cnt >= 6u) {
                DivSlot& d = divs[n_divs++];
                d.wl_idx       = i;
                d.is_d2        = true;
                d.is_stock     = (e.is_stock != 0);
                d.nat_uid      = e.nat_uid;
                d.comp_uid     = e.d2_uid;
                d.manifest_cnt = e.d2_cnt;
                void* dc = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(e.d2_uid));
                read_comp_best_name(dc, d.div_name, sizeof(d.div_name));
                if (!d.div_name[0]) snprintf(d.div_name, sizeof(d.div_name), "D2_nat%u_uid%u", e.nat_uid, e.d2_uid);
            }
        }

        // Single fast O(N_teams) scan over TEAM_DB to populate all ~248 active divisions
        StepArray* tarr = team_db->arr;
        int32_t t_cnt = tarr->count;
        for (int32_t i = 0; i < t_cnt && t_cnt <= 500000; ++i) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tb) || tb[0x40] != 0 || *reinterpret_cast<int32_t*>(tb + 0x3C) != 0) continue;
            void* div_ptr = *reinterpret_cast<void**>(tb + 0x54);
            if (!is_plausible_ptr(div_ptr)) continue;
            uint32_t duid = static_cast<uint32_t>(call_get_uid(div_ptr));
            if (duid == 0u) continue;

            // Match div_ptr against active divisions
            DivSlot* target = nullptr;
            for (uint32_t d = 0; d < n_divs; ++d) {
                if (divs[d].comp_uid == duid) { target = &divs[d]; break; }
            }
            if (!target) continue;

            void* club = *reinterpret_cast<void**>(tb + 0x38);
            if (!is_plausible_ptr(club)) continue;
            uint32_t cuid = static_cast<uint32_t>(call_get_uid(club));

            bool is_dup = false;
            for (uint16_t k = 0; k < target->actual_cnt && k < 48u; ++k) {
                if (target->club_uids[k] == cuid) { is_dup = true; break; }
            }
            if (is_dup) ++target->dup_uids;
            if (is_ext_club_obj(club)) ++target->ext_clubs;

            if (target->actual_cnt < 48u) {
                target->club_uids[target->actual_cnt] = cuid;
                read_club_best_name(club, target->club_names[target->actual_cnt], sizeof(target->club_names[0]));
            }
            ++target->actual_cnt;
        }

        uint32_t ok_divs = 0, mismatch_divs = 0;
        uint32_t total_dups = 0, total_exts = 0, total_res_clash = 0;

        for (uint32_t d = 0; d < n_divs; ++d) {
            DivSlot& s = divs[d];

            // Check reserve/B/II/U21 club sitting in same division alongside its main club
            // (In D1, ANY Jong/Reserve/U23 club is forbidden; in D2, a legitimate B-team like
            //  KRC Jong Genk / Club NXT is allowed ONLY when its parent club is NOT in the same division!)
            uint16_t cap_n = (s.actual_cnt < 48u) ? s.actual_cnt : 48u;
            for (uint16_t j = 0; j < cap_n; ++j) {
                // 1) Explicit parent-UID match via Global B-Teams table (catches Club NXT/SL16/RSCA Futures/Benfica B!)
                int32_t linked_p = bteams_lookup_parent_uid(static_cast<int32_t>(s.club_uids[j]));
                if (linked_p > 0) {
                    if (!s.is_d2) {
                        ++s.reserve_clashes; // B-team in D1 is ALWAYS forbidden!
                        continue;
                    }
                    bool parent_here = false;
                    for (uint16_t m = 0; m < cap_n; ++m) {
                        if (m != j && s.club_uids[m] == static_cast<uint32_t>(linked_p)) {
                            parent_here = true;
                            break;
                        }
                    }
                    if (parent_here) ++s.reserve_clashes;
                    continue;
                }
                char rbase[64] = {0};
                int rk = parse_reserve_club_name_utf8(s.club_names[j], rbase, sizeof(rbase));
                if (rk == 2 && !s.is_d2) {
                    ++s.reserve_clashes;
                } else if ((rk == 1 || rk == 2) && rbase[0]) {
                    for (uint16_t m = 0; m < cap_n; ++m) {
                        if (m == j) continue;
                        if (club_base_matches_name(rbase, s.club_names[m])) {
                            ++s.reserve_clashes;
                            break;
                        }
                    }
                }
            }

            uint16_t prev_cnt = s.is_d2 ? g_audit_prev_d2_teams[s.wl_idx] : g_audit_prev_d1_teams[s.wl_idx];
            uint16_t expected = g_audit_prev_teams_valid ? prev_cnt : (s.is_stock ? s.actual_cnt : s.manifest_cnt);

            bool has_crit = false;
            if (s.actual_cnt == 0u) {
                if (g_audit_prev_teams_valid && prev_cnt > 0u) {
                    log.appendf("  [CRITICAL_MISMATCH] %s (uid=%u, nat=%u, %s): division emptied (actual=0, expected=%u)\r\n",
                                s.div_name, s.comp_uid, s.nat_uid, s.is_stock ? "stock" : "non-stock",
                                static_cast<unsigned>(prev_cnt));
                    ++critical_errors;
                    has_crit = true;
                } else if (!g_audit_prev_teams_valid) {
                    log.appendf("  [INFO] %s (uid=%u, nat=%u, %s): unloaded/unpopulated on initial baseline (actual=0, manifest=%u)\r\n",
                                s.div_name, s.comp_uid, s.nat_uid, s.is_stock ? "stock" : "non-stock",
                                static_cast<unsigned>(expected));
                }
            } else if (g_audit_prev_teams_valid && prev_cnt > 0u && s.actual_cnt != prev_cnt) {
                log.appendf("  [CRITICAL_MISMATCH] %s (uid=%u, nat=%u, %s): teams_count drifted expected=%u != actual=%u\r\n",
                            s.div_name, s.comp_uid, s.nat_uid, s.is_stock ? "stock" : "non-stock",
                            static_cast<unsigned>(prev_cnt), static_cast<unsigned>(s.actual_cnt));
                ++critical_errors;
                has_crit = true;
            } else if (!g_audit_prev_teams_valid && !s.is_stock && s.actual_cnt != s.manifest_cnt) {
                log.appendf("  [WARNING] %s (uid=%u, nat=%u): initial teams=%u differs from manifest=%u (stored as baseline)\r\n",
                            s.div_name, s.comp_uid, s.nat_uid,
                            static_cast<unsigned>(s.actual_cnt), static_cast<unsigned>(s.manifest_cnt));
                ++warnings;
            }

            if (s.dup_uids > 0u) {
                log.appendf("  [CRITICAL_MISMATCH] %s (uid=%u, nat=%u): duplicate club UIDs detected (count=%u)\r\n",
                            s.div_name, s.comp_uid, s.nat_uid, static_cast<unsigned>(s.dup_uids));
                ++critical_errors;
                has_crit = true;
            }
            if (s.ext_clubs > 0u) {
                log.appendf("  [CRITICAL_MISMATCH] %s (uid=%u, nat=%u): extinct (EXT) club(s) in active division (count=%u)\r\n",
                            s.div_name, s.comp_uid, s.nat_uid, static_cast<unsigned>(s.ext_clubs));
                ++critical_errors;
                has_crit = true;
            }
            if (s.reserve_clashes > 0u) {
                log.appendf("  [CRITICAL_MISMATCH] %s (uid=%u, nat=%u): reserve/B/U21 club clash with main club (count=%u)\r\n",
                            s.div_name, s.comp_uid, s.nat_uid, static_cast<unsigned>(s.reserve_clashes));
                ++critical_errors;
                has_crit = true;
            }

            total_dups      += s.dup_uids;
            total_exts      += s.ext_clubs;
            total_res_clash += s.reserve_clashes;
            if (has_crit) ++mismatch_divs;
            else          ++ok_divs;

            // Update baseline counts for next season comparison
            if (s.is_d2) g_audit_prev_d2_teams[s.wl_idx] = s.actual_cnt;
            else         g_audit_prev_d1_teams[s.wl_idx] = s.actual_cnt;
        }
        g_audit_prev_teams_valid = true;

        log.appendf("  Checked %u active divisions across %u countries: OK=%u | MISMATCH=%u | dup_uids=%u | ext_in_active=%u | reserve_clashes=%u\r\n",
                    n_divs, WORLD_LEAGUE_COUNT, ok_divs, mismatch_divs, total_dups, total_exts, total_res_clash);
    } else {
        log.appendf("  [WARNING] TEAM_DB or COMP_DB unavailable during integrity pass\r\n");
        ++warnings;
    }
    if (divs) HeapFree(GetProcessHeap(), 0, divs);

    // ------------------------------------------------------------------------
    // 2. [ROTATION_AUDIT] -- All non-stock lowest-division swaps this season
    // ------------------------------------------------------------------------
    log.appendf("[ROTATION_AUDIT]\r\n");
    uint32_t rot_swaps = 0, rot_upsets = 0, rot_nat_mismatches = 0;
    uint32_t rot_nations_seen[206] = {};
    uint32_t rot_nat_cnt = 0;

    for (uint32_t i = 0; i < g_season_swap_cnt; ++i) {
        const SeasonSwapRecord& r = g_season_swaps[i];
        ++rot_swaps;
        bool seen_n = false;
        for (uint32_t j = 0; j < rot_nat_cnt; ++j) {
            if (rot_nations_seen[j] == r.target_nat_uid) { seen_n = true; break; }
        }
        if (!seen_n && rot_nat_cnt < 206u) rot_nations_seen[rot_nat_cnt++] = r.target_nat_uid;

        bool upset = (r.in_rep_before < 150);
        if (upset) ++rot_upsets;

        bool nat_bad = (r.out_nat_uid != r.target_nat_uid || r.in_nat_uid != r.target_nat_uid);
        if (nat_bad) {
            ++rot_nat_mismatches;
            ++critical_errors;
        }

        log.appendf("  [%u / %s] out: %s (uid=%u, nat=%u, pos=%d, rep=%d) <-> in: %s (uid=%u, nat=%u, rep=%d->%d)%s%s\r\n",
                    r.target_nat_uid, r.nat_name,
                    r.out_name, r.out_uid, r.out_nat_uid, static_cast<int>(r.out_pos), static_cast<int>(r.out_rep),
                    r.in_name,  r.in_uid,  r.in_nat_uid,  static_cast<int>(r.in_rep_before), static_cast<int>(r.in_rep_after),
                    upset   ? " [UPSET]" : "",
                    nat_bad ? " [CRITICAL_NAT_MISMATCH]" : "");
    }
    if (rot_swaps == 0u) {
        log.appendf("  (No lowest-division non-stock swaps executed in this phase; swaps begin on Summer 2025 rollover)\r\n");
    }
    log.appendf("  Rotation totals: nations_rotated=%u | total_swaps=%u | upsets(rep<150)=%u | nat_mismatches=%u\r\n",
                rot_nat_cnt, rot_swaps, rot_upsets, rot_nat_mismatches);
    g_season_swap_cnt = 0; // reset for next season

    // ------------------------------------------------------------------------
    // 3. [CONTINENTAL_AUDIT] -- Started club tournaments across all 6 confeds
    // ------------------------------------------------------------------------
    log.appendf("[CONTINENTAL_AUDIT]\r\n");
    uint32_t confed_tournaments[6] = {};
    uint32_t total_cont_tourn = 0, total_cont_nulls = 0, total_cont_exts = 0;

    for (uint8_t c = 0; c < 6u; ++c) {
        for (uint32_t i = 0; i < g_cont_audit_cnt; ++i) {
            const ContAuditEntry& ce = g_cont_audit_comps[i];
            if (ce.confed_rid != c) continue;
            ++confed_tournaments[c];
            ++total_cont_tourn;
            total_cont_nulls += ce.null_slots;
            total_cont_exts  += ce.ext_slots;

            bool bad = (ce.null_slots > 0u || ce.ext_slots > 0u || ce.unique_club_cnt == 0u);
            if (bad) ++critical_errors;
            log.appendf("  [%s] %s (uid=%u): stages=%u | clubs=%u | null_slots=%u | ext_clubs=%u%s\r\n",
                        confed_name_from_rid(c), ce.comp_name, ce.comp_uid,
                        static_cast<unsigned>(ce.stages_seen), static_cast<unsigned>(ce.unique_club_cnt),
                        static_cast<unsigned>(ce.null_slots), static_cast<unsigned>(ce.ext_slots),
                        bad ? " [CRITICAL_MISMATCH]" : "");
        }
    }
    uint32_t confeds_active = 0;
    for (int c = 0; c < 6; ++c) {
        if (confed_tournaments[c] > 0u) ++confeds_active;
    }
    log.appendf("  Continental totals: confeds_with_started_cups=%u/6 (UEFA=%u CONMEBOL=%u AFC=%u CAF=%u CONCACAF=%u OFC=%u) | tournaments=%u | null_slots=%u | ext_clubs=%u\r\n",
                confeds_active, confed_tournaments[2], confed_tournaments[5], confed_tournaments[1],
                confed_tournaments[0], confed_tournaments[3], confed_tournaments[4],
                total_cont_tourn, total_cont_nulls, total_cont_exts);
    g_cont_audit_cnt = 0; // reset for next season

    // ------------------------------------------------------------------------
    // 4. [WORLD_HEALTH] -- Players, FAs, retirements, new regens, zlib-ng save
    // ------------------------------------------------------------------------
    log.appendf("[WORLD_HEALTH]\r\n");
    uint32_t active_players = 0, free_agents = 0, retired_total = 0, new_regens = 0;
    int32_t  cur_max_puid   = g_audit_prev_max_puid;

    uint8_t* db_base = reinterpret_cast<uint8_t*>(0x014EAA20u);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db_base + 0x34);
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
            void* person = get_array_elem(parr, rid);
            if (!is_plausible_ptr(person)) continue;
            void** vt = *reinterpret_cast<void***>(person);
            if (!is_plausible_ptr(vt)) continue;

            void* pl_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x26C / 4])(person);
            void* pl_base = reinterpret_cast<PersonGetPtrFn>(vt[0x278 / 4])(person);
            void* np_sub  = reinterpret_cast<PersonGetPtrFn>(vt[0x284 / 4])(person);

            if (pl_sub && pl_base) {
                ++active_players;
                void* cl_team   = reinterpret_cast<PersonGetPtrFn>(vt[0x0EC / 4])(person);
                void* loan_team = reinterpret_cast<PersonGetPtrFn>(vt[0x164 / 4])(person);
                if (!cl_team && !loan_team) ++free_agents;

                int32_t puid = call_get_uid(person);
                if (g_audit_prev_max_puid > 0 && puid > g_audit_prev_max_puid) {
                    ++new_regens;
                }
                if (puid > cur_max_puid) cur_max_puid = puid;
            } else if (!np_sub) {
                ++retired_total;
            }
        }
    }

    uint32_t retired_delta = (g_audit_baseline_init && retired_total >= g_audit_prev_retired)
        ? (retired_total - g_audit_prev_retired) : 0u;
    g_audit_prev_retired  = retired_total;
    g_audit_prev_max_puid = cur_max_puid;
    g_audit_baseline_init = true;

    log.appendf("  Active players=%u | Free agents=%u | Retired(this_season)=%u (total_retired=%u) | New regens(this_season)=%u (max_uid=%d)\r\n",
                active_players, free_agents, retired_delta, retired_total, new_regens, static_cast<int>(cur_max_puid));
    if (g_audit_retired_43plus_club > 0u || g_audit_retired_43plus_fa > 0u) {
        log.appendf("  Universal age 43+ (dob<=1981) retired on DB load: contracted=%u | free_agent=%u | total=%u\r\n",
                    g_audit_retired_43plus_club, g_audit_retired_43plus_fa,
                    g_audit_retired_43plus_club + g_audit_retired_43plus_fa);
    }

    // ------------------------------------------------------------------------
    // 5. [STALE_CLUB_AUDIT] -- 206-league old-roster scan & protected 1-for-1 swaps
    // ------------------------------------------------------------------------
    if (g_stale_scan_divs_checked > 0u && a->year <= era_start_year()) {
        log.appendf("[STALE_CLUB_AUDIT]\r\n");
        log.appendf("  Scanned %u playable divisions across 206 countries | divs_with_old_clubs(avg>=33 or >40%% <=1982)=%u | total_clubs_flagged=%u | auto_swaps=%u (EXT + Ukraine Persha Liha; Germany untouched)\r\n",
                    g_stale_scan_divs_checked, g_stale_scan_divs_flagged,
                    g_stale_scan_flagged_total, g_stale_swaps_done_total);
        for (uint32_t i = 0; i < g_stale_audit_swap_cnt; ++i) {
            const StaleAuditSwapRec& sr = g_stale_audit_swaps[i];
            log.appendf("  [SWAP] %s | %s (uid=%u): out=%s (uid=%u, avg=%.1f, le81=%u/%u%s%s) -> in=%s (uid=%u, rep=%d, avg=%.1f, sq=%u)\r\n",
                        sr.nat_name, sr.div_name, sr.div_uid,
                        sr.out_name, sr.out_uid, sr.out_avg,
                        static_cast<unsigned>(sr.out_le81), static_cast<unsigned>(sr.out_sq),
                        sr.out_is_ext ? ", EXT" : "", sr.out_is_bteam ? ", B-TEAM" : "",
                        sr.in_name, sr.in_uid, static_cast<int>(sr.in_rep), sr.in_avg, static_cast<unsigned>(sr.in_sq));
        }
        uint32_t reported_divs = 0;
        for (uint32_t i = 0; i < g_stale_audit_div_cnt && reported_divs < 40u; ++i) {
            const StaleAuditDivSummary& ds = g_stale_audit_divs[i];
            if (ds.stale50_cnt == 0u && ds.ext_cnt == 0u && ds.flagged_cnt < 3u) continue;
            log.appendf("  [REPORT_ONLY_DIV] %s (nat=%u) | %s (uid=%u, %ut): flagged=%u (le81>=50%%=%u, ext=%u)\r\n",
                        ds.nat_name, ds.nat_uid, ds.div_name, ds.div_uid,
                        static_cast<unsigned>(ds.teams_cnt), static_cast<unsigned>(ds.flagged_cnt),
                        static_cast<unsigned>(ds.stale50_cnt), static_cast<unsigned>(ds.ext_cnt));
            ++reported_divs;
        }
    }

    if (g_ger_active) {
        char ger_block[512] = {}, ger_diag[256] = {};
        ger_format_pyramid_audit(ger_block, sizeof(ger_block), ger_diag, sizeof(ger_diag));
        if (ger_block[0]) log.append_raw(ger_block);
        if (ger_diag[0])  log_newgame_diag("%s", ger_diag);
    }

    {
        char ita_block[768] = {}, ita_diag[320] = {};
        ita_format_pyramid_audit(ita_block, sizeof(ita_block), ita_diag, sizeof(ita_diag));
        if (ita_block[0]) log.append_raw(ita_block);
        if (ita_diag[0])  log_newgame_diag("%s", ita_diag);
    }

    {
        char ukr_block[1024] = {}, ukr_diag[384] = {};
        uint32_t ukr_crit = 0u;
        ukr_format_pyramid_audit(ukr_block, sizeof(ukr_block), ukr_diag, sizeof(ukr_diag), &ukr_crit);
        if (ukr_block[0]) log.append_raw(ukr_block);
        if (ukr_diag[0])  log_newgame_diag("%s", ukr_diag);
        critical_errors += ukr_crit;
    }

    {
        char rus_block[1024] = {}, rus_diag[384] = {};
        uint32_t rus_crit = 0u;
        rus_format_pyramid_audit(rus_block, sizeof(rus_block), rus_diag, sizeof(rus_diag), &rus_crit);
        if (rus_block[0]) log.append_raw(rus_block);
        if (rus_diag[0])  log_newgame_diag("%s", rus_diag);
        critical_errors += rus_crit;
    }

    {
        char comp_block[4096] = {}, comp_diag[384] = {};
        comp_integrity_format_audit(comp_block, sizeof(comp_block), comp_diag, sizeof(comp_diag), a->year);
        if (comp_block[0]) log.append_raw(comp_block);
        if (comp_diag[0])  log_newgame_diag("%s", comp_diag);
    }

    {
        char mf_block[3072] = {}, mf_diag[384] = {};
        mf_v02_beta3_format_audit(mf_block, sizeof(mf_block), mf_diag, sizeof(mf_diag), a->year);
        if (mf_block[0]) log.append_raw(mf_block);
        if (mf_diag[0])  log_newgame_diag("%s", mf_diag);
    }

    {
        char ils_block[4096] = {};
        if (inactive_sim_format_audit(ils_block, static_cast<int>(sizeof(ils_block))) > 0 && ils_block[0]) {
            log.append_raw(ils_block);
        }
    }

    uint32_t sv_cnt  = g_last_save_count;
    uint32_t sv_comp = g_last_save_comp_bytes;
    uint32_t sv_raw  = g_last_save_raw_bytes;
    uint32_t sv_ms   = g_last_save_ms;
    if (sv_cnt > 0u) {
        log.appendf("  Last zlib-ng save (#%u): compressed=%.2f MB (raw=%.2f MB) in %lu ms\r\n",
                    sv_cnt,
                    static_cast<double>(sv_comp) / (1024.0 * 1024.0),
                    static_cast<double>(sv_raw)  / (1024.0 * 1024.0),
                    static_cast<unsigned long>(sv_ms));
    } else {
        log.appendf("  Last zlib-ng save: none recorded yet\r\n");
    }

    DWORD dt_ms = GetTickCount() - t0;
    log.appendf("AUDIT_SUMMARY: CRITICAL_ERRORS=%u | WARNINGS=%u | SEASON=%u/%02u | audit_ms=%lu\r\n\r\n",
                critical_errors, warnings,
                static_cast<unsigned>(a->year), static_cast<unsigned>((a->year + 1u) % 100u),
                static_cast<unsigned long>(dt_ms));

    init_exe_dir_only();
    char audit_path[MAX_PATH * 2];
    if (g_exe_dir[0]) {
        snprintf(audit_path, sizeof(audit_path), "%s\\season_audit.log", g_exe_dir);
    } else {
        snprintf(audit_path, sizeof(audit_path), "season_audit.log");
    }
    log.flush_to_file(audit_path);
    log.destroy();

    log_newgame_diag("season_audit.log appended (season=%u/%02u trigger=%s crit=%u warn=%u %lums)",
                     static_cast<unsigned>(a->year), static_cast<unsigned>((a->year + 1u) % 100u),
                     a->trigger ? a->trigger : "?", critical_errors, warnings,
                     static_cast<unsigned long>(dt_ms));
}

static void era_maybe_dump_live_verification_snapshot(uint16_t cur_year, uint16_t cur_doy, const char* trigger);

static void run_season_audit_guarded(uint16_t yr, uint16_t doy, const char* trigger) {
    if (g_no_season_audit) return;
    SeasonAuditArg arg{ yr, doy, trigger };
    if (!run_guarded_call(&generate_season_audit_inner, &arg)) {
        log_newgame_diag("season_audit: VEH caught fault during %s (year=%u doy=%u)",
                         trigger ? trigger : "?", static_cast<unsigned>(yr), static_cast<unsigned>(doy));
    }
    era_maybe_dump_live_verification_snapshot(yr, doy, trigger);
}

static void maybe_flush_annual_season_audit_on_save() {
    if (g_no_season_audit || !g_in_fm2006_host) return;
    uint16_t cur_year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    uint16_t cur_doy  = *reinterpret_cast<const uint16_t*>(VA_GAME_DAY_OF_YEAR_U16);
    if (g_audit_newgame_pending && cur_year >= era_start_year() && cur_year <= 2500u) {
        g_audit_newgame_pending = false;
        g_audit_last_year = cur_year;
        run_season_audit_guarded(cur_year, cur_doy, "NEW_GAME_START_SAVE");
        return;
    }
    if (cur_year >= era_season2_year() && cur_year <= 2500u && cur_year > g_audit_last_year && cur_doy >= 182u) {
        g_audit_last_year = cur_year;
        run_season_audit_guarded(cur_year, cur_doy, "ANNUAL_ROLLOVER_SAVE");
    }
}

using RgmSetupNewGameFn = bool    (__thiscall*)(void* rgm, void* a1, void* a2);
using CompAttachStgRetFn = uint8_t (__thiscall*)(void* comp, void* stage, uint8_t flag);

static RgmSetupNewGameFn  g_orig_rgm_setup_new_game = nullptr;
static CompAttachStgRetFn g_orig_comp_attach_stage  = nullptr;

static bool __fastcall hook_rgm_setup_new_game(void* rgm, void* /*edx*/, void* a1, void* a2) {
    uint64_t t_sc = perf_phase_enter(9 /*PHASE_SETUP_COMPS*/);
    bool ok = g_orig_rgm_setup_new_game ? g_orig_rgm_setup_new_game(rgm, a1, a2) : false;
    perf_phase_leave(9 /*PHASE_SETUP_COMPS*/, t_sc);
    if (ok && !g_no_season_audit) {
        reset_season_audit_state();
        uint16_t cur_year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
        uint16_t cur_doy  = *reinterpret_cast<const uint16_t*>(VA_GAME_DAY_OF_YEAR_U16);
        if (cur_year >= era_start_year() && cur_year <= 2500u) {
            uint8_t cur_m = 1u, cur_d = 1u;
            wl_doy_to_md(cur_year, cur_doy, &cur_m, &cur_d);
            era_timeline_on_date_tick_live(cur_year, cur_m, cur_d, cur_doy);
            era_economy_on_year_tick_live(cur_year);
            g_audit_last_year = cur_year;
            run_season_audit_guarded(cur_year, cur_doy, "NEW_GAME_START");
        } else {
            // During pre-start international sim, defer baseline audit until New Game reaches start year
            g_audit_newgame_pending = true;
            log_newgame_diag("season_audit: deferring NEW_GAME_START baseline until game reaches %u (current=%u doy=%u)",
                             static_cast<unsigned>(era_start_year()),
                             static_cast<unsigned>(cur_year), static_cast<unsigned>(cur_doy));
        }
    }
    return ok;
}

struct StageCompRecordArg { void* comp; void* stage; };
static void __cdecl record_stage_comp_inner(void* raw) {
    StageCompRecordArg* a = reinterpret_cast<StageCompRecordArg*>(raw);
    if (!is_plausible_ptr(a->comp) || !is_plausible_ptr(a->stage)) return;
    StageCompRec* r = nullptr;
    for (uint32_t i = 0; i < STAGE_COMP_MAP_SIZE; ++i) {
        if (g_stage_comp_map[i].stage == a->stage) { r = &g_stage_comp_map[i]; break; }
    }
    if (!r) {
        r = &g_stage_comp_map[g_stage_comp_next];
        g_stage_comp_next = (g_stage_comp_next + 1u) % STAGE_COMP_MAP_SIZE;
    }
    r->stage = a->stage;
    int32_t uid = call_get_uid(a->comp);
    r->comp_uid = static_cast<uint32_t>(uid);
    r->name[0] = 0;
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (uid > 0 && is_plausible_ptr(comp_db)) {
        void* db_comp = hook_find_by_uid(comp_db, nullptr, uid);
        if (is_plausible_ptr(db_comp)) read_comp_best_name(db_comp, r->name, sizeof(r->name));
    }
}

static uint8_t __fastcall hook_comp_attach_stage(void* comp, void* /*edx*/, void* stage, uint8_t flag) {
    uint8_t res = g_orig_comp_attach_stage ? g_orig_comp_attach_stage(comp, stage, flag) : 0u;
    if (res) {
        StageCompRecordArg rec{ comp, stage };
        run_guarded_call(&record_stage_comp_inner, &rec);
    }
    if (res && !g_no_season_audit) {
        uint16_t cur_year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
        uint16_t cur_doy  = *reinterpret_cast<const uint16_t*>(VA_GAME_DAY_OF_YEAR_U16);
        if (cur_year >= era_start_year() && cur_year <= 2500u) {
            uint8_t cur_m = 1u, cur_d = 1u;
            wl_doy_to_md(cur_year, cur_doy, &cur_m, &cur_d);
            era_timeline_on_date_tick_live(cur_year, cur_m, cur_d, cur_doy);
            era_economy_on_year_tick_live(cur_year);
            AttachStageAuditArg arg{ comp, stage, cur_year };
            run_guarded_call(&audit_record_attached_stage_inner, &arg);

            // Fire deferred NEW_GAME_START baseline once New Game enters Summer 2024 (June 29+)
            if (g_audit_newgame_pending && cur_doy >= 180u) {
                g_audit_newgame_pending = false;
                g_audit_last_year = cur_year;
                run_season_audit_guarded(cur_year, cur_doy, "NEW_GAME_START");
            }
            // Annual June-July rollover flush (July 21+, after domestic swaps & continental draws finish)
            else if (!g_audit_newgame_pending && cur_year >= era_season2_year() && cur_year > g_audit_last_year && cur_doy >= 202u) {
                g_audit_last_year = cur_year;
                run_season_audit_guarded(cur_year, cur_doy, "ANNUAL_ROLLOVER");
            }
        }
    }
    return res;
}

static void install_season_audit_hooks() {
    static const uint8_t exp_rgm_ng[7]  = { 0x6A, 0xFF, 0x68, 0x30, 0x98, 0xDE, 0x00 };
    static const uint8_t exp_attach[6]  = { 0x51, 0x53, 0x8B, 0x5C, 0x24, 0x0C };
    g_orig_rgm_setup_new_game = reinterpret_cast<RgmSetupNewGameFn>(
        install_hook(VA_RGM_SETUP_NEW_GAME, exp_rgm_ng, sizeof(exp_rgm_ng),
                     reinterpret_cast<void*>(&hook_rgm_setup_new_game), true));
    g_orig_comp_attach_stage = reinterpret_cast<CompAttachStgRetFn>(
        install_hook(VA_COMP_ATTACH_STAGE, exp_attach, sizeof(exp_attach),
                     reinterpret_cast<void*>(&hook_comp_attach_stage), true));
    if (!g_orig_rgm_setup_new_game || !g_orig_comp_attach_stage) {
        log_gfx_error("Module 16 hook failed (rgm_ng=%d attach=%d)",
                      g_orig_rgm_setup_new_game != nullptr, g_orig_comp_attach_stage != nullptr);
    } else {
        log_newgame_diag("Module 16 installed (2/2 hooks: RGM::setup_new_game @ 0x00AE2A00, COMP::attach_stage @ 0x00AC5150)");
    }
}

static std::atomic<uint32_t> g_rgm_save_load_gen{ 0u };

static void reset_on_rgm_load_enter() {
    g_rgm_save_load_gen.fetch_add(1u, std::memory_order_release);
    g_rgs_playable_call_cnt = 0;
    reset_virtual_league_state();
}

static void on_rgm_load_success() {
    uint16_t cur_year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    uint16_t cur_doy  = *reinterpret_cast<const uint16_t*>(VA_GAME_DAY_OF_YEAR_U16);
    if (cur_year >= era_start_year() && cur_year <= 2500u) {
        uint8_t cur_m = 1u, cur_d = 1u;
        wl_doy_to_md(cur_year, cur_doy, &cur_m, &cur_d);
        era_timeline_on_date_tick_live(cur_year, cur_m, cur_d, cur_doy);
        era_economy_on_year_tick_live(cur_year);
        g_audit_last_year = cur_year;
    }
    // Sanitize older saves created before the 0-team shell-club fix & 4-nation board colors
    if (!run_guarded_call(&sanitize_zero_team_clubs_inner, nullptr)) {
        log_newgame_diag("RGM_load: VEH caught fault in sanitize_zero_team_clubs_inner");
    }
    if (!run_guarded_call(&apply_balkan_gibraltar_board_colors_inner, nullptr)) {
        log_newgame_diag("RGM_load: VEH caught fault in apply_balkan_gibraltar_board_colors_inner");
    }
    comp_integrity_on_db_ready("RGM_LOAD");
    youth_on_db_ready();
    // v58/v60/v0.6.1/v0.9.9: Re-sync Germany, Italy, Ukraine, Russia & France/Spain pyramid hooks immediately on Save Load!
    ger_on_save_load();
    ita_on_save_load();
    ukr_refresh_flags();
    rus_refresh_flags();
    fra_esp_refresh_flags();
    {
        char ita_diag[384] = {};
        ita_format_pyramid_audit(nullptr, 0u, ita_diag, sizeof(ita_diag));
        if (ita_diag[0]) log_newgame_diag("RGM_LOAD %s", ita_diag);
    }
    {
        char ukr_diag[384] = {};
        ukr_format_pyramid_audit(nullptr, 0u, ukr_diag, sizeof(ukr_diag), nullptr);
        if (ukr_diag[0]) log_newgame_diag("RGM_LOAD %s", ukr_diag);
    }
    {
        char rus_diag[384] = {};
        rus_format_pyramid_audit(nullptr, 0u, rus_diag, sizeof(rus_diag), nullptr);
        if (rus_diag[0]) log_newgame_diag("RGM_LOAD %s", rus_diag);
    }
}

// Standalone unit-test formatter (exercises the exact season_audit.log writer & summary logic)
static int write_synthetic_season_audit_for_test(const char* out_path, bool include_critical_sample) {
    if (!out_path || !out_path[0]) return -1;
    AuditLogBuf log;
    if (!log.init(16384u)) return -2;

    uint32_t crit = 0, warn = 0;
    char ymd[32] = {0};
    format_day_of_year_ymd(2025u, 202u, ymd, sizeof(ymd));

    log.appendf("================================================================================\r\n");
    log.appendf("SEASON AUDIT | Season 2025/26 | Trigger: ANNUAL_ROLLOVER | GameDate: %s (day=202)\r\n", ymd);
    log.appendf("================================================================================\r\n");
    log.appendf("[LEAGUE_INTEGRITY]\r\n");
    if (include_critical_sample) {
        log.appendf("  [CRITICAL_MISMATCH] Test Division (uid=999999, nat=68002129, non-stock): teams_count drifted expected=11 != actual=10\r\n");
        ++crit;
    }
    log.appendf("  Checked 248 active divisions across 206 countries: OK=%u | MISMATCH=%u | dup_uids=0 | ext_in_active=0 | reserve_clashes=0\r\n",
                include_critical_sample ? 247u : 248u, include_critical_sample ? 1u : 0u);

    log.appendf("[ROTATION_AUDIT]\r\n");
    log.appendf("  [68002129 / Gibraltar] out: College 1975 FC (uid=12345, nat=68002129, pos=11, rep=320) <-> in: Hound Dogs FC (uid=67890, nat=68002129, rep=85->335) [UPSET]\r\n");
    if (include_critical_sample) {
        log.appendf("  [68002128 / Kosovo] out: ClubA (uid=1, nat=68002128, pos=18, rep=400) <-> in: ForeignFC (uid=2, nat=802, rep=500->500) [CRITICAL_NAT_MISMATCH]\r\n");
        ++crit;
    }
    log.appendf("  Rotation totals: nations_rotated=%u | total_swaps=%u | upsets(rep<150)=1 | nat_mismatches=%u\r\n",
                include_critical_sample ? 2u : 1u, include_critical_sample ? 2u : 1u, include_critical_sample ? 1u : 0u);

    log.appendf("[CONTINENTAL_AUDIT]\r\n");
    log.appendf("  [UEFA] UEFA Champions League (uid=1301394): stages=4 | clubs=78 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  [CONMEBOL] Copa Libertadores (uid=102415): stages=3 | clubs=47 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  [AFC] AFC Champions League (uid=102412): stages=3 | clubs=40 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  [CAF] CAF Champions League (uid=131272): stages=3 | clubs=54 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  [CONCACAF] CONCACAF Champions Cup (uid=1301417): stages=2 | clubs=27 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  [OFC] OFC Champions League (uid=129986): stages=2 | clubs=18 | null_slots=0 | ext_clubs=0\r\n");
    log.appendf("  Continental totals: confeds_with_started_cups=6/6 (UEFA=1 CONMEBOL=1 AFC=1 CAF=1 CONCACAF=1 OFC=1) | tournaments=6 | null_slots=0 | ext_clubs=0\r\n");

    log.appendf("[WORLD_HEALTH]\r\n");
    log.appendf("  Active players=245120 | Free agents=18420 | Retired(this_season)=4120 (total_retired=52110) | New regens(this_season)=5380 (max_uid=2000005380)\r\n");
    log.appendf("  Last zlib-ng save (#1): compressed=18.42 MB (raw=54.10 MB) in 412 ms\r\n");
    log.appendf("AUDIT_SUMMARY: CRITICAL_ERRORS=%u | WARNINGS=%u | SEASON=2025/26 | audit_ms=14\r\n\r\n", crit, warn);

    // Truncate in unit test mode so test assertions are deterministic
    DeleteFileA(out_path);
    bool ok = log.flush_to_file(out_path);
    log.destroy();
    return ok ? static_cast<int>(crit) : -3;
}

#include "serbia_pyramid.h"
#include "ukraine_pyramid.h"
#include "germany_pyramid.h"
#include "italy_pyramid.h"
#include "russia_pyramid.h"
#include "fra_esp_modern_mod.h"
