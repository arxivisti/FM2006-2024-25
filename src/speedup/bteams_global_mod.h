// =============================================================================
// bteams_global_mod.h — Global B-Teams / II / U23 / Jong / Futures Engine Module
//                       (Shared across Stable Beta 0.1.34 & Experimental v0.2!)
// =============================================================================
// Extends FM 2006's native B-team rules (which natively recognize only same-CLUB
// multi-team reserves in CLUB.teams[1+]) to ALL verified independent-CLUB B-teams
// worldwide WITHOUT altering club UIDs, club names, logos, contracts, or history:
//
//   * 42 verified independent-CLUB B-team -> parent club pairs across 9 nations
//     (BEL: Club NXT, KRC Jong Genk, RSC Anderlecht Futures, SL16 FC;
//      POR: SL Benfica B, FC do Porto B, SC Braga B, Sporting CP B, Vitoria SC B;
//      RUS: FC Krasnodar-2, Spartak Moscow 2, Rodina-2, Saturn-2, Tyumen-2;
//      GER: 19 Oberliga/Verbandsliga/Landesliga II & III teams;
//      ESP: Real Oviedo Vetusta, Recreativo Granada, Real Sociedad C, Aviles B, Langreo B;
//      AUT: SV Ried II, Wolfsberger AC II [skipping independent FC Liefering];
//      FIN, USA, MEX) — plus ALL 336+ natively linked multi-team reserves!
//   * Zero false positives (explicitly excludes SSV Jeddeloh II, Willem II,
//     BSC Young Boys, Bohemians Praha 1905, Stade Brestois 29, KVC Jong Lede,
//     Jong Zulte, Quan Khu 2, FC Liefering, etc.).
//   * Hooks TEAM::get_parent_team (0x00A1E0B0) & TEAM::get_child_team (0x00A1E140)
//     under VEH protection so FM 2006's own native league promotion blocker,
//     playoff pass-down, and parent-relegation drop cascade work automatically!
//   * Enforces B-team promotion caps (never D1, never >= parent division, country
//     max tier caps) + blocks ALL B-teams/reserves from European competitions!
//   * Controlled by [BTeams] in fm2006_speedup.ini & env FM2006_NO_BTEAMS=1.
//   * 0 .dat edits required for linkage (0 UID drift, 100% reversible).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>
#include <atomic>
#include "bteams_links_data.h"

static constexpr uintptr_t VA_BT_TEAM_GET_PARENT    = 0x00A1E0B0u; // 6B: 83 EC 08 56 8B F1
static constexpr uintptr_t VA_BT_TEAM_GET_CHILD     = 0x00A1E140u; // 6B: 83 EC 08 56 8B F1
// v0.4.1.4: LEAGUE_STAGE::set_team_flags (0x00B0A420) call to SI::display_warning (0x00C61F60)
// showing legacy modal popup "B team relegated to actual division after league has finished"
// right before cleanly calling stage->update_table(1) at 0x00B0A527.
static constexpr uintptr_t VA_BT_LATE_RELEG_CALL    = 0x00B0A519u; // 5B: E8 42 7A 15 00 -> call 0x00C61F60
// v0.5.10: Native graphics picture resource hooks for B-team/U23 -> parent_club logo fallback
static constexpr uintptr_t VA_BT_HAS_PICTURE        = 0x00CAE6E0u; // 7B: 6A FF 68 0B 26 E0 00
static constexpr uintptr_t VA_BT_LOAD_PICTURE       = 0x00CAE860u; // 7B: 6A FF 68 54 26 E0 00

struct BTeamsConfig {
    bool enabled;
    bool block_promotion;
    bool enforce_parent_gap;
    bool block_euro_slots;
    bool block_cup_where_needed;
    bool logo_fallback;
    bool log_events;
};

static BTeamsConfig g_bteams_cfg = { true, true, true, true, true, true, true };
static bool g_bteams_cfg_loaded  = false;
static volatile uint32_t g_bteams_parent_hits      = 0;
static volatile uint32_t g_bteams_promo_blocks     = 0;
static volatile uint32_t g_bteams_euro_blocks      = 0;
static volatile uint32_t g_bteams_popup_suppressed = 0;
static std::atomic<uint32_t> g_bteams_logo_fallbacks{ 0u };
static bool              g_bteams_popup_patched    = false;

// v0.6.1 O(1) static open-addressed hash table for ALL 457 B-team pairs (0 heap allocs, 0 O(N) scans!)
static inline void bteams_ensure_o1_hash() {
    if (g_hdb_bteam_hash_ready == 2) return;
    if (InterlockedCompareExchange(&g_hdb_bteam_hash_ready, 1, 0) == 0) {
        for (int i = 0; i < kGlobalBTeamLinkCount; ++i) {
            hdb_bteam_hash_insert(g_hdb_b2p_hash, kGlobalBTeamLinks[i].b_club_uid, kGlobalBTeamLinks[i].parent_club_uid);
            hdb_bteam_hash_insert(g_hdb_p2b_hash, kGlobalBTeamLinks[i].parent_club_uid, kGlobalBTeamLinks[i].b_club_uid);
        }
        InterlockedExchange(&g_hdb_bteam_hash_ready, 2);
    } else {
        while (g_hdb_bteam_hash_ready != 2) Sleep(0);
    }
}

// O(log N) pure binary search lookup on sorted kGlobalBTeamLinks[] (457 verified FM24 pairs)
static inline const BTeamLinkEntry* bteams_find_by_b_uid(int32_t b_club_uid) {
    if (b_club_uid <= 0) return nullptr;
    int lo = 0, hi = kGlobalBTeamLinkCount - 1;
    while (lo <= hi) {
        int mid = lo + ((hi - lo) >> 1);
        int32_t v = kGlobalBTeamLinks[mid].b_club_uid;
        if (v == b_club_uid) return &kGlobalBTeamLinks[mid];
        if (v < b_club_uid) lo = mid + 1;
        else                hi = mid - 1;
    }
    return nullptr;
}

static inline int32_t bteams_lookup_parent_uid(int32_t b_club_uid) {
    if (b_club_uid <= 0) return 0;
    if (g_hdb_cfg.fast_bteam_cache) {
        bteams_ensure_o1_hash();
        return hdb_bteam_hash_probe(g_hdb_b2p_hash, b_club_uid);
    }
    const BTeamLinkEntry* e = bteams_find_by_b_uid(b_club_uid);
    return e ? e->parent_club_uid : 0;
}

