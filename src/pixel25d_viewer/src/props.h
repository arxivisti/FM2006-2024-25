// =============================================================================
// props.h - the ball, flags, cards, shadows, floodlights, weather and turf sprites.
// CC0-1.0.
// =============================================================================
#pragma once

#include "sprite_forge.h"

namespace px {

enum PropIx : uint8_t { // slots of the shared props palette
    PX_NONE, PX_OUTLINE,
    PX_POST, PX_POST_D, PX_NET_L, PX_NET, PX_NET_D, // the first of the net: stretched by the ball
    PX_SHADE, PX_SHADE_SOFT,
    PX_BALL_L, PX_BALL, PX_BALL_D, PX_BALL_K, PX_BALL_G, // the last one: gold, on the ball of 2005 to 2014
    PX_FLAG_L, PX_FLAG, PX_FLAG_D, PX_POLE, PX_POLE_D,
    PX_RAIN, PX_RAIN_SOFT, PX_SNOW, PX_SNOW_D, PX_SPLASH,
    PX_MAST_L, PX_MAST, PX_MAST_D, PX_LAMP, PX_LAMP_RIM, PX_GLOW1, PX_GLOW2, PX_GLOW3,
    PX_FOG,
    PX_BIT_L, PX_BIT, PX_BIT_D,             // grass and soil in the air
    PX_DROP_L, PX_DROP, PX_DROP_D,          // water
    PX_PUFF_L, PX_PUFF, PX_PUFF_D,          // snow
    PX_SCUFF, PX_SCUFF_L, PX_SHEEN,         // marks on the turf
    PX_YELLOW_L, PX_YELLOW, PX_YELLOW_D, PX_RED_L, PX_RED, PX_RED_D, // cards and the linesman's flag
    PX_BEAM1, PX_BEAM2, PX_BEAM3,           // light in the air
    PX_DUST_L, PX_DUST, PX_DUST_D,          // what a body stirs up on dry ground
    PX_FLASH, PX_FLASH_D, PX_GHOST,         // sparks, cameras, the trail of a hard shot
    PX_MESH,                                // between the lamps of a band of light
    PX_HAZE1, PX_HAZE2, PX_HAZE3,           // fog that drifts, thick to thin
    PX_BALL_B, PX_BALL_R,                   // blue and red, on the ball of the turn of the century
    PX_GLASS_L, PX_GLASS, PX_GLASS_D, PX_STRAP, // goggles: the glint, the lens, its frame, the strap round the head
    PX_COUNT
};

// cold: green grass, but the months in which the leagues play with the yellow ball.
inline Palette make_props_palette(const Grade& g, bool snow, bool night, bool cold = false) {
    Palette p{};
    auto put = [&](PropIx ix, Rgb c, float a = 1.0f) { p[ix] = rgba8(graded(c, g), a); };
    put(PX_OUTLINE, hex(kOutlineHex));
    put(PX_POST, hex(0xF7F2E6)); put(PX_POST_D, hex(0xBDB6B4));
    if (snow) put(PX_NET_L, hex(0x55677C), 0.88f); else put(PX_NET_L, hex(0xFFFFFF), 0.90f);
    if (snow) { put(PX_NET, hex(0x7C8C9C), 0.62f); put(PX_NET_D, hex(0x8595A4), 0.44f); } // white on white would vanish
    else      { put(PX_NET, hex(0xF2EEE4), 0.62f); put(PX_NET_D, hex(0xCFCBC8), 0.40f); }
    put(PX_SHADE, hex(0x1B2A1E), 1.0f); put(PX_SHADE_SOFT, hex(0x1B2A1E), 0.52f);
    if (snow) { put(PX_BALL_L, hex(0xF9A24E)); put(PX_BALL, hex(0xE77E2E)); put(PX_BALL_D, hex(0xB4552A)); put(PX_BALL_K, hex(0x5A2B25)); put(PX_BALL_G, hex(0xFFD49A)); }
    else if (cold) { put(PX_BALL_L, hex(0xFFF36B)); put(PX_BALL, hex(0xF2D92E)); put(PX_BALL_D, hex(0xB89A22)); put(PX_BALL_K, hex(0x4A2A6A)); put(PX_BALL_G, hex(0xE0702A)); }
    else      { put(PX_BALL_L, hex(0xFFFDF5)); put(PX_BALL, hex(0xEDE8DE)); put(PX_BALL_D, hex(0xB9B3B4)); put(PX_BALL_K, hex(0x3A3440)); put(PX_BALL_G, hex(0xCF9B36)); }
    put(PX_BALL_B, snow ? hex(0x2E2A5A) : hex(0x2746A8)); put(PX_BALL_R, snow ? hex(0x7A1E22) : hex(0xCC2F33));
    put(PX_GLASS_L, hex(0xFFF0A6)); put(PX_GLASS, hex(0xFFA32B)); put(PX_GLASS_D, hex(0xD9601A)); put(PX_STRAP, hex(0x1B171C));
    put(PX_FLAG_L, hex(0xF2C255)); put(PX_FLAG, hex(0xDE9F3A)); put(PX_FLAG_D, hex(0xAE7030));
    put(PX_POLE, hex(0xEDE6D8)); put(PX_POLE_D, hex(0xA9A2A2));
    put(PX_RAIN, hex(0xDCE9F2), night ? 0.60f : 0.52f); put(PX_RAIN_SOFT, hex(0xC9DBE8), night ? 0.34f : 0.30f);
    put(PX_SNOW, hex(0xFFFFFF), 0.95f); put(PX_SNOW_D, hex(0xDDE7EE), 0.80f);
    put(PX_SPLASH, hex(0xE4F0F6), 0.55f);
    put(PX_MAST_L, hex(0xA9A7AC)); put(PX_MAST, hex(0x7B7A83)); put(PX_MAST_D, hex(0x4E4C58));
    p[PX_LAMP]     = rgba8(night ? hex(0xFFFBE6) : hex(0xC9CFD2));
    p[PX_LAMP_RIM] = rgba8(night ? hex(0xFFE9A6) : hex(0x8D949A));
    p[PX_GLOW1]    = rgba8(hex(0xFFF3C9), 0.40f);
    p[PX_GLOW2]    = rgba8(hex(0xFFEFC0), 0.20f);
    p[PX_GLOW3]    = rgba8(hex(0xFFECB8), 0.09f);
    put(PX_FOG, hex(0xE3E6E6), 0.55f);
    put(PX_BIT_L, hex(0xA9C878)); put(PX_BIT, hex(0x5F8140)); put(PX_BIT_D, hex(0x6A5238));
    put(PX_DROP_L, hex(0xF4FBFF), 0.95f); put(PX_DROP, hex(0xC5DCEA), 0.85f); put(PX_DROP_D, hex(0x93B4CC), 0.70f);
    put(PX_PUFF_L, hex(0xFFFFFF)); put(PX_PUFF, hex(0xE4ECF2)); put(PX_PUFF_D, hex(0xBFCCDA));
    if (snow) { put(PX_SCUFF, hex(0x7E9A6C), 0.62f); put(PX_SCUFF_L, hex(0xB9C9B4), 0.60f); } // the grass comes through
    else      { put(PX_SCUFF, hex(0x4B4527), 0.46f); put(PX_SCUFF_L, hex(0x8E8A55), 0.40f); }
    put(PX_SHEEN, hex(0xB9D3DC), 0.42f);
    put(PX_YELLOW_L, hex(0xFFE27A)); put(PX_YELLOW, hex(0xF5C62E)); put(PX_YELLOW_D, hex(0xB98A22));
    put(PX_RED_L, hex(0xF2766A)); put(PX_RED, hex(0xD63A30)); put(PX_RED_D, hex(0x92262A));
    put(PX_DUST_L, hex(0xEDE3C4), 0.62f); put(PX_DUST, hex(0xD3C59B), 0.50f); put(PX_DUST_D, hex(0xA89B70), 0.34f);
    p[PX_FLASH] = rgba8(hex(0xFFFFFF)); p[PX_FLASH_D] = rgba8(hex(0xFFF6D8), 0.86f); // light of their own, whatever the hour
    put(PX_GHOST, snow ? hex(0xF2A45C) : (cold ? hex(0xFFF08A) : hex(0xFFFDF5)));
    p[PX_MESH] = rgba8(hex(0x05060A), 0.17f);
    put(PX_HAZE1, hex(0xE6E9EA), 0.42f); put(PX_HAZE2, hex(0xE2E6E8), 0.27f); put(PX_HAZE3, hex(0xDEE3E6), 0.14f);
    p[PX_BEAM1] = rgba8(hex(0xFFF4D0), 0.26f); p[PX_BEAM2] = rgba8(hex(0xFFF2CC), 0.17f); p[PX_BEAM3] = rgba8(hex(0xFFF0C8), 0.10f);
    return p;
}

// -----------------------------------------------------------------------------
// The ball: a real sphere with the twelve dark panels of a football, turned
// about the axis it rolls on and sampled at 5x5 pixels inside a contour. Every time has
// a design of our own in its taste, nobody's match ball: from 2005 to 2014 six long dark
// blades with a golden edge (kind 1), up to 2001 panels in blue and red (2), from 2002 to
// 2004 four large golden stars with a dark heart among small dark dots (3). High in the air it is nearer to the camera:
// one and then two pixels larger (`big`), so that nobody takes a cross for a pass.
// -----------------------------------------------------------------------------
inline constexpr int kBallCell = 7, kBallPhases = 12;

inline Image8 make_ball(int dir, int phase, int kind = 0, int big = 0) {
    const float a    = static_cast<float>(dir) * kPi / 4.0f;
    const Vec3  axis = { -std::sin(a), std::cos(a), 0.0f };           // level, square to the direction of travel
    const float t    = -static_cast<float>(phase) * kTau / static_cast<float>(kBallPhases);
    const float g    = 1.6180339887f;
    Vec3        panel[12];
    int         n = 0;
    for (float s : { -1.0f, 1.0f })
        for (float u : { -1.0f, 1.0f }) {
            panel[n++] = norm({ 0.0f, s, u * g });
            panel[n++] = norm({ s, u * g, 0.0f });
            panel[n++] = norm({ u * g, 0.0f, s });
        }
    const int   cell = kBallCell + big;
    const float mid = static_cast<float>(cell - 1) * 0.5f, more = static_cast<float>(big) * 0.5f, inner = big ? 2.45f + more : 0.0f, outer = big ? 3.26f + more : 0.0f;
    Image8 img(cell, cell);
    for (int y = 0; y < cell; ++y)
        for (int x = 0; x < cell; ++x) {
            const float dx = static_cast<float>(x) - mid, dy = static_cast<float>(y) - mid, d2 = dx * dx + dy * dy;
            if (d2 > (big ? outer * outer : 10.6f)) continue;
            if (d2 > (big ? inner * inner : 6.0f)) { img.set(x, y, PX_OUTLINE); continue; }
            const float nx = dx / (2.75f + more), ny = dy / (2.75f + more), nz = std::sqrt(std::max(0.0f, 1.0f - nx * nx - ny * ny));
            // Screen space back to the ground: the camera looks down at the ball.
            const Vec3 w = { nx, ny * 0.55f + nz * 0.835f, -ny * 0.835f + nz * 0.55f };
            // Undo the roll (Rodrigues).
            const Vec3 v = w * std::cos(t) + cross(axis, w) * std::sin(t) + axis * (dot(axis, w) * (1.0f - std::cos(t)));
            float      best = -1.0f;
            int        which = 0;
            for (int k = 0; k < 12; ++k) if (const float q = dot(panel[k], v); q > best) { best = q; which = k; }
            const float light = -nx * 0.5f - ny * 0.65f + nz * 0.35f;
            const uint8_t white = light > 0.55f ? PX_BALL_L : (light < -0.12f ? PX_BALL_D : PX_BALL);
            if (kind == 1) {
                const float c[3] = { v.x, v.y, v.z };
                int a3 = 0;
                for (int k = 1; k < 3; ++k) if (std::fabs(c[k]) > std::fabs(c[a3])) a3 = k; // the side of the cube he looks at
                const float along = c[(a3 + 1) % 3] / 0.72f, across = c[(a3 + 2) % 3] / 0.33f, e = along * along + across * across;
                img.set(x, y, e < 1.0f ? PX_BALL_K : (e < 2.0f && std::fabs(along) < 0.90f ? PX_BALL_G : white));
                continue;
            }
            if (kind >= 2) {
                const bool other = (which * 5 + 1) % 12 < 4; // every third of the twelve
                if (kind == 2) img.set(x, y, best > 0.910f ? (other ? uint8_t{ PX_BALL_R } : uint8_t{ PX_BALL_B }) : white);
                else img.set(x, y, best > (other ? 0.955f : 0.945f) ? uint8_t{ PX_BALL_K } : (other && best > 0.80f ? uint8_t{ PX_BALL_G } : white));
                continue;
            }
            img.set(x, y, best > 0.915f ? uint8_t{ PX_BALL_K } : white);
        }
    return img;
}

inline Image8 make_shadow(float rx, float ry) { // soft oval: a firm core and a half-tone rim
    const int w = 2 * static_cast<int>(std::ceil(rx)) + 1, h = 2 * static_cast<int>(std::ceil(ry)) + 1;
    Image8    img(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float dx = (static_cast<float>(x) - static_cast<float>(w / 2)) / rx, dy = (static_cast<float>(y) - static_cast<float>(h / 2)) / ry;
            const float d = dx * dx + dy * dy;
            if (d <= 1.0f) img.set(x, y, d < 0.52f ? PX_SHADE : PX_SHADE_SOFT);
        }
    return img;
}

inline Image8 make_dust(int size) { // a small cloud: light above, thinner at the edge; it grows as it gets old
    static constexpr const char* const kArt[3][7] = {
        { ".......", "..ll...", ".lmmd..", ".mmmd..", "..dd...", ".......", "......." },
        { "...ll..", ".llmml.", "lmmmmmd", "mmmmmdd", ".mdddd.", "..d.d..", "......." },
        { "..l.ll.", "l.mm.ml", ".m.mm.d", "m.m.m.d", ".dm.d.d", "d..d.d.", "..d.d.." } };
    Image8 img(7, 7);
    for (int y = 0; y < 7; ++y) for (int x = 0; x < 7; ++x) { const char c = kArt[size][y][x]; if (c != '.') img.set(x, y, c == 'l' ? PX_DUST_L : (c == 'm' ? PX_DUST : PX_DUST_D)); }
    return img;
}

// Light that is gone again after a moment. size 0 a small cross, 1 a star with four rays, 2 the
// same with a ring of sparks: a ball against the post, a camera in the stand.
inline Image8 make_spark(int size) {
    static constexpr const char* const kArt[3][9] = {
        { ".........", ".........", ".........", "....s....", "...sSs...", "....s....", ".........", ".........", "........." },
        { ".........", "....s....", "....s....", "...sSs...", ".ssSSSss.", "...sSs...", "....s....", "....s....", "........." },
        { "....s....", ".s..s..s.", "..s...s..", "....S....", "ss.SSS.ss", "....S....", "..s...s..", ".s..s..s.", "....s...." } };
    Image8 img(9, 9);
    for (int y = 0; y < 9; ++y) for (int x = 0; x < 9; ++x) { const char c = kArt[size][y][x]; if (c != '.') img.set(x, y, c == 'S' ? PX_FLASH : PX_FLASH_D); }
    return img;
}
// Where a hard shot has just been: the ball without its contour, smaller every time.
inline Image8 make_ghost(int size) {
    static constexpr int kD[4] = { 5, 4, 3, 2 };
    const int d = kD[size];
    Image8 img(d, d, PX_GHOST);
    if (d > 3) for (int x : { 0, d - 1 }) for (int y : { 0, d - 1 }) img.set(x, y, 0);
    return img;
}

inline constexpr int kFlagFrames = 8;
inline Image8 make_corner_flag(int frame, bool to_right) { // 13x24, the pole stands on the bottom middle
    Image8 img(13, 24);
    for (int y = 1; y < 23; ++y) { img.set(6, y, PX_POLE); img.set(5, y, PX_OUTLINE); img.set(7, y, PX_OUTLINE); }
    img.set(6, 0, PX_OUTLINE); img.set(6, 23, PX_OUTLINE);
    Image8 cloth(13, 24);
    const float t = static_cast<float>(frame) * kTau / static_cast<float>(kFlagFrames);
    for (int i = 0; i < 5; ++i) {
        const float wave = std::sin(t - static_cast<float>(i) * 1.15f) * (0.35f + 0.28f * static_cast<float>(i));
        const int   x = to_right ? 7 + i : 5 - i, y0 = 2 + iround(wave), h = 6 - (i > 3 ? 1 : 0);
        for (int y = 0; y < h; ++y) cloth.set(x, y0 + y, wave > 0.45f ? PX_FLAG_D : (wave < -0.45f ? PX_FLAG_L : PX_FLAG));
    }
    for (int y = 0; y < 24; ++y)
        for (int x = 0; x < 13; ++x) {
            if (cloth.get(x, y)) img.set(x, y, cloth.get(x, y));
            else if (!img.get(x, y) && (cloth.get(x - 1, y) || cloth.get(x + 1, y) || cloth.get(x, y - 1) || cloth.get(x, y + 1))) img.set(x, y, PX_OUTLINE);
        }
    return img;
}

inline Image8 make_floodlight() { // 46x112: a lattice tower with twenty lamps, foot at the bottom middle
    Image8 img(46, 112);
    for (int y = 24; y < 112; ++y) { // two legs that come together, cross-braced
        const int half = 3 + (y - 24) / 20;
        img.set(23 - half, y, PX_MAST_L); img.set(22 - half, y, PX_OUTLINE);
        img.set(22 + half, y, PX_MAST); img.set(23 + half, y, PX_OUTLINE);
    }
    for (int y = 26; y < 110; y += 11) {
        const int a = 3 + (y - 24) / 20, b = 3 + (y + 11 - 24) / 20;
        line_px(23 - a, y, 22 + b, std::min(y + 11, 111), [&](int i, int j) { if (!img.get(i, j)) img.set(i, j, PX_MAST_D); });
        line_px(22 + a, y, 23 - b, std::min(y + 11, 111), [&](int i, int j) { if (!img.get(i, j)) img.set(i, j, PX_MAST); });
        img.fill_rect(23 - a, y, 2 * a, 1, PX_MAST);
    }
    img.fill_rect(1, 1, 44, 24, PX_OUTLINE);
    img.fill_rect(2, 2, 42, 22, PX_MAST_D);
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 7; ++i) {
            const int x = 3 + i * 6, y = 3 + j * 5;
            img.fill_rect(x, y, 4, 4, PX_LAMP_RIM);
            img.fill_rect(x + 1, y, 2, 4, PX_LAMP);
            img.fill_rect(x, y + 1, 4, 2, PX_LAMP);
        }
    return img;
}
inline Image8 make_glow(int r) { // dithered halo, no smooth gradients
    Image8 img(2 * r, r * 2);
    for (int y = 0; y < img.h; ++y)
        for (int x = 0; x < img.w; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f) / static_cast<float>(r) - 1.0f, dy = (static_cast<float>(y) + 0.5f) / static_cast<float>(r) - 1.0f;
            const float v  = (1.0f - std::sqrt(dx * dx * 0.80f + dy * dy)) * 3.1f + bayer4(x, y) - 0.5f;
            if (v > 0.5f) img.set(x, y, v > 2.2f ? PX_GLOW1 : (v > 1.3f ? PX_GLOW2 : PX_GLOW3));
        }
    return img;
}

