// =============================================================================
// crowd.h - spectators, their flags and scarves, stewards and substitutes: small,
// quieter than the players, and every one of them reacts to what happens.
// CC0-1.0.
// =============================================================================
#pragma once

#include "props.h"
#include "stadium.h"

namespace px {

inline constexpr int kFanW = 12, kFanH = 15, kFanViews = 3, kFanPoses = 3, kFanHair = 3;

// view 0 from the front, 1 from behind, 2 from the side (looking right)
// pose 0 calm, 1 clapping, 2 arms up; hair 0 short, 1 long, 2 cap in club colour
inline Image8 make_fan(int view, int pose, int hair) {
    Image8 b(kFanW, kFanH); // painted without the contour first
    auto   R = [&](int x, int y, int w, int h, uint8_t v) { b.fill_rect(x, y, w, h, v); };
    // Shoulders and chest.
    R(2, 9, 8, 6, jersey_ix(1, 0, 0));
    R(2, 9, 2, 6, jersey_ix(0, 0, 0));
    R(8, 10, 2, 5, jersey_ix(2, 0, 0));
    if (pose == 0) { R(1, 10, 1, 4, jersey_ix(1, 0, 0)); R(10, 10, 1, 4, jersey_ix(2, 0, 0)); }
    if (pose == 1) { R(1, 9, 1, 3, jersey_ix(1, 0, 0)); R(10, 9, 1, 3, jersey_ix(2, 0, 0)); if (view != 1) R(view == 2 ? 8 : 4, 11, view == 2 ? 3 : 4, 2, IX_SKIN); }
    if (pose == 2) {
        R(0, 3, 2, 6, jersey_ix(1, 0, 0)); R(10, 3, 2, 6, jersey_ix(2, 0, 0));
        R(1, 8, 2, 2, jersey_ix(1, 0, 0)); R(9, 8, 2, 2, jersey_ix(2, 0, 0));
        R(0, 1, 2, 2, IX_SKIN); R(10, 1, 2, 2, IX_SKIN);
    }
    // Head.
    R(3, 2, 6, 7, IX_SKIN);
    R(2, 3, 8, 5, IX_SKIN);
    const uint8_t cap = hair == 2 ? IX_BAND : IX_HAIR, capd = hair == 2 ? IX_COLLAR_D : IX_HAIR_D;
    if (view == 0) {
        R(3, 2, 6, 1, cap); R(2, 3, 8, 2, cap); R(8, 3, 2, 2, capd); R(3, 2, 3, 1, hair == 2 ? cap : uint8_t{ IX_HAIR_L });
        if (hair == 1) { R(2, 5, 1, 4, cap); R(9, 5, 1, 4, capd); }
        b.set(4, 6, IX_EYE); b.set(7, 6, IX_EYE);
        if (pose == 2) R(5, 7, 2, 1, IX_SKIN_D);
    } else if (view == 1) {
        R(3, 2, 6, 1, cap); R(2, 3, 8, hair == 1 ? 6 : 4, cap); R(8, 3, 2, hair == 1 ? 6 : 4, capd); R(3, 2, 3, 1, hair == 2 ? cap : uint8_t{ IX_HAIR_L });
    } else {
        R(3, 2, 6, 1, cap); R(2, 3, 8, 2, cap); R(2, 5, hair == 1 ? 4 : 3, hair == 1 ? 4 : 2, cap); R(3, 2, 3, 1, hair == 2 ? cap : uint8_t{ IX_HAIR_L });
        b.set(8, 6, IX_EYE);
        if (hair == 2) R(9, 4, 2, 1, cap);
    }
    Image8 out = b;
    for (int y = 0; y < kFanH; ++y)
        for (int x = 0; x < kFanW; ++x)
            if (!b.get(x, y) && (b.get(x + 1, y) || b.get(x - 1, y) || b.get(x, y + 1) || b.get(x, y - 1))) out.set(x, y, IX_OUTLINE);
    return out;
}

inline constexpr int kFanPalettes = 64; // 0..23 home colours, 24..39 away colours, 40..63 everyday clothes
inline Palette make_fan_palette(int i, const Kit& home, const Kit& away, const Grade& g) {
    static constexpr uint32_t kPlain[12] = { 0x8F8A86, 0x5C6B7D, 0xA88F6E, 0x6F5D66, 0xB9B0A0, 0x4F5A52, 0x86584C, 0x6B7C86, 0x97806B, 0x57505E, 0xA3A7A0, 0x7A6A54 };
    Rng        r(4000u + static_cast<uint32_t>(i));
    Kit        k;
    const bool h = i < 24, a = !h && i < 40;
    const Kit& club = h ? home : away;
    k.shirt = (h || a) ? ((i % 4 == 3) ? club.trim : club.shirt) : hex(kPlain[i % 12]);
    k.trim  = (h || a) ? ((i % 4 == 3) ? club.shirt : club.trim) : hex(kPlain[(i * 7 + 3) % 12]);
    // Quieter than the men on the pitch: pulled toward the grey of the terraces.
    k.shirt = mix(mul(k.shirt, 0.88f), hex(0x7D7573), 0.36f);
    k.trim  = mix(mul(k.trim, 0.82f), hex(0x7D7573), 0.36f);
    static constexpr uint8_t kSkin[8] = { 0, 1, 1, 2, 2, 3, 4, 6 };
    static constexpr uint8_t kHair[16] = { HC_BROWN, HC_BLACK, HC_LIGHT, HC_DARK, HC_BLACK, HC_BROWN, HC_GREY, HC_BLACK, HC_LIGHT, HC_BROWN, HC_BLOND, HC_BLACK, HC_DARK, HC_LIGHT, HC_BLACK, HC_RED }; // mostly brown and black
    Look l{ kSkin[r.below(8)], kHair[(i * 5 + 3) % 16], HS_SHORT, r.range(-1.0f, 1.0f) };
    Palette p = make_player_palette(k, l, g);
    p[IX_OUTLINE] = rgba8(graded(hex(0x4A424B), g));
    for (int ix : { IX_SKIN_L, IX_SKIN, IX_SKIN_D, IX_HAIR_L, IX_HAIR, IX_HAIR_D })
        p[static_cast<size_t>(ix)] = rgba8(mix(from_rgba8(p[static_cast<size_t>(ix)]), graded(hex(0x7D7573), g), 0.26f));
    return p;
}

// ---- cloth ----------------------------------------------------------------------------
// Flags and scarves have a palette for each club: two colours in three tones and the pole.
enum Cl : uint8_t { CL_NONE, CL_EDGE, CL_A_L, CL_A, CL_A_D, CL_B_L, CL_B, CL_B_D, CL_POLE, CL_POLE_D };
inline Palette make_cloth_palette(const Kit& club, const Grade& g) {
    Palette p{};
    auto put = [&](Cl ix, Rgb c) { p[ix] = rgba8(graded(c, g)); };
    auto quiet = [](Rgb c) { return mix(mul(c, 0.94f), hex(0x7D7573), 0.20f); }; // livelier than the people, quieter than the shirts
    const Ramp a = ramp_of(quiet(club.shirt)), b = ramp_of(quiet(color_distance(club.trim, club.shirt) > 0.25f ? club.trim : hex(0xE9E2D4)));
    put(CL_EDGE, hex(0x4A424B));
    put(CL_A_L, a.light); put(CL_A, a.base); put(CL_A_D, a.shade);
    put(CL_B_L, b.light); put(CL_B, b.base); put(CL_B_D, b.shade);
    put(CL_POLE, hex(0xB9AD9A)); put(CL_POLE_D, hex(0x7F7568));
    return p;
}
inline Palette make_steward_palette(int i, const Grade& g) { // a vest that is seen, but not before the ball
    Kit k;
    k.shirt = mix(hex(0xC7CC52), hex(0x7D7573), 0.16f); k.trim = hex(0x4A4F57);
    static constexpr uint8_t skin[4] = { 1, 4, 2, 0 }, hair[4] = { HC_BLACK, HC_BLACK, HC_BROWN, HC_LIGHT };
    Palette p = make_player_palette(k, { skin[i & 3], hair[i & 3], HS_SHORT, 0.0f }, g);
    p[IX_OUTLINE] = rgba8(graded(hex(0x4A424B), g));
    return p;
}

inline constexpr int kFlagLeans = 5, kFlagWaves = 4, kFlagDesigns = 5; // the pole leans from left to right, the cloth trails to the left
inline constexpr int kFlagW = 48, kFlagH = 42, kFlagFootX = 24;        // the foot of the pole is the bottom middle

inline bool second_colour(int design, float u, float v) { // u along the cloth from the pole, v down it
    switch (design) {
        case 0: return v >= 0.5f;                                          // halves
        case 1: return u > 0.34f && u < 0.67f;                             // three bands
        case 2: return std::fabs(u - 0.45f) < 0.11f || std::fabs(v - 0.5f) < 0.17f; // a cross
        case 3: return v > u;                                              // cut from corner to corner
        default: return (static_cast<int>(v * 5.0f) & 1) != 0;             // stripes
    }
}
// A flag on a pole: `pole` pixels long, the cloth `cw` by `ch`.
inline Image8 make_flag(int w, int h, int pole, int cw, int ch, int design, int lean, int wave) {
    Image8      b(w, h);
    const float a = deg(static_cast<float>(lean - kFlagLeans / 2) * 19.0f), sa = std::sin(a), ca = std::cos(a);
    const float t = static_cast<float>(wave) * kTau / static_cast<float>(kFlagWaves);
    auto on_pole = [&](float s) { return Vec2{ static_cast<float>(w / 2) + s * sa, static_cast<float>(h - 1) - s * ca }; };
    for (float s = 0.0f; s <= static_cast<float>(pole); s += 0.5f) { const Vec2 q = on_pole(s); b.set(iround(q.x), iround(q.y), s < static_cast<float>(pole) * 0.45f ? CL_POLE_D : CL_POLE); }
    for (int i = 1; i <= cw; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(cw), ripple = std::sin(t - u * 5.2f), out = (0.5f + 2.1f * u) * ripple * static_cast<float>(ch) / 14.0f;
        const float slope = std::cos(t - u * 5.2f);
        for (float s = 0.0f; s < static_cast<float>(ch); s += 0.5f) {
            const Vec2 q = on_pole(static_cast<float>(pole) - s);
            const bool second = second_colour(design, u, s / static_cast<float>(ch));
            const int  tone = slope > 0.45f ? 0 : (slope < -0.45f ? 2 : 1);
            b.set(iround(q.x) - i, iround(q.y + out + u * u * 2.5f), static_cast<uint8_t>((second ? CL_B_L : CL_A_L) + tone));
        }
    }
    Image8 o = b;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        if (!b.get(x, y) && (b.get(x + 1, y) || b.get(x - 1, y) || b.get(x, y + 1) || b.get(x, y - 1))) o.set(x, y, CL_EDGE);
    return o;
}
inline constexpr int kScarfFrames = 3;
inline Image8 make_scarf(int frame) { // stretched between two hands, fringes at both ends
    Image8 s(18, 9);
    for (int x = 0; x < 16; ++x) {
        const int bend = frame == 1 ? 0 : (frame == 0 ? (x < 8 ? 1 : -1) : (x < 8 ? -1 : 1)) * (std::abs(x - 8) > 4 ? 1 : 0);
        for (int y = 0; y < 4; ++y) s.set(x + 1, 2 + y + bend, (x == 0 || x == 15) ? (y & 1 ? CL_B : CL_NONE) : static_cast<uint8_t>((((x - 1) / 3) & 1 ? CL_B_L : CL_A_L) + (y == 0 ? 0 : (y == 3 ? 2 : 1))));
    }
    Image8 o = s;
    for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) if (!s.get(x, y) && (s.get(x + 1, y) || s.get(x - 1, y) || s.get(x, y + 1) || s.get(x, y - 1))) o.set(x, y, CL_EDGE);
    return o;
}

