// =============================================================================
// Module 40: Stylish Silent Looped HD 2D++ Main Menu Background Animation
//            (v0.4.0-beta)
// =============================================================================
// Renders a sleek, 100% SILENT (0 audio!), 60 FPS hardware-accelerated Direct2D
// floodlit night-match HD 2D++ tactical football showcase inside a compact
// broadcast Picture-in-Picture window on the Main Menu's lower-left canvas
// (roughly half the old full-hero size, leaving the Main Menu artwork, top logo,
// bottom-left version line, and right 380px menu column 100% crisp & open!).
//   * Lifecycle-locked strictly to FM 2006's INTRO_SCREEN (vt 0x00EA5BD4):
//       - Activates on INTRO_SCREEN::ctor (0x004CF330)
//       - Immediately hides on INTRO_SCREEN screen-close ('sccl' in 0x004CF670),
//         INTRO_SCREEN::dtor (0x004CF000), or whenever a match pitch opens!
//   * HiDPI-aware: transforms logical card rect via display_map_overlay_rect()
//     -> renders natively at 1080p / 1440p / 4K with scalable header & pitch!
//   * Pure procedural looping tactical choreography (22 tokens + moving ball +
//     glowing passing lanes + subtle floodlight vignette + crisp pitch & nets).
//   * Zero audio, zero Match Engine impact, 100% click-through (HTTRANSPARENT).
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

static bool g_mbg_enabled = true;
static float g_mbg_scale = 0.50f; // compact ~half-size broadcast window by default [0.30..1.00]
static bool g_mbg_cfg_loaded = false;
static std::atomic<bool> g_mbg_intro_active{ false };
static std::atomic<bool> g_mbg_thread_run{ false };
static std::atomic<HWND> g_mbg_child_hwnd{ nullptr };
static bool              g_mbg_cls_reg = false;
static HANDLE            g_mbg_thread = nullptr;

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
    if (!want_show) {
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            InvalidateRect(parent, nullptr, FALSE);
        }
        dof_poll_ui_from_wndproc(true);
        return;
    }

    // Compact HD 2D++ showcase window sits cleanly in the lower-left of the canvas,
    // leaving the right 394px menu column, upper artwork/logo, and bottom-left version
    // line completely unobstructed. Default scale=0.50 -> ~half width & half height!
    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 900 || lh < 600) return;

    int avail_w = lw - 394;
    int avail_h = lh - 64;
    if (avail_w < 420 || avail_h < 300) return;

    float sc = g_mbg_scale;
    if (sc < 0.30f) sc = 0.30f;
    if (sc > 1.00f) sc = 1.00f;

    int hero_lw = 0, hero_lh = 0, hero_lx = 14, hero_ly = 14;
    if (sc >= 0.88f) {
        // Full-hero legacy layout if user explicitly sets menu_live_bg_scale >= 0.88
        hero_lw = avail_w;
        hero_lh = lh - 52;
        hero_lx = 14;
        hero_ly = 14;
    } else {
        int max_w = static_cast<int>(avail_w * sc + 0.5f);
        int max_h = static_cast<int>(avail_h * sc + 0.5f);
        if (max_w < 360) max_w = (avail_w > 384) ? 360 : (avail_w - 24);
        if (max_h < 236) max_h = 236;

        // Crisp 1.56:1 broadcast stadium monitor aspect (header strip + 1.58:1 turf)
        hero_lw = max_w;
        hero_lh = static_cast<int>(static_cast<float>(hero_lw) / 1.56f + 0.5f);
        if (hero_lh > max_h) {
            hero_lh = max_h;
            hero_lw = static_cast<int>(static_cast<float>(hero_lh) * 1.56f + 0.5f);
            if (hero_lw > max_w) hero_lw = max_w;
        }

        int margin_x = lw / 48;
        if (margin_x < 20) margin_x = 20;
        if (margin_x > 40) margin_x = 40;
        int margin_b = lh / 18;
        if (margin_b < 44) margin_b = 44;
        if (margin_b > 62) margin_b = 62;

        hero_lx = margin_x;
        hero_ly = lh - hero_lh - margin_b;
        if (hero_ly < 18) hero_ly = 18;
        if (hero_lx + hero_lw > avail_w - 8) {
            hero_lx = (avail_w - hero_lw) / 2;
            if (hero_lx < 12) hero_lx = 12;
        }
    }

    int px = hero_lx, py = hero_ly, pw = hero_lw, ph = hero_lh;
    display_map_overlay_rect(static_cast<int16_t>(hero_lx), static_cast<int16_t>(hero_ly),
                             static_cast<int16_t>(hero_lw), static_cast<int16_t>(hero_lh),
                             &px, &py, &pw, &ph);
    if (pw < 260 || ph < 170) return;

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
    } else {
        RECT cur_w{};
        GetWindowRect(ch, &cur_w);
        MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cur_w), 2);
        if (cur_w.left != px || cur_w.top != py ||
            (cur_w.right - cur_w.left) != pw || (cur_w.bottom - cur_w.top) != ph) {
            SetWindowPos(ch, HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
        }
    }
    if (!IsWindowVisible(ch)) ShowWindow(ch, SW_SHOWNA);
    dof_poll_ui_from_wndproc(true);
}