// A sheet of light that falls from the lamps in a corner across the ground: a cone made of
// dithered pixels, strongest at the lamps, gone before it reaches the middle of the pitch.
inline constexpr int kBeamW = 220, kBeamH = 150;
inline Image8 make_beam() { // from the top left corner down to the right
    Image8 img(kBeamW, kBeamH);
    for (int y = 0; y < kBeamH; ++y)
        for (int x = 0; x < kBeamW; ++x) {
            const float dx = static_cast<float>(x) + 6.0f, dy = static_cast<float>(y) + 4.0f, d = std::sqrt(dx * dx + dy * dy), a = std::atan2(dy, dx);
            const float spread = std::fabs(a - 0.56f) / 0.50f; // the axis of the cone and its half angle
            if (spread > 1.0f) continue;
            const float ribs = 0.80f + 0.20f * std::cos(a * 46.0f);                       // one lamp beside the other
            const float v = (1.0f - spread * spread) * ribs * sat(1.0f - d / 236.0f) * 3.4f + (bayer4(x, y) - 0.5f);
            if (v > 0.5f) img.set(x, y, v > 2.3f ? PX_BEAM1 : (v > 1.3f ? PX_BEAM2 : PX_BEAM3));
        }
    return img;
}
// Four masts throw four shadows. This is one of them, for a man lit from the upper left.
inline Image8 make_cast_shadow(bool up) {
    Image8 img(17, 9);
    for (int y = 0; y < img.h; ++y)
        for (int x = 0; x < img.w; ++x) { // a slanted oval, wide at the feet and thin at the head
            const float u = (static_cast<float>(x) + 0.5f) / 17.0f, axis = 1.0f + u * 6.6f, half = 2.1f - 1.0f * u;
            const float d = std::fabs(static_cast<float>(y) + 0.5f - axis) / half;
            if (d <= 1.0f) img.set(x, up ? img.h - 1 - y : y, d < 0.5f && u < 0.72f ? PX_SHADE : PX_SHADE_SOFT);
        }
    return img;
}
inline Image8 make_card(bool red) { // 7x9 with its contour
    const uint8_t l = red ? PX_RED_L : PX_YELLOW_L, b = red ? PX_RED : PX_YELLOW, d = red ? PX_RED_D : PX_YELLOW_D;
    Image8 img(7, 9, PX_OUTLINE);
    for (auto [x, y] : { std::pair{ 0, 0 }, { 6, 0 }, { 0, 8 }, { 6, 8 } }) img.set(x, y, 0);
    img.fill_rect(1, 1, 5, 7, b); img.fill_rect(1, 1, 5, 1, l); img.fill_rect(1, 1, 1, 7, l); img.fill_rect(2, 7, 4, 1, d); img.fill_rect(5, 2, 1, 6, d);
    return img;
}
// The linesman's flag, quartered yellow and red. pose 0 carried low, 1 straight up, 2 out to
// the side; four frames of flutter. The hand holds it at (kPennyX, kPennyY).
inline constexpr int kPennyW = 25, kPennyH = 25, kPennyX = 12, kPennyY = 12;
inline Image8 make_penny(int pose, int frame) {
    Image8 b(kPennyW, kPennyH);
    static constexpr float kAngle[3] = { 128.0f, 4.0f, 58.0f }; // of the stick against the vertical
    const float a = deg(kAngle[pose]), sa = std::sin(a), ca = std::cos(a), t = static_cast<float>(frame) * kTau / 4.0f;
    for (float s = -2.0f; s <= 11.0f; s += 0.5f) b.set(iround(kPennyX + s * sa), iround(kPennyY - s * ca), PX_POLE);
    for (float s = 4.5f; s <= 11.0f; s += 0.4f)
        for (float i = 0.7f; i <= 7.5f; i += 0.5f) {
            const float w = std::sin(t - i * 0.8f) * 0.16f * i, x = kPennyX + s * sa + (pose == 1 ? i : (pose == 2 ? i * 0.30f : i * 0.25f)), y = kPennyY - s * ca + w + (pose == 1 ? 0.0f : i * 0.92f);
            b.set(iround(x), iround(y), ((s > 7.8f) != (i > 4.0f)) ? (w > 0.6f ? PX_RED_D : PX_RED) : (w > 0.6f ? PX_YELLOW_D : PX_YELLOW));
        }
    Image8 o = b;
    for (int y = 0; y < b.h; ++y) for (int x = 0; x < b.w; ++x) if (!b.get(x, y) && (b.get(x + 1, y) || b.get(x - 1, y) || b.get(x, y + 1) || b.get(x, y - 1))) o.set(x, y, PX_OUTLINE);
    return o;
}