struct CrowdBank {
    AtlasRect fan[kFanViews][kFanPoses][kFanHair];
    AtlasRect scarf[kScarfFrames];
    AtlasRect flag[kFlagDesigns][kFlagLeans][kFlagWaves];        // carried by the few, over many heads
    AtlasRect pennant[2][kFlagLeans][kFlagWaves];                // held in one hand
    void build(Atlas& a) {
        for (int v = 0; v < kFanViews; ++v) for (int p = 0; p < kFanPoses; ++p) for (int h = 0; h < kFanHair; ++h) fan[v][p][h] = a.add(make_fan(v, p, h));
        for (int f = 0; f < kScarfFrames; ++f) scarf[f] = a.add(make_scarf(f));
        for (int d = 0; d < kFlagDesigns; ++d) for (int l = 0; l < kFlagLeans; ++l) for (int w = 0; w < kFlagWaves; ++w) flag[d][l][w] = a.add(make_flag(kFlagW, kFlagH, 32, 20, 14, d, l, w));
        for (int d = 0; d < 2; ++d) for (int l = 0; l < kFlagLeans; ++l) for (int w = 0; w < kFlagWaves; ++w) pennant[d][l][w] = a.add(make_flag(26, 20, 14, 10, 7, d ? 4 : 0, l, w));
    }
};