static inline int32_t bteams_lookup_child_uid(int32_t parent_club_uid) {
    if (parent_club_uid <= 0) return 0;
    if (g_hdb_cfg.fast_bteam_cache) {
        bteams_ensure_o1_hash();
        return hdb_bteam_hash_probe(g_hdb_p2b_hash, parent_club_uid);
    }
    for (int i = 0; i < kGlobalBTeamLinkCount; ++i) {
        if (kGlobalBTeamLinks[i].parent_club_uid == parent_club_uid) {
            return kGlobalBTeamLinks[i].b_club_uid;
        }
    }
    return 0;
}

// Country-specific minimum allowed 0-based division level for a B-team:
//   0 = D1 (ALWAYS forbidden for B-teams!), 1 = D2 max (BEL/POR/ESP/RUS/NED/AUT/etc.),
//   2 = D3 max (GER 3. Liga, ITA Serie C, FRA National 1/2 -> D3+!)
static inline int32_t bteams_min_allowed_level(int32_t nat_uid) {
    if (nat_uid == 771 || nat_uid == 769) return 2; // GER, FRA: max D3 (3. Liga / National)
    return 1; // ITA (FIGC U23 -> max Serie B), BEL, POR, ESP, RUS, NED, AUT, SUI, NOR: max D2 (never D1!)
}

// Pure promotion gate: returns TRUE only if B-team at b_lvl_0based may promote to (b_lvl_0based - 1)!
static inline bool bteams_can_promote_pure(int32_t nat_uid,
                                           int32_t b_lvl_0based,
                                           int32_t parent_lvl_0based,
                                           bool    enforce_gap) {
    if (b_lvl_0based <= 1) return false; // Never promote into D1 (0)!
    int32_t target_lvl = b_lvl_0based - 1;
    if (target_lvl < bteams_min_allowed_level(nat_uid)) return false;
    if (enforce_gap && parent_lvl_0based >= 0 && target_lvl <= parent_lvl_0based) {
        return false; // Cannot enter same (or higher) division as parent!
    }
    return true;
}

// Pure domestic cup ban table (nations where B-teams are excluded from main national cup)
static inline bool bteams_is_cup_banned_nation(int32_t nat_uid) {
    switch (nat_uid) {
        case 771: // GER (DFB-Pokal)
        case 796: // ESP (Copa del Rey)
        case 757: // BEL (Croky Cup)
        case 788: // POR (Taca de Portugal)
        case 791: // RUS (Russian Cup)
        case 784: // NED (KNVB Beker)
        case 776: // ITA (Coppa Italia)
        case 755: // AUT (OFB-Cup)
        case 769: // FRA (Coupe de France)
        case 798: // SUI (Swiss Cup)
        case 800: // UKR (Ukrainian Cup)
            return true;
        default:
            return false;
    }
}

// Pure European competition gate (100% synced with Block 0B!)
static inline bool bteams_should_block_euro_pure(bool has_parent_link, int32_t team_type, bool is_b_club_uid) {
    return has_parent_link || (team_type != 0) || is_b_club_uid;
}

static void bteams_load_ini_config() {
    if (g_bteams_cfg_loaded) return;
    g_bteams_cfg_loaded = true;
    g_bteams_cfg = { true, true, true, true, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_BTEAMS", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_bteams_cfg = { false, false, false, false, false, false, false };
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&bteams_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_bteams_cfg.enabled               = GetPrivateProfileIntA("BTeams", "enabled",               1, ini_path) != 0;
                g_bteams_cfg.block_promotion       = GetPrivateProfileIntA("BTeams", "block_promotion",       1, ini_path) != 0;
                g_bteams_cfg.enforce_parent_gap    = GetPrivateProfileIntA("BTeams", "enforce_parent_gap",    1, ini_path) != 0;
                g_bteams_cfg.block_euro_slots      = GetPrivateProfileIntA("BTeams", "block_euro_slots",      1, ini_path) != 0;
                g_bteams_cfg.block_cup_where_needed= GetPrivateProfileIntA("BTeams", "block_cup_where_needed",1, ini_path) != 0;
                g_bteams_cfg.logo_fallback         = GetPrivateProfileIntA("BTeams", "logo_fallback",         1, ini_path) != 0;
                g_bteams_cfg.log_events            = GetPrivateProfileIntA("BTeams", "log_events",            1, ini_path) != 0;
            }
        }
    }
}

static inline void* bteams_resolve_club_first_team(int32_t club_uid) {
    if (club_uid <= 0) return nullptr;
    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db)) return nullptr;
    void* club = hook_find_by_uid(club_db, nullptr, club_uid);
    if (!is_plausible_ptr(club)) return nullptr;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t cnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
    if (cnt <= 0 || cnt > 16) return nullptr;
    void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
    if (!is_plausible_ptr(teams)) return nullptr;
    void* t0 = teams[0];
    return is_plausible_ptr(t0) ? t0 : nullptr;
}

using BtTeamRelFn = void* (__thiscall*)(void* team);
static BtTeamRelFn g_orig_bt_get_parent = nullptr;
static BtTeamRelFn g_orig_bt_get_child  = nullptr;

struct BtRelCtx { void* team; void* out; };

static void __cdecl bt_get_parent_inner(void* raw) {
    auto* c = reinterpret_cast<BtRelCtx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 0u) return; // national team
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return;
    int32_t cuid = safe_get_uid(club);
    int32_t puid = bteams_lookup_parent_uid(cuid);
    if (puid > 0) {
        c->out = bteams_resolve_club_first_team(puid);
        if (c->out) ++g_bteams_parent_hits;
    }
}

static void __cdecl bt_get_child_inner(void* raw) {
    auto* c = reinterpret_cast<BtRelCtx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 0u) return;
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return;
    int32_t puid = safe_get_uid(club);
    int32_t buid = bteams_lookup_child_uid(puid);
    if (buid > 0) {
        c->out = bteams_resolve_club_first_team(buid);
    }
}