static DWORD WINAPI menu_bg_render_thread(LPVOID) {
    HMODULE hOle32 = LoadLibraryA("ole32.dll");
    using FnCoInitEx = HRESULT (WINAPI*)(LPVOID, DWORD);
    using FnCoUninit = void (WINAPI*)();
    auto pCoInit   = hOle32 ? reinterpret_cast<FnCoInitEx>(GetProcAddress(hOle32, "CoInitializeEx")) : nullptr;
    auto pCoUninit = hOle32 ? reinterpret_cast<FnCoUninit>(GetProcAddress(hOle32, "CoUninitialize")) : nullptr;
    if (pCoInit) pCoInit(nullptr, COINIT_APARTMENTTHREADED);
    HMODULE hD2D = LoadLibraryA("d2d1.dll");
    HMODULE hDW  = LoadLibraryA("dwrite.dll");
    using FnD2DCreateFactory = HRESULT (WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
    using FnDWCreateFactory  = HRESULT (WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
    auto pD2DCreate = hD2D ? reinterpret_cast<FnD2DCreateFactory>(GetProcAddress(hD2D, "D2D1CreateFactory")) : nullptr;
    auto pDWCreate  = hDW  ? reinterpret_cast<FnDWCreateFactory>(GetProcAddress(hDW, "DWriteCreateFactory")) : nullptr;

    static const IID kIID_D2D1Factory =
        { 0x06152247, 0x6f50, 0x465a, { 0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07 } };
    static const IID kIID_DWriteFactory =
        { 0xb859ee5a, 0xd838, 0x4b5b, { 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48 } };

    ID2D1Factory* factory = nullptr;
    IDWriteFactory* dw_fac = nullptr;
    IDWriteTextFormat* tf_title = nullptr;
    IDWriteTextFormat* tf_sub   = nullptr;
    float tf_cached_hdr_h = 0.0f;
    if (pD2DCreate) pD2DCreate(D2D1_FACTORY_TYPE_SINGLE_THREADED, kIID_D2D1Factory, nullptr, reinterpret_cast<void**>(&factory));
    if (pDWCreate) {
        pDWCreate(DWRITE_FACTORY_TYPE_SHARED, kIID_DWriteFactory, reinterpret_cast<IUnknown**>(&dw_fac));
    }

    ID2D1HwndRenderTarget* rt = nullptr;
    ID2D1SolidColorBrush* br  = nullptr;
    HWND rt_hwnd = nullptr;
    uint32_t rt_w = 0, rt_h = 0;

    LARGE_INTEGER fq{}, t0{};
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);

    while (g_mbg_thread_run.load(std::memory_order_acquire) && factory) {
        bool want = g_mbg_enabled && g_mbg_intro_active.load(std::memory_order_acquire);
        HWND ch = g_mbg_child_hwnd.load(std::memory_order_acquire);
        if (!want || !ch || !IsWindow(ch) || !IsWindowVisible(ch)) {
            if (br) { br->Release(); br = nullptr; }
            if (rt) { rt->Release(); rt = nullptr; rt_hwnd = nullptr; rt_w = 0; rt_h = 0; }
            Sleep(50);
            continue;
        }

        RECT rc{};
        if (!GetClientRect(ch, &rc)) { Sleep(30); continue; }
        uint32_t w = static_cast<uint32_t>(rc.right - rc.left);
        uint32_t h = static_cast<uint32_t>(rc.bottom - rc.top);
        if (w < 120 || h < 100) { Sleep(30); continue; }

        if (!rt || rt_hwnd != ch) {
            if (br) { br->Release(); br = nullptr; }
            if (rt) { rt->Release(); rt = nullptr; }
            D2D1_RENDER_TARGET_PROPERTIES rtp = D2D1::RenderTargetProperties();
            D2D1_HWND_RENDER_TARGET_PROPERTIES hrtp =
                D2D1::HwndRenderTargetProperties(ch, D2D1::SizeU(w, h), D2D1_PRESENT_OPTIONS_IMMEDIATELY);
            if (SUCCEEDED(factory->CreateHwndRenderTarget(rtp, hrtp, &rt)) && rt) {
                rt->SetDpi(96.0f, 96.0f);
                rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &br);
                rt_hwnd = ch; rt_w = w; rt_h = h;
            }
        } else if (rt_w != w || rt_h != h) {
            rt->Resize(D2D1::SizeU(w, h));
            rt_w = w; rt_h = h;
        }
        if (!rt || !br) { Sleep(50); continue; }

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double sec = static_cast<double>(now.QuadPart - t0.QuadPart) / static_cast<double>(fq.QuadPart);

        MenuAnimFrame fr{};
        menu_bg_eval_frame(sec, &fr);

        float fw = static_cast<float>(w), fh = static_cast<float>(h);

        // Sleek proportional broadcast top bar (zero overlap with stadium/pitch!)
        float hdr_h = fh * 0.082f;
        if (hdr_h < 28.0f) hdr_h = 28.0f;
        if (hdr_h > 46.0f) hdr_h = 46.0f;

        if (dw_fac && (!tf_title || !tf_sub || fabsf(hdr_h - tf_cached_hdr_h) > 1.5f)) {
            if (tf_title) { tf_title->Release(); tf_title = nullptr; }
            if (tf_sub)   { tf_sub->Release();   tf_sub   = nullptr; }
            float fz_title = hdr_h * 0.40f;
            if (fz_title < 11.5f) fz_title = 11.5f;
            if (fz_title > 18.0f) fz_title = 18.0f;
            float fz_sub = hdr_h * 0.31f;
            if (fz_sub < 9.5f) fz_sub = 9.5f;
            if (fz_sub > 14.0f) fz_sub = 14.0f;
            dw_fac->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                     DWRITE_FONT_STRETCH_NORMAL, fz_title, L"en-us", &tf_title);
            dw_fac->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                     DWRITE_FONT_STRETCH_NORMAL, fz_sub, L"en-us", &tf_sub);
            if (tf_title) tf_title->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (tf_sub) {
                tf_sub->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                tf_sub->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            }
            tf_cached_hdr_h = hdr_h;
        }

        // Compute stadium pitch bounds strictly below the header bar
        float body_top = hdr_h;
        float body_h   = fh - hdr_h;
        float pad_x = fw * 0.052f, pad_y = body_h * 0.068f;
        if (pad_x < 16.0f) pad_x = 16.0f;
        if (pad_y < 14.0f) pad_y = 14.0f;
        float pw = fw - pad_x * 2.0f;
        float ph = body_h - pad_y * 2.0f;
        // Maintain clean 1.58:1 football pitch aspect inside the compact monitor card
        if (pw / ph > 1.62f) { float nw = ph * 1.58f; pad_x = (fw - nw) * 0.5f; pw = nw; }
        else if (pw / ph < 1.46f) { float nh = pw / 1.56f; pad_y = (body_h - nh) * 0.5f; ph = nh; }
        float pitch_y = body_top + pad_y;
        auto px_of = [&](float nx) { return pad_x + nx * pw; };
        auto py_of = [&](float ny) { return pitch_y + ny * ph; };

        float ring = ph * 0.044f;
        if (ring < 8.0f) ring = 8.0f;
        if (ring > 18.0f) ring = 18.0f;
        float line_w = ph * 0.0040f;
        if (line_w < 1.15f) line_w = 1.15f;
        if (line_w > 2.0f)  line_w = 2.0f;

        rt->BeginDraw();
        // 1. Deep night-stadium broadcast monitor surround
        rt->Clear(D2D1::ColorF(0.039f, 0.063f, 0.098f, 1.0f));

        // Subtle tiered stadium terrace shell
        br->SetColor(D2D1::ColorF(0.068f, 0.106f, 0.156f, 1.0f));
        rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(pad_x - ring, pitch_y - ring,
                                                               pad_x + pw + ring, pitch_y + ph + ring), 10.0f, 10.0f), br);
        br->SetColor(D2D1::ColorF(0.18f, 0.28f, 0.39f, 0.65f));
        rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(pad_x - ring, pitch_y - ring,
                                                               pad_x + pw + ring, pitch_y + ph + ring), 10.0f, 10.0f), br, 1.25f);

        // Subtle perimeter advertising board segments along top & bottom touchlines
        float ad_h = ring * 0.28f;
        if (ad_h < 2.5f) ad_h = 2.5f;
        float ad_gap = ring * 0.30f;
        for (int b = 0; b < 6; ++b) {
            float x0 = pad_x + (pw / 6.0f) * b + 2.0f;
            float x1 = pad_x + (pw / 6.0f) * (b + 1) - 2.0f;
            if ((b & 1) == 0) br->SetColor(D2D1::ColorF(0.10f, 0.24f, 0.42f, 0.72f));
            else              br->SetColor(D2D1::ColorF(0.32f, 0.12f, 0.18f, 0.68f));
            rt->FillRectangle(D2D1::RectF(x0, pitch_y - ad_gap - ad_h, x1, pitch_y - ad_gap), br);
            rt->FillRectangle(D2D1::RectF(x0, pitch_y + ph + ad_gap, x1, pitch_y + ph + ad_gap + ad_h), br);
        }

        // 2. Lush HD 2D++ mowed turf stripes (night floodlit emerald)
        constexpr int kStripes = 16;
        float sw = pw / kStripes;
        for (int i = 0; i < kStripes; ++i) {
            bool light = (i & 1) == 0;
            br->SetColor(light ? D2D1::ColorF(0.112f, 0.290f, 0.148f, 1.0f)
                               : D2D1::ColorF(0.094f, 0.254f, 0.130f, 1.0f));
            rt->FillRectangle(D2D1::RectF(pad_x + i * sw, pitch_y, pad_x + (i + 1) * sw + 0.5f, pitch_y + ph), br);
        }

        // Subtle corner floodlight glow accents
        float fl_r = ph * 0.18f;
        br->SetColor(D2D1::ColorF(0.82f, 0.92f, 1.0f, 0.045f));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x, pitch_y), fl_r, fl_r), br);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x + pw, pitch_y), fl_r, fl_r), br);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x, pitch_y + ph), fl_r, fl_r), br);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x + pw, pitch_y + ph), fl_r, fl_r), br);

        // 3. Crisp HD 2D++ pitch lines, penalty areas, spots, center circle & goals
        br->SetColor(D2D1::ColorF(0.92f, 0.96f, 0.94f, 0.80f));
        rt->DrawRectangle(D2D1::RectF(pad_x, pitch_y, pad_x + pw, pitch_y + ph), br, line_w * 1.05f);
        rt->DrawLine(D2D1::Point2F(px_of(0.5f), pitch_y), D2D1::Point2F(px_of(0.5f), pitch_y + ph), br, line_w);
        float cr = ph * 0.145f;
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(px_of(0.5f), py_of(0.5f)), cr, cr), br, line_w);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(px_of(0.5f), py_of(0.5f)), line_w * 1.4f, line_w * 1.4f), br);
        // Penalty boxes, 6-yard boxes & penalty spots
        float pbox_w = pw * 0.155f, pbox_h = ph * 0.56f;
        float gbox_w = pw * 0.055f, gbox_h = ph * 0.26f;
        rt->DrawRectangle(D2D1::RectF(pad_x, py_of(0.5f) - pbox_h * 0.5f, pad_x + pbox_w, py_of(0.5f) + pbox_h * 0.5f), br, line_w);
        rt->DrawRectangle(D2D1::RectF(pad_x + pw - pbox_w, py_of(0.5f) - pbox_h * 0.5f, pad_x + pw, py_of(0.5f) + pbox_h * 0.5f), br, line_w);
        rt->DrawRectangle(D2D1::RectF(pad_x, py_of(0.5f) - gbox_h * 0.5f, pad_x + gbox_w, py_of(0.5f) + gbox_h * 0.5f), br, line_w * 0.88f);
        rt->DrawRectangle(D2D1::RectF(pad_x + pw - gbox_w, py_of(0.5f) - gbox_h * 0.5f, pad_x + pw, py_of(0.5f) + gbox_h * 0.5f), br, line_w * 0.88f);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x + pw * 0.108f, py_of(0.5f)), line_w * 1.15f, line_w * 1.15f), br);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(pad_x + pw * 0.892f, py_of(0.5f)), line_w * 1.15f, line_w * 1.15f), br);
        // Goal nets (left & right)
        float goal_d = pw * 0.024f, goal_h = ph * 0.140f;
        br->SetColor(D2D1::ColorF(0.85f, 0.92f, 0.96f, 0.34f));
        rt->FillRectangle(D2D1::RectF(pad_x - goal_d, py_of(0.5f) - goal_h * 0.5f, pad_x, py_of(0.5f) + goal_h * 0.5f), br);
        rt->FillRectangle(D2D1::RectF(pad_x + pw, py_of(0.5f) - goal_h * 0.5f, pad_x + pw + goal_d, py_of(0.5f) + goal_h * 0.5f), br);
        br->SetColor(D2D1::ColorF(0.95f, 0.98f, 1.0f, 0.88f));
        rt->DrawRectangle(D2D1::RectF(pad_x - goal_d, py_of(0.5f) - goal_h * 0.5f, pad_x, py_of(0.5f) + goal_h * 0.5f), br, line_w * 1.1f);
        rt->DrawRectangle(D2D1::RectF(pad_x + pw, py_of(0.5f) - goal_h * 0.5f, pad_x + pw + goal_d, py_of(0.5f) + goal_h * 0.5f), br, line_w * 1.1f);

        // 4. Subtle glowing tactical passing lane
        if (fr.pass_alpha > 0.02f) {
            br->SetColor(D2D1::ColorF(0.22f, 0.78f, 0.98f, fr.pass_alpha));
            rt->DrawLine(D2D1::Point2F(px_of(fr.pass_from_x), py_of(fr.pass_from_y)),
                         D2D1::Point2F(px_of(fr.pass_to_x),   py_of(fr.pass_to_y)), br, line_w * 1.35f);
        }

        // 5. 22 HD 2D++ Player Tokens with soft drop shadows & directional rim pointers
        float tr = ph * 0.0255f;
        if (tr < 5.0f)  tr = 5.0f;
        if (tr > 11.0f) tr = 11.0f;
        float rim_dot_r = tr * 0.28f;
        if (rim_dot_r < 1.7f) rim_dot_r = 1.7f;
        for (int i = 0; i < 22; ++i) {
            const auto& p = fr.players[i];
            float cx = px_of(p.nx), cy = py_of(p.ny);
            // Ground shadow
            br->SetColor(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.36f));
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + tr * 0.24f, cy + tr * 0.28f), tr, tr * 0.88f), br);
            // Direction rim dot
            float dx = cosf(p.heading) * (tr + rim_dot_r * 0.85f);
            float dy = sinf(p.heading) * (tr + rim_dot_r * 0.85f);
            br->SetColor(p.team == 0u ? D2D1::ColorF(0.98f, 0.82f, 0.28f, 0.95f)
                                      : D2D1::ColorF(0.96f, 0.96f, 0.98f, 0.90f));
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + dx, cy + dy), rim_dot_r, rim_dot_r), br);
            // Token body
            if (p.num == 1u) {
                br->SetColor(p.team == 0u ? D2D1::ColorF(0.32f, 0.82f, 0.22f, 1.0f)
                                          : D2D1::ColorF(0.95f, 0.56f, 0.14f, 1.0f));
            } else {
                br->SetColor(p.team == 0u ? D2D1::ColorF(0.09f, 0.32f, 0.62f, 1.0f)
                                          : D2D1::ColorF(0.76f, 0.15f, 0.22f, 1.0f));
            }
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), tr, tr), br);
            br->SetColor(p.team == 0u ? D2D1::ColorF(0.95f, 0.80f, 0.30f, 0.95f)
                                      : D2D1::ColorF(0.96f, 0.96f, 0.98f, 0.95f));
            rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), tr, tr), br, line_w * 0.95f);
        }

        // 6. Match ball + height-scaled shadow
        float bx = px_of(fr.ball_nx), by = py_of(fr.ball_ny);
        float br_rad = tr * (0.44f + 0.16f * fr.ball_z);
        br->SetColor(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.42f));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(bx + 1.8f + fr.ball_z * 4.2f, by + 2.2f + fr.ball_z * 4.2f),
                                      br_rad * 0.95f, br_rad * 0.80f), br);
        br->SetColor(D2D1::ColorF(0.98f, 0.99f, 1.0f, 1.0f));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(bx, by), br_rad, br_rad), br);
        br->SetColor(D2D1::ColorF(0.12f, 0.14f, 0.18f, 0.85f));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(bx, by), br_rad, br_rad), br, 1.1f);

        // 7. Compact integrated broadcast header strip (cleanly above the stadium!)
        br->SetColor(D2D1::ColorF(0.031f, 0.055f, 0.094f, 0.96f));
        rt->FillRectangle(D2D1::RectF(0.0f, 0.0f, fw, hdr_h), br);
        // Cyan accent bar at top-left + subtle bottom divider
        br->SetColor(D2D1::ColorF(0.22f, 0.74f, 0.97f, 0.95f));
        rt->FillRectangle(D2D1::RectF(0.0f, 0.0f, 4.0f, hdr_h), br);
        br->SetColor(D2D1::ColorF(0.22f, 0.74f, 0.97f, 0.28f));
        rt->DrawLine(D2D1::Point2F(0.0f, hdr_h), D2D1::Point2F(fw, hdr_h), br, 1.0f);

        // Soft pulsing LIVE broadcast indicator dot
        float live_a = 0.58f + 0.40f * (0.5f + 0.5f * sinf(static_cast<float>(sec) * 3.4f));
        float dot_r = hdr_h * 0.11f;
        if (dot_r < 3.0f) dot_r = 3.0f;
        if (dot_r > 4.5f) dot_r = 4.5f;
        br->SetColor(D2D1::ColorF(0.16f, 0.86f, 0.52f, live_a));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(16.0f, hdr_h * 0.5f), dot_r, dot_r), br);

        if (dw_fac && tf_title && tf_sub) {
            static const wchar_t kTitle[] = L"FM 2006  ·  HD 2D++ LIVE";
            static const wchar_t kSub[]   = L"2024/25  •  v0.4.1-BETA";
            float left_w  = fw * 0.56f;
            float right_w = fw * 0.42f;
            IDWriteTextLayout* lt1 = nullptr;
            IDWriteTextLayout* lt2 = nullptr;
            if (SUCCEEDED(dw_fac->CreateTextLayout(kTitle, static_cast<UINT32>(wcslen(kTitle)), tf_title, left_w, hdr_h, &lt1)) && lt1) {
                br->SetColor(D2D1::ColorF(0.95f, 0.98f, 1.0f, 0.98f));
                rt->DrawTextLayout(D2D1::Point2F(28.0f, 0.0f), lt1, br, D2D1_DRAW_TEXT_OPTIONS_NONE);
                lt1->Release();
            }
            if (SUCCEEDED(dw_fac->CreateTextLayout(kSub, static_cast<UINT32>(wcslen(kSub)), tf_sub, right_w, hdr_h, &lt2)) && lt2) {
                br->SetColor(D2D1::ColorF(0.50f, 0.83f, 0.98f, 0.92f));
                rt->DrawTextLayout(D2D1::Point2F(fw - right_w - 14.0f, 0.0f), lt2, br, D2D1_DRAW_TEXT_OPTIONS_NONE);
                lt2->Release();
            }
        }

        // 8. Sleek outer card frame border
        br->SetColor(D2D1::ColorF(0.24f, 0.68f, 0.92f, 0.42f));
        rt->DrawRectangle(D2D1::RectF(0.75f, 0.75f, fw - 0.75f, fh - 0.75f), br, 1.5f);

        HRESULT hr = rt->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET) {
            br->Release(); br = nullptr;
            rt->Release(); rt = nullptr;
            rt_hwnd = nullptr;
        }
        Sleep(16); // smooth 60 FPS, <1% CPU!
    }

    if (br) br->Release();
    if (rt) rt->Release();
    if (tf_title) tf_title->Release();
    if (tf_sub) tf_sub->Release();
    if (dw_fac) dw_fac->Release();
    if (factory) factory->Release();
    if (pCoUninit) pCoUninit();
    return 0;
}

