// =============================================================================
// grounds.h - every stadium: from a village green to a great arena.
//
// HD 2D++ already knows what a ground is like: which sides have stands, open or
// closed corners, one tier or two, a running track, the surface round the pitch,
// how the grass is cut, brick or steel, firs or cypresses, and thirty famous
// arenas. The DLL hands that over (Px25Ground); here it is built in pixels: terraces
// with aisles and entrances, parapets hung with the banners of both clubs, a sector
// of their own for the visitors, roofs that throw a shadow, floodlights in the
// corners. Where the game says nothing, the capacity decides (ground_for).
// CC0-1.0.
// =============================================================================
#pragma once

#include "../game_mode/pixel25d_extra.h"
#include "cloth.h"
#include "stadium.h"

namespace px {

enum Detail : uint8_t { DT_PINES = 1, DT_CYPRESS = 2, DT_PARK = 4, DT_BRICK = 8, DT_SANDSTONE = 16, DT_TRUSS = 32, DT_MOAT = 64, DT_SILVER = 128 };

// What makes a famous ground recognisable from here: its roof line and its seats.
enum class Mark : uint8_t { None, Arch, Towers, Pylons, Cushion, Boxes, Gate, Cables, Rim, Louvres, Truss, Fins, Arches, Wave, Masts };
struct Famous { Mark mark; uint32_t roof, accent, seats, seats2; };
inline const Famous& famous(uint8_t iconic) { // the order of HD2DIconicStyle
    static const Famous k[31] = {
        { Mark::None, 0, 0, 0, 0 },
        { Mark::Arch, 0xC9CED3, 0xF2F4F6, 0xB8322F, 0xB8322F },    // Wembley
        { Mark::Towers, 0x8E9297, 0xB3302F, 0x9E3A35, 0x3C5E8C },  // San Siro
        { Mark::Pylons, 0x3A3C42, 0xE9B824, 0xE3B32A, 0x2C2C30 },  // Dortmund
        { Mark::Cushion, 0xD5D9DD, 0xC23A36, 0x9AA0A6, 0xB8322F }, // Munich
        { Mark::Boxes, 0x4A5160, 0xE8BE2A, 0x24509A, 0xE8BE2A },   // La Bombonera
        { Mark::Gate, 0xD9DEE2, 0xAEA898, 0x8F98A3, 0x8F98A3 },    // Berlin
        { Mark::Cables, 0xE9ECEE, 0xF4F6F7, 0x3F6EA8, 0x3F6EA8 },  // Rome
        { Mark::Rim, 0xC9C4B4, 0xC7AD75, 0xA63A3A, 0xA63A3A },     // Luzhniki
        { Mark::Louvres, 0xD0D6DC, 0xF0F3F5, 0x2F4C8F, 0x2F4C8F }, // Bernabeu
        { Mark::Rim, 0xB9BEC4, 0x8F2238, 0x24407F, 0x8F2238 },     // Camp Nou
        { Mark::Wave, 0xE6EAED, 0xF4F6F7, 0xB8252C, 0xB8252C },    // Emirates
        { Mark::Truss, 0xB9BDC2, 0xE8EAEC, 0xAE2A2C, 0xAE2A2C },   // Old Trafford
        { Mark::Truss, 0x9A9FA6, 0xE8EAEC, 0xA92229, 0xA92229 },   // Anfield
        { Mark::Fins, 0xC4C8CC, 0xDCE0E3, 0x243B6E, 0xB23A3A },    // Parc des Princes
        { Mark::Rim, 0xF0F2F3, 0xE3BC35, 0xE3BC35, 0x3B72B0 },     // Maracana
        { Mark::Fins, 0xB8B3A8, 0x7F7A72, 0xC7472F, 0xB8B0A4 },    // Azteca
        { Mark::Masts, 0xE3EBF2, 0xF4F6F7, 0xE3C233, 0x2F6FB8 },   // Kyiv
        { Mark::Rim, 0xE9EEF2, 0x2F6FB8, 0x2F6FB8, 0xE3C233 },     // Lviv
        { Mark::Arches, 0xDDE3EA, 0xF0F3F5, 0xB8322F, 0xD9D9D9 },  // Amsterdam
        { Mark::Arches, 0xE6E9EC, 0xC9252C, 0xC03030, 0xC03030 },  // Estadio da Luz
        { Mark::Wave, 0xBFD9EE, 0xE6F0F7, 0x2C5AA8, 0x2C5AA8 },    // Dragao
        { Mark::Truss, 0xD5DBD7, 0x2E8B4F, 0x2E8B4F, 0xE8EAEC },   // Celtic Park
        { Mark::Truss, 0x9AA0A8, 0xA3503C, 0x2A57A5, 0x2A57A5 },   // Ibrox
        { Mark::Wave, 0xDFE5EA, 0xF4F6F7, 0x27355E, 0x27355E },    // Tottenham
        { Mark::Wave, 0xEEF1F4, 0xF7F8F9, 0xB02A2E, 0x2F4C8F },    // Metropolitano
        { Mark::Rim, 0x7F7A7F, 0xE07B2A, 0xE07B2A, 0x2C2C30 },     // Mestalla
        { Mark::Masts, 0xE8EAEC, 0xF4F6F7, 0xD9D9D9, 0x2C2C30 },   // Turin
        { Mark::Wave, 0xF3F5F7, 0xFFFFFF, 0xD9E0E6, 0x69B7DE },    // Marseille
        { Mark::Rim, 0xB4B0AA, 0xB5333A, 0xB5333A, 0xE6E6E6 },     // Monumental
        { Mark::Masts, 0xEDF1F4, 0xF4F6F7, 0x2F86C9, 0x2F86C9 },   // Saint Petersburg
    };
    return k[iconic <= 30 ? iconic : 0];
}

// The words for a club's banners. A long name loses its last words, half a word is never left.
inline constexpr int kNameRoom = 132; // pixels
inline ClubCloth cloth_of(const Line& name, const Line& nick = {}, int year = 0) { return { kept<48>(cloth_fit(name, kNameRoom)), kept<48>(nick), static_cast<uint16_t>(year) }; }

// A ground that fits a number of seats, for a match that comes without HD 2D++'s words.
inline Px25Ground ground_for(uint32_t capacity, uint32_t attendance) {
    Px25Ground g{};
    const int c = static_cast<int>(std::min<uint32_t>(capacity, 150000u));
    g.known = 1; g.capacity = c; g.attendance = static_cast<int>(std::min<uint32_t>(attendance, static_cast<uint32_t>(c)));
    g.seed = 27u; g.tier = static_cast<uint8_t>(c < 5000 ? 0 : (c < 15000 ? 1 : (c < 30000 ? 2 : 3)));
    static constexpr uint8_t shape[4] = { 1, 4, 6, 7 }, stands[4] = { 3, 15, 15, 15 }, apron[4] = { 0, 2, 2, 2 }, roof[4] = { 1, 1, 2, 3 }, banners[4] = { 1, 2, 3, 3 }, details[4] = { 0, 8, 0, 0 };
    g.shape = shape[g.tier]; g.stands = stands[g.tier]; g.apron = apron[g.tier]; g.roof = roof[g.tier]; g.banners = banners[g.tier]; g.details = details[g.tier];
    static constexpr uint8_t mow[4] = { 3, 1, 2, 1 }; // bands, stripes, squares
    g.barrier = g.tier ? 3 : 0; g.pylons = g.shape < 5; g.mow = mow[g.tier]; g.quality = 0;
    g.fill = static_cast<uint8_t>(clampv(iround(10.0f * static_cast<float>(g.attendance) / static_cast<float>(std::max(c, 1))), 0, 10));
    return g;
}

// How the grass is cut. HD 2D++ knows five ways. The sixth, rings round the centre spot, belongs to the
// great grounds of the years before the leagues asked for straight lines.
inline uint8_t mow_of(const Px25Ground& g, bool then) { return then && g.tier >= 2 && g.seed % 3u == 0u ? uint8_t{ 5 } : std::min<uint8_t>(g.mow, 5); }

inline GroundPlan plan_of(const Px25Ground& g, int reach_w, int reach_h, const ClubCloth& home = {}, const ClubCloth& away = {}) { // asked for in every picture
    GroundPlan p;
    p.home = home; p.away = away;
    p.tier = std::min<uint8_t>(g.tier, 3);
    p.shape = std::min<uint8_t>(g.shape, 7);
    p.stands = static_cast<uint8_t>(g.stands | 1u);
    p.apron = std::min<uint8_t>(g.apron, 5);
    p.barrier = std::min<uint8_t>(g.barrier, 3);
    p.roof = std::min<uint8_t>(g.roof, 3);
    p.banners = std::min<uint8_t>(g.banners, 3);
    p.details = g.details; p.mow = std::min<uint8_t>(g.mow, 5); p.pylons = g.pylons ? 1 : 0; p.iconic = g.iconic <= 30 ? g.iconic : uint8_t{ 0 };
    p.seed = g.seed;
    // Capacity decides how high the terraces rise, as in the demo's ground.
    const int c = g.known ? g.capacity : 0;
    static constexpr uint8_t by_tier[4] = { 2, 4, 6, 9 };
    p.rows = !c ? by_tier[p.tier] : (c < 1500 ? uint8_t{ 2 } : c < 5000 ? uint8_t{ 3 } : c < 12000 ? uint8_t{ 4 } : c < 20000 ? uint8_t{ 5 } : c < 32000 ? uint8_t{ 6 } : c < 45000 ? uint8_t{ 7 } : c < 65000 ? uint8_t{ 9 } : uint8_t{ 10 });
    p.reach_w = reach_w; p.reach_h = reach_h;
    return p;
}

struct GroundPainter {
    Stadium&          s;
    const GroundPlan& p;
    const Famous&     f = famous(p.iconic);
    const int         hl = s.hl, hw = s.hw;
    const bool        track = p.apron >= 4, open_corners = p.shape < 5, two = p.shape == 7, moat = (p.details & DT_MOAT) != 0;
    const int         rows = clampv<int>(p.rows, 2, 10), near_rows = p.tier == 0 ? 2 : (p.tier == 3 ? 4 : 3), side_rows = std::min(rows, 8);
    const int         gap = two ? 11 : 0, upper = two ? rows / 2 : 99; // the first row of the upper tier
    static constexpr int kWall = 14, kParapet = 11, kLedge = 5; // back wall; the wall before the first row, seen from the front and from above
    const int         roof_h = p.roof == 0 ? 0 : (p.roof == 1 ? 13 : (p.roof == 2 ? 20 : 26));
    int               top = 0, crown = 0, near_y = 0, foot = 0; // front of the far stand, its highest pixel, near boards, end of the near stand
    int               verge_top = 0, verge_bottom = 0;

