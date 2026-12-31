// =============================================================================
// stadium.h - the ground: projection, turf, markings, dugouts, light.
//
// The whole stadium is one indexed picture painted once per ground. Light,
// weather, wear, mud, frost, snow and the colour of the seats live only in its
// palette, so a flickering telemetry field can never force a repaint.
//
// What stands round the pitch is built by grounds.h after a GroundPlan: in the game
// HD 2D++ says what the stadium is like, elsewhere the capacity decides.
// CC0-1.0.
// =============================================================================
#pragma once

#include <array>
#include <cstdio>

#include "font.h"
#include "palette.h"

namespace px {

// Clean 3/4 view: the grass lies flat, height goes straight up the screen.
inline constexpr float kPxX = 8.0f, kPxY = 5.5f, kPxZ = 14.0f; // art pixels per metre
inline Vec2 to_art(float x, float y, float z = 0.0f) { return { x * kPxX, y * kPxY - z * kPxZ }; }

enum Bg : uint8_t {
    BG_VOID,
    BG_GRASS_A, BG_GRASS_A_L, BG_GRASS_A_D, BG_GRASS_B, BG_GRASS_B_L, BG_GRASS_B_D,
    BG_ROUGH, BG_ROUGH_L, BG_ROUGH_D,
    BG_WEAR1_A, BG_WEAR1_B, BG_WEAR2_A, BG_WEAR2_B, BG_PUDDLE_A, BG_PUDDLE_B, BG_PUDDLE_RIM_A, BG_PUDDLE_RIM_B,
    BG_LINE,
    BG_KERB_L, BG_KERB, BG_KERB_D,
    BG_PAVE, BG_PAVE_L, BG_PAVE_D,
    BG_STEP_L, BG_STEP, BG_STEP_D, BG_GAP,
    BG_SEAT_L, BG_SEAT, BG_SEAT_D,
    BG_STAIR_L, BG_STAIR, BG_STAIR_D,
    BG_WALL_L, BG_WALL, BG_WALL_D,
    BG_ROOF_L, BG_ROOF, BG_ROOF_D,
    BG_STEEL_L, BG_STEEL, BG_STEEL_D, BG_GLASS_L, BG_GLASS, BG_SHELTER,
    BG_AD0, BG_AD_LAST = BG_AD0 + 15, // eight boards: face, lettering
    BG_OUT, BG_OUT_L, BG_OUT_D, BG_ROAD, BG_ROAD_L, BG_ROAD_D,
    BG_TREE_L, BG_TREE, BG_TREE_D, BG_TRUNK, BG_PINE_L, BG_PINE, BG_PINE_D,
    BG_TRACK, BG_TRACK_D, BG_LANE, BG_RAIL, BG_RAIL_D,
    BG_CLOTH0, BG_CLOTH_LAST = BG_CLOTH0 + 3,  // banners: home colours, away colours
    BG_FOLD0, BG_FOLD_LAST = BG_FOLD0 + 3,     // the same cloth in a fold
    BG_SEAT2_L, BG_SEAT2, BG_SEAT2_D,          // the other colour of the seats
    BG_SEAT3_L, BG_SEAT3, BG_SEAT3_D,          // plain seats: the visitors' sector
    BG_PAR_L, BG_PAR, BG_PAR_D,                // parapets and the frames of the entrances
    BG_TUNNEL, BG_TUNNEL_D, BG_EXIT, BG_TECH,  // entrances, their green lamp, the dashes round the dugouts
    BG_LAMP, BG_LAMP_D,                        // rows of lamps under the edge of the roof
    BG_ACC_L, BG_ACC, BG_ACC_D,                // arches, towers, trusses
    BG_CAR0, BG_CAR_LAST = BG_CAR0 + 3, BG_WINDOW, BG_LIT,
    BG_COUNT
};

struct Seat {
    int16_t x, y;  // art pixels from the centre spot, bottom middle of the person
    uint8_t view;  // 2 facing down (far stand), 6 facing up (near stand), 0 right, 4 left
    uint8_t row;
    uint8_t block; // which side of the ground: 0 far, 1 near, 2 left, 3 right
};

struct ClubCloth { // what a club's people write on their banners, in the letters of cloth.h
    std::array<char, 48> name{}, nick{};
    uint16_t             year = 0;          // of its foundation, 0 if nobody knows
    bool                 operator==(const ClubCloth&) const = default;
};

struct GroundPlan { // the words of HD 2D++, see game_mode/pixel25d_extra.h
    uint8_t  rows = 6;                    // of the far and the side stands
    uint8_t  stands = 0x0F;               // bit 0 far, 1 near, 2 left, 3 right
    uint8_t  shape = 6, apron = 2, barrier = 3, roof = 2, banners = 0, details = 0, mow = 1, pylons = 0, iconic = 0, tier = 2;
    uint8_t  wood = 0;                    // the boards are those of the years up to 2004: planks on legs
    uint32_t seed = 0;
    int      reach_w = 0, reach_h = 0;    // paint at least this much of the neighbourhood
    ClubCloth home, away;                 // what stands on the banners
    bool     operator==(const GroundPlan&) const = default;
};

struct Stadium {
    static constexpr int kNowhere = 1 << 20;
    float  length = 105.0f, width = 68.0f;
    int    rows = 6;
    GroundPlan plan;
    int    margin_far = 16, margin_near = 14, margin_side = 34; // grass, and the running track where there is one
    int    far_l = 0, far_r = 0, near_l = 0, near_r = 0, side_t = 0, side_b = 0; // how far the stands reach
    int    masts = 0;              // floodlights: on tall masts in the corners
    float  mast_x[4] = {}, mast_y[4] = {}; // the foot of each
    int    roof_y = -kNowhere, shade_y = -kNowhere; // front edge of the far roof; how far down the terrace its shadow reaches
    // The visitors' sector: on the far stand from this x on, on the right stand above this y; below that an empty strip.
    int    guest_x = kNowhere, guest_y = -kNowhere, guest_gap = -kNowhere;
    int    hl = 420, hw = 187;     // half of the pitch in art pixels
    int    x0 = 0, y0 = 0;         // art position of the map's top-left texel
    int    boards_y = 0;           // foot of the far advertising boards
    int    view_top = 0, view_bottom = 0; // what a camera close to play should show at most: the stands, not the streets behind
    Image8 map;
    std::vector<Seat> seats;       // spectators, far to near within each block
    std::vector<Seat> stewards;    // between the visitors and everybody else
    struct Banner { int x, y, w, h; bool away; std::array<char, 48> words; }; // those with something written on them
    std::vector<Banner> banners;
    float  medic_station[2][2] = {}; // metres: where the medics wait, beside either dugout

