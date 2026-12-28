// =============================================================================
// Module 33: Native HiDPI UI Scaling (1.0x..4.0x) + Borderless Fullscreen +
//            Startup Small-Screen Fix + Physical RECT Sync (v0.4.0-beta)
// =============================================================================
// Features:
//   * Per-Monitor DPI Awareness v2 at startup -> eliminates Windows DWM blurry
//     scaling AND cures the classic FM 2006 startup small-screen squeeze!
//   * Removes the 1600x1200 window ceiling via WM_GETMINMAXINFO + SI_WINDOW_PLATFORM
//     bounds (+0x96/+0x98 min, +0x9A/+0x9C max = 7680x4320).
//   * True Borderless Fullscreen default + Windowed persistence in [Display]
//     section of fm2006_speedup.ini (mode, scale, x, y, w, h, maximized).
//   * Logical viewport (physW / scale, physH / scale, min 1024x680) + exact
//     mouse coordinate inverse scaling (WM_MOUSEMOVE / LBUTTON / RBUTTON /
//     MBUTTON / XBUTTON / MOUSEWHEEL) + crisp StretchDIBits IAT hook (0x00E31044)
//     using integer pixel-sharp scaling at 2.0/3.0/4.0x and HALFTONE + 2px bleed
//     guard for fractional scales (1.25/1.5/1.75x) with 0 seam artifacts!
//   * Live zoom hotkeys: Ctrl+Alt+= (zoom in), Ctrl+Alt+- (zoom out),
//     Ctrl+Alt+0 (reset 1.0x), Alt+Enter (toggle borderless <-> windowed).
//   * Publishes physical-vs-logical transform helpers so HD 2D++ (F9), VAR v2,
//     and the Main Menu live background overlay render at native 1440p/4K
//     physical pixels with ZERO corner drift!
//   * Kill-switch: [Display] enabled=0 or env FM2006_NO_HIDPI=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <atomic>

// Binary-verified IAT slots in fm2006_2024.exe (6.0.2f72973):
//   StretchDIBits = 0x00E31044 (ONLY caller: 0x00C67F74 inside SI_WINDOW_PLATFORM::blit_rect)
//   GetClientRect = 0x00E3120C (ONLY 3 callers: 0x00C68A2A, 0x00C68E92, 0x00C6A34E in SI_WINDOW_PLATFORM)
//   Startup splash logo slide counter: 0x00470F56 (66 C7 05 38 1E 32 01 06 00 -> mov word [0x01321E38], 6)
static constexpr uintptr_t VA_IAT_STRETCH_DIBITS     = 0x00E31044u;
static constexpr uintptr_t VA_IAT_GET_CLIENT_RECT    = 0x00E3120Cu;
static constexpr uintptr_t VA_SI_SPLASH_SLIDE_COUNT  = 0x00470F56u;

// Forward hooks implemented in sibling modules included right after display_hidpi_mod.h
static void menu_bg_resync_if_active();
static bool hdb_is_intro_menu_active();
static inline void hd2d_audio_set_app_focused(bool focused);
static void hd2d_resync_if_active();
static bool hd2d_is_match_analytics_input_active();
static inline bool ana_handle_wndproc_key(UINT msg, WPARAM wp, LPARAM lp, bool hd2d_match_active);
static inline bool ana_handle_wndproc_lbuttondown(HWND gw, int phys_x, int phys_y, bool alt_down);

enum DisplayMode : int {
    DISP_MODE_BORDERLESS = 0,
    DISP_MODE_WINDOWED   = 1,
    DISP_MODE_FULLSCREEN = 2,
    DISP_MODE_AUTO       = 3,
};

struct DisplayConfig {
    bool  enabled;
    int   mode;         // DisplayMode (default: DISP_MODE_BORDERLESS)
    float scale;        // 1.00 .. 4.00 (default: 1.00)
    int   win_x;        // -1 = centered
    int   win_y;        // -1 = centered
    int   win_w;        // 0 = auto
    int   win_h;        // 0 = auto
    bool  maximized;
    bool  sharp_filter; // 1 = integer-crisp on 2x/3x/4x + HALFTONE on fractional
    bool  fix_startup_small_screen;
    bool  skip_intro_slides; // 1 = skip all 6 startup license/logo slides straight to Main Menu!
};

static DisplayConfig g_disp_cfg = {
    true, DISP_MODE_BORDERLESS, 1.0f, -1, -1, 0, 0, false, true, true, true
};
static bool g_disp_cfg_loaded = false;
static char g_disp_ini_path[MAX_PATH] = {};

static std::atomic<float>   g_disp_active_scale{ 1.0f };
static std::atomic<int32_t> g_disp_phys_w{ 1920 };
static std::atomic<int32_t> g_disp_phys_h{ 1080 };
static std::atomic<int32_t> g_disp_log_w{ 1920 };
static std::atomic<int32_t> g_disp_log_h{ 1080 };
static std::atomic<HWND>    g_disp_hwnd{ nullptr };
static void*                g_disp_plat_ptr = nullptr;
static WNDPROC              g_disp_orig_wndproc = nullptr;
static bool                 g_disp_in_relayout = false;
static bool                 g_disp_mode_initialized = false;
static bool                 g_disp_cli_windowed = false;

// Pure startup display mode resolver (Bug 8 fix):
//   * CLI -windowed / -small_screen ALWAYS yields DISP_MODE_WINDOWED
//   * INI mode=windowed ALWAYS yields DISP_MODE_WINDOWED (never overridden!)
//   * Launching FM 2006 in windowed mode (FM Registry full=false) ALWAYS stays DISP_MODE_WINDOWED!
//   * Only fullscreen launch with mode=borderless/auto promotes to DISP_MODE_BORDERLESS.
static inline int display_resolve_startup_mode_pure(int ini_mode, bool fm_requested_windowed, bool cli_windowed) {
    if (cli_windowed || ini_mode == DISP_MODE_WINDOWED || fm_requested_windowed) {
        return DISP_MODE_WINDOWED;
    }
    if (ini_mode == DISP_MODE_FULLSCREEN) return DISP_MODE_FULLSCREEN;
    return DISP_MODE_BORDERLESS;
}

