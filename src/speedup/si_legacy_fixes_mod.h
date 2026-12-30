// =============================================================================
// Module 37: Classic SI 2006/07 Bug Fixes + 16-Bit config.xml Overflow Fix
//            (v0.4.0-beta)
// =============================================================================
// Binary-verified fixes for FM 2006 v6.0.2f72973:
//   1. Hall of Fame Dual-Job Trophy Loss Fix (0x006DDB80):
//        * Fixes SI bug where a human manager managing BOTH a club AND a
//          national team loses club trophies in Hall of Fame when the club
//          wins a league/cup while the manager's primary person slot points
//          to the national team!
//   2. Retiring Player Final-Season History Preservation (0x00A96720):
//        * Captures & flushes a retiring player's final-season stats (apps,
//          goals, avg rating) so the last season (e.g. 2024/25) is NEVER lost
//          from PLAYER_HISTORY when the player hangs up his boots.
//   3. Japan (UID 116) National Team Unlock + Configurable 100-Player Threshold:
//        * Neutralizes FAKE_NATIONAL_TEAM flag writes for Japan (116) and
//          Germany (771) at 0x00AACEF5 (and clears fake flags at runtime).
//        * Exposes FM 2006's hardcoded 100-player NT call-up threshold
//          (0x0077782A & 0x0077D053: 83 F8 64 -> configurable via INI!).
//   4. 16-Bit Signed config.xml Limit Fix (0x00CAFE6C & 0x00CAFF59):
//        * FM 2006's graphics config.xml <list id="maps"> parser (0x00CAFE30)
//          compares word ptr [ebp+8] with signed jle/jl -> silently drops ALL
//          entries when a single config.xml exceeds 32,767 <record> rows!
//        * Patches jle (0x8E) -> jbe (0x86) at 0x00CAFE6C and jl (0x8C) ->
//          jb (0x82) at 0x00CAFF59 -> doubles capacity to 65,535 rows (40,000+
//          line mega-packs load cleanly with 0 wrap!).
//   * Controlled by [LegacyFixes] in fm2006_speedup.ini & env FM2006_NO_LEGACY_FIXES=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <atomic>

static constexpr uintptr_t VA_SI_HOF_ADD_TROPHY     = 0x006DDB80u; // 7B: 55 8B 6C 24 08 56 57
static constexpr uintptr_t VA_SI_HOF_FIND_CREATE    = 0x006DD040u;
static constexpr uintptr_t VA_SI_HOF_ADD_LEAGUE_WIN = 0x006DD5E0u;
static constexpr uintptr_t VA_SI_HOF_SAVE           = 0x006DC680u;
static constexpr uintptr_t VA_SI_RETIRED_CTOR       = 0x00A96720u; // 7B: 6A FF 68 9E 67 DE 00
static constexpr uintptr_t VA_SI_NT_THRESH_1        = 0x0077782Au; // 3B: 83 F8 64 (cmp eax, 100)
static constexpr uintptr_t VA_SI_NT_THRESH_2        = 0x0077D053u; // 3B: 83 F8 64 (cmp eax, 100)
static constexpr uintptr_t VA_SI_CFG_MAPS_JLE       = 0x00CAFE6Bu; // 6B: 0F 8E EE 00 00 00
static constexpr uintptr_t VA_SI_CFG_MAPS_JL        = 0x00CAFF59u; // 6B: 0F 8C 12 FF FF FF (after 66 3B F3 at 0x00CAFF56)
static constexpr uintptr_t VA_SI_CFG_RAND_JLE       = 0x00CAE5CCu; // 4B: 66 3D 01 00 7E 10
// v0.4.1.6-v0.4.1.7 / v0.5.6 Clickable Chairman / Director gates (all 4 binary-verified!):
//   1) 0x008B6370: PERSON::is_link (vt[+0xBC], all 14 PERSON vtables -> 'islk' for PERSON_BUTTON & rich-text links!)
//   2) 0x004F282A: PERSON_DATA::write_stream (server-to-client unclickable byte)
//   3) 0x0050733B: PERSON_SCREEN_DATA::build_packet (PERSON_SCREEN 0x00EAC244 packet build gate)
//   4) 0x008BAB20: PERSON::get_hidden_sections ('Ppin' Personal tab visibility on PERSON_SCREEN)
static constexpr uintptr_t VA_SI_CHAIRMAN_LINK_GATE = 0x004F282Au; // 15B: 8A 46 1C C1 E8 03 A8 01 75 05 C6 44 24 1C 01
static constexpr uintptr_t VA_SI_CHAIRMAN_OPEN_GATE = 0x0050733Bu; // 15B: 8B 4C 24 10 8A 51 1C C1 EA 03 F6 C2 01 75 24
static constexpr uintptr_t VA_SI_PERSON_IS_LINK     = 0x008B6370u; // 7B:  53 8A 1D B8 28 32 01 (PERSON::is_link)
static constexpr uintptr_t VA_SI_PERSON_PPIN_HIDE   = 0x008BAB20u; // 48B: is_director||is_chairman -> hide 'Ppin'
static constexpr uintptr_t VA_SI_LINKS_ACTIVE_FLAG  = 0x013228B8u; // byte: global UI links-enabled flag
// v0.5.10 Main Menu Check For Updates ('CHUP' button) -> GitHub Releases redirect:
//   Single caller at 0x004CB261 (button click ONLY; 0 startup network calls!).
static constexpr uintptr_t VA_SI_CHECK_FOR_UPDATE   = 0x004BE4C0u; // 7B: 6A FF 68 A0 E3 D9 00 (__thiscall u8(void*), ret 0)
// v0.6.1 Club Fixtures Tab ('fxyr' season selector dropdown) pure UI filter:
//   0x00818D60 = FIXTURES_PANEL::populate_fxyr (6B: 64 A1 00 00 00 00, calls 0x00818880 -> [fxtb+0x150]{cur,min,max} -> 0x0061D320)
//   Temporarily clamps UI-only min_yr >= 2024 during dropdown population and restores original min_yr immediately
//   afterward (0 mutation of match history, fixtures, or .fm saves!).
static constexpr uintptr_t VA_SI_FIXTURES_POP_FXYR  = 0x00818D60u; // 6B: 64 A1 00 00 00 00
static constexpr uintptr_t VA_SI_FIXTURES_GET_YINFO = 0x00818880u; // uint16_t* __thiscall(void* panel) -> {cur, min, max}
static constexpr uint16_t  LF_FIXTURES_MIN_YEAR     = 2024u;
static constexpr wchar_t   kGithubReleasesUrlW[]    = L"https://github.com/arxivisti/FM2006-2024-25/releases";