    int right() const { return x0 + map.w; }
    int bottom() const { return y0 + map.h; }

    static constexpr int kMarginFar = 16, kPaveFar = 16, kBoardH = 11, kRowH = 11, kSeatW = 10;
    static constexpr int kMarginNear = 14, kPaveNear = 6, kNearBoardH = 9;
    static constexpr int kMarginSide = 34;
    static constexpr int kShelterIn = 58, kShelterW = 122; // the benches start this far from halfway and have room for nine substitutes

    void build(float length_m, float width_m, const GroundPlan& p); // grounds.h

private:
    friend struct GroundPainter;
    void put(int x, int y, uint8_t v) { map.set(x - x0, y - y0, v); }
    uint8_t at(int x, int y) const { return map.get(x - x0, y - y0); }
    void rect(int x, int y, int w, int h, uint8_t v) { map.fill_rect(x - x0, y - y0, w, h, v); }

    void place_medics() { // beside either dugout
        for (int s : { 0, 1 }) {
            medic_station[s][0] = static_cast<float>(s ? 1 : -1) * static_cast<float>(kShelterIn + kShelterW + 13) / kPxX;
            medic_station[s][1] = static_cast<float>(-hw - margin_far - 5) / kPxY;
        }
    }

    bool stripe_a(int x) const { // twenty mown bands across the pitch
        return (ifloor((static_cast<float>(x) + 0.5f + static_cast<float>(hl)) * 20.0f / static_cast<float>(2 * hl)) & 1) == 0;
    }
    bool mown_a(int x, int y) const { // the six ways a groundsman cuts his grass
        if (plan.mow == 1) return stripe_a(x);
        if (plan.mow == 0) return true;
        if (plan.mow == 5) return (ifloor(std::hypot((static_cast<float>(x) + 0.5f) / kPxX, (static_cast<float>(y) + 0.5f) / kPxY) / 4.575f) & 1) == 0; // rings round the centre spot: the second one is the centre circle
        const bool band = (ifloor((static_cast<float>(y) + 0.5f + static_cast<float>(hw)) * 10.0f / static_cast<float>(2 * hw)) & 1) == 0;
        if (plan.mow == 2) return stripe_a(x) == band;
        if (plan.mow == 3) return band;
        return ((ifloor((static_cast<float>(x) * 0.6875f + static_cast<float>(y)) / 29.0f)) & 1) == 0; // 45 degrees on the ground
    }

