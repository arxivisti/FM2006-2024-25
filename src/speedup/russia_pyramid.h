// ============================================================================
// v30 / v60 / v61: RUSSIA PYRAMID - switches Russia (RPL, FNL, Second Div, Cup, Super Cup,
// Reserves/U19) from spring-autumn (2005 calendar) to autumn-spring (Jul -> May
// with Dec -> Mar winter break) and adjusts FNL (130487) from 22 to 18 teams.
//
// Active ONLY when the database has the modern 18-team FNL (RPL=16, FNL in 16..20;
// stock FM 2006 has FNL=22 and behaves 100% identically to vanilla).
//
// v60 Season 2+ Rollover Fixes (all verified in fm2006_2024.exe 6.0.2f72973):
//   - End date May 24 (Sat) -> May 31 (Sun) in BOTH RUS_FIRST_slot71 (0x00BABCC2)
//     and RUS_PREMIER_slot71 (0x00BABF09) so final_round (May 24 Sun) is strictly
//     BEFORE end_date in every year including World Cup year 2025/26!
//   - RUS_CUP::slot111 (0x00BAABEB): disable stock June 5 premature reset (75 2C -> EB 2C)
//     so RUS_CUP restarts cleanly on June 27 RG_SEASON_UPDATE AFTER promotion/relegation.
//   - RUS_SECOND_CTOR (0x00BAB5AC) & rus_setup_transfer_rules (0x00BAB186, 0x00BAB1EE):
//     replace empty Ural (130493, 0t) with real Ural/Volga (8055759, 19t) while preserving
//     exact 6-child vector layout for 100% save compatibility.
//   - RUS_FIRST_slot71 (0x00BABC1C): clear leftover 22-team [lss+0x2d]=0x15 -> 0x00.
//   - rus_refresh_flags() hooked on RGM_load (Save Load) + [RUS_PYRAMID_AUDIT] in season_audit.log.
// v61 Start-Date & Eurocup Fix (Russia Feb 2024 / Feb 2025 -> June 2024 Autumn-Spring):
//   - RUS_TR_setup_windows (0x00BAB23E): close-season window Dec 17 2000 -> Mar 17 2001
//     patched to Jun 20 2000 -> Jul 7 2000 (matching UKR_TR_setup_windows @ 0x00B887D0).
//     Fixes [rus_rg+0x40] (season_start Mar 18 -> Jul 8) and [rus_rg+0x48] (season_end
//     Dec 16 -> Jun 19), switching New Game start dropdown from legacy 2005 spring-autumn
//     "Russia (February 2024/2025)" to modern "Russia (June 2024)" so EUR_SEEDING (Jun 15)
//     starts UCL/UEL/Intertoto/SuperCup cleanly and RPL/FNL schedule on Jun 27 without
//     rds=0/fix=0 breakage, AND aligns Russia cleanly on Feb 2024/2025 starts via other nations.
//   - RUS_TR_setup_windows (0x00BAB10A & 0x00BAB131): align transfer windows to modern
//     Autumn-Spring calendar (Winter Jan 25 -> Feb 22, Summer Jun 25 -> Sep 12).
// ============================================================================
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>

static constexpr int32_t RUS_RPL         = 130486;  // 0x1FDB6
static constexpr int32_t RUS_FNL         = 130487;  // 0x1FDB7
static constexpr int32_t RUS_SEC_WEST    = 130488;  // 0x1FDB8
static constexpr int32_t RUS_SEC_CENTRAL = 130489;  // 0x1FDB9
static constexpr int32_t RUS_SEC_SOUTH   = 130490;  // 0x1FDBA
static constexpr int32_t RUS_SEC_EAST    = 130491;  // 0x1FDBB
static constexpr int32_t RUS_SEC_URAL    = 8055759; // 0x7AEBCF (replaces empty 130493)
static constexpr int32_t RUS_CUP         = 130694;  // 0x1FE86
static constexpr int32_t RUS_SUPERCUP    = 8053978; // 0x7AE4DA

