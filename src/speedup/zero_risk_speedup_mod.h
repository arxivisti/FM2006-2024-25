// =============================================================================
// Module 48: Zero-Risk Bit-Exact Engine Speedup Suite (v0.9.10)
//            (100% Bit-Exact Parity, 0 Gameplay/Realism/Save-Format Mutation)
// =============================================================================
// Pure CC0 1.0 performance layer targeting verified live hotspots without
// altering a single gameplay calculation, match outcome, RNG value, sort order,
// or .fm save byte:
//
//   1. fast_match_geom_sse2=1 (Match Engine Pure Geometry & Trig — 47% weekly):
//      - 0x00923AD0 (33.3% weekly): exact squared-distance early-reject
//        (sum >= (2*dist+1)^2 <=> isqrt(sum) > 2*dist for 0 <= 2*dist < 4095),
//        inlined trig table (0x008E9390/3E0), inlined angle_diff (0x008ED7D0),
//        and lazy d2 isqrt (computed only in the rare ang < 90 && d1+3*ang > 2*dist
//        && ver >= 0x1A9 path).
//      - 0x00965B20 (4.8% weekly): inlined trig/angle_diff/goal-dist/SSE2 isqrt.
//      - 0x008E9390 & 0x008E93E0 (8.9% weekly): streamlined direct table lookup.
//      - Lock-free counter in 0x0098E100 (removes atomic lock xadd per call).
//   2. fast_strcmp_ascii=1 (CompareStringW MSLU 0x0131F0A0 + 0x00C4E770):
//      - Note: 0x00C6A400 in fm2006_2024.exe is MessageBoxW (untouched!).
//      - Real CompareStringW is MSLU slot 0x0131F0A0 (called by wcscoll via
//        __crtCompareStringW @ 0x00D88981). Fast-paths verified safe ASCII
//        subset (' ', '0'..'9', 'A'..'Z', 'a'..'z') ONLY on startup-verified
//        locales; ALL punctuation ('-', '\'', etc.), control chars, combining
//        marks, and non-ASCII fall back directly to live KERNEL32!CompareStringW.
//      - 0x00C4E770 (FM_STRING icase compare): inline ASCII tolower fast-path
//        preserving exact arg1-vs-arg0 sign, delegating >= 0x80 to 0x00CDC7D0.
//   3. fast_mt19937_sse2=1 (0x00C4E0A0 MT19937::twist + 0x00C4E2F0 seed):
//      - 4-wide SSE2 MT19937 twist (56 + 99 vector iterations) + unrolled seed
//        keeping mt[0..624] 100% bit-identical in memory.
//   4. fast_skin_asset_cache=1 (+ .pks RAM-cache expansion in Module 45B):
//      - Read-only RAM cache for small .png / .xml skin assets (<= 128 KB,
//        max 1024 entries / 24 MB cap), strictly keyed by normalized full path
//        (never basename alone), with automatic invalidation on write/delete.
//      - .pkm match files are EXPLICITLY NEVER read-cached.
//   5. fast_ai_tail_opt=1 (AI Transfer Scan Tails — 11.5% New Game / 10.4% wk):
//      - AI Loop #2 (0x004171E0 -> 0x00417351): skips redundant 0x004172CE
//        re-evaluation when hoisted Loop #2 filter already verified wants_player,
//        wants_person, is_foreign, and club contract (cct -> ebx).
//      - AI Loop #1 (0x0041802D..0x004180E2) & AI Club Scan (0x00796517..0x00796632):
//        replaces x87 fnstcw/fldcw/fcomp/fistp + 4x CLUB::get_rep with 1x get_rep
//        and bit-exact SSE2 min(val - rep^2/1000, floor(val*0.7)), plus early
//        0xFF table skip & 1x 0x00A1E1D0 in 0x00796517.
//      - AI Pre-Loop (0x00416F15..0x00416F54): replaces x87 fild/fidiv/fnstcw/
//        fldcw/fistp stall with bit-exact SSE2 double + _mm_cvttsd_si32.
//
// Master kill-switch: env FM2006_NO_ZERO_RISK_SPEEDUP=1 or per-feature
// [Speedup] INI flags (default 1) and FM2006_NO_...=1 env overrides.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <emmintrin.h>
#include <atomic>

// =============================================================================
// 0. Configuration, Kill-Switches & Live Counters
// =============================================================================
struct ZrsConfig {
    bool fast_match_geom_sse2;   // [Speedup] fast_match_geom_sse2=1
    bool fast_strcmp_ascii;      // [Speedup] fast_strcmp_ascii=1
    bool fast_mt19937_sse2;      // [Speedup] fast_mt19937_sse2=1
    bool fast_skin_asset_cache;  // [Speedup] fast_skin_asset_cache=1
    bool fast_ai_tail_opt;       // [Speedup] fast_ai_tail_opt=1
};

static ZrsConfig g_zrs_cfg        = { true, true, true, true, true };
static bool      g_zrs_cfg_loaded = false;

struct ZrsStats {
    uint64_t geom_923_calls       = 0;
    uint64_t geom_923_early_rej   = 0;
    uint64_t geom_923_d2_skipped  = 0;
    uint64_t geom_965_calls       = 0;
    uint64_t csw_fast_hits        = 0;
    uint64_t csw_fallbacks        = 0;
    uint64_t fmstr_icmp_fast      = 0;
    uint64_t mt_twist_calls       = 0;
    uint64_t mt_seed_calls        = 0;
    uint64_t ai_loop2_bypasses    = 0;
    uint64_t ai_41802d_calls      = 0;
    uint64_t ai_796517_calls      = 0;
    uint64_t ai_796517_ff_skips   = 0;
    uint64_t ai_416f15_calls      = 0;
};
static ZrsStats g_zrs_stats;

static inline bool zrs_env_flag_set(const char* name) {
    char buf[16] = {};
    return GetEnvironmentVariableA(name, buf, sizeof(buf)) > 0 && buf[0] == '1';
}

static void zrs_load_ini_config() {
    if (g_zrs_cfg_loaded) return;
    g_zrs_cfg_loaded = true;
    g_zrs_cfg = { true, true, true, true, true };

    if (zrs_env_flag_set("FM2006_NO_ZERO_RISK_SPEEDUP")) {
        g_zrs_cfg = { false, false, false, false, false };
        return;
    }

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&zrs_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_zrs_cfg.fast_match_geom_sse2  = GetPrivateProfileIntA("Speedup", "fast_match_geom_sse2",  1, ini_path) != 0;
                g_zrs_cfg.fast_strcmp_ascii     = GetPrivateProfileIntA("Speedup", "fast_strcmp_ascii",     1, ini_path) != 0;
                g_zrs_cfg.fast_mt19937_sse2     = GetPrivateProfileIntA("Speedup", "fast_mt19937_sse2",     1, ini_path) != 0;
                g_zrs_cfg.fast_skin_asset_cache = GetPrivateProfileIntA("Speedup", "fast_skin_asset_cache", 1, ini_path) != 0;
                g_zrs_cfg.fast_ai_tail_opt      = GetPrivateProfileIntA("Speedup", "fast_ai_tail_opt",      1, ini_path) != 0;
            }
        }
    }

    if (zrs_env_flag_set("FM2006_NO_FAST_MATCH_GEOM"))   g_zrs_cfg.fast_match_geom_sse2  = false;
    if (zrs_env_flag_set("FM2006_NO_FAST_STRCMP_ASCII")) g_zrs_cfg.fast_strcmp_ascii     = false;
    if (zrs_env_flag_set("FM2006_NO_FAST_MT19937"))      g_zrs_cfg.fast_mt19937_sse2     = false;
    if (zrs_env_flag_set("FM2006_NO_FAST_SKIN_CACHE"))   g_zrs_cfg.fast_skin_asset_cache = false;
    if (zrs_env_flag_set("FM2006_NO_FAST_AI_TAIL_OPT"))  g_zrs_cfg.fast_ai_tail_opt      = false;
}

// =============================================================================
// 1. Match Engine Pure Geometry & Trig (0x008E9390/3E0, 0x00923AD0, 0x00965B20)
// =============================================================================
static inline uint32_t zrs_isqrt_from_sum_sse2(uint32_t sum) {
    if (__builtin_expect(sum >= 0x00FFE001u, 0)) return 4095u;
    __m128d v = _mm_cvtsi32_sd(_mm_setzero_pd(), static_cast<int32_t>(sum));
    __m128d s = _mm_sqrt_sd(v, v);
    uint32_t r = static_cast<uint32_t>(_mm_cvttsd_si32(s));
    if (__builtin_expect(r * r > sum, 0)) --r;
    else if (__builtin_expect((r + 1u) * (r + 1u) <= sum, 0)) ++r;
    return r;
}

// Exact signed magic divisions matching MSVC 2003 codegen across all int32_t
static inline int32_t zrs_div50_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x51EB851FLL) >> 32);
    int32_t q  = hi >> 4;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

static inline int32_t zrs_div200_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x51EB851FLL) >> 32);
    int32_t q  = hi >> 6;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

static inline int32_t zrs_div3_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x55555556LL) >> 32);
    return hi + static_cast<int32_t>(static_cast<uint32_t>(hi) >> 31);
}

static inline int32_t zrs_div10_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x66666667LL) >> 32);
    int32_t q  = hi >> 2;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

static inline int32_t zrs_div5_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x66666667LL) >> 32);
    int32_t q  = hi >> 1;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

