// =============================================================================
// Module 40: Stylish Silent Looped HD 2D++ Main Menu Background Animation
// =============================================================================
// Main menu picture: a silent looped top view of a match drawn with Direct2D in the
// free area left of the menu column, on the skin's own backdrop.
//   * Lifecycle-locked strictly to FM 2006's INTRO_SCREEN (vt 0x00EA5BD4):
//       - Activates on INTRO_SCREEN::ctor (0x004CF330)
//       - Immediately hides on INTRO_SCREEN screen-close ('sccl' in 0x004CF670),
//         INTRO_SCREEN::dtor (0x004CF000), or whenever a match pitch opens!
//   * HiDPI-aware: transforms the logical rectangle via display_map_overlay_rect().
//   * Pure procedural looping choreography (22 players + ball), no audio, no Match
//     Engine impact, 100% click-through (HTTRANSPARENT).
//   * Controlled by [HD2D] menu_live_bg=1, menu_live_bg_scale=0.50 & kill-switch
//     FM2006_NO_MENU_BG=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <math.h>
#include <atomic>

static constexpr uintptr_t VA_MENU_INTRO_CTOR    = 0x004CF330u; // 5B: 56 6A 02 8B F1
static constexpr uintptr_t VA_MENU_INTRO_DTOR    = 0x004CF000u; // scalar deleting dtor (contains E8 at +3 -> patch vtable[0], NEVER raw tramp!)
static constexpr uintptr_t VA_MENU_INTRO_VTABLE0 = 0x00EA5BE4u; // INTRO_SCREEN primary vtable[0] == 0x004CF000
static constexpr uintptr_t VA_MENU_INTRO_EVT     = 0x004CF670u; // 5B: 56 8B 74 24 08

// Layout of the main menu, left of the button column: the pitch and the New Career card under it. Both have the same
// left and right edge, the pair is centred between the menu bar and the footer, and nothing depends on what is chosen
// in the card, so switching roles moves nothing.
struct MainMenuStackLayout {
    int canvas_x, canvas_y, canvas_w, canvas_h;       // the free area
    int hero_x,   hero_y,   hero_w,   hero_h;         // pitch
    int mode_x,   mode_y,   mode_w,   mode_h;         // card
    int gap_px;
};
static constexpr int MENU_CARD_H = 228;               // title, roles, philosophy, modules and the note, with room between them

static inline MainMenuStackLayout menu_ui_compute_layout_pure(int lw, int lh) {
    MainMenuStackLayout L{};
    constexpr int kTop = 98, kRightCol = 404, kFooter = 59, kGap = 14, kPad = 10;     // menu bar, button column, footer
    L.canvas_y = kTop;
    L.canvas_w = lw > kRightCol + 320 ? lw - kRightCol : 320;
    L.canvas_h = lh > kTop + kFooter + 260 ? lh - kTop - kFooter : 260;
    L.gap_px   = kGap;
    L.mode_h   = MENU_CARD_H;

    int hh = L.canvas_h - L.mode_h - kGap - 2 * kPad;
    if (hh < 120) hh = 120;
    int w = hh * 8 / 5;                               // a stadium is a little wider than its pitch
    int most = L.canvas_w * 74 / 100;
    if (most > 1540) most = 1540;
    if (w > most) w = most;
    if (w < 544) w = 544;                             // the card needs this for three columns of text
    if (w > L.canvas_w - 32) w = L.canvas_w - 32;
    if (hh > w * 5 / 8) hh = w * 5 / 8;

    L.hero_w = L.mode_w = w;
    L.hero_x = L.mode_x = (L.canvas_w - w) / 2;
    L.hero_h = hh;
    L.hero_y = kTop + (L.canvas_h - hh - kGap - L.mode_h) / 2;
    L.mode_y = L.hero_y + hh + kGap;
    return L;
}

static bool g_mbg_enabled = true;
static float g_mbg_scale = 0.50f; // retained for INI backwards-compatibility
static bool g_mbg_cfg_loaded = false;
static std::atomic<bool> g_mbg_dof_active_hint{ false };             // set by the save lock code; the layout no longer depends on the role
static std::atomic<bool> g_mbg_intro_active{ false };
static void dof_on_return_to_main_menu();
static void dof_on_start_new_game_menu();
static std::atomic<bool> g_mbg_thread_run{ false };
static std::atomic<HWND> g_mbg_child_hwnd{ nullptr };
static bool              g_mbg_cls_reg = false;
static HANDLE            g_mbg_thread = nullptr;