static void* __fastcall hook_bt_team_get_parent(void* team, void* /*edx*/) {
    void* orig = g_orig_bt_get_parent ? g_orig_bt_get_parent(team) : nullptr;
    if (orig || !era_is_modern_formats() || !g_bteams_cfg.enabled || !is_plausible_ptr(team)) return orig;
    if (g_hdb_cfg.fast_bteam_cache) {
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
        if (tb[0x40] != 0u) return nullptr; // national team: O(1) instant exit!
        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        if (!is_plausible_ptr(club)) return nullptr;
        const int32_t cuid = call_get_uid(club);
        void* cached = nullptr;
        if (hdb_bteam_ptr_cache_get(g_hdb_bt_parent_ptr, team, cuid, &cached)) {
            if (cached) ++g_bteams_parent_hits;
            return cached;
        }
        int32_t puid = bteams_lookup_parent_uid(cuid);
        if (puid <= 0) {
            hdb_bteam_ptr_cache_put(g_hdb_bt_parent_ptr, team, cuid, nullptr);
            return nullptr;
        }
        BtRelCtx ctx{ team, nullptr };
        if (run_guarded_call(&bt_get_parent_inner, &ctx)) {
            hdb_bteam_ptr_cache_put(g_hdb_bt_parent_ptr, team, cuid, ctx.out);
            return ctx.out;
        }
        return nullptr;
    }
    BtRelCtx ctx{ team, nullptr };
    if (run_guarded_call(&bt_get_parent_inner, &ctx) && ctx.out) return ctx.out;
    return nullptr;
}

static void* __fastcall hook_bt_team_get_child(void* team, void* /*edx*/) {
    void* orig = g_orig_bt_get_child ? g_orig_bt_get_child(team) : nullptr;
    if (orig || !era_is_modern_formats() || !g_bteams_cfg.enabled || !is_plausible_ptr(team)) return orig;
    if (g_hdb_cfg.fast_bteam_cache) {
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
        if (tb[0x40] != 0u) return nullptr;
        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        if (!is_plausible_ptr(club)) return nullptr;
        const int32_t puid = call_get_uid(club);
        void* cached = nullptr;
        if (hdb_bteam_ptr_cache_get(g_hdb_bt_child_ptr, team, puid, &cached)) {
            return cached;
        }
        int32_t buid = bteams_lookup_child_uid(puid);
        if (buid <= 0) {
            hdb_bteam_ptr_cache_put(g_hdb_bt_child_ptr, team, puid, nullptr);
            return nullptr;
        }
        BtRelCtx ctx{ team, nullptr };
        if (run_guarded_call(&bt_get_child_inner, &ctx)) {
            hdb_bteam_ptr_cache_put(g_hdb_bt_child_ptr, team, puid, ctx.out);
            return ctx.out;
        }
        return nullptr;
    }
    BtRelCtx ctx{ team, nullptr };
    if (run_guarded_call(&bt_get_child_inner, &ctx) && ctx.out) return ctx.out;
    return nullptr;
}

// Called from hook_eur_set_cont_cup (0x00B5EC00) in world_leagues_mod.h (ZERO double-hooking!)
static inline bool bteams_should_block_euro_team(void* team) {
    if (!era_is_modern_formats() || !g_bteams_cfg.enabled || !g_bteams_cfg.block_euro_slots || !is_plausible_ptr(team)) return false;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    if (tb[0x40] != 0u) return false;
    int32_t ttype = *reinterpret_cast<const int32_t*>(tb + 0x3C);
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    int32_t cuid = is_plausible_ptr(club) ? safe_get_uid(club) : 0;
    bool is_b_uid = (bteams_lookup_parent_uid(cuid) > 0);
    void* parent = hook_bt_team_get_parent(team, nullptr);
    if (bteams_should_block_euro_pure(is_plausible_ptr(parent), ttype, is_b_uid)) {
        uint32_t n = ++g_bteams_euro_blocks;
        if (g_bteams_cfg.log_events && n <= 32u) {
            log_newgame_diag("BTEAMS_EURO_BLOCK #%u: blocked club_uid=%d (ttype=%d has_parent=%d) from continental cup",
                             static_cast<unsigned>(n), cuid, ttype, is_plausible_ptr(parent) ? 1 : 0);
        }
        return true;
    }
    return false;
}

static inline int32_t bteams_read_comp_level_0based(const uint8_t* comp) {
    if (!is_plausible_ptr(comp)) return -1;
    // OOB-safe dispatch via vtable[+0xF4]: reads [+0xB8] on active COMP_ACTIVE and [+0x74] on inactive base COMP!
    uint8_t lv = fm_read_comp_div_level_0based(comp);
    if (lv < 20u) return static_cast<int32_t>(lv);
    // Fallback for zero-vtable unit-test stubs that populate [+0xB8] directly
    void* const* vt = *reinterpret_cast<void* const* const*>(comp);
    if (!is_plausible_ptr(vt)) {
        int8_t lvB8 = static_cast<int8_t>(comp[0xB8]);
        if (lvB8 >= 0 && lvB8 < 20) return static_cast<int32_t>(lvB8);
    }
    return -1;
}

