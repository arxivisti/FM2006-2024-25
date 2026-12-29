// =============================================================================
// hud.h - painter helpers, the retro scoreboard, the goal banner, small notes.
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
    int  shown_x(int x) const { return scale == 1.0f ? x : iround(static_cast<float>(x - view_w / 2) * scale) + view_w / 2; } // where a place of the world is on the screen
    int  shown_y(int y) const { return scale == 1.0f ? y : iround(static_cast<float>(y - view_h / 2) * scale) + view_h / 2; }

    int dev_x(float art) const { return (snap ? iround(art) * zoom : iround(art * static_cast<float>(zoom))) - cam_x + view_w / 2; }
    int dev_y(float art) const { return (snap ? iround(art) * zoom : iround(art * static_cast<float>(zoom))) - cam_y + view_h / 2; }

    void at(const AtlasRect& r, int x, int y, int z, uint16_t row, uint32_t tint, bool flip = false) {
        const int px_ = in_world ? pad_x : 0, py_ = in_world ? pad_y : 0;
        if (x >= view_w + px_ || y >= view_h + py_ || x + r.w * z <= -px_ || y + r.h * z <= -py_ || r.w == 0) return;
        out.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint16_t>(r.w), static_cast<uint16_t>(r.h),
                        static_cast<uint16_t>(r.x), static_cast<uint16_t>(r.y), static_cast<uint8_t>(z), static_cast<uint8_t>((flip ? IF_FLIP_X : 0) | (in_world ? IF_WORLD : 0)), row, tint, 0u });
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
        out.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint16_t>(x1 - x), static_cast<uint16_t>(y1 - y), 0, 0, 1, static_cast<uint8_t>(IF_SOLID | (in_world ? IF_WORLD : 0)), 0, color, 0u });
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

    // Text in HUD pixels; z is the size of a HUD pixel on the screen.
    void text(Painter& p, const char* s, int x, int y, int z, uint32_t color, bool shadow = true) const {
        if (shadow) run(p, s, x, y + z, z, 0xB0201620u);
        run(p, s, x, y, z, color);
    }
    void centered(Painter& p, const char* s, int cx, int y, int z, uint32_t color, bool shadow = true) const {
        text(p, s, cx - text_width(s) * z / 2, y, z, color, shadow);
    }

    struct Side { Line name; Rgb shirt, trim; };

    void scoreboard(Painter& p, const Side& home, const Side& away, int sh, int sa, uint32_t clock, int z) const {
        char score[16], time[16];
        std::snprintf(score, sizeof(score), "%d-%d", sh, sa);
        std::snprintf(time, sizeof(time), "%02u:%02u", clock / 60u, clock % 60u);
        const int nh = text_width(home.name.c_str()), na = text_width(away.name.c_str()), ns = text_width(score);
        const int h = 17, box = ns + 12, w = 13 + nh + 7 + box + 7 + na + 13, x = 8 * z, y = 8 * z, tw = text_width("00:00") + 12;
        const uint32_t dark = rgba8(hex(0x2A2430)), edge = rgba8(hex(0x15101A)), cream = rgba8(hex(0xF4ECD9));
        p.fill(x + 2 * z, y + 2 * z, (w + tw + 1) * z, h * z, 0x46000000u);
        p.fill(x - z, y, (w + tw + 3) * z, h * z, edge);
        p.fill(x, y - z, (w + tw + 1) * z, (h + 2) * z, edge);
        p.fill(x, y, w * z, h * z, dark);
        p.fill(x, y, w * z, z, rgba8(hex(0x4B4254)));
        auto chip = [&](int cx, const Side& s) {
            p.fill(x + cx * z, y + 3 * z, 6 * z, 11 * z, edge);
            p.fill(x + (cx + 1) * z, y + 4 * z, 4 * z, 9 * z, rgba8(s.shirt));
            p.fill(x + (cx + 3) * z, y + 4 * z, 2 * z, 9 * z, rgba8(s.trim));
        };
        chip(4, home);
        text(p, home.name.c_str(), x + 13 * z, y + 5 * z, z, cream);
        const int bx = x + (13 + nh + 7) * z;
        p.fill(bx, y, box * z, h * z, cream);
        p.fill(bx, y + (h - 2) * z, box * z, 2 * z, rgba8(hex(0xD5C8AE)));
        text(p, score, bx + 6 * z, y + 5 * z, z, dark, false);
        text(p, away.name.c_str(), bx + (box + 7) * z, y + 5 * z, z, cream);
        chip(w - 10, away);
        p.fill(x + (w + 1) * z, y, tw * z, h * z, rgba8(hex(0x201A26)));
        text(p, time, x + (w + 7) * z, y + 5 * z, z, rgba8(hex(0xF2C255)));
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
            p.fill(p.view_w / 2 - w * z / 2, y0 + 34 * z, w * z, 13 * z, rgba8(hex(0x2A2430), 0.90f));
            centered(p, line, p.view_w / 2, y0 + 37 * z, z, rgba8(hex(0xF4ECD9)));
        }
    }

    // What the referee has just decided: a small plate at the lower edge, with a card or a flag on it.
    void event(Painter& p, int kind, const char* s, float t, int z) const {
        const int w = text_width(s) + 25, x = (p.view_w - w * z) / 2, rise = t < 0.18f ? iround((0.18f - t) * 90.0f) : (t > 2.8f ? iround((t - 2.8f) * 90.0f) : 0), y = p.view_h - (44 - rise) * z;
        p.fill(x - z, y, (w + 2) * z, 15 * z, rgba8(hex(0x15101A), 0.92f));
        p.fill(x, y - z, w * z, 17 * z, rgba8(hex(0x15101A), 0.92f));
        p.fill(x, y, w * z, 15 * z, rgba8(hex(0x2A2430), 0.95f));
        p.fill(x, y, w * z, z, rgba8(hex(0x4B4254)));
        const uint32_t yellow = rgba8(hex(0xF5C62E)), red = rgba8(hex(0xD63A30));
        if (kind == 1 || kind == 2) { p.fill(x + 6 * z, y + 3 * z, 7 * z, 9 * z, rgba8(hex(0x15101A))); p.fill(x + 7 * z, y + 4 * z, 5 * z, 7 * z, kind == 1 ? yellow : red); }
        else if (kind == 3) { p.fill(x + 5 * z, y + 3 * z, z, 9 * z, rgba8(hex(0xEDE6D8))); for (int q = 0; q < 4; ++q) p.fill(x + (6 + (q & 1) * 4) * z, y + (3 + (q >> 1) * 3) * z, 4 * z, 3 * z, ((q ^ (q >> 1)) & 1) ? red : yellow); }
        else { p.fill(x + 6 * z, y + 4 * z, 7 * z, z, rgba8(hex(0xF4ECD9))); p.fill(x + 6 * z, y + 4 * z, z, 5 * z, rgba8(hex(0xF4ECD9))); p.fill(x + 12 * z, y + 4 * z, z, 5 * z, rgba8(hex(0xF4ECD9))); p.fill(x + 9 * z, y + 9 * z, 2 * z, 2 * z, rgba8(hex(0xF4ECD9))); }
        text(p, s, x + 18 * z, y + 4 * z, z, rgba8(hex(0xF4ECD9)));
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