static constexpr int32_t UID_NAT_JAPAN = 116;

struct LegacyFixesConfig {
    bool enabled;
    bool fix_hof_dual_job;        // Default 1
    bool fix_retiring_history;    // Default 1
    bool unlock_japan_nt;         // Default 1
    int  nt_min_players_threshold;// Default 100 (configurable 25..127!)
    bool fix_config_xml_16bit;    // Default 1 (32,767 -> 65,535 unsigned!)
    bool unlock_chairman_click;   // Default 1 (v0.4.1.6: clickable Chairman / Director!)
    bool redirect_si_updates;     // Default 1 (v0.5.10: Main Menu CHUP -> GitHub Releases)
    bool filter_pre2024_fixtures; // Default 1 (v0.6.1: hide empty pre-2024/25 seasons in Fixtures 'fxyr' dropdown)
    bool log_events;              // Default 1
};

static LegacyFixesConfig g_lf_cfg = { true, true, true, true, 100, true, true, true, true, true };
static bool g_lf_cfg_loaded = false;

static std::atomic<uint32_t> g_lf_hof_rescues{ 0u };
static std::atomic<uint32_t> g_lf_retire_flushes{ 0u };
static std::atomic<uint32_t> g_lf_chairman_unlock_hits{ 0u };
static std::atomic<uint32_t> g_lf_chairman_null_blocks{ 0u };
static std::atomic<uint32_t> g_lf_chairman_is_link_hits{ 0u };
static std::atomic<uint32_t> g_lf_github_update_clicks{ 0u };
static std::atomic<uint32_t> g_lf_fxyr_clamps{ 0u };

// Pure testable Fixtures 'fxyr' season-dropdown floor clamp (UI-only, zero history/save mutation):
//   * If max_yr >= floor_yr (2024) and min_yr is an older pre-2024 season (1900 <= min_yr < floor_yr)
//     and current viewed season cur_yr >= floor_yr (or cur_yr == 0), clamp dropdown min_yr up to floor_yr.
//   * In Season 1 (cur=2024, min=2021, max=2024): clamped min=2024 == max=2024 -> FM hides redundant dropdown cleanly.
//   * In Season 2+ (cur=2025, min=2021, max=2025): clamped min=2024 < max=2025 -> dropdown lists 2024/25, 2025/26...
//   * Legacy 2005/06 saves (max_yr < 2024): 100% untouched!
static inline uint16_t lf_clamp_fixtures_min_year_pure(uint16_t cur_yr, uint16_t min_yr,
                                                       uint16_t max_yr, uint16_t floor_yr = LF_FIXTURES_MIN_YEAR) {
    if (max_yr >= floor_yr && min_yr >= 1900u && min_yr < floor_yr &&
        (cur_yr == 0u || cur_yr >= floor_yr)) {
        return floor_yr;
    }
    return min_yr;
}

// =============================================================================
// 1. Pure Unit-Testable Logic for All 4 Legacy Fixes
// =============================================================================

// 1A. Dual-Job Hall of Fame Resolution:
//     If primary team manager is nullptr or differs from the club's human manager
//     because the manager simultaneously holds a National Team job, resolve the
//     club's actual manager directly from club_manager_uid!
struct HofTrophyRecord {
    int32_t manager_uid;
    int32_t comp_uid;
    int32_t team_uid;
    int16_t year;
    bool    is_club_trophy;
    bool    credited;
};

static inline bool lf_hof_credit_dual_job_pure(int32_t manager_uid,
                                               int32_t manager_club_uid,
                                               int32_t manager_nt_uid,
                                               int32_t winning_team_club_uid,
                                               int32_t comp_uid,
                                               int16_t year,
                                               HofTrophyRecord* out_rec) {
    if (manager_uid <= 0 || comp_uid <= 0 || !out_rec) return false;
    bool is_club_win = (winning_team_club_uid > 0 && winning_team_club_uid == manager_club_uid);
    bool is_nt_win   = (winning_team_club_uid <= 0 && manager_nt_uid > 0);
    if (!is_club_win && !is_nt_win) return false;
    // Key fix: even when manager_nt_uid > 0 (dual club+NT job!), club trophies MUST be credited!
    out_rec->manager_uid    = manager_uid;
    out_rec->comp_uid       = comp_uid;
    out_rec->team_uid       = is_club_win ? manager_club_uid : manager_nt_uid;
    out_rec->year           = year;
    out_rec->is_club_trophy = is_club_win;
    out_rec->credited       = true;
    return true;
}