static constexpr uintptr_t RUS_GET_SETTINGS_ADDR = 0x00BAA8C0u;
static constexpr uintptr_t RUS_GET_SETTINGS_PUSH = 0x00AEB76Du;
static constexpr uintptr_t RUS_SETUP_COMPS_PUSH  = 0x00AEB7AFu;
static constexpr uintptr_t RUS_MIN_TEAMS_PUSH    = 0x00AEB833u;
static constexpr uintptr_t RUS_SUPERCUP_VT_71    = 0x01138F64u + 71 * 4;

static bool g_rus_active = false;
static bool g_rus_patches_applied = false;
static volatile LONG g_rus_in_supercup = 0;

struct RusBytePatch {
    uintptr_t va;
    uint8_t   len;
    uint8_t   orig[24];
    uint8_t   patched[24];
};

// Every original byte verified against fm2006_2024.exe (6.0.2f72973)
static const RusBytePatch kRusCodePatches[] = {
    // 1. RUS_FIRST_slot71 (0x00BABB30): default team count 22 (0x16) -> 18 (0x12)
    { 0x00BABB65u, 5,
      { 0x66,0xC7,0x00,0x16,0x00 },
      { 0x66,0xC7,0x00,0x12,0x00 } },

    // 2. RUS_FIRST_slot71: start date Mar 11 (2000, m=2, d=11) -> Jul 13 (2000, m=6, d=13)
    { 0x00BABC4Eu, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x0B },
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x0D } },

    // 3. RUS_FIRST_slot71: always take break branch (NOP WC-year check je + cmp 0x7d5 + je)
    { 0x00BABCB5u, 13,
      { 0x74,0x6D, 0x66,0x81,0xBD,0x9C,0x00,0x00,0x00,0xD5,0x07, 0x74,0x62 },
      { 0x90,0x90, 0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90, 0x90,0x90 } },

    // 4. RUS_FIRST_slot71: end date Nov 19 2000 (Sun) -> May 31 2001 (Sun) [v60: strictly > May 24 final round!]
    { 0x00BABCC2u, 11,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x13, 0x6A,0x01 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x1F, 0x6A,0x01 } },

    // 5. RUS_FIRST_slot71: winter break (end=Mar 1 2001 Sat, start=Dec 1 2000 Sun)
    { 0x00BABCD6u, 22,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x08, 0x6A,0x07,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x05, 0x6A,0x03, 0x6A,0x07 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x01, 0x6A,0x07,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0B, 0x6A,0x01, 0x6A,0x01 } },

    // 6. RUS_FIRST_slot71: penultimate round Nov 9 2000 -> May 17 2001
    { 0x00BABCFEu, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x09 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x11 } },

    // 7. RUS_FIRST_slot71: final round Nov 19 2000 -> May 24 2001
    { 0x00BABD19u, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x13 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x18 } },

    // 8. RUS_PREMIER_slot71 (0x00BABDE0): start date Mar 11 2000 -> Jul 19 2000
    { 0x00BABEEDu, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x0B },
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x13 } },

    // 9. RUS_PREMIER_slot71: end date Nov 19 2000 (Sun) -> May 31 2001 (Sun) [v60: strictly > May 24 final round!]
    { 0x00BABF09u, 11,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x13, 0x6A,0x01 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x1F, 0x6A,0x01 } },

    // 10. RUS_PREMIER_slot71: always take break branch (NOP je 0xbabf96)
    { 0x00BABF75u, 2,
      { 0x74,0x1F },
      { 0x90,0x90 } },

    // 11. RUS_PREMIER_slot71: winter break (end=Mar 1 2001 Sat, start=Dec 8 2000 Sun)
    { 0x00BABF77u, 22,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x11, 0x6A,0x06,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x19, 0x6A,0x05 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x01, 0x6A,0x07,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0B, 0x6A,0x08, 0x6A,0x01 } },

    // 12. RUS_PREMIER_slot71: penultimate round Nov 8 2000 -> May 17 2001
    { 0x00BAC021u, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x08 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x11 } },

    // 13. RUS_PREMIER_slot71: final round Nov 19 2000 -> May 24 2001
    { 0x00BAC03Cu, 9,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0A, 0x6A,0x13 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x04, 0x6A,0x18 } },

    // 14. RUS_FIRST_slot71 (0x00BABC1C): clear leftover 22-team [lss+0x2d]=0x15 -> 0x00 (matches RPL & UKR_FIRST)
    { 0x00BABC1Cu, 4,
      { 0xC6,0x46,0x2D,0x15 },
      { 0xC6,0x46,0x2D,0x00 } },

    // 15. RUS_CUP::slot111 (0x00BAABEB): disable stock June 5 premature reset (jne -> jmp) so cup resets cleanly on Jun 27
    { 0x00BAABEBu, 2,
      { 0x75,0x2C },
      { 0xEB,0x2C } },

    // 16. RUS_SECOND_CTOR (0x00BAB5AC): child #4 130493 (0-team Ural) -> 8055759 (19-team Ural/Volga)
    { 0x00BAB5ACu, 5,
      { 0x68,0xBD,0xFD,0x01,0x00 },
      { 0x68,0xCF,0xEB,0x7A,0x00 } },

    // 17. rus_setup_transfer_rules #1 (0x00BAB186): 130493 -> 8055759
    { 0x00BAB186u, 5,
      { 0x68,0xBD,0xFD,0x01,0x00 },
      { 0x68,0xCF,0xEB,0x7A,0x00 } },

    // 18. rus_setup_transfer_rules #2 (0x00BAB1EE): 130493 -> 8055759
    { 0x00BAB1EEu, 5,
      { 0x68,0xBD,0xFD,0x01,0x00 },
      { 0x68,0xCF,0xEB,0x7A,0x00 } },

    // 19. RUS_TR_setup_windows (0x00BAB23E): close-season Dec 17 2000 -> Mar 17 2001
    //     ==> Jun 20 2000 -> Jul 7 2000 (identical to UKR_TR_setup_windows @ 0x00B887D0).
    //     Sets [rus_rg+0x40]=Jul 8 (month 6 > 5) & [rus_rg+0x48]=Jun 19 (month 5), fixing
    //     New Game dropdown ("Russia (June 2024)"), UCL/UEL EUR_SEEDING, and Feb 2024/2025 starts.
    { 0x00BAB23Eu, 22,
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x11, 0x6A,0x06,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0B, 0x6A,0x11, 0x6A,0x01 },
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x07, 0x6A,0x06,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x05, 0x6A,0x14, 0x6A,0x03 } },

    // 20. RUS_TR_setup_windows (0x00BAB10A): winter transfer window Dec 15 2000 -> Mar 7 2001
    //     ==> Jan 25 2001 -> Feb 22 2001 (modern RPL winter window, matching UKR 0x7D1 pattern).
    { 0x00BAB10Au, 22,
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x02, 0x6A,0x07, 0x6A,0x00,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x0B, 0x6A,0x0F, 0x6A,0x00 },
      { 0x68,0xD1,0x07,0x00,0x00, 0x6A,0x01, 0x6A,0x16, 0x6A,0x00,
        0x68,0xD1,0x07,0x00,0x00, 0x6A,0x00, 0x6A,0x19, 0x6A,0x00 } },

    // 21. RUS_TR_setup_windows (0x00BAB131): summer transfer window Jul 1 2000 -> Aug 31 2000
    //     ==> Jun 25 2000 -> Sep 12 2000 (modern RPL summer window).
    { 0x00BAB131u, 22,
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x07, 0x6A,0x1F, 0x6A,0x00,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x06, 0x6A,0x01, 0x6A,0x00 },
      { 0x68,0xD0,0x07,0x00,0x00, 0x6A,0x08, 0x6A,0x0C, 0x6A,0x00,
        0x68,0xD0,0x07,0x00,0x00, 0x6A,0x05, 0x6A,0x19, 0x6A,0x00 } },

    // 22. RUS_FIRST_slot71 (0x00BABC14): v0.4.1.4 modern 18-team FNL relegation 5 -> 3 ([lss+0x14]=3)
    { 0x00BABC14u, 4,
      { 0xC6,0x46,0x14,0x05 },
      { 0xC6,0x46,0x14,0x03 } },

    // 23. RUS_FIRST_slot71 (0x00BABC40): v0.4.1.4 LSS::set_relegation(RUS_SECOND, 5 -> 3, -1)
    { 0x00BABC40u, 2,
      { 0x6A,0x05 },
      { 0x6A,0x03 } },
};

