// =============================================================================
// hud.h - painter helpers, the two scoreboards, the goal banner, small notes.
// CC0-1.0.
// =============================================================================
#pragma once

#include "gpu.h"
#include "props.h"

namespace px {

enum PaletteRow : uint16_t { ROW_PROPS = 0, ROW_TEXT = 1, ROW_BANNER = 2, ROW_CLOTH = 4, ROW_STEWARD = 8, ROW_COACH = 12, ROW_FANS = 32, ROW_SHEET = 100, ROW_MEN = 160 };

// Collects sprites for one frame. World sprites move with the camera to the
// nearest screen pixel, or to the nearest art pixel when `snap` is set.
struct Painter {
    std::vector<Inst>& out;
    int  view_w = 0, view_h = 0, zoom = 3, cam_x = 0, cam_y = 0;
    bool snap = false;
    // While the zoom glides the world is drawn at the whole zoom it is going to and scaled by the
    // card; less than 1 shows more of it than the view is wide, so more has to be collected.
    float scale = 1.0f;
    bool  in_world = false;
    int   pad_x = 0, pad_y = 0;
    void lens(float s) { scale = s; pad_x = s < 1.0f ? static_cast<int>(static_cast<float>(view_w) * (1.0f / s - 1.0f) * 0.5f) + 1 : 0; pad_y = s < 1.0f ? static_cast<int>(static_cast<float>(view_h) * (1.0f / s - 1.0f) * 0.5f) + 1 : 0; }
    float closer = 1.0f; // and the camera may lean in a little on top of it, see Camera::closer
    int  shown_x(int x) const { const float s = scale * closer; return s == 1.0f ? x : iround(static_cast<float>(x - view_w / 2) * s) + view_w / 2; } // where a place of the world is on the screen
    int  shown_y(int y) const { const float s = scale * closer; return s == 1.0f ? y : iround(static_cast<float>(y - view_h / 2) * s) + view_h / 2; }

    int dev_x(float art) const { return (snap ? iround(art) * zoom : iround(art * static_cast<float>(zoom))) - cam_x + view_w / 2; }
    int dev_y(float art) const { return (snap ? iround(art) * zoom : iround(art * static_cast<float>(zoom))) - cam_y + view_h / 2; }

    void at(const AtlasRect& r, int x, int y, int z, uint16_t row, uint32_t tint, bool flip = false) {
        const int px_ = in_world ? pad_x : 0, py_ = in_world ? pad_y : 0;
        if (x >= view_w + px_ || y >= view_h + py_ || x + r.w * z <= -px_ || y + r.h * z <= -py_ || r.w == 0) return;
        out.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint16_t>(r.w), static_cast<uint16_t>(r.h),
                        static_cast<uint16_t>(r.x), static_cast<uint16_t>(r.y), static_cast<uint8_t>(z), static_cast<uint8_t>((flip ? IF_FLIP_X : 0) | (in_world ? IF_WORLD : 0)), row, tint, {} });
    }
    // The shadow of a sprite that would be drawn at (x, y) with world(): the light falls (sx, sy) pixels for every pixel of height.
    void shadow(const AtlasRect& r, float x, float y, int ox, int oy, float sx, float sy, uint32_t tint) {
        const Lay l = make_lay(ox, oy, r.w, r.h, sx, sy);
        const int px_ = in_world ? pad_x : 0, py_ = in_world ? pad_y : 0, dx = dev_x(x) + l.x * zoom, dy = dev_y(y) + l.y * zoom;
        if (dx >= view_w + px_ || dy >= view_h + py_ || dx + l.w * zoom <= -px_ || dy + l.h * zoom <= -py_ || r.w == 0 || r.w > 255 || r.h > 255) return;
        out.push_back({ static_cast<int16_t>(dx), static_cast<int16_t>(dy), static_cast<uint16_t>(l.w), static_cast<uint16_t>(l.h), static_cast<uint16_t>(r.x), static_cast<uint16_t>(r.y),
                        static_cast<uint8_t>(zoom), static_cast<uint8_t>(IF_SHADOW | (in_world ? IF_WORLD : 0)), static_cast<uint16_t>(r.w | r.h << 8), tint, { l.lay[0], l.lay[1], l.lay[2], l.lay[3] } });
    }
    // (x, y): art position of the anchor; (ox, oy): sprite corner relative to it, in art pixels.
    void world(const AtlasRect& r, float x, float y, int ox, int oy, uint16_t row, uint32_t tint = 0xFFFFFFFFu, bool flip = false) {
        at(r, dev_x(x) + ox * zoom, dev_y(y) + oy * zoom, zoom, row, tint, flip);
    }
    void fill(int x, int y, int w, int h, uint32_t color) { // screen pixels
        const int px_ = in_world ? pad_x : 0, py_ = in_world ? pad_y : 0;
        const int x1 = std::min(x + w, view_w + px_), y1 = std::min(y + h, view_h + py_);
        x = std::max(x, -px_); y = std::max(y, -py_);
        if (x1 <= x || y1 <= y) return;
        out.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint16_t>(x1 - x), static_cast<uint16_t>(y1 - y), 0, 0, 1, static_cast<uint8_t>(IF_SOLID | (in_world ? IF_WORLD : 0)), 0, color, {} });
    }
};