// The menu is clear while the intro screen (id 2) is in front with no menu, dialog or "Processing" panel over it.
static bool menu_bg_is_clear();

// =============================================================================
// 1. Pure Procedural 22-Player + Ball Tactical Choreography (Loop = 16.0s)
// =============================================================================
struct MenuAnimPlayer {
    float nx, ny;    // normalized pitch coordinates [0..1]
    float heading;   // radians
    uint8_t team;    // 0 = Home (emerald/gold), 1 = Away (crimson/white)
    uint8_t num;     // jersey number 1..11
};

struct MenuAnimFrame {
    MenuAnimPlayer players[22];
    float ball_nx, ball_ny, ball_z;
    float pass_from_x, pass_from_y;
    float pass_to_x,   pass_to_y;
    float pass_alpha;
};

static inline float mbg_smoothstep(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

// Pure unit-testable frame evaluator at time `sec` (loops seamlessly every 16.0 seconds!)
static inline void menu_bg_eval_frame(double sec, MenuAnimFrame* out) {
    if (!out) return;
    double cyc = fmod(sec, 16.0);
    if (cyc < 0.0) cyc += 16.0;
    float t = static_cast<float>(cyc);

    // 4-3-3 Home (attacking left -> right) vs 4-4-2 Away (defending right -> left)
    static const float kHomeBase[11][2] = {
        {0.055f, 0.50f}, // 1 GK
        {0.23f,  0.16f}, {0.20f, 0.38f}, {0.20f, 0.62f}, {0.23f, 0.84f}, // 2-5 Def
        {0.40f,  0.50f}, {0.50f, 0.30f}, {0.50f, 0.70f},                 // 6,8,10 Mid
        {0.68f,  0.17f}, {0.73f, 0.50f}, {0.68f, 0.83f},                 // 7,9,11 Fwd
    };
    static const float kAwayBase[11][2] = {
        {0.945f, 0.50f}, // 1 GK
        {0.78f,  0.18f}, {0.81f, 0.39f}, {0.81f, 0.61f}, {0.78f, 0.82f}, // 2-5 Def
        {0.60f,  0.20f}, {0.62f, 0.42f}, {0.62f, 0.58f}, {0.60f, 0.80f}, // 6-9 Mid
        {0.44f,  0.38f}, {0.44f, 0.62f},                                 // 10-11 Fwd
    };

    // Wave surge: Home builds from back (0..4s) -> midfield switch (4..8s) -> wing overlap & cutback (8..12s) -> shot & reset (12..16s)
    float surge = sinf((t / 16.0f) * 3.14159265f);
    float lat_shift = 0.055f * sinf((t / 16.0f) * 6.2831853f);

    for (int i = 0; i < 11; ++i) {
        float phase = static_cast<float>(i) * 0.73f;
        float push  = (i == 0) ? 0.015f : (0.11f * surge);
        float jx = 0.018f * sinf(t * 0.9f + phase);
        float jy = 0.022f * cosf(t * 0.8f + phase * 1.3f);

        out->players[i].nx   = kHomeBase[i][0] + push + jx;
        out->players[i].ny   = kHomeBase[i][1] + lat_shift * (i == 0 ? 0.2f : 1.0f) + jy;
        out->players[i].team = 0u;
        out->players[i].num  = static_cast<uint8_t>(i + 1);

        float apush = (i == 0) ? 0.01f : (0.09f * surge);
        out->players[11 + i].nx   = kAwayBase[i][0] + apush * 0.65f - jx * 0.8f;
        out->players[11 + i].ny   = kAwayBase[i][1] + lat_shift * 0.85f - jy * 0.8f;
        out->players[11 + i].team = 1u;
        out->players[11 + i].num  = static_cast<uint8_t>(i + 1);
    }

    // 8-segment looping ball passing sequence across Home players -> shot -> GK parry -> restart
    struct Seg { float t0, t1; int from_idx; int to_idx; bool is_lofted; };
    static const Seg kSegs[8] = {
        {  0.0f,  2.0f,  2,  5, false }, // CB -> DM
        {  2.0f,  4.0f,  5,  6, false }, // DM -> LCM
        {  4.0f,  6.2f,  6,  7, false }, // LCM -> RCM
        {  6.2f,  8.4f,  7, 10, true  }, // RCM -> RW diagonal switch
        {  8.4f, 10.6f, 10,  9, false }, // RW -> ST cutback
        { 10.6f, 12.2f,  9, 11, true  }, // ST shot -> Away GK!
        { 12.2f, 14.2f, 11, 14, true  }, // GK clearance -> Away RB
        { 14.2f, 16.0f, 14,  2, false }, // Turnover back to Home CB
    };

    int seg = 0;
    for (int i = 0; i < 8; ++i) {
        if (t >= kSegs[i].t0 && t < kSegs[i].t1) { seg = i; break; }
    }
    const auto& s = kSegs[seg];
    float u = mbg_smoothstep((t - s.t0) / (s.t1 - s.t0));
    float fx = out->players[s.from_idx].nx, fy = out->players[s.from_idx].ny;
    float tx = out->players[s.to_idx].nx,   ty = out->players[s.to_idx].ny;

    out->ball_nx     = fx + (tx - fx) * u;
    out->ball_ny     = fy + (ty - fy) * u;
    out->ball_z      = s.is_lofted ? (sinf(u * 3.14159265f) * 1.0f) : (sinf(u * 3.14159265f) * 0.15f);
    out->pass_from_x = fx; out->pass_from_y = fy;
    out->pass_to_x   = tx; out->pass_to_y   = ty;
    out->pass_alpha  = sinf(u * 3.14159265f) * 0.45f;

    // Orient every player smoothly toward the ball
    for (int i = 0; i < 22; ++i) {
        out->players[i].heading = atan2f(out->ball_ny - out->players[i].ny,
                                         out->ball_nx - out->players[i].nx);
    }
}

// =============================================================================
// 2. Child Direct2D Canvas (Zero Audio, Auto-Hides Outside Main Menu!)
// =============================================================================
static LRESULT CALLBACK menu_bg_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_NCHITTEST:     return HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_ERASEBKGND:    return 1;
        case WM_PAINT:         ValidateRect(hwnd, nullptr); return 0;
        default:               return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void menu_bg_sync_child_window(bool want_show) {
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (!parent || !IsWindow(parent)) return;

    HWND ch = g_mbg_child_hwnd.load(std::memory_order_acquire);
    if (want_show && !menu_bg_is_clear()) want_show = false;       // a dialog or another screen is in front
    if (!want_show) {
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            InvalidateRect(parent, nullptr, FALSE);
        }
        dof_poll_ui_from_wndproc(true);
        return;
    }

    // The window is the pitch itself: everything around it stays the game's own background.
    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 800 || lh < 560) {
        RECT crc{}; GetClientRect(parent, &crc);
        lw = crc.right - crc.left; lh = crc.bottom - crc.top;
    }
    if (lw < 760 || lh < 500) return;

    MainMenuStackLayout mlay = menu_ui_compute_layout_pure(lw, lh);

    int px = mlay.hero_x, py = mlay.hero_y, pw = mlay.hero_w, ph = mlay.hero_h;
    display_map_overlay_rect(static_cast<int16_t>(mlay.hero_x), static_cast<int16_t>(mlay.hero_y),
                             static_cast<int16_t>(mlay.hero_w), static_cast<int16_t>(mlay.hero_h),
                             &px, &py, &pw, &ph);
    if (pw < 320 || ph < 120) return;

    // Ensure parent has WS_CLIPCHILDREN so GDI never flickers over our D2D child!
    LONG pst = GetWindowLongW(parent, GWL_STYLE);
    if ((pst & WS_CLIPCHILDREN) == 0) {
        SetWindowLongW(parent, GWL_STYLE, pst | WS_CLIPCHILDREN);
    }

    if (!ch || !IsWindow(ch)) {
        static const wchar_t kCls[] = L"FM2006_MenuLiveBG_D2D";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_mbg_cls_reg) {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.style = CS_OWNDC;
            wc.lpfnWndProc = &menu_bg_wndproc;
            wc.hInstance = hInst;
            wc.lpszClassName = kCls;
            RegisterClassExW(&wc);
            g_mbg_cls_reg = true;
        }
        ch = CreateWindowExW(WS_EX_NOPARENTNOTIFY, kCls, L"",
                             WS_CHILD | WS_CLIPSIBLINGS,
                             px, py, pw, ph, parent, nullptr, hInst, nullptr);
        if (!ch) return;
        g_mbg_child_hwnd.store(ch, std::memory_order_release);
        // Keep backdrop strictly behind interactive Mode Switcher card (HWND_BOTTOM vs HWND_TOP!)
        SetWindowPos(ch, HWND_BOTTOM, px, py, pw, ph, SWP_NOACTIVATE);
    } else {
        RECT cur_w{};
        GetWindowRect(ch, &cur_w);
        MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cur_w), 2);
        if (cur_w.left != px || cur_w.top != py ||
            (cur_w.right - cur_w.left) != pw || (cur_w.bottom - cur_w.top) != ph) {
            SetWindowPos(ch, HWND_BOTTOM, px, py, pw, ph, SWP_NOACTIVATE);
        }
    }
    if (!IsWindowVisible(ch)) ShowWindow(ch, SW_SHOWNA);
    dof_poll_ui_from_wndproc(true);
}