    void put(int x, int y, uint8_t v) { s.put(x, y, v); }
    void rect(int x, int y, int w, int h, uint8_t v) { s.rect(x, y, w, h, v); }

    void paint() {
        s.margin_far  = Stadium::kMarginFar + (track ? 22 : 0);
        s.margin_near = Stadium::kMarginNear + (track ? 16 : 0);
        s.margin_side = Stadium::kMarginSide + (track ? 26 : 0);
        s.boards_y    = -hw - s.margin_far - 2 - Stadium::kPaveFar;
        top    = s.boards_y - Stadium::kBoardH - 3 - (moat ? 5 : 0) - kParapet;
        crown  = top - rows * Stadium::kRowH - gap - kWall - roof_h;
        near_y = hw + s.margin_near + 2 + Stadium::kPaveNear;
        const bool front = p.stands & 2, sides = (p.stands & 12) != 0;
        foot   = near_y + Stadium::kNearBoardH + (front ? near_rows * Stadium::kRowH + 4 + 17 : 14);
        const int side_w = sides ? kLedge + side_rows * Stadium::kRowH + (two ? 8 : 0) + 14 : 30;
        const int half = hl + s.margin_side + 10 + side_w;
        // The neighbourhood: enough to fill the picture that shows the whole pitch.
        const int pad_x = std::max(44, p.reach_w / 2 - half), spare = std::max(0, p.reach_h - (foot - crown));
        const int pad_top = std::max(f.mark == Mark::Arch || f.mark == Mark::Arches ? 58 : 40, spare / 2), pad_bottom = std::max(24, spare - spare / 2);
        verge_top = pad_top; verge_bottom = pad_bottom;
        s.x0  = -half - pad_x;
        s.y0  = crown - pad_top;
        s.map = Image8(2 * (half + pad_x), foot + pad_bottom - s.y0, BG_OUT);
        s.view_top = crown - 34; s.view_bottom = foot + 18;
        s.seats.clear();
        s.stewards.clear();
        s.banners.clear();
        const int corner = hl + s.margin_side + 8;
        s.far_r = p.shape == 0 ? hl * 44 / 100 : (p.shape <= 2 ? hl * 82 / 100 : (open_corners ? corner : half));
        s.far_l = -s.far_r;
        s.near_r = p.shape <= 2 ? hl * 74 / 100 : (open_corners ? corner : half);
        s.near_l = -s.near_r;
        s.side_t = open_corners ? -hw - 4 : top + kParapet;
        s.side_b = open_corners ? hw + 6 : near_y + Stadium::kNearBoardH;
        s.roof_y = roof_h ? crown + roof_h : -Stadium::kNowhere;
        s.shade_y = roof_h ? crown + roof_h + kWall + (p.roof >= 2 ? 21 : 13) : -Stadium::kNowhere;
        // The visitors: the far part of the right stand and, where the stands meet, the corner beside
        // it; the right end of the far stand where there is no right one.
        s.guest_x = Stadium::kNowhere; s.guest_y = s.guest_gap = -Stadium::kNowhere;
        if (p.stands & 8) {
            const int along = s.side_b - s.side_t;
            s.guest_y = s.side_t + along * 30 / 100; s.guest_gap = s.guest_y + 38;
            if (!open_corners) s.guest_x = hl + s.margin_side + 10;
        } else s.guest_x = s.far_l + (s.far_r - s.far_l) * 77 / 100;

        neighbourhood();
        s.grass();
        s.markings();
        if (track) running_track();
        for (int side : { -1, 1 }) if (p.stands & (side < 0 ? 4 : 8)) side_stand(side);
        far_stand();
        landmark();
        apron();
        barrier();
        s.dugouts();
        s.place_medics();
        if (front) near_stand(); else standing(near_y + Stadium::kNearBoardH + 11, -hl + 20, hl - 20, 6, 1);
        if (s.far_r < hl) for (int side : { -1, 1 }) standing(top + kParapet + 1, side < 0 ? -hl + 10 : s.far_r + 22, side < 0 ? s.far_l - 22 : hl - 10, 2, 0);
        front_garden();
        // Floodlights stand in the corners, behind the stands. A village has two of them, on the far side.
        s.masts = p.tier == 0 && p.shape < 3 ? 2 : 4;
        const int fx = open_corners ? std::max(s.far_r, hl + 20) + 30 : half + 14;
        for (int i = 0; i < 4; ++i) {
            s.mast_x[i] = static_cast<float>((i & 1) ? fx : -fx);
            s.mast_y[i] = static_cast<float>(i < 2 ? (open_corners ? -hw - s.margin_far - 6 : top - 8) : foot + 6);
        }
    }