    void grass() {
        const int gx = hl + kMarginSide, gt = -hw - kMarginFar, gb = hw + kMarginNear;
        rect(-gx, gt, 2 * gx, gb - gt, BG_ROUGH);
        if (plan.mow == 1) for (int x = -hl; x < hl; ++x) rect(x, -hw, 1, 2 * hw, stripe_a(x) ? BG_GRASS_A : BG_GRASS_B);
        else for (int y = -hw; y < hw; ++y) for (int x = -hl; x < hl; ++x) put(x, y, mown_a(x, y) ? BG_GRASS_A : BG_GRASS_B);
        // Sparse tufts, two or three pixels each: enough to see the ground move.
        for (int cy = gt / 12 - 1; cy <= gb / 12; ++cy)
            for (int cx = -gx / 14 - 1; cx <= gx / 14; ++cx) {
                const uint32_t h = hash2(cx, cy, 11u);
                if ((h & 7u) > 2u) continue;
                const int x = cx * 14 + static_cast<int>((h >> 4) % 12u), y = cy * 12 + static_cast<int>((h >> 9) % 10u);
                static constexpr int8_t kTuft[3][3][3] = { { { 0, 0, 1 }, { 1, -1, 2 }, { 2, 0, 1 } }, { { 0, 0, 2 }, { 1, 0, 1 }, { 1, 1, 2 } }, { { 0, 0, 1 }, { 1, 1, 2 }, { 0, 0, 0 } } };
                for (const auto& d : kTuft[(h >> 14) % 3u]) {
                    const uint8_t g = at(x + d[0], y + d[1]);
                    if (!d[2] || (g != BG_GRASS_A && g != BG_GRASS_B && g != BG_ROUGH)) continue;
                    put(x + d[0], y + d[1], static_cast<uint8_t>(g + (d[2] == 1 ? 1 : 2)));
                }
            }
        // Where the turf suffers: goalmouths, penalty spots, the centre, the linesman's run.
        auto wear = [&](float cx, float cy, float rx, float ry, float strength) {
            for (int y = iround(cy - ry * 1.6f); y <= iround(cy + ry * 1.6f); ++y)
                for (int x = iround(cx - rx * 1.6f); x <= iround(cx + rx * 1.6f); ++x) {
                    const float dx = (static_cast<float>(x) - cx) / rx, dy = (static_cast<float>(y) - cy) / ry;
                    const float v = strength * (1.0f - (dx * dx + dy * dy) * 0.55f) - hash01(hash2(x >> 1, y, 3u)) * 0.55f;
                    if (v <= 0.10f || x < -hl || x >= hl || y < -hw || y >= hw) continue;
                    const bool a = mown_a(x, y);
                    put(x, y, v > 0.46f ? (a ? BG_WEAR2_A : BG_WEAR2_B) : (a ? BG_WEAR1_A : BG_WEAR1_B));
                }
        };
        const float l = static_cast<float>(hl);
        for (float s : { -1.0f, 1.0f }) {
            wear(s * (l - 20.0f), 0.0f, 26.0f, 21.0f, 1.0f);
            wear(s * (l - 88.0f), 0.0f, 11.0f, 7.0f, 0.75f);
        }
        wear(0.0f, 0.0f, 20.0f, 12.0f, 0.72f);
        // Hollows that hold water after heavy rain; dry weather paints them as plain grass.
        for (int i = 0; i < 16; ++i) {
            Rng       r(900u + static_cast<uint32_t>(i));
            const float cx = r.range(-l * 0.92f, l * 0.92f), cy = r.range(-0.85f, 0.85f) * static_cast<float>(hw);
            const float rx = r.range(9.0f, 22.0f), ry = rx * r.range(0.30f, 0.42f);
            for (int y = iround(cy - ry) - 2; y <= iround(cy + ry) + 2; ++y)
                for (int x = iround(cx - rx) - 2; x <= iround(cx + rx) + 2; ++x) {
                    const float dx = (static_cast<float>(x) - cx) / rx, dy = (static_cast<float>(y) - cy) / ry;
                    const float d = dx * dx + dy * dy + 0.22f * std::sin(dx * 5.0f + static_cast<float>(i)) * std::cos(dy * 3.0f);
                    if (d > 1.0f || x < -hl || x >= hl || y < -hw || y >= hw) continue;
                    const bool a = mown_a(x, y);
                    put(x, y, d > 0.74f ? (a ? BG_PUDDLE_RIM_A : BG_PUDDLE_RIM_B) : (a ? BG_PUDDLE_A : BG_PUDDLE_B));
                }
        }
    }