struct HudBank {
    AtlasRect glyph[256];
    AtlasRect banner[2][5]; // GOAL! and, one letter shorter, its Russian counterpart

    void build(Atlas& a) {
        for (int c = 33; c < 256; ++c) {
            const Glyph* g = find_glyph(static_cast<char>(c));
            if (!g) continue;
            Image8 img(glyph_width(static_cast<char>(c)), 7);
            stamp_text(img, std::string(1, static_cast<char>(c)).c_str(), 0, 0, 1);
            glyph[c] = a.add(img);
        }
        int i = 0;
        for (char c : { 'G', 'O', 'A', 'L', '!' }) banner[0][i++] = a.add(make_banner_letter(c));
        banner[1][0] = a.add(make_banner_letter('\xC3')); banner[1][1] = banner[0][1]; banner[1][2] = a.add(make_banner_letter('\xCB')); banner[1][3] = banner[0][4];
    }
    static Palette text_palette() { Palette p{}; p[1] = 0xFFFFFFFFu; return p; }
    static Palette banner_palette(int phase) {
        Palette p{};
        p[1] = rgba8(hex(0x2A1C2C));
        p[2] = rgba8(phase ? hex(0xFFF1C4) : hex(0xFFD65C));
        p[3] = rgba8(phase ? hex(0xFFC34A) : hex(0xF08A34));
        p[4] = rgba8(hex(0xFFFDF0));
        p[5] = rgba8(hex(0x1A1220), 0.45f);
        return p;
    }
};

class Hud {
public:
    const HudBank* bank = nullptr;
    bool           then = false; // a match of 2005 to 2012 is shown the way television did it then: glossy bars, bevels, shadows. Today everything is flat
    bool           nineties = false; // before 2005 it was simpler still: small square boxes in two colours, one line for either club

    // Text in HUD pixels; z is the size of a HUD pixel on the screen.
    void text(Painter& p, const char* s, int x, int y, int z, uint32_t color, bool shadow = true) const {
        if (shadow) run(p, s, x, y + z, z, 0xB0201620u);
        run(p, s, x, y, z, color);
    }
    void centered(Painter& p, const char* s, int cx, int y, int z, uint32_t color, bool shadow = true) const {
        text(p, s, cx - text_width(s) * z / 2, y, z, color, shadow);
    }

    struct Side { Line name; Rgb shirt, trim; };