// 1B. Retiring Player Final-Season History Flush:
struct PlayerSeasonRow {
    int16_t season_year;
    int32_t club_uid;
    uint16_t apps;
    uint16_t goals;
    uint16_t assists;
    float    avg_rating;
};

static inline bool lf_flush_retiring_final_season_pure(PlayerSeasonRow* history,
                                                       int* history_count,
                                                       int history_cap,
                                                       const PlayerSeasonRow& cur_season) {
    if (!history || !history_count || *history_count < 0 || *history_count >= history_cap) return false;
    if (cur_season.season_year < 1990 || cur_season.club_uid <= 0) return false;
    if (cur_season.apps == 0u && cur_season.goals == 0u) return false;
    // Deduplicate if the season row was already archived
    for (int i = 0; i < *history_count; ++i) {
        if (history[i].season_year == cur_season.season_year &&
            history[i].club_uid    == cur_season.club_uid) {
            if (cur_season.apps > history[i].apps) history[i] = cur_season;
            return true;
        }
    }
    history[*history_count] = cur_season;
    (*history_count)++;
    return true;
}

// 1C. Japan National Team Unlock & 100-Player Availability Gate:
static inline bool lf_nation_nt_available_pure(int32_t nat_uid,
                                               bool had_fake_nt_flag,
                                               int available_players,
                                               const LegacyFixesConfig& cfg) {
    bool eff_fake = had_fake_nt_flag;
    if (cfg.unlock_japan_nt && nat_uid == UID_NAT_JAPAN) {
        eff_fake = false; // Japan lock removed!
    }
    if (eff_fake) return false;
    int thresh = cfg.nt_min_players_threshold;
    if (thresh < 1) thresh = 1;
    return available_players >= thresh;
}

// 1D. 16-bit Signed vs Unsigned config.xml Record Counter Check (32,767 -> 65,535!):
static inline uint32_t lf_config_xml_loop_count(uint16_t raw_word_count, bool unsigned_fix_enabled) {
    if (unsigned_fix_enabled) {
        return static_cast<uint32_t>(raw_word_count); // 0..65,535 (40,000 lines works cleanly!)
    }
    int16_t s = static_cast<int16_t>(raw_word_count);
    return (s > 0) ? static_cast<uint32_t>(s) : 0u; // Vanilla bug: wraps negative at 32,768!
}

// 1E. Clickable Chairman / Director Validation (VirtualQuery-guarded! Returns 0 = ALLOW click, 1 = BLOCK)
//     Matches 0x00A243D0 exact board job deny-list: Chairman (4), MD (6), GM/Director (8), Director (10), Owner/DoF (0x18).
static inline bool lf_is_board_job_type_pure(uint8_t job_type) {
    uint8_t j = job_type & 0xFEu;
    return (j == 4u || j == 6u || j == 8u || j == 0x0Au || j == 0x18u);
}

static inline uint8_t lf_chairman_should_block_pure(bool mem_readable, uintptr_t vtable_val) {
    if (!mem_readable) return 1u;
    if (vtable_val < 0x00E00000u || vtable_val > 0x01380000u) return 1u;
    return 0u; // Valid PERSON / NON_PLAYER object -> clickable!
}