    void markings() {
        auto hline = [&](int xa, int xb, int y) { rect(std::min(xa, xb), y - 1, std::abs(xb - xa), 2, BG_LINE); };
        auto vline = [&](int x, int ya, int yb) { rect(x - 1, std::min(ya, yb), 2, std::abs(yb - ya), BG_LINE); };
        rect(-hl - 1, -hw - 1, 2 * hl + 2, 2, BG_LINE);
        rect(-hl - 1, hw - 1, 2 * hl + 2, 2, BG_LINE);
        rect(-hl - 1, -hw, 2, 2 * hw, BG_LINE);
        rect(hl - 1, -hw, 2, 2 * hw, BG_LINE);
        vline(0, -hw, hw);
        // An ellipse with an even two-pixel stroke, limited by a predicate.
        auto ring = [&](float cx, float cy, float r, auto keep) {
            const float rx = r * kPxX, ry = r * kPxY;
            for (int y = ifloor(cy - ry) - 2; y <= ifloor(cy + ry) + 2; ++y)
                for (int x = ifloor(cx - rx) - 2; x <= ifloor(cx + rx) + 2; ++x) {
                    const float dx = static_cast<float>(x) + 0.5f - cx, dy = static_cast<float>(y) + 0.5f - cy;
                    const float f  = dx * dx / (rx * rx) + dy * dy / (ry * ry) - 1.0f;
                    const float g  = 2.0f * std::sqrt(dx * dx / (rx * rx * rx * rx) + dy * dy / (ry * ry * ry * ry));
                    if (g > 1.0e-6f && std::fabs(f) / g < 0.98f && keep(x, y)) put(x, y, BG_LINE);
                }
        };
        ring(0.0f, 0.0f, 9.15f, [](int, int) { return true; });
        rect(-2, -2, 4, 3, BG_LINE);
        for (int s : { -1, 1 }) {
            const int  gl = s * hl;
            const int  px16 = gl - s * iround(16.5f * kPxX), px5 = gl - s * iround(5.5f * kPxX);
            const int  y20 = iround(20.16f * kPxY), y9 = iround(9.16f * kPxY);
            hline(gl, px16 - (s < 0 ? -1 : 1), -y20);
            hline(gl, px16 - (s < 0 ? -1 : 1), y20);
            vline(px16, -y20 - 1, y20 + 1);
            hline(gl, px5 - (s < 0 ? -1 : 1), -y9);
            hline(gl, px5 - (s < 0 ? -1 : 1), y9);
            vline(px5, -y9 - 1, y9 + 1);
            const int spot = gl - s * iround(11.0f * kPxX);
            rect(spot - 1, -1, 3, 2, BG_LINE);
            ring(static_cast<float>(spot), 0.0f, 9.15f, [&](int x, int) { return s > 0 ? x < px16 - 1 : x > px16; });
            for (int t : { -1, 1 })
                ring(static_cast<float>(gl), static_cast<float>(t * hw), 1.15f, [&](int x, int y) {
                    return (s > 0 ? x < gl : x >= gl) && (t > 0 ? y < hw : y >= -hw);
                });
        }
    }

    void stamp_text_at(const char* s, int x, int y, uint8_t ix) { stamp_text(map, s, x - x0, y - y0, ix); }