// 0x00965B9D: imul 0x99999999 (signed -0x66666667); sar edx, 1; + sign -> -(v/5)
static inline int32_t zrs_neg_div5_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * static_cast<int64_t>(static_cast<int32_t>(0x99999999u))) >> 32);
    int32_t q  = hi >> 1;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

// 0x00965D11: imul 0x49F49F49; sub edx, ecx; sar edx, 5; + sign -> -(v/45)
static inline int32_t zrs_neg_div45_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x49F49F49LL) >> 32);
    int32_t d  = (hi - v) >> 5;
    return d + static_cast<int32_t>(static_cast<uint32_t>(d) >> 31);
}

// Exact replacement for 0x008E9390 (dx) & 0x008E93E0 (dy)
// Table layout at 0x013336E8: int32_t[angle][100][3]; +0x258 (50*12) = 0x01333940
static inline int32_t zrs_trig_dx_pure(const int32_t* trig_tbl, int32_t dir_deg, int32_t dist) {
    const int32_t a = static_cast<int32_t>(static_cast<int16_t>(dir_deg));
    if (dist < 100) {
        return trig_tbl[(a * 100 + dist) * 3];
    }
    return zrs_div50_exact(trig_tbl[(a * 100 + 50) * 3] * dist);
}

static inline int32_t zrs_trig_dy_pure(const int32_t* trig_tbl, int32_t dir_deg, int32_t dist) {
    const int32_t a = static_cast<int32_t>(static_cast<int16_t>(dir_deg));
    if (dist < 100) {
        return trig_tbl[(a * 100 + dist) * 3 + 1];
    }
    return zrs_div50_exact(trig_tbl[(a * 100 + 50) * 3 + 1] * dist);
}

static int32_t __cdecl hook_zrs_trig_dx(int32_t dir_deg, int32_t dist) {
    return zrs_trig_dx_pure(reinterpret_cast<const int32_t*>(0x013336E8u), dir_deg, dist);
}

static int32_t __cdecl hook_zrs_trig_dy(int32_t dir_deg, int32_t dist) {
    return zrs_trig_dy_pure(reinterpret_cast<const int32_t*>(0x013336E8u), dir_deg, dist);
}

// Exact replacement for 0x008ED7D0 (match::angle_diff)
static inline int16_t zrs_angle_diff_pure(int32_t a1, int32_t a2) {
    const int32_t diff = a1 - a2;
    const int16_t ax   = static_cast<int16_t>(diff);
    if (ax > 180)  return static_cast<int16_t>(360 - diff);
    if (ax < -180) return static_cast<int16_t>(diff + 360);
    if (ax < 0)    return static_cast<int16_t>(-diff);
    return ax;
}

// Exact replacement for 0x008E9490 (player::dist_to_point_with_offset)
static inline int32_t zrs_player_dist_to_pt_pure(const uint8_t* p, const uint8_t* off_tbl, int32_t tx, int32_t ty) {
    const int32_t pdir = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(p + 0x4C));
    const int32_t ox   = *reinterpret_cast<const int32_t*>(off_tbl + pdir * 60);
    const int32_t oy   = *reinterpret_cast<const int32_t*>(off_tbl + pdir * 60 + 4);
    const int32_t dx   = tx - ox - *reinterpret_cast<const int32_t*>(p + 0x44);
    const int32_t dy   = ty - oy - *reinterpret_cast<const int32_t*>(p + 0x48);
    return static_cast<int32_t>(hdb_match_isqrt_sse2_core(dx, dy));
}

// Exact replacement for 0x0091B200 (dist to attacking goal) & 0x0091B230 (dist to own goal)
static inline int32_t zrs_goal_dist_91B200_pure(const uint8_t* self, int32_t px, int32_t py) {
    const int32_t gy = (self[0x57] != 0u) ? 0 : *reinterpret_cast<const int32_t*>(self + 0x78);
    const int32_t gx = *reinterpret_cast<const int32_t*>(self + 0x80);
    return static_cast<int32_t>(hdb_match_isqrt_sse2_core(gx - px, gy - py));
}

static inline int32_t zrs_goal_dist_91B230_pure(const uint8_t* self, int32_t px, int32_t py) {
    const int32_t gy = (self[0x57] != 0u) ? *reinterpret_cast<const int32_t*>(self + 0x78) : 0;
    const int32_t gx = *reinterpret_cast<const int32_t*>(self + 0x80);
    return static_cast<int32_t>(hdb_match_isqrt_sse2_core(gx - px, gy - py));
}

// ---- 0x00923AD0: Bit-Exact Fast Implementation & Vanilla Reference ----
// Callback signatures for testable core:
//   atan2_fn(sx, sy, px, py, sdir) -> int16_t
//   prep_grid_fn(self_match)       -> void
template <typename Atan2Fn, typename PrepGridFn>
static inline int32_t zrs_match_geom_923AD0_core(
    const uint8_t* self, int32_t dir_deg, const uint8_t* team_obj, int32_t dist, const uint8_t* ignore_player,
    const int32_t* trig_tbl, const uint8_t* off_tbl, Atan2Fn atan2_fn, PrepGridFn prep_grid_fn,
    uint64_t* out_early_rej = nullptr, uint64_t* out_d2_skipped = nullptr)
{
    int32_t score = 0;
    const int32_t self_x = *reinterpret_cast<const int32_t*>(self + 0x44);
    const int32_t self_y = *reinterpret_cast<const int32_t*>(self + 0x48);

    if (dist > -1) {
        const int32_t target_x = self_x + zrs_trig_dx_pure(trig_tbl, dir_deg, dist);
        const int32_t target_y = self_y + zrs_trig_dy_pure(trig_tbl, dir_deg, dist);
        const uint32_t count   = *reinterpret_cast<const uint32_t*>(team_obj + 0x680);
        const uint8_t* const* cur = reinterpret_cast<const uint8_t* const*>(team_obj + 0x620);
        const uint8_t* const* end = cur + count;

        const uint8_t* self_match = *reinterpret_cast<const uint8_t* const*>(self + 0x64);
        const uint16_t match_ver  = *reinterpret_cast<const uint16_t*>(self_match + 0x0A);
        const int16_t  self_dir   = *reinterpret_cast<const int16_t*>(self + 0x4C);
        const uint8_t* self_t68   = *reinterpret_cast<const uint8_t* const*>(self + 0x68);
        const uint8_t* self_t6c   = *reinterpret_cast<const uint8_t* const*>(self + 0x6C);

        const int32_t  two_dist   = static_cast<int32_t>(static_cast<uint32_t>(dist) + static_cast<uint32_t>(dist));
        const bool     can_sq_rej = (two_dist >= 0 && two_dist < 4095);
        const uint32_t thr_sq     = can_sq_rej ? (static_cast<uint32_t>(two_dist + 1) * static_cast<uint32_t>(two_dist + 1)) : 0u;
        const bool     is_t6c     = (team_obj == self_t6c);
        const bool     is_t68     = (team_obj == self_t68);
        const int32_t  d_plus     = dist + 0x78;
        const int32_t  t68_lim    = (two_dist < d_plus) ? two_dist : d_plus;

        for (; cur < end; ++cur) {
            const uint8_t* p = *cur;
            if (*reinterpret_cast<const int32_t*>(p + 0xACC) == 0x1DF) {
                const uint8_t* pm = *reinterpret_cast<const uint8_t* const*>(p + 0x64);
                const uint32_t fl = *reinterpret_cast<const uint32_t*>(pm + 0xA0C);
                if (((fl >> 17) & 1u) != 0u) continue;
            }
            if (p == self) continue;
            if (match_ver >= 0x1ADu && p == ignore_player) continue;

            const int32_t p_dir = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(p + 0x4C));
            const int32_t ox    = *reinterpret_cast<const int32_t*>(off_tbl + p_dir * 60);
            const int32_t oy    = *reinterpret_cast<const int32_t*>(off_tbl + p_dir * 60 + 4);
            const int32_t px    = *reinterpret_cast<const int32_t*>(p + 0x44);
            const int32_t py    = *reinterpret_cast<const int32_t*>(p + 0x48);

            const int32_t  dx1  = self_x - ox - px;
            const int32_t  dy1  = self_y - oy - py;
            const uint32_t sum1 = (static_cast<uint32_t>(dx1) * static_cast<uint32_t>(dx1)) +
                                  (static_cast<uint32_t>(dy1) * static_cast<uint32_t>(dy1));
            if (can_sq_rej && sum1 >= thr_sq) {
                if (out_early_rej) ++(*out_early_rej);
                if (out_d2_skipped) ++(*out_d2_skipped);
                continue;
            }
            const int32_t d1 = static_cast<int32_t>(zrs_isqrt_from_sum_sse2(sum1));
            if (d1 > two_dist) {
                if (out_d2_skipped) ++(*out_d2_skipped);
                continue;
            }

            const int16_t a_to_p = atan2_fn(self_x, self_y, px, py, static_cast<int32_t>(self_dir));
            int16_t ang = zrs_angle_diff_pure(dir_deg, static_cast<int32_t>(a_to_p));

            if (is_t6c && d1 > dist) {
                const int16_t diff16 = static_cast<int16_t>(d1 - dist);
                ang = static_cast<int16_t>(ang + zrs_div3_exact(static_cast<int32_t>(diff16)));
            } else if (is_t68 && d1 > t68_lim) {
                const int16_t diff16 = static_cast<int16_t>(d1 - t68_lim);
                ang = static_cast<int16_t>(ang + zrs_div3_exact(static_cast<int32_t>(diff16)));
            }

            if (ang > 45) ang = static_cast<int16_t>(static_cast<int32_t>(ang) * 3 - 90);
            if (ang >= 90) {
                if (out_d2_skipped) ++(*out_d2_skipped);
                continue;
            }

            const int32_t ang32 = static_cast<int32_t>(ang);
            if (d1 + ang32 * 3 > two_dist) {
                if (match_ver < 0x1A9u) {
                    if (out_d2_skipped) ++(*out_d2_skipped);
                    continue;
                }
                // Lazy d2: only evaluated when actually needed!
                const int32_t dx2 = target_x - ox - px;
                const int32_t dy2 = target_y - oy - py;
                const int32_t d2  = static_cast<int32_t>(hdb_match_isqrt_sse2_core(dx2, dy2));
                if (d2 >= d1 + 60) continue;
            } else {
                if (out_d2_skipped) ++(*out_d2_skipped);
            }

            int32_t pts = 20 - zrs_div200_exact(ang32 * d1);
            if (pts < 0) pts = 0;
            if (match_ver < 0x1A9u && pts < 10) {
                pts = zrs_div10_exact(pts * pts);
            }
            score += pts;
        }
        return score;
    }

    // Branch 2: dist <= -1 (zone density scan at s = 100, 200, 300)
    const uint8_t* self_match = *reinterpret_cast<const uint8_t* const*>(self + 0x64);
    prep_grid_fn(const_cast<uint8_t*>(self_match));
    int8_t prev_zx = -1;
    int8_t prev_zy = -1;
    const int32_t max_x  = *reinterpret_cast<const int32_t*>(self + 0x7C);
    const int32_t max_y  = *reinterpret_cast<const int32_t*>(self + 0x78);
    const int32_t cell_w = *reinterpret_cast<const int32_t*>(self_match + 0xA2C);
    const int32_t cell_h = *reinterpret_cast<const int32_t*>(self_match + 0xA30);
    const int32_t side   = (team_obj == *reinterpret_cast<const uint8_t* const*>(self + 0x68))
        ? static_cast<int32_t>(static_cast<int8_t>(self[0x74]))
        : (1 - static_cast<int32_t>(static_cast<int8_t>(self[0x74])));

    for (int32_t s = 100; s < 400; s += 100) {
        const int32_t bx = self_x + zrs_trig_dx_pure(trig_tbl, dir_deg, s);
        const int32_t by = self_y + zrs_trig_dy_pure(trig_tbl, dir_deg, s);
        if (bx < 0 || bx > max_x || by < 0 || by > max_y) break;
        const int32_t qx = bx / cell_w;
        const int8_t  zx = (qx < 0) ? 0 : ((qx > 11) ? 11 : static_cast<int8_t>(qx));
        const int32_t qy = by / cell_h;
        const int8_t  zy = (qy < 0) ? 0 : ((qy > 17) ? 17 : static_cast<int8_t>(qy));
        if (zx != prev_zx || zy != prev_zy) {
            prev_zx = zx;
            prev_zy = zy;
            const int32_t cell = static_cast<int32_t>(zx) * 18 + static_cast<int32_t>(zy);
            score += static_cast<int32_t>(static_cast<int8_t>(self_match[0xA8C + cell * 104 + side]));
        }
    }
    return score;
}

