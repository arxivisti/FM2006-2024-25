// =============================================================================
// Module 54: Dynamic Era Graphics Engine (exp/multi-era / CC0 1.0)
// =============================================================================
// Universal two-tier, pack-driven, year-aware graphics resolver across ALL 4
// FM 2006 graphics categories:
//   1. logos/   (club, comp, nation_fed: logo, logo/huge, icon, fed_icon)
//   2. flags/   (nation_flag: flag [large 300x189], icon [small 18x11])
//   3. players/ (person/player/face: portrait — flat <uid>.png, part_XXX/, or config.xml)
//   4. kits/    (kit/team_kit: home, away, third — <uid>_home.png, subdirs, or config.xml)
//
// Zero GDI leaks (dGDI = +0), zero Reload Skin needed on July 1 season rollovers,
// 100% compatible with HD 2D++, Pixel 2.5D, and external Graphics Megapacks.
//
// Architecture:
//   * Intercepts SIOS::has_picture (0x00CAE6E0) & SIOS::load_picture (0x00CAE860)
//     BEFORE native FM 2006 SIOS::resolve_map (0x00CAE590, which flips a 50/50
//     coin on duplicate config.xml mappings).
//   * Directory data\graphics\era_overrides\ is hidden from FM 2006's startup
//     FindFirstFileW scanner so drop-in retro packs with standard config.xml
//     NEVER pollute native 'maps' arrays.
//   * Tier 1 (Highest priority): data\graphics\era_overrides\era_graphics.ini
//     (and/or era_graphics.csv). Exact per-UID year transitions (multi-stage
//     supported, e.g. 1999->2005->2016->2024; supports MODERN sentinel to stop
//     fallback and use modern base/Megapack after a rebrand/age year).
//   * Tier 2 (Pack-driven fallback): data\graphics\era_overrides\era_YYYY\
//     (e.g. era_1999, era_2005, era_2008, era_2013, or any user-added era_YYYY).
//     Auto-indexes BOTH standard FM config.xml files AND direct filename layouts
//     (logos/, flags/, players/|faces/, kits/) into per-era O(1) hash tables.
//     Selects nearest suitable era by live effective season year, with clean
//     automatic fallback to base / external Megapack when no retro file exists.
//   * Kill-switch: [MultiEra] dynamic_era_graphics=0 or env
//     FM2006_NO_DYNAMIC_ERA_GRAPHICS=1 -> 100% pass-through.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>

enum DegCategory : uint8_t {
    DEG_CAT_NONE        = 0u,
    DEG_CAT_CLUB        = 1u,
    DEG_CAT_COMP        = 2u,
    DEG_CAT_NATION_FLAG = 3u,
    DEG_CAT_NATION_FED  = 4u,
    DEG_CAT_PERSON      = 5u, // players/ (facepacks)
    DEG_CAT_KIT         = 6u  // kits/ (home/away/third team kits)
};

enum DegSlot : uint8_t {
    DEG_SLOT_ANY       = 0u,
    DEG_SLOT_LOGO      = 1u, // club/comp logo & logo/huge, nation federation logo
    DEG_SLOT_ICON      = 2u, // club/comp small icon, nation small flag (18x11)
    DEG_SLOT_FLAG      = 3u, // nation large flag (300x189)
    DEG_SLOT_FED_ICON  = 4u, // nation small federation icon
    DEG_SLOT_PORTRAIT  = 5u, // person portrait
    DEG_SLOT_KIT_HOME  = 6u, // team kit home
    DEG_SLOT_KIT_AWAY  = 7u, // team kit away
    DEG_SLOT_KIT_THIRD = 8u  // team kit third
};

enum DegResolveStatus : uint8_t {
    DEG_RES_MISS         = 0u,
    DEG_RES_OVERRIDE     = 1u,
    DEG_RES_FORCE_MODERN = 2u
};

static constexpr int      DEG_MAX_ERA_PACKS    = 16;
static constexpr uint16_t DEG_MODERN_CUTOFF_YR = 2016u;

struct DegRule {
    uint8_t  cat;
    uint8_t  slot;       // DEG_SLOT_ANY ('*') or specific DegSlot
    uint8_t  is_modern;  // 1 = explicit MODERN sentinel (stop fallback!)
    uint8_t  pad;
    int32_t  uid;
    uint16_t from_year;
    uint16_t to_year;
    uint32_t path_off;      // primary path (logo / flag / portrait / home kit / explicit slot)
    uint32_t alt_icon_off;  // secondary path (small icon for logos/flags, away kit for kit '*')
    uint32_t alt_third_off; // tertiary path (third kit for kit '*')
};

// Bucket header for O(1) Tier 1 lookup by (cat, uid)
struct DegRuleHeadSlot {
    uint64_t key;        // 0 = empty; packed ((cat << 32) | uid)
    uint32_t first_idx;  // index in rules[]
    uint32_t count;      // number of contiguous rules for this (cat, uid)
};

struct DegEraPackSlot {
    uint64_t key;        // 0 = empty; packed ((cat << 56) | (slot << 48) | uid)
    uint32_t path_off;   // offset into arena (UTF-8 rel path under era_overrides, no .png)
    uint32_t pad;
};

struct DegEraPack {
    uint16_t        era_year;
    char            folder_name[32];
    DegEraPackSlot* table;
    uint32_t        cap;
    uint32_t        count;
};

struct DegEraCutoff {
    uint16_t era_year;
    uint16_t until_year;
};

struct DegIndex {
    // Contiguous string arena (VirtualAlloc'd, grows geometrically)
    char*            arena;
    uint32_t         arena_used;
    uint32_t         arena_cap;

    // Tier 1 rules (grouped/sorted by (cat, uid) for O(1) lookup)
    DegRule*         rules;
    uint32_t         rule_count;
    uint32_t         rule_cap;
    DegRuleHeadSlot* rule_heads;
    uint32_t         rule_head_cap;

    // Optional user-configured [EraCutoffs] (era_YYYY_until=UUUU) from era_graphics.ini
    DegEraCutoff     cutoffs[DEG_MAX_ERA_PACKS];
    int              cutoff_count;

    // Tier 2 era packs (sorted ascending by era_year)
    DegEraPack       packs[DEG_MAX_ERA_PACKS];
    int              pack_count;

    bool             loaded;
    uint32_t         total_tier2_entries;
};

// =============================================================================
// 1. Pure Unit-Testable Helpers (Zero Globals / Zero Win32 Dependencies)
// =============================================================================

static inline bool deg_is_leap_year_pure(uint16_t y) {
    return ((y % 4u == 0u) && (y % 100u != 0u)) || (y % 400u == 0u);
}

// Football season effective year: rolls over cleanly on July 1 (doy 181 non-leap, 182 leap).
// Ensures 2015/16 (Jul 2015 - Jun 2016) stays 2015 until July 1, 2016 (2016/17).
// On Main Menu / Pre-Game (cal_year outside 1990..2150), falls back to era_start_yr.
static inline uint16_t deg_effective_game_year_pure(uint16_t cal_year, uint16_t doy, uint16_t era_start_yr) {
    if (cal_year < 1990u || cal_year > 2150u) {
        return (era_start_yr >= 1900u && era_start_yr <= 2150u) ? era_start_yr : 2024u;
    }
    const uint16_t july1_doy = deg_is_leap_year_pure(cal_year) ? 182u : 181u;
    if (doy >= july1_doy) return cal_year;
    return static_cast<uint16_t>(cal_year - 1u);
}

// Per-row historical season year override (used strictly during history table rendering,
// e.g. Player Career History / Competition Past Winners / Achievements, with guaranteed
// RAII reset to 0 on exit so normal screens always use the live game season year).
static thread_local int g_era_gfx_row_year_override = 0;

struct DegRowYearScope {
    int prev;
    explicit DegRowYearScope(int yr) : prev(g_era_gfx_row_year_override) {
        g_era_gfx_row_year_override = yr;
    }
    ~DegRowYearScope() {
        g_era_gfx_row_year_override = prev;
    }
    DegRowYearScope(const DegRowYearScope&) = delete;
    DegRowYearScope& operator=(const DegRowYearScope&) = delete;
};

static inline uint16_t deg_effective_year_with_override_pure(uint16_t cal_year, uint16_t doy,
                                                             uint16_t era_start_yr,
                                                             int row_year_override) {
    if (row_year_override >= 1900 && row_year_override <= 2150) {
        return static_cast<uint16_t>(row_year_override);
    }
    return deg_effective_game_year_pure(cal_year, doy, era_start_yr);
}

static inline uint64_t deg_pack_cat_uid(uint8_t cat, int32_t uid) {
    uint64_t k = (static_cast<uint64_t>(cat) << 32) | static_cast<uint32_t>(uid);
    return k ? k : 1ull;
}

static inline uint64_t deg_pack_entry_key(uint8_t cat, uint8_t slot, int32_t uid) {
    uint64_t k = (static_cast<uint64_t>(cat) << 56) |
                 (static_cast<uint64_t>(slot) << 48) |
                 static_cast<uint32_t>(uid);
    return k ? k : 1ull;
}

static inline uint32_t deg_hash_u64(uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdull;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ull;
    x ^= x >> 33;
    return static_cast<uint32_t>(x);
}