// Called from hook_ls_init_b_flags & hook_ls_check_finished in germany_pyramid.h (ZERO double-hooking!)
// Enforces global B-team promotion blocks for ALL nations (BEL D2, POR D2, RUS D3, ESP D3, AUT D3, GER D3-D6, UKR D3, etc.)!
static void __cdecl bteams_enforce_stage_promo_inner(void* raw) {
    uint8_t* s = reinterpret_cast<uint8_t*>(raw);
    if (!is_plausible_ptr(s)) return;
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n_rows <= 0 || n_rows > 64) return;
    uint8_t* rows    = *reinterpret_cast<uint8_t* const*>(s + 0x1C);
    uint8_t* my_comp = *reinterpret_cast<uint8_t* const*>(s + 0x18);
    if (!is_plausible_ptr(rows) || !is_plausible_ptr(my_comp)) return;

    void* my_nat = *reinterpret_cast<void* const*>(my_comp + 0x58);
    if (!is_plausible_ptr(my_nat)) return;
    int32_t nat_uid = safe_get_uid(my_nat);
    int32_t my_lvl  = bteams_read_comp_level_0based(my_comp);
    if (my_lvl <= 0 || my_lvl > 10) return; // D1 has no promotion upward

    for (int i = 0; i < n_rows; ++i) {
        uint8_t* row = rows + i * 0x4C;
        uint8_t  flg = row[0x42];
        // Bit 0x10 = can promote, bit 0x08 = pending parent-check wait; skip if already cleared
        if ((flg & 0x18u) == 0u) continue;
        void* team = *reinterpret_cast<void* const*>(row);
        if (!is_plausible_ptr(team)) continue;
        uint8_t* pteam = reinterpret_cast<uint8_t*>(hook_bt_team_get_parent(team, nullptr));
        if (!is_plausible_ptr(pteam)) continue;

        int32_t parent_lvl = -1;
        uint8_t* pcomp = *reinterpret_cast<uint8_t* const*>(pteam + 0x54);
        if (is_plausible_ptr(pcomp) && *reinterpret_cast<void* const*>(pcomp + 0x58) == my_nat) {
            parent_lvl = bteams_read_comp_level_0based(pcomp);
        }

        if (!bteams_can_promote_pure(nat_uid, my_lvl, parent_lvl, g_bteams_cfg.enforce_parent_gap)) {
            row[0x42] = static_cast<uint8_t>(flg & 0xE7u); // clear bits 0x10 & 0x08 -> pass promo/PO to next club!
            uint32_t n = ++g_bteams_promo_blocks;
            if (g_bteams_cfg.log_events && n <= 40u) {
                log_newgame_diag("BTEAMS_PROMO_BLOCK #%u: nat=%d comp_uid=%d lvl=%d parent_lvl=%d team_uid=%d -> promotion blocked (slot passed down)",
                                 static_cast<unsigned>(n), nat_uid, safe_get_uid(my_comp), my_lvl, parent_lvl, safe_get_uid(team));
            }
        }
    }
}

static inline void bteams_enforce_stage_promo_blocks(void* stage) {
    if (!g_bteams_cfg.enabled || !g_bteams_cfg.block_promotion || !is_plausible_ptr(stage)) return;
    run_guarded_call(&bteams_enforce_stage_promo_inner, stage);
}

// v0.4.1.4: Clean __cdecl replacement for call 0x00C61F60 at 0x00B0A519.
// Suppresses the legacy developer warning modal ("B team relegated to actual division after league
// has finished") while preserving 100% of native caller cleanup (add esp, 0xC) and stage->update_table(1)!
static void __cdecl hook_bt_suppress_late_releg_popup(int /*sev*/, const char* msg, int /*arg3*/) {
    uint32_t n = ++g_bteams_popup_suppressed;
    if (g_bteams_cfg.log_events && n <= 32u) {
        log_newgame_diag("BTEAMS_LATE_RELEG_POPUP_SUPPRESSED #%u: suppressed modal warning ('%s'); native stage->update_table(1) continues cleanly",
                         static_cast<unsigned>(n),
                         is_plausible_ptr(msg) ? msg : "B team relegated after league finished");
    }
}

static inline bool bteams_patch_late_releg_popup_site() {
    uint8_t* site = reinterpret_cast<uint8_t*>(VA_BT_LATE_RELEG_CALL);
    static const uint8_t kExpect[5] = { 0xE8, 0x42, 0x7A, 0x15, 0x00 };
    if (memcmp(site, kExpect, 5) != 0) return false;
    int32_t rel = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&hook_bt_suppress_late_releg_popup) - (VA_BT_LATE_RELEG_CALL + 5u));
    DWORD old = 0;
    if (!VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    site[0] = 0xE8u;
    memcpy(site + 1, &rel, 4);
    VirtualProtect(site, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 5);
    g_bteams_popup_patched = true;
    return true;
}

// =============================================================================
// Native B-Team / U23 Parent-Club Logo Fallback (v0.5.10 — ZERO PNGs added!)
// =============================================================================
// Hooks SIOS::has_picture (0x00CAE6E0) & SIOS::load_picture (0x00CAE860).
// Calls original FIRST so ordinary clubs AND B-teams with own custom logos are
// 100% untouched. Only when the lookup FAILS for a club logo/icon/background
// path ("pictures/club/<b_uid>/logo|icon|...") does it rewrite <b_uid> to
// <parent_club_uid> and retry once with zero heap allocations.

static inline wchar_t bt_ascii_lower(wchar_t c) {
    return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c + (L'a' - L'A')) : c;
}

static inline bool bt_wstarts_ci(const wchar_t* s, const wchar_t* prefix, size_t* out_len = nullptr) {
    size_t i = 0;
    while (prefix[i] != 0) {
        if (s[i] == 0) return false;
        wchar_t a = bt_ascii_lower(s[i]);
        wchar_t b = bt_ascii_lower(prefix[i]);
        if (a == L'\\') a = L'/';
        if (a != b) return false;
        ++i;
    }
    if (out_len) *out_len = i;
    return true;
}