static DWORD WINAPI menu_bg_render_thread(LPVOID);             // menu_stadium_mod.h: draws with the match module's renderer

// =============================================================================
// 3. INTRO_SCREEN Lifecycle Hooks (Auto-Show on Main Menu, Instant Auto-Hide!)
// =============================================================================
using IntroCtorFn = void*   (__thiscall*)(void* self);
using IntroDtorFn = void*   (__thiscall*)(void* self, uint32_t flags);
using IntroEvtFn  = uint8_t (__thiscall*)(void* self, uint32_t ev_id, void* ev_obj);

static IntroCtorFn g_orig_intro_ctor = nullptr;
static IntroDtorFn g_orig_intro_dtor = nullptr;
static IntroEvtFn  g_orig_intro_evt  = nullptr;

static bool menu_bg_is_clear() {
    if (!g_orig_intro_evt) return true;                            // unit tests run without the engine
    static DWORD since = 0u;
    FmView v;
    fm_view_read(&v);
    if (v.screen != 2 || v.sheet || v.dialog || v.busy) { since = 0u; return false; }
    // A closing dialog leaves the menu bare for a moment before the "Processing" panel comes up: wait until it stays so.
    const DWORD now = GetTickCount() | 1u;
    if (!since) since = now;
    return now - since >= 250u;
}