    // ---- outside -----------------------------------------------------------------
    void tree(int x, int y, int kind, uint32_t k) { // x, y: the foot
        const float big = 0.85f + 0.35f * hash01(k);
        for (int i = -7; i <= 8; ++i) for (int j = -1; j <= 2; ++j) if (i * i + j * j * 9 < 60) dark(x + i + 2, y + j);
        if (kind == 0) { // a round crown, light from the left
            const int rx = iround(8.0f * big), ry = iround(7.0f * big), cy = y - ry - 4;
            rect(x - 1, y - 5, 2, 5, BG_TRUNK);
            for (int j = -ry; j <= ry; ++j)
                for (int i = -rx; i <= rx; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(rx), v = static_cast<float>(j) / static_cast<float>(ry);
                    if (u * u + v * v > 1.0f) continue;
                    const float l = -u * 0.55f - v * 0.75f + (hash01(hash2(i, j, k)) - 0.5f) * 0.7f;
                    put(x + i, cy + j, u * u + v * v > 0.80f ? BG_TREE_D : (l > 0.34f ? BG_TREE_L : (l < -0.30f ? BG_TREE_D : BG_TREE)));
                }
        } else if (kind == 1) { // a fir in three storeys
            const int h = iround(21.0f * big);
            rect(x - 1, y - 3, 2, 3, BG_TRUNK);
            for (int j = 0; j < h; ++j) {
                const int storey = j * 3 / h, in = j - storey * h / 3, w = 1 + storey * 2 + in * 6 / std::max(1, h / 3) / (storey == 0 ? 2 : 1);
                for (int i = -w; i <= w; ++i) put(x + i, y - 3 - h + j, i < -w / 3 ? BG_PINE_L : (i > w / 3 ? BG_PINE_D : BG_PINE));
            }
        } else { // a cypress
            const int h = iround(20.0f * big);
            for (int j = 0; j < h; ++j) {
                const float u = static_cast<float>(j) / static_cast<float>(h);
                const int   w = std::max(0, iround(3.2f * std::sin(std::min(1.0f, u * 1.25f + 0.12f) * kPi * 0.62f)));
                for (int i = -w; i <= w; ++i) put(x + i, y - h + j, i < 0 ? BG_PINE_L : (i > 1 ? BG_PINE_D : BG_PINE));
            }
        }
    }
    void dark(int x, int y) { const uint8_t v = s.at(x, y); if (v == BG_OUT || v == BG_OUT_L) put(x, y, BG_OUT_D); }
    int  kind_of(uint32_t k) const {
        if (p.details & DT_PINES) return hash01(k) < 0.72f ? 1 : 0;
        if (p.details & DT_CYPRESS) return hash01(k) < 0.68f ? 2 : 0;
        return 0;
    }
    void car(int x, int y, uint32_t k) { // from the side, twelve pixels long
        const uint8_t c = static_cast<uint8_t>(BG_CAR0 + k % 4u);
        for (int i = -1; i < 14; ++i) put(x + i, y + 6, BG_ROAD_D);
        rect(x + 3, y, 7, 3, c);
        rect(x + 4, y + 1, 2, 2, BG_WINDOW); rect(x + 7, y + 1, 2, 2, BG_WINDOW);
        rect(x, y + 3, 13, 3, c);
        rect(x + 2, y + 5, 2, 2, BG_GAP); rect(x + 9, y + 5, 2, 2, BG_GAP);
    }
    void road(int y) { // twenty pixels high, right across the picture
        const int l = s.x0, w = s.map.w;
        rect(l, y, w, 20, BG_ROAD);
        rect(l, y, w, 1, BG_ROAD_L); rect(l, y + 19, w, 1, BG_ROAD_D);
        for (int x = l + 6; x < l + w; x += 26) rect(x, y + 9, 12, 1, BG_ROAD_L);
        for (int x = l + 10, n = 0; x < l + w - 20; ++n) {
            const uint32_t k = hash2(n, y, p.seed);
            if (hash01(k) < 0.55f) car(x, y + ((k >> 8) & 1u ? 2 : 11), k >> 4);
            x += 34 + static_cast<int>(k % 60u);
        }
    }
    void neighbourhood() {
        const int l = s.x0, w = s.map.w, b = s.bottom();
        for (int cy = 0; cy < s.map.h / 9 + 1; ++cy) for (int cx = 0; cx < w / 11 + 1; ++cx) {
            const uint32_t k = hash2(cx, cy, p.seed ^ 77u);
            if ((k & 7u) < 3u) put(l + cx * 11 + static_cast<int>((k >> 5) % 9u), s.y0 + cy * 9 + static_cast<int>((k >> 11) % 7u), (k & 8u) ? BG_OUT_L : BG_OUT_D);
        }
        const float dense = (p.details & (DT_PINES | DT_CYPRESS | DT_PARK)) ? 0.80f : 0.42f;
        auto line = [&](int y, float chance, uint32_t seed) { // a row of trees
            for (int x = l + 6, n = 0; x < l + w; ++n) {
                const uint32_t k = hash2(n, y, p.seed ^ seed);
                if (hash01(k) < chance) tree(x, y + static_cast<int>((k >> 9) % 7u), kind_of(k ^ 5u), k);
                x += 15 + static_cast<int>((k >> 16) % 13u);
            }
        };
        const int back = open_corners ? std::min(top - 6, -hw - 8) : crown; // where the far side ends
        if (verge_top >= 64) { line(s.y0 + 20, dense, 1u); road(crown - 34); line(crown - 40, dense * 0.5f, 2u); }
        else line(crown - 6, dense, 1u);
        if (open_corners) for (int y = back - 46; y < back; y += 15) if (y > crown) line(y, dense, static_cast<uint32_t>(y & 63) + 3u);
        // Beside the pitch, left and right, where no stand hides it.
        for (int side : { -1, 1 }) {
            const int from = hl + s.margin_side + ((p.stands & (side < 0 ? 4 : 8)) ? kLedge + side_rows * Stadium::kRowH + 34 : 26);
            for (int y = back + 14, n = 0; y < b; y += 17, ++n)
                for (int x = from, m = 0; x < s.map.w / 2 - 4; ++m) {
                    const uint32_t k = hash2(n, m, p.seed ^ (side < 0 ? 91u : 92u));
                    if (hash01(k) < dense * 0.9f) tree(side * (x + static_cast<int>(k % 8u)), y + static_cast<int>((k >> 7) % 8u), kind_of(k), k);
                    x += 20;
                }
        }
        if (verge_bottom >= 60) road(foot + 14);
    }
    void front_garden() { // the nearest trees stand before everything else
        const float dense = (p.details & (DT_PINES | DT_CYPRESS | DT_PARK)) ? 0.62f : 0.30f;
        const int   y0 = verge_bottom >= 60 ? foot + 62 : foot + 18;
        for (int row = 0; row < 3; ++row)
            for (int x = s.x0 + 9, n = 0; x < s.right(); ++n) {
                const uint32_t k = hash2(n, row, p.seed ^ 401u);
                const int      y = y0 + row * 22 + static_cast<int>((k >> 9) % 7u);
                if (hash01(k) < dense && y < s.bottom() + 6) tree(x, y, kind_of(k), k);
                x += 19 + static_cast<int>((k >> 16) % 23u);
            }
    }

    // ---- round the pitch -------------------------------------------------------------
    void running_track() {
        const int   l = -hl - Stadium::kMarginSide, t = -hw - Stadium::kMarginFar, r = -l, b = hw + Stadium::kMarginNear;
        const float tx = static_cast<float>(s.margin_side - Stadium::kMarginSide), tt = static_cast<float>(s.margin_far - Stadium::kMarginFar), tb = static_cast<float>(s.margin_near - Stadium::kMarginNear);
        for (int y = -hw - s.margin_far; y < hw + s.margin_near; ++y)
            for (int x = -hl - s.margin_side; x < hl + s.margin_side; ++x) {
                const float u = static_cast<float>(x < l ? l - x : (x >= r ? x - r + 1 : 0)) / tx;
                const float v = y < t ? static_cast<float>(t - y) / tt : (y >= b ? static_cast<float>(y - b + 1) / tb : 0.0f);
                if (u <= 0.0f && v <= 0.0f) continue;
                const float d = std::hypot(u, v);
                if (d > 1.0f) { put(x, y, BG_ROUGH); continue; }
                const float lane = d * 4.0f, in = lane - std::floor(lane), thin = 4.0f / (u > v ? tx : (y < t ? tt : tb));
                put(x, y, in < thin ? BG_LANE : (hash01(hash2(x, y, 8u)) < 0.10f ? BG_TRACK_D : BG_TRACK));
            }
    }
    void apron() {
        const int gx = hl + s.margin_side, gt = -hw - s.margin_far, gb = hw + s.margin_near;
        auto lay = [&](int x, int y, int w, int h) {
            for (int j = y; j < y + h; ++j)
                for (int i = x; i < x + w; ++i) {
                    if (p.apron == 0) { put(i, j, hash01(hash2(i, j, 6u)) < 0.06f ? BG_ROUGH_L : BG_ROUGH); continue; }
                    if (p.apron == 1 || p.apron == 3) { const float n = hash01(hash2(i, j, 9u)); put(i, j, n < 0.10f ? BG_PAVE_D : (n > 0.93f ? BG_PAVE_L : BG_PAVE)); continue; }
                    const int  brick = ((j - y) / 8) & 1;
                    const bool joint = ((j - y) % 8) == 7 || ((i + brick * 8 + 4096) % 16) == 15;
                    put(i, j, joint ? BG_PAVE_D : (((j - y) % 8) == 0 ? BG_PAVE_L : BG_PAVE));
                }
        };
        lay(-gx - 2, gt - 2 - Stadium::kPaveFar, 2 * gx + 4, Stadium::kPaveFar);
        lay(-gx - 2, gb + 2, 2 * gx + 4, Stadium::kPaveNear);
        if (p.apron == 0) return;
        rect(-gx - 2, gt - 2, 2 * gx + 4, 1, BG_KERB_L); rect(-gx - 2, gt - 1, 2 * gx + 4, 1, BG_KERB_D);
        rect(-gx - 2, gb, 2 * gx + 4, 1, BG_KERB_L);     rect(-gx - 2, gb + 1, 2 * gx + 4, 1, BG_KERB_D);
        for (int k : { -1, 1 }) { const int x = k < 0 ? -gx - 2 : gx; rect(x, gt - 1, 1, gb - gt + 2, k < 0 ? BG_KERB_L : BG_KERB_D); rect(x + 1, gt - 1, 1, gb - gt + 2, k < 0 ? BG_KERB_D : BG_KERB_L); }
    }
    // Boards of the turn of the century: printed or painted planks, one beside the other, each in a frame
    // of wood and on two legs, with a gap through which one sees the wall. From behind they are bare.
    void wooden(int l, int r, int by, int ny, int yt, int yb) {
        static const char* const kSigns[9] = { "SOVA TEA", "BITKICK", "GOLDEN BOOT", "RADIO 9", "TEAPOT & CO", "NIGHT TRAM", "PAPER MOON", "8 WAVES", "OLD MILL" };
        static constexpr uint8_t kPaint[9] = { 1, 0, 3, 5, 6, 7, 2, 4, 1 }; // see the colours of the boards in ground_colors
        constexpr int H = Stadium::kBoardH;
        for (int k : { -1, 1 }) { // behind the goals only their upper edges
            const int bx = k < 0 ? l : r - 5;
            for (int y = yt, n = 0; y < yb; y += 34, ++n) {
                const int h = std::min(32, yb - y);
                rect(bx, y, 5, h, static_cast<uint8_t>(BG_AD0 + kPaint[(n * 2 + (k < 0 ? 1 : 4)) % 9] * 2)); rect(k < 0 ? bx : bx + 4, y, 1, h, BG_TRUNK); rect(bx, y, 5, 1, BG_TRUNK); rect(bx, y + h - 1, 5, 1, BG_TRUNK);
                if (h == 32) rect(bx, y + 32, 5, 2, BG_WALL_D);
            }
            rect(k < 0 ? bx - 1 : bx + 5, yt, 1, yb - yt, BG_WALL_D);
        }
        rect(l, by - H, r - l, H, BG_WALL_D); // what one sees between and below them
        auto board = [&](int x, int w, int ad, bool words) {
            const uint8_t face = static_cast<uint8_t>(BG_AD0 + kPaint[ad] * 2);
            const int     tw = text_width(kSigns[ad]);
            rect(x, by - H, w, H - 1, face);
            rect(x, by - H, w, 1, BG_TRUNK); rect(x, by - H, 1, H - 1, BG_TRUNK); rect(x + w - 1, by - H, 1, H - 1, BG_TRUNK);
            if (words && w > tw + 4) s.stamp_text_at(kSigns[ad], x + (w - tw) / 2, by - H + 2, static_cast<uint8_t>(face + 1));
            rect(x + 5, by - 1, 2, 1, BG_TRUNK); rect(x + w - 7, by - 1, 2, 1, BG_TRUNK);
        };
        const int in = Stadium::kShelterIn, box = Stadium::kShelterW, first = static_cast<int>(p.seed % 9u);
        for (int k : { -1, 0 }) { int ad = (first + 4 + k) % 9; for (int t = 0; t < 9 && text_width(kSigns[ad]) + 5 > in - 1; ++t) ad = (ad + 2) % 9; board(k * in, in - 1, ad, true); }
        rect(in, by - H, box, H, BG_WALL); rect(-in - box, by - H, box, H, BG_WALL);
        for (int k : { -1, 1 })
            for (int d = in + box + 1, n = first + (k < 0 ? 5 : 1); d < r - 12; ++n) {
                int ad = n % 9;
                for (int t = 0; t < 9 && text_width(kSigns[ad]) + 6 > r - d; ++t) ad = (ad + 1) % 9; // the last one before the corner: a short name
                const int w = std::min(text_width(kSigns[ad]) + 14 + static_cast<int>(hash2(n, k, p.seed) % 9u), r - d);
                board(k > 0 ? d : -d - w, w, ad, true);
                d += w + 2;
            }
        rect(l, by, r - l, 1, BG_PAVE_D);
        // This side shows us their backs: bare planks, a strut every few feet.
        rect(l, ny, r - l, Stadium::kNearBoardH, BG_TRUNK);
        rect(l, ny, r - l, 1, BG_KERB_L);
        rect(l, ny + 4, r - l, 1, BG_WALL_D);
        for (int x = l + 9; x < r; x += 22) rect(x, ny + 1, 1, Stadium::kNearBoardH - 1, BG_WALL_D);
        for (int x = l + 41; x < r; x += 66) rect(x, ny, 2, Stadium::kNearBoardH, BG_GAP);
    }