static inline bool deg_parse_gfx_path_ascii_pure(const char* p, DegCategory* out_cat,
                                                 int32_t* out_uid, DegSlot* out_slot) {
    if (!p || !p[0]) return false;
    if (strncmp(p, "graphics/", 9u) == 0) p += 9u;
    if (strncmp(p, "pictures/", 9u) != 0) return false;
    p += 9u;

    int kind = 0; // 1=club, 2=comp, 3=nation, 4=person, 5=team
    if (strncmp(p, "club/", 5u) == 0)        { kind = 1; p += 5u; }
    else if (strncmp(p, "comp/", 5u) == 0)   { kind = 2; p += 5u; }
    else if (strncmp(p, "nation/", 7u) == 0) { kind = 3; p += 7u; }
    else if (strncmp(p, "person/", 7u) == 0) { kind = 4; p += 7u; }
    else if (strncmp(p, "team/", 5u) == 0)   { kind = 5; p += 5u; }
    else return false;

    if (*p < '0' || *p > '9') return false;
    uint64_t uid64 = 0u;
    while (*p >= '0' && *p <= '9') {
        uid64 = uid64 * 10u + static_cast<uint64_t>(*p - '0');
        if (uid64 > 2147483647ull) return false;
        ++p;
    }
    if (uid64 == 0u || *p != '/') return false;
    ++p;

    DegCategory cat  = DEG_CAT_NONE;
    DegSlot     slot = DEG_SLOT_ANY;

    // 2D Kit suffix matcher: matches kits/home, kits/away, kits/third (+ optional
    // /normal, /default, or numeric /<year> suffix) across team/, club/, AND nation/
    // prefixes (verified in FM 2006 kit resolver 0x00A3BC60 & 0x008D54B0).
    // Generic fallback templates (pictures/kits/default/<N>) never reach here.
    auto match_kit_suf = [](const char* s, const char* base, size_t blen) -> bool {
        if (strncmp(s, base, blen) != 0) return false;
        if (s[blen] == '\0') return true;
        if (s[blen] != '/') return false;
        const char* rest = s + blen + 1u;
        if (strcmp(rest, "normal") == 0 || strcmp(rest, "default") == 0) return true;
        if (*rest < '0' || *rest > '9') return false;
        while (*rest >= '0' && *rest <= '9') ++rest;
        return (*rest == '\0');
    };

    if (kind == 1 || kind == 2) {
        if (kind == 1 && match_kit_suf(p, "kits/home", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_HOME;
        } else if (kind == 1 && match_kit_suf(p, "kits/away", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_AWAY;
        } else if (kind == 1 && match_kit_suf(p, "kits/third", 10u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_THIRD;
        } else if (strcmp(p, "logo") == 0 || strcmp(p, "logo/huge") == 0 ||
                   strcmp(p, "logo/normal") == 0 || strcmp(p, "logo/large") == 0 ||
                   strcmp(p, "logo/left") == 0 || strcmp(p, "logo/right") == 0 ||
                   strcmp(p, "logo/background/left") == 0 || strcmp(p, "logo/background/right") == 0) {
            cat  = (kind == 1) ? DEG_CAT_CLUB : DEG_CAT_COMP;
            slot = DEG_SLOT_LOGO;
        } else if (strcmp(p, "icon") == 0 || strcmp(p, "logo/small") == 0 ||
                   strcmp(p, "logo/icon") == 0 || strcmp(p, "icon/small") == 0 ||
                   strcmp(p, "icon/normal") == 0 || strcmp(p, "small") == 0 ||
                   strcmp(p, "match icon") == 0) {
            cat  = (kind == 1) ? DEG_CAT_CLUB : DEG_CAT_COMP;
            slot = DEG_SLOT_ICON;
        } else {
            return false;
        }
    } else if (kind == 3) {
        if (match_kit_suf(p, "kits/home", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_HOME;
        } else if (match_kit_suf(p, "kits/away", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_AWAY;
        } else if (match_kit_suf(p, "kits/third", 10u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_THIRD;
        } else if (strcmp(p, "flag") == 0 || strcmp(p, "flag/large") == 0 ||
                   strcmp(p, "flag/normal") == 0 || strcmp(p, "flag/huge") == 0 ||
                   strcmp(p, "flag/left") == 0 || strcmp(p, "flag/right") == 0) {
            cat  = DEG_CAT_NATION_FLAG;
            slot = DEG_SLOT_FLAG;
        } else if (strcmp(p, "icon") == 0 || strcmp(p, "flag/small") == 0 ||
                   strcmp(p, "flag/icon") == 0 || strcmp(p, "small") == 0 ||
                   strcmp(p, "match icon") == 0) {
            cat  = DEG_CAT_NATION_FLAG;
            slot = DEG_SLOT_ICON;
        } else if (strcmp(p, "logo") == 0 || strcmp(p, "logo/huge") == 0 ||
                   strcmp(p, "logo/normal") == 0 || strcmp(p, "logo/large") == 0 ||
                   strcmp(p, "logo/left") == 0 || strcmp(p, "logo/right") == 0 ||
                   strcmp(p, "logo/background/left") == 0 || strcmp(p, "logo/background/right") == 0) {
            cat  = DEG_CAT_NATION_FED;
            slot = DEG_SLOT_LOGO;
        } else if (strcmp(p, "fed_icon") == 0 || strcmp(p, "logo/small") == 0) {
            cat  = DEG_CAT_NATION_FED;
            slot = DEG_SLOT_FED_ICON;
        } else {
            return false;
        }
    } else if (kind == 4) {
        if (strcmp(p, "portrait") == 0 || strcmp(p, "portrait/normal") == 0 ||
            strcmp(p, "portrait/small") == 0 || strcmp(p, "portrait/huge") == 0) {
            cat  = DEG_CAT_PERSON;
            slot = DEG_SLOT_PORTRAIT;
        } else {
            return false;
        }
    } else if (kind == 5) {
        if (match_kit_suf(p, "kits/home", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_HOME;
        } else if (match_kit_suf(p, "kits/away", 9u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_AWAY;
        } else if (match_kit_suf(p, "kits/third", 10u)) {
            cat  = DEG_CAT_KIT;
            slot = DEG_SLOT_KIT_THIRD;
        } else if (strcmp(p, "logo") == 0 || strcmp(p, "logo/huge") == 0 ||
                   strcmp(p, "logo/normal") == 0 || strcmp(p, "logo/left") == 0 ||
                   strcmp(p, "logo/right") == 0) {
            // National team headers (e.g. pictures/team/802/logo for SCG/Serbia -> FSJ/FSS)
            cat  = DEG_CAT_NATION_FED;
            slot = DEG_SLOT_LOGO;
        } else if (strcmp(p, "icon") == 0 || strcmp(p, "logo/small") == 0) {
            cat  = DEG_CAT_NATION_FED;
            slot = DEG_SLOT_FED_ICON;
        } else {
            return false;
        }
    }

    if (out_cat)  *out_cat  = cat;
    if (out_uid)  *out_uid  = static_cast<int32_t>(uid64);
    if (out_slot) *out_slot = slot;
    return true;
}

static inline bool deg_parse_gfx_path_pure(const wchar_t* in_path, size_t in_len,
                                           DegCategory* out_cat, int32_t* out_uid, DegSlot* out_slot) {
    if (!in_path || in_len < 12u || in_len > 220u) return false;
    char norm[240];
    size_t o = 0u;
    bool prev_sl = false;
    for (size_t i = 0u; i < in_len && o + 1u < sizeof(norm); ++i) {
        wchar_t wc = in_path[i];
        if (wc == 0u || wc >= 0x80u) return false;
        char c = static_cast<char>(wc);
        if (c == '\\') c = '/';
        else if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        if (c == '/') {
            if (o == 0u || prev_sl) continue;
            prev_sl = true;
        } else {
            prev_sl = false;
        }
        norm[o++] = c;
    }
    while (o > 0u && norm[o - 1u] == '/') --o;
    norm[o] = '\0';
    return deg_parse_gfx_path_ascii_pure(norm, out_cat, out_uid, out_slot);
}

// Compute ordered list of Tier 2 era pack indices to probe for effective_year,
// honoring optional user-configured [EraCutoffs] (era_YYYY_until=UUUU).
//   - When cutoff_count == 0: default nearest-year algorithm with DEG_MODERN_CUTOFF_YR (2016).
//   - When cutoff_count > 0:
//       * Each pack i gets its configured until_i (or nearest next cutoff - 1 / max_until).
//       * If eff_year > max_until -> returns 0 (Modern Megapack wins; Tier 1 rules still run first!).
//       * Packs with eff_year > until_i are excluded (user explicitly ended that era at until_i).
//       * Active-window packs (py <= eff_year <= until_i) ALWAYS rank ahead of near-future
//         fallback packs (py > eff_year && py - eff_year <= 6 && eff_year <= until_i), sorted by
//         (tier ASC, |eff_year - py| ASC, until_i ASC, py DESC).
static inline int deg_era_search_order_with_cutoffs_pure(
    const uint16_t* pack_years, int pack_count,
    const DegEraCutoff* cutoffs, int cutoff_count,
    uint16_t eff_year, int* out_indices, int max_out) {
    if (!pack_years || pack_count <= 0 || !out_indices || max_out <= 0) return 0;

    // Earliest populated Tier 2 pack year (allows pre-1999 historical rows down to 1900
    // such as 1980s/1990s player career entries to match the earliest retro pack cleanly).
    uint16_t min_py = 0u;
    for (int i = 0; i < pack_count; ++i) {
        if (pack_years[i] > 0u && (min_py == 0u || pack_years[i] < min_py)) {
            min_py = pack_years[i];
        }
    }

    if (cutoffs && cutoff_count > 0) {
        uint16_t max_until = 0u;
        for (int k = 0; k < cutoff_count; ++k) {
            if (cutoffs[k].until_year > max_until) max_until = cutoffs[k].until_year;
        }
        if (max_until == 0u || eff_year > max_until) return 0;

        int      cand[DEG_MAX_ERA_PACKS];
        int      cand_tier[DEG_MAX_ERA_PACKS];
        int      cand_dist[DEG_MAX_ERA_PACKS];
        uint16_t cand_until[DEG_MAX_ERA_PACKS];
        int      nc = 0;

        for (int i = 0; i < pack_count && nc < DEG_MAX_ERA_PACKS; ++i) {
            uint16_t py = pack_years[i];
            if (py == 0u) continue;
            uint16_t until_i = 0u;
            for (int k = 0; k < cutoff_count; ++k) {
                if (cutoffs[k].era_year == py) { until_i = cutoffs[k].until_year; break; }
            }
            if (until_i == 0u) {
                uint16_t next_era = 0u;
                for (int k = 0; k < cutoff_count; ++k) {
                    if (cutoffs[k].era_year > py && (next_era == 0u || cutoffs[k].era_year < next_era)) {
                        next_era = cutoffs[k].era_year;
                    }
                }
                until_i = (next_era > 0u) ? static_cast<uint16_t>(next_era - 1u) : max_until;
                if (until_i < py) until_i = py;
            }
            if (eff_year > until_i) continue;
            if (py <= eff_year) {
                cand[nc]       = i;
                cand_tier[nc]  = 0;
                cand_dist[nc]  = static_cast<int>(eff_year - py);
                cand_until[nc] = until_i;
                ++nc;
            } else {
                int d = static_cast<int>(py - eff_year);
                bool pre_earliest = (eff_year >= 1900u && min_py > 0u && eff_year < min_py &&
                                     (py == min_py || static_cast<int>(py - min_py) <= 6));
                if (d <= 6 || pre_earliest) {
                    cand[nc]       = i;
                    cand_tier[nc]  = 1;
                    cand_dist[nc]  = d;
                    cand_until[nc] = until_i;
                    ++nc;
                }
            }
        }

        for (int i = 1; i < nc; ++i) {
            int ci = cand[i], ti = cand_tier[i], di = cand_dist[i];
            uint16_t ui = cand_until[i];
            int j = i - 1;
            while (j >= 0) {
                bool sw = false;
                if (cand_tier[j] > ti) sw = true;
                else if (cand_tier[j] == ti && cand_dist[j] > di) sw = true;
                else if (cand_tier[j] == ti && cand_dist[j] == di && cand_until[j] > ui) sw = true;
                else if (cand_tier[j] == ti && cand_dist[j] == di && cand_until[j] == ui &&
                         pack_years[cand[j]] < pack_years[ci]) sw = true;
                if (!sw) break;
                cand[j + 1]       = cand[j];
                cand_tier[j + 1]  = cand_tier[j];
                cand_dist[j + 1]  = cand_dist[j];
                cand_until[j + 1] = cand_until[j];
                --j;
            }
            cand[j + 1]       = ci;
            cand_tier[j + 1]  = ti;
            cand_dist[j + 1]  = di;
            cand_until[j + 1] = ui;
        }

        int out_n = (nc < max_out) ? nc : max_out;
        for (int i = 0; i < out_n; ++i) out_indices[i] = cand[i];
        return out_n;
    }

    uint16_t max_py = 0u;
    for (int i = 0; i < pack_count; ++i) {
        if (pack_years[i] > max_py) max_py = pack_years[i];
    }
    uint16_t cutoff = DEG_MODERN_CUTOFF_YR;
    if (max_py >= 2014u && static_cast<uint16_t>(max_py + 3u) > cutoff) {
        cutoff = static_cast<uint16_t>(max_py + 3u);
    }
    if (eff_year >= cutoff) return 0;

    int cand[DEG_MAX_ERA_PACKS];
    int cand_dist[DEG_MAX_ERA_PACKS];
    int cand_future[DEG_MAX_ERA_PACKS];
    int nc = 0;

    for (int i = 0; i < pack_count && nc < DEG_MAX_ERA_PACKS; ++i) {
        uint16_t py = pack_years[i];
        if (py == 0u) continue;
        if (py <= eff_year) {
            int d = static_cast<int>(eff_year - py);
            if (d <= 8) {
                cand[nc] = i;
                cand_dist[nc] = d;
                cand_future[nc] = 0;
                ++nc;
            }
        } else {
            int d = static_cast<int>(py - eff_year);
            bool pre_earliest = (eff_year >= 1900u && min_py > 0u && eff_year < min_py &&
                                 (py == min_py || static_cast<int>(py - min_py) <= 6));
            if (d <= 6 || pre_earliest) {
                cand[nc] = i;
                cand_dist[nc] = d;
                cand_future[nc] = 1;
                ++nc;
            }
        }
    }

    // Insertion sort by (dist ASC, is_future ASC, pack_year DESC)
    for (int i = 1; i < nc; ++i) {
        int ci = cand[i], di = cand_dist[i], fi = cand_future[i];
        int j = i - 1;
        while (j >= 0) {
            bool swap_needed = false;
            if (cand_dist[j] > di) swap_needed = true;
            else if (cand_dist[j] == di && cand_future[j] > fi) swap_needed = true;
            else if (cand_dist[j] == di && cand_future[j] == fi &&
                     pack_years[cand[j]] < pack_years[ci]) swap_needed = true;
            if (!swap_needed) break;
            cand[j + 1] = cand[j];
            cand_dist[j + 1] = cand_dist[j];
            cand_future[j + 1] = cand_future[j];
            --j;
        }
        cand[j + 1] = ci;
        cand_dist[j + 1] = di;
        cand_future[j + 1] = fi;
    }

    int out_n = (nc < max_out) ? nc : max_out;
    for (int i = 0; i < out_n; ++i) out_indices[i] = cand[i];
    return out_n;
}

static inline int deg_era_search_order_pure(const uint16_t* pack_years, int pack_count,
                                            uint16_t eff_year, int* out_indices, int max_out) {
    return deg_era_search_order_with_cutoffs_pure(pack_years, pack_count, nullptr, 0,
                                                  eff_year, out_indices, max_out);
}

// =============================================================================
// 2. DegIndex Lifecycle, Arena, Tier 1 Manifest Loader & Tier 2 Pack Scanner
// =============================================================================

static inline void deg_index_init(DegIndex* idx) {
    if (!idx) return;
    memset(idx, 0, sizeof(*idx));
}

static inline void deg_index_free(DegIndex* idx) {
    if (!idx) return;
    if (idx->arena)      VirtualFree(idx->arena, 0, MEM_RELEASE);
    if (idx->rules)      VirtualFree(idx->rules, 0, MEM_RELEASE);
    if (idx->rule_heads) VirtualFree(idx->rule_heads, 0, MEM_RELEASE);
    for (int i = 0; i < idx->pack_count; ++i) {
        if (idx->packs[i].table) VirtualFree(idx->packs[i].table, 0, MEM_RELEASE);
    }
    memset(idx, 0, sizeof(*idx));
}

static uint32_t deg_arena_intern(DegIndex* idx, const char* s) {
    if (!idx || !s || !s[0]) return 0u;
    uint32_t slen = static_cast<uint32_t>(strlen(s));
    if (idx->arena_used == 0u) idx->arena_used = 1u; // offset 0 reserved for empty/null
    uint32_t need = idx->arena_used + slen + 1u;
    if (need > idx->arena_cap) {
        uint32_t new_cap = idx->arena_cap ? (idx->arena_cap * 2u) : 65536u;
        while (new_cap < need) new_cap *= 2u;
        char* nb = reinterpret_cast<char*>(
            VirtualAlloc(nullptr, new_cap, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!nb) return 0u;
        if (idx->arena && idx->arena_used > 0u) {
            memcpy(nb, idx->arena, idx->arena_used);
            VirtualFree(idx->arena, 0, MEM_RELEASE);
        }
        nb[0] = '\0';
        idx->arena = nb;
        idx->arena_cap = new_cap;
    }
    uint32_t off = idx->arena_used;
    memcpy(idx->arena + off, s, slen + 1u);
    idx->arena_used += slen + 1u;
    return off;
}

static bool deg_pack_insert(DegEraPack* pk, uint64_t key, uint32_t path_off) {
    if (!pk || !key || !path_off) return false;
    if (!pk->table || (pk->count + 1u) * 10u >= pk->cap * 7u) {
        uint32_t new_cap = pk->cap ? (pk->cap * 2u) : 512u;
        DegEraPackSlot* nt = reinterpret_cast<DegEraPackSlot*>(
            VirtualAlloc(nullptr, static_cast<SIZE_T>(new_cap) * sizeof(DegEraPackSlot),
                         MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!nt) return false;
        const uint32_t mask = new_cap - 1u;
        if (pk->table) {
            for (uint32_t i = 0u; i < pk->cap; ++i) {
                if (!pk->table[i].key) continue;
                uint32_t sl = deg_hash_u64(pk->table[i].key) & mask;
                while (nt[sl].key != 0ull) sl = (sl + 1u) & mask;
                nt[sl] = pk->table[i];
            }
            VirtualFree(pk->table, 0, MEM_RELEASE);
        }
        pk->table = nt;
        pk->cap = new_cap;
    }
    const uint32_t mask = pk->cap - 1u;
    uint32_t sl = deg_hash_u64(key) & mask;
    while (pk->table[sl].key != 0ull) {
        if (pk->table[sl].key == key) {
            pk->table[sl].path_off = path_off; // deterministic last-wins within pack
            return true;
        }
        sl = (sl + 1u) & mask;
    }
    pk->table[sl].key = key;
    pk->table[sl].path_off = path_off;
    ++pk->count;
    return true;
}

static uint32_t deg_pack_lookup(const DegEraPack* pk, uint64_t key) {
    if (!pk || !pk->table || pk->cap == 0u || pk->count == 0u || !key) return 0u;
    const uint32_t mask = pk->cap - 1u;
    uint32_t sl = deg_hash_u64(key) & mask;
    while (pk->table[sl].key != 0ull) {
        if (pk->table[sl].key == key) return pk->table[sl].path_off;
        sl = (sl + 1u) & mask;
    }
    return 0u;
}

static bool deg_file_exists_rel_png(const wchar_t* root_w, const char* rel_no_ext_utf8) {
    if (!root_w || !root_w[0] || !rel_no_ext_utf8 || !rel_no_ext_utf8[0]) return false;
    wchar_t rel_w[280] = {};
    if (MultiByteToWideChar(CP_UTF8, 0, rel_no_ext_utf8, -1, rel_w, 280) <= 0) return false;
    for (wchar_t* q = rel_w; *q; ++q) {
        if (*q == L'/') *q = L'\\';
    }
    wchar_t full[MAX_PATH * 2] = {};
    _snwprintf(full, MAX_PATH * 2 - 1u, L"%ls\\%ls.png", root_w, rel_w);
    DWORD attr = GetFileAttributesW(full);
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0u);
}

static void deg_norm_rel_path(char* s) {
    if (!s) return;
    char* p = s;
    while (*p == ' ' || *p == '\t' || *p == '"' || *p == '\'') ++p;
    size_t n = strlen(p);
    while (n > 0u && (p[n - 1u] == ' ' || p[n - 1u] == '\t' || p[n - 1u] == '\r' ||
                      p[n - 1u] == '\n' || p[n - 1u] == '"' || p[n - 1u] == '\'')) {
        --n;
    }
    if (p != s) memmove(s, p, n);
    s[n] = '\0';
    for (size_t i = 0u; i < n; ++i) {
        if (s[i] == '\\') s[i] = '/';
    }
    while (s[0] == '/') { memmove(s, s + 1, strlen(s)); }
    n = strlen(s);
    if (n > 4u && _stricmp(s + n - 4u, ".png") == 0) s[n - 4u] = '\0';
}

static bool deg_rule_append(DegIndex* idx, const DegRule& r) {
    if (!idx) return false;
    if (!idx->rules || idx->rule_count >= idx->rule_cap) {
        uint32_t nc = idx->rule_cap ? (idx->rule_cap * 2u) : 256u;
        DegRule* nr = reinterpret_cast<DegRule*>(
            VirtualAlloc(nullptr, static_cast<SIZE_T>(nc) * sizeof(DegRule),
                         MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!nr) return false;
        if (idx->rules && idx->rule_count > 0u) {
            memcpy(nr, idx->rules, static_cast<size_t>(idx->rule_count) * sizeof(DegRule));
            VirtualFree(idx->rules, 0, MEM_RELEASE);
        }
        idx->rules = nr;
        idx->rule_cap = nc;
    }
    idx->rules[idx->rule_count++] = r;
    return true;
}

static int deg_rule_cmp(const void* a, const void* b) {
    const DegRule* ra = reinterpret_cast<const DegRule*>(a);
    const DegRule* rb = reinterpret_cast<const DegRule*>(b);
    if (ra->cat != rb->cat) return (ra->cat < rb->cat) ? -1 : 1;
    if (ra->uid != rb->uid) return (ra->uid < rb->uid) ? -1 : 1;
    if ((ra->slot == DEG_SLOT_ANY) != (rb->slot == DEG_SLOT_ANY)) {
        return (ra->slot == DEG_SLOT_ANY) ? 1 : -1;
    }
    if (ra->from_year != rb->from_year) return (ra->from_year < rb->from_year) ? -1 : 1;
    if (ra->to_year != rb->to_year) return (ra->to_year < rb->to_year) ? -1 : 1;
    return 0;
}

static void deg_finalize_tier1_index(DegIndex* idx) {
    if (!idx || !idx->rules || idx->rule_count == 0u) return;
    qsort(idx->rules, idx->rule_count, sizeof(DegRule), &deg_rule_cmp);

    uint32_t cap = 128u;
    while (cap < idx->rule_count * 2u) cap *= 2u;
    DegRuleHeadSlot* heads = reinterpret_cast<DegRuleHeadSlot*>(
        VirtualAlloc(nullptr, static_cast<SIZE_T>(cap) * sizeof(DegRuleHeadSlot),
                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!heads) return;
    const uint32_t mask = cap - 1u;

    uint32_t i = 0u;
    while (i < idx->rule_count) {
        uint32_t start = i;
        uint8_t  cat   = idx->rules[i].cat;
        int32_t  uid   = idx->rules[i].uid;
        while (i < idx->rule_count && idx->rules[i].cat == cat && idx->rules[i].uid == uid) ++i;
        uint64_t k = deg_pack_cat_uid(cat, uid);
        uint32_t sl = deg_hash_u64(k) & mask;
        while (heads[sl].key != 0ull) sl = (sl + 1u) & mask;
        heads[sl].key = k;
        heads[sl].first_idx = start;
        heads[sl].count = i - start;
    }
    idx->rule_heads = heads;
    idx->rule_head_cap = cap;
}

static bool deg_load_manifest_file(DegIndex* idx, const wchar_t* root_w, const wchar_t* manifest_path_w) {
    HANDLE hf = CreateFileW(manifest_path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > (16ll * 1024ll * 1024ll)) {
        CloseHandle(hf);
        return false;
    }
    SIZE_T sz = static_cast<SIZE_T>(fsz.QuadPart);
    char* buf = reinterpret_cast<char*>(VirtualAlloc(nullptr, sz + 2u, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!buf) { CloseHandle(hf); return false; }
    DWORD rd = 0u;
    BOOL ok = ReadFile(hf, buf, static_cast<DWORD>(sz), &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0u) { VirtualFree(buf, 0, MEM_RELEASE); return false; }
    buf[rd] = '\0';

    uint32_t pos = 0u;
    if (rd >= 3u && static_cast<uint8_t>(buf[0]) == 0xEFu &&
        static_cast<uint8_t>(buf[1]) == 0xBBu && static_cast<uint8_t>(buf[2]) == 0xBFu) {
        pos = 3u;
    }

    auto trim = [](char* s) -> char* {
        while (*s == ' ' || *s == '\t' || *s == '\r') ++s;
        size_t l = strlen(s);
        while (l > 0u && (s[l - 1u] == ' ' || s[l - 1u] == '\t' || s[l - 1u] == '\r')) s[--l] = '\0';
        return s;
    };

    int section = 1; // 1 = [Rules] (default for headerless CSV/INI), 2 = [EraCutoffs], 0 = other
    while (pos < rd) {
        uint32_t ls = pos;
        while (pos < rd && buf[pos] != '\n') ++pos;
        uint32_t le = pos;
        if (pos < rd && buf[pos] == '\n') ++pos;
        buf[le] = '\0';

        char* line = trim(buf + ls);
        if (!line[0] || line[0] == '#' || line[0] == ';') continue;
        if (line[0] == '[') {
            if (_strnicmp(line, "[EraCutoffs]", 12u) == 0) section = 2;
            else if (_strnicmp(line, "[Rules]", 7u) == 0)  section = 1;
            else                                           section = 0;
            continue;
        }

        // Strip trailing inline comments (; or #)
        char* icmt = strpbrk(line, ";#");
        if (icmt) *icmt = '\0';
        line = trim(line);
        if (!line[0]) continue;

        if (section == 2) {
            // Parse [EraCutoffs]: era_1999_until=2004 (or era_1999=2004 / 1999_until=2004)
            char* eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char* ks = trim(line);
            char* vs = trim(eq + 1);
            // Extract 4-digit era year from key
            uint16_t era_yr = 0u;
            for (const char* q = ks; *q; ++q) {
                if (q[0] >= '1' && q[0] <= '2' && q[1] >= '0' && q[1] <= '9' &&
                    q[2] >= '0' && q[2] <= '9' && q[3] >= '0' && q[3] <= '9') {
                    era_yr = static_cast<uint16_t>((q[0] - '0') * 1000 + (q[1] - '0') * 100 +
                                                   (q[2] - '0') * 10 + (q[3] - '0'));
                    break;
                }
            }
            unsigned long until_ul = strtoul(vs, nullptr, 10);
            if (era_yr < 1900u || era_yr > 2100u || until_ul < era_yr || until_ul > 9999ul) continue;
            uint16_t until_yr = static_cast<uint16_t>(until_ul);
            bool updated = false;
            for (int k = 0; k < idx->cutoff_count; ++k) {
                if (idx->cutoffs[k].era_year == era_yr) {
                    idx->cutoffs[k].until_year = until_yr;
                    updated = true;
                    break;
                }
            }
            if (!updated && idx->cutoff_count < DEG_MAX_ERA_PACKS) {
                idx->cutoffs[idx->cutoff_count].era_year   = era_yr;
                idx->cutoffs[idx->cutoff_count].until_year = until_yr;
                ++idx->cutoff_count;
            }
            continue;
        }
        if (section != 1) continue;

        // Parse 6 comma-separated columns: category,uid,slot,from_year,to_year,rel_path
        // Also tolerate 5 columns (omitting slot -> defaults to '*'): category,uid,from_year,to_year,rel_path
        char* cols[7] = {};
        int ncols = 0;
        char* cur = line;
        while (ncols < 7) {
            cols[ncols++] = cur;
            char* comma = strchr(cur, ',');
            if (!comma) break;
            *comma = '\0';
            cur = comma + 1;
        }
        if (ncols < 5) continue;
        for (int c = 0; c < ncols; ++c) cols[c] = trim(cols[c]);

        if (_stricmp(cols[0], "category") == 0) continue;

        DegCategory cat = DEG_CAT_NONE;
        if (_stricmp(cols[0], "club") == 0) cat = DEG_CAT_CLUB;
        else if (_stricmp(cols[0], "comp") == 0 || _stricmp(cols[0], "competition") == 0) cat = DEG_CAT_COMP;
        else if (_stricmp(cols[0], "nation_flag") == 0 || _stricmp(cols[0], "flag") == 0 || _stricmp(cols[0], "nation") == 0) cat = DEG_CAT_NATION_FLAG;
        else if (_stricmp(cols[0], "nation_fed") == 0 || _stricmp(cols[0], "fed") == 0) cat = DEG_CAT_NATION_FED;
        else if (_stricmp(cols[0], "person") == 0 || _stricmp(cols[0], "player") == 0 || _stricmp(cols[0], "face") == 0) cat = DEG_CAT_PERSON;
        else if (_stricmp(cols[0], "kit") == 0 || _stricmp(cols[0], "team_kit") == 0 || _stricmp(cols[0], "kits") == 0) cat = DEG_CAT_KIT;
        else continue;

        int32_t uid = static_cast<int32_t>(strtol(cols[1], nullptr, 10));
        if (uid <= 0) continue;

        const char* slot_s = "*";
        const char* fy_s   = nullptr;
        const char* ty_s   = nullptr;
        char*       path_s = nullptr;

        if (ncols >= 6) {
            slot_s = cols[2];
            fy_s   = cols[3];
            ty_s   = cols[4];
            path_s = cols[5];
        } else {
            fy_s   = cols[2];
            ty_s   = cols[3];
            path_s = cols[4];
        }

        DegSlot slot = DEG_SLOT_ANY;
        if (strcmp(slot_s, "*") == 0 || _stricmp(slot_s, "all") == 0 || !slot_s[0]) slot = DEG_SLOT_ANY;
        else if (_stricmp(slot_s, "logo") == 0)     slot = DEG_SLOT_LOGO;
        else if (_stricmp(slot_s, "icon") == 0)     slot = DEG_SLOT_ICON;
        else if (_stricmp(slot_s, "flag") == 0)     slot = DEG_SLOT_FLAG;
        else if (_stricmp(slot_s, "fed_icon") == 0) slot = DEG_SLOT_FED_ICON;
        else if (_stricmp(slot_s, "portrait") == 0 || _stricmp(slot_s, "face") == 0) slot = DEG_SLOT_PORTRAIT;
        else if (_stricmp(slot_s, "home") == 0)     slot = DEG_SLOT_KIT_HOME;
        else if (_stricmp(slot_s, "away") == 0)     slot = DEG_SLOT_KIT_AWAY;
        else if (_stricmp(slot_s, "third") == 0)    slot = DEG_SLOT_KIT_THIRD;
        else continue;

        unsigned long fy = strtoul(fy_s, nullptr, 10);
        unsigned long ty = strtoul(ty_s, nullptr, 10);
        if (fy < 1800ul || ty < fy || ty > 9999ul) continue;

        char path_buf[260] = {};
        strncpy(path_buf, path_s, sizeof(path_buf) - 1u);
        deg_norm_rel_path(path_buf);
        if (!path_buf[0]) continue;

        DegRule r{};
        r.cat       = static_cast<uint8_t>(cat);
        r.slot      = static_cast<uint8_t>(slot);
        r.uid       = uid;
        r.from_year = static_cast<uint16_t>(fy);
        r.to_year   = static_cast<uint16_t>(ty);

        if (_stricmp(path_buf, "MODERN") == 0 || _stricmp(path_buf, "DEFAULT") == 0) {
            r.is_modern = 1u;
            deg_rule_append(idx, r);
            continue;
        }

        // Verify asset(s) exist on disk ONCE at load time (zero syscalls on hot path!).
        if (cat == DEG_CAT_PERSON) {
            if (!deg_file_exists_rel_png(root_w, path_buf)) continue;
            r.slot     = static_cast<uint8_t>(DEG_SLOT_PORTRAIT);
            r.path_off = deg_arena_intern(idx, path_buf);
            deg_rule_append(idx, r);
        } else if (cat == DEG_CAT_KIT && slot == DEG_SLOT_ANY) {
            // Wildcard kit rule: probe <base>_home, <base>_away, <base>_third
            // (or <dir>/home/<leaf>, <dir>/away/<leaf>, <dir>/third/<leaf>).
            char kh[280] = {}, ka[280] = {}, kt[280] = {};
            _snprintf(kh, sizeof(kh) - 1u, "%s_home",  path_buf);
            _snprintf(ka, sizeof(ka) - 1u, "%s_away",  path_buf);
            _snprintf(kt, sizeof(kt) - 1u, "%s_third", path_buf);
            bool has_h = deg_file_exists_rel_png(root_w, kh);
            bool has_a = deg_file_exists_rel_png(root_w, ka);
            bool has_t = deg_file_exists_rel_png(root_w, kt);
            const char* slash = strrchr(path_buf, '/');
            if (!has_h && slash) {
                size_t dlen = static_cast<size_t>(slash - path_buf);
                _snprintf(kh, sizeof(kh) - 1u, "%.*s/home/%s", static_cast<int>(dlen), path_buf, slash + 1);
                has_h = deg_file_exists_rel_png(root_w, kh);
            }
            if (!has_a && slash) {
                size_t dlen = static_cast<size_t>(slash - path_buf);
                _snprintf(ka, sizeof(ka) - 1u, "%.*s/away/%s", static_cast<int>(dlen), path_buf, slash + 1);
                has_a = deg_file_exists_rel_png(root_w, ka);
            }
            if (!has_t && slash) {
                size_t dlen = static_cast<size_t>(slash - path_buf);
                _snprintf(kt, sizeof(kt) - 1u, "%.*s/third/%s", static_cast<int>(dlen), path_buf, slash + 1);
                has_t = deg_file_exists_rel_png(root_w, kt);
            }
            if (!has_h && !has_a && !has_t) continue;
            if (has_h) r.path_off      = deg_arena_intern(idx, kh);
            if (has_a) r.alt_icon_off  = deg_arena_intern(idx, ka);
            if (has_t) r.alt_third_off = deg_arena_intern(idx, kt);
            deg_rule_append(idx, r);
        } else if (slot == DEG_SLOT_ANY) {
            char primary[280] = {};
            char small_p[280] = {};
            const char* slash = strrchr(path_buf, '/');
            const char* big_sub = (cat == DEG_CAT_NATION_FLAG) ? "large" : "normal";
            if (slash) {
                size_t dlen = static_cast<size_t>(slash - path_buf);
                const char* leaf = slash + 1;
                _snprintf(primary, sizeof(primary) - 1u, "%.*s/%s/%s", static_cast<int>(dlen), path_buf, big_sub, leaf);
                _snprintf(small_p, sizeof(small_p) - 1u, "%.*s/small/%s", static_cast<int>(dlen), path_buf, leaf);
            } else {
                _snprintf(primary, sizeof(primary) - 1u, "%s/%s", big_sub, path_buf);
                _snprintf(small_p, sizeof(small_p) - 1u, "small/%s", path_buf);
            }

            bool has_pri = deg_file_exists_rel_png(root_w, primary);
            if (!has_pri && deg_file_exists_rel_png(root_w, path_buf)) {
                strncpy(primary, path_buf, sizeof(primary) - 1u);
                has_pri = true;
            }
            bool has_sml = deg_file_exists_rel_png(root_w, small_p);

            if (!has_pri && !has_sml) continue;
            if (has_pri) r.path_off     = deg_arena_intern(idx, primary);
            if (has_sml) r.alt_icon_off = deg_arena_intern(idx, small_p);
            deg_rule_append(idx, r);
        } else {
            if (!deg_file_exists_rel_png(root_w, path_buf)) continue;
            r.path_off = deg_arena_intern(idx, path_buf);
            deg_rule_append(idx, r);
        }
    }

    VirtualFree(buf, 0, MEM_RELEASE);
    return true;
}

static bool deg_parse_xml_attr(const char* line, const char* attr, char* out, size_t cap) {
    if (!line || !attr || !out || cap < 2u) return false;
    size_t alen = strlen(attr);
    const char* p = line;
    while ((p = strstr(p, attr)) != nullptr) {
        if (p > line && (p[-1] != ' ' && p[-1] != '\t' && p[-1] != '<')) { p += alen; continue; }
        p += alen;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p != '=') continue;
        ++p;
        while (*p == ' ' || *p == '\t') ++p;
        char q = *p;
        if (q != '"' && q != '\'') continue;
        ++p;
        const char* end = strchr(p, q);
        if (!end) return false;
        size_t n = static_cast<size_t>(end - p);
        if (n == 0u || n >= cap) return false;
        memcpy(out, p, n);
        out[n] = '\0';
        return true;
    }
    return false;
}

static void deg_scan_config_xml_into_pack(DegIndex* idx, DegEraPack* pk,
                                          const wchar_t* root_w, const wchar_t* dir_w,
                                          const char* dir_rel_utf8, const wchar_t* cfg_path_w) {
    HANDLE hf = CreateFileW(cfg_path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > (32ll * 1024ll * 1024ll)) {
        CloseHandle(hf);
        return;
    }
    SIZE_T sz = static_cast<SIZE_T>(fsz.QuadPart);
    char* buf = reinterpret_cast<char*>(VirtualAlloc(nullptr, sz + 2u, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!buf) { CloseHandle(hf); return; }
    DWORD rd = 0u;
    BOOL ok = ReadFile(hf, buf, static_cast<DWORD>(sz), &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0u) { VirtualFree(buf, 0, MEM_RELEASE); return; }
    buf[rd] = '\0';

    // For giant facepack config.xml (>256 KB), skip per-line GetFileAttributesW to stay <15ms
    // (SIOS::has_picture/load_picture safely falls back if an entry is ever missing on disk).
    const bool stat_each = (rd <= 262144u);

    uint32_t pos = 0u;
    while (pos < rd) {
        uint32_t ls = pos;
        while (pos < rd && buf[pos] != '\n') ++pos;
        uint32_t le = pos;
        if (pos < rd && buf[pos] == '\n') ++pos;
        buf[le] = '\0';

        char* ln = buf + ls;
        char* rec = strstr(ln, "<record");
        if (!rec) continue;
        char* cmt = strstr(ln, "<!--");
        if (cmt && cmt < rec) continue;

        char frm[200] = {};
        char to[200]  = {};
        if (!deg_parse_xml_attr(rec, "from", frm, sizeof(frm))) continue;
        if (!deg_parse_xml_attr(rec, "to",   to,  sizeof(to)))  continue;

        for (char* q = to; *q; ++q) {
            if (*q == '\\') *q = '/';
            else if (*q >= 'A' && *q <= 'Z') *q = static_cast<char>(*q + ('a' - 'A'));
        }
        DegCategory cat = DEG_CAT_NONE;
        int32_t     uid = 0;
        DegSlot     slot = DEG_SLOT_ANY;
        if (!deg_parse_gfx_path_ascii_pure(to, &cat, &uid, &slot)) continue;

        deg_norm_rel_path(frm);
        if (!frm[0] || _stricmp(frm, "FILENAME") == 0) continue;

        char rel_full[300] = {};
        if (dir_rel_utf8 && dir_rel_utf8[0]) {
            _snprintf(rel_full, sizeof(rel_full) - 1u, "%s/%s", dir_rel_utf8, frm);
        } else {
            strncpy(rel_full, frm, sizeof(rel_full) - 1u);
        }
        if (stat_each && !deg_file_exists_rel_png(root_w, rel_full)) continue;

        uint32_t poff = deg_arena_intern(idx, rel_full);
        if (poff) {
            deg_pack_insert(pk, deg_pack_entry_key(static_cast<uint8_t>(cat), static_cast<uint8_t>(slot), uid), poff);
        }
    }
    VirtualFree(buf, 0, MEM_RELEASE);
    (void)dir_w;
}

static bool deg_infer_direct_png_cat_slot(const char* dir_rel_lower, DegCategory* out_cat, DegSlot* out_slot) {
    if (!dir_rel_lower || !dir_rel_lower[0]) return false;
    bool is_small = (strstr(dir_rel_lower, "/small") != nullptr || strstr(dir_rel_lower, "/icon") != nullptr);
    if (strstr(dir_rel_lower, "/player") != nullptr || strstr(dir_rel_lower, "/face") != nullptr ||
        strstr(dir_rel_lower, "/person") != nullptr) {
        *out_cat  = DEG_CAT_PERSON;
        *out_slot = DEG_SLOT_PORTRAIT;
        return true;
    }
    if (strstr(dir_rel_lower, "/kit") != nullptr) {
        *out_cat = DEG_CAT_KIT;
        if (strstr(dir_rel_lower, "/home") != nullptr)       *out_slot = DEG_SLOT_KIT_HOME;
        else if (strstr(dir_rel_lower, "/away") != nullptr)  *out_slot = DEG_SLOT_KIT_AWAY;
        else if (strstr(dir_rel_lower, "/third") != nullptr) *out_slot = DEG_SLOT_KIT_THIRD;
        else                                                 *out_slot = DEG_SLOT_ANY; // parse <uid>_home/_away/_third
        return true;
    }
    if (strstr(dir_rel_lower, "/flag") != nullptr || strstr(dir_rel_lower, "/nation") != nullptr) {
        if (strstr(dir_rel_lower, "/fed") != nullptr) {
            *out_cat  = DEG_CAT_NATION_FED;
            *out_slot = is_small ? DEG_SLOT_FED_ICON : DEG_SLOT_LOGO;
        } else {
            *out_cat  = DEG_CAT_NATION_FLAG;
            *out_slot = is_small ? DEG_SLOT_ICON : DEG_SLOT_FLAG;
        }
        return true;
    }
    if (strstr(dir_rel_lower, "/comp") != nullptr || strstr(dir_rel_lower, "/league") != nullptr) {
        *out_cat  = DEG_CAT_COMP;
        *out_slot = is_small ? DEG_SLOT_ICON : DEG_SLOT_LOGO;
        return true;
    }
    if (strstr(dir_rel_lower, "/club") != nullptr || strstr(dir_rel_lower, "/logo") != nullptr) {
        *out_cat  = DEG_CAT_CLUB;
        *out_slot = is_small ? DEG_SLOT_ICON : DEG_SLOT_LOGO;
        return true;
    }
    return false;
}

// Parse direct kit filename: "<uid>_home.png", "<uid>_away.png", "<uid>_third.png"
// (or "<uid>.png" when dir_slot is already home/away/third).
static inline bool deg_parse_kit_png_name_w(const wchar_t* fname, DegSlot dir_slot,
                                            int32_t* out_uid, DegSlot* out_slot) {
    if (!fname || !fname[0]) return false;
    size_t fnlen = wcslen(fname);
    if (fnlen <= 4u || _wcsicmp(fname + fnlen - 4u, L".png") != 0) return false;
    size_t stem_len = fnlen - 4u;
    size_t pos = 0u;
    uint64_t uid64 = 0u;
    while (pos < stem_len && fname[pos] >= L'0' && fname[pos] <= L'9') {
        uid64 = uid64 * 10u + static_cast<uint64_t>(fname[pos] - L'0');
        if (uid64 > 2147483647ull) return false;
        ++pos;
    }
    if (pos == 0u || uid64 == 0u) return false;
    DegSlot sl = DEG_SLOT_ANY;
    if (pos == stem_len) {
        if (dir_slot == DEG_SLOT_KIT_HOME || dir_slot == DEG_SLOT_KIT_AWAY || dir_slot == DEG_SLOT_KIT_THIRD) {
            sl = dir_slot;
        } else {
            return false;
        }
    } else if (fname[pos] == L'_' || fname[pos] == L'-') {
        const wchar_t* suf = fname + pos + 1u;
        size_t slen = stem_len - (pos + 1u);
        if (slen == 4u && _wcsnicmp(suf, L"home", 4u) == 0)       sl = DEG_SLOT_KIT_HOME;
        else if (slen == 4u && _wcsnicmp(suf, L"away", 4u) == 0)  sl = DEG_SLOT_KIT_AWAY;
        else if (slen == 5u && _wcsnicmp(suf, L"third", 5u) == 0) sl = DEG_SLOT_KIT_THIRD;
        else return false;
    } else {
        return false;
    }
    if (out_uid)  *out_uid  = static_cast<int32_t>(uid64);
    if (out_slot) *out_slot = sl;
    return true;
}

static void deg_scan_era_dir_recursive(DegIndex* idx, DegEraPack* pk,
                                       const wchar_t* root_w, const wchar_t* dir_w,
                                       const char* dir_rel_utf8, int depth) {
    if (depth > 8) return;

    // 1. Check config.xml in this directory first
    wchar_t cfg_w[MAX_PATH * 2] = {};
    _snwprintf(cfg_w, MAX_PATH * 2 - 1u, L"%ls\\config.xml", dir_w);
    bool has_cfg = false;
    DWORD cfga = GetFileAttributesW(cfg_w);
    if (cfga != INVALID_FILE_ATTRIBUTES && (cfga & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
        has_cfg = true;
        deg_scan_config_xml_into_pack(idx, pk, root_w, dir_w, dir_rel_utf8, cfg_w);
    }

    char dir_low[300] = {};
    size_t dl = strlen(dir_rel_utf8);
    if (dl >= sizeof(dir_low)) dl = sizeof(dir_low) - 1u;
    for (size_t i = 0u; i < dl; ++i) {
        char c = dir_rel_utf8[i];
        dir_low[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c + ('a' - 'A')) : c;
    }
    dir_low[dl] = '\0';
    DegCategory dir_cat = DEG_CAT_NONE;
    DegSlot     dir_slot = DEG_SLOT_ANY;
    bool can_direct_png = (!has_cfg) && deg_infer_direct_png_cat_slot(dir_low, &dir_cat, &dir_slot);

    wchar_t pat[MAX_PATH * 2] = {};
    _snwprintf(pat, MAX_PATH * 2 - 1u, L"%ls\\*", dir_w);
    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileExW(pat, FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (hf == INVALID_HANDLE_VALUE) hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;

    do {
        if (fd.cFileName[0] == L'.' &&
            (fd.cFileName[1] == L'\0' || (fd.cFileName[1] == L'.' && fd.cFileName[2] == L'\0'))) {
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) {
            if (_wcsicmp(fd.cFileName, L"@2x") == 0) continue;
            char sub_utf8[128] = {};
            if (WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, sub_utf8, sizeof(sub_utf8), nullptr, nullptr) <= 0) continue;
            wchar_t child_w[MAX_PATH * 2] = {};
            _snwprintf(child_w, MAX_PATH * 2 - 1u, L"%ls\\%ls", dir_w, fd.cFileName);
            char child_rel[300] = {};
            _snprintf(child_rel, sizeof(child_rel) - 1u, "%s/%s", dir_rel_utf8, sub_utf8);
            deg_scan_era_dir_recursive(idx, pk, root_w, child_w, child_rel, depth + 1);
        } else if (can_direct_png) {
            if (dir_cat == DEG_CAT_KIT) {
                int32_t kuid = 0;
                DegSlot kslot = DEG_SLOT_ANY;
                if (!deg_parse_kit_png_name_w(fd.cFileName, dir_slot, &kuid, &kslot)) continue;
                char fn_utf8[128] = {};
                if (WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, fn_utf8, sizeof(fn_utf8), nullptr, nullptr) <= 0) continue;
                size_t fl = strlen(fn_utf8);
                if (fl > 4u) fn_utf8[fl - 4u] = '\0';
                char rel_full[300] = {};
                _snprintf(rel_full, sizeof(rel_full) - 1u, "%s/%s", dir_rel_utf8, fn_utf8);
                uint32_t poff = deg_arena_intern(idx, rel_full);
                if (poff) {
                    deg_pack_insert(pk, deg_pack_entry_key(static_cast<uint8_t>(DEG_CAT_KIT),
                                                           static_cast<uint8_t>(kslot), kuid), poff);
                }
            } else {
                size_t fnlen = wcslen(fd.cFileName);
                if (fnlen <= 4u || _wcsicmp(fd.cFileName + fnlen - 4u, L".png") != 0) continue;
                uint64_t uid64 = 0u;
                bool all_dig = true;
                for (size_t k = 0u; k < fnlen - 4u; ++k) {
                    wchar_t c = fd.cFileName[k];
                    if (c < L'0' || c > L'9') { all_dig = false; break; }
                    uid64 = uid64 * 10u + static_cast<uint64_t>(c - L'0');
                    if (uid64 > 2147483647ull) { all_dig = false; break; }
                }
                if (!all_dig || uid64 == 0u) continue;
                char rel_full[300] = {};
                _snprintf(rel_full, sizeof(rel_full) - 1u, "%s/%u", dir_rel_utf8, static_cast<unsigned>(uid64));
                uint32_t poff = deg_arena_intern(idx, rel_full);
                if (poff) {
                    deg_pack_insert(pk, deg_pack_entry_key(static_cast<uint8_t>(dir_cat),
                                                           static_cast<uint8_t>(dir_slot),
                                                           static_cast<int32_t>(uid64)), poff);
                }
            }
        }
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

static bool deg_index_load_root(DegIndex* idx, const wchar_t* overrides_root_w) {
    if (!idx || !overrides_root_w || !overrides_root_w[0]) return false;
    deg_index_free(idx);
    idx->loaded = true;

    DWORD ra = GetFileAttributesW(overrides_root_w);
    if (ra == INVALID_FILE_ATTRIBUTES || (ra & FILE_ATTRIBUTE_DIRECTORY) == 0u) return false;

    // 1. Load Tier 1 manifest(s): supports era_graphics.ini AND era_graphics.csv (both loaded if present!)
    wchar_t man_w[MAX_PATH * 2] = {};
    _snwprintf(man_w, MAX_PATH * 2 - 1u, L"%ls\\era_graphics.ini", overrides_root_w);
    deg_load_manifest_file(idx, overrides_root_w, man_w);
    _snwprintf(man_w, MAX_PATH * 2 - 1u, L"%ls\\era_graphics.csv", overrides_root_w);
    deg_load_manifest_file(idx, overrides_root_w, man_w);
    deg_finalize_tier1_index(idx);

    // 2. Discover & index all Tier 2 era_YYYY/ folders (logos/, flags/, players/, kits/)
    wchar_t pat[MAX_PATH * 2] = {};
    _snwprintf(pat, MAX_PATH * 2 - 1u, L"%ls\\era_*", overrides_root_w);
    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileW(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0u) continue;
            if (_wcsnicmp(fd.cFileName, L"era_", 4u) != 0) continue;
            const wchar_t* yr_s = fd.cFileName + 4u;
            if (yr_s[0] < L'1' || yr_s[0] > L'2' || yr_s[1] < L'0' || yr_s[1] > L'9' ||
                yr_s[2] < L'0' || yr_s[2] > L'9' || yr_s[3] < L'0' || yr_s[3] > L'9' ||
                yr_s[4] != L'\0') continue;
            uint16_t py = static_cast<uint16_t>(wcstoul(yr_s, nullptr, 10));
            if (py < 1900u || py > 2100u || idx->pack_count >= DEG_MAX_ERA_PACKS) continue;

            DegEraPack* pk = &idx->packs[idx->pack_count];
            memset(pk, 0, sizeof(*pk));
            pk->era_year = py;
            WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, pk->folder_name, sizeof(pk->folder_name), nullptr, nullptr);

            wchar_t pack_dir[MAX_PATH * 2] = {};
            _snwprintf(pack_dir, MAX_PATH * 2 - 1u, L"%ls\\%ls", overrides_root_w, fd.cFileName);
            deg_scan_era_dir_recursive(idx, pk, overrides_root_w, pack_dir, pk->folder_name, 0);

            if (pk->count > 0u) {
                idx->total_tier2_entries += pk->count;
                ++idx->pack_count;
            } else if (pk->table) {
                VirtualFree(pk->table, 0, MEM_RELEASE);
                pk->table = nullptr;
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }

    // Sort packs ascending by era_year
    for (int i = 1; i < idx->pack_count; ++i) {
        DegEraPack cur = idx->packs[i];
        int j = i - 1;
        while (j >= 0 && idx->packs[j].era_year > cur.era_year) {
            idx->packs[j + 1] = idx->packs[j];
            --j;
        }
        idx->packs[j + 1] = cur;
    }

    return (idx->rule_count > 0u || idx->total_tier2_entries > 0u);
}

// =============================================================================
// 3. Two-Tier O(1) Resolver (Tier 1 Exact Rules -> Tier 2 Era Packs -> Fallback)
// =============================================================================

static DegResolveStatus deg_index_resolve(const DegIndex* idx, DegCategory cat, int32_t uid,
                                          DegSlot slot, uint16_t eff_year,
                                          char* out_rel_utf8, size_t out_cap) {
    if (!idx || !idx->loaded || cat == DEG_CAT_NONE || uid <= 0 || slot == DEG_SLOT_ANY) {
        return DEG_RES_MISS;
    }
    if (out_rel_utf8 && out_cap > 0u) out_rel_utf8[0] = '\0';

    // --- TIER 1: Exact Year-Range Rules (Highest Priority) ---
    if (idx->rule_heads && idx->rule_head_cap > 0u && idx->rules) {
        uint64_t k = deg_pack_cat_uid(static_cast<uint8_t>(cat), uid);
        const uint32_t mask = idx->rule_head_cap - 1u;
        uint32_t sl = deg_hash_u64(k) & mask;
        while (idx->rule_heads[sl].key != 0ull) {
            if (idx->rule_heads[sl].key == k) {
                uint32_t first = idx->rule_heads[sl].first_idx;
                uint32_t cnt   = idx->rule_heads[sl].count;
                for (uint32_t i = 0u; i < cnt; ++i) {
                    const DegRule& r = idx->rules[first + i];
                    if (eff_year < r.from_year || eff_year > r.to_year) continue;
                    if (r.slot != DEG_SLOT_ANY && r.slot != static_cast<uint8_t>(slot)) continue;
                    if (r.is_modern) return DEG_RES_FORCE_MODERN;

                    uint32_t chosen_off = 0u;
                    if (r.slot == DEG_SLOT_ANY) {
                        if (cat == DEG_CAT_KIT) {
                            if (slot == DEG_SLOT_KIT_HOME)       chosen_off = r.path_off;
                            else if (slot == DEG_SLOT_KIT_AWAY)  chosen_off = r.alt_icon_off;
                            else if (slot == DEG_SLOT_KIT_THIRD) chosen_off = r.alt_third_off;
                        } else if (slot == DEG_SLOT_ICON || slot == DEG_SLOT_FED_ICON) {
                            chosen_off = r.alt_icon_off;
                        } else {
                            chosen_off = r.path_off;
                        }
                    } else {
                        chosen_off = r.path_off;
                    }
                    if (chosen_off != 0u && idx->arena && chosen_off < idx->arena_used) {
                        if (out_rel_utf8 && out_cap > 1u) {
                            strncpy(out_rel_utf8, idx->arena + chosen_off, out_cap - 1u);
                            out_rel_utf8[out_cap - 1u] = '\0';
                        }
                        return DEG_RES_OVERRIDE;
                    }
                }
                break;
            }
            sl = (sl + 1u) & mask;
        }
    }

    // --- TIER 2: Pack-Driven Era Folders (Nearest Suitable Era -> Modern Fallback) ---
    if (idx->pack_count > 0 && idx->arena) {
        uint16_t py[DEG_MAX_ERA_PACKS] = {};
        for (int i = 0; i < idx->pack_count; ++i) py[i] = idx->packs[i].era_year;
        int order[DEG_MAX_ERA_PACKS] = {};
        int norder = deg_era_search_order_with_cutoffs_pure(
            py, idx->pack_count, idx->cutoffs, idx->cutoff_count,
            eff_year, order, DEG_MAX_ERA_PACKS);
        uint64_t ekey = deg_pack_entry_key(static_cast<uint8_t>(cat), static_cast<uint8_t>(slot), uid);
        for (int i = 0; i < norder; ++i) {
            uint32_t poff = deg_pack_lookup(&idx->packs[order[i]], ekey);
            if (poff != 0u && poff < idx->arena_used) {
                if (out_rel_utf8 && out_cap > 1u) {
                    strncpy(out_rel_utf8, idx->arena + poff, out_cap - 1u);
                    out_rel_utf8[out_cap - 1u] = '\0';
                }
                return DEG_RES_OVERRIDE;
            }
        }
    }

    return DEG_RES_MISS;
}

// =============================================================================
// 4. Live Runtime State, INI Config & SIOS Integration
// =============================================================================

static std::atomic<bool>     g_deg_enabled{ true };
static std::atomic<bool>     g_deg_history_row_icons{ true };
static bool                  g_deg_cfg_loaded = false;
static DegIndex              g_deg_index = {};
static SRWLOCK               g_deg_srw   = SRWLOCK_INIT;
static std::atomic<uint32_t> g_deg_override_hits{ 0u };
static std::atomic<uint32_t> g_deg_modern_forces{ 0u };

static inline bool deg_enabled_pure(bool ini_val, bool env_disable) {
    return env_disable ? false : ini_val;
}

static void deg_load_ini_config() {
    if (g_deg_cfg_loaded) return;
    g_deg_cfg_loaded = true;
    char kenv[16] = {};
    bool env_dis = (GetEnvironmentVariableA("FM2006_NO_DYNAMIC_ERA_GRAPHICS", kenv, sizeof(kenv)) > 0 &&
                    kenv[0] == '1');
    bool ini_en = true;
    bool hist_icons = true;
    if (!env_dis && g_era_exe_dir_w[0]) {
        wchar_t ini_w[MAX_PATH] = {};
        _snwprintf(ini_w, MAX_PATH - 1u, L"%ls\\fm2006_speedup.ini", g_era_exe_dir_w);
        char ini_a[MAX_PATH] = {};
        WideCharToMultiByte(CP_ACP, 0, ini_w, -1, ini_a, MAX_PATH, nullptr, nullptr);
        int v = static_cast<int>(GetPrivateProfileIntA("MultiEra", "dynamic_era_graphics", -1, ini_a));
        if (v < 0) v = static_cast<int>(GetPrivateProfileIntA("Era", "dynamic_era_graphics", -1, ini_a));
        if (v < 0) v = static_cast<int>(GetPrivateProfileIntA("Speedup", "dynamic_era_graphics", -1, ini_a));
        if (v >= 0) ini_en = (v != 0);
        int hv = static_cast<int>(GetPrivateProfileIntA("MultiEra", "history_row_icons", -1, ini_a));
        if (hv >= 0) hist_icons = (hv != 0);
    }
    g_deg_enabled.store(deg_enabled_pure(ini_en, env_dis), std::memory_order_release);
    g_deg_history_row_icons.store(hist_icons, std::memory_order_release);
}

static inline bool deg_is_enabled() {
    char kenv[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_DYNAMIC_ERA_GRAPHICS", kenv, sizeof(kenv)) > 0 && kenv[0] == '1') {
        return false;
    }
    return g_deg_enabled.load(std::memory_order_acquire);
}

static inline uint16_t deg_get_live_effective_year() {
    uint16_t cal_yr = 0u;
    uint16_t doy    = 181u;
    if (g_in_fm2006_host) {
        cal_yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        doy    = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    }
    return deg_effective_year_with_override_pure(cal_yr, doy, era_start_year(), g_era_gfx_row_year_override);
}

static void deg_ensure_built_live() {
    AcquireSRWLockShared(&g_deg_srw);
    if (g_deg_index.loaded) {
        ReleaseSRWLockShared(&g_deg_srw);
        return;
    }
    ReleaseSRWLockShared(&g_deg_srw);

    AcquireSRWLockExclusive(&g_deg_srw);
    if (!g_deg_index.loaded) {
        deg_load_ini_config();
        wchar_t root_w[MAX_PATH * 2] = {};
        if (g_era_exe_dir_w[0]) {
            _snwprintf(root_w, MAX_PATH * 2 - 1u, L"%ls\\data\\graphics\\era_overrides", g_era_exe_dir_w);
            DWORD t0 = GetTickCount();
            deg_index_load_root(&g_deg_index, root_w);
            uint32_t t1_icons = 0u;
            for (uint32_t i = 0u; i < g_deg_index.rule_count && g_deg_index.rules; ++i) {
                const DegRule& r = g_deg_index.rules[i];
                if (!r.is_modern && (r.alt_icon_off != 0u || r.slot == DEG_SLOT_ICON || r.slot == DEG_SLOT_FED_ICON)) {
                    ++t1_icons;
                }
            }
            log_newgame_diag("DYNAMIC_ERA_GRAPHICS: enabled=%d hist_icons=%d tier1_rules=%u(icons=%u) cutoffs=%d tier2_packs=%d tier2_entries=%u (%ums)",
                             deg_is_enabled() ? 1 : 0,
                             g_deg_history_row_icons.load(std::memory_order_acquire) ? 1 : 0,
                             static_cast<unsigned>(g_deg_index.rule_count),
                             static_cast<unsigned>(t1_icons),
                             g_deg_index.cutoff_count,
                             g_deg_index.pack_count,
                             static_cast<unsigned>(g_deg_index.total_tier2_entries),
                             static_cast<unsigned>(GetTickCount() - t0));
        } else {
            g_deg_index.loaded = true;
        }
    }
    ReleaseSRWLockExclusive(&g_deg_srw);
}

static void deg_shutdown() {
    AcquireSRWLockExclusive(&g_deg_srw);
    deg_index_free(&g_deg_index);
    ReleaseSRWLockExclusive(&g_deg_srw);
}

// Gate static 1999_00/overlay_map.tsv logos & kits in long retro saves when Dynamic Era Graphics is ON
// so 1999 crests/kits don't freeze into 2008-2026+ after season rollovers!
static inline bool deg_allow_static_overlay_pure(bool deg_on, uint16_t eff_year,
                                                 DegCategory cat) {
    if (!deg_on || cat == DEG_CAT_NONE) return true;
    if (cat == DEG_CAT_KIT) return (eff_year <= 2004u);
    if (cat == DEG_CAT_PERSON) return true; // portraits handled by dedicated era face pipeline
    return (eff_year <= 2007u);
}

static bool deg_register_and_build_out_rel_live(const char* rel_utf8, wchar_t* out_rel, size_t out_cap) {
    if (!rel_utf8 || !rel_utf8[0] || !out_rel || out_cap < 64u) return false;
    wchar_t rel_w[260] = {};
    if (MultiByteToWideChar(CP_UTF8, 0, rel_utf8, -1, rel_w, 260) <= 0) return false;
    int n = _snwprintf(out_rel, out_cap - 1u, L"era_overrides/%ls", rel_w);
    if (n <= 0 || static_cast<size_t>(n) >= out_cap - 1u) return false;
    out_rel[out_cap - 1u] = L'\0';
    if (g_in_fm2006_host) {
        wchar_t full_key[300] = {};
        _snwprintf(full_key, 299u, L"graphics/%ls", out_rel);
        EraRegFaceCtx ctx{ full_key, false };
        run_guarded_call(&era_register_retro_face_node_inner, &ctx);
        if (!ctx.ok) return false;
    }
    g_deg_override_hits.fetch_add(1u, std::memory_order_relaxed);
    return true;
}

// Dynamic Era Portrait resolver (called BEFORE era_face_prepare_override_rel_live).
// Supports remapped historical regens (resolves effective_puid = remapped ? remapped : raw_uid),
// as well as 18xxxxxxxx -> raw UID alias lookup!
static bool deg_prepare_person_override_rel_live(const wchar_t* in_path, size_t in_len,
                                                 wchar_t* out_rel, size_t out_cap,
                                                 bool* out_force_modern,
                                                 int32_t* out_remapped_uid) {
    if (out_force_modern) *out_force_modern = false;
    if (out_remapped_uid) *out_remapped_uid = 0;
    if (!deg_is_enabled() || !out_rel || out_cap < 64u) return false;

    DegCategory cat = DEG_CAT_NONE;
    int32_t     uid = 0;
    DegSlot     slot = DEG_SLOT_ANY;
    if (!deg_parse_gfx_path_pure(in_path, in_len, &cat, &uid, &slot) || cat != DEG_CAT_PERSON) {
        return false;
    }
    int32_t remapped = era_face_remap_lookup(uid);
    if (out_remapped_uid) *out_remapped_uid = remapped;
    int32_t eff_uid = (remapped > 0) ? remapped : uid;

    deg_ensure_built_live();
    uint16_t eff_yr = deg_get_live_effective_year();

    char rel_utf8[260] = {};
    DegResolveStatus st = DEG_RES_MISS;
    AcquireSRWLockShared(&g_deg_srw);
    st = deg_index_resolve(&g_deg_index, DEG_CAT_PERSON, eff_uid, DEG_SLOT_PORTRAIT, eff_yr, rel_utf8, sizeof(rel_utf8));
    if (st == DEG_RES_MISS && eff_uid >= 1800000000 && eff_uid < 1900000000) {
        st = deg_index_resolve(&g_deg_index, DEG_CAT_PERSON, eff_uid - 1800000000, DEG_SLOT_PORTRAIT, eff_yr, rel_utf8, sizeof(rel_utf8));
    }
    ReleaseSRWLockShared(&g_deg_srw);

    if (st == DEG_RES_FORCE_MODERN) {
        if (out_force_modern) *out_force_modern = true;
        g_deg_modern_forces.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    if (st != DEG_RES_OVERRIDE || !rel_utf8[0]) return false;
    return deg_register_and_build_out_rel_live(rel_utf8, out_rel, out_cap);
}

// Dynamic Era Logos, Flags & Kits resolver (called BEFORE static overlay_map.tsv & base Megapack).
static bool deg_prepare_override_rel_live(const wchar_t* in_path, size_t in_len,
                                          wchar_t* out_rel, size_t out_cap,
                                          bool* out_force_modern) {
    if (out_force_modern) *out_force_modern = false;
    if (!deg_is_enabled() || !out_rel || out_cap < 64u) return false;

    DegCategory cat = DEG_CAT_NONE;
    int32_t     uid = 0;
    DegSlot     slot = DEG_SLOT_ANY;
    if (!deg_parse_gfx_path_pure(in_path, in_len, &cat, &uid, &slot)) return false;
    if (cat == DEG_CAT_PERSON) return false; // handled by deg_prepare_person_override_rel_live

    deg_ensure_built_live();
    uint16_t eff_yr = deg_get_live_effective_year();

    char rel_utf8[260] = {};
    DegResolveStatus st = DEG_RES_MISS;
    AcquireSRWLockShared(&g_deg_srw);
    st = deg_index_resolve(&g_deg_index, cat, uid, slot, eff_yr, rel_utf8, sizeof(rel_utf8));
    if (st == DEG_RES_MISS && cat == DEG_CAT_NATION_FED) {
        DegSlot club_slot = (slot == DEG_SLOT_FED_ICON) ? DEG_SLOT_ICON : DEG_SLOT_LOGO;
        st = deg_index_resolve(&g_deg_index, DEG_CAT_CLUB, uid, club_slot, eff_yr, rel_utf8, sizeof(rel_utf8));
    }
    ReleaseSRWLockShared(&g_deg_srw);

    bool reg_ok = false;
    if (st == DEG_RES_FORCE_MODERN) {
        if (out_force_modern) *out_force_modern = true;
        g_deg_modern_forces.fetch_add(1u, std::memory_order_relaxed);
    } else if (st == DEG_RES_OVERRIDE && rel_utf8[0]) {
        reg_ok = deg_register_and_build_out_rel_live(rel_utf8, out_rel, out_cap);
    }
    return reg_ok;
}

// Direct history-row icon path baker (called from Module 5 attach_icon_to_button & DEG attacher):
// When inside a history table (g_era_gfx_row_year_override >= 1900), resolves Tier 1/Tier 2
// "era_overrides/..." ONCE at button-creation time and passes it DIRECTLY to GRAPHIC_APPEARANCE::ctor
// (0x00CEB690), making it impossible for historical club/comp rows (Juventus 1139, Inter 1135, etc.)
// to ever fall back to modern "pictures/club/<uid>/icon" on lazy draw, scroll, or cache flush!
static bool deg_resolve_hist_icon_path_live(const char* res_path, char* out_path, size_t out_cap) {
    if (!res_path || !res_path[0] || !out_path || out_cap < 40u) return false;
    if (!deg_is_enabled() || g_era_gfx_row_year_override < 1900) return false;

    wchar_t in_w[256] = {};
    int wlen = MultiByteToWideChar(CP_UTF8, 0, res_path, -1, in_w, 256);
    if (wlen <= 1) return false;

    wchar_t era_rel[256] = {};
    bool force_modern = false;
    if (!deg_prepare_override_rel_live(in_w, static_cast<size_t>(wlen - 1), era_rel, 256u, &force_modern)) {
        return false;
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, era_rel, -1, out_path, static_cast<int>(out_cap), nullptr, nullptr);
    if (n <= 1) {
        out_path[0] = '\0';
        return false;
    }
    return true;
}

// =============================================================================
// 5. Deterministic SIOS::resolve_map (0x00CAE5D0) — Eliminates 50/50 RANDOM_INT
// =============================================================================
// Vanilla FM 2006 SIOS::resolve_map (0x00CAE590) calls RANDOM_INT(0, N-1) at
// 0x00CAE5D9 whenever N > 1 config.xml entries map to the same target key,
// causing stock 2005 shields to randomly flash alongside modern Megapack logos.
// This patch replaces ONLY the cold N > 1 branch (0x00CAE5D0..0x00CAE5DF, 16B)
// with a deterministic priority picker (zero overhead when N <= 1):
//   30 = Modern / user regional Megapack (pictures/logos/europe|africa|asia|...|others|1-team, kits/1..9)
//   20 = Generic / user custom pack
//   10 = Vanilla stock FM 2006 pack (pictures/logos/clubs|comps/, pictures/kits/clubs/)
//    0 = Unintended retro leak (graphics_eras/, era_overrides/, _era_overlay/)
// Ties break deterministically to the LAST candidate (idx = highest matching i).
static constexpr uintptr_t VA_DEG_RESOLVE_MAP_RAND = 0x00CAE5D0u;
static bool                  g_deg_det_map_installed = false;
static std::atomic<uint32_t> g_deg_det_map_picks{ 0u };

static inline int deg_score_map_candidate_pure(const wchar_t* path, size_t len) {
    if (!path || len == 0u) return 15;
    char low[320];
    size_t o = 0u;
    for (size_t i = 0u; i < len && o + 1u < sizeof(low); ++i) {
        wchar_t wc = path[i];
        char c = (wc < 0x80u) ? static_cast<char>(wc) : '_';
        if (c == '\\') c = '/';
        else if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        low[o++] = c;
    }
    low[o] = '\0';

    // Priority 0: never accidentally pick leaked retro/era folder as modern default
    if (strstr(low, "graphics_eras/") != nullptr ||
        strstr(low, "era_overrides/") != nullptr ||
        strstr(low, "_era_overlay/")  != nullptr) {
        return 0;
    }
    // Priority 30: modern Megapack / TCM24 / regional folder layout
    if (strstr(low, "pictures/logos/europe/")        != nullptr ||
        strstr(low, "pictures/logos/africa/")        != nullptr ||
        strstr(low, "pictures/logos/asia/")          != nullptr ||
        strstr(low, "pictures/logos/north america/") != nullptr ||
        strstr(low, "pictures/logos/south america/") != nullptr ||
        strstr(low, "pictures/logos/oceania/")       != nullptr ||
        strstr(low, "pictures/logos/others/")        != nullptr ||
        strstr(low, "pictures/logos/1-team/")        != nullptr ||
        strstr(low, "pictures/kits/1/")              != nullptr ||
        strstr(low, "pictures/kits/2/")              != nullptr ||
        strstr(low, "pictures/kits/3/")              != nullptr ||
        strstr(low, "pictures/kits/4/")              != nullptr ||
        strstr(low, "pictures/kits/5/")              != nullptr) {
        return 30;
    }
    // Priority 10: stock FM 2006 2005/06 logos/kits layout
    if (strstr(low, "pictures/logos/clubs/") != nullptr ||
        strstr(low, "pictures/logos/comps/") != nullptr ||
        strstr(low, "pictures/kits/clubs/")  != nullptr) {
        return 10;
    }
    return 20;
}

static inline int deg_pick_best_map_idx_pure(const wchar_t* const* paths, const size_t* lens, int count) {
    if (!paths || !lens || count <= 1) return 0;
    int best_idx = 0;
    int best_sc  = -1;
    for (int i = 0; i < count; ++i) {
        int sc = deg_score_map_candidate_pure(paths[i], lens[i]);
        if (sc >= best_sc) { // deterministic tie-break: last override wins
            best_sc  = sc;
            best_idx = i;
        }
    }
    return best_idx;
}

#pragma pack(push, 1)
struct DegSiStrData {
    uint16_t       ref_cnt;
    uint16_t       pool_idx;
    uint16_t       len;
    uint16_t       cap;
    const wchar_t* wbuf;
};
#pragma pack(pop)

struct DegPickMapCtx {
    void*   maps_arr;
    int32_t chosen_idx;
};

static void __cdecl deg_pick_map_entry_inner(void* raw) {
    auto* ctx = reinterpret_cast<DegPickMapCtx*>(raw);
    ctx->chosen_idx = 0;
    if (!ctx->maps_arr || !is_plausible_ptr(ctx->maps_arr)) return;
    int16_t count = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(ctx->maps_arr) + 8u);
    if (count <= 1) return;
    if (count > 64) count = 64;

    void* const* vt = *reinterpret_cast<void* const* const*>(ctx->maps_arr);
    if (!is_plausible_ptr(const_cast<void**>(vt))) return;
    using GetAtFn  = void*     (__thiscall*)(void*, int32_t);
    using VarSymFn = uint32_t* (__thiscall*)(void*, uint32_t*);
    auto fn_get_at = reinterpret_cast<GetAtFn>(vt[0x28 / 4]);
    auto fn_as_sym = reinterpret_cast<VarSymFn>(0x00C72830u);
    if (!fn_get_at) return;

    const wchar_t* paths[64] = {};
    size_t         lens[64]  = {};
    for (int i = 0; i < count; ++i) {
        void* varp = fn_get_at(ctx->maps_arr, i);
        if (!varp || !is_plausible_ptr(varp)) continue;
        uint32_t sym_ptr = 0u;
        fn_as_sym(varp, &sym_ptr);
        if (!sym_ptr || !is_plausible_ptr(reinterpret_cast<void*>(static_cast<uintptr_t>(sym_ptr)))) continue;
        const uint8_t* node = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(sym_ptr));
        const DegSiStrData* sd = *reinterpret_cast<const DegSiStrData* const*>(node + 8u);
        if (!sd || !is_plausible_ptr(const_cast<DegSiStrData*>(sd))) continue;
        if (sd->len > 0u && sd->len <= 320u && is_plausible_ptr(const_cast<wchar_t*>(sd->wbuf))) {
            paths[i] = sd->wbuf;
            lens[i]  = sd->len;
        }
    }
    ctx->chosen_idx = deg_pick_best_map_idx_pure(paths, lens, count);
}

static int32_t __cdecl deg_pick_map_entry_live(void* maps_arr) {
    DegPickMapCtx ctx{ maps_arr, 0 };
    run_guarded_call(&deg_pick_map_entry_inner, &ctx);
    g_deg_det_map_picks.fetch_add(1u, std::memory_order_relaxed);
    return ctx.chosen_idx;
}

static void install_deg_deterministic_map_hook() {
    if (!g_in_fm2006_host || g_deg_det_map_installed) return;
    // Exact 16B signature at 0x00CAE5D0..0x00CAE5DF inside SIOS::resolve_map:
    //   movsx ecx, ax; push ecx; mov ecx, 0x014EC000; call 0x00C4E1F0; jmp +2
    static const uint8_t kOrig[16] = {
        0x0F, 0xBF, 0xC8, 0x51,
        0xB9, 0x00, 0xC0, 0x4E, 0x01,
        0xE8, 0x12, 0xFC, 0xF9, 0xFF,
        0xEB, 0x02
    };
    if (!verify_bytes(VA_DEG_RESOLVE_MAP_RAND, kOrig, sizeof(kOrig))) {
        log_newgame_diag("DYNAMIC_ERA_GRAPHICS: deterministic resolve_map sig mismatch @ 0x00CAE5D0");
        return;
    }
    uint8_t patch[16];
    patch[0] = 0x56; // push esi (maps_arr)
    patch[1] = 0xE8; // call deg_pick_map_entry_live
    int32_t rel = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&deg_pick_map_entry_live) - (VA_DEG_RESOLVE_MAP_RAND + 6u));
    memcpy(patch + 2, &rel, 4u);
    patch[6] = 0x83; patch[7] = 0xC4; patch[8] = 0x04; // add esp, 4
    patch[9] = 0xEB; patch[10] = 0x07;                 // jmp 0x00CAE5E2 (skip 5x NOP + 2B xor eax,eax)
    for (int i = 11; i < 16; ++i) patch[i] = 0x90;

    DWORD old = 0;
    if (VirtualProtect(reinterpret_cast<void*>(VA_DEG_RESOLVE_MAP_RAND), sizeof(patch), PAGE_EXECUTE_READWRITE, &old)) {
        memcpy(reinterpret_cast<void*>(VA_DEG_RESOLVE_MAP_RAND), patch, sizeof(patch));
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(VA_DEG_RESOLVE_MAP_RAND), sizeof(patch));
        VirtualProtect(reinterpret_cast<void*>(VA_DEG_RESOLVE_MAP_RAND), sizeof(patch), old, &old);
        g_deg_det_map_installed = true;
        log_newgame_diag("DYNAMIC_ERA_GRAPHICS: deterministic SIOS::resolve_map @ 0x00CAE5D0 installed (0% 50/50 coin-flip on N>1 maps)");
    }
}

// =============================================================================
// 6. Per-Row Historical Logos (History Tables) + Lazy GA Year Map + July 1 Flush
// =============================================================================
//   * Zero heap allocations (fixed static open-addressed tables, SRWLOCK-guarded).
//   * Zero GDI leaks (dGDI = +0): native CLIENT_OBJECT_BUTTON::dtor frees [btn+0xE0],
//     native flush_all_appearance_images (0x00CEB630) & PICTURE_WIDGET::release (0x00CABBC0)
//     release old bitmaps cleanly before redraw on July 1 season rollover.

static constexpr uint32_t DEG_GA_MAP_CAP  = 2048u;
static constexpr uint32_t DEG_GA_MAP_MASK = DEG_GA_MAP_CAP - 1u;

struct DegGaYearEntry {
    uintptr_t ptr;
    uint16_t  year;
    uint16_t  pad;
};

struct DegGaYearMap {
    DegGaYearEntry entries[DEG_GA_MAP_CAP];
    uint32_t       count;
};

static inline void deg_ga_year_map_put_pure(DegGaYearMap* m, uintptr_t ptr, uint16_t yr) {
    if (!m || !ptr || yr < 1900u || yr > 2150u) return;
    uint32_t i = deg_hash_u64(ptr) & DEG_GA_MAP_MASK;
    for (uint32_t step = 0u; step < DEG_GA_MAP_CAP; ++step) {
        if (m->entries[i].ptr == ptr) {
            m->entries[i].year = yr;
            return;
        }
        if (m->entries[i].ptr == 0u) {
            if (m->count >= (DEG_GA_MAP_CAP * 3u) / 4u) return; // stay bounded O(1)
            m->entries[i].ptr  = ptr;
            m->entries[i].year = yr;
            ++m->count;
            return;
        }
        i = (i + 1u) & DEG_GA_MAP_MASK;
    }
}

static inline uint16_t deg_ga_year_map_get_pure(const DegGaYearMap* m, uintptr_t ptr) {
    if (!m || !ptr || m->count == 0u) return 0u;
    uint32_t i = deg_hash_u64(ptr) & DEG_GA_MAP_MASK;
    for (uint32_t step = 0u; step < DEG_GA_MAP_CAP; ++step) {
        if (m->entries[i].ptr == 0u) return 0u;
        if (m->entries[i].ptr == ptr) return m->entries[i].year;
        i = (i + 1u) & DEG_GA_MAP_MASK;
    }
    return 0u;
}

static inline bool deg_ga_year_map_erase_pure(DegGaYearMap* m, uintptr_t ptr) {
    if (!m || !ptr || m->count == 0u) return false;
    uint32_t i = deg_hash_u64(ptr) & DEG_GA_MAP_MASK;
    uint32_t found = DEG_GA_MAP_CAP;
    for (uint32_t step = 0u; step < DEG_GA_MAP_CAP; ++step) {
        if (m->entries[i].ptr == 0u) return false;
        if (m->entries[i].ptr == ptr) { found = i; break; }
        i = (i + 1u) & DEG_GA_MAP_MASK;
    }
    if (found == DEG_GA_MAP_CAP) return false;

    m->entries[found] = {};
    --m->count;
    // Backward-shift deletion: zero tombstones, constant O(1) probe length forever.
    uint32_t hole = found;
    uint32_t cur  = (found + 1u) & DEG_GA_MAP_MASK;
    while (m->entries[cur].ptr != 0u) {
        uint32_t home = deg_hash_u64(m->entries[cur].ptr) & DEG_GA_MAP_MASK;
        bool can_move = (cur > hole) ? (home <= hole || home > cur)
                                     : (home <= hole && home > cur);
        if (can_move) {
            m->entries[hole] = m->entries[cur];
            m->entries[cur]  = {};
            hole = cur;
        }
        cur = (cur + 1u) & DEG_GA_MAP_MASK;
    }
    return true;
}

static DegGaYearMap g_deg_ga_year_map = {};
static SRWLOCK      g_deg_ga_srw      = SRWLOCK_INIT;

static inline void deg_ga_year_put_live(void* ga, int yr) {
    if (!ga || yr < 1900 || yr > 2150) return;
    AcquireSRWLockExclusive(&g_deg_ga_srw);
    deg_ga_year_map_put_pure(&g_deg_ga_year_map, reinterpret_cast<uintptr_t>(ga), static_cast<uint16_t>(yr));
    ReleaseSRWLockExclusive(&g_deg_ga_srw);
}

static inline uint16_t deg_ga_year_get_live(void* ga) {
    if (!ga) return 0u;
    AcquireSRWLockShared(&g_deg_ga_srw);
    uint16_t yr = deg_ga_year_map_get_pure(&g_deg_ga_year_map, reinterpret_cast<uintptr_t>(ga));
    ReleaseSRWLockShared(&g_deg_ga_srw);
    return yr;
}

static inline void deg_ga_year_erase_live(void* ga) {
    if (!ga) return;
    AcquireSRWLockExclusive(&g_deg_ga_srw);
    deg_ga_year_map_erase_pure(&g_deg_ga_year_map, reinterpret_cast<uintptr_t>(ga));
    ReleaseSRWLockExclusive(&g_deg_ga_srw);
}

// --- Epoch-Based July 1 / Era-Switch Cache Flush (Zero-Stick Kits, Logos, Flags, Faces) ---
static constexpr uint32_t DEG_PW_EPOCH_CAP  = 1024u;
static constexpr uint32_t DEG_PW_EPOCH_MASK = DEG_PW_EPOCH_CAP - 1u;

struct DegPwEpochSlot {
    uintptr_t ptr;
    uint32_t  epoch;
};

static DegPwEpochSlot        g_deg_pw_epochs[DEG_PW_EPOCH_CAP] = {};
static SRWLOCK               g_deg_pw_srw       = SRWLOCK_INIT;
static std::atomic<uint32_t> g_deg_era_epoch{ 1u };
static std::atomic<uint16_t> g_deg_last_eff_yr{ 0u };
static std::atomic<uint32_t> g_deg_rollover_flushes{ 0u };
static std::atomic<uint32_t> g_deg_hist_icons_attached{ 0u };

static inline bool deg_should_bump_epoch_pure(uint16_t prev_eff_yr, uint16_t cur_eff_yr) {
    return (prev_eff_yr >= 1900u && cur_eff_yr >= 1900u && prev_eff_yr != cur_eff_yr);
}

static void __cdecl deg_flush_all_ga_inner(void* /*unused*/) {
    using FlushGaFn = void (__cdecl*)();
    reinterpret_cast<FlushGaFn>(0x00CEB630u)();
}

static void deg_flush_graphics_cache_live(const char* reason, uint16_t prev_yr, uint16_t new_yr) {
    if (!g_in_fm2006_host || !deg_is_enabled()) return;
    uint32_t ep = g_deg_era_epoch.fetch_add(1u, std::memory_order_acq_rel) + 1u;
    g_deg_rollover_flushes.fetch_add(1u, std::memory_order_relaxed);
    run_guarded_call(&deg_flush_all_ga_inner, nullptr);
    log_newgame_diag("DYNAMIC_ERA_GRAPHICS: cache flushed (%s %u -> %u, epoch=%u, dGDI=+0)",
                     reason ? reason : "rollover",
                     static_cast<unsigned>(prev_yr), static_cast<unsigned>(new_yr),
                     static_cast<unsigned>(ep));
}

static void deg_check_year_rollover_live() {
    if (!g_in_fm2006_host || !deg_is_enabled()) return;
    uint16_t cal_yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
    uint16_t doy    = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    if (cal_yr < 1990u || cal_yr > 2150u || doy > 366u) return;
    uint16_t eff_yr = deg_effective_game_year_pure(cal_yr, doy, era_start_year());
    uint16_t prev   = g_deg_last_eff_yr.load(std::memory_order_acquire);
    if (prev == eff_yr) return;
    g_deg_last_eff_yr.store(eff_yr, std::memory_order_release);
    if (deg_should_bump_epoch_pure(prev, eff_yr)) {
        deg_flush_graphics_cache_live("july1_rollover", prev, eff_yr);
    }
}

static void deg_on_era_or_save_reload_live() {
    uint16_t prev = g_deg_last_eff_yr.exchange(0u, std::memory_order_acq_rel);
    AcquireSRWLockExclusive(&g_deg_ga_srw);
    memset(&g_deg_ga_year_map, 0, sizeof(g_deg_ga_year_map));
    ReleaseSRWLockExclusive(&g_deg_ga_srw);
    if (g_in_fm2006_host && deg_is_enabled()) {
        deg_flush_graphics_cache_live("era_or_save_reload", prev, era_start_year());
    }
}

// --- PICTURE_WIDGET::set_file (0x00C9BCA0) Anti-Stick Epoch Hook ---
using DegPwSetFileFn = void (__thiscall*)(void* self, const void* si_str_path);
static DegPwSetFileFn g_orig_deg_pw_set_file = nullptr;

static void __cdecl deg_pw_release_and_inval_inner(void* raw) {
    uint8_t* self = reinterpret_cast<uint8_t*>(raw);
    if (!self || !is_plausible_ptr(self)) return;
    using ReleaseImgFn = void (__thiscall*)(void*);
    using InvalidateFn = void (__thiscall*)(void*);
    reinterpret_cast<ReleaseImgFn>(0x00CABBC0u)(self + 0x58u);
    void* const* vt = *reinterpret_cast<void* const* const*>(self);
    if (vt && is_plausible_ptr(const_cast<void**>(vt))) {
        uintptr_t fn_inval = reinterpret_cast<uintptr_t>(vt[0x58 / 4]);
        if (fn_inval >= 0x00401000u && fn_inval < 0x01400000u) {
            reinterpret_cast<InvalidateFn>(fn_inval)(self);
        }
    }
}

static void __fastcall hook_deg_pw_set_file(void* self, void* /*edx*/, const void* si_str_path) {
    g_orig_deg_pw_set_file(self, si_str_path);
    if (!self || !deg_is_enabled()) return;
    uint32_t cur_ep = g_deg_era_epoch.load(std::memory_order_acquire);
    if (cur_ep <= 1u) return; // fast path: zero lock overhead before any July 1 / era rollover!

    uintptr_t pkey = reinterpret_cast<uintptr_t>(self);
    uint32_t  slot = deg_hash_u64(pkey) & DEG_PW_EPOCH_MASK;
    bool need_flush = false;
    AcquireSRWLockExclusive(&g_deg_pw_srw);
    if (g_deg_pw_epochs[slot].ptr != pkey || g_deg_pw_epochs[slot].epoch != cur_ep) {
        g_deg_pw_epochs[slot].ptr   = pkey;
        g_deg_pw_epochs[slot].epoch = cur_ep;
        need_flush = true;
    }
    ReleaseSRWLockExclusive(&g_deg_pw_srw);

    if (need_flush) {
        run_guarded_call(&deg_pw_release_and_inval_inner, self);
    }
}

// --- GRAPHIC_APPEARANCE Lifecycle Hooks (0x00CEB690 / 0x00CEB770 / 0x00CEBD60) ---
using DegGaCtorFn   = void* (__thiscall*)(void* self, const void* si_str, uint8_t a2, uint8_t a3, uint8_t a4);
using DegGaDtorFn   = void  (__thiscall*)(void* self);
using DegGaEnsureFn = void  (__thiscall*)(void* self);

static DegGaCtorFn   g_orig_deg_ga_ctor          = nullptr;
static DegGaDtorFn   g_orig_deg_ga_dtor          = nullptr;
static DegGaEnsureFn g_orig_deg_ga_ensure_loaded = nullptr;

static void* __fastcall hook_deg_ga_ctor(void* self, void* /*edx*/, const void* si_str,
                                         uint8_t a2, uint8_t a3, uint8_t a4) {
    void* ret = g_orig_deg_ga_ctor(self, si_str, a2, a3, a4);
    int yr = g_era_gfx_row_year_override;
    if (yr >= 1900 && yr <= 2150 && self) {
        deg_ga_year_put_live(self, yr);
    }
    return ret;
}

static void __fastcall hook_deg_ga_dtor(void* self, void* /*edx*/) {
    if (self && g_deg_ga_year_map.count > 0u) {
        deg_ga_year_erase_live(self);
    }
    g_orig_deg_ga_dtor(self);
}

static void __fastcall hook_deg_ga_ensure_loaded(void* self, void* /*edx*/) {
    // Hot path: already loaded ([self + 0x22C] != 0) -> zero lock overhead!
    if (!self || reinterpret_cast<const uint8_t*>(self)[0x22Cu] != 0u || g_deg_ga_year_map.count == 0u) {
        g_orig_deg_ga_ensure_loaded(self);
        return;
    }
    uint16_t saved_yr = deg_ga_year_get_live(self);
    if (saved_yr >= 1900u && saved_yr <= 2150u) {
        DegRowYearScope scope(static_cast<int>(saved_yr));
        g_orig_deg_ga_ensure_loaded(self);
        return;
    }
    g_orig_deg_ga_ensure_loaded(self);
}

// --- Native History Row Icon Attacher (COMP_BUTTON::set_comp & TEAM_BUTTON::set_team) ---
// Strictly active ONLY when g_era_gfx_row_year_override >= 1900 (inside history tables!).
// Native CLIENT_OBJECT_BUTTON::dtor (0x00CB7769) automatically frees [btn+0xE0] -> dGDI=+0.
struct DegAttachIconCtx {
    void*       btn;
    const char* path_ascii;
};

static void __cdecl deg_attach_button_icon_inner(void* raw) {
    auto* ctx = reinterpret_cast<DegAttachIconCtx*>(raw);
    if (!ctx || !ctx->btn || !ctx->path_ascii || !is_plausible_ptr(ctx->btn)) return;
    uint8_t* b = reinterpret_cast<uint8_t*>(ctx->btn);
    if (*reinterpret_cast<void* const*>(b + 0xE0u) != nullptr) return; // already has icon

    using SiStrCtorA = void*   (__thiscall*)(void*, const char*);
    using SiStrDtor  = void    (__thiscall*)(void*);
    using SymFromStr = void*   (__thiscall*)(void**, const void*);
    using HasPicFn   = uint8_t (__cdecl*)(const void* const*);
    using OpNewFn    = void*   (__cdecl*)(size_t);
    using GaCtorFn   = void*   (__thiscall*)(void*, const void*, uint8_t, uint8_t, uint8_t);

    char baked_path[260] = {};
    const char* eff_path = ctx->path_ascii;
    if (deg_resolve_hist_icon_path_live(ctx->path_ascii, baked_path, sizeof(baked_path))) {
        eff_path = baked_path;
    }

    uint8_t sbuf[32] = {};
    reinterpret_cast<SiStrCtorA>(VA_FM_STR_CTOR_CSTR)(sbuf, eff_path);

    void* sym_handle = nullptr;
    reinterpret_cast<SymFromStr>(VA_INTERN_STR)(&sym_handle, sbuf);
    uint8_t has = reinterpret_cast<HasPicFn>(0x00CAE6E0u)(&sym_handle);
    if (has) {
        void* ga = reinterpret_cast<OpNewFn>(0x00C4E070u)(0x238u);
        if (ga) {
            // Exact NATION_BUTTON::set_nation (0x00610CBE) flags: (0, 1, 1)
            reinterpret_cast<GaCtorFn>(0x00CEB690u)(ga, sbuf, 0u, 1u, 1u);
            *reinterpret_cast<void**>(b + 0xE0u)    = ga;
            *reinterpret_cast<uint8_t*>(b + 0xC8u)  = 1u;    // m_has_icon = true
            *reinterpret_cast<uint32_t*>(b + 0xC4u) = 0x44u; // centre_y | left (auto-indents text!)
            g_deg_hist_icons_attached.fetch_add(1u, std::memory_order_relaxed);
        }
    }
    reinterpret_cast<SiStrDtor>(VA_FM_STR_DTOR)(sbuf);
}

using DegCompSetFn = void (__thiscall*)(void* btn, void* comp, void* fmt_str);
using DegTeamSetFn = void (__thiscall*)(void* btn, void* team, void* fmt_str, void* a3, uint32_t a4);

static DegCompSetFn g_orig_deg_comp_set = nullptr;
static DegTeamSetFn g_orig_deg_team_set = nullptr;

static void __fastcall hook_deg_comp_set(void* btn, void* /*edx*/, void* comp, void* fmt_str) {
    g_orig_deg_comp_set(btn, comp, fmt_str);
    if (g_era_gfx_row_year_override < 1900 || !btn || !comp ||
        !deg_is_enabled() || !g_deg_history_row_icons.load(std::memory_order_acquire)) {
        return;
    }
    if (!is_plausible_ptr(btn) || !is_plausible_ptr(comp)) return;
    if (*reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(btn) + 0xE0u) != nullptr) return;
    int32_t uid = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x14u);
    if (uid <= 0) return;
    char path[64] = {};
    _snprintf(path, sizeof(path) - 1u, "pictures/comp/%d/icon", static_cast<int>(uid));
    DegAttachIconCtx ctx{ btn, path };
    run_guarded_call(&deg_attach_button_icon_inner, &ctx);
}

static void __fastcall hook_deg_team_set(void* btn, void* /*edx*/, void* team, void* fmt_str,
                                         void* a3, uint32_t a4) {
    g_orig_deg_team_set(btn, team, fmt_str, a3, a4);
    if (g_era_gfx_row_year_override < 1900 || !btn || !team ||
        !deg_is_enabled() || !g_deg_history_row_icons.load(std::memory_order_acquire)) {
        return;
    }
    if (!is_plausible_ptr(btn) || !is_plausible_ptr(team)) return;
    if (*reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(btn) + 0xE0u) != nullptr) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    uint8_t tkind = tb[0x40u]; // 0 = club team ([team+0x38]=CLUB*), 1 = national team ([team+0x38]=NATION*)
    void* owner = *reinterpret_cast<void* const*>(tb + 0x38u);
    if (!owner || !is_plausible_ptr(owner)) return;
    int32_t uid = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(owner) + 0x14u);
    if (uid <= 0) return;
    char path[64] = {};
    if (tkind == 0u) {
        _snprintf(path, sizeof(path) - 1u, "pictures/club/%d/icon", static_cast<int>(uid));
    } else if (tkind == 1u) {
        _snprintf(path, sizeof(path) - 1u, "pictures/nation/%d/icon", static_cast<int>(uid));
    } else {
        return;
    }
    DegAttachIconCtx ctx{ btn, path };
    run_guarded_call(&deg_attach_button_icon_inner, &ctx);
}

// --- History Table Outer RAII Guards & Inner Row-Year Call Wrappers ---
using DegPhcaBuildFn = void (__thiscall*)(void* self, void* arg0);
using DegHptbBuildFn = void (__thiscall*)(void* self);
using DegPhacBuildFn = void (__thiscall*)(void* self, void* arg0);

static DegPhcaBuildFn g_orig_deg_phca_build = nullptr;
static DegHptbBuildFn g_orig_deg_hptb_build = nullptr;
static DegPhacBuildFn g_orig_deg_phac_build = nullptr;

static void __fastcall hook_deg_phca_build(void* self, void* /*edx*/, void* arg0) {
    DegRowYearScope guard(0);
    g_orig_deg_phca_build(self, arg0);
}

static void __fastcall hook_deg_hptb_build(void* self, void* /*edx*/) {
    DegRowYearScope guard(0);
    g_orig_deg_hptb_build(self);
}

static void __fastcall hook_deg_phac_build(void* self, void* /*edx*/, void* arg0) {
    DegRowYearScope guard(0);
    g_orig_deg_phac_build(self, arg0);
}

// Inner 5-byte call wrapper in phca @ 0x00502D04 (call 0x00AB1920, __thiscall, ret 4).
// arg0 = entry + 4, so *(int16_t*)(arg0 + 0x08) == entry->season_start_year ([entry + 0x0C]).
static void* __fastcall deg_phca_row_year_call(void* self, void* /*edx*/, void* arg0) {
    int yr = 0;
    if (arg0 && is_plausible_ptr(arg0)) {
        int16_t y16 = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(arg0) + 0x08u);
        if (y16 >= 1900 && y16 <= 2150) yr = static_cast<int>(y16);
    }
    g_era_gfx_row_year_override = yr;
    using OrigFn = void* (__thiscall*)(void*, void*);
    return reinterpret_cast<OrigFn>(0x00AB1920u)(self, arg0);
}

// Inner 5-byte call wrapper in hptb @ 0x007FED10 (call 0x00C55DE0, __thiscall, ret 0x0C).
// Stack args: (token_idx, row_year, fmt_ctx) -> row_year is arg2!
static void* __fastcall deg_hptb_row_year_call(void* self, void* /*edx*/,
                                               int32_t token_idx, int32_t row_year, void* fmt_ctx) {
    g_era_gfx_row_year_override = (row_year >= 1900 && row_year <= 2150) ? row_year : 0;
    using OrigFn = void* (__thiscall*)(void*, int32_t, int32_t, void*);
    return reinterpret_cast<OrigFn>(0x00C55DE0u)(self, token_idx, row_year, fmt_ctx);
}

// Inner 5-byte call wrapper in phac @ 0x004FA8E9 (call 0x00C55F70, __thiscall, ret 0x14).
// Stack args: (token_idx, date_obj, a3, a4, a5); CLIENT_DATE year at +6 (or +2 if plain SI_DATE).
static void* __fastcall deg_phac_row_year_call(void* self, void* /*edx*/,
                                               int32_t token_idx, void* date_obj,
                                               int32_t a3, int32_t a4, int32_t a5) {
    int yr = 0;
    if (date_obj && is_plausible_ptr(date_obj)) {
        const uint8_t* db = reinterpret_cast<const uint8_t*>(date_obj);
        int16_t y6 = *reinterpret_cast<const int16_t*>(db + 6u);
        if (y6 >= 1900 && y6 <= 2150) {
            yr = static_cast<int>(y6);
        } else {
            int16_t y2 = *reinterpret_cast<const int16_t*>(db + 2u);
            if (y2 >= 1900 && y2 <= 2150) yr = static_cast<int>(y2);
        }
    }
    g_era_gfx_row_year_override = yr;
    using OrigFn = void* (__thiscall*)(void*, int32_t, void*, int32_t, int32_t, int32_t);
    return reinterpret_cast<OrigFn>(0x00C55F70u)(self, token_idx, date_obj, a3, a4, a5);
}

static bool deg_patch_rel32_call(uintptr_t call_va, const uint8_t expected[5], void* wrapper) {
    if (!verify_bytes(call_va, expected, 5u)) return false;
    uint8_t patch[5];
    patch[0] = 0xE8u;
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(wrapper) - (call_va + 5u));
    memcpy(patch + 1, &rel, 4u);
    DWORD old = 0u;
    if (!VirtualProtect(reinterpret_cast<void*>(call_va), 5u, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(reinterpret_cast<void*>(call_va), patch, 5u);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(call_va), 5u);
    VirtualProtect(reinterpret_cast<void*>(call_va), 5u, old, &old);
    return true;
}

static bool g_deg_runtime_hooks_installed = false;

static void install_deg_runtime_hooks() {
    if (!g_in_fm2006_host) return;
    install_deg_deterministic_map_hook();
    if (g_deg_runtime_hooks_installed) return;
    g_deg_runtime_hooks_installed = true;

    int ok_cnt = 0;

    // 1. GRAPHIC_APPEARANCE lifecycle (lazy-load per-row year preservation)
    static const uint8_t kGaCtorDtor[7] = { 0x6A, 0xFF, 0x68, 0xDA, 0x7E, 0xE0, 0x00 };
    static const uint8_t kGaEnsure[8]   = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFF };
    if (void* tr = install_hook(0x00CEB690u, kGaCtorDtor, 7u, reinterpret_cast<void*>(&hook_deg_ga_ctor), true)) {
        g_orig_deg_ga_ctor = reinterpret_cast<DegGaCtorFn>(tr); ++ok_cnt;
    }
    if (void* tr = install_hook(0x00CEB770u, kGaCtorDtor, 7u, reinterpret_cast<void*>(&hook_deg_ga_dtor), true)) {
        g_orig_deg_ga_dtor = reinterpret_cast<DegGaDtorFn>(tr); ++ok_cnt;
    }
    if (void* tr = install_hook(0x00CEBD60u, kGaEnsure, 8u, reinterpret_cast<void*>(&hook_deg_ga_ensure_loaded), true)) {
        g_orig_deg_ga_ensure_loaded = reinterpret_cast<DegGaEnsureFn>(tr); ++ok_cnt;
    }

    // 2. PICTURE_WIDGET::set_file anti-stick epoch hook (kits, club/comp headers, portraits)
    static const uint8_t kPwSetFile[6] = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x56 };
    if (void* tr = install_hook(0x00C9BCA0u, kPwSetFile, 6u, reinterpret_cast<void*>(&hook_deg_pw_set_file), true)) {
        g_orig_deg_pw_set_file = reinterpret_cast<DegPwSetFileFn>(tr); ++ok_cnt;
    }

    // 3. History table outer RAII guards + inner row-year 5-byte call sites
    static const uint8_t kStdPro6[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t kPhcaCall[5] = { 0xE8, 0x17, 0xEC, 0x5A, 0x00 };
    static const uint8_t kHptbCall[5] = { 0xE8, 0xCB, 0x70, 0x45, 0x00 };
    static const uint8_t kPhacCall[5] = { 0xE8, 0x82, 0xB6, 0x75, 0x00 };

    if (void* tr = install_hook(0x005025C0u, kStdPro6, 6u, reinterpret_cast<void*>(&hook_deg_phca_build), true)) {
        g_orig_deg_phca_build = reinterpret_cast<DegPhcaBuildFn>(tr);
        if (deg_patch_rel32_call(0x00502D04u, kPhcaCall, reinterpret_cast<void*>(&deg_phca_row_year_call))) ++ok_cnt;
    }
    if (void* tr = install_hook(0x007FE960u, kStdPro6, 6u, reinterpret_cast<void*>(&hook_deg_hptb_build), true)) {
        g_orig_deg_hptb_build = reinterpret_cast<DegHptbBuildFn>(tr);
        if (deg_patch_rel32_call(0x007FED10u, kHptbCall, reinterpret_cast<void*>(&deg_hptb_row_year_call))) ++ok_cnt;
    }
    if (void* tr = install_hook(0x004FA7D0u, kStdPro6, 6u, reinterpret_cast<void*>(&hook_deg_phac_build), true)) {
        g_orig_deg_phac_build = reinterpret_cast<DegPhacBuildFn>(tr);
        if (deg_patch_rel32_call(0x004FA8E9u, kPhacCall, reinterpret_cast<void*>(&deg_phac_row_year_call))) ++ok_cnt;
    }

    // 4. Native history-row 20x20 icon attachment on COMP_BUTTON & TEAM_BUTTON
    //    Bind direct history-row path baker into Module 5 attach_icon_to_button so historical
    //    rows construct GRAPHIC_APPEARANCE directly with the exact era_overrides/... path!
    g_deg_resolve_hist_icon_path_cb = &deg_resolve_hist_icon_path_live;
    int total_hooks = 7;
    if (!g_orig_comp_set) {
        ++total_hooks;
        if (void* tr = install_hook(0x0060B710u, kStdPro6, 6u, reinterpret_cast<void*>(&hook_deg_comp_set), true)) {
            g_orig_deg_comp_set = reinterpret_cast<DegCompSetFn>(tr); ++ok_cnt;
        }
    }
    if (!g_orig_team_set) {
        ++total_hooks;
        static const uint8_t kTeamSet[7] = { 0x6A, 0xFF, 0x68, 0xC0, 0x40, 0xDB, 0x00 };
        if (void* tr = install_hook(0x0061F530u, kTeamSet, 7u, reinterpret_cast<void*>(&hook_deg_team_set), true)) {
            g_orig_deg_team_set = reinterpret_cast<DegTeamSetFn>(tr); ++ok_cnt;
        }
    }

    log_newgame_diag("DYNAMIC_ERA_GRAPHICS: runtime hooks installed=%d/%d (GA_lazy+PW_epoch+phca/hptb/phac_row_year|btn_icons=%s hist_icons=%d)",
                     ok_cnt, total_hooks, (g_orig_comp_set && g_orig_team_set) ? "mod5" : "deg",
                     g_deg_history_row_icons.load(std::memory_order_acquire) ? 1 : 0);
}