using FnStretchDIBits_t = int (WINAPI*)(
    HDC, int, int, int, int, int, int, int, int,
    const void*, const BITMAPINFO*, UINT, DWORD);
using FnGetClientRect_t = BOOL (WINAPI*)(HWND, LPRECT);
using FnSetBrushOrgEx_t = BOOL (WINAPI*)(HDC, int, int, LPPOINT);
using FnSetStretchBltMode_t = int (WINAPI*)(HDC, int);

static FnStretchDIBits_t     g_orig_iat_StretchDIBits = nullptr;
static FnGetClientRect_t     g_orig_iat_GetClientRect = nullptr;
static FnSetBrushOrgEx_t     g_disp_SetBrushOrgEx     = nullptr;
static FnSetStretchBltMode_t g_disp_SetStretchBltMode = nullptr;

// =============================================================================
// 1. Pure Unit-Testable Math & Coordinate Conversion Helpers
// =============================================================================
static inline float display_clamp_scale(float s) {
    if (!(s >= 1.0f)) return 1.0f;
    if (s > 4.0f) return 4.0f;
    // Snap to 0.05 increments to avoid floating drift
    float q = floorf(s * 20.0f + 0.5f) / 20.0f;
    if (q < 1.0f) q = 1.0f;
    if (q > 4.0f) q = 4.0f;
    return q;
}

static inline float display_step_scale(float cur, int dir) {
    static const float kSteps[] = { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f, 4.0f };
    static constexpr int kN = static_cast<int>(sizeof(kSteps) / sizeof(kSteps[0]));
    int best = 0;
    float best_d = 999.0f;
    for (int i = 0; i < kN; ++i) {
        float d = fabsf(cur - kSteps[i]);
        if (d < best_d) { best_d = d; best = i; }
    }
    int nxt = best + dir;
    if (nxt < 0) nxt = 0;
    if (nxt >= kN) nxt = kN - 1;
    return kSteps[nxt];
}

// Compute effective logical viewport for a given physical client size and requested scale.
// Guarantees logical viewport is ALWAYS >= 1024x680 (FM 2006 minimum skin safety) and returns
// the effective scale actually applied along X/Y!
static inline void display_compute_logical_size(int phys_w, int phys_h, float req_scale,
                                                int* out_log_w, int* out_log_h,
                                                float* out_eff_scale = nullptr) {
    if (phys_w < 1024) phys_w = 1024;
    if (phys_h < 680)  phys_h = 680;
    float s = display_clamp_scale(req_scale);
    // Cap effective scale so logical canvas never drops below 1024x680
    float max_sx = static_cast<float>(phys_w) / 1024.0f;
    float max_sy = static_cast<float>(phys_h) / 680.0f;
    float max_s  = (max_sx < max_sy) ? max_sx : max_sy;
    if (max_s < 1.0f) max_s = 1.0f;
    if (s > max_s) s = max_s;

    int lw = static_cast<int>(floorf(static_cast<float>(phys_w) / s + 0.5f));
    int lh = static_cast<int>(floorf(static_cast<float>(phys_h) / s + 0.5f));
    if (lw < 1024) lw = 1024;
    if (lh < 680)  lh = 680;
    if (lw > phys_w) lw = phys_w;
    if (lh > phys_h) lh = phys_h;
    if (out_log_w) *out_log_w = lw;
    if (out_log_h) *out_log_h = lh;
    if (out_eff_scale) *out_eff_scale = (lw == phys_w && lh == phys_h) ? 1.0f : s;
}

// Pure exact mouse coordinate conversion: physical client (px, py) -> logical engine (lx, ly)
static inline void display_phys_to_logical(int px, int py,
                                           int phys_w, int phys_h,
                                           int log_w, int log_h,
                                           int* out_lx, int* out_ly) {
    if (phys_w <= 0 || phys_h <= 0 || log_w <= 0 || log_h <= 0 ||
        (phys_w == log_w && phys_h == log_h)) {
        if (out_lx) *out_lx = px;
        if (out_ly) *out_ly = py;
        return;
    }
    int lx = static_cast<int>(floorf((static_cast<float>(px) * static_cast<float>(log_w)) /
                                     static_cast<float>(phys_w) + 0.5f));
    int ly = static_cast<int>(floorf((static_cast<float>(py) * static_cast<float>(log_h)) /
                                     static_cast<float>(phys_h) + 0.5f));
    if (lx < 0) lx = 0;
    if (ly < 0) ly = 0;
    if (lx >= log_w) lx = log_w - 1;
    if (ly >= log_h) ly = log_h - 1;
    if (out_lx) *out_lx = lx;
    if (out_ly) *out_ly = ly;
}

// Pure inverse: logical engine (lx, ly) -> physical client (px, py)
static inline void display_logical_to_phys(int lx, int ly,
                                           int phys_w, int phys_h,
                                           int log_w, int log_h,
                                           int* out_px, int* out_py) {
    if (phys_w <= 0 || phys_h <= 0 || log_w <= 0 || log_h <= 0 ||
        (phys_w == log_w && phys_h == log_h)) {
        if (out_px) *out_px = lx;
        if (out_py) *out_py = ly;
        return;
    }
    int px = static_cast<int>(floorf((static_cast<float>(lx) * static_cast<float>(phys_w)) /
                                     static_cast<float>(log_w) + 0.5f));
    int py = static_cast<int>(floorf((static_cast<float>(ly) * static_cast<float>(phys_h)) /
                                     static_cast<float>(log_h) + 0.5f));
    if (px < 0) px = 0;
    if (py < 0) py = 0;
    if (px > phys_w) px = phys_w;
    if (py > phys_h) py = phys_h;
    if (out_px) *out_px = px;
    if (out_py) *out_py = py;
}