// Strict vanilla reference clone of 0x00923AD0 (always computes both d1 and d2 via vanilla isqrt!)
template <typename Atan2Fn, typename PrepGridFn>
static inline int32_t zrs_match_geom_923AD0_vanilla_ref(
    const uint8_t* self, int32_t dir_deg, const uint8_t* team_obj, int32_t dist, const uint8_t* ignore_player,
    const int32_t* trig_tbl, const uint8_t* off_tbl, Atan2Fn atan2_fn, PrepGridFn prep_grid_fn)
{
    int32_t score = 0;
    if (dist > -1) {
        const int32_t target_x = *reinterpret_cast<const int32_t*>(self + 0x44) + zrs_trig_dx_pure(trig_tbl, dir_deg, dist);
        const int32_t target_y = *reinterpret_cast<const int32_t*>(self + 0x48) + zrs_trig_dy_pure(trig_tbl, dir_deg, dist);
        const uint32_t count   = *reinterpret_cast<const uint32_t*>(team_obj + 0x680);
        const uint8_t* const* cur = reinterpret_cast<const uint8_t* const*>(team_obj + 0x620);
        const uint8_t* const* end = cur + count;
        for (; cur < end; ++cur) {
            const uint8_t* p = *cur;
            if (*reinterpret_cast<const int32_t*>(p + 0xACC) == 0x1DF) {
                const uint8_t* pm = *reinterpret_cast<const uint8_t* const*>(p + 0x64);
                if (((*reinterpret_cast<const uint32_t*>(pm + 0xA0C) >> 17) & 1u) != 0u) continue;
            }
            if (p == self) continue;
            const uint8_t* sm = *reinterpret_cast<const uint8_t* const*>(self + 0x64);
            if (*reinterpret_cast<const uint16_t*>(sm + 0x0A) >= 0x1ADu && p == ignore_player) continue;
            const int32_t pdir = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(p + 0x4C));
            const int32_t ox   = *reinterpret_cast<const int32_t*>(off_tbl + pdir * 60);
            const int32_t oy   = *reinterpret_cast<const int32_t*>(off_tbl + pdir * 60 + 4);
            const int32_t d1   = static_cast<int32_t>(hdb_match_isqrt_vanilla_ref(
                *reinterpret_cast<const int32_t*>(self + 0x44) - ox - *reinterpret_cast<const int32_t*>(p + 0x44),
                *reinterpret_cast<const int32_t*>(self + 0x48) - oy - *reinterpret_cast<const int32_t*>(p + 0x48)));
            const int32_t d2   = static_cast<int32_t>(hdb_match_isqrt_vanilla_ref(
                target_x - ox - *reinterpret_cast<const int32_t*>(p + 0x44),
                target_y - oy - *reinterpret_cast<const int32_t*>(p + 0x48)));
            const int32_t two_dist = static_cast<int32_t>(static_cast<uint32_t>(dist) + static_cast<uint32_t>(dist));
            if (d1 > two_dist) continue;
            const int16_t a_to_p = atan2_fn(*reinterpret_cast<const int32_t*>(self + 0x44),
                                            *reinterpret_cast<const int32_t*>(self + 0x48),
                                            *reinterpret_cast<const int32_t*>(p + 0x44),
                                            *reinterpret_cast<const int32_t*>(p + 0x48),
                                            static_cast<int32_t>(*reinterpret_cast<const int16_t*>(self + 0x4C)));
            int16_t ang = zrs_angle_diff_pure(dir_deg, static_cast<int32_t>(a_to_p));
            if (team_obj == *reinterpret_cast<const uint8_t* const*>(self + 0x6C) && d1 > dist) {
                ang = static_cast<int16_t>(ang + zrs_div3_exact(static_cast<int32_t>(static_cast<int16_t>(d1 - dist))));
            } else if (team_obj == *reinterpret_cast<const uint8_t* const*>(self + 0x68)) {
                int32_t lim = (two_dist < dist + 0x78) ? two_dist : (dist + 0x78);
                if (d1 > lim) {
                    ang = static_cast<int16_t>(ang + zrs_div3_exact(static_cast<int32_t>(static_cast<int16_t>(d1 - lim))));
                }
            }
            if (ang > 45) ang = static_cast<int16_t>(static_cast<int32_t>(ang) * 3 - 90);
            if (ang >= 90) continue;
            const int32_t ang32 = static_cast<int32_t>(ang);
            if (d1 + ang32 * 3 > two_dist) {
                if (*reinterpret_cast<const uint16_t*>(sm + 0x0A) < 0x1A9u) continue;
                if (d2 >= d1 + 60) continue;
            }
            int32_t pts = 20 - zrs_div200_exact(ang32 * d1);
            if (pts < 0) pts = 0;
            if (*reinterpret_cast<const uint16_t*>(sm + 0x0A) < 0x1A9u && pts < 10) {
                pts = zrs_div10_exact(pts * pts);
            }
            score += pts;
        }
        return score;
    }
    const uint8_t* sm = *reinterpret_cast<const uint8_t* const*>(self + 0x64);
    prep_grid_fn(const_cast<uint8_t*>(sm));
    int8_t prev_zx = -1, prev_zy = -1;
    for (int32_t s = 100; s < 400; s += 100) {
        const int32_t bx = *reinterpret_cast<const int32_t*>(self + 0x44) + zrs_trig_dx_pure(trig_tbl, dir_deg, s);
        const int32_t by = *reinterpret_cast<const int32_t*>(self + 0x48) + zrs_trig_dy_pure(trig_tbl, dir_deg, s);
        if (bx < 0 || bx > *reinterpret_cast<const int32_t*>(self + 0x7C) ||
            by < 0 || by > *reinterpret_cast<const int32_t*>(self + 0x78)) break;
        const int32_t qx = bx / *reinterpret_cast<const int32_t*>(sm + 0xA2C);
        const int8_t  zx = (qx < 0) ? 0 : ((qx > 11) ? 11 : static_cast<int8_t>(qx));
        const int32_t qy = by / *reinterpret_cast<const int32_t*>(sm + 0xA30);
        const int8_t  zy = (qy < 0) ? 0 : ((qy > 17) ? 17 : static_cast<int8_t>(qy));
        if (zx != prev_zx || zy != prev_zy) {
            prev_zx = zx; prev_zy = zy;
            const int32_t side = (team_obj == *reinterpret_cast<const uint8_t* const*>(self + 0x68))
                ? static_cast<int32_t>(static_cast<int8_t>(self[0x74]))
                : (1 - static_cast<int32_t>(static_cast<int8_t>(self[0x74])));
            score += static_cast<int32_t>(static_cast<int8_t>(sm[0xA8C + (static_cast<int32_t>(zx) * 18 + static_cast<int32_t>(zy)) * 104 + side]));
        }
    }
    return score;
}