// Every second row of a band of light is a little darker, and every cabinet ends in a seam.
inline constexpr int kMeshW = 64, kMeshH = 11;
inline Image8 make_mesh() {
    Image8 img(kMeshW, kMeshH);
    for (int y = 0; y < kMeshH; ++y) for (int x = 0; x < kMeshW; ++x) if ((y & 1) || x == kMeshW - 1) img.set(x, y, PX_MESH);
    return img;
}
// A bank of fog: a few round clouds that run into each other, in three tones that are dithered into one another.
inline constexpr int kHazeW = 190, kHazeH = 46;
inline Image8 make_haze(int k) {
    Image8 img(kHazeW, kHazeH);
    struct Puff { float x, y, rx, ry; } puff[9];
    Rng r(610u + static_cast<uint32_t>(k) * 37u);
    for (int i = 0; i < 9; ++i) puff[i] = { 24.0f + 142.0f * static_cast<float>(i) / 8.0f + r.range(-6.0f, 6.0f), 23.0f + r.range(-7.0f, 7.0f), r.range(19.0f, 36.0f), r.range(7.0f, 14.0f) };
    for (int y = 0; y < kHazeH; ++y) for (int x = 0; x < kHazeW; ++x) {
        float v = 0.0f;
        for (const Puff& q : puff) { const float dx = (static_cast<float>(x) - q.x) / q.rx, dy = (static_cast<float>(y) - q.y) / q.ry, d = dx * dx + dy * dy; if (d < 1.0f) v += (1.0f - d) * (1.0f - d); }
        v = std::min(v * 2.1f, 2.7f) + (bayer4(x, y) - 0.5f) * 0.9f;
        if (v > 0.55f) img.set(x, y, v > 2.2f ? PX_HAZE1 : (v > 1.3f ? PX_HAZE2 : PX_HAZE3));
    }
    return img;
}