    // A bar of those years: a bright edge above, the upper half lighter than the lower one, a dark edge below.
    static void gloss(Painter& p, int x, int y, int w, int h, int z, uint32_t top, uint32_t upper, uint32_t lower, uint32_t foot, float alpha = 1.0f) {
        const Rgb a = hex(upper), b = hex(lower);
        for (int i = 0; i < h; ++i) {
            const float u = static_cast<float>(i) / static_cast<float>(h);
            const Rgb   c = i == 0 ? hex(top) : (i == h - 1 ? hex(foot) : (u < 0.48f ? mix(mix(a, hex(0xFFFFFF), 0.16f), a, u / 0.48f) : mix(b, mix(b, a, 0.42f), (u - 0.48f) / 0.52f)));
            p.fill(x, y + i * z, w * z, z, rgba8(c, alpha));
        }
    }
    // What stands behind a line of text. w and h without the edge.
    void plate(Painter& p, int x, int y, int w, int h, int z, float alpha = 0.95f) const {
        if (nineties) {
            p.fill(x - z, y - z, (w + 2) * z, (h + 2) * z, rgba8(hex(kBoxEdge), alpha));
            p.fill(x, y, w * z, h * z, rgba8(hex(kBoxFace), alpha));
        } else if (then) {
            p.fill(x + 2 * z, y + 2 * z, (w + 1) * z, (h + 1) * z, rgba8(hex(0x05070E), 0.34f * alpha));
            p.fill(x - z, y - z, (w + 2) * z, (h + 2) * z, rgba8(hex(0x0C1630), alpha));
            gloss(p, x, y, w, h, z, 0x9DB6E2, 0x4468AE, 0x1F3D7E, 0xE0AE3E, alpha);
        } else {
            p.fill(x - z, y - z, (w + 2) * z, (h + 2) * z, rgba8(hex(0x12151D), alpha));
        }
    }

    static constexpr uint32_t kBoxFace = 0x16255C, kBoxEdge = 0xC9CDD6, kBoxInk = 0xF4F2E8, kBoxGold = 0xF3D44A;
    static constexpr int kBoardX = 8, kBoardY = 8, kBoardHeight = 17; // of either scoreboard
    // top: where it begins, screen pixels; without it, it keeps to the corner.
    void scoreboard(Painter& p, const Side& home, const Side& away, int sh, int sa, uint32_t clock, int z, int top = -1) const {
        const int x = top < 0 ? kBoardX * z : 10 + z, y = top < 0 ? (kBoardY + 1) * z : top + z;
        if (nineties) board_nineties(p, home, away, sh, sa, clock, z, x, y);
        else if (then) board_then(p, home, away, sh, sa, clock, z, x, y); else board_now(p, home, away, sh, sa, clock, z, x, y);
    }

    // Two short lines, one below the other, the goals in yellow, and the clock in a black box beside them.
    // Nothing glides, nothing shines: a graphics computer of those years drew rectangles.
    void board_nineties(Painter& p, const Side& home, const Side& away, int sh, int sa, uint32_t clock, int z, int x, int y) const {
        char time[16];
        std::snprintf(time, sizeof(time), "%02u:%02u", clock / 60u, clock % 60u);
        const Line a = fitting(home.name, 62), b = fitting(away.name, 62);
        const int  row = 9, wn = std::max({ text_width(a.c_str()), text_width(b.c_str()), 24 }) + 11, ws = 13, wt = text_width("00:00") + 7, w = wn + ws + wt + 1, h = 2 * row + 1;
        p.fill(x - z, y - z, (w + 2) * z, (h + 2) * z, rgba8(hex(kBoxEdge)));
        p.fill(x, y, wn * z, h * z, rgba8(hex(kBoxFace)));
        p.fill(x + wn * z, y, ws * z, h * z, rgba8(hex(0x0C1434)));
        p.fill(x + (wn + ws) * z, y, z, h * z, rgba8(hex(kBoxEdge)));
        p.fill(x + (wn + ws + 1) * z, y, wt * z, h * z, rgba8(hex(0x0B0C10)));
        p.fill(x, y + row * z, (wn + ws) * z, z, rgba8(hex(0x3B4A86)));
        for (int i = 0; i < 2; ++i) {
            const Side& s = i ? away : home;
            const Line& n = i ? b : a;
            const int   top = y + i * (row + 1) * z;
            char        goals[8];
            std::snprintf(goals, sizeof(goals), "%d", i ? sa : sh);
            p.fill(x + z, top + z, 3 * z, 4 * z, rgba8(s.shirt)); p.fill(x + z, top + 5 * z, 3 * z, 3 * z, rgba8(s.trim));
            text(p, n.c_str(), x + 7 * z, top + z, z, rgba8(hex(kBoxInk)), false);
            text(p, goals, x + (wn + (ws - text_width(goals) + 1) / 2) * z, top + z, z, rgba8(hex(kBoxGold)), false);
        }
        text(p, time, x + (wn + ws + 5) * z, y + (h - 7) / 2 * z, z, rgba8(hex(kBoxInk)), false);
    }

