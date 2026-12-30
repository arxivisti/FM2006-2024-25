// =============================================================================
// Module 47: Weak National Team Grey Player Attribute Cap
// =============================================================================
// Hooks VIRTUAL_PLAYER_MGR::populate_player (0x007E94F0, 7B: 6A FF 68 88 A7 DC 00)
// as a safe post-hook so generated GREY (VIRTUAL_PLAYER) players belonging to
// bottom-tier national teams (default FIFA World Rank >= 175) have their
// ability-related attributes naturally capped at max 7-8, while leaving
// non-ability personality/physiological traits (Aggression, Balance, Bravery,
// Flair, Natural Fitness, Determination, Work Rate, Influence, etc.) natural.
//
// Strict Scope Guarantees:
//   * NEVER modifies real players (ACTUAL_PLAYER never executes 0x007E94F0).
//   * NEVER modifies club grey players (TEAM+0x40 == 0).
//   * NEVER modifies top or mid-tier national teams (FIFA World Rank < 175).
//   * Zero edits to .dat files or .fm save format.
//   * Configurable via fm2006_speedup.ini [LegacyFixes]:
//       weak_nt_grey_cap=1        (default: 1; disable with 0 or FM2006_NO_WEAK_NT_GREY_CAP=1)
//       weak_nt_grey_min_rank=175 (default: 175; range 50..210)
//       weak_nt_grey_max_attr=8   (default: 8; range 4..20)
// =============================================================================
#pragma once

#include <cstdint>
#include <cstring>

static constexpr uintptr_t VA_VP_MGR_POPULATE_PLAYER = 0x007E94F0u; // 7B: 6A FF 68 88 A7 DC 00
static constexpr uintptr_t VA_TEAM_GET_NATION_WNT    = 0x00A18CE0u; // __thiscall void*(void* team)
static constexpr uintptr_t VA_WNT_NATION_DB_TABLE    = 0x014EAA4Cu; // DB_TABLE<NATION*>*

struct WeakNtGreyCapConfig {
    bool    enabled;
    int32_t min_fifa_rank;
    int32_t max_attr;
};

static WeakNtGreyCapConfig g_wnt_grey_cfg = { true, 175, 8 };
static bool g_wnt_grey_cfg_loaded = false;
static volatile LONG g_wnt_grey_capped_players = 0;

static void weak_nt_grey_load_ini_config() {
    if (g_wnt_grey_cfg_loaded) return;
    g_wnt_grey_cfg_loaded = true;
    g_wnt_grey_cfg = { true, 175, 8 };

    char env_buf[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_WEAK_NT_GREY_CAP", env_buf, sizeof(env_buf)) > 0 &&
        env_buf[0] != '\0' && env_buf[0] != '0') {
        g_wnt_grey_cfg.enabled = false;
        return;
    }

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&weak_nt_grey_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_wnt_grey_cfg.enabled =
                    (GetPrivateProfileIntA("LegacyFixes", "weak_nt_grey_cap", 1, ini_path) != 0u);
                int32_t mr = static_cast<int32_t>(
                    GetPrivateProfileIntA("LegacyFixes", "weak_nt_grey_min_rank", 175, ini_path));
                int32_t ma = static_cast<int32_t>(
                    GetPrivateProfileIntA("LegacyFixes", "weak_nt_grey_max_attr", 8, ini_path));
                if (mr < 50)  mr = 50;
                if (mr > 210) mr = 210;
                if (ma < 4)   ma = 4;
                if (ma > 20)  ma = 20;
                g_wnt_grey_cfg.min_fifa_rank = mr;
                g_wnt_grey_cfg.max_attr      = ma;
            }
        }
    }
}

// Binary-verified (0x008CDF79 / 0x008E59E4 / 0x00A3CB55) CA-relative PLAYING_DATA+0x1C indices:
//   0x19..0x30 excluding 0x21 (Penalties), plus 0x4D (Composure) and 0x4E (Concentration).
//   Engine display formula: display_1_20 = clamp((2 * raw_s8 + CA) * 0.1, 0.0, 20.0).
//   All other indices (0x21, 0x31..0x4C) store direct 1..100 values: display = int((raw + 2) * 0.2f).
static inline bool weak_nt_is_ca_relative_attr_pure(int idx) {
    return (idx >= 0x19 && idx <= 0x30 && idx != 0x21) || idx == 0x4D || idx == 0x4E;
}