// Pure unit-testable path rewriter:
//   "pictures/club/1900334077/logo"           -> "pictures/club/1106/logo" (Atalanta U23 -> Atalanta BC)
//   "pictures/club/1900022413/icon"           -> "pictures/club/186/icon"  (Club NXT -> Club Brugge)
//   "pictures/club/1900173150/logo/huge"      -> "pictures/club/256/logo/huge" (RSCA Futures -> Anderlecht)
//   "pictures/club/1106/logo" (normal club)   -> false (untouched!)
//   "pictures/club/1900334077/kits/home"      -> false (only logo/icon/background!)
static inline bool bteams_rewrite_logo_path_pure(const wchar_t* in_path, size_t in_len,
                                                 wchar_t* out_path, size_t out_cap,
                                                 int32_t* out_club_uid = nullptr,
                                                 int32_t* out_parent_uid = nullptr,
                                                 int32_t  override_parent_uid = 0) {
    if (out_club_uid)   *out_club_uid = 0;
    if (out_parent_uid) *out_parent_uid = 0;
    if (!in_path || in_len < 18u || in_len > 220u || !out_path || out_cap < 32u) return false;

    wchar_t norm[240];
    if (in_len >= sizeof(norm) / sizeof(norm[0])) return false;
    for (size_t i = 0; i < in_len; ++i) norm[i] = in_path[i];
    norm[in_len] = 0;

    size_t pfx_len = 0;
    if (bt_wstarts_ci(norm, L"pictures/club/", &pfx_len)) {
        // ok
    } else if (bt_wstarts_ci(norm, L"graphics/pictures/club/", &pfx_len)) {
        // ok
    } else {
        return false;
    }

    // Parse decimal club UID immediately after "pictures/club/"
    size_t dig_start = pfx_len;
    size_t p = dig_start;
    uint64_t val = 0;
    while (p < in_len && norm[p] >= L'0' && norm[p] <= L'9') {
        val = val * 10u + static_cast<uint64_t>(norm[p] - L'0');
        if (val > 2147483647ull) return false;
        ++p;
    }
    if (p == dig_start || p >= in_len || (norm[p] != L'/' && norm[p] != L'\\')) return false;

    const wchar_t* suffix = norm + p; // starts with '/'
    if (!bt_wstarts_ci(suffix, L"/logo") &&
        !bt_wstarts_ci(suffix, L"/icon") &&
        !bt_wstarts_ci(suffix, L"/background")) {
        return false;
    }

    int32_t club_uid = static_cast<int32_t>(val);
    int32_t parent_uid = (override_parent_uid > 0) ? override_parent_uid : bteams_lookup_parent_uid(club_uid);
    if (parent_uid <= 0 || parent_uid == club_uid) return false;

    wchar_t puid_buf[16];
    int puid_len = swprintf(puid_buf, 16, L"%d", parent_uid);
    if (puid_len <= 0) return false;

    size_t suf_len = in_len - p;
    size_t total_len = pfx_len + static_cast<size_t>(puid_len) + suf_len;
    if (total_len + 1u > out_cap) return false;

    memcpy(out_path, norm, pfx_len * sizeof(wchar_t));
    memcpy(out_path + pfx_len, puid_buf, static_cast<size_t>(puid_len) * sizeof(wchar_t));
    memcpy(out_path + pfx_len + puid_len, suffix, (suf_len + 1u) * sizeof(wchar_t));

    if (out_club_uid)   *out_club_uid   = club_uid;
    if (out_parent_uid) *out_parent_uid = parent_uid;
    return true;
}

#pragma pack(push, 1)
struct BtSiStringData {
    uint16_t       ref_cnt;
    uint16_t       pool_idx;
    uint16_t       len;
    uint16_t       cap;
    const wchar_t* wbuf;
};
struct BtFakePathNode {
    uint32_t        pad0;
    uint32_t        pad4;
    BtSiStringData* str_data; // [node + 8] read by 0x00CAE718 / 0x00CAE8A6 -> 0x00C50C90
};
struct BtSiImageHandle {
    uint32_t vt;
    void*    img;
};
#pragma pack(pop)

using BtHasPictureFn  = uint8_t          (__cdecl*)(const void* const* node_handle);
using BtLoadPictureFn = BtSiImageHandle* (__cdecl*)(BtSiImageHandle* out_ret, const void* const* node_handle,
                                                    int32_t a3, int32_t a4, uint32_t a5);

static BtHasPictureFn  g_orig_bt_has_picture  = nullptr;
static BtLoadPictureFn g_orig_bt_load_picture = nullptr;

static inline bool bt_extract_node_path_view(const void* const* node_handle,
                                             const wchar_t** out_wbuf, uint16_t* out_len) {
    if (!is_plausible_ptr(const_cast<void*>(reinterpret_cast<const void*>(node_handle)))) return false;
    const uint8_t* node = reinterpret_cast<const uint8_t*>(*node_handle);
    if (!is_plausible_ptr(const_cast<uint8_t*>(node))) return false;
    const BtSiStringData* sd = *reinterpret_cast<const BtSiStringData* const*>(node + 8u);
    if (!is_plausible_ptr(const_cast<BtSiStringData*>(sd))) return false;
    if (sd->len == 0u || sd->len > 220u || !is_plausible_ptr(const_cast<wchar_t*>(sd->wbuf))) return false;
    *out_wbuf = sd->wbuf;
    *out_len  = sd->len;
    return true;
}

// Pure unit-testable National Team logo/icon -> Nation Federation logo fallback:
//   Ensures Montenegro (68002127 -> FSCG 62002127.png), Kosovo (68002128), Gibraltar (68002129),
//   and Serbia (802) display their authentic federation crest on National Team headers when
//   "pictures/team/<uid>/logo|icon" has no direct team entry (only "nation/<uid>/logo|fed_icon").
static inline bool bteams_rewrite_nt_logo_path_pure(const wchar_t* in_path, size_t in_len,
                                                    wchar_t* out_path, size_t out_cap,
                                                    int32_t* out_uid = nullptr) {
    if (out_uid) *out_uid = 0;
    if (!in_path || in_len < 18u || in_len > 220u || !out_path || out_cap < 40u) return false;
    wchar_t norm[240];
    if (in_len >= sizeof(norm) / sizeof(norm[0])) return false;
    for (size_t i = 0; i < in_len; ++i) norm[i] = in_path[i];
    norm[in_len] = 0;

    size_t pfx_len = 0u;
    bool has_gfx = false;
    if (bt_wstarts_ci(norm, L"pictures/team/", &pfx_len)) {
        has_gfx = false;
    } else if (bt_wstarts_ci(norm, L"graphics/pictures/team/", &pfx_len)) {
        has_gfx = true;
    } else {
        return false;
    }

    size_t dig0 = pfx_len, p = dig0;
    uint64_t val = 0u;
    while (p < in_len && norm[p] >= L'0' && norm[p] <= L'9') {
        val = val * 10u + static_cast<uint64_t>(norm[p] - L'0');
        if (val > 2147483647ull) return false;
        ++p;
    }
    if (p == dig0 || p >= in_len || (norm[p] != L'/' && norm[p] != L'\\')) return false;

    int32_t uid = static_cast<int32_t>(val);
    if (uid != 68002127 && uid != 68002128 && uid != 68002129 && uid != 802) return false;

    const wchar_t* suffix = norm + p;
    const wchar_t* target_suf = nullptr;
    if (bt_wstarts_ci(suffix, L"/logo"))      target_suf = suffix; // keeps "/logo" or "/logo/huge"
    else if (bt_wstarts_ci(suffix, L"/icon")) target_suf = L"/fed_icon";
    else return false;

    _snwprintf(out_path, out_cap - 1u, L"%lspictures/nation/%d%ls",
               has_gfx ? L"graphics/" : L"", uid, target_suf);
    out_path[out_cap - 1u] = L'\0';
    if (out_uid) *out_uid = uid;
    return true;
}

