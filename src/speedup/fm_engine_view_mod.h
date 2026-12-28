// =============================================================================
// Read-only view of what the game itself has on screen
// =============================================================================
// The added sidebar rows, the New Career card and the menu pitch have to agree with
// the game's own windows: where the section list ends, whether a menu or a dialog is
// open, whether the "Processing" panel is up. The game keeps all of that in its widget
// tree, so it is read from there and never guessed from the picture. A hovered or
// selected row, an open branch or a dimmed screen therefore cannot mislead it.
//   root -> pnls -> sect -> scts -> scrolling box -> MASK -> tree   the section list
//                        -> acts                                    actions under it
//        -> modl -> sheet -> menus and dialogs
//        -> progress panel
// Nothing in this file writes to the game's memory.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>

static constexpr uintptr_t VA_FV_SCREEN  = 0x014EF828u;   // the screen in front
static constexpr uint32_t  VA_FV_VT_LIST = 0x01166BBCu;   // class table of WIDGET_LIST
static constexpr uint32_t  VA_FV_VT_BUSY = 0x010D055Cu;   // class table of PROGRESS_PANEL
static constexpr uint32_t  VA_FV_VT_MENU = 0x01177854u;   // class table of MODAL_MENU

// Fields every widget has
static constexpr uint32_t FV_PARENT = 0x04u, FV_FLAGS = 0x20u, FV_ID = 0x24u, FV_RECT = 0x28u, FV_KIDS = 0x4Cu;
static constexpr uint32_t FV_SHOWN  = 0x02u;               // bit of FV_FLAGS

struct FmRect { int x, y, w, h; };

struct FmView {
    bool    ok;                    // the widget tree was found
    int32_t screen;                // number of the screen in front (2 = main menu), -1 when unknown
    bool    sheet;                 // a native menu or dialog lies over the screens
    bool    dialog;                // ... and it is a dialog, which dims everything behind it
    bool    busy;                  // the "Processing" panel (loading, saving) is up
    bool    side;                  // the sidebar is switched on
    bool    rail;                  // ... and its section list is laid out
    FmRect  frame, box, list, acts;   // the rail picture, the part the list scrolls in, the list, the actions under it
    FmRect  pop[6];                // native menus and dialogs
    int     pops;
    const uint32_t* px;            // the finished picture of the game, top line first
    int     px_w, px_h;
};

static constexpr uint32_t fv_id(const char (&s)[5]) {
    return (static_cast<uint32_t>(s[0]) << 24) | (static_cast<uint32_t>(s[1]) << 16) | (static_cast<uint32_t>(s[2]) << 8) | static_cast<uint32_t>(s[3]);
}

