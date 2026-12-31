// =============================================================================
// boards.h - the advertising round the pitch, as it was and as it is.
//
// Up to 2012 it is painted: eight boards on the picture of the ground itself, and they
// stay what they are for ninety minutes (grounds.h). From 2013 on a band of light runs
// along the far side and behind the goals. Its words glide, one advertiser rolls over
// into the next, and after a goal it is the goal it speaks of.
//
// All of it follows from the clock. Every name is made up. CC0-1.0.
// =============================================================================
#pragma once

#include "hud.h"
#include "stadium.h"

namespace px {

class LedBand {
public:
    struct Party { bool on = false, russian = false; float t = 0.0f; Rgb shirt, trim; }; // a goal, how long ago, and whose
    static constexpr float kHold = 5.2f, kRoll = 0.55f;                                  // seconds an advertiser has, and what it takes to turn him over
    static constexpr int   kSpots = 8;

    static bool belongs(const Stadium& st) { return st.plan.barrier >= 2; } // a rail or a bare wall carries no advertising
    static int  spot(float t) { return static_cast<int>(std::floor(t / kHold)) % kSpots; }

    void draw(Painter& p, const Hud& hud, const PropBank& props, const Stadium& st, const Ambience& a, float t, const Party& party) const {
        const int l = -st.hl - st.margin_side - 7, r = -l, by = st.boards_y, y = by - Stadium::kBoardH, in = Stadium::kShelterIn, out = in + Stadium::kShelterW;
        const Show s = party.on ? cheer(party) : show(t);
        struct Part { int x0, x1, h; };
        const Part part[5] = { { l, -out, Stadium::kBoardH }, { -out, -in, 3 }, { -in, in, Stadium::kBoardH }, { in, out, 3 }, { out, r, Stadium::kBoardH } }; // above the roofs of the dugouts only its upper edge shows
        for (const Part& q : part) {
            const Clip c{ p.dev_x(static_cast<float>(q.x0)), p.dev_y(static_cast<float>(y)), p.dev_x(static_cast<float>(q.x1)), p.dev_y(static_cast<float>(y + q.h)) };
            if (c.x1 <= -p.pad_x || c.x0 >= p.view_w + p.pad_x) continue;
            const int up = iround(s.roll * static_cast<float>(Stadium::kBoardH * p.zoom)), step = p.snap ? up / p.zoom * p.zoom : up;
            face(p, hud, a, s.now, c, y, -step, l, r, t, q.h > 3);
            if (step) face(p, hud, a, s.next, c, y, Stadium::kBoardH * p.zoom - step, l, r, t, q.h > 3);
            for (int x = q.x0; x < q.x1; x += props.mesh.w) { // the lamps of it, in rows and in cabinets
                AtlasRect m = props.mesh;
                m.w = std::min(m.w, q.x1 - x); m.h = q.h;
                p.world(m, static_cast<float>(x), static_cast<float>(y), 0, 0, ROW_PROPS);
            }
        }
        const Rgb   glow = tone(a, mix(hex(s.now.face), hex(s.now.ink), 0.30f));
        const float wet = a.wet ? 1.6f : 1.0f, shine = (a.night ? 0.20f : (a.overcast || a.wet ? 0.08f : 0.0f)) * wet;
        if (shine > 0.0f) // it lies on the paving before it, further down when that is wet
            for (const Part& q : part) {
                if (q.h == 3) continue;
                const int x0 = p.dev_x(static_cast<float>(q.x0)), w = p.dev_x(static_cast<float>(q.x1)) - x0, reach = a.wet ? 4 : 3;
                for (int k = 0; k < 3; ++k) p.fill(x0, p.dev_y(static_cast<float>(by + 1 + k * reach)), w, reach * p.zoom, rgba8(glow, shine * (1.0f - 0.33f * static_cast<float>(k))));
            }
        // Behind the goals it faces the pitch: from here there is only its upper edge, and the colours that run along it.
        const int yt = -st.hw - st.margin_far - 2 - Stadium::kPaveFar, yb = st.hw + st.margin_near + 2 + Stadium::kPaveNear, len = 26;
        const int at = iround(t * 22.0f) % (2 * len);
        for (int side : { -1, 1 })
            for (int k = -2, from = yt - 2 * len + at; from < yb; ++k, from += len) {
                const int y0 = std::max(from, yt), y1 = std::min(from + len, yb);
                if (y1 > y0) p.fill(p.dev_x(static_cast<float>(side < 0 ? l : r - 5)), p.dev_y(static_cast<float>(y0)), 5 * p.zoom, (y1 - y0) * p.zoom, rgba8(tone(a, hex(k & 1 ? s.now.spark : s.now.face))));
            }
    }

private:
    enum Way : uint8_t { Glide, Panels, Arrows };
    struct Spot { const char* text; uint32_t face, ink, spark; Way way; };
    struct Show { Spot now, next; float roll = 0.0f; };
    struct Clip { int x0, y0, x1, y1; }; // screen pixels