using ZrsMatchAtan2Fn  = int16_t (__fastcall*)(int32_t sx, int32_t sy, int32_t px, int32_t py, int32_t sdir);
using ZrsMatchPrepFn   = void    (__thiscall*)(void* match);

static int32_t __fastcall hook_zrs_match_geom_923AD0(
    uint8_t* self, void* /*edx*/, int32_t dir_deg, uint8_t* team_obj, int32_t dist, uint8_t* ignore_player)
{
    ++g_zrs_stats.geom_923_calls;
    return zrs_match_geom_923AD0_core(
        self, dir_deg, team_obj, dist, ignore_player,
        reinterpret_cast<const int32_t*>(0x013336E8u),
        reinterpret_cast<const uint8_t*>(0x0139CE68u),
        [](int32_t sx, int32_t sy, int32_t px, int32_t py, int32_t sdir) -> int16_t {
            return reinterpret_cast<ZrsMatchAtan2Fn>(0x0098E210u)(sx, sy, px, py, sdir);
        },
        [](void* m) {
            reinterpret_cast<ZrsMatchPrepFn>(0x008E9B20u)(m);
        },
        &g_zrs_stats.geom_923_early_rej, &g_zrs_stats.geom_923_d2_skipped);
}

// ---- 0x00965B20: Bit-Exact Fast Implementation & Vanilla Reference ----
template <typename HasOppFn, typename GoalAngFn, typename AvgAngFn, typename PtAngFn, typename IsqrtFn>
static inline uint8_t zrs_match_geom_965B20_core(
    uint8_t* self, int32_t y_pos, uint8_t check_flag,
    const int32_t* trig_tbl, const uint8_t* off_tbl,
    HasOppFn has_opp_fn, GoalAngFn goal_ang_fn, AvgAngFn avg_ang_fn, PtAngFn pt_ang_fn, IsqrtFn isqrt_fn)
{
    const uint8_t  side_flag = self[0x57];
    const int32_t  self_y    = *reinterpret_cast<const int32_t*>(self + 0x48);
    int32_t        edi       = (side_flag != 0u) ? (y_pos - self_y) : (self_y - y_pos);

    if (check_flag != 0u) {
        if (edi < 0 && has_opp_fn(self) != 0) {
            const uint8_t* opp   = *reinterpret_cast<const uint8_t* const*>(self + 0xCD0);
            const int32_t  gdir  = (opp[0x57] != 0u) ? 0 : 180;
            const int16_t  odir  = *reinterpret_cast<const int16_t*>(opp + 0x54);
            const int16_t  adiff = zrs_angle_diff_pure(static_cast<int32_t>(odir), gdir);
            if (static_cast<int32_t>(adiff) + edi < 0) return 0u;
        }
        const int32_t abs_edi = (edi < 0) ? -edi : edi;
        if (abs_edi < 100) {
            const int32_t neg_div5 = zrs_neg_div5_exact(*reinterpret_cast<const int32_t*>(self + 0x60));
            if (edi > neg_div5 || edi > -30) {
                if (has_opp_fn(self) != 0) {
                    uint8_t* opp = *reinterpret_cast<uint8_t**>(self + 0xCD0);
                    if (*reinterpret_cast<const void* const*>(opp + 0x68) !=
                        *reinterpret_cast<const void* const*>(self + 0x68)) {
                        void* sm = *reinterpret_cast<void**>(self + 0x64);
                        const int32_t gdir = (opp[0x57] != 0u) ? 0 : 180;
                        const int32_t ga1  = goal_ang_fn(opp);
                        const int32_t b1   = avg_ang_fn(sm, ga1, gdir, 0);
                        const int32_t b2   = avg_ang_fn(sm,
                                                        static_cast<int32_t>(*reinterpret_cast<const int16_t*>(opp + 0x54)),
                                                        static_cast<int32_t>(*reinterpret_cast<const int16_t*>(opp + 0x4C)),
                                                        0);
                        const int32_t b3   = avg_ang_fn(sm, b1, b2, 0);
                        const int32_t ga2  = goal_ang_fn(opp);
                        const int32_t ang  = avg_ang_fn(sm, b3, ga2, 0);

                        const int32_t ox = *reinterpret_cast<const int32_t*>(opp + 0x44);
                        const int32_t oy = *reinterpret_cast<const int32_t*>(opp + 0x48);
                        const int32_t gdist = [&]() -> int32_t {
                            const int32_t ogy = (opp[0x57] != 0u) ? *reinterpret_cast<const int32_t*>(opp + 0x78) : 0;
                            const int32_t ogx = *reinterpret_cast<const int32_t*>(opp + 0x80);
                            return static_cast<int32_t>(isqrt_fn(ogx - ox, ogy - oy));
                        }();
                        const int32_t tx = ox + zrs_trig_dx_pure(trig_tbl, ang, gdist);
                        const int32_t ty = oy + zrs_trig_dy_pure(trig_tbl, ang, gdist);

                        auto pdist = [&](const uint8_t* pl) -> int32_t {
                            const int32_t pd = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pl + 0x4C));
                            const int32_t pox = *reinterpret_cast<const int32_t*>(off_tbl + pd * 60);
                            const int32_t poy = *reinterpret_cast<const int32_t*>(off_tbl + pd * 60 + 4);
                            return static_cast<int32_t>(isqrt_fn(
                                tx - pox - *reinterpret_cast<const int32_t*>(pl + 0x44),
                                ty - poy - *reinterpret_cast<const int32_t*>(pl + 0x48)));
                        };
                        int32_t my_d = pdist(self);
                        if (edi < 0) {
                            const int32_t s5 = zrs_div5_exact(*reinterpret_cast<const int32_t*>(self + 0x60));
                            my_d += (-edi) - s5;
                        }
                        const int32_t opp_d = pdist(opp);
                        return (my_d < opp_d) ? 1u : 0u;
                    }
                }
            }
        }
        // Fallback angle adjustment at 0x00965CC6
        const int32_t gy = (side_flag != 0u) ? 0 : *reinterpret_cast<const int32_t*>(self + 0x78);
        const int32_t gx = *reinterpret_cast<const int32_t*>(self + 0x80);
        void* sm         = *reinterpret_cast<void**>(self + 0x64);
        const int32_t bx = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(sm) + 0xA14);
        const int32_t a1 = pt_ang_fn(sm, bx, y_pos, gx, gy);
        const int32_t ref_ang = (side_flag != 0u) ? 180 : 0;
        const int16_t ad = zrs_angle_diff_pure(ref_ang, a1);
        if (ad > 45) {
            const int32_t prod = (static_cast<int32_t>(ad) - 45) * edi;
            edi += zrs_neg_div45_exact(prod);
        }
    }

    // Final comparison at 0x00965D26
    const int32_t self_x = *reinterpret_cast<const int32_t*>(self + 0x44);
    const int32_t gy     = (side_flag != 0u) ? 0 : *reinterpret_cast<const int32_t*>(self + 0x78);
    const int32_t gx     = *reinterpret_cast<const int32_t*>(self + 0x80);
    const int32_t d_self = static_cast<int32_t>(isqrt_fn(gx - self_x, gy - self_y));
    const uint8_t* sm    = *reinterpret_cast<const uint8_t* const*>(self + 0x64);
    const int32_t bx     = *reinterpret_cast<const int32_t*>(sm + 0xA14);
    const int32_t d_ref  = static_cast<int32_t>(isqrt_fn(gx - bx, gy - y_pos));
    return (d_self < d_ref + edi * 2) ? 1u : 0u;
}

using ZrsHasOppFn  = int32_t (__thiscall*)(void* self);
using ZrsGoalAngFn = int32_t (__thiscall*)(void* opp);
using ZrsAvgAngFn  = int32_t (__thiscall*)(void* match, int32_t a1, int32_t a2, int32_t mode);
using ZrsPtAngFn   = int32_t (__thiscall*)(void* match, int32_t x1, int32_t y1, int32_t x2, int32_t y2);

static uint8_t __fastcall hook_zrs_match_geom_965B20(uint8_t* self, void* /*edx*/, int32_t y_pos, uint8_t check_flag) {
    ++g_zrs_stats.geom_965_calls;
    return zrs_match_geom_965B20_core(
        self, y_pos, check_flag,
        reinterpret_cast<const int32_t*>(0x013336E8u),
        reinterpret_cast<const uint8_t*>(0x0139CE68u),
        [](void* s) -> int32_t { return reinterpret_cast<ZrsHasOppFn>(0x00965540u)(s); },
        [](void* o) -> int32_t { return reinterpret_cast<ZrsGoalAngFn>(0x00935BD0u)(o); },
        [](void* m, int32_t a, int32_t b, int32_t c) -> int32_t { return reinterpret_cast<ZrsAvgAngFn>(0x008ED680u)(m, a, b, c); },
        [](void* m, int32_t x1, int32_t y1, int32_t x2, int32_t y2) -> int32_t { return reinterpret_cast<ZrsPtAngFn>(0x008EC860u)(m, x1, y1, x2, y2); },
        [](int32_t dx, int32_t dy) -> uint32_t { return hdb_match_isqrt_sse2_core(dx, dy); });
}