    // Silver for the clock, blue for the clubs, gold for the goals.
    void board_then(Painter& p, const Side& home, const Side& away, int sh, int sa, uint32_t clock, int z, int x, int y) const {
        char score[16], time[16];
        std::snprintf(score, sizeof(score), "%d-%d", sh, sa);
        std::snprintf(time, sizeof(time), "%02u:%02u", clock / 60u, clock % 60u);
        const int h = kBoardHeight - 2, tw = text_width("00:00") + 12, nh = text_width(home.name.c_str()) + 20, na = text_width(away.name.c_str()) + 20, ns = std::max(text_width(score), 17) + 14, w = tw + nh + ns + na;
        p.fill(x + 3 * z, y + 3 * z, (w + 1) * z, (h + 1) * z, rgba8(hex(0x05070E), 0.38f));
        p.fill(x - z, y - z, (w + 2) * z, (h + 2) * z, rgba8(hex(0x0C1630)));
        gloss(p, x, y, tw, h, z, 0xFFFFFF, 0xE3E8EE, 0xB4BDCA, 0x7C8798);
        text(p, time, x + 6 * z, y + 4 * z, z, rgba8(hex(0x1A2440)), false);
        const int xh = x + tw * z, xs = xh + nh * z, xa = xs + ns * z;
        gloss(p, xh, y, nh, h, z, 0x9DB6E2, 0x4468AE, 0x1F3D7E, 0x122552);
        gloss(p, xa, y, na, h, z, 0x9DB6E2, 0x4468AE, 0x1F3D7E, 0x122552);
        gloss(p, xs, y, ns, h, z, 0xFFF4C4, 0xF6D26A, 0xD79A2C, 0x8F5F14);
        p.fill(xh, y, z, h * z, rgba8(hex(0x0C1630))); p.fill(xs - z, y, z, h * z, rgba8(hex(0x0C1630))); p.fill(xa, y, z, h * z, rgba8(hex(0x0C1630)));
        auto chip = [&](int cx, const Side& s) { // the shirt, a small button with an edge
            p.fill(cx, y + 3 * z, 7 * z, 9 * z, rgba8(hex(0x0C1630)));
            p.fill(cx + z, y + 4 * z, 5 * z, 7 * z, rgba8(s.shirt));
            p.fill(cx + 4 * z, y + 4 * z, 2 * z, 7 * z, rgba8(s.trim));
            p.fill(cx + z, y + 4 * z, 5 * z, z, rgba8(hex(0xFFFFFF), 0.45f));
        };
        chip(xh + 4 * z, home); chip(xa + (na - 11) * z, away);
        text(p, home.name.c_str(), xh + 14 * z, y + 4 * z, z, rgba8(hex(0xFFFFFF)));
        text(p, away.name.c_str(), xa + 7 * z, y + 4 * z, z, rgba8(hex(0xFFFFFF)));
        text(p, score, xs + (ns - text_width(score) + 1) / 2 * z, y + 4 * z, z, rgba8(hex(0x2A1A06)), false);
    }

    // One dark strip, a line of colour for either club, the goals on white. Nothing else.
    void board_now(Painter& p, const Side& home, const Side& away, int sh, int sa, uint32_t clock, int z, int x, int y) const {
        char left[8], right[8], time[16];
        std::snprintf(left, sizeof(left), "%d", sh); std::snprintf(right, sizeof(right), "%d", sa);
        std::snprintf(time, sizeof(time), "%02u:%02u", clock / 60u, clock % 60u);
        const int h = 13, nh = text_width(home.name.c_str()) + 14, na = text_width(away.name.c_str()) + 14, wl = std::max(text_width(left), 5) + 5, wr = std::max(text_width(right), 5) + 5, tw = text_width("00:00") + 10;
        const uint32_t dark = rgba8(hex(0x12151D), 0.95f), white = rgba8(hex(0xF7F8FA)), ink = rgba8(hex(0x12151D));
        int at = x;
        auto part = [&](int w, uint32_t c) { p.fill(at, y, w * z, h * z, c); const int was = at; at += w * z; return was; };
        auto line = [&](const Side& s) { const Rgb c = color_distance(s.shirt, hex(0x12151D)) > 0.22f ? s.shirt : s.trim; p.fill(at, y, 3 * z, h * z, rgba8(c)); at += 3 * z; }; // black on black would be no colour at all
        line(home);
        text(p, home.name.c_str(), part(nh, dark) + 7 * z, y + 3 * z, z, white, false);
        text(p, left, part(wl, white) + 4 * z, y + 3 * z, z, ink, false);
        p.fill(at, y, z, h * z, rgba8(hex(0xC9CED6))); at += z;
        text(p, right, part(wr, white) + 3 * z, y + 3 * z, z, ink, false);
        text(p, away.name.c_str(), part(na, dark) + 7 * z, y + 3 * z, z, white, false);
        line(away);
        text(p, time, part(tw, rgba8(hex(0x12151D), 0.72f)) + 5 * z, y + 3 * z, z, rgba8(hex(0xDDE1E8)), false);
    }