    static const Spot& spot_of(int i) {
        static constexpr Spot k[kSpots] = {
            { "BITKICK", 0x0E1B3C, 0xF7FBFF, 0x38A6FF, Arrows },      { "SOVA TEA", 0x0C5B3E, 0xFFF3D2, 0x7BD88F, Glide },
            { "PIXORA", 0x5B1C80, 0xFFE05A, 0xD66BFF, Panels },       { "LUMOKO", 0xE9EEF4, 0x1A2F6E, 0xFF5A3C, Glide },
            { "NIGHT TRAM", 0x0A0D16, 0x5FE3FF, 0x2C6BFF, Arrows },   { "GOLDEN BOOT", 0x1C1406, 0xFFC83C, 0xFF8A2A, Panels },
            { "8 WAVES", 0x0B55B8, 0xFFFFFF, 0x4FD8FF, Glide },       { "TEAPOT & CO", 0xB3202E, 0xFFF1E0, 0xFFB03A, Panels } };
        return k[i % kSpots];
    }
    static Show show(float t) {
        const float u = t / kHold, in = (u - std::floor(u)) * kHold;
        const int   n = spot(t);
        return { spot_of(n), spot_of(n + 1), in > kHold - kRoll ? smooth01((in - (kHold - kRoll)) / kRoll) : 0.0f };
    }
    static uint32_t raw(Rgb c) { return rgba8(c) & 0x00FFFFFFu; }
    static uint32_t turned(uint32_t bgr) { return (bgr & 0xFFu) << 16 | (bgr & 0xFF00u) | (bgr >> 16 & 0xFFu); }
    static Show cheer(const Party& party) { // the colours of those who scored, changing places twice a second
        auto light = [](Rgb c) { return 0.30f * c.r + 0.59f * c.g + 0.11f * c.b; };
        const Rgb  ink = std::fabs(light(party.shirt) - light(party.trim)) > 0.34f ? party.trim : (light(party.shirt) > 0.52f ? hex(0x14161E) : hex(0xFFFFFF)); // it has to be read from the other side of the ground
        const bool turn = std::fmod(party.t, 0.84f) > 0.42f;
        const uint32_t a = turned(raw(party.shirt)), b = turned(raw(ink));
        static const Line kRussian = pixel_text("ГОЛ!");
        const Spot s{ party.russian ? kRussian.c_str() : "GOAL!", turn ? b : a, turn ? a : b, turn ? a : b, Panels };
        return { s, s, 0.0f };
    }
    // It shines by itself. In the sun that is not much, at night it is all there is.
    static Rgb tone(const Ambience& a, Rgb c) { return a.night ? c : (a.overcast || a.wet || a.fog ? mix(c, hex(0x8C949C), 0.06f) : mix(mul(c, 0.94f), hex(0xB9B7AE), 0.13f)); }