// Pure rect transform for HD 2D++ (F9), VAR v2, and Main Menu live BG child HWNDs!
static inline void display_logical_rect_to_phys(int lx, int ly, int lw, int lh,
                                                int phys_w, int phys_h,
                                                int log_w, int log_h,
                                                int* out_px, int* out_py,
                                                int* out_pw, int* out_ph) {
    int x0 = lx, y0 = ly, x1 = lx + lw, y1 = ly + lh;
    int px0 = x0, py0 = y0, px1 = x1, py1 = y1;
    display_logical_to_phys(x0, y0, phys_w, phys_h, log_w, log_h, &px0, &py0);
    display_logical_to_phys(x1, y1, phys_w, phys_h, log_w, log_h, &px1, &py1);
    if (out_px) *out_px = px0;
    if (out_py) *out_py = py0;
    if (out_pw) *out_pw = (px1 > px0) ? (px1 - px0) : 1;
    if (out_ph) *out_ph = (py1 > py0) ? (py1 - py0) : 1;
}

// Live inline accessors used by hd2d_overlay_mod.h & menu_bg_anim_mod.h
static inline float display_get_active_scale() {
    return g_disp_active_scale.load(std::memory_order_acquire);
}

static inline void display_map_overlay_rect(int16_t lx, int16_t ly, int16_t lw, int16_t lh,
                                            int* out_px, int* out_py, int* out_pw, int* out_ph) {
    int pw = g_disp_phys_w.load(std::memory_order_acquire);
    int ph = g_disp_phys_h.load(std::memory_order_acquire);
    int gw = g_disp_log_w.load(std::memory_order_acquire);
    int gh = g_disp_log_h.load(std::memory_order_acquire);
    display_logical_rect_to_phys(lx, ly, lw, lh, pw, ph, gw, gh, out_px, out_py, out_pw, out_ph);
}

static inline bool display_get_real_client_rect(HWND hwnd, RECT* out_rc) {
    if (!hwnd || !out_rc) return false;
    if (g_orig_iat_GetClientRect) return g_orig_iat_GetClientRect(hwnd, out_rc) != FALSE;
    return GetClientRect(hwnd, out_rc) != FALSE;
}

// =============================================================================
// 2. INI Persistence ([Display]) — Unit-Testable with Explicit Path!
// =============================================================================
static inline bool display_load_ini_from(const char* ini_path, DisplayConfig* cfg) {
    if (!ini_path || !ini_path[0] || !cfg) return false;
    cfg->enabled = (GetPrivateProfileIntA("Display", "enabled", 1, ini_path) != 0);
    char mbuf[32] = {};
    GetPrivateProfileStringA("Display", "mode", "auto", mbuf, sizeof(mbuf), ini_path);
    if (_stricmp(mbuf, "windowed") == 0)        cfg->mode = DISP_MODE_WINDOWED;
    else if (_stricmp(mbuf, "fullscreen") == 0) cfg->mode = DISP_MODE_FULLSCREEN;
    else if (_stricmp(mbuf, "borderless") == 0) cfg->mode = DISP_MODE_BORDERLESS;
    else                                        cfg->mode = DISP_MODE_AUTO;

    char sbuf[32] = {};
    GetPrivateProfileStringA("Display", "scale", "1.00", sbuf, sizeof(sbuf), ini_path);
    float s = static_cast<float>(atof(sbuf));
    cfg->scale = display_clamp_scale(s > 0.0f ? s : 1.0f);

    cfg->win_x     = static_cast<int>(GetPrivateProfileIntA("Display", "x", -1, ini_path));
    cfg->win_y     = static_cast<int>(GetPrivateProfileIntA("Display", "y", -1, ini_path));
    cfg->win_w     = static_cast<int>(GetPrivateProfileIntA("Display", "w", 0, ini_path));
    cfg->win_h     = static_cast<int>(GetPrivateProfileIntA("Display", "h", 0, ini_path));
    cfg->maximized = (GetPrivateProfileIntA("Display", "maximized", 0, ini_path) != 0);
    cfg->sharp_filter = (GetPrivateProfileIntA("Display", "sharp_filter", 1, ini_path) != 0);
    cfg->fix_startup_small_screen =
        (GetPrivateProfileIntA("Display", "fix_startup_small_screen", 1, ini_path) != 0);
    cfg->skip_intro_slides =
        (GetPrivateProfileIntA("Display", "skip_intro_slides", 1, ini_path) != 0);
    return true;
}

static inline bool display_save_ini_to(const char* ini_path, const DisplayConfig& cfg) {
    if (!ini_path || !ini_path[0]) return false;
    const char* mstr = (cfg.mode == DISP_MODE_WINDOWED) ? "windowed"
                     : ((cfg.mode == DISP_MODE_FULLSCREEN) ? "fullscreen"
                     : ((cfg.mode == DISP_MODE_AUTO) ? "auto" : "borderless"));
    char buf[32];
    WritePrivateProfileStringA("Display", "enabled", cfg.enabled ? "1" : "0", ini_path);
    WritePrivateProfileStringA("Display", "mode", mstr, ini_path);
    _snprintf(buf, sizeof(buf), "%.2f", display_clamp_scale(cfg.scale));
    WritePrivateProfileStringA("Display", "scale", buf, ini_path);
    _snprintf(buf, sizeof(buf), "%d", cfg.win_x);
    WritePrivateProfileStringA("Display", "x", buf, ini_path);
    _snprintf(buf, sizeof(buf), "%d", cfg.win_y);
    WritePrivateProfileStringA("Display", "y", buf, ini_path);
    _snprintf(buf, sizeof(buf), "%d", cfg.win_w);
    WritePrivateProfileStringA("Display", "w", buf, ini_path);
    _snprintf(buf, sizeof(buf), "%d", cfg.win_h);
    WritePrivateProfileStringA("Display", "h", buf, ini_path);
    WritePrivateProfileStringA("Display", "maximized", cfg.maximized ? "1" : "0", ini_path);
    WritePrivateProfileStringA("Display", "sharp_filter", cfg.sharp_filter ? "1" : "0", ini_path);
    WritePrivateProfileStringA("Display", "fix_startup_small_screen",
                               cfg.fix_startup_small_screen ? "1" : "0", ini_path);
    WritePrivateProfileStringA("Display", "skip_intro_slides",
                               cfg.skip_intro_slides ? "1" : "0", ini_path);
    return true;
}