    void barrier() {
        const int gx = hl + s.margin_side, gt = -hw - s.margin_far, gb = hw + s.margin_near, l = -gx - 7, r = gx + 7, by = s.boards_y, ny = gb + 2 + Stadium::kPaveNear;
        const int yt = gt - 2 - Stadium::kPaveFar, yb = gb + 2 + Stadium::kPaveNear;
        if (p.barrier == 0) { // a white rail, as at any village ground
            auto rail = [&](int y) {
                rect(l, y - 7, r - l, 1, BG_RAIL); rect(l, y - 6, r - l, 1, BG_RAIL_D); rect(l, y - 3, r - l, 1, BG_RAIL_D);
                for (int x = l; x <= r; x += 24) { rect(x, y - 8, 2, 8, BG_RAIL); rect(x + 2, y - 7, 1, 7, BG_RAIL_D); }
            };
            rail(by); rail(ny + 7);
            for (int x : { l, r - 2 }) { rect(x, yt, 2, yb - yt, BG_RAIL); rect(x + 2, yt, 1, yb - yt, BG_RAIL_D); }
            return;
        }
        if (p.barrier == 1) { // a plain wall
            rect(l, by - 10, r - l, 10, BG_WALL); rect(l, by - 10, r - l, 2, BG_WALL_L); rect(l, by - 1, r - l, 1, BG_WALL_D);
            for (int x = l + 20; x < r; x += 40) rect(x, by - 8, 1, 8, BG_WALL_D);
            rect(l, ny, r - l, Stadium::kNearBoardH, BG_WALL_D); rect(l, ny, r - l, 2, BG_WALL_L);
            for (int x : { l, r - 5 }) { rect(x, yt, 5, yb - yt, BG_WALL); rect(x, yt, 1, yb - yt, BG_WALL_L); rect(x + 4, yt, 1, yb - yt, BG_WALL_D); }
        } else if (p.wood) wooden(l, r, by, ny, yt, yb);
        else {
            for (int k : { -1, 1 }) { // the side boards face the goals: only their top edge shows
                const int bx = k < 0 ? l : r - 5;
                for (int y = yt, n = 0; y < yb; y += 38, ++n) { const int h = std::min(38, yb - y); rect(bx, y, 5, h, static_cast<uint8_t>(BG_AD0 + ((n * 3 + (k < 0 ? 1 : 5)) % 8) * 2)); rect(bx, y, 5, 1, BG_WALL_D); }
                rect(k < 0 ? bx - 1 : bx + 5, yt, 1, yb - yt, BG_WALL_D);
            }
            static const char* const kAds[8] = { "BITKICK", "SOVA TEA", "PIXORA", "GOLDEN BOOT", "8 WAVES", "LUMOKO", "TEAPOT & CO", "NIGHT TRAM" };
            auto board = [&](int x, int w, int ad, bool words) {
                const uint8_t face = static_cast<uint8_t>(BG_AD0 + ad * 2);
                const int     tw = text_width(kAds[ad]);
                rect(x, by - Stadium::kBoardH, w, Stadium::kBoardH, face);
                if (words && w > tw + 6) s.stamp_text_at(kAds[ad], x + (w - tw) / 2, by - Stadium::kBoardH + 2, static_cast<uint8_t>(face + 1));
                rect(x, by - Stadium::kBoardH, 1, Stadium::kBoardH, BG_WALL_D);
            };
            const int in = Stadium::kShelterIn, box = Stadium::kShelterW, shift = static_cast<int>(p.seed % 7u);
            board(-in, 2 * in, static_cast<int>(p.seed % 8u), true);
            board(in, box, 5, false);
            board(-in - box, box, 2, false);
            for (int k : { -1, 1 })
                for (int d = in + box, n = shift + (k < 0 ? 3 : 0); d < r; ++n) {
                    static constexpr int kOrder[7] = { 3, 7, 1, 4, 6, 2, 5 };
                    const int ad = kOrder[n % 7], w = std::min(text_width(kAds[ad]) + 28, r - d);
                    board(k > 0 ? d : -d - w, w, ad, true);
                    d += w;
                }
            rect(l, by - Stadium::kBoardH - 1, r - l, 1, BG_KERB_L);
            if (p.barrier == 3) rect(l, by - 1, r - l, 1, BG_LIT); // lit from below
            rect(l, by, r - l, 1, BG_PAVE_D);
            rect(l, ny, r - l, Stadium::kNearBoardH, BG_WALL_D);
            rect(l, ny, r - l, 1, BG_KERB_L);
            rect(l, ny + 1, r - l, 1, BG_WALL);
            for (int x = l + 12; x < r; x += 28) rect(x, ny + 1, 2, Stadium::kNearBoardH - 1, BG_WALL_L);
        }
        for (int k : { -1, 1 }) if (p.stands & (k < 0 ? 4 : 8)) rect(k < 0 ? l - 3 : r + 1, yt, 2, yb - yt, BG_GAP);
    }
    void standing(int y, int xa, int xb, int view, int block) { // people along the rail where there is no stand
        for (int x = xa; x < xb; x += 13) s.seats.push_back({ static_cast<int16_t>(x + static_cast<int>(hash2(x, y) % 5u)), static_cast<int16_t>(y + static_cast<int>(hash2(x, y, 2u) % 4u)), static_cast<uint8_t>(view), 6, static_cast<uint8_t>(block) });
    }

