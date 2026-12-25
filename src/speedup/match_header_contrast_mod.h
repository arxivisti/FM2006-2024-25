// =============================================================================
// Module 37: Match Top Header WCAG 2.1 Contrast Guard (v0.4.1.2)
// =============================================================================
// Clean-Room (CC0 1.0). Fixes dark-grey-on-dark-grey unreadable club names in
// the top match header (Real Madrid, Tottenham, Valencia, Sevilla, Dortmund,
// Man City, etc.) without mutating pitch kits or commentary colors.
//
// Binary-verified FM 2006 v6.0.2f72973 hook target:
//   * 0x00675280: MATCH_TITLEBAR_PANEL::update() [__thiscall, ret 0]
//       Prologue (6B): 55 8B EC 83 E4 F8
//       Calls 0x00659580 (get_fixture) -> returns MATCH_FIXTURE* fx:
//         [fx + 0xC00] = Home title text color (T1nm 'colr', 0xAARRGGBB)
//         [fx + 0xC04] = Home title outline/trim color
//         [fx + 0xC08] = Home title backdrop tint (T1bp 'colr', 0xAARRGGBB)
//         [fx + 0xCF0] = Away title text color (T2nm 'colr', 0xAARRGGBB)
//         [fx + 0xCF4] = Away title outline/trim color
//         [fx + 0xCF8] = Away title backdrop tint (T2bp 'colr', 0xAARRGGBB)
//
// Strategy:
//   * Before calling vanilla MATCH_TITLEBAR_PANEL::update(), compute exact
//     WCAG 2.1 relative luminance L = 0.2126*R + 0.7152*G + 0.0722*B (sRGB
//     linearized) of the effective header backdrop.
//   * Choose dark slate #111827 on light backdrops (L > 0.55, and mid-light
//     backdrops where dark beats light, e.g. sky blue #6CABDD) or crisp light
//     #F8FAFC on dark backdrops, guaranteeing WCAG AA contrast >= 4.5:1.
//   * In the narrow mathematical mid-luminance band (0.179 < L < 0.214) where
//     neither #111827 nor #F8FAFC alone reaches 4.5:1, gently shift the header
//     backdrop brightness by ~8% (preserving club hue) so >= 4.5:1 holds for
//     100% of all RGB colors.
//   * Immediately restore the original MATCH_FIXTURE color fields right after
//     vanilla update() returns so 2D kits, text commentary, and match engine
//     state remain 100% untouched.
//   * Kill-switch: FM2006_NO_HEADER_CONTRAST=1 or [MatchUI] HeaderContrastFix=0.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <atomic>

static constexpr uintptr_t VA_MHC_TITLEBAR_UPDATE = 0x00675280u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_MHC_GET_FIXTURE     = 0x00659580u; // MATCH_TITLEBAR_PANEL::get_fixture()

static constexpr uint32_t MHC_TEXT_DARK_ARGB  = 0xFF111827u; // Slate 900 (#111827)
static constexpr uint32_t MHC_TEXT_LIGHT_ARGB = 0xFFF8FAFCu; // Slate 50  (#F8FAFC)
static constexpr uint32_t MHC_OUTLINE_LIGHT   = 0xFFE2E8F0u; // Subtle light divider on light header
static constexpr uint32_t MHC_OUTLINE_DARK    = 0xFF0F172Au; // Subtle dark outline on dark header

struct MatchHeaderContrastResult {
    uint32_t fg_argb;
    uint32_t bg_argb;
    uint32_t outline_argb;
    double   bg_luminance;
    double   contrast_ratio;
    bool     used_dark_text;
};

static inline double mhc_srgb_to_linear(uint8_t ch) {
    double v = static_cast<double>(ch) / 255.0;
    return (v <= 0.03928) ? (v / 12.92) : pow((v + 0.055) / 1.055, 2.4);
}