static void display_load_ini_config() {
    if (g_disp_cfg_loaded) return;
    g_disp_cfg_loaded = true;
    g_disp_cfg = { true, DISP_MODE_AUTO, 1.0f, -1, -1, 0, 0, false, true, true, true };

    const char* cmdl = GetCommandLineA();
    if (cmdl && (strstr(cmdl, "-windowed") != nullptr || strstr(cmdl, "-small_screen") != nullptr)) {
        g_disp_cli_windowed = true;
    }

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_HIDPI", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_disp_cfg.enabled = false;
        return;
    }
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&display_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, g_disp_ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(g_disp_ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                display_load_ini_from(g_disp_ini_path, &g_disp_cfg);
            }
        }
    }
    if (g_disp_cli_windowed) {
        g_disp_cfg.mode = DISP_MODE_WINDOWED;
    }
}

static void display_persist_current_window() {
    if (!g_disp_cfg.enabled || !g_disp_ini_path[0]) return;
    HWND hw = g_disp_hwnd.load(std::memory_order_acquire);
    if (hw && IsWindow(hw) && g_disp_cfg.mode == DISP_MODE_WINDOWED) {
        WINDOWPLACEMENT wp{};
        wp.length = sizeof(wp);
        if (GetWindowPlacement(hw, &wp)) {
            g_disp_cfg.maximized = (wp.showCmd == SW_SHOWMAXIMIZED);
            if (!g_disp_cfg.maximized) {
                g_disp_cfg.win_x = wp.rcNormalPosition.left;
                g_disp_cfg.win_y = wp.rcNormalPosition.top;
                g_disp_cfg.win_w = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
                g_disp_cfg.win_h = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
            }
        }
    }
    display_save_ini_to(g_disp_ini_path, g_disp_cfg);
}

// Upgrade DPI awareness to Per-Monitor v2 (prevents Windows DPI virtualization / small-screen launch!)
static void display_enable_per_monitor_dpi_v2() {
    HMODULE u32 = GetModuleHandleA("user32.dll");
    if (!u32) u32 = LoadLibraryA("user32.dll");
    if (u32) {
        using FnSetDpiCtx = BOOL (WINAPI*)(HANDLE);
        auto pSetCtx = reinterpret_cast<FnSetDpiCtx>(GetProcAddress(u32, "SetProcessDpiAwarenessContext"));
        if (pSetCtx) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4
            if (pSetCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) return;
            // Fallback: DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE = (HANDLE)-3
            if (pSetCtx(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-3)))) return;
        }
        using FnSetDpiAware = BOOL (WINAPI*)();
        auto pAware = reinterpret_cast<FnSetDpiAware>(GetProcAddress(u32, "SetProcessDPIAware"));
        if (pAware) pAware();
    }
}

// =============================================================================
// 3. IAT Hooks: StretchDIBits (Scaled Blit) + GetClientRect (Logical Viewport)
// =============================================================================
static int WINAPI hook_iat_StretchDIBits(
    HDC hdc,
    int xDest, int yDest, int DestWidth, int DestHeight,
    int xSrc,  int ySrc,  int SrcWidth,  int SrcHeight,
    const void* lpBits, const BITMAPINFO* lpbmi, UINT iUsage, DWORD rop) {
    if (!g_orig_iat_StretchDIBits) return 0;

    // v0.6.2: Opt-in Continue/Holiday Progress-Bar Blit Throttle (default OFF=0;
    // NEVER affects live matches, HD 2D++, Pixel 2.5D, Main Menu, or final stopped screen,
    // and NEVER triggers recursive InvalidateRect inside StretchDIBits!)
    if (g_hdb_cfg.throttle_ui_on_continue &&
        hdb_should_skip_progress_blit_live(hd2d_is_match_analytics_input_active() ||
                                           g_hdb_any_match_active.load(std::memory_order_acquire),
                                           hdb_is_intro_menu_active(),
                                           nullptr)) {
        return SrcHeight;
    }

    int pw = g_disp_phys_w.load(std::memory_order_acquire);
    int ph = g_disp_phys_h.load(std::memory_order_acquire);
    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);

    if (!g_disp_cfg.enabled || pw <= 0 || ph <= 0 || lw <= 0 || lh <= 0 ||
        (pw == lw && ph == lh) || !lpbmi) {
        return g_orig_iat_StretchDIBits(hdc, xDest, yDest, DestWidth, DestHeight,
                                        xSrc, ySrc, SrcWidth, SrcHeight, lpBits, lpbmi, iUsage, rop);
    }

    // Use actual DIB dimensions during resize/zoom transitions to prevent 1-frame stretch/tear artifacts!
    int dib_w = lpbmi->bmiHeader.biWidth;
    int dib_h = abs(lpbmi->bmiHeader.biHeight);
    if (dib_w <= 0) dib_w = lw;
    if (dib_h <= 0) dib_h = lh;
    if (pw == dib_w && ph == dib_h) {
        return g_orig_iat_StretchDIBits(hdc, xDest, yDest, DestWidth, DestHeight,
                                        xSrc, ySrc, SrcWidth, SrcHeight, lpBits, lpbmi, iUsage, rop);
    }

    int ref_w = (dib_w >= 640 && dib_w <= 7680) ? dib_w : lw;
    int ref_h = (dib_h >= 480 && dib_h <= 4320) ? dib_h : lh;

    // Expand dirty source rect by +2 logical pixels (strictly clamped to actual DIB!) to eliminate fractional seam lines
    int sx0 = xDest - 2; if (sx0 < 0) sx0 = 0;
    int sy0 = yDest - 2; if (sy0 < 0) sy0 = 0;
    int sx1 = xDest + DestWidth  + 2; if (sx1 > ref_w) sx1 = ref_w;
    int sy1 = yDest + DestHeight + 2; if (sy1 > ref_h) sy1 = ref_h;
    int sw  = sx1 - sx0;
    int sh  = sy1 - sy0;
    if (sw <= 0 || sh <= 0) return 0;

    // Map expanded DIB rect -> physical client pixels
    int dx0 = (sx0 * pw) / ref_w;
    int dy0 = (sy0 * ph) / ref_h;
    int dx1 = ((sx1 * pw) + ref_w - 1) / ref_w;
    int dy1 = ((sy1 * ph) + ref_h - 1) / ref_h;
    if (dx1 > pw) dx1 = pw;
    if (dy1 > ph) dy1 = ph;
    int dw = dx1 - dx0;
    int dh = dy1 - dy0;

    // FM 2006 passes bottom-up ySrc = dib_h - (yDest + DestHeight) for negative-height DIB!
    int new_ysrc = dib_h - sy1;
    if (new_ysrc < 0) new_ysrc = 0;

    // Select crisp filter: COLORONCOLOR (exact pixel doubling) on exact integer scales 2x/3x/4x,
    // HALFTONE + SetBrushOrgEx on fractional scales (1.25x, 1.5x, 1.75x) for crisp text!
    bool is_exact_int = (pw % ref_w == 0) && (ph % ref_h == 0);
    if (g_disp_SetStretchBltMode) {
        if (g_disp_cfg.sharp_filter && !is_exact_int) {
            g_disp_SetStretchBltMode(hdc, HALFTONE);
            if (g_disp_SetBrushOrgEx) g_disp_SetBrushOrgEx(hdc, 0, 0, nullptr);
        } else {
            g_disp_SetStretchBltMode(hdc, COLORONCOLOR);
        }
    }

    return g_orig_iat_StretchDIBits(
        hdc, dx0, dy0, dw, dh,
        sx0, new_ysrc, sw, sh,
        lpBits, lpbmi, iUsage, rop);
}