    static void put(Painter& p, const Hud& hud, const char* s, int x, int y, const Clip& c, uint32_t color) { // letters that end where the band does
        for (; *s; ++s) {
            AtlasRect g = hud.bank->glyph[static_cast<uint8_t>(*s)];
            const int step = (glyph_width(*s) + 1) * p.zoom;
            if (g.w && x < c.x1 && x + g.w * p.zoom > c.x0) {
                const int left = std::max(0, (c.x0 - x + p.zoom - 1) / p.zoom), right = std::max(0, (x + g.w * p.zoom - c.x1 + p.zoom - 1) / p.zoom), top = std::max(0, (c.y0 - y + p.zoom - 1) / p.zoom), low = std::max(0, (y + g.h * p.zoom - c.y1 + p.zoom - 1) / p.zoom);
                if (left + right < g.w && top + low < g.h) {
                    g.x += left; g.w -= left + right; g.y += top; g.h -= top + low;
                    p.at(g, x + left * p.zoom, y + top * p.zoom, p.zoom, ROW_TEXT, color);
                }
            }
            x += step;
        }
    }
    static void band(Painter& p, int x0, int x1, int y0, int y1, const Clip& c, uint32_t color) { x0 = std::max(x0, c.x0); x1 = std::min(x1, c.x1); y0 = std::max(y0, c.y0); y1 = std::min(y1, c.y1); if (x1 > x0 && y1 > y0) p.fill(x0, y0, x1 - x0, y1 - y0, color); }

    // One advertiser over a part of the band, dy screen pixels off its place while he rolls away or comes.
    static void face(Painter& p, const Hud& hud, const Ambience& a, const Spot& s, const Clip& c, int y, int dy, int l, int r, float t, bool words) {
        const int      z = p.zoom, top = p.dev_y(static_cast<float>(y)) + dy, foot = top + Stadium::kBoardH * z, tw = text_width(s.text);
        const uint32_t ink = rgba8(tone(a, hex(s.ink))), spark = rgba8(tone(a, hex(s.spark)));
        band(p, c.x0, c.x1, top, foot, c, rgba8(tone(a, hex(s.face))));
        if (!words) return;
        if (s.way == Panels) { // the name in every cabinet, and a light that runs along under it
            const int w = std::max(tw + 22, 64);
            for (int x = l - (l % w + w) % w, n = 0; x < r; x += w, ++n) {
                const int at = p.dev_x(static_cast<float>(x));
                if (at > c.x1 || at + w * z < c.x0) continue;
                put(p, hud, s.text, at + (w - tw) / 2 * z, top + 2 * z, c, ink);
                const int run = static_cast<int>(t * 46.0f) % (w * 3) - (n % 3) * w;
                band(p, at + run * z, at + (run + 14) * z, foot - z, foot, c, spark);
            }
            return;
        }
        const int   gap = s.way == Arrows ? 34 : 26, w = tw + gap;
        const float slide = std::fmod(t * (s.way == Arrows ? 21.0f : 13.0f), static_cast<float>(w));
        for (int x = l - w; x < r + w; x += w) {
            const int at = p.dev_x(static_cast<float>(x) - slide + static_cast<float>(w));
            if (at > c.x1 || at + w * z < c.x0) continue;
            put(p, hud, s.text, at, top + 2 * z, c, ink);
            if (s.way == Glide) { // a diamond between two of them
                const int m = at + (tw + gap / 2) * z;
                for (int k = 0; k < 3; ++k) band(p, m - (1 + k) * z, m + (1 + k) * z, top + (3 + k) * z, top + (8 - k) * z, c, spark);
            } else for (int k = 0; k < 3; ++k) { // three arrows, one after the other
                const int  m = at + (tw + 7 + k * 8) * z;
                const bool lit = static_cast<int>(t * 6.0f) % 4 != k;
                for (int q = 0; q < 4; ++q) { band(p, m - q * z + 4 * z, m - q * z + 6 * z, top + (5 - q) * z, top + (6 - q) * z, c, lit ? spark : ink); band(p, m - q * z + 4 * z, m - q * z + 6 * z, top + (5 + q) * z, top + (6 + q) * z, c, lit ? spark : ink); }
            }
        }
    }
};

} // namespace px