    // t: seconds since the goal. Letters drop in one after another, then sway.
    static int   banner_top(int view_h, int z) { return std::max(iround(static_cast<float>(view_h) * 0.105f), 30 * z); } // below the scoreboard, above the heads
    static int   banner_foot(int view_h, int z) { return banner_top(view_h, z) + 48 * z; }                                          // where the picture is free again
    void goal_banner(Painter& p, float t, const char* line, int z, bool russian = false) const {
        if (t < 0.0f || t > 4.2f) return;
        const AtlasRect (&banner)[5] = bank->banner[russian];
        const int letters = russian ? 4 : 5;
        int total = 0;
        for (int i = 0; i < letters; ++i) total += banner[i].w - 1;
        const float out = t > 3.7f ? (t - 3.7f) / 0.5f : 0.0f;
        int         x   = p.view_w / 2 - total * z / 2;
        const int   y0  = banner_top(p.view_h, z);
        for (int i = 0; i < letters; ++i) {
            const float k = t - static_cast<float>(i) * 0.09f;
            float       dy = 0.0f;
            if (k < 0.0f) { x += (banner[i].w - 1) * z; continue; }
            if (k < 0.34f) { const float u = k / 0.34f - 1.0f; dy = -70.0f * (-(u * u * u) * (2.2f * u + 3.2f) + 2.2f * u * u * u * u); }
            else dy = -2.4f * std::sin((k - 0.34f) * 7.0f);
            dy -= 80.0f * out * out;
            const uint16_t row = static_cast<uint16_t>(ROW_BANNER + (static_cast<int>(t * 6.0f) + i) % 2);
            p.at(banner[i], x, y0 + iround(dy) * z, z, row, 0xFFFFFFFFu);
            x += (banner[i].w - 1) * z;
        }
        if (t > 0.55f && t < 3.8f) {
            const int w = text_width(line) + 14;
            plate(p, p.view_w / 2 - w * z / 2, y0 + 34 * z, w, 13, z, 0.94f);
            centered(p, line, p.view_w / 2, y0 + 37 * z, z, rgba8(hex(nineties ? kBoxGold : 0xF4ECD9)), then && !nineties);
        }
    }

    // What the referee has just decided: a small plate at the lower edge, with a card or a flag on it.
    void event(Painter& p, int kind, const char* s, float t, int z) const {
        const int w = text_width(s) + 25, x = (p.view_w - w * z) / 2, rise = t < 0.18f ? iround((0.18f - t) * 90.0f) : (t > 2.8f ? iround((t - 2.8f) * 90.0f) : 0), y = p.view_h - (44 - rise) * z;
        plate(p, x, y, w, 15, z);
        const uint32_t yellow = rgba8(hex(0xF5C62E)), red = rgba8(hex(0xD63A30));
        if (kind == 1 || kind == 2) { p.fill(x + 6 * z, y + 3 * z, 7 * z, 9 * z, rgba8(hex(0x15101A))); p.fill(x + 7 * z, y + 4 * z, 5 * z, 7 * z, kind == 1 ? yellow : red); }
        else if (kind == 3) { p.fill(x + 5 * z, y + 3 * z, z, 9 * z, rgba8(hex(0xEDE6D8))); for (int q = 0; q < 4; ++q) p.fill(x + (6 + (q & 1) * 4) * z, y + (3 + (q >> 1) * 3) * z, 4 * z, 3 * z, ((q ^ (q >> 1)) & 1) ? red : yellow); }
        else { p.fill(x + 6 * z, y + 4 * z, 7 * z, z, rgba8(hex(0xF4ECD9))); p.fill(x + 6 * z, y + 4 * z, z, 5 * z, rgba8(hex(0xF4ECD9))); p.fill(x + 12 * z, y + 4 * z, z, 5 * z, rgba8(hex(0xF4ECD9))); p.fill(x + 9 * z, y + 9 * z, 2 * z, 2 * z, rgba8(hex(0xF4ECD9))); }
        text(p, s, x + 18 * z, y + 4 * z, z, rgba8(hex(0xF4ECD9)), then);
    }