static BOOL WINAPI hook_iat_GetClientRect(HWND hwnd, LPRECT lpRect) {
    if (!g_orig_iat_GetClientRect) return GetClientRect(hwnd, lpRect);
    BOOL ok = g_orig_iat_GetClientRect(hwnd, lpRect);
    if (!ok || !lpRect || !g_disp_cfg.enabled) return ok;
    HWND gw = g_disp_hwnd.load(std::memory_order_acquire);
    if (gw && hwnd == gw) {
        // Caller 0x00C68A2A (ret 0x00C68A30) saves window dimensions to Registry -> NEVER shrink to logical!
        uintptr_t ret_va = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
        if (ret_va >= 0x00C68A20u && ret_va <= 0x00C68A40u) {
            return ok;
        }
        int pw = lpRect->right - lpRect->left;
        int ph = lpRect->bottom - lpRect->top;
        if (pw >= 640 && ph >= 480) {
            int lw = pw, lh = ph;
            float eff = 1.0f;
            display_compute_logical_size(pw, ph, g_disp_cfg.scale, &lw, &lh, &eff);
            g_disp_phys_w.store(pw, std::memory_order_release);
            g_disp_phys_h.store(ph, std::memory_order_release);
            g_disp_log_w.store(lw, std::memory_order_release);
            g_disp_log_h.store(lh, std::memory_order_release);
            g_disp_active_scale.store(eff, std::memory_order_release);
            lpRect->left   = 0;
            lpRect->top    = 0;
            lpRect->right  = lw;
            lpRect->bottom = lh;
        }
    }
    return ok;
}

// =============================================================================
// 4. Live Relayout Helper & WndProc Subclass (Mouse Scaling + Hotkeys + MinMax)
// =============================================================================
static void display_apply_logical_relayout(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || g_disp_in_relayout) return;
    RECT pr{};
    if (!display_get_real_client_rect(hwnd, &pr)) return;
    int pw = pr.right - pr.left;
    int ph = pr.bottom - pr.top;
    if (pw < 640 || ph < 480) return;

    int lw = pw, lh = ph;
    float eff = 1.0f;
    display_compute_logical_size(pw, ph, g_disp_cfg.enabled ? g_disp_cfg.scale : 1.0f, &lw, &lh, &eff);
    g_disp_phys_w.store(pw, std::memory_order_release);
    g_disp_phys_h.store(ph, std::memory_order_release);
    g_disp_log_w.store(lw, std::memory_order_release);
    g_disp_log_h.store(lh, std::memory_order_release);
    g_disp_active_scale.store(eff, std::memory_order_release);

    if (g_disp_plat_ptr) {
        uint8_t* pb = reinterpret_cast<uint8_t*>(g_disp_plat_ptr);
        *reinterpret_cast<int16_t*>(pb + 0x96) = 1024;
        *reinterpret_cast<int16_t*>(pb + 0x98) = 680;
        *reinterpret_cast<int16_t*>(pb + 0x9A) = 7680;
        *reinterpret_cast<int16_t*>(pb + 0x9C) = 4320;
        *reinterpret_cast<int16_t*>(pb + 0x92) = static_cast<int16_t>(lw);
        *reinterpret_cast<int16_t*>(pb + 0x94) = static_cast<int16_t>(lh);
    }

    g_disp_in_relayout = true;
    WPARAM sz_wp = IsZoomed(hwnd) ? SIZE_MAXIMIZED : SIZE_RESTORED;
    if (g_disp_orig_wndproc) {
        CallWindowProcW(g_disp_orig_wndproc, hwnd, WM_SIZE, sz_wp,
                        MAKELPARAM(static_cast<uint16_t>(lw), static_cast<uint16_t>(lh)));
    }
    // Always invalidate the FULL physical client area (FALSE = zero white erase flicker!)
    InvalidateRect(hwnd, nullptr, FALSE);
    UpdateWindow(hwnd);
    g_disp_in_relayout = false;
    // Keep HD 2D++ (F9) & Main Menu live BG child windows pixel-locked after scale/mode changes!
    hd2d_resync_if_active();
    menu_bg_resync_if_active();
}