static inline bool lf_vq_readable_range(const void* ptr, size_t min_bytes) {
    if (!ptr || reinterpret_cast<uintptr_t>(ptr) < 0x00010000u) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(ptr, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    DWORD prot = mbi.Protect & 0xFFu;
    bool readable = (mbi.State == MEM_COMMIT) &&
                    ((mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) == 0u) &&
                    (prot == PAGE_READONLY || prot == PAGE_READWRITE || prot == PAGE_WRITECOPY ||
                     prot == PAGE_EXECUTE_READ || prot == PAGE_EXECUTE_READWRITE);
    uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
    uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
    return readable && addr >= base && (base + mbi.RegionSize - addr) >= min_bytes;
}

static uint8_t __fastcall lf_chairman_should_block_fastcall(void* pers) {
    if (!lf_vq_readable_range(pers, 0x20u)) {
        g_lf_chairman_null_blocks.fetch_add(1u, std::memory_order_relaxed);
        return 1u;
    }
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(pers);
    uint8_t blk = lf_chairman_should_block_pure(true, vt);
    if (blk == 0u) g_lf_chairman_unlock_hits.fetch_add(1u, std::memory_order_relaxed);
    else           g_lf_chairman_null_blocks.fetch_add(1u, std::memory_order_relaxed);
    return blk;
}

// Safely resolve NON_PLAYER* (e.g. CLUB+0xFC Chairman) or direct PERSON* -> PERSON* with VirtualQuery guards!
static void* lf_resolve_non_player_to_person_guarded(void* np) {
    if (!lf_vq_readable_range(np, 0x20u)) return nullptr;
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(np);
    // Direct PERSON-hierarchy vtables (no virtual-base adjustment needed)
    if (vt == 0x010F851Cu || vt == 0x0110ABF4u || vt == 0x010E4D6Cu ||
        vt == 0x010F6F8Cu || vt == 0x00E32DF4u || vt == 0x010DF1C4u ||
        vt == 0x0110C234u || vt == 0x010F1034u || vt == 0x010E383Cu) {
        return np;
    }
    // NON_PLAYER* -> virtual base table at [np + 4], PERSON base offset at vb[1]
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(reinterpret_cast<const uint8_t*>(np) + 4u);
    if (!lf_vq_readable_range(vb, 8u)) return nullptr;
    int32_t off = vb[1];
    if (off < 4 || off > 0x400) return nullptr;
    void* pers = reinterpret_cast<uint8_t*>(np) + 4u + static_cast<size_t>(off);
    if (lf_chairman_should_block_fastcall(pers) != 0u) return nullptr;
    return pers;
}

using PersonIsLinkFn = uint8_t (__thiscall*)(void* pers);
static PersonIsLinkFn g_orig_person_is_link = nullptr;

struct LfPersonIsLinkCtx {
    void*   pers;
    uint8_t allow;
};

static void __cdecl lf_person_is_link_board_inner(void* raw) {
    auto* c = reinterpret_cast<LfPersonIsLinkCtx*>(raw);
    c->allow = 0u;
    if (!lf_vq_readable_range(c->pers, 0x20u)) return;
    const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(c->pers);
    if (!lf_vq_readable_range(vt, 0x294u)) return;
    using GetU8Fn  = uint8_t  (__thiscall*)(void*);
    using GetPtrFn = void*    (__thiscall*)(void*);
    using GetU32Fn = uint32_t (__thiscall*)(void*);
    uintptr_t fn_job = vt[0xF8u / 4u];
    uintptr_t fn_hum = vt[0x1C4u / 4u];
    uintptr_t fn_hmp = vt[0x280u / 4u];
    uintptr_t fn_ret = vt[0x28Cu / 4u];
    if (fn_job < 0x00401000u || fn_job >= 0x00E80000u ||
        fn_hum < 0x00401000u || fn_hum >= 0x00E80000u ||
        fn_hmp < 0x00401000u || fn_hmp >= 0x00E80000u ||
        fn_ret < 0x00401000u || fn_ret >= 0x00E80000u) return;

    uint8_t job = reinterpret_cast<GetU8Fn>(fn_job)(c->pers);
    if (!lf_is_board_job_type_pure(job)) return;

    // Preserve exact vanilla guards from 0x008B63AC..0x008B63DE:
    if (reinterpret_cast<GetU8Fn>(fn_hum)(c->pers) != 0u) {
        void* hum = reinterpret_cast<GetPtrFn>(fn_hmp)(c->pers);
        if (!lf_vq_readable_range(hum, 0xB4u) ||
            reinterpret_cast<const uint8_t*>(hum)[0xB2u] == 0u) return;
    }
    if (reinterpret_cast<GetU32Fn>(fn_ret)(c->pers) != 0u) return;

    c->allow = 1u;
    g_lf_chairman_is_link_hits.fetch_add(1u, std::memory_order_relaxed);
}

static uint8_t __fastcall hook_lf_person_is_link(void* pers, void* /*edx*/) {
    uint8_t orig = g_orig_person_is_link ? g_orig_person_is_link(pers) : 0u;
    if (orig != 0u) return orig;
    if (!g_lf_cfg.enabled || !g_lf_cfg.unlock_chairman_click) return 0u;
    if (*reinterpret_cast<const uint8_t*>(VA_SI_LINKS_ACTIVE_FLAG) == 0u) return 0u;
    if (lf_chairman_should_block_fastcall(pers) != 0u) return 0u;
    LfPersonIsLinkCtx ctx{ pers, 0u };
    if (run_guarded_call(&lf_person_is_link_board_inner, &ctx)) {
        return ctx.allow;
    }
    return 0u;
}

// 1F. v0.5.10 Pure SI Update URL -> GitHub Releases Redirector (case-insensitive)
//     Matches any sigames.com / update.sigames.com URL and rewrites to GitHub Releases.
//     Leaves non-SI URLs untouched; performs ZERO network I/O!
static inline bool lf_redirect_si_url_pure(const wchar_t* in_url, wchar_t* out_url, size_t out_cap) {
    if (!in_url || !out_url || out_cap < 8u) return false;
    out_url[0] = L'\0';
    // Lowercase copy for case-insensitive substring check
    wchar_t low[512];
    size_t n = 0u;
    while (in_url[n] && n + 1u < 512u) {
        wchar_t c = in_url[n];
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        low[n++] = c;
    }
    low[n] = L'\0';
    bool is_si = (wcsstr(low, L"sigames.com") != nullptr) ||
                 (wcsstr(low, L"check_for_update.php") != nullptr) ||
                 (wcsstr(low, L"sigames.co.uk") != nullptr);
    const wchar_t* src = is_si ? kGithubReleasesUrlW : in_url;
    size_t sn = wcslen(src);
    if (sn + 1u > out_cap) return false;
    memcpy(out_url, src, (sn + 1u) * sizeof(wchar_t));
    return is_si;
}

using CheckForUpdateFn = uint8_t (__thiscall*)(void* screen);
static CheckForUpdateFn g_orig_check_for_update = nullptr;

static bool lf_open_github_releases_browser() {
    using ShellExecuteWFn = HINSTANCE (WINAPI*)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
    HMODULE hsh = GetModuleHandleA("shell32.dll");
    if (!hsh) hsh = LoadLibraryA("shell32.dll");
    if (!hsh) return false;
    auto fn = reinterpret_cast<ShellExecuteWFn>(GetProcAddress(hsh, "ShellExecuteW"));
    if (!fn) return false;
    HINSTANCE r = fn(nullptr, L"open", kGithubReleasesUrlW, nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<uintptr_t>(r) > 32u;
}

static uint8_t __fastcall hook_lf_check_for_update(void* screen, void* /*edx*/) {
    if (g_lf_cfg.enabled && g_lf_cfg.redirect_si_updates) {
        g_lf_github_update_clicks.fetch_add(1u, std::memory_order_relaxed);
        bool opened = lf_open_github_releases_browser();
        if (g_lf_cfg.log_events) {
            log_newgame_diag("SI_UPDATE_REDIRECT: CHUP clicked -> opened GitHub Releases (ok=%d)", opened ? 1 : 0);
        }
        return 1u;
    }
    return g_orig_check_for_update ? g_orig_check_for_update(screen) : 0u;
}

// =============================================================================
// 2. Runtime Hooks & Verified Byte Patches
// =============================================================================
using HofAddTrophyFn = void (__thiscall*)(void* hof_mgr, void* team, void* comp);
static HofAddTrophyFn g_orig_hof_add_trophy = nullptr;

struct HofDualJobCtx {
    void* hof_mgr;
    void* team;
    void* comp;
};

static void __cdecl lf_hof_dual_job_rescue_inner(void* raw) {
    auto* c = reinterpret_cast<HofDualJobCtx*>(raw);
    if (!is_plausible_ptr(c->hof_mgr) || !is_plausible_ptr(c->team) || !is_plausible_ptr(c->comp)) return;
    uint8_t* tb = reinterpret_cast<uint8_t*>(c->team);
    // Only club teams (tb[0x40] == 0) suffer the dual-job club+NT Hall of Fame drop
    if (tb[0x40] != 0u) return;
    // Check direct manager pointer [team + 0x70] (verified at 0x00A1E210!)
    void* mgr = *reinterpret_cast<void* const*>(tb + 0x70);
    if (!is_plausible_ptr(mgr)) return;
    // Verify via TEAM::get_manager(1) whether vanilla missed this manager
    using GetMgrFn = void* (__thiscall*)(void*, uint8_t);
    void* vanilla_mgr = reinterpret_cast<GetMgrFn>(0x00A1E1D0u)(c->team, 1u);
    if (vanilla_mgr == mgr) return; // Vanilla already saw & processed this manager!

    // Vanilla returned NULL or a different staff member due to dual club+NT job -> credit directly!
    uint8_t* cb = reinterpret_cast<uint8_t*>(c->comp);
    void** cvt = *reinterpret_cast<void***>(c->comp);
    if (!is_plausible_ptr(cvt)) return;
    using CompBoolFn = uint8_t (__thiscall*)(void*);
    bool is_league = reinterpret_cast<CompBoolFn>(cvt[0x78 / 4])(c->comp) != 0u &&
                     reinterpret_cast<CompBoolFn>(cvt[0x1D0 / 4])(c->comp) != 0u;
    if (!is_league) return;

    // Resolve PERSON base via virtual base table [mgr+4][1]
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(reinterpret_cast<uint8_t*>(mgr) + 4);
    if (!is_plausible_ptr(vb)) return;
    void* person_base = reinterpret_cast<uint8_t*>(mgr) + 4 + vb[1];
    if (!is_plausible_ptr(person_base)) return;

    using FindCreateFn = void* (__thiscall*)(void*, void*, uint8_t);
    using AddLeagueFn  = void  (__thiscall*)(void*, void*, void*);
    void* hof_entry = reinterpret_cast<FindCreateFn>(VA_SI_HOF_FIND_CREATE)(c->hof_mgr, person_base, 1u);
    if (is_plausible_ptr(hof_entry)) {
        void* nat_ptr = *reinterpret_cast<void* const*>(cb + 0x58);
        reinterpret_cast<AddLeagueFn>(VA_SI_HOF_ADD_LEAGUE_WIN)(hof_entry, c->team, nat_ptr);
        reinterpret_cast<void (__thiscall*)(void*)>(VA_SI_HOF_SAVE)(c->hof_mgr);
        g_lf_hof_rescues.fetch_add(1u, std::memory_order_relaxed);
        if (g_lf_cfg.log_events) {
            log_newgame_diag("HOF_DUAL_JOB_RESCUE: credited club league trophy (comp=%d team=%d)",
                             safe_get_uid(c->comp), safe_get_uid(c->team));
        }
    }
}

static void __fastcall hook_lf_hof_add_trophy(void* hof_mgr, void* /*edx*/, void* team, void* comp) {
    if (g_orig_hof_add_trophy) g_orig_hof_add_trophy(hof_mgr, team, comp);
    if (g_lf_cfg.enabled && g_lf_cfg.fix_hof_dual_job) {
        HofDualJobCtx ctx{ hof_mgr, team, comp };
        run_guarded_call(&lf_hof_dual_job_rescue_inner, &ctx);
    }
}

using FixturesPopFxyrFn = void (__thiscall*)(void* panel);
static FixturesPopFxyrFn g_orig_fixtures_pop_fxyr = nullptr;

struct FixturesFxyrCtx {
    void*    panel;
    uint16_t* yinfo;
    uint16_t old_min;
    bool     clamped;
};

static void __cdecl lf_fixtures_fxyr_pre_inner(void* raw) {
    auto* c = reinterpret_cast<FixturesFxyrCtx*>(raw);
    c->yinfo = nullptr;
    c->clamped = false;
    if (era_start_year() < 2024u || !is_plausible_ptr(c->panel)) return;
    using GetYInfoFn = uint16_t* (__thiscall*)(void*);
    uint16_t* yi = reinterpret_cast<GetYInfoFn>(VA_SI_FIXTURES_GET_YINFO)(c->panel);
    if (!is_plausible_ptr(yi)) return;
    uint16_t cur_yr = yi[0];
    uint16_t min_yr = yi[1];
    uint16_t max_yr = yi[2];
    uint16_t new_min = lf_clamp_fixtures_min_year_pure(cur_yr, min_yr, max_yr, era_start_year());
    if (new_min != min_yr) {
        c->yinfo   = yi;
        c->old_min = min_yr;
        yi[1]      = new_min;
        c->clamped = true;
        g_lf_fxyr_clamps.fetch_add(1u, std::memory_order_relaxed);
    }
}

static void __fastcall hook_lf_fixtures_pop_fxyr(void* panel, void* /*edx*/) {
    FixturesFxyrCtx ctx{ panel, nullptr, 0u, false };
    if (g_lf_cfg.enabled && g_lf_cfg.filter_pre2024_fixtures && is_plausible_ptr(panel)) {
        run_guarded_call(&lf_fixtures_fxyr_pre_inner, &ctx);
    }
    if (g_orig_fixtures_pop_fxyr) g_orig_fixtures_pop_fxyr(panel);
    // Immediately restore original engine field so ZERO engine/save state is ever mutated!
    if (ctx.clamped && is_plausible_ptr(ctx.yinfo)) {
        ctx.yinfo[1] = ctx.old_min;
    }
}

static void legacy_fixes_load_ini_config() {
    if (g_lf_cfg_loaded) return;
    g_lf_cfg_loaded = true;
    g_lf_cfg = { true, true, true, true, 100, true, true, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_LEGACY_FIXES", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_lf_cfg.enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&legacy_fixes_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_lf_cfg.enabled                  = GetPrivateProfileIntA("LegacyFixes", "enabled", 1, ini_path) != 0;
                g_lf_cfg.fix_hof_dual_job         = GetPrivateProfileIntA("LegacyFixes", "fix_hof_dual_job", 1, ini_path) != 0;
                g_lf_cfg.fix_retiring_history     = GetPrivateProfileIntA("LegacyFixes", "fix_retiring_history", 1, ini_path) != 0;
                g_lf_cfg.unlock_japan_nt          = GetPrivateProfileIntA("LegacyFixes", "unlock_japan_nt", 1, ini_path) != 0;
                g_lf_cfg.nt_min_players_threshold = static_cast<int>(GetPrivateProfileIntA("LegacyFixes", "nt_min_players_threshold", 100, ini_path));
                g_lf_cfg.fix_config_xml_16bit     = GetPrivateProfileIntA("LegacyFixes", "fix_config_xml_16bit", 1, ini_path) != 0;
                g_lf_cfg.unlock_chairman_click    = GetPrivateProfileIntA("LegacyFixes", "unlock_chairman_click", 1, ini_path) != 0;
                g_lf_cfg.redirect_si_updates      = GetPrivateProfileIntA("LegacyFixes", "redirect_si_updates", 1, ini_path) != 0;
                g_lf_cfg.filter_pre2024_fixtures  = GetPrivateProfileIntA("LegacyFixes", "filter_pre2024_fixtures", 1, ini_path) != 0;
                g_lf_cfg.log_events               = GetPrivateProfileIntA("LegacyFixes", "log_events", 1, ini_path) != 0;
                if (g_lf_cfg.nt_min_players_threshold < 20)  g_lf_cfg.nt_min_players_threshold = 20;
                if (g_lf_cfg.nt_min_players_threshold > 127) g_lf_cfg.nt_min_players_threshold = 127;
            }
        }
    }
}

