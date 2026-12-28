// =============================================================================
// overlay.h - Pixel 2.5D inside the game: a window without a frame that lies
// exactly over the pitch of FM 2006 and belongs to its place on the screen.
//
// It never takes the focus and lets every click through to the game. While the
// game is in front it is a topmost window, because Windows allows a program in
// the background nothing less; otherwise it sits directly above the game's window
// and below whatever covers the game. It follows moves by itself, so it stays put
// even when a paused match sends nothing.
// CC0-1.0.
// =============================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <dwmapi.h>

#include <algorithm>

#include "../contracts_readonly/fm2006_3d_shm.h"

namespace px {

// Where the pitch lies inside the game's window.
class PitchPlace {
public:
    void learn(const Fm3dViewport& v, uint32_t pid) {
        const HWND g = reinterpret_cast<HWND>(static_cast<uintptr_t>(v.game_hwnd));
        const int  w = v.right - v.left, h = v.bottom - v.top;
        DWORD      owner = 0;
        POINT      o{ 0, 0 };
        if (w < 180 || h < 120 || w > 7680 || h > 4320 || !IsWindow(g)) return;
        GetWindowThreadProcessId(g, &owner);
        if (pid && owner != pid) return; // not the game's: a handle that was given away again
        if (!ClientToScreen(g, &o)) return;
        game_ = g;
        rel_  = { v.left - o.x, v.top - o.y, v.right - o.x, v.bottom - o.y };
    }
    // The pitch in screen pixels right now, never larger than the game's window; false when there is nothing to cover.
    bool now(RECT& out) const {
        POINT o{ 0, 0 };
        RECT  c{};
        if (!game_ || !IsWindow(game_) || !IsWindowVisible(game_) || IsIconic(game_) || !ClientToScreen(game_, &o) || !GetClientRect(game_, &c)) return false;
        const RECT r{ std::max(rel_.left, c.left) + o.x, std::max(rel_.top, c.top) + o.y, std::min(rel_.right, c.right) + o.x, std::min(rel_.bottom, c.bottom) + o.y };
        if (r.right - r.left < 120 || r.bottom - r.top < 90) return false;
        out = r;
        return true;
    }
    HWND game() const { return game_; }
    void forget() { game_ = nullptr; }

private:
    HWND game_ = nullptr;
    RECT rel_{};
};

// Does this window hide anything inside `r`? Many "visible" windows are empty or
// kept out of sight by the desktop: those do not count.
inline bool covers(HWND h, const RECT& r) {
    RECT  w{}, both{};
    DWORD cloaked = 0;
    if (!IsWindowVisible(h) || IsIconic(h) || !GetWindowRect(h, &w) || !IntersectRect(&both, &w, &r)) return false;
    return FAILED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) || cloaked == 0;
}
inline bool topmost(HWND h) { return (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0; }

class OverlayWindow {
public:
    static constexpr const wchar_t* kClass = L"FM2006PixelMatchOverlay";

    bool create(HINSTANCE inst, WNDPROC proc, void* self) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = proc;
        wc.hInstance     = inst;
        wc.lpszClassName = kClass;
        if (!RegisterClassExW(&wc)) return false;
        // Layered and transparent together make a window that the mouse does not see.
        hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, kClass, L"FM2006 Pixel 2.5D", WS_POPUP, 0, 0, 640, 480, nullptr, nullptr, inst, self);
        return hwnd_ && SetLayeredWindowAttributes(hwnd_, 0, 255, LWA_ALPHA);
    }
    void destroy(HINSTANCE inst) {
        if (hwnd_) DestroyWindow(hwnd_);
        hwnd_ = nullptr;
        UnregisterClassW(kClass, inst);
    }

    void move(const RECT& r) {
        if (EqualRect(&r, &at_)) return;
        at_ = r;
        looked_ = false;
        SetWindowPos(hwnd_, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    }
    void show(HWND game) {
        looked_ = false;
        stack(game);
        if (!shown_) SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, SWP_SHOWWINDOW | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        shown_ = true;
    }
    void hide() {
        if (shown_) ShowWindow(hwnd_, SW_HIDE);
        shown_ = false;
    }
    bool shown() const { return shown_; }
    HWND hwnd() const { return hwnd_; }

    // Above the game, below every window that covers the game there.
    void stack(HWND game) {
        const HWND front = GetForegroundWindow(), next = GetWindow(game, GW_HWNDPREV), below = GetWindow(hwnd_, GW_HWNDNEXT);
        if (looked_ && front == front_ && next == next_ && below == below_) return; // nothing has moved
        arrange(game, front);
        front_ = front; next_ = GetWindow(game, GW_HWNDPREV); below_ = GetWindow(hwnd_, GW_HWNDNEXT);
        looked_ = true;
    }

private:
    void arrange(HWND game, HWND front) {
        if (front == game || topmost(game)) {
            if (!topmost(hwnd_)) place(HWND_TOPMOST);
            return;
        }
        HWND cover = nullptr; // the lowest window that hides a part of the pitch
        for (HWND h = GetWindow(game, GW_HWNDPREV); h && !cover; h = GetWindow(h, GW_HWNDPREV)) {
            if (h == hwnd_) { if (!topmost(hwnd_)) return; continue; } // nothing in the way: this is the place
            if (topmost(h)) break;
            if (covers(h, at_)) cover = h;
        }
        if (!cover) { place(HWND_NOTOPMOST); return; }
        // Right below it. Windows refuses a neighbour that runs with higher rights; then below the next one down.
        for (HWND h = cover; h && h != game; h = GetWindow(h, GW_HWNDNEXT)) if (h != hwnd_ && place(h)) return;
        ShowWindow(hwnd_, SW_HIDE); // better no picture than one on top of somebody else's window
    }
    bool place(HWND after) { return SetWindowPos(hwnd_, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | (shown_ ? SWP_SHOWWINDOW : 0u)) != 0; }

    HWND hwnd_ = nullptr;
    RECT at_{};
    bool shown_ = false, looked_ = false;
    HWND front_ = nullptr, next_ = nullptr, below_ = nullptr;
};

} // namespace px