// =============================================================================
// 3. INTRO_SCREEN Lifecycle Hooks (Auto-Show on Main Menu, Instant Auto-Hide!)
// =============================================================================
using IntroCtorFn = void*   (__thiscall*)(void* self);
using IntroDtorFn = void*   (__thiscall*)(void* self, uint32_t flags);
using IntroEvtFn  = uint8_t (__thiscall*)(void* self, uint32_t ev_id, void* ev_obj);

static IntroCtorFn g_orig_intro_ctor = nullptr;
static IntroDtorFn g_orig_intro_dtor = nullptr;
static IntroEvtFn  g_orig_intro_evt  = nullptr;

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
        g_mbg_intro_active.store(true, std::memory_order_release);
        menu_bg_sync_child_window(true);
    }
    // 0x7363636C ('sccl'), 'hidn' (0x6869646E), 'hidp' (0x68696470) or leaving intro for New/Load/Prefs/Network/ViewMatch!
    else if (ev_id == 0x7363636Cu || ev_id == 0x6869646Eu || ev_id == 0x68696470u ||
             ev_id == 0x4E455720u || ev_id == 0x4F504E3Fu ||
             ev_id == 0x50524546u || ev_id == 0x6A6F696Eu || ev_id == 0x72657375u ||
             ev_id == 0x4C51533Fu || ev_id == 0x504C534Du) {
        g_mbg_intro_active.store(false, std::memory_order_release);
        menu_bg_sync_child_window(false);
    }
    return g_orig_intro_evt ? g_orig_intro_evt(self, ev_id, ev_obj) : 0u;
}