static void menu_bg_on_match_pitch_visible() {
    if (g_mbg_intro_active.exchange(false, std::memory_order_acq_rel)) {
        menu_bg_sync_child_window(false);
    }
}

static void menu_bg_resync_if_active() {
    if (g_mbg_enabled && g_mbg_intro_active.load(std::memory_order_acquire)) {
        menu_bg_sync_child_window(true);
    }
}

static void menu_bg_shutdown() {
    g_mbg_intro_active.store(false, std::memory_order_release);
    g_mbg_thread_run.store(false, std::memory_order_release);
    if (g_mbg_thread) {
        WaitForSingleObject(g_mbg_thread, 1500);
        CloseHandle(g_mbg_thread);
        g_mbg_thread = nullptr;
    }
    HWND ch = g_mbg_child_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) {
        DestroyWindow(ch);
    }
}

static void* __fastcall hook_menu_intro_ctor(void* self, void* /*edx*/) {
    void* r = g_orig_intro_ctor ? g_orig_intro_ctor(self) : self;
    dof_on_return_to_main_menu();
    if (g_mbg_enabled) {
        g_mbg_intro_active.store(true, std::memory_order_release);
        menu_bg_sync_child_window(true);
    }
    return r;
}

static void* __fastcall hook_menu_intro_dtor(void* self, void* /*edx*/, uint32_t flags) {
    g_mbg_intro_active.store(false, std::memory_order_release);
    menu_bg_sync_child_window(false);
    return g_orig_intro_dtor ? g_orig_intro_dtor(self, flags) : self;
}