// Goggles against the light and against elbows: two amber lenses in one frame, a strap round the head.
// The cell is that of a head (heads.h), so they sit wherever the head goes. Views as there, left ones mirrored.
inline Image8 make_goggles(int dir) {
    static constexpr int kView[8] = { 2, 1, 0, 1, 2, 3, 4, 3 };
    static constexpr const char* const kArt[5][4] = { // rows 9 to 12
        { "...tFFFFFFFFt...", "..tFLggFFLggFt..", "..tFgggFFgggFt..", "...tFFF..FFFt..." },
        { "...tttFFFFFFF...", "..tttFLggFLgF...", "..tttFgggFggF...", ".....FFFF.FFF..." },
        { "...ttttttFFFF...", "..tttttttFLgF...", "..tttttttFggF...", ".........FFFF..." },
        { "................", "..tttttttttttF..", "...ttttttttttF..", "................" },
        { "................", "..tttttttttttt..", "...tttttttttt...", "................" } };
    Image8 img(16, 18);
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 16; ++x) {
        const char c = kArt[kView[dir & 7]][y][x];
        if (c != '.') img.set(x, y + 9, c == 'F' ? PX_GLASS_D : (c == 'g' ? PX_GLASS : (c == 'L' ? PX_GLASS_L : PX_STRAP)));
    }
    return dir == 3 || dir == 4 || dir == 5 ? img.mirrored() : img;
}