// Asks the system before every new block of memory, so a stale pointer ends the walk instead of faulting.
struct FmReach {
    uintptr_t lo, hi;
    bool can(const void* p, size_t n) {
        const uintptr_t a = reinterpret_cast<uintptr_t>(p);
        if ((a & 3u) != 0u || a < 0x10000u || a + n < a) return false;
        if (a >= lo && a + n <= hi) return true;
        MEMORY_BASIC_INFORMATION m{};
        if (VirtualQuery(p, &m, sizeof(m)) == 0 || m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u ||
            (m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0u) return false;
        lo = reinterpret_cast<uintptr_t>(m.BaseAddress); hi = lo + m.RegionSize;
        return a + n <= hi;
    }
};

static inline uint32_t fv_u32(const uint8_t* o, uint32_t at) { return *reinterpret_cast<const uint32_t*>(o + at); }
static inline const uint8_t* fv_ptr(const uint8_t* o, uint32_t at) { return *reinterpret_cast<const uint8_t* const*>(o + at); }
static inline FmRect fv_rect(const uint8_t* o) {
    const int16_t* r = reinterpret_cast<const int16_t*>(o + FV_RECT);
    return { r[0], r[1], r[2], r[3] };
}

static const uint8_t* const* fv_kids(FmReach& m, const uint8_t* w, int* n) {
    *n = 0;
    const uint8_t* l = fv_ptr(w, FV_KIDS);
    if (!m.can(l, 12u) || fv_u32(l, 0u) != VA_FV_VT_LIST) return nullptr;
    const int c = static_cast<int>(fv_u32(l, 8u));
    const uint8_t* d = fv_ptr(l, 4u);
    if (c <= 0 || c > 64 || !m.can(d, static_cast<size_t>(c) * 4u)) return nullptr;
    *n = c;
    return reinterpret_cast<const uint8_t* const*>(d);
}

static const uint8_t* fv_child(FmReach& m, const uint8_t* w, uint32_t id) {
    int n = 0;
    const uint8_t* const* k = w ? fv_kids(m, w, &n) : nullptr;
    for (int i = 0; i < n; ++i) if (m.can(k[i], 0x50u) && fv_u32(k[i], FV_ID) == id) return k[i];
    return nullptr;
}

struct FmViewCall { uintptr_t slot; FmView* v; };

static void __cdecl fm_view_read_inner(void* raw) {
    FmView& v = *static_cast<FmViewCall*>(raw)->v;
    FmReach m = {};
    const uint8_t* const* slot = reinterpret_cast<const uint8_t* const*>(static_cast<FmViewCall*>(raw)->slot);
    if (!m.can(slot, 4u)) return;
    const uint8_t* scr = *slot;
    if (!m.can(scr, 0x160u)) return;
    v.screen = static_cast<int32_t>(fv_u32(scr, 0x134u));

    const uint8_t* pnls = nullptr; const uint8_t* root = nullptr;
    const uint8_t* p = scr;
    for (int i = 0; i < 12 && !root; ++i) {
        p = fv_ptr(p, FV_PARENT);
        if (!m.can(p, 0x50u)) return;
        const uint32_t id = fv_u32(p, FV_ID);
        if (id == fv_id("pnls")) pnls = p; else if (id == fv_id("root")) root = p;
    }
    if (!root || !pnls) return;

    int n = 0;
    const uint8_t* const* k = fv_kids(m, root, &n);
    for (int i = 0; i < n; ++i) {
        if (!m.can(k[i], 0x50u)) continue;
        if (fv_u32(k[i], 0u) == VA_FV_VT_BUSY) v.busy = (fv_u32(k[i], FV_FLAGS) & FV_SHOWN) != 0u;
        if (fv_u32(k[i], FV_ID) != fv_id("modl")) continue;
        int sheets = 0;
        const uint8_t* const* s = fv_kids(m, k[i], &sheets);
        v.sheet = sheets > 0;
        for (int j = 0; j < sheets; ++j) {
            int menus = 0;
            const uint8_t* const* q = m.can(s[j], 0x50u) ? fv_kids(m, s[j], &menus) : nullptr;
            for (int t = 0; t < menus && v.pops < 6; ++t) {
                if (!m.can(q[t], 0x50u) || !(fv_u32(q[t], FV_FLAGS) & FV_SHOWN)) continue;
                v.pop[v.pops++] = fv_rect(q[t]);
                if (fv_u32(q[t], 0u) != VA_FV_VT_MENU) v.dialog = true;
            }
        }
    }

    const uint8_t* sect = fv_child(m, pnls, fv_id("sect"));
    if (sect && (fv_u32(sect, FV_FLAGS) & FV_SHOWN)) {
        v.side = true;
        const uint8_t* scts = fv_child(m, sect, fv_id("scts"));
        const uint8_t* acts = fv_child(m, sect, fv_id("acts"));
        int boxes = 0;
        const uint8_t* const* b = scts ? fv_kids(m, scts, &boxes) : nullptr;
        for (int i = 0; i < boxes; ++i) {
            if (!m.can(b[i], 0x50u) || fv_u32(b[i], 0u) == 0u) continue;
            const uint8_t* mask = (fv_u32(b[i], FV_ID) == fv_id("pict")) ? nullptr : fv_child(m, b[i], fv_id("MASK"));
            const uint8_t* tree = mask ? fv_child(m, mask, fv_id("tree")) : nullptr;
            if (!tree) continue;
            v.frame = fv_rect(scts); v.box = fv_rect(b[i]); v.list = fv_rect(tree);
            if (acts) v.acts = fv_rect(acts);
            v.rail = v.list.h >= 20 && v.list.w > 0 && v.box.h >= 20 && v.frame.h >= v.box.h;
            break;
        }
    }

    const uint8_t* plat = fv_ptr(scr, 0x138u);
    if (m.can(plat, 0x98u)) {
        const int w = *reinterpret_cast<const int16_t*>(plat + 0x92u), h = *reinterpret_cast<const int16_t*>(plat + 0x94u);
        const uint8_t* bits = fv_ptr(plat, 0x7Cu);
        if (w >= 640 && h >= 420 && m.can(bits, static_cast<size_t>(w) * static_cast<size_t>(h) * 4u)) {
            v.px = reinterpret_cast<const uint32_t*>(bits); v.px_w = w; v.px_h = h;
        }
    }
    v.ok = true;
}

// Call on the game's window thread; `px` stays valid only until the next message.
static bool fm_view_read(FmView* v, uintptr_t slot = VA_FV_SCREEN) {
    *v = {};
    v->screen = -1;
    FmViewCall call{ slot, v };
    return run_guarded_call(&fm_view_read_inner, &call) && v->ok;
}
