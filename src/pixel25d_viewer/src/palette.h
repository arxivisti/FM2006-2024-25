// =============================================================================
// palette.h - palette slots and live recolouring.
//
// Sprites never store colours, only slots. Each footballer owns a 256-colour
// palette, and a jersey texel says "tone t, u steps around the body, v steps up
// the chest". Stripes, hoops, halves and sashes are therefore just different
// ways to fill the palette: one set of sprites wears every kit.
// CC0-1.0.
// =============================================================================
#pragma once

#include <array>

#include "common.h"

namespace px {

enum Ix : uint8_t {
    IX_NONE = 0,
    IX_OUTLINE,
    IX_SKIN_L, IX_SKIN, IX_SKIN_D,
    IX_HAIR_L, IX_HAIR, IX_HAIR_D,
    IX_SHORTS_L, IX_SHORTS, IX_SHORTS_D, IX_SHORTS_TRIM,
    IX_SOCK, IX_SOCK_D, IX_SOCK_TRIM,
    IX_BOOT, IX_BOOT_D,
    IX_FOREARM, IX_FOREARM_D, // skin, or the sleeve when it is long
    IX_HAND, IX_HAND_D,       // skin, or a goalkeeper's glove
    IX_EYE,
    IX_COLLAR, IX_COLLAR_D,
    IX_SLEEVE_L, IX_SLEEVE, IX_SLEEVE_D, IX_CUFF,
    IX_BAND,
    IX_NUMBER,
    IX_RSLEEVE_L, IX_RSLEEVE, IX_RSLEEVE_D, IX_RCUFF, // his right arm: halves and single sleeves tell them apart
    IX_FADE_L, IX_FADE,                                 // clipped hair
    IX_JAW, IX_JAW_D, IX_LIP, IX_LIP_D, IX_CHIN, IX_CHIN_D, IX_MOUTH, IX_MOUTH_D, // skin, or whatever grows there; the lip is the upper one
    IX_PLAYER_END,
    IX_JERSEY0 = 64, // 3 tones x 4 heights x 16 steps around the body
};
inline constexpr int kJerseyU = 16, kJerseyV = 4;

constexpr uint8_t jersey_ix(int tone, int u, int v) {
    return static_cast<uint8_t>(IX_JERSEY0 + tone * (kJerseyU * kJerseyV) + v * kJerseyU + u);
}
constexpr bool is_jersey(uint8_t ix) { return ix >= IX_JERSEY0; }

using Palette = std::array<uint32_t, 256>;

// How the light of the day changes a colour.
struct Grade {
    Rgb   gain{ 1.0f, 1.0f, 1.0f };
    Rgb   lift{ 0.0f, 0.0f, 0.0f };
    float saturation = 1.0f;
};
inline Rgb graded(Rgb c, const Grade& g) {
    const float l = luma(c);
    c = mix({ l, l, l }, c, g.saturation);
    return { sat(c.r * g.gain.r + g.lift.r), sat(c.g * g.gain.g + g.lift.g), sat(c.b * g.gain.b + g.lift.b) };
}

// -----------------------------------------------------------------------------
// Kits
// -----------------------------------------------------------------------------
enum class KitPattern : uint8_t { Plain, Stripes, Hoops, Halves, Sash, Count };

struct Kit {
    Rgb        shirt  = hex(0xC8403A);
    Rgb        trim   = hex(0xF0E8DA);
    Rgb        shorts = hex(0xF0E8DA);
    Rgb        socks  = hex(0xC8403A);
    Rgb        number = hex(0xF0E8DA);
    Rgb        boots  = hex(0x2C2830);
    Rgb        gloves = hex(0xEDE6D6);
    KitPattern pattern          = KitPattern::Plain;
    bool       contrast_sleeves = false;
    bool       keeper           = false; // long sleeves and gloves
    int        strip            = -1;    // 0..33: the pattern Football Manager keeps for every shirt, see kStrips
    Rgb        third{};                  // its third colour: collar, cuffs, the second band
    Rgb        boot_trim{};              // sole and stripe of a boot in two colours
    bool       two_tone         = false;
    Rgb        armband{};                // the captain's, on his left arm
    bool       captain          = false;
};

// Yellow if it stands out from the cloth, else the first that does.
inline Rgb armband_on(const Kit& k) {
    static constexpr uint32_t kCloth[4] = { 0xF6D22F, 0xF6F3EA, 0xD8362F, 0x3F93D8 };
    Rgb   best = hex(kCloth[0]);
    float far_ = -1.0f;
    for (uint32_t c : kCloth) {
        const Rgb   q = hex(c);
        const float d = std::min({ color_distance(q, k.shirt), color_distance(q, k.trim) * 1.15f, k.strip >= 0 ? color_distance(q, k.third) * 1.15f : 9.0f });
        if (d > 0.80f) return q;
        if (d > far_) { far_ = d; best = q; }
    }
    return best;
}

// Telemetry sends raw UI colours such as FF0000. Bring them into the warm, muted
// range of the picture and keep room for a highlight above and a shade below.
inline Rgb tame(Rgb c) {
    const float l = luma(c);
    c = mix({ l, l, l }, c, 0.84f);
    c = { 0.135f + c.r * 0.795f, 0.118f + c.g * 0.782f, 0.130f + c.b * 0.750f };
    const float dark = sat(0.36f - luma(c));
    return mix(c, hex(0xB9B4C4), dark * 0.42f);
}

struct Ramp { Rgb light, base, shade; };
inline Ramp ramp_of(Rgb c) {
    return { mix(c, hex(0xFFF4DC), 0.24f), c, mix(mul(c, 0.70f), hex(0x33264A), 0.14f) };
}

inline bool pattern_uses_trim(KitPattern p, int u, int v) {
    switch (p) {
        case KitPattern::Stripes: return ((u >> 1) & 1) != 0; // edges fall on whole pixels in front and side views
        case KitPattern::Hoops:   return (v & 1) != 0;
        case KitPattern::Halves:  return u < 8;
        case KitPattern::Sash: {
            const bool  front  = u >= 4 && u < 12;
            const float a      = front ? static_cast<float>(u) + 0.5f : static_cast<float>((u + 8) % 16) + 0.5f;
            const float slope  = (static_cast<float>(v) - 1.5f) * 1.9f;
            return std::fabs(a - (8.0f + (front ? slope : -slope))) < 1.45f;
        }
        default: return false;
    }
}

// The 33 shirts Football Manager knows, by its own numbers, drawn anew for a chest of
// eight by four pixels as one sees it from the front, the player's right arm at the
// left. '.' first colour, '#' second, 'o' third, '+' a line thinner than a pixel.
struct Strip {
    const char* chest;  // four rows, from the shoulders down
    const char* arms;   // his right sleeve and cuff, his left sleeve and cuff
    char        back;   // 'a' as in front, 'p' as in front but for a plain panel under the number, '-' plain
};
inline constexpr Strip kStrips[34] = {
    { "................................", ".o.o", '-' }, //  0 not known
    { "................................", ".o.o", '-' }, //  1 plain
    { "#......#........................", "#o#o", 'a' }, //  2 sleeves
    { ".#.##.#..#.##.#..#.##.#..#.##.#.", ".o.o", 'p' }, //  3 stripes
    { "........########........########", ".#.#", 'p' }, //  4 hoops
    { "....####....####....####....####", "#o.o", 'a' }, //  5 halves
    { "....####....########....####....", "#o.o", 'a' }, //  6 quarters
    { "##..##....##..####..##....##..##", ".o.o", 'p' }, //  7 checks
    { "....###....###....###....###....", ".o.o", 'a' }, //  8 sash from his left shoulder
    { "..####....####....####....####..", ".o.o", 'a' }, //  9 broad middle, on the back as well
    { "#......##......##......##......#", ".o.o", 'a' }, // 10 side panels
    { ".##..##..##..##..##..##..##..##.", ".o.o", 'p' }, // 11 broad stripes
    { "+.+.+.+.+.+.+.+.+.+.+.+.+.+.+.+.", ".o.o", 'p' }, // 12 pinstripes
    { "########........########........", ".#.#", 'p' }, // 13 broad hoops
    { "........++++++++........++++++++", ".o.o", 'p' }, // 14 thin hoops
    { "........########................", ".o.o", 'a' }, // 15 a band across the chest
    { "..####....####....####....####..", ".o.o", '-' }, // 16 a band down the middle
    { "......#.......#.......#.......#.", ".o.o", '-' }, // 17 a line down his left side
    { ".#.......#.......#.......#......", ".o.o", '-' }, // 18 a line down his right side
    { "................################", ".o.o", 'a' }, // 19 lower half
    { ".###......###......###......###.", ".o.o", 'a' }, // 20 sash from his right shoulder
    { "........########oooooooo........", ".o.o", 'a' }, // 21 two bands, touching
    { ".....#o......#o......#o......#o.", ".o.o", '-' }, // 22 two lines down his left side
    { ".#o......#o......#o......#o.....", ".o.o", '-' }, // 23 two lines down his right side
    { "..##oo....##oo....##oo....##oo..", ".o.o", '-' }, // 24 two bands down the middle
    { "########........................", "#o#o", 'a' }, // 25 shoulders
    { ".......#........................", ".o#o", 'a' }, // 26 left sleeve
    { "#...............................", "#o.o", 'a' }, // 27 right sleeve
    { "...#####....####.....###.......#", ".o#o", 'a' }, // 28 cut from shoulder to hip
    { "##....##..####..................", ".o.o", '-' }, // 29 chevron
    { "........########oooooooo........", ".o.o", 'a' }, // 30 two bands, a hair apart
    { ".....#o......#o......#o......#o.", ".o.o", '-' }, // 31 as 22, a hair apart
    { ".#o......#o......#o......#o.....", ".o.o", '-' }, // 32 as 23, a hair apart
    { "..##oo....##oo....##oo....##oo..", ".o.o", '-' }, // 33 as 24, a hair apart
};
// The cell u steps around the body and v steps up it, as in jersey_ix.
inline char strip_cell(int strip, int u, int v) {
    const Strip& s = kStrips[strip];
    const bool front = u >= 4 && u < 12;
    if (!front && s.back == '-') return '.';
    if (!front && s.back == 'p' && (u < 2 || u >= 14) && (v == 1 || v == 2)) return '.';
    const int  facing = front ? u : (u < 4 ? 7 - u : 23 - u); // the back continues the side it touches
    return s.chest[(kJerseyV - 1 - v) * 8 + (11 - facing)];
}

// The number: in the game's colour if that stands out from the cloth behind it.
inline Rgb number_on(const Kit& k) {
    bool behind[3] = {};
    for (int v = 1; v <= 2; ++v)
        for (int u : { 14, 15, 0, 1 }) { const char c = strip_cell(k.strip, u, v); behind[c == '.' ? 0 : (c == 'o' ? 2 : 1)] = true; }
    const Rgb cloth[3] = { k.shirt, k.trim, k.third };
    auto apart = [&](Rgb c) { float d = 9.0f; for (int i = 0; i < 3; ++i) if (behind[i]) d = std::min(d, color_distance(c, cloth[i])); return d; };
    Rgb   best = k.number;
    float far_ = apart(best);
    if (far_ < 0.34f)
        for (Rgb c : { k.third, k.trim, k.shirt, tame(hex(0xFFFFFF)), tame(hex(0x101010)) }) if (apart(c) > far_ + 0.02f) { best = c; far_ = apart(c); }
    return best;
}

// -----------------------------------------------------------------------------
// People
// -----------------------------------------------------------------------------
enum HairStyleId : uint8_t { HS_BALD, HS_SHORT, HS_MEDIUM, HS_LONG, HS_AFRO, HS_BAND, HS_BUZZ, HS_RECEDING, HS_QUIFF, HS_CURLY, HS_BUN, HS_DREADS, HS_MOHAWK, HS_SPIKY, HS_LONGCURL, HS_CURTAIN, HS_COUNT };
enum HairColorId : uint8_t { HC_BLOND, HC_LIGHT, HC_BROWN, HC_BLACK, HC_RED, HC_GREY, HC_DARK, HC_PLATINUM, HC_WHITE, HC_COUNT };
enum BeardId : uint8_t { BD_NONE, BD_STUBBLE, BD_MOUSTACHE, BD_GOATEE, BD_FULL, BD_LONG, BD_COUNT };
inline constexpr int kSkinTones = 8;

// Height and weight as the sprites know them: six heights, a pixel apart, and three widths.
inline constexpr int kBuilds = 16, kNormalBuild = 7;
constexpr int build_index(int tall, int wide) { return tall >= 3 ? 15 : (tall + 2) * 3 + wide; } // tall -2..3, wide 0 slim, 1, 2 broad
constexpr int build_tall(int b) { return b == 15 ? 3 : b / 3 - 2; }
constexpr int build_wide(int b) { return b == 15 ? 1 : b % 3; }

struct Look {
    uint8_t skin       = 1;        // 0 very fair .. 7 deep dark
    uint8_t hair_color = HC_BROWN; // HairColorId
    uint8_t hair_style = HS_SHORT; // HairStyleId
    float   nudge      = 0.0f;     // -1..1, keeps two men with the same tones from being twins
    uint8_t beard      = BD_NONE;  // BeardId
    uint8_t beard_color = HC_BROWN;
    uint8_t build      = kNormalBuild;
    bool    band       = false;    // a headband over whatever hair he has
};

inline Ramp skin_ramp(int tone) {
    static const Ramp k[kSkinTones] = {
        { hex(0xFAE3CF), hex(0xF1CCAF), hex(0xCE9D80) },
        { hex(0xF4D4B5), hex(0xE7B892), hex(0xBE8A6A) },
        { hex(0xE9C197), hex(0xD6A377), hex(0xA97751) },
        { hex(0xDAAA7B), hex(0xC28C5C), hex(0x956441) },
        { hex(0xC49263), hex(0xAA774A), hex(0x7D5235) },
        { hex(0xA97650), hex(0x8B5C3E), hex(0x63402C) },
        { hex(0x875D44), hex(0x6C4833), hex(0x4A3225) },
        { hex(0x6A4A3B), hex(0x52382A), hex(0x382620) },
    };
    return k[clampv(tone, 0, kSkinTones - 1)];
}
inline Ramp hair_ramp(int color) {
    static const Ramp k[HC_COUNT] = {
        { hex(0xF2D788), hex(0xDBB65B), hex(0xAA823E) }, // blond
        { hex(0xC4985F), hex(0xA17747), hex(0x755433) }, // light brown
        { hex(0x87603F), hex(0x66452E), hex(0x472F22) }, // brown
        { hex(0x4D4454), hex(0x312A37), hex(0x201B26) }, // black
        { hex(0xDB8045), hex(0xB85A30), hex(0x873D24) }, // red
        { hex(0xC8C5C1), hex(0x9E9B99), hex(0x73706F) }, // grey
        { hex(0x654F43), hex(0x46352D), hex(0x2F241F) }, // dark brown
        { hex(0xFBF2D2), hex(0xE9DBAB), hex(0xBBA678) }, // bleached
        { hex(0xF4F3F0), hex(0xD9D7D4), hex(0xA8A6A4) }, // white
    };
    return k[clampv(color, 0, HC_COUNT - 1)];
}

inline constexpr uint32_t kOutlineHex = 0x211A26;

inline Palette make_player_palette(const Kit& kit, const Look& look, const Grade& grade) {
    Palette p{};
    auto put = [&](int ix, Rgb c) { p[static_cast<size_t>(ix)] = rgba8(graded(c, grade)); };

    const float n    = look.nudge * 0.022f;
    const Rgb   warm = { n, n * 0.85f, n * 0.7f };
    auto        nud  = [&](Rgb c) { return Rgb{ c.r + warm.r, c.g + warm.g, c.b + warm.b }; };

    const Ramp skin = skin_ramp(look.skin);
    put(IX_OUTLINE, hex(kOutlineHex));
    put(IX_SKIN_L, nud(skin.light));
    put(IX_SKIN, nud(skin.base));
    put(IX_SKIN_D, nud(skin.shade));
    const Ramp hair = hair_ramp(look.hair_color);
    put(IX_HAIR_L, nud(hair.light));
    put(IX_HAIR, nud(hair.base));
    put(IX_HAIR_D, nud(hair.shade));
    put(IX_FADE_L, nud(mix(skin.light, hair.light, 0.46f)));
    put(IX_FADE, nud(mix(skin.base, hair.base, 0.52f)));
    put(IX_EYE, look.skin >= 6 ? hex(0x140D0D) : hex(0x2B2028));
    // The beard: how much of its colour covers jaw, upper lip and chin.
    static constexpr float kCover[BD_COUNT][3] = { { 0.0f, 0.0f, 0.0f }, { 0.32f, 0.34f, 0.38f }, { 0.0f, 0.92f, 0.0f }, { 0.10f, 0.90f, 0.95f }, { 0.94f, 0.92f, 0.96f }, { 1.0f, 0.95f, 1.0f } };
    const float* cover = kCover[clampv<int>(look.beard, 0, BD_COUNT - 1)];
    const Ramp   whisk = hair_ramp(look.beard_color);
    const Rgb    fuzz = mix(whisk.base, whisk.shade, 0.32f), fuzz_d = whisk.shade, lips = look.beard >= BD_GOATEE ? mix(skin.shade, hex(0x9A4A42), 0.38f) : skin.base;
    static constexpr Ix kZone[3][2] = { { IX_JAW, IX_JAW_D }, { IX_LIP, IX_LIP_D }, { IX_CHIN, IX_CHIN_D } };
    for (int z = 0; z < 3; ++z) { put(kZone[z][0], nud(mix(skin.base, fuzz, cover[z]))); put(kZone[z][1], nud(mix(skin.shade, fuzz_d, cover[z]))); }
    put(IX_MOUTH, nud(lips));
    put(IX_MOUTH_D, look.beard >= BD_GOATEE ? nud(lips) : nud(skin.shade));

    const Ramp shirt = ramp_of(kit.shirt), trim = ramp_of(kit.trim);
    const Ramp shorts = ramp_of(kit.shorts), socks = ramp_of(kit.socks);
    const Ramp boots = ramp_of(kit.boots), gloves = ramp_of(kit.gloves);
    put(IX_SHORTS_L, shorts.light);
    put(IX_SHORTS, shorts.base);
    put(IX_SHORTS_D, shorts.shade);
    put(IX_SHORTS_TRIM, trim.base);
    put(IX_SOCK, socks.base);
    put(IX_SOCK_D, socks.shade);
    put(IX_SOCK_TRIM, trim.base);
    put(IX_BOOT, boots.base);
    put(IX_BOOT_D, kit.two_tone ? kit.boot_trim : boots.shade);
    put(IX_COLLAR, trim.base);
    put(IX_COLLAR_D, trim.shade);
    const bool  odd_sleeve = kit.contrast_sleeves;
    const Ramp& sleeve     = odd_sleeve ? trim : shirt;
    const bool  striped    = kit.strip >= 0 && kit.strip < 34;
    const Ramp  third = ramp_of(kit.third), thin = ramp_of(mix(kit.shirt, kit.trim, 0.46f));
    auto        cloth = [&](char c) -> const Ramp& { return c == '#' ? trim : (c == 'o' ? third : (c == '+' ? thin : shirt)); };
    for (int arm = 0; arm < 2; ++arm) { // 0 his right one
        const char* a    = striped ? kStrips[kit.strip].arms + arm * 2 : nullptr;
        const Ramp& r    = a ? cloth(a[0]) : sleeve;
        const Rgb   cuff = a ? cloth(a[1]).base : (odd_sleeve ? shirt.base : trim.base);
        put(arm ? IX_SLEEVE_L : IX_RSLEEVE_L, r.light);
        put(arm ? IX_SLEEVE : IX_RSLEEVE, r.base);
        put(arm ? IX_SLEEVE_D : IX_RSLEEVE_D, r.shade);
        put(arm ? IX_CUFF : IX_RCUFF, cuff);
    }
    if (striped) { put(IX_COLLAR, third.base); put(IX_COLLAR_D, third.shade); }
    if (kit.captain) put(IX_CUFF, kit.armband);
    put(IX_FOREARM, kit.keeper ? sleeve.base : nud(skin.base));
    put(IX_FOREARM_D, kit.keeper ? sleeve.shade : nud(skin.shade));
    put(IX_HAND, kit.keeper ? gloves.light : nud(skin.base));
    put(IX_HAND_D, kit.keeper ? gloves.shade : nud(skin.shade));
    const bool fair = look.hair_color == HC_BLOND || look.hair_color == HC_PLATINUM || look.hair_color == HC_WHITE || look.hair_color == HC_LIGHT || look.hair_color == HC_GREY;
    put(IX_BAND, look.band && look.hair_style != HS_BAND ? hex(fair ? 0x2A2630 : 0xEFEBE1) : trim.base); // one that can be seen on his hair
    put(IX_NUMBER, kit.number);

    for (int v = 0; v < kJerseyV; ++v)
        for (int u = 0; u < kJerseyU; ++u) {
            const Ramp& r = striped ? cloth(strip_cell(kit.strip, u, v)) : (pattern_uses_trim(kit.pattern, u, v) ? trim : shirt);
            put(jersey_ix(0, u, v), r.light);
            put(jersey_ix(1, u, v), r.base);
            put(jersey_ix(2, u, v), r.shade);
        }
    return p; // slot 0 stays 0: transparent
}

} // namespace px