// =============================================================================
// 2. CompareStringW MSLU ASCII Fast-Path (0x0131F0A0) + FM_STRING::icmp (0x00C4E770)
// =============================================================================
// Exact safe ASCII primary rank table: ONLY ' ', '0'..'9', 'A'..'Z', 'a'..'z' are non-zero.
// ALL punctuation ('-', '\'', '.', '_', etc.), control chars, and >= 0x80 return 0 ->
// immediate fallback to live KERNEL32!CompareStringW for 100% locale fidelity!
static constexpr uint8_t kZrsCswSafeRank[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 0x00..0x0F
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 0x10..0x1F
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 0x20=' ' (rank 1), punctuation=0
    2, 3, 4, 5, 6, 7, 8, 9,10,11, 0, 0, 0, 0, 0, 0, // '0'..'9' (ranks 2..11)
    0,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26, // 'A'..'O' (ranks 12..26)
   27,28,29,30,31,32,33,34,35,36,37, 0, 0, 0, 0, 0, // 'P'..'Z' (ranks 27..37)
    0,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26, // 'a'..'o' (ranks 12..26)
   27,28,29,30,31,32,33,34,35,36,37, 0, 0, 0, 0, 0  // 'p'..'z' (ranks 27..37)
};

using ZrsCompareStringWFn = int (WINAPI*)(LCID, DWORD, PCNZWCH, int, PCNZWCH, int);
static ZrsCompareStringWFn g_orig_zrs_compare_string_w = nullptr;
static uint32_t            g_zrs_csw_verified_mask     = 0u; // bit0=INVARIANT, bit1=USER_DEFAULT, bit2=SYS_DEFAULT, bit3=THREAD
static LCID                g_zrs_csw_thread_lcid       = 0u;
static volatile LONG       g_zrs_towlower_state        = 0;  // 0=uninitialized, 1=ascii OK, -1=use slow 0x00CDC7D0
static bool                g_zrs_ascii_towlower_ok     = false;

static bool zrs_verify_csw_lcid_live(ZrsCompareStringWFn orig_fn, LCID lcid) {
    if (!orig_fn) return false;
    // 1. Verify exact primary order across all 63 safe characters (' ', '0'..'9', 'a'..'z', 'A'..'Z')
    static const wchar_t kOrdered[] =
        L" 0123456789aAbBcCdDeEfFgGhHiIjJkKlLmMnNoOpPqQrRsStTuUvVwWxXyYzZ";
    const int n = static_cast<int>(wcslen(kOrdered));
    for (int i = 0; i + 1 < n; ++i) {
        wchar_t a[2] = { kOrdered[i], 0 };
        wchar_t b[2] = { kOrdered[i + 1], 0 };
        int r_cs = orig_fn(lcid, 0u, a, 1, b, 1);
        if (r_cs != CSTR_LESS_THAN) return false;
        int r_ci = orig_fn(lcid, NORM_IGNORECASE, a, 1, b, 1);
        const uint8_t ra = kZrsCswSafeRank[static_cast<uint16_t>(a[0])];
        const uint8_t rb = kZrsCswSafeRank[static_cast<uint16_t>(b[0])];
        const int exp_ci = (ra == rb) ? CSTR_EQUAL : CSTR_LESS_THAN;
        if (r_ci != exp_ci) return false;
    }
    // 2. Verify secondary case tie-breaking direction (first differing index: 'a' < 'A')
    if (orig_fn(lcid, 0u, L"aB", 2, L"Ab", 2) != CSTR_LESS_THAN) return false;
    if (orig_fn(lcid, 0u, L"ab", 2, L"aB", 2) != CSTR_LESS_THAN) return false;
    if (orig_fn(lcid, 0u, L"a",  1, L"a ", 2) != CSTR_LESS_THAN) return false;
    // 3. Reject any locale with ASCII digraph contractions (Czech ch, Hungarian cs/sz/zs/dz, Spanish ll, etc.)
    static const wchar_t* const kDigraphPairs[][2] = {
        { L"ch", L"d" }, { L"cs", L"d" }, { L"cz", L"d" }, { L"dz", L"e" },
        { L"gy", L"h" }, { L"ij", L"j" }, { L"lj", L"m" }, { L"ll", L"m" },
        { L"ly", L"m" }, { L"nj", L"o" }, { L"ny", L"o" }, { L"sz", L"t" },
        { L"ty", L"u" }, { L"zs", L"zz" }, { L"aa", L"b" }, { L"ae", L"b" }
    };
    for (size_t i = 0; i < sizeof(kDigraphPairs) / sizeof(kDigraphPairs[0]); ++i) {
        if (orig_fn(lcid, 0u, kDigraphPairs[i][0], -1, kDigraphPairs[i][1], -1) != CSTR_LESS_THAN) return false;
        if (orig_fn(lcid, NORM_IGNORECASE, kDigraphPairs[i][0], -1, kDigraphPairs[i][1], -1) != CSTR_LESS_THAN) return false;
    }
    return true;
}

static void zrs_init_csw_verification(ZrsCompareStringWFn orig_fn) {
    g_zrs_csw_verified_mask = 0u;
    g_zrs_csw_thread_lcid   = GetThreadLocale();
    if (!orig_fn) return;
    if (zrs_verify_csw_lcid_live(orig_fn, LOCALE_INVARIANT))      g_zrs_csw_verified_mask |= 1u;
    if (zrs_verify_csw_lcid_live(orig_fn, LOCALE_USER_DEFAULT))   g_zrs_csw_verified_mask |= 2u;
    if (zrs_verify_csw_lcid_live(orig_fn, LOCALE_SYSTEM_DEFAULT)) g_zrs_csw_verified_mask |= 4u;
    if (g_zrs_csw_thread_lcid != 0u &&
        zrs_verify_csw_lcid_live(orig_fn, g_zrs_csw_thread_lcid)) g_zrs_csw_verified_mask |= 8u;
}

static inline bool zrs_csw_lcid_allowed(LCID lcid) {
    if (lcid == LOCALE_INVARIANT)      return (g_zrs_csw_verified_mask & 1u) != 0u;
    if (lcid == LOCALE_USER_DEFAULT)   return (g_zrs_csw_verified_mask & 2u) != 0u;
    if (lcid == LOCALE_SYSTEM_DEFAULT) return (g_zrs_csw_verified_mask & 4u) != 0u;
    if (lcid == g_zrs_csw_thread_lcid) return (g_zrs_csw_verified_mask & 8u) != 0u;
    return false;
}

// Pure testable CompareStringW fast-path: returns CSTR_LESS_THAN(1)/CSTR_EQUAL(2)/CSTR_GREATER_THAN(3),
// or 0 to delegate directly to orig_fn!
static inline int zrs_compare_string_w_try_fast(
    LCID Locale, DWORD dwCmpFlags, PCNZWCH s1, int n1, PCNZWCH s2, int n2)
{
    if ((dwCmpFlags & ~static_cast<DWORD>(NORM_IGNORECASE)) != 0u) return 0;
    if (!s1 || !s2 || !zrs_csw_lcid_allowed(Locale)) return 0;
    const bool icase = (dwCmpFlags == NORM_IGNORECASE);

    if (n1 < 0 && n2 < 0) {
        if (n1 != -1 || n2 != -1) return 0;
        int case_tie = 0;
        for (size_t i = 0;; ++i) {
            const uint16_t c1 = static_cast<uint16_t>(s1[i]);
            const uint16_t c2 = static_cast<uint16_t>(s2[i]);
            if (c1 == 0u || c2 == 0u) {
                if (c1 == c2) return (!icase && case_tie != 0) ? case_tie : CSTR_EQUAL;
                // Ensure the trailing char of the longer string is safe ASCII (no punctuation/combining!)
                const uint16_t rem = (c1 != 0u) ? c1 : c2;
                if (rem >= 128u || kZrsCswSafeRank[rem] == 0u) return 0;
                return (c1 == 0u) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
            }
            if (c1 >= 128u || c2 >= 128u) return 0;
            const uint8_t r1 = kZrsCswSafeRank[c1];
            const uint8_t r2 = kZrsCswSafeRank[c2];
            if ((r1 == 0u) | (r2 == 0u)) return 0;
            if (r1 != r2) {
                // Guard against following non-ASCII combining marks (e.g. U+0301)
                if (static_cast<uint16_t>(s1[i + 1]) >= 128u || static_cast<uint16_t>(s2[i + 1]) >= 128u) return 0;
                return (r1 < r2) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
            }
            if (!icase && case_tie == 0 && c1 != c2) {
                case_tie = (c1 >= static_cast<uint16_t>(L'a')) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
            }
        }
    }

    if (n1 < 0 || n2 < 0) return 0;
    const int min_n = (n1 < n2) ? n1 : n2;
    int case_tie = 0;
    for (int i = 0; i < min_n; ++i) {
        const uint16_t c1 = static_cast<uint16_t>(s1[i]);
        const uint16_t c2 = static_cast<uint16_t>(s2[i]);
        if (c1 >= 128u || c2 >= 128u) return 0;
        const uint8_t r1 = kZrsCswSafeRank[c1];
        const uint8_t r2 = kZrsCswSafeRank[c2];
        if ((r1 == 0u) | (r2 == 0u)) return 0;
        if (r1 != r2) {
            if ((i + 1 < n1 && static_cast<uint16_t>(s1[i + 1]) >= 128u) ||
                (i + 1 < n2 && static_cast<uint16_t>(s2[i + 1]) >= 128u)) return 0;
            return (r1 < r2) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
        }
        if (!icase && case_tie == 0 && c1 != c2) {
            case_tie = (c1 >= static_cast<uint16_t>(L'a')) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
        }
    }
    if (n1 == n2) return (!icase && case_tie != 0) ? case_tie : CSTR_EQUAL;
    const uint16_t next_c = (n1 > n2) ? static_cast<uint16_t>(s1[min_n]) : static_cast<uint16_t>(s2[min_n]);
    if (next_c >= 128u || kZrsCswSafeRank[next_c] == 0u) return 0;
    return (n1 < n2) ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
}