static constexpr int kRusCodePatchCount =
    static_cast<int>(sizeof(kRusCodePatches) / sizeof(kRusCodePatches[0]));

// Pure unit-testable helper: Russian FNL (130487) relegation spots (stock 22-team = 5, modern 18-team = 3)
static inline int rus_fnl_relegation_spots_pure(int rpl_cnt, int fnl_cnt) {
    return (rpl_cnt == 16 && fnl_cnt >= 16 && fnl_cnt <= 20) ? 3 : 5;
}

static inline bool rus_is_modern_db_counts(int rpl_cnt, int fnl_cnt) {
    // Stock FM 2006 Russia has RPL=16, FNL=22. Modern autumn-spring DB has RPL=16, FNL=18
    // (accept 16..20 for save-load resilience while never triggering on stock 22-team DB).
    return rpl_cnt == 16 && fnl_cnt >= 16 && fnl_cnt <= 20;
}

static bool rus_detect() {
    if (!era_is_modern_formats()) return false;
    void* rpl = srb_comp(RUS_RPL);
    void* fnl = srb_comp(RUS_FNL);
    if (!rpl || !fnl) return false;
    return rus_is_modern_db_counts(srb_count_teams_in(rpl), srb_count_teams_in(fnl));
}

static bool rus_apply_code_patches(bool enable) {
    if (enable == g_rus_patches_applied) return true;
    int applied = 0;
    for (const auto& p : kRusCodePatches) {
        uint8_t* dst = reinterpret_cast<uint8_t*>(p.va);
        const uint8_t* expect = enable ? p.orig : p.patched;
        const uint8_t* write  = enable ? p.patched : p.orig;
        if (memcmp(dst, expect, p.len) != 0) {
            if (memcmp(dst, write, p.len) == 0) { ++applied; continue; }
            log_newgame_diag("RUS_PYRAMID code patch mismatch at 0x%08X (enable=%d)",
                             static_cast<unsigned>(p.va), enable ? 1 : 0);
            continue;
        }
        DWORD old = 0;
        if (VirtualProtect(dst, p.len, PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(dst, write, p.len);
            VirtualProtect(dst, p.len, old, &old);
            FlushInstructionCache(GetCurrentProcess(), dst, p.len);
            ++applied;
        }
    }
    g_rus_patches_applied = enable;
    return applied == static_cast<int>(sizeof(kRusCodePatches) / sizeof(kRusCodePatches[0]));
}

// ---- Super Cup date redirection (Feb 26 / Mar 4 -> Jul 13 / Jul 19) ----
using CupAddDateFn = void (__thiscall*)(void* self, int time, int day, int month, int year, int dow);
using CupAddDrawFn = void (__thiscall*)(void* self, int yr1, int day, int month, int yr2, int dow, int flag);
static CupAddDateFn g_orig_cup_add_date = nullptr;
static CupAddDrawFn g_orig_cup_add_draw = nullptr;

static void __fastcall hook_rus_cup_add_date(void* self, void*, int time, int day, int month, int year, int dow) {
    if (g_rus_in_supercup > 0 && g_rus_active && month == 1 && day == 26) {
        month = 6; // July
        day   = 13;
    }
    g_orig_cup_add_date(self, time, day, month, year, dow);
}

static void __fastcall hook_rus_cup_add_draw(void* self, void*, int yr1, int day, int month, int yr2, int dow, int flag) {
    if (g_rus_in_supercup > 0 && g_rus_active && month == 2 && day == 4) {
        month = 6; // July
        day   = 19;
    }
    g_orig_cup_add_draw(self, yr1, day, month, yr2, dow, flag);
}

using RusSuperCupLssFn = void* (__thiscall*)(void* self, uint32_t flag, int16_t* teams);
static uintptr_t g_rus_supercup_slot71_orig = 0;
static void* __fastcall hook_rus_supercup_lss(void* self, void*, uint32_t flag, int16_t* teams) {
    InterlockedIncrement(&g_rus_in_supercup);
    void* r = reinterpret_cast<RusSuperCupLssFn>(g_rus_supercup_slot71_orig)(self, flag, teams);
    InterlockedDecrement(&g_rus_in_supercup);
    return r;
}

static void rus_set_supercup_slot71(bool on) {
    uintptr_t want = on ? reinterpret_cast<uintptr_t>(&hook_rus_supercup_lss) : g_rus_supercup_slot71_orig;
    uintptr_t* slot = reinterpret_cast<uintptr_t*>(RUS_SUPERCUP_VT_71);
    if (!g_rus_supercup_slot71_orig || *slot == want) return;
    DWORD old = 0;
    if (VirtualProtect(slot, 4, PAGE_EXECUTE_READWRITE, &old)) {
        *slot = want;
        VirtualProtect(slot, 4, old, &old);
    }
}

// ---- rus_get_settings: detect DB, switch update day -> Jun 27, autumn-spring flag, reserves Jul->May ----
static void* __cdecl hook_rus_get_settings() {
    bool was = g_rus_active;
    g_rus_active = rus_detect();
    rus_apply_code_patches(g_rus_active);
    rus_set_supercup_slot71(g_rus_active);
    static int logged = 0;
    if (++logged <= 4 || was != g_rus_active) {
        log_newgame_diag("RUS_PYRAMID rus_get_settings: %s", g_rus_active
                         ? "ACTIVE (Autumn-Spring Jul->May, winter break Dec->Mar, FNL=18, SuperCup Jul 13)"
                         : "inactive (stock 22-team FNL DB) - stock Russia");
    }
    void* rgs = reinterpret_cast<void* (__cdecl*)()>(RUS_GET_SETTINGS_ADDR)();
    if (g_rus_active && is_plausible_ptr(rgs)) {
        // 1. Season update day: Dec 27 -> Jun 27 (0x1B, 5), mirroring UKR (Jun 29) & GER (Jun 20)
        reinterpret_cast<void (__thiscall*)(void*, int, int)>(0x00ACFFF0u)(rgs, 0x1B, 5);
        // 2. Reserve/youth settings object at [rgs + 0x34]
        uint8_t* res = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(rgs) + 0x34);
        if (is_plausible_ptr(res)) {
            res[0] = static_cast<uint8_t>(res[0] & ~0x20u); // clear calendar-year bit (0x21 -> 0x01)
            // Update each reserve/youth league's start/end dates (Mar 11->Nov 4 ==> Aug 20->May 10, like UKR)
            void** vec_data = *reinterpret_cast<void***>(res + 4 + 4);
            uint16_t vec_cnt = *reinterpret_cast<uint16_t*>(res + 4 + 8);
            if (is_plausible_ptr(vec_data) && vec_cnt > 0 && vec_cnt <= 8) {
                for (uint16_t i = 0; i < vec_cnt; ++i) {
                    uint8_t* e = reinterpret_cast<uint8_t*>(vec_data[i]);
                    if (is_plausible_ptr(e) && e[0x16] == 2 && e[0x18] == 10) {
                        e[0x15] = 20; // Aug 20
                        e[0x16] = 7;
                        e[0x17] = 10; // May 10
                        e[0x18] = 4;
                    }
                }
            }
        }
    }
    return rgs;
}