static uint8_t __fastcall hook_menu_intro_evt(void* self, void* /*edx*/, uint32_t ev_id, void* ev_obj) {
    // Re-show & resync child HWND on 'shwn' (0x7368776E) or 'layo' (0x6C61796F) when Main Menu opens/returns!
    if (g_mbg_enabled && (ev_id == 0x7368776Eu || ev_id == 0x6C61796Fu)) {
        if (ev_id == 0x7368776Eu) dof_on_return_to_main_menu();
        g_mbg_intro_active.store(true, std::memory_order_release);
        menu_bg_sync_child_window(true);
    }
    // 0x7363636C ('sccl'), 'hidn' (0x6869646E), 'hidp' (0x68696470) or leaving intro for New/Load/Prefs/Network/ViewMatch!
    else if (ev_id == 0x7363636Cu || ev_id == 0x6869646Eu || ev_id == 0x68696470u ||
             ev_id == 0x4E455720u || ev_id == 0x4F504E3Fu ||
             ev_id == 0x50524546u || ev_id == 0x6A6F696Eu || ev_id == 0x72657375u ||
             ev_id == 0x4C51533Fu || ev_id == 0x504C534Du) {
        if (ev_id == 0x4E455720u) dof_on_start_new_game_menu();
        g_mbg_intro_active.store(false, std::memory_order_release);
        menu_bg_sync_child_window(false);
    }
    return g_orig_intro_evt ? g_orig_intro_evt(self, ev_id, ev_obj) : 0u;
}

// The game keeps one skin cache per user, and every entry in it names the folder it was read from. It never checks
// that name, so a cache left by another copy of the game would bring that copy's colours and screens along.
static bool menu_skin_same_folder(const wchar_t* a, const wchar_t* b) {
    BY_HANDLE_FILE_INFORMATION fi[2] = {};
    const wchar_t* p[2] = { a, b };
    for (int i = 0; i < 2; ++i) {
        HANDLE h = CreateFileW(p[i], 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        const BOOL ok = GetFileInformationByHandle(h, &fi[i]);
        CloseHandle(h);
        if (!ok) return false;
    }
    return fi[0].dwVolumeSerialNumber == fi[1].dwVolumeSerialNumber && fi[0].nFileIndexHigh == fi[1].nFileIndexHigh && fi[0].nFileIndexLow == fi[1].nFileIndexLow;
}

static bool menu_skin_cache_is_foreign(const wchar_t* dat, const wchar_t* exe_dir) {
    static constexpr DWORD kHead = 131072u;                        // the first entry sits within the first ten kilobytes
    HANDLE h = CreateFileW(dat, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    uint8_t* b = static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, kHead));
    DWORD n = 0;
    const bool ok = b && ReadFile(h, b, kHead, &n, nullptr);
    CloseHandle(h);
    wchar_t got[MAX_PATH] = {};                                    // "C:/Games/FM2006" out of "HOST/C:/Games/FM2006/data/skins/..."
    for (DWORD i = 0; ok && i + 8u < n && !got[0]; ++i) {
        const bool letter = (b[i] | 0x20u) >= 'a' && (b[i] | 0x20u) <= 'z';
        if (!letter || b[i + 1] || b[i + 2] != ':' || b[i + 3] || b[i + 4] != '/' || b[i + 5]) continue;
        int k = 0;
        for (DWORD j = i; j + 1u < n && k < MAX_PATH - 1; j += 2u) {
            const wchar_t c = static_cast<wchar_t>(b[j] | (b[j + 1] << 8));
            if (c < 0x20) break;
            got[k++] = c;
        }
        got[k] = L'\0';
        wchar_t* end = wcsstr(got, L"/data");
        if (end) *end = L'\0'; else got[0] = L'\0';
    }
    if (b) HeapFree(GetProcessHeap(), 0, b);
    if (!got[0]) return false;                                     // nothing to go by: leave the cache alone
    for (wchar_t* p = got; *p; ++p) if (*p == L'/') *p = L'\\';
    return CompareStringOrdinal(got, -1, exe_dir, -1, TRUE) != CSTR_EQUAL && !menu_skin_same_folder(got, exe_dir);
}

// Fast 256 KB header scan for polluted skin caches containing leaked "graphics_eras/"
// or "era_overrides/" entries (e.g. 1999_00 config.xml scanned into modern 2024/25 cache).
static bool menu_skin_cache_has_era_pollution(const wchar_t* dat_path) {
    HANDLE hf = CreateFileW(dat_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    static const wchar_t kPat1[] = L"graphics_eras/";
    static const wchar_t kPat2[] = L"era_overrides/";
    constexpr size_t kChunk = 262144u; // 256 KB (1999_00 leaks appear at +0x3800!)
    uint8_t* buf = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, kChunk));
    bool found = false;
    if (buf) {
        DWORD rd = 0;
        if (ReadFile(hf, buf, static_cast<DWORD>(kChunk), &rd, nullptr) && rd >= 32u) {
            auto has_u16 = [&](const wchar_t* needle, size_t nchars) -> bool {
                const uint8_t* nb = reinterpret_cast<const uint8_t*>(needle);
                size_t nbytes = nchars * 2u;
                if (rd < nbytes) return false;
                for (DWORD i = 0; i + nbytes <= rd; i += 2u) {
                    if (memcmp(buf + i, nb, nbytes) == 0) return true;
                }
                return false;
            };
            found = has_u16(kPat1, 14u) || has_u16(kPat2, 14u);
        }
        HeapFree(GetProcessHeap(), 0, buf);
    }
    CloseHandle(hf);
    return found;
}