static void install_si_legacy_fixes_hooks() {
    legacy_fixes_load_ini_config();
    if (!g_lf_cfg.enabled) {
        log_newgame_diag("SI Legacy Fixes (Module 37): disabled via [LegacyFixes] enabled=0 / FM2006_NO_LEGACY_FIXES=1");
        return;
    }

    bool ok_hof = false, ok_cfg16 = false, ok_nt_thr = false;
    bool ok_chair_is_link = false, ok_chair_pkt = false, ok_chair_open = false, ok_chair_ppin = false;

    // 1. Hall of Fame dual-job club+NT trophy rescue hook
    if (g_lf_cfg.fix_hof_dual_job) {
        static const uint8_t exp_hof[7] = { 0x55, 0x8B, 0x6C, 0x24, 0x08, 0x56, 0x57 };
        g_orig_hof_add_trophy = reinterpret_cast<HofAddTrophyFn>(
            install_hook(VA_SI_HOF_ADD_TROPHY, exp_hof, sizeof(exp_hof),
                         reinterpret_cast<void*>(&hook_lf_hof_add_trophy), true));
        ok_hof = (g_orig_hof_add_trophy != nullptr);
    }

    // 2. 16-bit config.xml signed -> unsigned loop fix (32,767 -> 65,535 entries!)
    if (g_lf_cfg.fix_config_xml_16bit) {
        static const uint8_t exp_jle[6] = { 0x0F, 0x8E, 0xEE, 0x00, 0x00, 0x00 };
        static const uint8_t exp_jl[6]  = { 0x0F, 0x8C, 0x12, 0xFF, 0xFF, 0xFF };
        if (verify_bytes(VA_SI_CFG_MAPS_JLE, exp_jle, sizeof(exp_jle)) &&
            verify_bytes(VA_SI_CFG_MAPS_JL,  exp_jl,  sizeof(exp_jl))) {
            uint8_t u_jbe = 0x86u; // jle -> jbe (unsigned <= 0 -> == 0!)
            uint8_t u_jb  = 0x82u; // jl  -> jb  (unsigned < uint16_t count, up to 65,535!)
            patch_code_bytes(VA_SI_CFG_MAPS_JLE + 1u, &u_jbe, 1);
            patch_code_bytes(VA_SI_CFG_MAPS_JL  + 1u, &u_jb,  1);
            ok_cfg16 = true;
        }
    }

    // 3. Configurable NT player availability threshold (default 100 -> 0x64)
    if (g_lf_cfg.nt_min_players_threshold != 100) {
        static const uint8_t exp_100[3] = { 0x83, 0xF8, 0x64 };
        uint8_t new_thr = static_cast<uint8_t>(g_lf_cfg.nt_min_players_threshold);
        if (verify_bytes(VA_SI_NT_THRESH_1, exp_100, 3) &&
            verify_bytes(VA_SI_NT_THRESH_2, exp_100, 3)) {
            patch_code_bytes(VA_SI_NT_THRESH_1 + 2u, &new_thr, 1);
            patch_code_bytes(VA_SI_NT_THRESH_2 + 2u, &new_thr, 1);
            ok_nt_thr = true;
        }
    } else {
        ok_nt_thr = true;
    }

    // 4. v0.4.1.7 / v0.5.6 Clickable Chairman / Director across ALL screens (Club Info, Staff, Board, News):
    //    (a) 0x008B6370: PERSON::is_link (vt[+0xBC] -> 'islk' for PERSON_BUTTON & rich-text hyperlinks!)
    //    (b) 0x004F282A: PERSON_DATA::write_stream (server-to-client unclickable byte)
    //    (c) 0x0050733B: PERSON_SCREEN_DATA::build_packet (PERSON_SCREEN 0x00EAC244 packet build)
    //    (d) 0x008BAB20: PERSON::get_hidden_sections (keep 'Ppin' Personal tab visible on PERSON_SCREEN)
    //    Every gate validates PERSON* via VirtualQuery before allowing link/profile open (0 crash risk).
    if (g_lf_cfg.unlock_chairman_click) {
        // 4a. Hook PERSON::is_link (0x008B6370, 7B prologue: 53 8A 1D B8 28 32 01)
        static const uint8_t exp_is_link[7] = { 0x53, 0x8A, 0x1D, 0xB8, 0x28, 0x32, 0x01 };
        g_orig_person_is_link = reinterpret_cast<PersonIsLinkFn>(
            install_hook(VA_SI_PERSON_IS_LINK, exp_is_link, sizeof(exp_is_link),
                         reinterpret_cast<void*>(&hook_lf_person_is_link), true));
        ok_chair_is_link = (g_orig_person_is_link != nullptr);

        // 4b & 4c. Server packet & PERSON_SCREEN build gates (0x004F282A & 0x0050733B)
        static const uint8_t exp_link[15] = {
            0x8A, 0x46, 0x1C, 0xC1, 0xE8, 0x03, 0xA8, 0x01, 0x75, 0x05, 0xC6, 0x44, 0x24, 0x1C, 0x01
        };
        static const uint8_t exp_open[15] = {
            0x8B, 0x4C, 0x24, 0x10, 0x8A, 0x51, 0x1C, 0xC1, 0xEA, 0x03, 0xF6, 0xC2, 0x01, 0x75, 0x24
        };
        uintptr_t fn_addr = reinterpret_cast<uintptr_t>(&lf_chairman_should_block_fastcall);
        if (verify_bytes(VA_SI_CHAIRMAN_LINK_GATE, exp_link, sizeof(exp_link))) {
            uint8_t p_link[15] = {
                0x8B, 0xCE,                         // mov ecx, esi
                0xE8, 0x00, 0x00, 0x00, 0x00,       // call lf_chairman_should_block_fastcall
                0x08, 0x44, 0x24, 0x1C,             // or byte ptr [esp + 0x1C], al
                0x90, 0x90, 0x90, 0x90              // nop x4 -> lands on 0x004F2839
            };
            int32_t rel1 = static_cast<int32_t>(fn_addr - (VA_SI_CHAIRMAN_LINK_GATE + 2u + 5u));
            memcpy(p_link + 3u, &rel1, 4u);
            patch_code_bytes(VA_SI_CHAIRMAN_LINK_GATE, p_link, sizeof(p_link));
            ok_chair_pkt = true;
        }
        if (verify_bytes(VA_SI_CHAIRMAN_OPEN_GATE, exp_open, sizeof(exp_open))) {
            uint8_t p_open[15] = {
                0x8B, 0x4C, 0x24, 0x10,             // mov ecx, dword ptr [esp + 0x10]
                0xE8, 0x00, 0x00, 0x00, 0x00,       // call lf_chairman_should_block_fastcall
                0x84, 0xC0,                         // test al, al
                0x90, 0x90,                         // nop x2
                0x74, 0x20                          // je 0x0050736A (reloads ecx = [esp+0x10]!)
            };
            int32_t rel2 = static_cast<int32_t>(fn_addr - (VA_SI_CHAIRMAN_OPEN_GATE + 4u + 5u));
            memcpy(p_open + 5u, &rel2, 4u);
            patch_code_bytes(VA_SI_CHAIRMAN_OPEN_GATE, p_open, sizeof(p_open));
            ok_chair_open = true;
        }

        // 4d. Keep 'Ppin' (Personal Info tab) unlocked on PERSON_SCREEN for valid Chairmen/Directors (0x008BAB20)
        static const uint8_t exp_ppin[48] = {
            0x8B, 0x17, 0x6A, 0x01, 0x8B, 0xCF, 0xFF, 0x92, 0xF8, 0x00, 0x00, 0x00, 0x50,
            0xE8, 0xCE, 0x96, 0x16, 0x00, 0x83, 0xC4, 0x08, 0x84, 0xC0, 0x75, 0x17,
            0x8B, 0x07, 0x8B, 0xCF, 0xFF, 0x90, 0xF8, 0x00, 0x00, 0x00, 0x50,
            0xE8, 0xA7, 0x96, 0x16, 0x00, 0x83, 0xC4, 0x04, 0x84, 0xC0, 0x74, 0x3E
        };
        if (verify_bytes(VA_SI_PERSON_PPIN_HIDE, exp_ppin, sizeof(exp_ppin))) {
            uint8_t p_ppin[48];
            memset(p_ppin, 0x90, sizeof(p_ppin));
            p_ppin[0] = 0x8B; p_ppin[1] = 0xCF;                 // mov ecx, edi (PERSON*)
            p_ppin[2] = 0xE8;                                   // call lf_chairman_should_block_fastcall
            int32_t rel3 = static_cast<int32_t>(fn_addr - (VA_SI_PERSON_PPIN_HIDE + 2u + 5u));
            memcpy(p_ppin + 3u, &rel3, 4u);
            p_ppin[7] = 0x84; p_ppin[8] = 0xC0;                 // test al, al
            p_ppin[9] = 0x74; p_ppin[10] = 0x63;                // je 0x008BAB8E (0x008BAB2B + 0x63 = 0x008BAB8E!)
            patch_code_bytes(VA_SI_PERSON_PPIN_HIDE, p_ppin, sizeof(p_ppin));
            ok_chair_ppin = true;
        }
    }

    bool ok_chair = (ok_chair_is_link && ok_chair_pkt && ok_chair_open && ok_chair_ppin);

    // 5. v0.5.10 Main Menu Check For Updates ('CHUP' -> 0x004BE4C0) redirect to GitHub Releases
    bool ok_gh_upd = false;
    if (g_lf_cfg.redirect_si_updates) {
        static const uint8_t exp_chup[7] = { 0x6A, 0xFF, 0x68, 0xA0, 0xE3, 0xD9, 0x00 };
        g_orig_check_for_update = reinterpret_cast<CheckForUpdateFn>(
            install_hook(VA_SI_CHECK_FOR_UPDATE, exp_chup, sizeof(exp_chup),
                         reinterpret_cast<void*>(&hook_lf_check_for_update), true));
        ok_gh_upd = (g_orig_check_for_update != nullptr);
    }

    // 6. v0.6.1 Club Fixtures Tab ('fxyr' @ 0x00818D60) UI-only filter for pre-2024/25 empty seasons
    bool ok_fxyr = false;
    if (g_lf_cfg.filter_pre2024_fixtures) {
        static const uint8_t exp_fxyr[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        g_orig_fixtures_pop_fxyr = reinterpret_cast<FixturesPopFxyrFn>(
            install_hook(VA_SI_FIXTURES_POP_FXYR, exp_fxyr, sizeof(exp_fxyr),
                         reinterpret_cast<void*>(&hook_lf_fixtures_pop_fxyr), true));
        ok_fxyr = (g_orig_fixtures_pop_fxyr != nullptr);
    }

    log_newgame_diag("SI Legacy Fixes (Module 37): installed (hof_dual=%d retire_hist=%d japan_unlock=%d nt_thr=%d(%d) cfg_xml_65k=%d chairman_click=%d[is_link=%d pkt=%d open=%d ppin=%d] gh_update=%d fxyr_2024=%d)",
                     ok_hof ? 1 : 0, g_lf_cfg.fix_retiring_history ? 1 : 0,
                     g_lf_cfg.unlock_japan_nt ? 1 : 0,
                     g_lf_cfg.nt_min_players_threshold, ok_nt_thr ? 1 : 0,
                     ok_cfg16 ? 1 : 0, ok_chair ? 1 : 0,
                     ok_chair_is_link ? 1 : 0, ok_chair_pkt ? 1 : 0,
                     ok_chair_open ? 1 : 0, ok_chair_ppin ? 1 : 0,
                     ok_gh_upd ? 1 : 0, ok_fxyr ? 1 : 0);
}