    // ---- stands ------------------------------------------------------------------------
    // Which seats have the second colour: a pattern that belongs to the ground.
    bool second(int row, int block, int n) const {
        const bool other = f.mark != Mark::None ? f.seats != f.seats2 : (p.seed & 3u) != 0u;
        if (!other) return false;
        switch ((p.seed >> 3) % 4u) {
            case 0: return block % 3 == 1;
            case 1: return row >= rows / 2;
            case 2: return ((n + row) / 4) % 3 == 0;
            default: return block % 2 == 1 && row < 3;
        }
    }
    void seat(int x, int y, int view, bool other, bool plain = false) {
        const uint8_t b = plain ? BG_SEAT3 : (other ? BG_SEAT2 : BG_SEAT), l = plain ? BG_SEAT3_L : (other ? BG_SEAT2_L : BG_SEAT_L), d = plain ? BG_SEAT3_D : (other ? BG_SEAT2_D : BG_SEAT_D);
        if (view == 2) { rect(x - 4, y - 8, 8, 5, b); rect(x - 4, y - 8, 8, 1, l); rect(x - 4, y - 3, 8, 2, d); }
        else if (view == 6) { rect(x - 4, y - 7, 8, 6, d); rect(x - 4, y - 7, 8, 1, b); }
        else { const int back = view == 0 ? x - 4 : x + 1; rect(back, y - 8, 3, 7, b); rect(back, y - 8, 3, 1, l); rect(view == 0 ? x - 1 : x - 3, y - 4, 4, 2, d); }
    }
    // ---- banners ---------------------------------------------------------------------
    // One piece of cloth on a wall that faces us: a name, a cry or a pattern in the colours of its club.
    void banner(int x, int y, int w, int h, bool away, int kind, const char* words) {
        const uint8_t a = static_cast<uint8_t>(BG_CLOTH0 + (away ? 2 : 0)), b = static_cast<uint8_t>(a + 1);
        rect(x, y, w, h, a);
        switch (kind) {
            case 0: // words between two bars
                rect(x, y, 2, h, b); rect(x + w - 2, y, 2, h, b);
                draw_cloth(words, x + (w - cloth_width(words)) / 2, y + (h - 7) / 2, [&](int px_, int py_) { if (px_ > x + 1 && px_ < x + w - 2 && py_ >= y && py_ < y + h) put(px_, py_, b); });
                s.banners.push_back({ x, y, w, h, away, kept<48>(Line(words)) });
                break;
            case 1: rect(x, y + h / 2, w, h - h / 2, b); break;
            case 2: rect(x + w / 3, y, w - 2 * (w / 3), h, b); break;
            case 3: for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) if (((i + j + 64) / 5) & 1) put(x + i, y + j, b); break;
            case 4: for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) if (((i / 4) ^ (j / 4)) & 1) put(x + i, y + j, b); break;
            default: // a disc in the middle
                for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const int u = 2 * i - w + 1, v = 2 * j - h + 1; if (u * u + v * v < (h - 1) * (h - 1)) put(x + i, y + j, b); }
                rect(x, y, 3, h, b); rect(x + w - 3, y, 3, h, b);
        }
        for (int i = 6 + static_cast<int>(hash2(x, y, p.seed) % 5u); i < w - 2; i += 11) for (int j = 0; j < h; ++j) fold(x + i, y + j); // it hangs in folds
        for (int i = 0; i < w; ++i) fold(x + i, y + h - 1);
        rect(x + 1, y + h, w, 1, BG_GAP);
        put(x, y - 1, BG_GAP); put(x + w - 1, y - 1, BG_GAP); // the cords
    }
    void fold(int x, int y) { const uint8_t v = s.at(x, y); if (v >= BG_CLOTH0 && v <= BG_CLOTH_LAST) put(x, y, static_cast<uint8_t>(BG_FOLD0 + (v - BG_CLOTH0))); }

    // The banners along a parapet: the home side's, and the visitors' own where they sit. What
    // belongs to the club alone comes round again and again: what its people call it, the year it
    // was founded, its name. In between patterns and cries, and no two neighbours are alike.
    // A year that nobody knows is not written anywhere.
    void banners(int y, int h, int xa, int xb, uint32_t seed) {
        static constexpr const char* kCries[8] = { "ULTRAS", "12", "FOREVER", "TOGETHER", "COME ON", "OUR CITY", "HEY HO", "ALWAYS" };
        const int  often = p.banners >= 3 ? 84 : (p.banners == 2 ? 68 : (p.banners == 1 ? 46 : 28)); // per cent of the places
        const bool words = h >= 9;
        char        est[2][12] = {};
        const char* own[2][3] = {};
        int         owns[2] = {}, said[2] = {}, since[2] = { 9, 9 }, last = -1; // banners since the club last had a word of its own; the look of the neighbour
        for (int k = 0; k < 2; ++k) {
            const ClubCloth& c = k ? p.away : p.home;
            if (c.nick[0]) own[k][owns[k]++] = c.nick.data();
            if (c.year) { std::snprintf(est[k], sizeof(est[k]), "EST. %u", static_cast<unsigned>(c.year)); if (!owns[k] && c.name[0]) own[k][owns[k]++] = c.name.data(); own[k][owns[k]++] = est[k]; }
            if (c.name[0] && (!owns[k] || own[k][0] != c.name.data())) own[k][owns[k]++] = c.name.data();
            said[k] = seed == 21u ? 1 : 0; // the upper tier begins with another one than the lower
        }
        for (int x = xa + 10, n = 0; x < xb - 16; ++n) {
            const uint32_t k = hash2(n, y, p.seed ^ seed);
            const bool     away = x >= s.guest_x;
            const bool     say = words && owns[away] && since[away] >= (away ? 1 : 3);
            int            look = say ? 0 : 1 + static_cast<int>((k >> 6) % 13u); // 0 a word of its own, 1..5 patterns, 6..13 cries
            if (look > 5 && (!words || away)) look = 1 + look % 5;
            if (look == last && !say) look = look >= 13 ? 6 : (look == 5 ? 1 : look + 1);
            const char* text = look == 0 ? own[away][said[away] % owns[away]] : kCries[std::max(look - 6, 0)];
            const int   room = std::min(away ? xb : s.guest_x, xb) - 6 - x; // up to the visitors, or to the end of the wall
            for (int t = 1; look == 0 && t < owns[away] && cloth_width(text) + 11 > room; ++t) text = own[away][(said[away] + t) % owns[away]]; // the next one may be shorter
            const int   kind = look == 0 || look > 5 ? 0 : look, w = kind == 0 ? cloth_width(text) + 11 : 22 + static_cast<int>((k >> 16) % 4u) * 6;
            if (w > room) { if (away || s.guest_x >= xb) break; x = s.guest_x + 6; continue; }
            if (say || static_cast<int>(k % 100u) < (away ? 96 : often)) { banner(x, y, w, h, away, kind, text); last = look; since[away] = look == 0 ? 0 : since[away] + 1; said[away] += look == 0; }
            x += w + 6 + static_cast<int>((k >> 20) % 3u) * 5;
        }
    }

    // ---- entrances ---------------------------------------------------------------------
    // Where the crowd comes up from below: a hole of two rows in the middle of a block.
    static constexpr int kMouthW = 26;
    int  mouth_row(int block) const { // the lower of the two rows, or -1
        if (rows < 4) return -1;
        if (two) return (block & 1) ? (rows - upper >= 4 ? upper + 1 : -1) : (upper >= 4 ? 1 : -1);
        return (block & 1) ? -1 : (rows >= 6 ? 2 : 1);
    }
    bool mouth(int row, int n) const { const int m = mouth_row(n / 14), k = n % 14; return m >= 0 && k >= 5 && k <= 7 && (row == m || row == m + 1); }
    void entrance(int x, int y) { // x: its middle, y: the foot of the lower row
        const int h = 2 * Stadium::kRowH, l = x - kMouthW / 2, t = y - h;
        rect(l - 2, t, kMouthW + 4, h, BG_PAR); rect(l - 2, t, kMouthW + 4, 3, BG_PAR_L); rect(l + kMouthW, t + 3, 2, h - 3, BG_PAR_D);
        rect(l, t + 5, kMouthW, h - 5, BG_TUNNEL_D);
        rect(l + 3, t + 8, kMouthW - 6, h - 8, BG_TUNNEL);
        for (int i = 0; i < 3; ++i) { rect(l + 3 - i, y - 6 + 2 * i, kMouthW - 6 + 2 * i, 1, BG_STAIR); rect(l + 3 - i, y - 5 + 2 * i, kMouthW - 6 + 2 * i, 1, BG_STAIR_D); }
        rect(x - 3, t + 3, 6, 2, BG_EXIT);
        for (int i : { l - 2, l + kMouthW + 1 }) rect(i, y - 9, 1, 9, BG_RAIL);
    }

    void parapet(int x, int y, int w, int h) { // the wall before the first row, with a rail on top
        rect(x, y, w, h, BG_PAR);
        rect(x, y, w, 1, BG_RAIL); rect(x, y + 1, w, 1, BG_PAR_D);
        rect(x, y + h - 1, w, 1, BG_PAR_D);
        for (int i = x + 14; i < x + w; i += 28) rect(i, y + 2, 1, h - 3, BG_PAR_D);
    }

    void far_stand() {
        const int l = s.far_l, r = s.far_r, w = r - l;
        const int roof_y = crown + roof_h, wall_y = roof_y + kWall;
        for (int i = rows - 1; i >= 0; --i) {
            const int y = top - i * Stadium::kRowH - (i >= upper ? gap : 0);
            rect(l, y - Stadium::kRowH, w, Stadium::kRowH, BG_STEP);
            rect(l, y - Stadium::kRowH, w, 1, BG_STEP_L);
            rect(l, y - 3, w, 3, BG_STEP_D);
            for (int n = 0, x = l + 8; x < r - 6; x += Stadium::kSeatW, ++n) {
                if (n % 14 == 13) { // an aisle, with a handrail in the middle
                    rect(x - 5, y - Stadium::kRowH, 10, 5, BG_STAIR_L); rect(x - 5, y - Stadium::kRowH + 5, 10, 4, BG_STAIR); rect(x - 5, y - 2, 10, 2, BG_STAIR_D);
                    rect(x - 1, y - 9, 1, 8, BG_STEEL_D); rect(x - 1, y - 10, 1, 2, BG_STEEL_L);
                    continue;
                }
                if (mouth(i, n)) continue;
                const bool guest = x >= s.guest_x;
                seat(x, y - 1, 2, second(i, n / 14, n % 14), guest);
                if (!guest && x > s.guest_x - 16) continue; // nobody sits right beside the visitors
                s.seats.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), 2, static_cast<uint8_t>(i), 0 });
            }
        }
        for (int b = 0; l + 8 + (b * 14 + 7) * Stadium::kSeatW < r - 6; ++b)
            if (const int m = mouth_row(b); m >= 0) entrance(l + 8 + (b * 14 + 6) * Stadium::kSeatW, top - m * Stadium::kRowH - (m >= upper ? gap : 0));
        if (s.guest_x < r) for (int i = 0; i < rows; i += 2) steward(s.guest_x - 11, top - i * Stadium::kRowH - (i >= upper ? gap : 0), 2);
        if (two) { // the front of the upper tier
            const int y = top - upper * Stadium::kRowH - gap;
            parapet(l, y, w, gap);
            banners(y + 1, gap - 2, l, r, 21u);
        }
        parapet(l, top, w, kParapet);
        banners(top + 1, kParapet - 2, l, r, 23u);
        rect(l, top + kParapet, w, 3, BG_GAP);
        if (moat) { rect(l, top + kParapet + 3, w, 5, BG_GAP); rect(l, top + kParapet + 3, w, 1, BG_WALL_L); }
        rect(l, roof_y, w, kWall, BG_WALL);
        rect(l, wall_y - 2, w, 2, BG_WALL_D);
        for (int x = l + 20; x < r; x += 48) rect(x, roof_y, 3, kWall, BG_WALL_L);
        if (p.details & DT_BRICK) for (int y = roof_y; y < wall_y - 2; ++y) for (int x = l; x < r; ++x) if ((y - roof_y) % 4 == 3 || ((x + ((y - roof_y) / 4 & 1) * 4) & 7) == 0) put(x, y, BG_WALL_D);
        if (!two && p.banners >= 2) banners(roof_y + 3, 8, l, r, 22u);
        if (roof_h) {
            rect(l, crown, w, roof_h, BG_ROOF);
            rect(l, crown + roof_h - 3, w, 3, BG_ROOF_D);
            rect(l, crown + roof_h - 5, w, 2, BG_ROOF_L);
            for (int x = l + 8; x < r; x += 16) rect(x, crown, 1, roof_h - 5, BG_ROOF_D);
            if (p.details & DT_SILVER) { rect(l, crown, w, 2, BG_ROOF_L); rect(l, crown + roof_h - 8, w, 1, BG_LIT); }
            if (p.details & DT_TRUSS || f.mark == Mark::Truss) zigzag(l, r, crown + 1, std::min(9, roof_h - 5), 18);
            // Lamps under the edge, and in older stands posts that carry it: they stand in the aisles.
            if (p.roof >= 2) for (int x = l + 13; x + 14 < r; x += 28) { rect(x, crown + roof_h - 2, 14, 3, BG_LAMP_D); for (int i = 0; i < 3; ++i) rect(x + 1 + i * 4, crown + roof_h - 1, 3, 2, BG_LAMP); }
            else for (int x = l + 8 + 13 * Stadium::kSeatW; x < r - 6; x += 14 * Stadium::kSeatW) { const int e = top - 2 * Stadium::kRowH; rect(x + 2, roof_y, 2, e - roof_y, BG_STEEL); rect(x + 4, roof_y, 1, e - roof_y, BG_STEEL_D); }
        } else rect(l, roof_y, w, 1, BG_WALL_L);
        if (l > s.x0 + 30) for (int x : { l - 3, r }) { rect(x, crown, 3, top + kParapet + 3 - crown, BG_WALL_D); rect(x, crown, 1, top + kParapet + 3 - crown, BG_WALL_L); } // open ends
    }
    void steward(int x, int y, int view) { s.stewards.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint8_t>(view), static_cast<uint8_t>(s.stewards.size()), 4 }); }
    void zigzag(int xa, int xb, int y, int h, int step) {
        rect(xa, y, xb - xa, 1, BG_ACC); rect(xa, y + h, xb - xa, 1, BG_ACC);
        for (int x = xa; x + step <= xb; x += step) {
            line_px(x, y + h, x + step / 2, y, [&](int i, int j) { put(i, j, BG_ACC); });
            line_px(x + step / 2, y, x + step, y + h, [&](int i, int j) { put(i, j, BG_ACC); });
        }
    }
    void side_stand(int k) {
        const int inner = k * (hl + s.margin_side + 10 + kLedge), width = side_rows * Stadium::kRowH + (two ? 8 : 0) + 10;
        const int xa = k < 0 ? inner - width : inner, t = s.side_t, b = s.side_b + (open_corners ? 0 : 4);
        auto column = [&](int j) { return inner + k * (j * Stadium::kRowH + 6 + (two && j >= side_rows / 2 ? 8 : 0)); };
        const int  hole = side_rows >= 5 ? 2 : (side_rows >= 4 ? 1 : -1); // entrances take two rows and two seats
        auto entry = [&](int n) { return hole >= 0 && n % 24 >= 11 && n % 24 <= 12; };
        rect(xa, t, width, b - t, BG_STEP);
        for (int j = 0; j < side_rows; ++j) {
            const int x = column(j);
            if (two && j == side_rows / 2) { const int wx = inner + k * (j * Stadium::kRowH + 4) - (k < 0 ? 4 : 0); rect(wx - 2, t, 8, b - t, BG_PAR); rect(k < 0 ? wx + 5 : wx - 2, t, 1, b - t, BG_RAIL); rect(k < 0 ? wx - 2 : wx + 5, t, 1, b - t, BG_PAR_D); }
            rect(x + (k < 0 ? 5 : -6), t, 1, b - t, BG_STEP_L);
            rect(x + (k < 0 ? -6 : 5), t, 1, b - t, BG_STEP_D);
            for (int n = 0, y = t + 16; y < b - 3; y += 12, ++n) {
                const bool guest = k > 0 && y <= s.guest_y, strip = k > 0 && !guest && y <= s.guest_gap;
                if (strip) continue;
                if (n % 12 == 6) { rect(x - 5, y - 9, 10, 9, BG_STAIR); rect(x - 5, y - 9, 10, 2, BG_STAIR_L); rect(x - 5, y - 5, 10, 1, BG_STEEL_D); continue; }
                if (entry(n) && (j == hole || j == hole + 1)) continue;
                seat(x, y, k < 0 ? 0 : 4, f.mark == Mark::Pylons ? k > 0 : second(j, n / 12, n % 12), guest); // Dortmund: the yellow wall is the left one
                s.seats.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint8_t>(k < 0 ? 0 : 4), static_cast<uint8_t>(j), static_cast<uint8_t>(k < 0 ? 2 : 3) });
            }
        }
        if (hole >= 0) for (int y = t + 16 + 11 * 12; y + 12 < b - 3; y += 24 * 12) { // from above: a slab of concrete, dark where it opens to the pitch
            if (k > 0 && y - 10 <= s.guest_gap && y + 14 > s.guest_y) continue;
            const int l = std::min(column(hole), column(hole + 1)) - 5, r = std::max(column(hole), column(hole + 1)) + 5, front = k < 0 ? r - 9 : l;
            rect(l, y - 10, r - l, 23, BG_PAR); rect(l, y - 10, r - l, 2, BG_PAR_L); rect(l, y + 11, r - l, 2, BG_PAR_D);
            rect(front, y - 7, 9, 17, BG_TUNNEL_D); rect(k < 0 ? front + 4 : front, y - 5, 5, 14, BG_TUNNEL);
            rect(k < 0 ? front - 2 : front + 9, y - 1, 2, 5, BG_EXIT);
        }
        // The parapet from above, with the cloth that hangs over it.
        const int px_ = k < 0 ? inner : inner - kLedge;
        rect(px_, t, kLedge, b - t, BG_PAR_L); rect(k < 0 ? px_ : px_ + kLedge - 1, t, 1, b - t, BG_RAIL); rect(k < 0 ? px_ + kLedge - 1 : px_, t, 1, b - t, BG_PAR_D);
        const int often = p.banners >= 2 ? 90 : 55;
        for (int y = t + 6, n = 0; y + 20 < b; ++n) {
            const uint32_t q = hash2(n, k, p.seed ^ 31u);
            const bool     away = k > 0 && y <= s.guest_y;
            const int      h = 22 + static_cast<int>((q >> 8) % 4u) * 6;
            const uint8_t  a = static_cast<uint8_t>(BG_CLOTH0 + (away ? 2 : 0)), c = static_cast<uint8_t>(a + 1);
            const bool     crosses = k > 0 && ((y <= s.guest_y && y + h > s.guest_y) || (y > s.guest_y && y < s.guest_gap));
            if (!crosses && y + h < b - 2 && static_cast<int>(q % 100u) < (away ? 96 : often)) {
                rect(px_ + 1, y, kLedge - 2, h, a);
                if (q & 1024u) rect(px_ + 1, y + h / 3, kLedge - 2, h - 2 * (h / 3), c); else for (int j = 4; j < h - 2; j += 8) rect(px_ + 1, y + j, kLedge - 2, 3, c);
                for (int j = 0; j < h; ++j) fold(k < 0 ? px_ + kLedge - 2 : px_ + 1, y + j);
                rect(px_ + 1, y + h, kLedge - 2, 1, BG_GAP);
            }
            y += h + 5 + static_cast<int>((q >> 14) % 3u) * 4;
        }
        if (k > 0 && s.guest_y > t) { // fences on either side of the empty strip, stewards in it
            for (int y : { s.guest_y + 5, s.guest_gap - 1 }) { rect(xa, y, width - 6, 1, BG_RAIL); rect(xa, y + 3, width - 6, 1, BG_RAIL_D); for (int x = xa; x < xa + width - 6; x += 8) rect(x, y - 1, 1, 6, BG_RAIL); }
            for (int j = 0; j < side_rows; j += 2) steward(column(j), (s.guest_y + s.guest_gap) / 2 + 9, 6);
        }
        const int outer = k < 0 ? xa - 4 : xa + width; // the back wall from above
        rect(outer, t - (open_corners ? 0 : 40), 4, b - t + (open_corners ? 0 : 44), BG_WALL); rect(outer, t, 1, b - t, BG_WALL_L); rect(outer + 3, t, 1, b - t, BG_WALL_D);
        if (open_corners) { rect(xa, t - 3, width, 3, BG_WALL_L); rect(xa, b, width, 5, BG_WALL); rect(xa, b, width, 1, BG_WALL_L); rect(xa, b + 4, width, 1, BG_WALL_D); }
    }
    void near_stand() {
        const int l = s.near_l, r = s.near_r, w = r - l, first = near_y + Stadium::kNearBoardH;
        rect(l, first, w, near_rows * Stadium::kRowH + 4, BG_STEP);
        for (int i = 0; i < near_rows; ++i) {
            const int y = first + 11 + i * Stadium::kRowH;
            rect(l, y - 1, w, 1, BG_STEP_L);
            for (int n = 0, x = l + 8 + (i & 1) * 5; x < r - 6; x += Stadium::kSeatW, ++n) {
                if (n % 16 == 9) { rect(x - 5, y - 10, 10, 10, BG_STAIR); continue; }
                seat(x, y, 6, second(i, n / 16, n % 16));
                s.seats.push_back({ static_cast<int16_t>(x), static_cast<int16_t>(y), 6, static_cast<uint8_t>(i), 1 });
            }
        }
        // Its outer wall, seen from the street.
        const int y = first + near_rows * Stadium::kRowH + 4;
        rect(l, y, w, 17, BG_WALL); rect(l, y, w, 2, BG_ROOF_L); rect(l, y + 2, w, 1, BG_WALL_D); rect(l, y + 16, w, 1, BG_WALL_D);
        for (int x = l + 14, n = 0; x + 12 < r; x += 26, ++n) { if (n % 5 == 2) { rect(x, y + 6, 10, 11, BG_GAP); rect(x, y + 6, 10, 1, BG_WALL_L); } else { rect(x, y + 6, 10, 5, BG_WINDOW); rect(x, y + 6, 10, 1, BG_WALL_D); } }
        if (p.details & DT_BRICK) for (int j = y + 3; j < y + 16; ++j) for (int x = l; x < r; ++x) if (s.at(x, j) == BG_WALL && ((j - y) % 4 == 3 || ((x + ((j - y) / 4 & 1) * 4) & 7) == 0)) put(x, j, BG_WALL_D);
    }

    // ---- what everybody knows this ground by -----------------------------------------------
    void arch(int xa, int xb, int base, int rise, int thick) {
        for (int x = xa; x <= xb; ++x) {
            const float u = 2.0f * static_cast<float>(x - xa) / static_cast<float>(xb - xa) - 1.0f;
            const int   y = base - iround(static_cast<float>(rise) * (1.0f - u * u)), steep = 1 + iround(std::fabs(u) * static_cast<float>(rise) * 4.0f / static_cast<float>(xb - xa));
            rect(x, y, 1, thick + steep, BG_ACC); put(x, y, BG_ACC_L); put(x, y + thick + steep, BG_ACC_D);
        }
    }
    void landmark() {
        const int l = s.far_l, r = s.far_r, w = r - l, h = std::max(roof_h, 8), eave = crown + h;
        switch (f.mark) {
            case Mark::Arch: arch(-hl * 7 / 10, hl * 7 / 10, crown + 4, 48, 3); break;
            case Mark::Arches:
                arch(l + 20, r - 20, crown + 6, 34, 3);
                for (int k : { -1, 1 }) { const int x = k * (r - 26); for (int j = 0; j < 40; ++j) rect(x - k * j / 5, crown + 6 - 30 + j, 3, 1, BG_ACC); }
                break;
            case Mark::Towers:
                zigzag(l, r, crown + 1, 9, 22);
                for (int k : { -1, 1 }) {
                    const int x = k * (r - 34);
                    for (int i = -13; i <= 13; ++i) rect(x + i, crown - 26, 1, eave + 14 - crown + 26, i < -6 ? BG_ROOF_L : (i > 6 ? BG_ROOF_D : BG_ROOF));
                    for (int y = crown - 22; y < eave + 12; y += 6) for (int i = -13; i <= 13; ++i) put(x + i, y + (i + 13) / 9, BG_WALL_D); // the spiral ramp
                    rect(x - 14, crown - 28, 29, 3, BG_ACC);
                }
                break;
            case Mark::Pylons:
                for (int i = 0; i < 4; ++i) { const int x = l + w * (1 + 2 * i) / 8; rect(x - 3, crown - 28, 7, h + 26, BG_ACC); rect(x - 3, crown - 28, 2, h + 26, BG_ACC_L); rect(x + 3, crown - 28, 1, h + 26, BG_ACC_D); line_px(x, crown - 28, x - 44, crown + 2, [&](int a, int b) { put(a, b, BG_ACC); }); line_px(x, crown - 28, x + 44, crown + 2, [&](int a, int b) { put(a, b, BG_ACC); }); }
                break;
            case Mark::Masts:
                for (int i = 0; i < (p.iconic == 27 ? 2 : 6); ++i) { const int n = p.iconic == 27 ? 2 : 6, x = l + w * (1 + 2 * i) / (2 * n); rect(x - 1, crown - 27, 3, h + 20, BG_ACC); put(x - 1, crown - 28, BG_ACC_L); for (int d : { -36, -18, 18, 36 }) line_px(x, crown - 26, x + d, crown + 2, [&](int a, int b) { put(a, b, BG_ACC_D); }); }
                break;
            case Mark::Cushion: // diamonds of light in the colour of the home side
                rect(l, crown - 6, w, 8, BG_ACC); rect(l, crown - 7, w, 1, BG_ACC_L);
                for (int x = l; x < r; x += 12) { line_px(x, crown - 6, x + 6, crown + 1, [&](int a, int b) { put(a, b, BG_ACC_L); }); line_px(x + 6, crown + 1, x + 12, crown - 6, [&](int a, int b) { put(a, b, BG_ACC_D); }); }
                break;
            case Mark::Boxes: // a flat wall of boxes instead of a terrace roof
                rect(l, crown - 4, w, h + 4, BG_WALL);
                for (int y = crown - 1; y + 6 < eave; y += 8) for (int x = l + 6; x + 9 < r; x += 13) rect(x, y, 9, 5, BG_WINDOW);
                rect(l, eave - 2, w, 2, BG_ACC);
                break;
            case Mark::Gate: rect(l + 8, crown, 44, h + kWall, BG_WALL_D); rect(l + 4, crown - 8, 8, h + kWall + 8, BG_ACC); rect(l + 48, crown - 8, 8, h + kWall + 8, BG_ACC); rect(l, crown, w, 2, BG_ROOF_L); break;
            case Mark::Cables: rect(l, crown, w, 2, BG_ACC_L); for (int x = l + 6; x < r; x += 9) rect(x, crown, 1, h - 4, BG_ACC); rect(l, eave - 6, w, 1, BG_ACC_L); break;
            case Mark::Fins: for (int x = l + 5; x < r; x += 11) { rect(x, crown - 5, 3, h + 3, BG_ACC); rect(x + 2, crown - 5, 1, h + 3, BG_ACC_D); } break;
            case Mark::Rim: rect(l, crown - 2, w, 4, BG_ACC); rect(l, crown - 3, w, 1, BG_ACC_L); rect(l, crown + 2, w, 1, BG_ACC_D); break;
            case Mark::Louvres: for (int y = crown - 3; y < eave - 6; y += 4) { rect(l, y, w, 2, BG_ACC_L); rect(l, y + 2, w, 1, BG_ACC_D); } break;
            case Mark::Wave:
                for (int x = l; x < r; ++x) { const int d = iround((p.iconic == 28 ? 9.0f : 6.0f) * (0.5f + 0.5f * std::sin(static_cast<float>(x - l) * kTau * 3.0f / static_cast<float>(w)))); rect(x, crown - d, 1, d + 3, BG_ROOF); put(x, crown - d, BG_ACC_L); put(x, crown - d + 1, BG_ACC); }
                break;
            default: break;
        }
    }
};