// Bug 7 Fix + Module 54 Skin Cache Guard: Automatic stale/polluted skin cache invalidator
// (strictly touches ONLY Documents\Sports Interactive\Football Manager 2006\cache\<lang>\*.dat;
// NEVER touches user saves in games\!). Guarantees updated skin assets & zero leaked era entries!
static void menu_skin_refresh_stale_cache() {
    wchar_t exe_dir[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exe_dir, MAX_PATH) == 0) return;
    wchar_t* sl = wcsrchr(exe_dir, L'\\');
    if (!sl) return;
    *sl = L'\0';

    static const wchar_t* kCheckFiles[11] = {
        L"\\data\\skins\\fm2006_modern_wide\\settings\\themes",
        L"\\data\\skins\\fm2006_modern_wide\\fm2006_modern_wide.xml",
        L"\\data\\skins\\fm2006_modern_wide\\screens\\intro.xml",
        L"\\data\\skins\\fm2006_modern_wide\\panels\\header.xml",
        L"\\data\\skins\\fm2006_modern_wide\\settings\\colours.xml",
        L"\\data\\skins\\fm2006_modern_wide\\settings\\fm colours.xml",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\setup\\new_game.png",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\setup\\background.png",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\navigation\\titlepanel_middle.png",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\navigation\\titlebar_middle.png",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\navigation\\titlebar_mainmenu_middle.png"
    };
    ULONGLONG newest_skin = 0;
    for (int i = 0; i < 11; ++i) {
        wchar_t fp[MAX_PATH] = {};
        _snwprintf(fp, MAX_PATH - 1, L"%ls%ls", exe_dir, kCheckFiles[i]);
        WIN32_FILE_ATTRIBUTE_DATA fad{};
        if (GetFileAttributesExW(fp, GetFileExInfoStandard, &fad)) {
            ULONGLONG ft = (static_cast<ULONGLONG>(fad.ftLastWriteTime.dwHighDateTime) << 32) |
                           static_cast<ULONGLONG>(fad.ftLastWriteTime.dwLowDateTime);
            if (ft > newest_skin) newest_skin = ft;
        }
    }

    wchar_t prof[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"USERPROFILE", prof, MAX_PATH) == 0) return;
    wchar_t cache_root[MAX_PATH] = {};
    _snwprintf(cache_root, MAX_PATH - 1, L"%ls\\Documents\\Sports Interactive\\Football Manager 2006\\cache", prof);

    wchar_t pat[MAX_PATH] = {};
    _snwprintf(pat, MAX_PATH - 1, L"%ls\\*", cache_root);
    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;

        wchar_t dpat[MAX_PATH] = {};
        _snwprintf(dpat, MAX_PATH - 1, L"%ls\\%ls\\*.dat", cache_root, fd.cFileName);
        WIN32_FIND_DATAW dfd{};
        HANDLE hdf = FindFirstFileW(dpat, &dfd);
        if (hdf == INVALID_HANDLE_VALUE) continue;
        do {
            if (dfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            wchar_t dat_p[MAX_PATH] = {};
            _snwprintf(dat_p, MAX_PATH - 1, L"%ls\\%ls\\%ls", cache_root, fd.cFileName, dfd.cFileName);
            bool is_mw = (_wcsicmp(dfd.cFileName, L"fm2006_modern_wide.dat") == 0);
            ULONGLONG dft = (static_cast<ULONGLONG>(dfd.ftLastWriteTime.dwHighDateTime) << 32) |
                            static_cast<ULONGLONG>(dfd.ftLastWriteTime.dwLowDateTime);
            bool polluted = menu_skin_cache_has_era_pollution(dat_p);
            bool stale_mw = is_mw && newest_skin != 0 && (dft < newest_skin || menu_skin_cache_is_foreign(dat_p, exe_dir));
            if (polluted || stale_mw) {
                if (DeleteFileW(dat_p)) {
                    char lang_a[64] = {}, fn_a[96] = {};
                    WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, lang_a, sizeof(lang_a), nullptr, nullptr);
                    WideCharToMultiByte(CP_UTF8, 0, dfd.cFileName, -1, fn_a, sizeof(fn_a), nullptr, nullptr);
                    log_newgame_diag("SKIN_CACHE_REFRESH: invalidated %s '%s\\%s' so graphics & skin reload cleanly",
                                     polluted ? "era-polluted" : "stale", lang_a, fn_a);
                }
            }
        } while (FindNextFileW(hdf, &dfd));
        FindClose(hdf);
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