static void display_apply_mode_on_hwnd(HWND hwnd, int mode) {
    if (!hwnd || !IsWindow(hwnd)) return;
    g_disp_cfg.mode = mode;

    HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    RECT mon_rc{ 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
    RECT wa_rc  = mon_rc;
    if (hMon && GetMonitorInfoW(hMon, &mi)) {
        mon_rc = mi.rcMonitor;
        wa_rc  = mi.rcWork;
    }

    LONG st = GetWindowLongW(hwnd, GWL_STYLE);
    if (mode == DISP_MODE_BORDERLESS) {
        LONG ns = (st & ~static_cast<LONG>(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX |
                                           WS_MAXIMIZEBOX | WS_SYSMENU | WS_MAXIMIZE | WS_MINIMIZE))
                | static_cast<LONG>(WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN);
        if (ns != st) SetWindowLongW(hwnd, GWL_STYLE, ns);
        SetWindowPos(hwnd, HWND_TOP,
                     mon_rc.left, mon_rc.top,
                     mon_rc.right - mon_rc.left, mon_rc.bottom - mon_rc.top,
                     SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
    } else if (mode == DISP_MODE_WINDOWED) {
        LONG ns = (st & ~static_cast<LONG>(WS_POPUP))
                | static_cast<LONG>(WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN);
        if (ns != st) SetWindowLongW(hwnd, GWL_STYLE, ns);
        int ww = g_disp_cfg.win_w;
        int wh = g_disp_cfg.win_h;
        int wa_w = wa_rc.right - wa_rc.left;
        int wa_h = wa_rc.bottom - wa_rc.top;
        if (ww < 1040 || ww > wa_w) ww = (wa_w >= 1360) ? (wa_w - 80) : wa_w;
        if (wh < 720  || wh > wa_h) wh = (wa_h >= 780)  ? (wa_h - 60) : wa_h;
        int wx = (g_disp_cfg.win_x >= wa_rc.left - 100 && g_disp_cfg.win_x < wa_rc.right - 200)
               ? g_disp_cfg.win_x : (wa_rc.left + (wa_w - ww) / 2);
        int wy = (g_disp_cfg.win_y >= wa_rc.top  - 40  && g_disp_cfg.win_y < wa_rc.bottom - 120)
               ? g_disp_cfg.win_y : (wa_rc.top  + (wa_h - wh) / 2);
        SetWindowPos(hwnd, nullptr, wx, wy, ww, wh,
                     SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
        if (g_disp_cfg.maximized) ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    }
    display_apply_logical_relayout(hwnd);
    display_persist_current_window();
}

static bool ir_handle_wndproc_key(UINT msg, WPARAM wp, bool in_live_match);
static bool ir_handle_wndproc_lbuttondown(HWND game_hwnd, int px, int py, bool in_live_match);
static void ir_poll_ui_from_wndproc(bool force = false);
static bool dof_handle_keydown(WPARAM vk);
static void dof_poll_ui_from_wndproc(bool force = false);
static inline bool dof_is_hub_open();
static inline void dof_close_hub_from_outside_click();
static bool dof_nav_back_click(int phys_x, int phys_y);
static inline bool dof_av_is_enabled();
static inline void dof_autoverify_arm_timer_if_needed(HWND hwnd);
static void dof_autoverify_on_timer(HWND hwnd);
static inline bool eco_is_hub_open();
static inline void eco_close_hub_from_outside_click();
static bool eco_handle_keydown(WPARAM vk);
static bool eco_handle_char(HWND hwnd, WPARAM wp);
static void eco_poll_ui_from_wndproc(bool force = false);
static void eco_av_arm_timer_if_enabled(HWND hwnd);
static bool clv_is_enabled();
static void clv_arm_timer_if_needed(HWND hwnd);
static void clv_tick_on_game_thread();

static LRESULT CALLBACK display_hidpi_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (!g_disp_orig_wndproc) return DefWindowProcW(hwnd, msg, wp, lp);

    if (dof_av_is_enabled()) {
        dof_autoverify_arm_timer_if_needed(hwnd);
        if (msg == WM_TIMER && wp == 0xDF05u) {
            dof_autoverify_on_timer(hwnd);
            return 0;
        }
    }
    if (clv_is_enabled()) {
        clv_arm_timer_if_needed(hwnd);
        if (msg == WM_TIMER && wp == 0xC1A1u) {
            clv_tick_on_game_thread();
            return 0;
        }
    }
    eco_av_arm_timer_if_enabled(hwnd);

    switch (msg) {
        case WM_GETMINMAXINFO: {
            LRESULT r = CallWindowProcW(g_disp_orig_wndproc, hwnd, msg, wp, lp);
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lp);
            if (mmi) {
                // Remove 1600x1200 hard cap cleanly!
                mmi->ptMinTrackSize.x = 1024;
                mmi->ptMinTrackSize.y = 680;
                if (mmi->ptMaxTrackSize.x < 7680) mmi->ptMaxTrackSize.x = 7680;
                if (mmi->ptMaxTrackSize.y < 4320) mmi->ptMaxTrackSize.y = 4320;
            }
            return r;
        }
        case WM_ACTIVATEAPP: {
            bool focused = (wp != 0);
            hd2d_audio_set_app_focused(focused);
            if (focused) {
                hd2d_resync_if_active();
                menu_bg_resync_if_active();
                ir_poll_ui_from_wndproc(true);
                dof_poll_ui_from_wndproc(true);
                eco_poll_ui_from_wndproc(true);
            }
            break;
        }
        case WM_ACTIVATE: {
            bool focused = (LOWORD(wp) != WA_INACTIVE);
            if (focused) hdb_notify_user_input(hwnd);
            hd2d_audio_set_app_focused(focused);
            if (focused) {
                hd2d_resync_if_active();
                menu_bg_resync_if_active();
                ir_poll_ui_from_wndproc(true);
                dof_poll_ui_from_wndproc(true);
                eco_poll_ui_from_wndproc(true);
            }
            break;
        }
        case WM_SIZE: {
            if (!g_disp_in_relayout && wp != SIZE_MINIMIZED && g_disp_cfg.enabled) {
                int pw = static_cast<int>(LOWORD(lp));
                int ph = static_cast<int>(HIWORD(lp));
                if (pw >= 640 && ph >= 480) {
                    int lw = pw, lh = ph;
                    float eff = 1.0f;
                    display_compute_logical_size(pw, ph, g_disp_cfg.scale, &lw, &lh, &eff);
                    g_disp_phys_w.store(pw, std::memory_order_release);
                    g_disp_phys_h.store(ph, std::memory_order_release);
                    g_disp_log_w.store(lw, std::memory_order_release);
                    g_disp_log_h.store(lh, std::memory_order_release);
                    g_disp_active_scale.store(eff, std::memory_order_release);
                    if (g_disp_plat_ptr) {
                        uint8_t* pb = reinterpret_cast<uint8_t*>(g_disp_plat_ptr);
                        *reinterpret_cast<int16_t*>(pb + 0x9A) = 7680;
                        *reinterpret_cast<int16_t*>(pb + 0x9C) = 4320;
                    }
                    lp = MAKELPARAM(static_cast<uint16_t>(lw), static_cast<uint16_t>(lh));
                }
            }
            LRESULT sr = CallWindowProcW(g_disp_orig_wndproc, hwnd, msg, wp, lp);
            if (wp != SIZE_MINIMIZED) {
                // Bug 8 Fix: FM 2006's 0x00C68EA0 invalidates only logical (lw x lh) rect!
                // Invalidate full physical client area immediately (no erase flicker) + resync D2D overlays!
                InvalidateRect(hwnd, nullptr, FALSE);
                hd2d_resync_if_active();
                menu_bg_resync_if_active();
                ir_poll_ui_from_wndproc(true);
                dof_poll_ui_from_wndproc(true);
                eco_poll_ui_from_wndproc(true);
                if (!g_disp_in_relayout && g_disp_cfg.mode == DISP_MODE_WINDOWED &&
                    (wp == SIZE_MAXIMIZED || wp == SIZE_RESTORED)) {
                    g_disp_cfg.maximized = (wp == SIZE_MAXIMIZED);
                }
            }
            return sr;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP:
        case WM_MOUSEWHEEL: {
            // Docked UI Auto-Dismiss: parent window ONLY receives clicks OUTSIDE the docked DoF Hub
            // (Top Header, Left Sidebar, Bottom Footer / Continue). Close Hub AND pass click straight
            // through to FM 2006 (including HiDPI scaling!) so navigation works seamlessly in 1 click!
            // The native Back arrows only leave the added screen, the game stays where it was.
            if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MOUSEWHEEL) {
                hdb_notify_user_input(hwnd);
            } else if (msg == WM_MOUSEMOVE) {
                static DWORD s_last_move_notify = 0u;
                DWORD now_mv = GetTickCount();
                if ((now_mv - s_last_move_notify) >= 32u) {
                    s_last_move_notify = now_mv;
                    hdb_notify_user_input(hwnd);
                }
            }
            if (msg == WM_LBUTTONDOWN && dof_nav_back_click(static_cast<int16_t>(LOWORD(lp)), static_cast<int16_t>(HIWORD(lp)))) return 0;
            if (dof_is_hub_open() && (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN)) {
                dof_close_hub_from_outside_click();
            }
            if (eco_is_hub_open() && (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN)) {
                eco_close_hub_from_outside_click();
            }
            // Bug 4 Fix: Alt + LMB personal player heatmap (swallowed ONLY with Alt or on [SAVE PNG] / [Instant Result];
            // normal LMB always passes untouched to FM 2006!)
            if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONUP) {
                ir_poll_ui_from_wndproc(false);
                dof_poll_ui_from_wndproc(false);
                eco_poll_ui_from_wndproc(false);
            }
            if (msg == WM_LBUTTONDOWN) {
                int p_x = static_cast<int>(static_cast<int16_t>(LOWORD(lp)));
                int p_y = static_cast<int>(static_cast<int16_t>(HIWORD(lp)));
                bool alt_down = (GetKeyState(VK_MENU) & 0x8000) != 0;
                if (ir_handle_wndproc_lbuttondown(hwnd, p_x, p_y, hd2d_is_match_analytics_input_active())) {
                    return 0;
                }
                if (ana_handle_wndproc_lbuttondown(hwnd, p_x, p_y, alt_down)) {
                    return 0;
                }
            }
            if (msg != WM_MOUSEWHEEL && g_disp_cfg.enabled && display_get_active_scale() > 1.001f) {
                int px = static_cast<int>(static_cast<int16_t>(LOWORD(lp)));
                int py = static_cast<int>(static_cast<int16_t>(HIWORD(lp)));
                int lx = px, ly = py;
                display_phys_to_logical(px, py,
                                        g_disp_phys_w.load(std::memory_order_relaxed),
                                        g_disp_phys_h.load(std::memory_order_relaxed),
                                        g_disp_log_w.load(std::memory_order_relaxed),
                                        g_disp_log_h.load(std::memory_order_relaxed),
                                        &lx, &ly);
                lp = MAKELPARAM(static_cast<uint16_t>(lx), static_cast<uint16_t>(ly));
            }
            break;
        }
        case WM_CHAR:
            if (eco_handle_char(hwnd, wp)) return 0;
            break;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYUP: {
            if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
                hdb_notify_user_input(hwnd);
            }
            // Swallow Director of Football Hub (F9 outside match / Ctrl+Shift+D anywhere), Instant Result & MatchAnalytics hotkeys!
            if (msg == WM_KEYDOWN && dof_handle_keydown(wp)) {
                return 0;
            }
            if (msg == WM_KEYDOWN && eco_handle_keydown(wp)) {
                return 0;
            }
            if (ir_handle_wndproc_key(msg, wp, hd2d_is_match_analytics_input_active())) {
                return 0;
            }
            if (ana_handle_wndproc_key(msg, wp, lp, hd2d_is_match_analytics_input_active())) {
                return 0;
            }
            if (msg == WM_KEYUP || msg == WM_SYSKEYUP) break;
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool alt  = (GetKeyState(VK_MENU)    & 0x8000) != 0;
            if (g_disp_cfg.enabled && ctrl && alt) {
                float cur = g_disp_cfg.scale;
                float nxt = cur;
                if (wp == VK_OEM_PLUS || wp == VK_ADD) {
                    nxt = display_step_scale(cur, +1);
                } else if (wp == VK_OEM_MINUS || wp == VK_SUBTRACT) {
                    nxt = display_step_scale(cur, -1);
                } else if (wp == '0' || wp == VK_NUMPAD0) {
                    nxt = 1.0f;
                }
                if (fabsf(nxt - cur) > 0.01f) {
                    g_disp_cfg.scale = nxt;
                    display_apply_logical_relayout(hwnd);
                    display_persist_current_window();
                    log_newgame_diag("DISPLAY_HIDPI: live scale %.2fx -> %.2fx (phys=%dx%d log=%dx%d)",
                                     cur, nxt,
                                     g_disp_phys_w.load(), g_disp_phys_h.load(),
                                     g_disp_log_w.load(), g_disp_log_h.load());
                    return 0;
                }
            }
            // Alt+Enter toggles Borderless Fullscreen <-> Windowed cleanly!
            if (g_disp_cfg.enabled && alt && !ctrl && wp == VK_RETURN && (lp & 0x40000000) == 0) {
                int new_mode = (g_disp_cfg.mode == DISP_MODE_BORDERLESS)
                             ? DISP_MODE_WINDOWED : DISP_MODE_BORDERLESS;
                display_apply_mode_on_hwnd(hwnd, new_mode);
                return 0;
            }
            break;
        }
        case WM_EXITSIZEMOVE:
        case WM_CLOSE: {
            display_persist_current_window();
            break;
        }
        default:
            break;
    }
    return CallWindowProcW(g_disp_orig_wndproc, hwnd, msg, wp, lp);
}