// Exact classification of PLAYING_DATA+0x1C[0x00..0x4E]:
//   Returns true ONLY for ability-related Technical, Goalkeeping, Mental-tactical, and
//   Physical-ability attributes.
//   Returns false for ALL positions (0x00..0x18), feet (0x31..0x32), and natural
//   personality/style/physiological traits (Aggression 0x46, Balance 0x43, Bravery 0x44,
//   Flair 0x33, Natural Fitness 0x4B, Determination 0x4C, Work Rate 0x36, Influence 0x41,
//   Eccentricity 0x38, Tendency to Punch 0x3A, Dirtiness 0x42, Consistency 0x45,
//   Important Matches 0x48, Injury Proneness 0x49, Versatility 0x4A).
static inline bool weak_nt_is_capped_ability_attr_pure(int idx) {
    if (weak_nt_is_ca_relative_attr_pure(idx)) return true; // All 25 Technical/GK/Mental CA-relative attrs
    switch (idx) {
        case 0x21: // Penalties
        case 0x34: // Corners
        case 0x35: // Teamwork
        case 0x37: // Long Throws
        case 0x39: // Rushing Out (GK)
        case 0x3B: // Acceleration
        case 0x3C: // Free Kicks
        case 0x3D: // Strength
        case 0x3E: // Stamina
        case 0x3F: // Pace
        case 0x40: // Jumping
        case 0x47: // Agility
            return true;
        default:
            return false;
    }
}

// Pure deterministic helper for exact displayed attribute value (1..20 scale)
static inline int weak_nt_eval_display_attr_pure(int idx, int8_t raw_val, int16_t ca) {
    if (weak_nt_is_ca_relative_attr_pure(idx)) {
        int tenths = 2 * static_cast<int>(raw_val) + static_cast<int>(ca);
        int disp = (tenths >= 0) ? (tenths / 10) : 0;
        if (disp < 1) disp = 1;
        if (disp > 20) disp = 20;
        return disp;
    }
    int r = static_cast<int>(static_cast<uint8_t>(raw_val));
    if (r < 1) r = 1;
    if (r > 100) r = 100;
    int disp = (r + 2) / 5;
    if (disp < 1) disp = 1;
    if (disp > 20) disp = 20;
    return disp;
}

// Pure unit-testable Weak-NT Grey Player attribute cap:
//   - Returns number of attributes actually lowered (0 if player is not eligible or already below cap).
//   - Natural 7-8 variation when max_attr >= 8 via deterministic hash of (seed_uid, attr_idx).
static inline int weak_nt_apply_grey_cap_pure(bool is_virtual,
                                              bool is_national_team,
                                              int32_t fifa_rank,
                                              int32_t min_fifa_rank,
                                              int32_t max_attr,
                                              int16_t ca,
                                              uint32_t seed_uid,
                                              int8_t attrs_79[0x4F]) {
    if (!is_virtual || !is_national_team || !attrs_79) return 0;
    if (fifa_rank < min_fifa_rank) return 0;
    if (max_attr < 1) max_attr = 1;
    if (max_attr > 20) max_attr = 20;

    int capped = 0;
    for (int idx = 0x19; idx < 0x4F; ++idx) {
        if (!weak_nt_is_capped_ability_attr_pure(idx)) continue;

        // Deterministic natural spread (7 or 8 when max_attr==8) so attributes aren't a flat wall of 8s
        uint32_t h = (seed_uid * 2654435761u) ^ (static_cast<uint32_t>(idx) * 2246822519u);
        h ^= (h >> 13);
        int32_t cap_i = (max_attr >= 8) ? (max_attr - static_cast<int32_t>(h & 1u)) : max_attr;
        if (cap_i < 1) cap_i = 1;

        if (weak_nt_is_ca_relative_attr_pure(idx)) {
            // Require (2 * raw_s8 + ca) <= 10 * cap_i  =>  raw_s8 <= floor((10 * cap_i - ca) / 2)
            int32_t num = 10 * cap_i - static_cast<int32_t>(ca);
            int32_t max_raw = (num >= 0) ? (num / 2) : ((num - 1) / 2);
            if (max_raw < -125) max_raw = -125;
            if (max_raw >  125) max_raw =  125;
            int32_t cur = static_cast<int32_t>(attrs_79[idx]);
            if (cur > max_raw) {
                attrs_79[idx] = static_cast<int8_t>(max_raw);
                ++capped;
            }
        } else {
            // Direct 1..100: display = int((raw + 2) * 0.2f). Using 5 * cap_i - 2 yields exact cap_i.0
            // under BOTH FM 2006's (raw+2)/5 formula AND round(raw/5)! (cap=7 -> 33, cap=8 -> 38)
            int32_t max_raw = 5 * cap_i - 2;
            if (max_raw < 1) max_raw = 1;
            if (max_raw > 100) max_raw = 100;
            int32_t cur = static_cast<int32_t>(static_cast<uint8_t>(attrs_79[idx]));
            if (cur > max_raw) {
                attrs_79[idx] = static_cast<int8_t>(max_raw);
                ++capped;
            }
        }
    }
    return capped;
}

