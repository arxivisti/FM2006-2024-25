// =============================================================================
// Module 50: Season speed-up, switches and shared state (the code is in season_speed_mod.h)
// =============================================================================
// Every item has its own switch in [Speedup], 1 (default) = enabled, 0 = runs exactly as before:
//
//   season_squad_cache=1    the anti-hoarding check reads a prepared profile of the club's squad
//                           (transfer_market_mod.h)
//   season_no_idle_wait=1   the main loop does not sleep 20 ms between two steps of a running game
//   season_comment_index=1  "days since the last press comment" is looked up by person, not by a walk over all comments
//   season_staff_scan=1     the clean-up of national-team staff leaves out virtual players, which hold no such job,
//                           instead of generating every one of them (comp_integrity_mod.h)
//   season_shortlist_filter=1  the AI transfer search turns a player down as soon as it is certain that the club does not
//                           want him, before the expensive questions; random numbers are drawn exactly as before
//
// 1 = on. 2 = compare: the old and the new way both run, the old result is used, every difference is logged
// (season_no_idle_wait has no compare mode, it changes no data).
// FM2006_NO_SEASON_SPEED=1 (environment) switches the whole module off.
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct SeasonSpeedConfig {
    int squad_cache;
    int no_idle_wait;
    int comment_index;
    int staff_scan;
    int shortlist_filter;
};
static SeasonSpeedConfig g_season_cfg = {};

// Changes with every pass of the main loop: what was prepared in one pass is never used in another one.
static uint32_t g_season_step = 1;
// Changes when a game is loaded or cleared.
static uint32_t g_season_game = 1;

static inline void season_on_game_replaced() {
    ++g_season_step;
    ++g_season_game;
}

// Result of the compare mode of one item.
struct SeasonCompare {
    const char* name;
    uint32_t    calls;
    uint32_t    diffs;
};
static SeasonCompare g_season_cmp_squad   = { "squad_cache",   0, 0 };
static SeasonCompare g_season_cmp_comment = { "comment_index", 0, 0 };
static SeasonCompare g_season_cmp_staff   = { "staff_scan",    0, 0 };
static SeasonCompare g_season_cmp_filter  = { "shortlist_filter", 0, 0 };
static SeasonCompare g_season_cmp_listed  = { "shortlist_listed", 0, 0 };

static constexpr uint32_t SEASON_LOG_DIFFS = 20; // the log names this many differences per item, the rest is only counted

static inline bool season_compare(SeasonCompare& c, bool same) {
    ++c.calls;
    return same || ++c.diffs > SEASON_LOG_DIFFS; // false = log this difference
}

static int season_clamp_mode(UINT v, int max_mode) {
    return v > static_cast<UINT>(max_mode) ? 0 : static_cast<int>(v); // an unknown value means off
}

static void season_load_ini_config() {
    g_season_cfg = {};
    char env[8] = {};
    if (GetEnvironmentVariableA("FM2006_NO_SEASON_SPEED", env, sizeof(env)) > 0 && env[0] == '1') return;
    char ini[MAX_PATH] = {};
    HMODULE self = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&season_load_ini_config), &self) || !self) return;
    const DWORD n = GetModuleFileNameA(self, ini, MAX_PATH);
    char* slash = (n > 0 && n < MAX_PATH - 24) ? strrchr(ini, '\\') : nullptr;
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");
    g_season_cfg.squad_cache   = season_clamp_mode(GetPrivateProfileIntA("Speedup", "season_squad_cache",   1, ini), 2);
    g_season_cfg.no_idle_wait  = season_clamp_mode(GetPrivateProfileIntA("Speedup", "season_no_idle_wait",  1, ini), 1);
    g_season_cfg.comment_index = season_clamp_mode(GetPrivateProfileIntA("Speedup", "season_comment_index", 1, ini), 2);
    g_season_cfg.staff_scan    = season_clamp_mode(GetPrivateProfileIntA("Speedup", "season_staff_scan",    1, ini), 2);
    g_season_cfg.shortlist_filter = season_clamp_mode(GetPrivateProfileIntA("Speedup", "season_shortlist_filter", 1, ini), 2);
}

// -----------------------------------------------------------------------------
// Hooks into the candidate loop of the transfer search (perf_ai_loop1_find_next_core_v56 stands in for 0x00417BF0)
// -----------------------------------------------------------------------------
// Asked about everybody the loop is about to hand to the game. true = the game would turn him down for certain, and what
// that costs in random numbers has been paid: go on with the next one.
struct BucketPlayerFlatV56;
struct AiBucketFlatIndexV56;
struct AiQueryCacheV57;
struct SeasonCandidate {
    uint8_t*                    frame;  // local variables of 0x004179C0
    const uint8_t*              person; // PERSON interface
    const uint8_t*              p;      // PERSON data, the anchor perf_speedup_mod.h uses
    const uint8_t*              player;
    const BucketPlayerFlatV56*  flat;   // his entry in the day's index
    const AiBucketFlatIndexV56* index;
    const AiQueryCacheV57*      query;
};
using SeasonJudgeFn = bool (*)(const SeasonCandidate& c);
using SeasonEnterFn = void (*)(uint8_t* frame);
static SeasonJudgeFn g_season_judge = nullptr;
static SeasonEnterFn g_season_enter = nullptr; // start of every call of the loop

// The last answer to "does the club want him" (0x00A2B8C0). The judge has just found out what the game asks next.
struct SeasonWants {
    const void* club;
    const void* player;
    uint8_t     answer;
};
static SeasonWants g_season_wanted = {}; // one answer kept for the game, mode 1
static SeasonWants g_season_asked  = {}; // what the game itself got, mode 2