static int WINAPI hook_zrs_compare_string_w(
    LCID Locale, DWORD dwCmpFlags, PCNZWCH lpString1, int cchCount1, PCNZWCH lpString2, int cchCount2)
{
    if (g_zrs_cfg.fast_strcmp_ascii) {
        int r = zrs_compare_string_w_try_fast(Locale, dwCmpFlags, lpString1, cchCount1, lpString2, cchCount2);
        if (r != 0) {
            ++g_zrs_stats.csw_fast_hits;
            return r;
        }
    }
    ++g_zrs_stats.csw_fallbacks;
    return g_orig_zrs_compare_string_w
        ? g_orig_zrs_compare_string_w(Locale, dwCmpFlags, lpString1, cchCount1, lpString2, cchCount2)
        : CompareStringW(Locale, dwCmpFlags, lpString1, cchCount1, lpString2, cchCount2);
}

// ---- 0x00C4E770: FM_STRING case-insensitive compare (exact arg1 vs arg0 direction!) ----
// Verified disassembly 0x00C4E786..0x00C4E7A6:
//   edi = towlower(arg1[i]); eax = towlower(arg0[i]);
//   if (edi < eax) return -1; if (edi > eax) return +1;
template <typename TowlowerFn>
static inline int32_t zrs_fmstr_icmp_core(const wchar_t* arg0, const wchar_t* arg1, int32_t len,
                                          bool ascii_ok, TowlowerFn slow_towlower) {
    if (len <= 0) return 0;
    for (int32_t i = 0; i < len; ++i) {
        uint16_t c1 = static_cast<uint16_t>(arg1[i]);
        uint16_t c0 = static_cast<uint16_t>(arg0[i]);
        if (c1 == c0) continue;
        uint16_t l1, l0;
        if (ascii_ok && ((c1 | c0) < 0x80u)) {
            l1 = (c1 >= static_cast<uint16_t>(L'A') && c1 <= static_cast<uint16_t>(L'Z')) ? static_cast<uint16_t>(c1 + 32u) : c1;
            l0 = (c0 >= static_cast<uint16_t>(L'A') && c0 <= static_cast<uint16_t>(L'Z')) ? static_cast<uint16_t>(c0 + 32u) : c0;
        } else {
            l1 = slow_towlower(c1);
            l0 = slow_towlower(c0);
        }
        if (l1 < l0) return -1;
        if (l1 > l0) return 1;
    }
    return 0;
}

using ZrsFmTowlowerFn = uint16_t (__cdecl*)(uint32_t ch);

static inline bool zrs_ensure_ascii_towlower_checked() {
    LONG st = g_zrs_towlower_state;
    if (__builtin_expect(st != 0, 1)) return st > 0;
    // Lazy check on first live call AFTER fm2006_2024.exe CRT (_mtinit/_getptd) is initialized!
    // NEVER call 0x00CDC7D0 during DllMain (causes 0xC0000142 STATUS_DLL_INIT_FAILED!).
    bool ok = true;
    auto fm_tl = reinterpret_cast<ZrsFmTowlowerFn>(0x00CDC7D0u);
    for (uint32_t c = 0u; c < 128u; ++c) {
        uint16_t exp = (c >= 'A' && c <= 'Z') ? static_cast<uint16_t>(c + 32u) : static_cast<uint16_t>(c);
        if (fm_tl(c) != exp) { ok = false; break; }
    }
    g_zrs_ascii_towlower_ok = ok;
    InterlockedExchange(&g_zrs_towlower_state, ok ? 1 : -1);
    return ok;
}

static int32_t __cdecl hook_zrs_fmstr_icmp_C4E770(const wchar_t* arg0, const wchar_t* arg1, int32_t len) {
    ++g_zrs_stats.fmstr_icmp_fast;
    const bool ascii_ok = zrs_ensure_ascii_towlower_checked();
    return zrs_fmstr_icmp_core(arg0, arg1, len, ascii_ok,
                               [](uint16_t ch) -> uint16_t {
                                   return reinterpret_cast<ZrsFmTowlowerFn>(0x00CDC7D0u)(static_cast<uint32_t>(ch));
                               });
}

// =============================================================================
// 3. MT19937 SSE2 Vectorized Twist (0x00C4E0A0) & Fast Seed (0x00C4E2F0)
// =============================================================================
// Exact FM 2006 MT19937 layout: uint32_t mt[624] at +0x000, uint32_t left at +0x9C0 (624*4).
// Scalar reference matching FM 2006 MSVC 2003 0x00C4E0A0 (vectorize disabled for truthful Before/After bench).
static __attribute__((noinline)) void zrs_mt19937_twist_vanilla_ref(uint32_t* st) {
#if defined(__clang__)
#pragma clang loop vectorize(disable) interleave(disable)
#endif
    for (int i = 0; i < 227; ++i) {
        uint32_t y = (st[i] & 0x80000000u) | (st[i + 1] & 0x7FFFFFFEu);
        st[i] = (y >> 1) ^ ((st[i + 1] & 1u) ? 0x9908B0DFu : 0u) ^ st[i + 397];
    }
#if defined(__clang__)
#pragma clang loop vectorize(disable) interleave(disable)
#endif
    for (int i = 227; i < 623; ++i) {
        uint32_t y = (st[i] & 0x80000000u) | (st[i + 1] & 0x7FFFFFFEu);
        st[i] = (y >> 1) ^ ((st[i + 1] & 1u) ? 0x9908B0DFu : 0u) ^ st[i - 227];
    }
    uint32_t y = (st[623] & 0x80000000u) | (st[0] & 0x7FFFFFFEu);
    st[623] = (y >> 1) ^ ((st[0] & 1u) ? 0x9908B0DFu : 0u) ^ st[396];
    st[624] = 625u; // 0x271
}

static __attribute__((noinline)) void zrs_mt19937_twist_sse2(uint32_t* st) {
    const __m128i v_hi   = _mm_set1_epi32(static_cast<int32_t>(0x80000000u));
    const __m128i v_lo   = _mm_set1_epi32(static_cast<int32_t>(0x7FFFFFFEu));
    const __m128i v_one  = _mm_set1_epi32(1);
    const __m128i v_zero = _mm_setzero_si128();
    const __m128i v_mat  = _mm_set1_epi32(static_cast<int32_t>(0x9908B0DFu));

    // Loop 1: i = 0..223 (28 * 8, 2x unrolled 4-wide SSE2)
    for (int i = 0; i < 224; i += 8) {
        __m128i a0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i));
        __m128i b0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 1));
        __m128i c0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 397));
        __m128i a1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 4));
        __m128i b1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 5));
        __m128i c1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 401));
        __m128i y0 = _mm_or_si128(_mm_and_si128(a0, v_hi), _mm_and_si128(b0, v_lo));
        __m128i y1 = _mm_or_si128(_mm_and_si128(a1, v_hi), _mm_and_si128(b1, v_lo));
        __m128i m0 = _mm_and_si128(_mm_sub_epi32(v_zero, _mm_and_si128(b0, v_one)), v_mat);
        __m128i m1 = _mm_and_si128(_mm_sub_epi32(v_zero, _mm_and_si128(b1, v_one)), v_mat);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(st + i),     _mm_xor_si128(_mm_xor_si128(_mm_srli_epi32(y0, 1), m0), c0));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(st + i + 4), _mm_xor_si128(_mm_xor_si128(_mm_srli_epi32(y1, 1), m1), c1));
    }
    for (int i = 224; i < 227; ++i) {
        uint32_t y = (st[i] & 0x80000000u) | (st[i + 1] & 0x7FFFFFFEu);
        st[i] = (y >> 1) ^ (-(st[i + 1] & 1u) & 0x9908B0DFu) ^ st[i + 397];
    }
    // Loop 2: i = 227..618 (49 * 8 = 392) + final 4 (619..622)
    for (int i = 227; i < 619; i += 8) {
        __m128i a0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i));
        __m128i b0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 1));
        __m128i c0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i - 227));
        __m128i a1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 4));
        __m128i b1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 5));
        __m128i c1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i - 223));
        __m128i y0 = _mm_or_si128(_mm_and_si128(a0, v_hi), _mm_and_si128(b0, v_lo));
        __m128i y1 = _mm_or_si128(_mm_and_si128(a1, v_hi), _mm_and_si128(b1, v_lo));
        __m128i m0 = _mm_and_si128(_mm_sub_epi32(v_zero, _mm_and_si128(b0, v_one)), v_mat);
        __m128i m1 = _mm_and_si128(_mm_sub_epi32(v_zero, _mm_and_si128(b1, v_one)), v_mat);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(st + i),     _mm_xor_si128(_mm_xor_si128(_mm_srli_epi32(y0, 1), m0), c0));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(st + i + 4), _mm_xor_si128(_mm_xor_si128(_mm_srli_epi32(y1, 1), m1), c1));
    }
    {
        int i = 619;
        __m128i a  = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i));
        __m128i b  = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i + 1));
        __m128i c  = _mm_loadu_si128(reinterpret_cast<const __m128i*>(st + i - 227));
        __m128i y  = _mm_or_si128(_mm_and_si128(a, v_hi), _mm_and_si128(b, v_lo));
        __m128i m  = _mm_and_si128(_mm_sub_epi32(v_zero, _mm_and_si128(b, v_one)), v_mat);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(st + i), _mm_xor_si128(_mm_xor_si128(_mm_srli_epi32(y, 1), m), c));
    }
    // Final element 623
    uint32_t y = (st[623] & 0x80000000u) | (st[0] & 0x7FFFFFFEu);
    st[623] = (y >> 1) ^ (-(st[0] & 1u) & 0x9908B0DFu) ^ st[396];
    st[624] = 625u;
}