    void dugouts() { // two glass shelters on the paving, either side of halfway, and the managers' ground before them
        const int foot = -hw - margin_far - 2, w = kShelterW;
        for (int s : { -1, 1 }) {
            constexpr int h = 27;
            const int     x = s < 0 ? -kShelterIn - w : kShelterIn, y = foot - h + 3;
            // The technical area: dashes from the shelter to a metre from the touchline.
            const int l = x - 7, r = x + w + 6, b = -hw - 6;
            for (int i = l; i < r; ++i) if ((i - l) % 7 < 4) put(i, b, BG_TECH);
            for (int j = foot + 3; j < b; ++j) if ((b - j) % 6 < 4) { put(l, j, BG_TECH); put(r, j, BG_TECH); }
            rect(x, y, w, h, BG_SHELTER);
            rect(x, y, w, 7, BG_GLASS);                       // roof
            rect(x, y, w, 1, BG_GLASS_L);
            for (int i = 0; i <= 6; ++i) rect(x + i * (w - 2) / 6, y, 2, 7, BG_STEEL);
            for (int i = 0; i < w / 14 - 1; ++i) for (int k = 0; k < 3; ++k) put(x + 6 + i * 14 + k, y + 5 - k, BG_GLASS_L);
            rect(x, y + 7, w, 2, BG_STEEL_L);
            rect(x, y + 9, w, 1, BG_STEEL_D);
            rect(x, y + 7, 3, h - 7, BG_STEEL);
            rect(x + w - 3, y + 7, 3, h - 7, BG_STEEL);
            rect(x + 3, y + h - 6, w - 6, 3, BG_SEAT);        // the bench
            rect(x + 3, y + h - 6, w - 6, 1, BG_SEAT_L);
            rect(x + 3, y + h - 3, w - 6, 3, BG_SEAT_D);
        }
    }
};

// -----------------------------------------------------------------------------
// Light, weather and turf: everything that only changes colours.
// -----------------------------------------------------------------------------
enum class Daytime : uint8_t { Day, Dusk, Night };

struct Ambience {
    Daytime time = Daytime::Day;
    Grade   grade;                          // colour of the light itself
    Rgb     shade{ 0.50f, 0.52f, 0.66f };   // what is left where no light falls
    bool    night = false, wet = false, snow = false, fog = false;
    bool    overcast = false, haze = false; // a grey winter sky; a thin veil on an autumn morning or evening
    bool    cold = false;                   // green grass, but the months of the yellow ball
    int     rain = 0, flakes = 0, hail = 0; // 0..3
    float   shadow = 0.34f;                 // strength of contact shadows
    float   sun = 0.0f;                     // and of those the sun throws: 0 when it does not shine
    char    name[24] = "DAY";
};

// What else the sky depends on: the time of the year and how cold it is.
struct Air { int month = 9, temp = 15, hour = 15; };

// Any time of day goes with any weather of the telemetry contract.
inline Ambience make_ambience(Daytime time, uint8_t weather, const Air& air = {}) {
    Ambience    a;
    const char* sky = "";
    a.time  = time;
    a.night = time == Daytime::Night;
    a.grade = { { 1.03f, 1.00f, 0.95f }, {}, 1.0f };
    if (time == Daytime::Dusk) { a.grade = { { 1.02f, 0.90f, 0.82f }, { 0.010f, 0.0f, 0.020f }, 0.95f }; a.shade = { 0.42f, 0.38f, 0.60f }; a.shadow = 0.30f; }
    if (a.night)               { a.grade = { { 0.95f, 0.97f, 1.00f }, {}, 0.94f }; a.shade = { 0.24f, 0.28f, 0.46f }; a.shadow = 0.30f; }
    auto dim = [&](Rgb k, float saturation, float shadow) {
        if (a.night) k = mix(k, { 1.0f, 1.0f, 1.0f }, 0.55f); // floodlights do not care about clouds
        a.grade.gain = mul(a.grade.gain, k);
        a.grade.saturation *= saturation;
        a.shadow *= a.night ? 1.0f : shadow;
    };
    switch (weather) {
        case 1: case 2: case 3: // drizzle, rain, heavy rain
            a.rain = weather; a.wet = true; sky = weather == 1 ? "DRIZZLE" : "RAIN";
            dim({ 0.86f, 0.90f, 0.96f }, 0.88f, 0.66f);
            break;
        case 4: a.hail = 2; sky = "HAIL"; dim({ 0.88f, 0.91f, 0.96f }, 0.86f, 0.66f); break;
        case 5: a.rain = 1; a.flakes = 1; a.wet = true; sky = "SLEET"; dim({ 0.87f, 0.91f, 0.97f }, 0.84f, 0.66f); break;
        case 6:
            a.flakes = 2; a.snow = true; sky = "SNOW";
            if (time == Daytime::Dusk) a.grade = { { 0.90f, 0.90f, 0.99f }, { 0.012f, 0.0f, 0.020f }, 0.95f }; // blue hour, not sand
            dim({ 0.97f, 0.99f, 1.03f }, 0.94f, 0.70f);
            break;
        case 7: sky = "WIND"; break;
        case 8: a.fog = true; sky = "FOG"; dim({ 0.93f, 0.94f, 0.95f }, 0.72f, 0.50f); a.grade.lift = { 0.055f, 0.058f, 0.062f }; break;
        default: break;
    }
    const bool dry = !a.rain && !a.flakes && !a.hail && !a.fog, winter = air.month >= 11 || air.month <= 2;
    a.cold = !a.snow && (winter || air.temp <= 5);
    if (dry && !a.night) {
        a.overcast = winter || air.temp <= 5; // low clouds from November to February: no sun, no shadow with an edge
        if (a.overcast) { dim({ 0.90f, 0.95f, 1.02f }, 0.80f, 0.74f); a.grade.lift = { 0.010f, 0.013f, 0.020f }; if (!*sky) sky = "OVERCAST"; }
        else a.sun = time == Daytime::Dusk ? 0.17f : 0.30f;
    }
    a.haze = dry && weather == 0 && !a.overcast && air.month >= 9 && air.month <= 11 && air.temp <= 11 && (a.night || time == Daytime::Dusk || air.hour <= 13);
    if (a.haze) { a.grade.saturation *= 0.94f; a.sun *= 0.7f; if (!*sky) sky = "HAZE"; }
    const char* when = a.night ? "NIGHT" : (time == Daytime::Dusk ? "DUSK" : (*sky ? "" : "DAY"));
    std::snprintf(a.name, sizeof(a.name), "%s%s%s", when, (*when && *sky) ? " " : "", sky);
    return a;
}

// Where the shadow of a point a pixel above the grass falls, in pixels: `far_` metres for every metre of
// height, towards `angle` on the ground, 0 to the right and positive towards us.
inline Vec2 fall_of(float far_, float angle) { return { far_ * std::cos(angle) * kPxX / kPxZ, far_ * std::sin(angle) * kPxY / kPxZ }; }
// The sun stands behind the far stand, on the left: high at noon, and in the evening every shadow is long.
inline Vec2 sun_fall(float hour) {
    const float u = clampv(std::fabs(hour - 12.5f) / 7.0f, 0.0f, 1.0f);
    return fall_of(0.86f + 1.15f * u * u, deg(56.0f - 34.0f * u));
}

// Kick-off hour, month and match clock tell where the sun stands.
inline float hour_of(uint8_t hour, uint32_t clock_sec) { return static_cast<float>(hour) + static_cast<float>(clock_sec) / 3600.0f + (clock_sec > 2700u ? 0.25f : 0.0f); }
inline Daytime daytime_of(uint8_t hour, uint8_t month, uint32_t clock_sec) {
    static constexpr float kSunset[12] = { 16.2f, 17.1f, 18.0f, 19.6f, 20.6f, 21.2f, 21.0f, 20.2f, 19.1f, 17.9f, 16.4f, 15.9f };
    const float h = hour_of(hour, clock_sec);
    const float s = kSunset[clampv<int>(month, 1, 12) - 1];
    if (h > s + 0.4f || h < 5.5f) return Daytime::Night;
    return h > s - 0.9f ? Daytime::Dusk : Daytime::Day;
}

enum class Turf : uint8_t { Good, Worn, Muddy, Waterlogged, Frozen, Snowy };

// How much the season has taken out of the grass: 0 in July, 1 in March.
inline float worn_by(int month) { static constexpr float k[12] = { 0.80f, 0.92f, 1.00f, 0.90f, 0.70f, 0.35f, 0.08f, 0.12f, 0.24f, 0.38f, 0.52f, 0.66f }; return k[clampv(month, 1, 12) - 1]; }

inline std::array<Rgb, 256> ground_colors(Turf turf, Rgb seat, bool snow, float worn = 0.0f) {
    std::array<Rgb, 256> c{};
    auto set3 = [&](int ix, uint32_t base, uint32_t light, uint32_t dark) {
        c[static_cast<size_t>(ix)] = hex(base); c[static_cast<size_t>(ix + 1)] = hex(light); c[static_cast<size_t>(ix + 2)] = hex(dark);
    };
    c[BG_VOID] = hex(0x1C1922);
    set3(BG_GRASS_A, 0x7FA35A, 0x8DB067, 0x71954F);
    set3(BG_GRASS_B, 0x72964F, 0x80A35B, 0x648845);
    set3(BG_ROUGH, 0x64854A, 0x719255, 0x587840);
    const Rgb a = c[BG_GRASS_A], b = c[BG_GRASS_B];
    const Rgb dry = hex(0xA79A62), mud1 = hex(0x7D6E4A), mud2 = hex(0x6B573D);
    float w1 = 0.10f + 0.16f * worn, w2 = 0.22f + 0.34f * worn;
    Rgb   t1 = dry, t2 = dry;
    if (turf == Turf::Worn) { w1 = 0.42f; w2 = 0.78f; }
    if (turf == Turf::Muddy || turf == Turf::Waterlogged) { w1 = 0.55f; w2 = 0.88f; t1 = mud1; t2 = mud2; }
    c[BG_WEAR1_A] = mix(a, t1, w1); c[BG_WEAR1_B] = mix(b, t1, w1);
    c[BG_WEAR2_A] = mix(a, t2, w2); c[BG_WEAR2_B] = mix(b, t2, w2);
    const bool pools = turf == Turf::Waterlogged;
    c[BG_PUDDLE_A] = pools ? hex(0x7E9A9B) : a;     c[BG_PUDDLE_B] = pools ? hex(0x748F92) : b;
    c[BG_PUDDLE_RIM_A] = pools ? hex(0x62804F) : a; c[BG_PUDDLE_RIM_B] = pools ? hex(0x5A7749) : b;
    c[BG_LINE] = hex(0xF1ECDC);
    set3(BG_KERB_L, 0xE2D8C2, 0xC3B69D, 0x968A76); // light, base, dark by name
    c[BG_PAVE] = hex(0xBFA27E); c[BG_PAVE_L] = hex(0xCBB08C); c[BG_PAVE_D] = hex(0xA98C6B);
    c[BG_STEP_L] = hex(0x9C948C); c[BG_STEP] = hex(0x827B77); c[BG_STEP_D] = hex(0x66605F); c[BG_GAP] = hex(0x3B363C);
    const Rgb s = mix(tame(seat), hex(0x8C8480), 0.38f);
    c[BG_SEAT_L] = mix(s, hex(0xFFF4DC), 0.22f); c[BG_SEAT] = s; c[BG_SEAT_D] = mul(s, 0.72f);
    c[BG_STAIR_L] = hex(0xC2B9AA); c[BG_STAIR] = hex(0xA9A094); c[BG_STAIR_D] = hex(0x7C756E);
    c[BG_WALL_L] = hex(0x8A7F7C); c[BG_WALL] = hex(0x6E6467); c[BG_WALL_D] = hex(0x4A434B);
    c[BG_ROOF_L] = hex(0xB3AAA2); c[BG_ROOF] = hex(0x7F7A7F); c[BG_ROOF_D] = hex(0x5E5963);
    c[BG_STEEL_L] = hex(0xC9CDCB); c[BG_STEEL] = hex(0x949B9E); c[BG_STEEL_D] = hex(0x5D636B);
    c[BG_GLASS_L] = hex(0xCFE2DF); c[BG_GLASS] = hex(0x9DBDC0); c[BG_SHELTER] = hex(0x545865);
    set3(BG_SEAT3_L, 0xA3A2A0, 0x8B8A8B, 0x6A6970);
    set3(BG_PAR_L, 0xB6AFA8, 0x8F8985, 0x655F63);
    c[BG_TUNNEL] = hex(0x37313A); c[BG_TUNNEL_D] = hex(0x231F28); c[BG_EXIT] = hex(0x5FA87C); c[BG_TECH] = hex(0xD9D5C4);
    c[BG_LAMP] = hex(0xD5D9DA); c[BG_LAMP_D] = hex(0x9BA1A6);
    static constexpr uint32_t ad[16] = { 0xDDD5C2, 0xB9483C, 0x35506C, 0xEFE5CE, 0xC25A43, 0xF5E8CD, 0xDDAE50, 0x3B2D2C,
                                         0x447A6C, 0xF1E9D1, 0x6B4E78, 0xF2DCB2, 0xE9E1CE, 0x35506C, 0x3B3541, 0xDDAE50 };
    for (int i = 0; i < 16; ++i) c[static_cast<size_t>(BG_AD0 + i)] = hex(ad[i]);
    if (turf == Turf::Frozen)
        for (int i = BG_GRASS_A; i <= BG_PUDDLE_RIM_B; ++i) c[static_cast<size_t>(i)] = mix(c[static_cast<size_t>(i)], hex(0xC9D8DC), 0.34f);
    if (turf == Turf::Snowy || snow) {
        for (int i = BG_GRASS_A; i <= BG_PUDDLE_RIM_B; ++i) c[static_cast<size_t>(i)] = mix(c[static_cast<size_t>(i)], hex(0xE9EEF0), 0.80f);
        c[BG_WEAR1_A] = c[BG_WEAR1_B] = mix(mix(a, mud1, 0.40f), hex(0xE9EEF0), 0.58f); // trodden down in front of the goals
        c[BG_WEAR2_A] = c[BG_WEAR2_B] = mix(mix(a, mud2, 0.58f), hex(0xE9EEF0), 0.34f);
        c[BG_GRASS_A_D] = mix(hex(0x7FA35A), hex(0xE9EEF0), 0.45f); // blades that poke through
        c[BG_GRASS_B_D] = mix(hex(0x72964F), hex(0xE9EEF0), 0.45f);
        c[BG_ROUGH_D]   = mix(hex(0x64854A), hex(0xE9EEF0), 0.45f);
        c[BG_LINE]      = hex(0xC0543F); // red lines and an orange ball: how it was done
        for (int i : { BG_PAVE, BG_PAVE_L, BG_PAVE_D, BG_ROOF, BG_ROOF_L, BG_GLASS, BG_KERB, BG_KERB_L, BG_STAIR, BG_STAIR_L })
            c[static_cast<size_t>(i)] = mix(c[static_cast<size_t>(i)], hex(0xEEF2F4), 0.62f);
    }
    return c;
}

// How much light reaches a spot, 0..1. Shared by the ground and everything on it.
inline float light_at(const Stadium& st, const Ambience& a, float x, float y) {
    const float hl = static_cast<float>(st.hl), hw = static_cast<float>(st.hw);
    float       l  = 1.0f;
    if (a.night) { // four masts, one pool of light each, overlapping in the middle
        float sum = 0.0f;
        for (float sx : { -0.52f, 0.52f })
            for (float sy : { -0.42f, 0.42f }) {
                const float dx = (x - sx * hl) / (hl * 0.62f), dy = (y - sy * hw) / (hw * 0.86f);
                sum += std::exp(-(dx * dx + dy * dy) * 1.15f);
            }
        l = clampv(0.34f + sum * 0.56f, 0.0f, 1.0f);
    }
    // The stands fall away into shade so that the eye stays on the pitch.
    const float mf = static_cast<float>(st.margin_far), mn = static_cast<float>(st.margin_near), ms = static_cast<float>(st.margin_side);
    const float far_ = (-hw - (mf + 18.0f) - y) / 96.0f, near_ = (y - hw - (mn + 6.0f)) / 46.0f, side = (std::fabs(x) - hl - (ms + 6.0f)) / 80.0f;
    if (a.night) { // the pools of the pitch end at the boards; from there the lamps under the roofs take over
        const float out = std::max({ far_, near_, side });
        if (out > 0.0f) l = std::max(l - 0.30f * sat(out), (st.plan.roof >= 2 ? 0.50f : 0.38f) - 0.10f * sat(out));
    } else l -= 0.40f * sat(far_) + 0.42f * sat(near_) + 0.38f * sat(side);
    if (!a.night && !a.snow && st.plan.roof && y < -hw - (mf - 10.0f) && y > -hw - (mf + 18.0f)) l -= 0.16f; // the far stand's own shadow
    if (y > static_cast<float>(st.roof_y) && y < static_cast<float>(st.shade_y) && x > static_cast<float>(st.far_l) && x < static_cast<float>(st.far_r)) { // the last rows sit under the roof
        const float deep = sat((static_cast<float>(st.shade_y) - y) / 9.0f);
        l += (a.night ? (st.plan.roof >= 2 ? 0.16f : 0.0f) : -0.19f) * deep; // where the lamps hang at night
    }
    return clampv(l, 0.0f, 1.0f);
}
inline constexpr int kLightLevels = 16;
inline Rgb light_color(const Ambience& a, float l) { return mix(a.shade, { 1.0f, 1.0f, 1.0f }, l); }

inline Image8 bake_light(const Stadium& st, const Ambience& a) {
    Image8 img(st.map.w, st.map.h);
    for (int y = 0; y < img.h; ++y)
        for (int x = 0; x < img.w; x += 2) { // smooth enough to sample every other pixel; the dither hides the seam
            const float l = light_at(st, a, static_cast<float>(x + st.x0) + 0.5f, static_cast<float>(y + st.y0) + 0.5f) * static_cast<float>(kLightLevels - 1);
            for (int k = 0; k < 2 && x + k < img.w; ++k)
                img.px[img.at(x + k, y)] = static_cast<uint8_t>(clampv(ifloor(l + bayer4(x + k, y)), 0, kLightLevels - 1));
        }
    return img;
}
// What shines by itself at night, whatever falls on it.
inline bool self_lit(size_t ix) { return ix == BG_LAMP || ix == BG_LAMP_D || ix == BG_EXIT || ix == BG_LIT || ix == BG_WINDOW; }
inline std::vector<uint32_t> bake_ground_palette(const std::array<Rgb, 256>& colors, const Ambience& a) {
    std::vector<uint32_t> p(256u * static_cast<size_t>(kLightLevels));
    for (int l = 0; l < kLightLevels; ++l) {
        const Rgb k = light_color(a, static_cast<float>(l) / static_cast<float>(kLightLevels - 1));
        for (size_t i = 0; i < 256; ++i) p[static_cast<size_t>(l) * 256u + i] = rgba8(a.night && self_lit(i) ? colors[i] : mul(graded(colors[i], a.grade), k));
    }
    return p;
}

} // namespace px