static uint8_t __cdecl hook_bt_has_picture(const void* const* node_handle) {
    static thread_local bool t_in_has = false;
    if (!t_in_has && g_orig_bt_has_picture) {
        const wchar_t* wbuf = nullptr;
        uint16_t wlen = 0;
        if (bt_extract_node_path_view(node_handle, &wbuf, &wlen)) {
            wchar_t era_rel[256] = {};
            int32_t remapped_face_uid = 0;
            // Module 54: Dynamic Era Portraits (Tier 1 era_graphics.ini -> Tier 2 era_YYYY/players/)
            bool deg_person_force_modern = false;
            int32_t deg_person_remapped = 0;
            if (deg_prepare_person_override_rel_live(wbuf, wlen, era_rel, 256,
                                                     &deg_person_force_modern, &deg_person_remapped)) {
                BtSiStringData dsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode dfn{ 0u, 0u, &dsd };
                const void* dfn_ptr = &dfn;
                t_in_has = true;
                uint8_t dres = g_orig_bt_has_picture(&dfn_ptr);
                t_in_has = false;
                if (dres != 0u) return dres;
            }
            if (deg_person_force_modern) {
                remapped_face_uid = deg_person_remapped;
            } else if (era_face_prepare_override_rel_live(wbuf, wlen, era_rel, 256, &remapped_face_uid)) {
                BtSiStringData esd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode efn{ 0u, 0u, &esd };
                const void* efn_ptr = &efn;
                t_in_has = true;
                uint8_t eres = g_orig_bt_has_picture(&efn_ptr);
                t_in_has = false;
                if (eres != 0u) return eres;
            }
            if (remapped_face_uid > 0) {
                for (int att = 0; att < 2; ++att) {
                    wchar_t mrel[256] = {};
                    if (!era_build_modern_portrait_fallback_pure(remapped_face_uid, att, mrel, 256)) break;
                    BtSiStringData msd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(mrel)), 256u, mrel };
                    BtFakePathNode mfn{ 0u, 0u, &msd };
                    const void* mfn_ptr = &mfn;
                    t_in_has = true;
                    uint8_t mres = g_orig_bt_has_picture(&mfn_ptr);
                    t_in_has = false;
                    if (mres != 0u) return mres;
                }
                return 0u; // Never display the replaced random donor's face on a historical regen!
            }
            // Block unvalidated bare-UID leakage into modern data/graphics/pictures/faces/ for 1999/00!
            // (Explicit Tier 1 MODERN rules in era_graphics.ini override this guard cleanly.)
            int32_t q_person_uid = 0;
            if (!deg_person_force_modern &&
                era_parse_person_portrait_uid_pure(wbuf, wlen, &q_person_uid) &&
                era_should_block_modern_face_fallback_pure(g_era.start_year, g_era.gfx_overlay_present, remapped_face_uid)) {
                return 0u;
            }
            // Module 54: Dynamic Era Graphics (Tier 1 exact year transitions -> Tier 2 era_YYYY packs)
            bool deg_force_modern = false;
            if (deg_prepare_override_rel_live(wbuf, wlen, era_rel, 256, &deg_force_modern)) {
                BtSiStringData dsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode dfn{ 0u, 0u, &dsd };
                const void* dfn_ptr = &dfn;
                t_in_has = true;
                uint8_t dres = g_orig_bt_has_picture(&dfn_ptr);
                t_in_has = false;
                if (dres != 0u) return dres;
            }
            // Strict highest-priority retro club/comp/nation logo & kit overlay (overlay_map.tsv)!
            // Respects Tier 1 MODERN sentinels and year-gates 1999_00 static logos so they evolve cleanly!
            DegCategory deg_q_cat = DEG_CAT_NONE;
            int32_t     deg_q_uid = 0;
            DegSlot     deg_q_slot = DEG_SLOT_ANY;
            deg_parse_gfx_path_pure(wbuf, wlen, &deg_q_cat, &deg_q_uid, &deg_q_slot);
            if (!deg_force_modern &&
                deg_allow_static_overlay_pure(deg_is_enabled(), deg_get_live_effective_year(), deg_q_cat) &&
                era_gfx_overlay_prepare_rel_live(wbuf, wlen, era_rel, 256)) {
                BtSiStringData osd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode ofn{ 0u, 0u, &osd };
                const void* ofn_ptr = &ofn;
                t_in_has = true;
                uint8_t ores = g_orig_bt_has_picture(&ofn_ptr);
                t_in_has = false;
                if (ores != 0u) return ores;
            }
        }
    }

    uint8_t ok = g_orig_bt_has_picture ? g_orig_bt_has_picture(node_handle) : 0u;
    if (ok != 0u || !g_orig_bt_has_picture || t_in_has) return ok;

    const wchar_t* wbuf = nullptr;
    uint16_t wlen = 0;
    if (!bt_extract_node_path_view(node_handle, &wbuf, &wlen)) return 0u;

    // National Team logo/icon -> Nation Federation logo fallback (e.g. Montenegro 68002127 -> FSCG!)
    wchar_t nt_buf[256];
    int32_t nt_uid = 0;
    if (bteams_rewrite_nt_logo_path_pure(wbuf, wlen, nt_buf, 256, &nt_uid)) {
        BtSiStringData nsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(nt_buf)), 256u, nt_buf };
        BtFakePathNode nfn{ 0u, 0u, &nsd };
        const void* nfn_ptr = &nfn;
        t_in_has = true;
        uint8_t nres = g_orig_bt_has_picture(&nfn_ptr);
        t_in_has = false;
        if (nres != 0u) return nres;
    }

    if (!g_bteams_cfg.enabled || !g_bteams_cfg.logo_fallback) return 0u;

    wchar_t fb_buf[256];
    int32_t cuid = 0, puid = 0;
    if (!bteams_rewrite_logo_path_pure(wbuf, wlen, fb_buf, 256, &cuid, &puid)) return 0u;

    BtSiStringData sd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(fb_buf)), 256u, fb_buf };
    BtFakePathNode fn{ 0u, 0u, &sd };
    const void* fn_ptr = &fn;
    t_in_has = true;
    uint8_t res = g_orig_bt_has_picture(&fn_ptr);
    t_in_has = false;
    if (res != 0u) {
        uint32_t n = g_bteams_logo_fallbacks.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (g_bteams_cfg.log_events && n <= 24u) {
            log_newgame_diag("BTEAMS_LOGO_FALLBACK #%u (has_picture): club_uid=%d -> parent_uid=%d",
                             static_cast<unsigned>(n), cuid, puid);
        }
    }
    return res;
}