struct PropBank {
    AtlasRect mesh, haze[3], post; // the last one is never seen, only its shadow
    static constexpr int kBalls = 4;            // see make_ball
    AtlasRect goggles[kDirs];
    AtlasRect ball[kBalls][kDirs][kBallPhases];
    AtlasRect ball_up[kBalls][2][kDirs][kBallPhases]; // the same, higher and higher in the air
    AtlasRect card[2], penny[3][4], beam, shadow_cast[2]; // the shadow falls down the picture or up it
    AtlasRect dust[3], spark[3], ghost[4];
    AtlasRect bit[3][3], ripple[3], mark[2][2]; // [grass, water, snow][size]; [knee, body][dry, wet]
    AtlasRect shadow_man, shadow_long, shadow_ball[4];
    AtlasRect flag[2][kFlagFrames];
    AtlasRect mast, glow;
    AtlasRect rain[3], splash[3], flake[3], hail, digits[10];
    AtlasRect marker;
    AtlasRect goal[2][2]; // [left, right][behind, in front]: redrawn while the net moves

    void build(Atlas& a) {
        for (int d = 0; d < kDirs; ++d) for (int p = 0; p < kBallPhases; ++p) for (int b = 0; b < kBalls; ++b) { ball[b][d][p] = a.add(make_ball(d, p, b)); for (int k = 0; k < 2; ++k) ball_up[b][k][d][p] = a.add(make_ball(d, p, b, k + 1)); }
        for (int d = 0; d < kDirs; ++d) goggles[d] = a.add(make_goggles(d));
        shadow_man  = a.add(make_shadow(8.0f, 3.2f));
        shadow_long = a.add(make_shadow(13.0f, 3.6f));
        for (int i = 0; i < 4; ++i) shadow_ball[i] = a.add(make_shadow(4.0f - static_cast<float>(i) * 0.44f, 2.2f - static_cast<float>(i) * 0.20f)); // smaller with the height, but never too small to be found
        for (int f = 0; f < kFlagFrames; ++f) { flag[0][f] = a.add(make_corner_flag(f, false)); flag[1][f] = a.add(make_corner_flag(f, true)); }
        mast = a.add(make_floodlight());
        glow = a.add(make_glow(46));
        for (int i = 0; i < 3; ++i) { // streaks of three lengths, one pixel wide, leaning with the wind
            const int len = 5 + i * 2;
            Image8    s(1 + len / 3 + 1, len);
            for (int y = 0; y < len; ++y) s.set(s.w - 1 - y / 3, y, y < len / 2 ? PX_RAIN_SOFT : PX_RAIN);
            rain[i] = a.add(s);
        }
        Image8 s0(3, 3), s1(5, 3), s2(7, 3);
        s0.set(1, 1, PX_SPLASH); s0.set(1, 0, PX_SPLASH);
        s1.set(0, 1, PX_SPLASH); s1.set(4, 1, PX_SPLASH); s1.set(2, 2, PX_SPLASH);
        s2.set(0, 1, PX_RAIN_SOFT); s2.set(6, 1, PX_RAIN_SOFT); s2.set(3, 2, PX_RAIN_SOFT); s2.set(3, 0, PX_RAIN_SOFT);
        splash[0] = a.add(s0); splash[1] = a.add(s1); splash[2] = a.add(s2);
        Image8 f0(1, 1, PX_SNOW), f1(2, 2, PX_SNOW), f2(3, 3);
        f1.set(1, 1, PX_SNOW_D);
        for (auto [x, y] : { std::pair{ 1, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 }, { 1, 2 } }) f2.set(x, y, PX_SNOW);
        flake[0] = a.add(f0); flake[1] = a.add(f1); flake[2] = a.add(f2);
        Image8 hl(1, 3, PX_SNOW);
        hl.set(0, 0, PX_SNOW_D);
        hail = a.add(hl);
        for (int d = 0; d < 10; ++d) {
            Image8 g(3, 5);
            for (int y = 0; y < 5; ++y) for (int x = 0; x < 3; ++x) if (kDigit3x5[d][y][x] == '#') g.set(x, y, IX_NUMBER);
            digits[d] = a.add(g);
        }
        card[0] = a.add(make_card(false)); card[1] = a.add(make_card(true));
        for (int q = 0; q < 3; ++q) for (int f = 0; f < 4; ++f) penny[q][f] = a.add(make_penny(q, f));
        beam = a.add(make_beam());
        mesh = a.add(make_mesh());
        post = a.add(Image8(2, 34, PX_POST));
        for (int i = 0; i < 3; ++i) haze[i] = a.add(make_haze(i));
        for (int i = 0; i < 3; ++i) { dust[i] = a.add(make_dust(i)); spark[i] = a.add(make_spark(i)); }
        for (int i = 0; i < 4; ++i) ghost[i] = a.add(make_ghost(i));
        shadow_cast[0] = a.add(make_cast_shadow(false)); shadow_cast[1] = a.add(make_cast_shadow(true));
        for (int soil = 0; soil < 3; ++soil) {
            const uint8_t l = soil == 0 ? PX_BIT_L : (soil == 1 ? PX_DROP_L : PX_PUFF_L), b = static_cast<uint8_t>(l + 1), d = static_cast<uint8_t>(l + 2);
            Image8 small(1, 1, b), mid(2, 2), big(2, 3);
            mid.set(0, 0, l); mid.set(1, 0, b); mid.set(0, 1, b); if (soil) mid.set(1, 1, d);
            big.set(0, 0, l); big.set(0, 1, b); big.set(1, 1, soil ? b : d); big.set(0, 2, d); if (soil == 2) big.set(1, 0, l);
            bit[soil][0] = a.add(small); bit[soil][1] = a.add(mid); bit[soil][2] = a.add(big);
        }
        for (int i = 0; i < 3; ++i) { // rings that run out over standing water
            const int rx = 3 + 3 * i, ry = 1 + i + (i > 1 ? 1 : 0);
            Image8    r(2 * rx + 1, 2 * ry + 1);
            for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
                const float u = static_cast<float>(x - rx) / (static_cast<float>(rx) + 0.3f), v = static_cast<float>(y - ry) / (static_cast<float>(ry) + 0.3f), q = std::sqrt(u * u + v * v);
                if (q <= 1.0f && q > 1.0f - 1.25f / static_cast<float>(ry + 1)) r.set(x, y, i == 2 ? PX_DROP_D : PX_DROP);
            }
            ripple[i] = a.add(r);
        }
        for (int look = 0; look < 2; ++look) for (int wet = 0; wet < 2; ++wet) {
            Image8 m(look ? 7 : 3, look ? 3 : 2);
            for (int y = 0; y < m.h; ++y) for (int x = 0; x < m.w; ++x) {
                const bool corner = (x == 0 || x == m.w - 1) && (y == 0 || y == m.h - 1);
                if (!corner) m.set(x, y, y == 0 && wet ? PX_SHEEN : ((x + y) & 1 && look ? PX_SCUFF_L : PX_SCUFF));
            }
            mark[look][wet] = a.add(m);
        }
        for (auto& side : goal) for (auto& r : side) r = a.reserve(72, 112);
    }
};

} // namespace px