static inline double mhc_wcag_luminance(uint32_t argb) {
    double r = mhc_srgb_to_linear(static_cast<uint8_t>((argb >> 16) & 0xFFu));
    double g = mhc_srgb_to_linear(static_cast<uint8_t>((argb >>  8) & 0xFFu));
    double b = mhc_srgb_to_linear(static_cast<uint8_t>( argb        & 0xFFu));
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

static inline double mhc_wcag_contrast(uint32_t argb1, uint32_t argb2) {
    double l1 = mhc_wcag_luminance(argb1);
    double l2 = mhc_wcag_luminance(argb2);
    if (l1 < l2) {
        double t = l1;
        l1 = l2;
        l2 = t;
    }
    return (l1 + 0.05) / (l2 + 0.05);
}

static inline uint32_t mhc_scale_rgb_preserve_hue(uint32_t argb, double factor) {
    uint32_t a = argb & 0xFF000000u;
    if (a == 0u) a = 0xFF000000u;
    int r = static_cast<int>(floor(((argb >> 16) & 0xFFu) * factor + 0.5));
    int g = static_cast<int>(floor(((argb >>  8) & 0xFFu) * factor + 0.5));
    int b = static_cast<int>(floor(( argb        & 0xFFu) * factor + 0.5));
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    return a | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
}

// Pure WCAG 2.1 header text/backdrop solver:
//   * Guarantees contrast >= 4.5:1 against actual effective backdrop luminance!
//   * L > 0.55 (Real Madrid white, Tottenham white, Dortmund yellow, Valencia, Sevilla) -> #111827
//   * Dark backgrounds (Inter, Liverpool, Arsenal, Chelsea) -> #F8FAFC
//   * Mid-bright backgrounds (e.g. Man City sky blue L~0.375) -> #111827 (7.25:1 vs 2.38:1)
//   * Narrow mid-luminance dead-zone (0.179..0.214) -> subtle hue-preserving backdrop nudge -> >= 4.5:1
static inline MatchHeaderContrastResult mhc_solve_header_colors(uint32_t orig_fg, uint32_t orig_bg) {
    MatchHeaderContrastResult out{};
    uint32_t bg = (orig_bg & 0x00FFFFFFu) | 0xFF000000u;
    double l_bg = mhc_wcag_luminance(bg);

    double cr_dark  = mhc_wcag_contrast(MHC_TEXT_DARK_ARGB, bg);
    double cr_light = mhc_wcag_contrast(MHC_TEXT_LIGHT_ARGB, bg);

    bool pick_dark = (l_bg > 0.55) || (cr_dark >= cr_light);
    uint32_t fg = pick_dark ? MHC_TEXT_DARK_ARGB : MHC_TEXT_LIGHT_ARGB;
    double cr = pick_dark ? cr_dark : cr_light;

    // Preserve a readable high-contrast original club FG ONLY if it already exceeds 7.0:1
    // AND has the same polarity (never allowing muddy dark-on-light or light-on-light!).
    if (orig_fg != 0u) {
        uint32_t cand_fg = (orig_fg & 0x00FFFFFFu) | 0xFF000000u;
        double l_cand = mhc_wcag_luminance(cand_fg);
        bool same_polarity = pick_dark ? (l_cand < 0.08) : (l_cand > 0.72);
        if (same_polarity && mhc_wcag_contrast(cand_fg, bg) >= 7.0) {
            fg = cand_fg;
            cr = mhc_wcag_contrast(fg, bg);
        }
    }

    // Mathematical dead-zone guard: if neither #111827 nor #F8FAFC reaches 4.5:1 on raw bg,
    // gently darken bg (for light text) or lighten bg (for dark text) until contrast >= 4.6:1.
    if (cr < 4.5) {
        if (!pick_dark) {
            for (int step = 1; step <= 12 && cr < 4.6; ++step) {
                bg = mhc_scale_rgb_preserve_hue(bg, 1.0 - 0.05 * step);
                cr = mhc_wcag_contrast(MHC_TEXT_LIGHT_ARGB, bg);
            }
            fg = MHC_TEXT_LIGHT_ARGB;
        } else {
            for (int step = 1; step <= 12 && cr < 4.6; ++step) {
                uint32_t a = 0xFF000000u;
                int r = static_cast<int>((bg >> 16) & 0xFFu);
                int g = static_cast<int>((bg >>  8) & 0xFFu);
                int b = static_cast<int>( bg        & 0xFFu);
                r += (255 - r) / 8 + 4; if (r > 255) r = 255;
                g += (255 - g) / 8 + 4; if (g > 255) g = 255;
                b += (255 - b) / 8 + 4; if (b > 255) b = 255;
                bg = a | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
                cr = mhc_wcag_contrast(MHC_TEXT_DARK_ARGB, bg);
            }
            fg = MHC_TEXT_DARK_ARGB;
        }
        l_bg = mhc_wcag_luminance(bg);
    }

    out.fg_argb        = fg;
    out.bg_argb        = bg;
    out.outline_argb   = pick_dark ? MHC_OUTLINE_LIGHT : MHC_OUTLINE_DARK;
    out.bg_luminance   = l_bg;
    out.contrast_ratio = cr;
    out.used_dark_text = pick_dark;
    return out;
}

// =============================================================================
// Live VEH-Protected Hook on MATCH_TITLEBAR_PANEL::update (0x00675280)
// =============================================================================
using MhcTitlebarUpdateFn = void  (__thiscall*)(void* panel);
using MhcGetFixtureFn     = void* (__thiscall*)(void* panel);

static MhcTitlebarUpdateFn   g_orig_mhc_titlebar_update = nullptr;
static bool                  g_mhc_enabled              = true;
static std::atomic<uint32_t> g_mhc_updates_applied{ 0u };

struct MhcSwapState {
    void*    panel;
    uint8_t* fx;
    uint32_t saved_h_fg, saved_h_out, saved_h_bg;
    uint32_t saved_a_fg, saved_a_out, saved_a_bg;
    bool     swapped;
};

static void __cdecl mhc_prepare_swap_inner(void* raw) {
    auto* st = reinterpret_cast<MhcSwapState*>(raw);
    st->swapped = false;
    if (!is_plausible_ptr(st->panel)) return;
    auto get_fx = reinterpret_cast<MhcGetFixtureFn>(VA_MHC_GET_FIXTURE);
    uint8_t* fx = reinterpret_cast<uint8_t*>(get_fx(st->panel));
    if (!is_plausible_ptr(fx)) return;

    st->fx          = fx;
    st->saved_h_fg  = *reinterpret_cast<const uint32_t*>(fx + 0xC00u);
    st->saved_h_out = *reinterpret_cast<const uint32_t*>(fx + 0xC04u);
    st->saved_h_bg  = *reinterpret_cast<const uint32_t*>(fx + 0xC08u);
    st->saved_a_fg  = *reinterpret_cast<const uint32_t*>(fx + 0xCF0u);
    st->saved_a_out = *reinterpret_cast<const uint32_t*>(fx + 0xCF4u);
    st->saved_a_bg  = *reinterpret_cast<const uint32_t*>(fx + 0xCF8u);

    // Apply WCAG 2.1 contrast solver to both Home and Away header bars
    MatchHeaderContrastResult h_res = mhc_solve_header_colors(st->saved_h_fg, st->saved_h_bg);
    MatchHeaderContrastResult a_res = mhc_solve_header_colors(st->saved_a_fg, st->saved_a_bg);

    *reinterpret_cast<uint32_t*>(fx + 0xC00u) = h_res.fg_argb;
    *reinterpret_cast<uint32_t*>(fx + 0xC04u) = h_res.outline_argb;
    *reinterpret_cast<uint32_t*>(fx + 0xC08u) = h_res.bg_argb;
    *reinterpret_cast<uint32_t*>(fx + 0xCF0u) = a_res.fg_argb;
    *reinterpret_cast<uint32_t*>(fx + 0xCF4u) = a_res.outline_argb;
    *reinterpret_cast<uint32_t*>(fx + 0xCF8u) = a_res.bg_argb;
    st->swapped = true;
}

static void __cdecl mhc_restore_swap_inner(void* raw) {
    auto* st = reinterpret_cast<MhcSwapState*>(raw);
    if (!st->swapped || !is_plausible_ptr(st->fx)) return;
    *reinterpret_cast<uint32_t*>(st->fx + 0xC00u) = st->saved_h_fg;
    *reinterpret_cast<uint32_t*>(st->fx + 0xC04u) = st->saved_h_out;
    *reinterpret_cast<uint32_t*>(st->fx + 0xC08u) = st->saved_h_bg;
    *reinterpret_cast<uint32_t*>(st->fx + 0xCF0u) = st->saved_a_fg;
    *reinterpret_cast<uint32_t*>(st->fx + 0xCF4u) = st->saved_a_out;
    *reinterpret_cast<uint32_t*>(st->fx + 0xCF8u) = st->saved_a_bg;
    st->swapped = false;
}

static void __fastcall hook_mhc_titlebar_update(void* panel, void* /*edx*/) {
    if (!g_orig_mhc_titlebar_update) return;
    if (!g_mhc_enabled || !is_plausible_ptr(panel)) {
        g_orig_mhc_titlebar_update(panel);
        return;
    }
    MhcSwapState st{};
    st.panel = panel;
    run_guarded_call(&mhc_prepare_swap_inner, &st);
    g_orig_mhc_titlebar_update(panel);
    if (st.swapped) {
        run_guarded_call(&mhc_restore_swap_inner, &st);
        g_mhc_updates_applied.fetch_add(1u, std::memory_order_relaxed);
    }
}

static void install_match_header_contrast_hook() {
    g_mhc_enabled = true;
    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_HEADER_CONTRAST", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_mhc_enabled = false;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (g_mhc_enabled &&
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&install_match_header_contrast_hook), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_mhc_enabled = GetPrivateProfileIntA("MatchUI", "HeaderContrastFix", 1, ini_path) != 0;
            }
        }
    }
    if (!g_mhc_enabled) {
        log_newgame_diag("MatchHeaderContrast (Module 37): disabled via INI/env");
        return;
    }
    static const uint8_t exp_prolog[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    g_orig_mhc_titlebar_update = reinterpret_cast<MhcTitlebarUpdateFn>(
        install_hook(VA_MHC_TITLEBAR_UPDATE, exp_prolog, sizeof(exp_prolog),
                     reinterpret_cast<void*>(&hook_mhc_titlebar_update), true));
    log_newgame_diag("MatchHeaderContrast (Module 37): installed (update=0x675280:%d WCAG>=4.5:1)",
                     g_orig_mhc_titlebar_update ? 1 : 0);
}