static BtSiImageHandle* __cdecl hook_bt_load_picture(BtSiImageHandle* out_ret, const void* const* node_handle,
                                                     int32_t a3, int32_t a4, uint32_t a5) {
    static thread_local bool t_in_load = false;
    if (!t_in_load && g_orig_bt_load_picture) {
        const wchar_t* wbuf = nullptr;
        uint16_t wlen = 0;
        if (bt_extract_node_path_view(node_handle, &wbuf, &wlen)) {
            wchar_t era_rel[256] = {};
            int32_t remapped_face_uid = 0;
            // Module 54: Dynamic Era Portraits (Tier 1 era_graphics.ini -> Tier 2 era_YYYY/players/)
            bool deg_person_force_modern = false;
            int32_t deg_person_remapped = 0;
            if (deg_prepare_person_override_rel_live(wbuf, wlen, era_rel, 256,
                                                     &deg_person_force_modern, &deg_person_remapped)) {
                BtSiStringData dsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode dfn{ 0u, 0u, &dsd };
                const void* dfn_ptr = &dfn;
                t_in_load = true;
                BtSiImageHandle* dres = g_orig_bt_load_picture(out_ret, &dfn_ptr, a3, a4, a5);
                t_in_load = false;
                if (dres && dres->img != nullptr) {
                    g_era_face_overrides.fetch_add(1u, std::memory_order_relaxed);
                    return dres;
                }
            }
            if (deg_person_force_modern) {
                remapped_face_uid = deg_person_remapped;
            } else if (era_face_prepare_override_rel_live(wbuf, wlen, era_rel, 256, &remapped_face_uid)) {
                BtSiStringData esd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode efn{ 0u, 0u, &esd };
                const void* efn_ptr = &efn;
                t_in_load = true;
                BtSiImageHandle* eres = g_orig_bt_load_picture(out_ret, &efn_ptr, a3, a4, a5);
                t_in_load = false;
                if (eres && eres->img != nullptr) {
                    g_era_face_overrides.fetch_add(1u, std::memory_order_relaxed);
                    return eres;
                }
            }
            if (remapped_face_uid > 0) {
                for (int att = 0; att < 2; ++att) {
                    wchar_t mrel[256] = {};
                    if (!era_build_modern_portrait_fallback_pure(remapped_face_uid, att, mrel, 256)) break;
                    BtSiStringData msd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(mrel)), 256u, mrel };
                    BtFakePathNode mfn{ 0u, 0u, &msd };
                    const void* mfn_ptr = &mfn;
                    t_in_load = true;
                    BtSiImageHandle* mres = g_orig_bt_load_picture(out_ret, &mfn_ptr, a3, a4, a5);
                    t_in_load = false;
                    if (mres && mres->img != nullptr) {
                        g_era_face_overrides.fetch_add(1u, std::memory_order_relaxed);
                        return mres;
                    }
                }
                if (out_ret) { out_ret->vt = 0u; out_ret->img = nullptr; }
                return out_ret; // Never fall back to replaced donor's face!
            }
            // Block unvalidated bare-UID leakage into modern data/graphics/pictures/faces/ for 1999/00!
            // (Explicit Tier 1 MODERN rules in era_graphics.ini override this guard cleanly.)
            int32_t q_person_uid = 0;
            if (!deg_person_force_modern &&
                era_parse_person_portrait_uid_pure(wbuf, wlen, &q_person_uid) &&
                era_should_block_modern_face_fallback_pure(g_era.start_year, g_era.gfx_overlay_present, remapped_face_uid)) {
                if (out_ret) { out_ret->vt = 0u; out_ret->img = nullptr; }
                return out_ret;
            }
            // Module 54: Dynamic Era Graphics (Tier 1 exact year transitions -> Tier 2 era_YYYY packs)
            bool deg_force_modern = false;
            if (deg_prepare_override_rel_live(wbuf, wlen, era_rel, 256, &deg_force_modern)) {
                BtSiStringData dsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode dfn{ 0u, 0u, &dsd };
                const void* dfn_ptr = &dfn;
                t_in_load = true;
                BtSiImageHandle* dres = g_orig_bt_load_picture(out_ret, &dfn_ptr, a3, a4, a5);
                t_in_load = false;
                if (dres && dres->img != nullptr) {
                    return dres;
                }
                static std::atomic<uint32_t> s_deg_load_fails{ 0u };
                uint32_t fn = s_deg_load_fails.fetch_add(1u, std::memory_order_relaxed) + 1u;
                if (fn <= 24u) {
                    char req8[160] = {}, rel8[160] = {};
                    WideCharToMultiByte(CP_UTF8, 0, wbuf, static_cast<int>(wlen), req8, 159, nullptr, nullptr);
                    WideCharToMultiByte(CP_UTF8, 0, era_rel, -1, rel8, 159, nullptr, nullptr);
                    log_newgame_diag("DEG_LOAD_FAIL #%u: req='%s' -> rel='%s' eff_yr=%u row_yr=%d",
                                     static_cast<unsigned>(fn), req8, rel8,
                                     static_cast<unsigned>(deg_get_live_effective_year()),
                                     g_era_gfx_row_year_override);
                }
            }
            // Strict highest-priority retro club/comp/nation logo & kit overlay (overlay_map.tsv)!
            // Respects Tier 1 MODERN sentinels and year-gates 1999_00 static logos so they evolve cleanly!
            DegCategory deg_q_cat = DEG_CAT_NONE;
            int32_t     deg_q_uid = 0;
            DegSlot     deg_q_slot = DEG_SLOT_ANY;
            deg_parse_gfx_path_pure(wbuf, wlen, &deg_q_cat, &deg_q_uid, &deg_q_slot);
            if (!deg_force_modern &&
                deg_allow_static_overlay_pure(deg_is_enabled(), deg_get_live_effective_year(), deg_q_cat) &&
                era_gfx_overlay_prepare_rel_live(wbuf, wlen, era_rel, 256)) {
                BtSiStringData osd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(era_rel)), 256u, era_rel };
                BtFakePathNode ofn{ 0u, 0u, &osd };
                const void* ofn_ptr = &ofn;
                t_in_load = true;
                BtSiImageHandle* ores = g_orig_bt_load_picture(out_ret, &ofn_ptr, a3, a4, a5);
                t_in_load = false;
                if (ores && ores->img != nullptr) {
                    g_era_gfx_ov_hits.fetch_add(1u, std::memory_order_relaxed);
                    return ores;
                }
            }
        }
    }

    BtSiImageHandle* res = g_orig_bt_load_picture
        ? g_orig_bt_load_picture(out_ret, node_handle, a3, a4, a5) : out_ret;
    if (!res || res->img != nullptr || !g_orig_bt_load_picture || t_in_load) {
        return res;
    }

    const wchar_t* wbuf = nullptr;
    uint16_t wlen = 0;
    if (!bt_extract_node_path_view(node_handle, &wbuf, &wlen)) return res;

    // National Team logo/icon -> Nation Federation logo fallback (Montenegro FSCG, Kosovo, Gibraltar, Serbia)
    wchar_t nt_buf[256];
    int32_t nt_uid = 0;
    if (bteams_rewrite_nt_logo_path_pure(wbuf, wlen, nt_buf, 256, &nt_uid)) {
        BtSiStringData nsd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(nt_buf)), 256u, nt_buf };
        BtFakePathNode nfn{ 0u, 0u, &nsd };
        const void* nfn_ptr = &nfn;
        t_in_load = true;
        BtSiImageHandle* nres = g_orig_bt_load_picture(out_ret, &nfn_ptr, a3, a4, a5);
        t_in_load = false;
        if (nres && nres->img != nullptr) return nres;
    }

    if (!g_bteams_cfg.enabled || !g_bteams_cfg.logo_fallback) return res;

    wchar_t fb_buf[256];
    int32_t cuid = 0, puid = 0;
    if (!bteams_rewrite_logo_path_pure(wbuf, wlen, fb_buf, 256, &cuid, &puid)) return res;

    BtSiStringData sd{ 0xFFFFu, 0u, static_cast<uint16_t>(wcslen(fb_buf)), 256u, fb_buf };
    BtFakePathNode fn{ 0u, 0u, &sd };
    const void* fn_ptr = &fn;
    t_in_load = true;
    res = g_orig_bt_load_picture(out_ret, &fn_ptr, a3, a4, a5);
    t_in_load = false;
    if (res && res->img != nullptr) {
        uint32_t n = g_bteams_logo_fallbacks.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (g_bteams_cfg.log_events && n <= 24u) {
            log_newgame_diag("BTEAMS_LOGO_FALLBACK #%u (load_picture): club_uid=%d -> parent_uid=%d",
                             static_cast<unsigned>(n), cuid, puid);
        }
    }
    return res;
}