// ---- rus_get_minimum_division_teams: FNL 22 -> 18 when active ----
static void __cdecl hook_rus_min_teams(void* /*a1*/, void* obj) {
    auto set = reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00AA7BF0u);
    set(obj, RUS_RPL,  0, 0x10, -2, 0);
    set(obj, RUS_FNL,  0, g_rus_active ? 0x12 : 0x16, -2, 0);
    set(obj, 130489,   0, 0x11, -1, 0); // Second Div - Central
    set(obj, 130491,   0, 0x0A, -1, 0); // Second Div - East
    set(obj, 130490,   0, 0x0D, -1, 0); // Second Div - South
    set(obj, 130488,   0, 0x10, -1, 0); // Second Div - West
    set(obj, 8055759,  0, 0x13, -1, 0); // Second Div - Ural/Volga
}

// ---- rus_setup_comps: set autumn-spring [comp + 0x85..0x88] BEFORE registering with rule group ----
static inline void rus_set_comp_season(uint8_t* c, uint8_t sm, uint8_t sy, uint8_t em, uint8_t ey) {
    if (!is_plausible_ptr(c)) return;
    c[0x85] = sm; c[0x86] = sy; c[0x87] = em; c[0x88] = ey;
}

static void __cdecl hook_rus_setup_comps(void* rg) {
    auto alloc = reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00A3BB00u);
    auto add   = [&](void* c) {
        if (c) reinterpret_cast<void (__thiscall*)(void*, void*)>((*reinterpret_cast<void***>(rg))[0])(rg, c);
    };
    auto make  = [&](uint32_t sz, uintptr_t ctor) -> uint8_t* {
        void* m = alloc(sz);
        return m ? reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__thiscall*)(void*)>(ctor)(m)) : nullptr;
    };

    uint8_t* rpl   = make(0x190, 0x00BAAFA0u); // RUS_PREMIER
    uint8_t* fnl   = make(0x190, 0x00BAAE90u); // RUS_FIRST
    uint8_t* sec   = make(0x19C, 0x00BAB420u); // RUS_SECOND parent + 5 zones
    uint8_t* cup   = make(0x190, 0x00BAAAD0u); // RUS_CUP (already 6,0,4,1)
    uint8_t* super = make(0x190, 0x00BAB090u); // RUS_SUPERCUP

    if (g_rus_active) {
        rus_set_comp_season(rpl,   6, 0, 5, 1); // Jul yr+0 -> Jun yr+1
        rus_set_comp_season(fnl,   6, 0, 5, 1); // Jul yr+0 -> Jun yr+1
        rus_set_comp_season(sec,   6, 0, 5, 1); // Jul yr+0 -> Jun yr+1
        if (is_plausible_ptr(sec)) {
            void** kids = *reinterpret_cast<void***>(sec + 0x194);
            int8_t n = static_cast<int8_t>(sec[0x198]);
            if (is_plausible_ptr(kids) && n > 0 && n <= 16) {
                for (int i = 0; i < n; ++i)
                    rus_set_comp_season(reinterpret_cast<uint8_t*>(kids[i]), 6, 0, 5, 1);
            }
        }
        rus_set_comp_season(super, 6, 0, 6, 0); // Jul yr+0 -> Jul yr+0
        log_newgame_diag("RUS_PYRAMID setup_comps: applied Autumn-Spring (6,0->5,1) to RPL/FNL/SecondDiv(5) + SuperCup(6,0->6,0)");
    }

    add(rpl); add(fnl); add(sec); add(cup); add(super);
}