// What somebody has brought along.
enum Carry : uint8_t { CARRY_NONE, CARRY_SCARF, CARRY_PENNANT, CARRY_FLAG };
// block: 0 far, 1 near, 2 left, 3 right. The visitors and the terrace behind the left goal are the loudest.
inline Carry carried(uint32_t id, int block, int row, bool guest) {
    const float r = hash01(id ^ 0xF1A60000u);
    float flag = 0.0f, pennant = 0.0f, scarf = 0.0f;
    if (guest) { flag = 0.065f; pennant = 0.15f; scarf = 0.24f; }
    else if (block == 2) { flag = 0.060f; pennant = 0.10f; scarf = 0.20f; }
    else if (block == 1) { pennant = row > 0 ? 0.035f : 0.0f; scarf = 0.14f; } // nothing may rise in front of the pitch
    else { flag = row > 0 ? 0.030f : 0.0f; pennant = 0.055f; scarf = 0.14f; }
    return r < flag ? CARRY_FLAG : (r < flag + pennant ? CARRY_PENNANT : (r < flag + pennant + scarf ? CARRY_SCARF : CARRY_NONE));
}
// Is it up in the air right now? Quiet minutes see a third of the flags and hardly a scarf, a goal sees them all.
inline bool raised(uint32_t id, Carry c, float t, float mood) {
    const float turn = hash01(id ^ 0x51ED27u) + t * 0.035f, u = turn - std::floor(turn);
    const float share = c == CARRY_FLAG ? 0.46f + 0.75f * mood : (c == CARRY_PENNANT ? 0.28f + 1.05f * mood : 0.05f + 1.25f * mood);
    return u < share;
}

struct FanFrame { int pose = 0, lift = 0; };

// What one spectator does right now. mood 0 calm .. 1 roaring; wave_x is the front of
// the wave that runs round the ground after a goal, far away for those who do not join in.
inline FanFrame fan_frame(uint32_t id, float t, float mood, float x, float wave_x) {
    FanFrame    f;
    const float a = hash01(id), b = hash01(id ^ 0x5bd1e995u);
    const float in_wave = std::fabs(x - wave_x);
    if (in_wave < 34.0f) { f.pose = 2; f.lift = in_wave < 17.0f ? 3 : 1; return f; }
    if (a < mood) { // up on the feet
        const float beat = t * (2.2f + 1.1f * b) + a * 9.0f, s = beat - std::floor(beat);
        f.pose  = s < 0.62f ? 2 : 1;
        f.lift  = s < 0.18f ? 1 : (s < 0.40f ? 3 : (s < 0.55f ? 2 : 0));
        return f;
    }
    const float slow = t * 0.21f + b * 31.0f, s = slow - std::floor(slow); // now and then somebody claps or shifts
    if (s < 0.05f + 0.05f * mood) f.pose = 1;
    else if (s > 0.93f) f.lift = 1;
    return f;
}

} // namespace px