static void install_menu_bg_anim_hooks() {
    if (g_mbg_cfg_loaded) return;
    g_mbg_cfg_loaded = true;
    g_mbg_enabled = true;
    menu_skin_refresh_stale_cache();

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_MENU_BG", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_mbg_enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&install_menu_bg_anim_hooks), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_mbg_enabled = GetPrivateProfileIntA("HD2D", "menu_live_bg", 1, ini_path) != 0;
                char sc_buf[32] = {};
                if (GetPrivateProfileStringA("HD2D", "menu_live_bg_scale", "0.50", sc_buf, sizeof(sc_buf), ini_path) > 0) {
                    float parsed = static_cast<float>(atof(sc_buf));
                    if (parsed >= 0.30f && parsed <= 1.00f) g_mbg_scale = parsed;
                }
            }
        }
    }

    if (!g_mbg_enabled) {
        log_newgame_diag("Main Menu Live HD 2D++ BG (Module 40): disabled via [HD2D] menu_live_bg=0 / FM2006_NO_MENU_BG=1");
        return;
    }

    static const uint8_t exp_ctor[5] = { 0x56, 0x6A, 0x02, 0x8B, 0xF1 };
    static const uint8_t exp_evt[5]  = { 0x56, 0x8B, 0x74, 0x24, 0x08 };
    g_orig_intro_ctor = reinterpret_cast<IntroCtorFn>(
        install_hook(VA_MENU_INTRO_CTOR, exp_ctor, sizeof(exp_ctor),
                     reinterpret_cast<void*>(&hook_menu_intro_ctor), true));
    g_orig_intro_evt = reinterpret_cast<IntroEvtFn>(
        install_hook(VA_MENU_INTRO_EVT, exp_evt, sizeof(exp_evt),
                     reinterpret_cast<void*>(&hook_menu_intro_evt), true));

    // Zero-trampoline vtable[0] hook on INTRO_SCREEN (0x00EA5BE4 == 0x004CF000)!
    // Prevents any E8 rel32 call corruption when leaving Main Menu -> Preferences.
    uint32_t cur_vt0 = *reinterpret_cast<const uint32_t*>(VA_MENU_INTRO_VTABLE0);
    if (cur_vt0 == VA_MENU_INTRO_DTOR) {
        DWORD old_p = 0;
        if (VirtualProtect(reinterpret_cast<void*>(VA_MENU_INTRO_VTABLE0), 4, PAGE_READWRITE, &old_p)) {
            g_orig_intro_dtor = reinterpret_cast<IntroDtorFn>(VA_MENU_INTRO_DTOR);
            *reinterpret_cast<uint32_t*>(VA_MENU_INTRO_VTABLE0) =
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&hook_menu_intro_dtor));
            VirtualProtect(reinterpret_cast<void*>(VA_MENU_INTRO_VTABLE0), 4, old_p, &old_p);
        }
    }

    g_mbg_thread_run.store(true, std::memory_order_release);
    g_mbg_thread = CreateThread(nullptr, 0, &menu_bg_render_thread, nullptr, 0, nullptr);
    log_newgame_diag("Main Menu Live HD 2D++ BG (Module 40): installed (ctor=%d evt=%d dtor_vt=%d thread=%d, scale=%.2f, silent=1)",
                     g_orig_intro_ctor ? 1 : 0, g_orig_intro_evt ? 1 : 0,
                     g_orig_intro_dtor ? 1 : 0, g_mbg_thread ? 1 : 0, static_cast<double>(g_mbg_scale));
}