static inline void zrs_mt19937_seed_vanilla_ref(uint32_t* st, uint32_t seed) {
    st[0] = seed;
    for (uint32_t i = 1u; i < 624u; ++i) {
        uint32_t prev = st[i - 1u];
        st[i] = 1812433253u * (prev ^ (prev >> 30)) + i;
    }
    st[624] = 0u;
    zrs_mt19937_twist_vanilla_ref(st);
}

static inline void zrs_mt19937_seed_fast(uint32_t* st, uint32_t seed) {
    uint32_t x = seed;
    st[0] = x;
    uint32_t i = 1u;
    for (; i + 3u < 624u; i += 4u) {
        x = 1812433253u * (x ^ (x >> 30)) + i;        st[i]      = x;
        x = 1812433253u * (x ^ (x >> 30)) + (i + 1u); st[i + 1u] = x;
        x = 1812433253u * (x ^ (x >> 30)) + (i + 2u); st[i + 2u] = x;
        x = 1812433253u * (x ^ (x >> 30)) + (i + 3u); st[i + 3u] = x;
    }
    for (; i < 624u; ++i) {
        x = 1812433253u * (x ^ (x >> 30)) + i;
        st[i] = x;
    }
    st[624] = 0u;
    zrs_mt19937_twist_sse2(st);
}

static void __fastcall hook_zrs_mt19937_twist(uint32_t* st, void* /*edx*/) {
    ++g_zrs_stats.mt_twist_calls;
    zrs_mt19937_twist_sse2(st);
}

static void __fastcall hook_zrs_mt19937_seed(uint32_t* st, void* /*edx*/, uint32_t seed) {
    ++g_zrs_stats.mt_seed_calls;
    zrs_mt19937_seed_fast(st, seed);
}

// =============================================================================
// 4. AI Tail Optimizations (0x0041802D, 0x00796517, 0x00416F15)
// =============================================================================
// Exact replacement for the duplicated x87 block at 0x0041802D..0x004180E2 AND 0x00796517..0x007965DD:
//   d70 = (double)val * 0.7 (0x3FE6666666666666 == [0x00E330B0])
//   sub = ((int32_t)rep16 * (int32_t)rep16) / 1000 (exact 0x10624DD3, sar 6)
//   v2  = val - sub
//   res = (int32_t)trunc(min((double)v2, d70))
static inline int32_t zrs_div1000_exact(int32_t v) {
    int32_t hi = static_cast<int32_t>((static_cast<int64_t>(v) * 0x10624DD3LL) >> 32);
    int32_t q  = hi >> 6;
    return q + static_cast<int32_t>(static_cast<uint32_t>(q) >> 31);
}

static inline int32_t zrs_ai_club_val_floor_sse2(int32_t val, int16_t rep16) {
    const double  d70 = static_cast<double>(val) * 0.7;
    const int32_t r   = static_cast<int32_t>(rep16);
    const int32_t v2  = val - zrs_div1000_exact(r * r);
    if (static_cast<double>(v2) <= d70) return v2;
    return _mm_cvttsd_si32(_mm_set_sd(d70));
}

// Vanilla reference simulating exact x87 FILD + FMUL [0x00E330B0] + FCOMP + FISTP (chop)
static inline int32_t zrs_ai_club_val_floor_vanilla_ref(int32_t val, int16_t rep16) {
    volatile double d70 = static_cast<double>(val) * 0.7;
    const int32_t r   = static_cast<int32_t>(rep16);
    const int32_t sub = zrs_div1000_exact(r * r);
    const int32_t v2  = val - sub;
    volatile double chosen = (static_cast<double>(v2) <= d70) ? static_cast<double>(v2) : d70;
    return static_cast<int32_t>(static_cast<int64_t>(chosen));
}

// Exact replacement for 0x00416F15..0x00416F54:
//   result = (int32_t)(int64_t)trunc(((double)num / (double)denom) * (double)mult)
// Uses fast SSE2 _mm_cvttsd_si32 in-range and exact 64-bit low-32 fallback matching fistp qword!
static inline int32_t zrs_ai_416f15_scale_sse2(int32_t num, int32_t denom, int32_t mult) {
    const double q = (static_cast<double>(num) / static_cast<double>(denom)) * static_cast<double>(mult);
    if (__builtin_expect(q >= -2147483648.0 && q < 2147483648.0, 1)) {
        return _mm_cvttsd_si32(_mm_set_sd(q));
    }
    return static_cast<int32_t>(static_cast<int64_t>(q));
}

using ZrsClubGetRepFn   = int16_t (__thiscall*)(void* club);
using ZrsTeamGetCompFn  = void*   (__thiscall*)(void* team, int32_t flag);
using ZrsCompVt270Fn    = void*   (__thiscall*)(void* obj);

// Live helper called by trampoline at 0x0041802D (AI Loop #1 x87 block):
// Returns computed edi (also writes [frame+0x5C] = edi).
static int32_t __cdecl zrs_live_ai_41802d(uint8_t* frame) {
    ++g_zrs_stats.ai_41802d_calls;
    const int32_t val  = *reinterpret_cast<const int32_t*>(frame + 0x28);
    void*         club = *reinterpret_cast<void* const*>(frame + 0x1C);
    const int16_t rep  = reinterpret_cast<ZrsClubGetRepFn>(0x00A2A570u)(club);
    const int32_t res  = zrs_ai_club_val_floor_sse2(val, rep);
    *reinterpret_cast<int32_t*>(frame + 0x5C) = res;
    return res;
}

// Live helper called by trampoline at 0x00796517 (AI Club Scan x87 + 2x 0x00A1E1D0 + 0xFF skip):
// Returns 0 -> skip straight to 0x00797928; 1 -> continue at 0x00796632 with [frame+0xB0], [frame+0x54], [frame+0x3C] set!
static int32_t __cdecl zrs_live_ai_796517(uint8_t* frame, void* club_ebx, void* team_edi) {
    ++g_zrs_stats.ai_796517_calls;
    // Early-reject 0xFF BEFORE calling CLUB::get_rep or 0x00A1E1D0!
    const int32_t  idx  = *reinterpret_cast<const int32_t*>(frame + 0x88);
    const uint8_t* mgr  = *reinterpret_cast<const uint8_t* const*>(frame + 0x24);
    const uint8_t* tbl  = *reinterpret_cast<const uint8_t* const*>(mgr + 0x58);
    const int32_t  off  = idx * 20;
    if (tbl[off] == 0xFFu) {
        *reinterpret_cast<int32_t*>(frame + 0x3C) = off;
        ++g_zrs_stats.ai_796517_ff_skips;
        return 0;
    }

    const int32_t val = *reinterpret_cast<const int32_t*>(frame + 0x60);
    const int16_t rep = reinterpret_cast<ZrsClubGetRepFn>(0x00A2A570u)(club_ebx);
    *reinterpret_cast<int32_t*>(frame + 0xB0) = zrs_ai_club_val_floor_sse2(val, rep);

    // Call 0x00A1E1D0 ONCE (vanilla called it twice!)
    void* obj = reinterpret_cast<ZrsTeamGetCompFn>(0x00A1E1D0u)(team_edi, 1);
    void* res54 = nullptr;
    if (obj) {
        const uint8_t* ob = reinterpret_cast<const uint8_t*>(obj);
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(ob + 4);
        uint8_t* sub      = const_cast<uint8_t*>(ob) + 4 + vb[1];
        void** vt         = *reinterpret_cast<void** const*>(sub);
        res54             = reinterpret_cast<ZrsCompVt270Fn>(vt[0x270 / 4])(sub);
    }
    *reinterpret_cast<void**>(frame + 0x54)   = res54;
    *reinterpret_cast<int32_t*>(frame + 0x3C) = off;
    return 1;
}

// Live helper called by trampoline at 0x00416F15 (AI Pre-Loop x87 divide/mul/fistp):
static void __cdecl zrs_live_ai_416f15(uint8_t* frame, int32_t num_eax, int32_t off_esi) {
    ++g_zrs_stats.ai_416f15_calls;
    const int32_t denom = *reinterpret_cast<const int32_t*>(frame + 0x34);
    const int32_t mult  = *reinterpret_cast<const int32_t*>(frame + 0x30);
    const uint8_t* obj  = *reinterpret_cast<const uint8_t* const*>(frame + 0x18);
    uint8_t* base       = *reinterpret_cast<uint8_t* const*>(obj + 0x20);
    const int32_t val   = zrs_ai_416f15_scale_sse2(num_eax, denom, mult);
    *reinterpret_cast<int32_t*>(base + off_esi + 0x0C) = val;
}