static void install_bteams_global_hooks() {
    bteams_load_ini_config();

    // Always install SIOS::has_picture & SIOS::load_picture hooks so Era Retro Facepack
    // Priority works even when [BTeams] is disabled; B-Team logo fallback stays gated.
    {
        static const uint8_t exp_has[7]  = { 0x6A, 0xFF, 0x68, 0x0B, 0x26, 0xE0, 0x00 };
        static const uint8_t exp_load[7] = { 0x6A, 0xFF, 0x68, 0x54, 0x26, 0xE0, 0x00 };
        g_orig_bt_has_picture = reinterpret_cast<BtHasPictureFn>(
            install_hook(VA_BT_HAS_PICTURE, exp_has, sizeof(exp_has),
                         reinterpret_cast<void*>(&hook_bt_has_picture), true));
        g_orig_bt_load_picture = reinterpret_cast<BtLoadPictureFn>(
            install_hook(VA_BT_LOAD_PICTURE, exp_load, sizeof(exp_load),
                         reinterpret_cast<void*>(&hook_bt_load_picture), true));
    }

    if (!g_bteams_cfg.enabled) {
        log_newgame_diag("BTeams Global (Module 29): disabled via INI / FM2006_NO_BTEAMS=1 (picture_hooks=%d/%d kept for EraFaceOverlay)",
                         g_orig_bt_has_picture ? 1 : 0, g_orig_bt_load_picture ? 1 : 0);
        return;
    }

    static const uint8_t exp_rel[6] = { 0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1 };
    g_orig_bt_get_parent = reinterpret_cast<BtTeamRelFn>(
        install_hook(VA_BT_TEAM_GET_PARENT, exp_rel, sizeof(exp_rel),
                     reinterpret_cast<void*>(&hook_bt_team_get_parent), true));
    g_orig_bt_get_child = reinterpret_cast<BtTeamRelFn>(
        install_hook(VA_BT_TEAM_GET_CHILD, exp_rel, sizeof(exp_rel),
                     reinterpret_cast<void*>(&hook_bt_team_get_child), true));
    bool popup_ok = bteams_patch_late_releg_popup_site();

    log_newgame_diag("BTeams Global (Module 29): installed (%d verified FM24 pairs | parent=%d child=%d popup_guard=%d logo_fb=%d/%d promo=%d gap=%d euro=%d cup=%d)",
                     kGlobalBTeamLinkCount,
                     g_orig_bt_get_parent ? 1 : 0, g_orig_bt_get_child ? 1 : 0,
                     popup_ok ? 1 : 0,
                     g_orig_bt_has_picture ? 1 : 0, g_orig_bt_load_picture ? 1 : 0,
                     g_bteams_cfg.block_promotion ? 1 : 0, g_bteams_cfg.enforce_parent_gap ? 1 : 0,
                     g_bteams_cfg.block_euro_slots ? 1 : 0, g_bteams_cfg.block_cup_where_needed ? 1 : 0);
}