    // Two lines at the lower left: where we are, and what there is to see. They come in from the side and leave the same way.
    struct Billing { bool on = false; Line title, text; float t = 99.0f, dark = 0.0f, end = -1.0f; }; // dark: 0 to 1, the picture fades; end: since the last card came, below 0 not yet
    void billing(Painter& p, const Billing& b, int z) const {
        constexpr float stay = 3.4f;
        if (b.t > 0.0f && b.t < stay && b.end < 0.0f && !b.title.empty()) {
            const int w = std::max(text_width(b.title.c_str()), text_width(b.text.c_str())) + 22, h = 27, y = p.view_h - 43 * z;
            const float in = smooth01(b.t / 0.32f), out = smooth01((stay - b.t) / 0.28f);
            const int   x = 10 * z - iround(static_cast<float>((w + 16) * z) * (1.0f - std::min(in, out)));
            plate(p, x, y, w, h, z, 0.95f);
            if (!then) p.fill(x - z, y - z, 3 * z, (h + 2) * z, rgba8(hex(0x38A6FF)));
            text(p, b.title.c_str(), x + 9 * z, y + 4 * z, z, rgba8(then ? hex(0xFFD766) : hex(0x8FD0FF)), then);
            text(p, b.text.c_str(), x + 9 * z, y + 16 * z, z, rgba8(hex(0xF7F8FA)), then);
        }
        if (b.end >= 0.0f) { // the last card
            const float in = smooth01(b.end / 0.45f);
            static constexpr const char *big = "PIXEL 2.5D", *name = "FOR FOOTBALL MANAGER 2006", *version = "VERSION 2.3";
            const int k = 3 * z, w = text_width(big) * k + 26 * z, h = 62 * z, x = (p.view_w - w) / 2, y = p.view_h / 2 - h / 2 + iround(static_cast<float>(14 * z) * (1.0f - in));
            const uint32_t a = static_cast<uint32_t>(to8(in)) << 24;
            p.fill(x - z, y - z, w + 2 * z, h + 2 * z, rgba8(hex(0x12151D), 0.88f * in));
            p.fill(x - z, y + h + z, w + 2 * z, 2 * z, a | (rgba8(hex(0x38A6FF)) & 0xFFFFFFu));
            centered(p, name, p.view_w / 2, y + 7 * z, z, a | (rgba8(hex(0x8FD0FF)) & 0xFFFFFFu), false);
            text(p, big, p.view_w / 2 - text_width(big) * k / 2, y + 20 * z, k, a | (rgba8(hex(0xF7F8FA)) & 0xFFFFFFu), false);
            centered(p, version, p.view_w / 2, y + 49 * z, z, a | (rgba8(hex(0xFFD766)) & 0xFFFFFFu), false);
        }
        if (b.dark > 0.0f) p.fill(0, 0, p.view_w, p.view_h, rgba8(hex(0x000000), sat(b.dark)));
    }

    void note(Painter& p, const char* s, int z) const {
        const int w = text_width(s) + 12, y = p.view_h - 23 * z;
        p.fill(8 * z, y, w * z, 13 * z, rgba8(hex(0x2A2430), 0.86f));
        text(p, s, 14 * z, y + 3 * z, z, rgba8(hex(0xF4ECD9)));
    }

private:
    void run(Painter& p, const char* s, int x, int y, int z, uint32_t color) const {
        for (; *s; ++s) {
            char c = *s;
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
            const AtlasRect& g = bank->glyph[static_cast<uint8_t>(c)];
            if (g.w) p.at(g, x, y, z, ROW_TEXT, color);
            x += (glyph_width(c) + 1) * z;
        }
    }
};

} // namespace px