// Compute live FIFA World Ranking (1..210+) for a NATION* directly from DB_TABLE<NATION*> (+0x11E points)
// Cached lightly per nation pointer + current in-game year/day so repeated calls cost O(1).
struct WeakNtRankCacheEntry {
    const void* nat_ptr;
    int32_t     rank_1based;
    uint32_t    stamp;
};
static WeakNtRankCacheEntry g_wnt_rank_cache[64] = {};
static uint32_t g_wnt_rank_cache_cursor = 0u;

static inline int32_t weak_nt_compute_live_fifa_rank(const void* nat) {
    if (!is_plausible_ptr(nat)) return 0;
    const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
    bool is_fifa = (nb[0xE8] != 0u);
    int16_t my_pts = *reinterpret_cast<const int16_t*>(nb + 0x11E);
    int16_t my_rep = *reinterpret_cast<const int16_t*>(nb + 0xFC);
    int32_t my_uid = safe_get_uid(const_cast<void*>(nat));

    // Non-FIFA micro-territories with low reputation (<= 1500) behave like bottom-tier NTs
    if (!is_fifa) {
        return (my_rep <= 1500) ? 205 : 0;
    }
    // Defensive guard: never falsely grey-cap mid/top nations (e.g. MNE rep=4550, KOS rep=3700)
    // if FIFA points have not yet been initialized (my_pts <= 0).
    if (my_pts <= 0 && my_rep >= 2000) {
        return 0;
    }

    // Read current in-game date stamp (year + day-of-year at 0x014EAB38..0x014EAB3A)
    uint32_t stamp = *reinterpret_cast<const uint32_t*>(0x014EAB38u);
    for (int i = 0; i < 64; ++i) {
        if (g_wnt_rank_cache[i].nat_ptr == nat && g_wnt_rank_cache[i].stamp == stamp) {
            return g_wnt_rank_cache[i].rank_1based;
        }
    }

    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_WNT_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(nat_db->arr)) return 0;
    int32_t total = nat_db->arr->count;
    if (total <= 0 || total > 1024) return 0;

    int32_t rank = 1;
    for (int32_t i = 0; i < total; ++i) {
        void* other = get_array_elem(nat_db->arr, i);
        if (!is_plausible_ptr(other) || other == nat) continue;
        const uint8_t* ob = reinterpret_cast<const uint8_t*>(other);
        if (ob[0xE8] == 0u) continue; // FIFA members only
        int16_t opts = *reinterpret_cast<const int16_t*>(ob + 0x11E);
        if (opts > my_pts) {
            ++rank;
        } else if (opts == my_pts) {
            int16_t orep = *reinterpret_cast<const int16_t*>(ob + 0xFC);
            if (orep > my_rep || (orep == my_rep && safe_get_uid(other) < my_uid)) {
                ++rank;
            }
        }
    }

    uint32_t slot = (g_wnt_rank_cache_cursor++) & 63u;
    g_wnt_rank_cache[slot] = { nat, rank, stamp };
    return rank;
}

using VpMgrPopulatePlayerFn = void (__thiscall*)(void* vp_mgr, void* player, void* vp);
static VpMgrPopulatePlayerFn g_orig_vp_mgr_populate = nullptr;