static bool display_is_enabled() {
    return g_disp_cfg.enabled;
}

static int display_get_mode() {
    return g_disp_cfg.mode;
}

static void display_set_fullscreen_mode(HWND hwnd, bool want_fs) {
    display_apply_mode_on_hwnd(hwnd, want_fs ? DISP_MODE_BORDERLESS : DISP_MODE_WINDOWED);
}

static void display_register_window(void* plat, HWND hwnd, bool fm_requested_windowed) {
    if (!hwnd || !IsWindow(hwnd)) return;
    g_disp_plat_ptr = plat;
    g_disp_hwnd.store(hwnd, std::memory_order_release);

    if (!g_disp_orig_wndproc && g_disp_cfg.enabled) {
        WNDPROC prev = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&display_hidpi_wndproc)));
        if (prev && prev != &display_hidpi_wndproc) {
            g_disp_orig_wndproc = prev;
        }
    }
    if (!g_disp_cfg.enabled) return;

    // Bug 8 Fix: Apply startup window mode ONLY ONCE (never clobber back to borderless on subsequent SI_SET_MODE!)
    if (!g_disp_mode_initialized) {
        g_disp_mode_initialized = true;
        int resolved = display_resolve_startup_mode_pure(g_disp_cfg.mode, fm_requested_windowed, g_disp_cli_windowed);
        log_newgame_diag("DISPLAY_HIDPI: initial mode resolved=%d (ini=%d fm_win=%d cli_win=%d scale=%.2fx)",
                         resolved, g_disp_cfg.mode, fm_requested_windowed ? 1 : 0, g_disp_cli_windowed ? 1 : 0,
                         static_cast<double>(g_disp_cfg.scale));
        display_apply_mode_on_hwnd(hwnd, resolved);
    } else {
        // Keep physical/logical sync & 7680x4320 bounds intact without overriding user's current Windowed/Borderless mode!
        display_apply_logical_relayout(hwnd);
    }
}