// Bug 7 Fix: Automatic stale skin cache invalidator (strictly touches ONLY
// Documents\Sports Interactive\Football Manager 2006\cache\<lang>\fm2006_modern_wide.dat;
// NEVER touches user saves in games\!). Guarantees updated flat buttons & intro.xml load immediately!
static void menu_skin_refresh_stale_cache() {
    wchar_t exe_dir[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exe_dir, MAX_PATH) == 0) return;
    wchar_t* sl = wcsrchr(exe_dir, L'\\');
    if (!sl) return;
    *sl = L'\0';

    static const wchar_t* kCheckFiles[4] = {
        L"\\data\\skins\\fm2006_modern_wide\\fm2006_modern_wide.xml",
        L"\\data\\skins\\fm2006_modern_wide\\screens\\intro.xml",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\setup\\new_game.png",
        L"\\data\\skins\\fm2006_modern_wide\\graphics\\setup\\background.png"
    };
    ULONGLONG newest_skin = 0;
    for (int i = 0; i < 4; ++i) {
        wchar_t fp[MAX_PATH] = {};
        _snwprintf(fp, MAX_PATH - 1, L"%ls%ls", exe_dir, kCheckFiles[i]);
        WIN32_FILE_ATTRIBUTE_DATA fad{};
        if (GetFileAttributesExW(fp, GetFileExInfoStandard, &fad)) {
            ULONGLONG ft = (static_cast<ULONGLONG>(fad.ftLastWriteTime.dwHighDateTime) << 32) |
                           static_cast<ULONGLONG>(fad.ftLastWriteTime.dwLowDateTime);
            if (ft > newest_skin) newest_skin = ft;
        }
    }
    if (newest_skin == 0) return;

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
        wchar_t dat_p[MAX_PATH] = {};
        _snwprintf(dat_p, MAX_PATH - 1, L"%ls\\%ls\\fm2006_modern_wide.dat", cache_root, fd.cFileName);
        WIN32_FILE_ATTRIBUTE_DATA dfad{};
        if (GetFileAttributesExW(dat_p, GetFileExInfoStandard, &dfad)) {
            ULONGLONG dft = (static_cast<ULONGLONG>(dfad.ftLastWriteTime.dwHighDateTime) << 32) |
                            static_cast<ULONGLONG>(dfad.ftLastWriteTime.dwLowDateTime);
            if (dft < newest_skin) {
                if (DeleteFileW(dat_p)) {
                    char lang_a[64] = {};
                    WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, lang_a, sizeof(lang_a), nullptr, nullptr);
                    log_newgame_diag("SKIN_CACHE_REFRESH: invalidated stale '%s\\fm2006_modern_wide.dat' so flat menu buttons & intro.xml reload cleanly",
                                     lang_a);
                }
            }
        }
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