inline void Stadium::build(float length_m, float width_m, const GroundPlan& p) {
    length = length_m;
    width  = width_m;
    plan   = p;
    rows   = p.rows;
    hl     = iround(length * 0.5f * kPxX);
    hw     = iround(width * 0.5f * kPxY);
    GroundPainter{ *this, plan }.paint();
}

// -----------------------------------------------------------------------------
// The colours that go with it.
// -----------------------------------------------------------------------------
inline void dress_ground(std::array<Rgb, 256>& c, const Px25Ground& g, bool snow) {
    const Famous& f = famous(g.iconic);
    auto set3 = [&](int l, int b, int d, Rgb base, float up = 0.20f, float down = 0.74f) {
        c[static_cast<size_t>(l)] = mix(base, hex(0xFFF6E4), up); c[static_cast<size_t>(b)] = base; c[static_cast<size_t>(d)] = mul(base, down);
    };
    // Grass: the regional tint of HD 2D++ and the standard of the groundsman.
    if (!snow) {
        const Rgb   tint{ static_cast<float>(g.turf_r) * 0.0055f, static_cast<float>(g.turf_g) * 0.0055f, static_cast<float>(g.turf_b) * 0.0055f };
        const Rgb   tired = g.quality == 2 ? hex(0x97995E) : hex(0x66734E);
        const float k = g.quality == 1 ? 0.05f : (g.quality == 2 ? 0.22f : (g.quality >= 3 ? 0.30f : 0.0f));
        const Rgb   lawn = c[BG_GRASS_A];
        auto same = [](Rgb p, Rgb q) { return p.r == q.r && p.g == q.g && p.b == q.b; };
        const bool  dry = same(c[BG_PUDDLE_A], lawn); // where no water stands the hollows are grass like everything round them
        for (int i = BG_GRASS_A; i <= BG_ROUGH_D; ++i) {
            Rgb& x = c[static_cast<size_t>(i)];
            x = mix(x, tired, k);
            x = { sat(x.r + tint.r), sat(x.g + tint.g), sat(x.b + tint.b) };
        }
        if (dry) { c[BG_PUDDLE_A] = c[BG_PUDDLE_RIM_A] = c[BG_GRASS_A]; c[BG_PUDDLE_B] = c[BG_PUDDLE_RIM_B] = c[BG_GRASS_B]; }
        const float bare = g.quality == 2 ? 0.30f : (g.quality >= 3 ? 0.48f : (g.quality == 1 ? 0.10f : 0.0f));
        for (int i : { BG_WEAR1_A, BG_WEAR1_B, BG_WEAR2_A, BG_WEAR2_B }) c[static_cast<size_t>(i)] = mix(c[static_cast<size_t>(i)], hex(0x98885A), i >= BG_WEAR2_A ? bare : bare * 0.6f);
    }
    // What lies round the pitch.
    Rgb pave = hex(0xBFA27E);
    if (g.surface == 7) pave = hex(0xC9B99A); else if (g.surface == 8) pave = hex(0x7D8B9C);
    else if (g.apron == 1) pave = hex(0xAE8F68); else if (g.apron == 2) pave = hex(0xA9A6A0); else if (g.apron == 3) pave = hex(0x55704A);
    if (snow) pave = mix(pave, hex(0xEEF2F4), 0.62f);
    set3(BG_PAVE_L, BG_PAVE, BG_PAVE_D, pave, 0.12f, 0.88f);
    const bool blue = g.apron == 5;
    c[BG_TRACK] = blue ? hex(0x4F74A3) : hex(0xAE5F47); c[BG_TRACK_D] = mul(c[BG_TRACK], 0.93f); c[BG_LANE] = mix(c[BG_TRACK], hex(0xFFFFFF), 0.52f);
    c[BG_RAIL] = hex(0xEDE8DC); c[BG_RAIL_D] = hex(0xA9A49C);
    // Building materials.
    Rgb wall = hex(0x6E6467), step = hex(0x827B77), roof = hex(0x7F7A7F);
    if (g.details & DT_SANDSTONE) { wall = hex(0xA8936F); step = hex(0x9A8C74); roof = hex(0xA89A80); }
    else if (g.details & DT_BRICK) { wall = hex(0x96513F); step = hex(0x837974); roof = hex(0x5F5A62); }
    else if (g.details & DT_SILVER) { wall = hex(0x6A7482); step = hex(0x7C828B); roof = hex(0xA9B3BD); }
    if (g.details & DT_SILVER) roof = hex(0xA9B3BD);
    if (g.iconic) roof = tame(hex(f.roof));
    if (snow) roof = mix(roof, hex(0xEEF2F4), 0.62f);
    set3(BG_WALL_L, BG_WALL, BG_WALL_D, wall, 0.22f, 0.70f);
    set3(BG_STEP_L, BG_STEP, BG_STEP_D, step, 0.20f, 0.79f);
    set3(BG_ROOF_L, BG_ROOF, BG_ROOF_D, roof, 0.38f, 0.76f);
    const Rgb home = tame(hex(g.home_primary)), home2 = tame(hex(g.home_secondary)), away = tame(hex(g.away_primary)), away2 = tame(hex(g.away_secondary));
    auto quiet = [](Rgb x) { return mix(x, hex(0x8C8480), 0.38f); }; // seats never compete with the players
    set3(BG_SEAT_L, BG_SEAT, BG_SEAT_D, quiet(g.iconic ? tame(hex(f.seats)) : home), 0.22f, 0.72f);
    set3(BG_SEAT2_L, BG_SEAT2, BG_SEAT2_D, quiet(g.iconic ? tame(hex(f.seats2)) : home2), 0.22f, 0.72f);
    // Banners carry the colours of the clubs, a shade livelier than the seats and quieter than the shirts.
    const Rgb cloth[4] = { mix(home, hex(0x6E6467), 0.20f), mix(home2, hex(0x6E6467), 0.16f), mix(away, hex(0x6E6467), 0.20f), mix(away2, hex(0x6E6467), 0.16f) };
    for (size_t i = 0; i < 4; ++i) { c[BG_CLOTH0 + i] = cloth[i]; c[BG_FOLD0 + i] = mul(cloth[i], 0.80f); }
    set3(BG_PAR_L, BG_PAR, BG_PAR_D, mix(wall, hex(0xA39C95), 0.52f), 0.26f, 0.72f);
    set3(BG_ACC_L, BG_ACC, BG_ACC_D, f.mark == Mark::Cushion ? home : (g.iconic ? tame(hex(f.accent)) : hex(0xB9BDC2)), 0.34f, 0.72f);
    // The neighbourhood: grass at small grounds, asphalt round the big ones; always quieter than the pitch.
    const Rgb out = g.tier >= 2 ? hex(0x6F6C74) : ((g.details & DT_SANDSTONE) ? hex(0x9A8B62) : hex(0x5B7646));
    set3(BG_OUT_L, BG_OUT, BG_OUT_D, snow ? mix(out, hex(0xE9EEF0), 0.72f) : out, 0.08f, 0.86f);
    c[BG_ROAD] = hex(0x59565F); c[BG_ROAD_L] = hex(0xA8A299); c[BG_ROAD_D] = hex(0x413E48);
    const Rgb leaf = (g.details & DT_SANDSTONE) ? hex(0x6E7F45) : hex(0x587A41), pine = (g.details & DT_CYPRESS) ? hex(0x3F5F3C) : hex(0x3E6148);
    set3(BG_TREE_L, BG_TREE, BG_TREE_D, snow ? mix(leaf, hex(0xE9EEF0), 0.55f) : leaf, 0.20f, 0.70f);
    set3(BG_PINE_L, BG_PINE, BG_PINE_D, snow ? mix(pine, hex(0xE9EEF0), 0.45f) : pine, 0.18f, 0.72f);
    c[BG_TRUNK] = hex(0x5C4634);
    static constexpr uint32_t cars[4] = { 0xA8483C, 0xC9C3B6, 0x4C6A8C, 0x5F6B52 };
    for (int i = 0; i < 4; ++i) c[static_cast<size_t>(BG_CAR0 + i)] = hex(cars[i]);
    c[BG_WINDOW] = hex(0x8FA9B8); c[BG_LIT] = hex(0xF6E7B4);
}

} // namespace px