static bool rus_patch_push_imm32(uintptr_t va, uintptr_t expect_val, void* target_fn) {
    uint8_t* p = reinterpret_cast<uint8_t*>(va);
    if (p[0] != 0x68 || *reinterpret_cast<uintptr_t*>(p + 1) != expect_val) return false;
    DWORD old = 0;
    if (!VirtualProtect(p + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<uintptr_t*>(p + 1) = reinterpret_cast<uintptr_t>(target_fn);
    VirtualProtect(p + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    return true;
}

static void install_russia_pyramid_hooks() {
    if (GetEnvironmentVariableA("FM2006_NO_RUSSIA_PYRAMID", nullptr, 0) > 0) {
        log_newgame_diag("RUS_PYRAMID: disabled by FM2006_NO_RUSSIA_PYRAMID");
        return;
    }
    bool ok1 = rus_patch_push_imm32(RUS_GET_SETTINGS_PUSH, 0x00BAA8C0u, reinterpret_cast<void*>(&hook_rus_get_settings));
    bool ok2 = rus_patch_push_imm32(RUS_SETUP_COMPS_PUSH,  0x00BAB740u, reinterpret_cast<void*>(&hook_rus_setup_comps));
    bool ok3 = rus_patch_push_imm32(RUS_MIN_TEAMS_PUSH,    0x00BAA9D0u, reinterpret_cast<void*>(&hook_rus_min_teams));
    g_rus_supercup_slot71_orig = *reinterpret_cast<uintptr_t*>(RUS_SUPERCUP_VT_71);

    // Hook 0x00B3B550 (prolog 6A FF 68 70 EB DE 00 = 7B) and 0x00B3B760 (prolog 6A FF 68 98 EB DE 00 = 7B)
    static const uint8_t exp_550[7] = { 0x6A, 0xFF, 0x68, 0x70, 0xEB, 0xDE, 0x00 };
    static const uint8_t exp_760[7] = { 0x6A, 0xFF, 0x68, 0x98, 0xEB, 0xDE, 0x00 };
    g_orig_cup_add_date = reinterpret_cast<CupAddDateFn>(
        install_hook(0x00B3B550u, exp_550, sizeof(exp_550),
                     reinterpret_cast<void*>(&hook_rus_cup_add_date), true));
    g_orig_cup_add_draw = reinterpret_cast<CupAddDrawFn>(
        install_hook(0x00B3B760u, exp_760, sizeof(exp_760),
                     reinterpret_cast<void*>(&hook_rus_cup_add_draw), true));
    bool ok4 = (g_orig_cup_add_date != nullptr);
    bool ok5 = (g_orig_cup_add_draw != nullptr);

    log_newgame_diag("RUS_PYRAMID v61 installed: settings=%d setup=%d min_teams=%d sc_date=%d sc_draw=%d (%d code patches ready, FNL rel=3)",
                     ok1 ? 1 : 0, ok2 ? 1 : 0, ok3 ? 1 : 0, ok4 ? 1 : 0, ok5 ? 1 : 0, kRusCodePatchCount);
}

static void rus_refresh_flags() {
    bool was = g_rus_active;
    g_rus_active = rus_detect();
    bool patches_ok = rus_apply_code_patches(g_rus_active);
    rus_set_supercup_slot71(g_rus_active);
    log_newgame_diag("RUS_PYRAMID rus_refresh_flags: active=%d (was=%d) code_patches=%d/%d (ok=%d)",
                     g_rus_active ? 1 : 0, was ? 1 : 0,
                     g_rus_patches_applied ? kRusCodePatchCount : 0, kRusCodePatchCount,
                     patches_ok ? 1 : 0);
}

static void rus_format_pyramid_audit(char* audit_out, size_t audit_cap,
                                     char* diag_out, size_t diag_cap,
                                     uint32_t* out_crit_errors) {
    if (out_crit_errors) *out_crit_errors = 0u;
    if (!g_rus_active) return;

    UkrDivAudit rpl{}, fnl{}, cup{};
    ukr_inspect_div_safe(RUS_RPL, 16, rpl);
    ukr_inspect_div_safe(RUS_FNL, 18, fnl);
    ukr_inspect_div_safe(RUS_CUP,  0, cup);

    int sec_counts[5] = { 0, 0, 0, 0, 0 };
    static const int32_t kSecUids[5] = { RUS_SEC_WEST, RUS_SEC_CENTRAL, RUS_SEC_SOUTH, RUS_SEC_EAST, RUS_SEC_URAL };
    for (int i = 0; i < 5; ++i) {
        void* c = srb_comp(kSecUids[i]);
        if (is_plausible_ptr(c)) sec_counts[i] = srb_count_teams_in(c);
    }

    uint32_t crit = 0u;
    if (rpl.active && !rpl.healthy) ++crit;
    if (fnl.active && !fnl.healthy) ++crit;
    if (!g_rus_patches_applied)     ++crit;
    if (out_crit_errors) *out_crit_errors = crit;

    char d_rpl[20] = "-", d_fnl[20] = "-";
    if (rpl.date_year >= 2020u && rpl.date_year <= 2500u) format_day_of_year_ymd(rpl.date_year, rpl.date_doy, d_rpl, sizeof(d_rpl));
    if (fnl.date_year >= 2020u && fnl.date_year <= 2500u) format_day_of_year_ymd(fnl.date_year, fnl.date_doy, d_fnl, sizeof(d_fnl));

    if (audit_out && audit_cap) {
        int pos = snprintf(
            audit_out, audit_cap,
            "[RUS_PYRAMID_AUDIT]\r\n"
            "  Patches: active=%d | code_patches=%d/%d (FNL rel=3) | supercup_vt=%d\r\n"
            "  RPL 130486 ('%s'): active=%d | db_teams=%d | stage0=%d | table_rows=%d/16 | rounds=%d | fixtures=%d | fin=%d | date=%s | status=%s\r\n"
            "  FNL 130487 ('%s'): active=%d | db_teams=%d | stage0=%d | table_rows=%d/18 | rounds=%d | fixtures=%d | fin=%d | date=%s | status=%s\r\n"
            "  RUS_SECOND zones (W/C/S/E/UV): %d/%d/%d/%d/%d | Cup(130694): active=%d stage0=%d fin=%d\r\n",
            g_rus_active ? 1 : 0,
            g_rus_patches_applied ? kRusCodePatchCount : 0, kRusCodePatchCount,
            (*reinterpret_cast<uintptr_t*>(RUS_SUPERCUP_VT_71) == reinterpret_cast<uintptr_t>(&hook_rus_supercup_lss)) ? 1 : 0,
            rpl.name[0] ? rpl.name : "Premier League", rpl.active ? 1 : 0, rpl.db_teams, rpl.has_stage0 ? 1 : 0,
            rpl.table_rows, rpl.mdays, rpl.unplayed_fixtures, rpl.stage_finished ? 1 : 0, d_rpl,
            rpl.active ? (rpl.healthy ? "OK" : "CRITICAL_BROKEN") : "INACTIVE",
            fnl.name[0] ? fnl.name : "First Division", fnl.active ? 1 : 0, fnl.db_teams, fnl.has_stage0 ? 1 : 0,
            fnl.table_rows, fnl.mdays, fnl.unplayed_fixtures, fnl.stage_finished ? 1 : 0, d_fnl,
            fnl.active ? (fnl.healthy ? "OK" : "CRITICAL_BROKEN") : "INACTIVE",
            sec_counts[0], sec_counts[1], sec_counts[2], sec_counts[3], sec_counts[4],
            cup.active ? 1 : 0, cup.has_stage0 ? 1 : 0, cup.stage_finished ? 1 : 0);
        if (crit > 0u && pos > 0 && static_cast<size_t>(pos) + 128u < audit_cap) {
            snprintf(audit_out + pos, audit_cap - static_cast<size_t>(pos),
                     "  [CRITICAL_RUS_PYRAMID] Russia pyramid anomaly (crit=%u: patches=%d rpl_ok=%d fnl_ok=%d)\r\n",
                     crit, g_rus_patches_applied ? 1 : 0, rpl.healthy ? 1 : 0, fnl.healthy ? 1 : 0);
        }
    }
    if (diag_out && diag_cap) {
        snprintf(diag_out, diag_cap,
                 "RUS_PYRAMID_AUDIT: patches=%d/%d(rel=3) RPL(130486):act=%d rows=%d/16 rds=%d fix=%d %s | FNL(130487):act=%d rows=%d/18 rds=%d fix=%d %s | 2Div=%d/%d/%d/%d/%d | crit=%u",
                 g_rus_patches_applied ? kRusCodePatchCount : 0, kRusCodePatchCount,
                 rpl.active ? 1 : 0, rpl.table_rows, rpl.mdays, rpl.unplayed_fixtures,
                 rpl.active ? (rpl.healthy ? "OK" : "FAIL") : "OFF",
                 fnl.active ? 1 : 0, fnl.table_rows, fnl.mdays, fnl.unplayed_fixtures,
                 fnl.active ? (fnl.healthy ? "OK" : "FAIL") : "OFF",
                 sec_counts[0], sec_counts[1], sec_counts[2], sec_counts[3], sec_counts[4], crit);
    }
}