struct WeakNtPopulateCtx {
    void* player;
    void* vp;
};

static void __cdecl weak_nt_post_populate_inner(void* raw) {
    auto* ctx = reinterpret_cast<WeakNtPopulateCtx*>(raw);
    if (!is_plausible_ptr(ctx->player) || !is_plausible_ptr(ctx->vp)) return;

    // 1. Verify VIRTUAL_PLAYER belongs to a National Team ([vp + 0x0C] = TEAM*, [team + 0x40] != 0)
    const uint8_t* vpb = reinterpret_cast<const uint8_t*>(ctx->vp);
    void* team = *reinterpret_cast<void* const*>(vpb + 0x0C);
    if (!is_plausible_ptr(team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    if (tb[0x40] == 0u) return; // Club grey player -> NEVER touch!

    // 2. Resolve NATION* and check live FIFA World Rank >= min_fifa_rank (default 175)
    void* nat = reinterpret_cast<void* (__thiscall*)(void*)>(VA_TEAM_GET_NATION_WNT)(team);
    if (!is_plausible_ptr(nat)) return;
    int32_t rank = weak_nt_compute_live_fifa_rank(nat);
    if (rank < g_wnt_grey_cfg.min_fifa_rank) return;

    // 3. Read PLAYING_DATA* via player->vtable[0xF8 / 4]() (same call as 0x007E9F4B!)
    void** pvt = *reinterpret_cast<void***>(ctx->player);
    if (!is_plausible_ptr(pvt)) return;
    using GetPlayingDataFn = void* (__thiscall*)(void*);
    void* pd = reinterpret_cast<GetPlayingDataFn>(pvt[0xF8 / 4])(ctx->player);
    if (!is_plausible_ptr(pd)) return;

    int16_t ca = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(ctx->player) + 0x14);
    uint32_t seed_uid = static_cast<uint32_t>(*reinterpret_cast<const int32_t*>(vpb + 0x18)) ^
                        static_cast<uint32_t>(safe_get_uid(nat));
    int8_t* attrs_79 = reinterpret_cast<int8_t*>(reinterpret_cast<uint8_t*>(pd) + 0x1C);

    int n_capped = weak_nt_apply_grey_cap_pure(
        true, true, rank,
        g_wnt_grey_cfg.min_fifa_rank,
        g_wnt_grey_cfg.max_attr,
        ca, seed_uid, attrs_79);
    if (n_capped > 0) {
        InterlockedIncrement(&g_wnt_grey_capped_players);
    }
}

static void __fastcall hook_vp_mgr_populate_player(void* vp_mgr, void* /*edx*/, void* player, void* vp) {
    if (g_orig_vp_mgr_populate) g_orig_vp_mgr_populate(vp_mgr, player, vp);
    if (g_wnt_grey_cfg.enabled && is_plausible_ptr(player) && is_plausible_ptr(vp)) {
        WeakNtPopulateCtx ctx{ player, vp };
        run_guarded_call(&weak_nt_post_populate_inner, &ctx);
    }
}

static void install_weak_nt_grey_cap_hooks() {
    weak_nt_grey_load_ini_config();
    if (!g_wnt_grey_cfg.enabled) {
        log_newgame_diag("WeakNTGreyCap (Module 47): disabled via [LegacyFixes] weak_nt_grey_cap=0 / env");
        return;
    }
    static const uint8_t exp_prolog[7] = { 0x6A, 0xFF, 0x68, 0x88, 0xA7, 0xDC, 0x00 };
    g_orig_vp_mgr_populate = reinterpret_cast<VpMgrPopulatePlayerFn>(
        install_hook(VA_VP_MGR_POPULATE_PLAYER, exp_prolog, sizeof(exp_prolog),
                     reinterpret_cast<void*>(&hook_vp_mgr_populate_player), true));
    if (g_orig_vp_mgr_populate) {
        log_newgame_diag("WeakNTGreyCap (Module 47): installed at 0x007E94F0 (min_fifa_rank=%d max_attr=%d; real/club/top-mid NTs untouched)",
                         g_wnt_grey_cfg.min_fifa_rank, g_wnt_grey_cfg.max_attr);
    } else {
        log_gfx_error("WeakNTGreyCap (Module 47): hook install FAILED at 0x007E94F0");
    }
}