// Trampoline emitters (reusing g_tramp_page from perf_speedup_mod.h)
static bool zrs_install_ai_41802d_bridge() {
    static const uint8_t exp[10] = { 0xDB, 0x44, 0x24, 0x28, 0x8B, 0x6C, 0x24, 0x1C, 0x8B, 0xCD };
    if (!verify_bytes(0x0041802Du, exp, sizeof(exp))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 64u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push eax; call zrs_live_ai_41802d; add esp, 4
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x50;
    stub[pos++] = 0xE8;
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&zrs_live_ai_41802d) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel, 4); pos += 4u;
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x04;
    // mov edi, eax; mov ebp, [esp+0x48]; cmp edi, ebp; jle 0x00418157; jmp 0x004180E4
    stub[pos++] = 0x89; stub[pos++] = 0xC7;
    stub[pos++] = 0x8B; stub[pos++] = 0x6C; stub[pos++] = 0x24; stub[pos++] = 0x48;
    stub[pos++] = 0x3B; stub[pos++] = 0xFD;
    stub[pos++] = 0x0F; stub[pos++] = 0x8E;
    int32_t r_le = static_cast<int32_t>(0x00418157u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &r_le, 4); pos += 4u;
    stub[pos++] = 0xE9;
    int32_t r_gt = static_cast<int32_t>(0x004180E4u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &r_gt, 4); pos += 4u;
    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp[10];
    jmp[0] = 0xE9;
    int32_t r_en = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x0041802Du + 5u));
    memcpy(jmp + 1, &r_en, 4);
    for (size_t i = 5u; i < sizeof(jmp); ++i) jmp[i] = 0x90;
    return patch_code_bytes(0x0041802Du, jmp, sizeof(jmp));
}

static bool zrs_install_ai_796517_bridge() {
    static const uint8_t exp[10] = { 0xDB, 0x44, 0x24, 0x60, 0x8B, 0xCB, 0xDC, 0x0D, 0xB0, 0x30 };
    if (!verify_bytes(0x00796517u, exp, sizeof(exp))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 64u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push edi; push ebx; push eax; call zrs_live_ai_796517; add esp, 0xC
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x57;
    stub[pos++] = 0x53;
    stub[pos++] = 0x50;
    stub[pos++] = 0xE8;
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&zrs_live_ai_796517) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel, 4); pos += 4u;
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x0C;
    // test eax, eax; jz 0x00797928; jmp 0x00796632
    stub[pos++] = 0x85; stub[pos++] = 0xC0;
    stub[pos++] = 0x0F; stub[pos++] = 0x84;
    int32_t r_sk = static_cast<int32_t>(0x00797928u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &r_sk, 4); pos += 4u;
    stub[pos++] = 0xE9;
    int32_t r_ok = static_cast<int32_t>(0x00796632u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &r_ok, 4); pos += 4u;
    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp[10];
    jmp[0] = 0xE9;
    int32_t r_en = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x00796517u + 5u));
    memcpy(jmp + 1, &r_en, 4);
    for (size_t i = 5u; i < sizeof(jmp); ++i) jmp[i] = 0x90;
    return patch_code_bytes(0x00796517u, jmp, sizeof(jmp));
}

static bool zrs_install_ai_416f15_bridge() {
    static const uint8_t exp[10] = { 0x89, 0x44, 0x24, 0x38, 0xDB, 0x44, 0x24, 0x38, 0x8B, 0x54 };
    if (!verify_bytes(0x00416F15u, exp, sizeof(exp))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 64u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov ecx, esp; push esi; push eax; push ecx; call zrs_live_ai_416f15; add esp, 0xC; jmp 0x00416F54
    stub[pos++] = 0x89; stub[pos++] = 0xE1;
    stub[pos++] = 0x56;
    stub[pos++] = 0x50;
    stub[pos++] = 0x51;
    stub[pos++] = 0xE8;
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&zrs_live_ai_416f15) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel, 4); pos += 4u;
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x0C;
    stub[pos++] = 0xE9;
    int32_t r_ok = static_cast<int32_t>(0x00416F54u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &r_ok, 4); pos += 4u;
    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp[10];
    jmp[0] = 0xE9;
    int32_t r_en = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x00416F15u + 5u));
    memcpy(jmp + 1, &r_en, 4);
    for (size_t i = 5u; i < sizeof(jmp); ++i) jmp[i] = 0x90;
    return patch_code_bytes(0x00416F15u, jmp, sizeof(jmp));
}

// =============================================================================
// 5. Master Hook Installer (Module 48)
// =============================================================================
static void install_zero_risk_speedup_hooks() {
    zrs_load_ini_config();

    int geom_ok = 0;
    if (g_zrs_cfg.fast_match_geom_sse2) {
        static const uint8_t b_923[10] = { 0x83, 0xEC, 0x18, 0x53, 0x8B, 0x5C, 0x24, 0x28, 0x55, 0x56 };
        static const uint8_t b_965[10] = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C, 0x56, 0x8B, 0xF1, 0x80 };
        static const uint8_t b_dx[10]  = { 0x8B, 0x54, 0x24, 0x08, 0x83, 0xFA, 0x64, 0x7C, 0x2D, 0x0F };
        static const uint8_t b_dy[10]  = { 0x8B, 0x54, 0x24, 0x08, 0x83, 0xFA, 0x64, 0x7C, 0x2D, 0x0F };
        if (install_hook(0x00923AD0u, b_923, sizeof(b_923), reinterpret_cast<void*>(&hook_zrs_match_geom_923AD0), false)) ++geom_ok;
        if (install_hook(0x00965B20u, b_965, sizeof(b_965), reinterpret_cast<void*>(&hook_zrs_match_geom_965B20), false)) ++geom_ok;
        if (install_hook(0x008E9390u, b_dx,  sizeof(b_dx),  reinterpret_cast<void*>(&hook_zrs_trig_dx),           false)) ++geom_ok;
        if (install_hook(0x008E93E0u, b_dy,  sizeof(b_dy),  reinterpret_cast<void*>(&hook_zrs_trig_dy),           false)) ++geom_ok;
    }

    int strcmp_ok = 0;
    if (g_zrs_cfg.fast_strcmp_ascii) {
        // Resolve real KERNEL32!CompareStringW before patching MSLU slot 0x0131F0A0
        HMODULE k32 = GetModuleHandleA("kernel32.dll");
        ZrsCompareStringWFn k32_csw = k32 ? reinterpret_cast<ZrsCompareStringWFn>(GetProcAddress(k32, "CompareStringW")) : nullptr;
        void* prev_slot = nullptr;
        if (k32_csw) {
            zrs_init_csw_verification(k32_csw);
            if (g_zrs_csw_verified_mask != 0u) {
                int patched = hdb_patch_mslu_slot(reinterpret_cast<uintptr_t*>(0x0131F0A0u), 0x00D91625u,
                                                  reinterpret_cast<void*>(&hook_zrs_compare_string_w), &prev_slot);
                if (patched) {
                    g_orig_zrs_compare_string_w = prev_slot ? reinterpret_cast<ZrsCompareStringWFn>(prev_slot) : k32_csw;
                    ++strcmp_ok;
                }
            }
        }
        // Defer ASCII 0x00..0x7F verification against 0x00CDC7D0 to first live call (NEVER call exe CRT in DllMain!)
        g_zrs_towlower_state    = 0;
        g_zrs_ascii_towlower_ok = false;
        static const uint8_t b_icmp[10] = { 0x53, 0x55, 0x33, 0xDB, 0x39, 0x5C, 0x24, 0x14, 0x56, 0x57 };
        if (install_hook(0x00C4E770u, b_icmp, sizeof(b_icmp), reinterpret_cast<void*>(&hook_zrs_fmstr_icmp_C4E770), false)) {
            ++strcmp_ok;
        }
    }

    int mt_ok = 0;
    if (g_zrs_cfg.fast_mt19937_sse2) {
        static const uint8_t b_tw[10] = { 0x56, 0x57, 0x8B, 0xC1, 0xBE, 0xE3, 0x00, 0x00, 0x00, 0x8D };
        static const uint8_t b_sd[10] = { 0x8B, 0x44, 0x24, 0x04, 0x56, 0x89, 0x01, 0xB8, 0x01, 0x00 };
        if (install_hook(0x00C4E0A0u, b_tw, sizeof(b_tw), reinterpret_cast<void*>(&hook_zrs_mt19937_twist), false)) ++mt_ok;
        if (install_hook(0x00C4E2F0u, b_sd, sizeof(b_sd), reinterpret_cast<void*>(&hook_zrs_mt19937_seed),  false)) ++mt_ok;
    }

    int ai_ok = 0;
    if (g_zrs_cfg.fast_ai_tail_opt) {
        if (zrs_install_ai_41802d_bridge()) ++ai_ok;
        if (zrs_install_ai_796517_bridge()) ++ai_ok;
        if (zrs_install_ai_416f15_bridge()) ++ai_ok;
    }

    log_newgame_diag("ZeroRiskSpeedup (Module 48 v0.9.10): geom_sse2=%d/4 strcmp_ascii=%d/2(lcid_mask=0x%X,tl=lazy) "
                     "mt19937_sse2=%d/2 skin_cache=%d ai_tails=%d/3(+loop2_bypass)",
                     geom_ok, strcmp_ok, g_zrs_csw_verified_mask,
                     mt_ok, g_zrs_cfg.fast_skin_asset_cache ? 1 : 0, ai_ok);
}