static bool display_patch_iat_slot(uintptr_t iat_va, void* new_fn, void** out_orig) {
    DWORD old_p = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(iat_va), 4, PAGE_READWRITE, &old_p)) return false;
    void* cur = *reinterpret_cast<void**>(iat_va);
    if (out_orig) *out_orig = cur;
    *reinterpret_cast<void**>(iat_va) = new_fn;
    VirtualProtect(reinterpret_cast<void*>(iat_va), 4, old_p, &old_p);
    return true;
}

static void install_display_hidpi_hooks() {
    display_enable_per_monitor_dpi_v2();
    display_load_ini_config();
    if (!g_disp_cfg.enabled) {
        log_newgame_diag("Display HiDPI (Module 33): disabled via [Display] enabled=0 / FM2006_NO_HIDPI=1");
        return;
    }

    HMODULE gdi = GetModuleHandleA("gdi32.dll");
    if (gdi) {
        g_disp_SetBrushOrgEx     = reinterpret_cast<FnSetBrushOrgEx_t>(GetProcAddress(gdi, "SetBrushOrgEx"));
        g_disp_SetStretchBltMode = reinterpret_cast<FnSetStretchBltMode_t>(GetProcAddress(gdi, "SetStretchBltMode"));
    }

    bool ok_sdib = display_patch_iat_slot(VA_IAT_STRETCH_DIBITS,
                                          reinterpret_cast<void*>(&hook_iat_StretchDIBits),
                                          reinterpret_cast<void**>(&g_orig_iat_StretchDIBits));
    bool ok_gcr  = display_patch_iat_slot(VA_IAT_GET_CLIENT_RECT,
                                          reinterpret_cast<void*>(&hook_iat_GetClientRect),
                                          reinterpret_cast<void**>(&g_orig_iat_GetClientRect));

    // Skip all 6 startup license/logo splash slides ("small squares on launch") -> jump straight to Main Menu!
    bool ok_skip_intro = false;
    if (g_disp_cfg.skip_intro_slides) {
        static const uint8_t exp_splash[9] = { 0x66, 0xC7, 0x05, 0x38, 0x1E, 0x32, 0x01, 0x06, 0x00 };
        if (verify_bytes(VA_SI_SPLASH_SLIDE_COUNT, exp_splash, sizeof(exp_splash))) {
            static const uint8_t zero_slides[2] = { 0x00, 0x00 };
            patch_code_bytes(VA_SI_SPLASH_SLIDE_COUNT + 7u, zero_slides, 2);
            ok_skip_intro = true;
        }
    }

    log_newgame_diag("Display HiDPI (Module 33): installed (mode=%d scale=%.2fx sdib_iat=%d gcr_iat=%d small_fix=%d skip_intro=%d)",
                     g_disp_cfg.mode, g_disp_cfg.scale, ok_sdib ? 1 : 0, ok_gcr ? 1 : 0,
                     g_disp_cfg.fix_startup_small_screen ? 1 : 0, ok_skip_intro ? 1 : 0);
}
