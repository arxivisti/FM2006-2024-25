// =============================================================================
// match_info.h - the video referee and the statistics, in pixels.
//
// Every number, line and decision comes from HD 2D++ through the second channel;
// its keys (F6, Shift+F6, F7, F8, Alt+F6) choose what is shown here as well. What
// lies on the grass is chalk: one picture under the players, repainted only when
// something changed. The panels keep the places HD 2D++ gives them, because that
// is where the game takes a click.
// CC0-1.0.
// =============================================================================
#pragma once

#include "extra.h"
#include "hud.h"
#include "stadium.h"

namespace px {

inline constexpr uint16_t ROW_WARM = 100, ROW_CHALK = 124, ROW_BENCH = 192; // the first of them only while no sheet of sprites is shown

enum Ck : uint8_t {
    CK_NONE, CK_HEAT0, CK_HEAT_LAST = CK_HEAT0 + 7, CK_HOME, CK_HOME_S, CK_HOME_T, CK_AWAY, CK_AWAY_S, CK_AWAY_T,
    CK_WHITE, CK_DARK, CK_GOAL, CK_SAVED, CK_MISSED, CK_LINE_D, CK_LINE_A, CK_PLATE, CK_KIT_H, CK_KIT_A, CK_COUNT
};
inline constexpr uint32_t kSideHome = 0xDD9A62, kSideAway = 0x74B2E4; // the two tones HD 2D++ tells the sides apart with

inline Palette chalk_palette(uint32_t home, uint32_t away) {
    Palette p{};
    static constexpr uint32_t heat[8] = { 0x4E8E9E, 0x5FA07F, 0x93B45F, 0xD8C658, 0xE5A748, 0xDF7F3E, 0xCF5636, 0xB03530 };
    for (int i = 0; i < 8; ++i) p[static_cast<size_t>(CK_HEAT0 + i)] = rgba8(hex(heat[i]), 0.26f + 0.05f * static_cast<float>(i));
    auto put = [&](Ck ix, Rgb c, float a) { p[ix] = rgba8(c, a); };
    put(CK_HOME, hex(kSideHome), 0.95f); put(CK_HOME_S, hex(kSideHome), 0.62f); put(CK_HOME_T, hex(kSideHome), 0.32f);
    put(CK_AWAY, hex(kSideAway), 0.95f); put(CK_AWAY_S, hex(kSideAway), 0.62f); put(CK_AWAY_T, hex(kSideAway), 0.32f);
    put(CK_WHITE, hex(0xF6F0E0), 0.96f); put(CK_DARK, hex(0x241C28), 0.72f); put(CK_PLATE, hex(0x2A2430), 0.80f);
    put(CK_GOAL, hex(0x5FBF72), 0.94f); put(CK_SAVED, hex(0xF0C44A), 0.90f); put(CK_MISSED, hex(0xB4B6BA), 0.74f);
    put(CK_LINE_D, hex(0x4C9BE0), 0.96f); put(CK_LINE_A, hex(0xE4574E), 0.96f);
    put(CK_KIT_H, tame(hex(home)), 1.0f); put(CK_KIT_A, tame(hex(away)), 1.0f);
    return p;
}

// ---- on the grass -------------------------------------------------------------------
class Chalk {
public:
    static constexpr int kMaxW = 1000, kMaxH = 520;
    AtlasRect place;

    void make_room() { img_.px.reserve(static_cast<size_t>(kMaxW * kMaxH)); }
    void forget() { key_ = 1; empty_ = true; }
    bool empty() const { return empty_; }
    const Image8& image() const { return img_; }

    // True when the picture has to be sent to the card again.
    bool paint(const Px25Extra& e, const Stadium& st) {
        const Px25Stats& s = e.stats;
        uint64_t k = 1469598103934665603ull;
        auto mix_in = [&](const void* p, size_t n) { for (size_t i = 0; i < n; ++i) k = (k ^ static_cast<const uint8_t*>(p)[i]) * 1099511628211ull; };
        const uint8_t view = e.has_stats ? s.view : uint8_t{ 0 };
        mix_in(&view, 1); mix_in(&e.russian, 1); mix_in(&st.hl, 4); mix_in(&st.hw, 4);
        if (view == 1) mix_in(s.shot, sizeof(Px25Shot) * s.shot_count);
        if (view == 2) mix_in(&s.heat_version, 4);
        if (view == 3) { mix_in(s.node, sizeof(Px25Node) * s.node_count); mix_in(s.edge, sizeof(Px25Edge) * s.edge_count); mix_in(&s.net_side, 1); }
        if (e.has_stats) {
            mix_in(&s.shape, 1);
            if (s.shape) for (int i = 0; i < 2; ++i) for (int j = 0; j < 3; ++j) { const int x = iround(s.line_x[i][j] * kPxX); mix_in(&x, 4); }
            for (const Px25Trail& t : s.trail) { const uint8_t q = static_cast<uint8_t>(t.strength / 64); if (q) { mix_in(&t, 16); mix_in(&q, 1); } }
        }
        if (e.var.lines) mix_in(&e.var.defender_x, 16);
        if (k == key_) return false;
        key_ = k;

        const int w = std::min(2 * st.hl, kMaxW), h = std::min(2 * st.hw, kMaxH);
        img_.wipe(w, h);
        cx_ = w / 2; cy_ = h / 2;
        if (view == 2) heat(s);
        if (e.has_stats) for (const Px25Trail& t : s.trail) if (t.strength >= 64) line(t.x0, t.y0, t.x1, t.y1, t.forward ? 2 : 1, side_ink(t.side, t.strength / 64));
        if (e.has_stats && s.shape) tactical(e, st);
        if (view == 3) network(s);
        if (view == 1) shots(s);
        if (e.var.lines) offside(e);
        empty_ = true;
        for (uint8_t v : img_.px) if (v) { empty_ = false; break; }
        return true;
    }

private:
    int  ax(float x) const { return cx_ + iround(x * kPxX); }
    int  ay(float y) const { return cy_ + iround(y * kPxY); }
    static uint8_t side_ink(uint8_t side, int strength) {
        const int base = side ? CK_AWAY : CK_HOME;
        return static_cast<uint8_t>(base + (strength >= 3 ? 0 : (strength == 2 ? 1 : 2)));
    }
    void line(float x0, float y0, float x1, float y1, int thick, uint8_t ink) {
        line_px(ax(x0), ay(y0), ax(x1), ay(y1), [&](int x, int y) { img_.fill_rect(x - thick / 2, y - thick / 2, thick, thick, ink); });
    }
    void disc(int x, int y, int r, uint8_t fill, uint8_t ring) {
        for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) {
            const int d = i * i + j * j;
            if (d <= r * r + r) img_.set(x + i, y + j, d > (r - 1) * (r - 1) + r - 1 ? ring : fill);
        }
    }
    void label(const Line& t, int x, int y, uint8_t edge) { // centred on x
        const int w = text_width(t.c_str()) + 8, l = clampv(x - w / 2, 1, std::max(1, img_.w - w - 1)), top = clampv(y, 1, std::max(1, img_.h - 13));
        img_.fill_rect(l, top, w, 11, CK_PLATE);
        img_.fill_rect(l, top, 2, 11, edge);
        stamp_text(img_, t.c_str(), l + 5, top + 2, CK_WHITE);
    }

    void heat(const Px25Stats& s) { // tiles of eight by six pixels, dithered between eight tones
        for (int ty = 0; ty * 6 < img_.h; ++ty) for (int tx = 0; tx * 8 < img_.w; ++tx) {
            const int   hx = clampv((tx * 8 + 4) * PX25_HEAT_W / img_.w, 0, PX25_HEAT_W - 1), hy = clampv((ty * 6 + 3) * PX25_HEAT_H / img_.h, 0, PX25_HEAT_H - 1);
            const float a = static_cast<float>(s.heat[hy * PX25_HEAT_W + hx]) / 255.0f; // the opacity HD 2D++ gives it: 0.12 + 0.62 v^0.78
            if (a <= 0.16f) continue;
            const float v = std::pow(clampv((a - 0.12f) / 0.62f, 0.0f, 1.0f), 1.282f);
            const int   level = clampv(ifloor(v * 8.0f - 0.5f + bayer4(tx, ty)), 0, 7);
            img_.fill_rect(tx * 8, ty * 6, 8, 6, static_cast<uint8_t>(CK_HEAT0 + level));
        }
    }
    void tactical(const Px25Extra& e, const Stadium& st) {
        const Px25Stats& s = e.stats;
        for (int side = 0; side < 2; ++side) {
            if (!s.line_valid[side]) continue;
            const uint8_t ink = side ? CK_AWAY : CK_HOME;
            for (int i = 0; i < 3; ++i) {
                const int x = ax(s.line_x[side][i]), w = i == 1 ? 1 : 2;
                for (int y = 3; y < img_.h - 3; y += 11) img_.fill_rect(x, y, w, 7, ink);
            }
            char t[48];
            std::snprintf(t, sizeof(t), e.russian ? "%s %.1f м" : "%s %.1f m", e.russian ? (side ? "Гости" : "Хозяева") : (side ? "Away" : "Home"), static_cast<double>(s.length_m[side]));
            label(pixel_text(t), ax(s.line_x[side][1]), side ? 2 * st.hw - 22 : 9, ink);
        }
    }
    void shots(const Px25Stats& s) { // the larger the ring, the better the chance
        for (int i = 0; i < s.shot_count; ++i) {
            const Px25Shot& t = s.shot[i];
            const int       r = 3 + iround(std::sqrt(static_cast<float>(t.xg) * 0.01f) * 6.0f), x = ax(t.x), y = ay(t.y);
            disc(x, y, r, t.outcome == 1 ? CK_GOAL : (t.outcome == 2 ? CK_SAVED : CK_MISSED), t.side ? CK_DARK : CK_WHITE);
            if (t.outcome == 1) img_.fill_rect(x - 1, y - 1, 3, 3, CK_WHITE);
        }
    }
    void network(const Px25Stats& s) {
        const uint8_t strong = s.net_side ? CK_AWAY : CK_HOME;
        for (int i = 0; i < s.edge_count; ++i) {
            const Px25Edge& g = s.edge[i];
            const Px25Node &a = s.node[g.a], &b = s.node[g.b];
            line(a.x, a.y, b.x, b.y, g.passes >= 12 ? 3 : (g.passes >= 6 ? 2 : 1), static_cast<uint8_t>(strong + (g.passes >= 9 ? 0 : (g.passes >= 5 ? 1 : 2))));
        }
        for (int i = 0; i < s.node_count; ++i) {
            const Px25Node&   n = s.node[i];
            const int         x = ax(n.x), y = ay(n.y), r = clampv(n.size * 6 / 100, 6, 10);
            const Line name = fitting(pixel_text(n.name), 70), num = decimal(n.number);
            disc(x, y, r, s.net_side ? CK_KIT_A : CK_KIT_H, CK_WHITE);
            stamp_text(img_, num.c_str(), x - text_width(num.c_str()) / 2 + 1, y - 2, CK_DARK);
            stamp_text(img_, num.c_str(), x - text_width(num.c_str()) / 2, y - 3, CK_WHITE);
            stamp_text(img_, name.c_str(), x - text_width(name.c_str()) / 2 + 1, y + r + 3, CK_DARK);
            stamp_text(img_, name.c_str(), x - text_width(name.c_str()) / 2, y + r + 2, CK_WHITE);
        }
    }
    void offside(const Px25Extra& e) {
        const Px25Var& v = e.var;
        img_.fill_rect(ax(v.defender_x) - 1, 0, 2, img_.h, CK_LINE_D);
        for (int y = 0; y < img_.h; y += 9) img_.fill_rect(ax(v.attacker_x) - 1, y, 2, 6, CK_LINE_A);
        char t[64];
        std::snprintf(t, sizeof(t), e.russian ? (v.offside ? "Офсайд %d см" : "Нет офсайда %d см") : (v.offside ? "Offside %d cm" : "Onside %d cm"), std::abs(v.margin_cm));
        label(pixel_text(t), ax(v.attacker_x), ay(v.attacker_y) - 44, v.offside ? CK_LINE_A : CK_GOAL);
    }

    Image8   img_;
    int      cx_ = 0, cy_ = 0;
    uint64_t key_ = 1;
    bool     empty_ = true;
};

// ---- on the glass ----------------------------------------------------------------------
// Coordinates are screen pixels; z is the size of one pixel of the lettering.
class InfoPanels {
public:
    const Hud* hud = nullptr;
    static constexpr int kW = 134; // of the statistics, in pixels of the lettering

    static uint32_t ink(uint32_t rrggbb, float a = 1.0f) { return rgba8(hex(rrggbb), a); }

    void plate(Painter& p, int x, int y, int w, int h, int z, uint32_t face = 0x2A2430, float a = 0.90f) const {
        p.fill(x + z, y + z, w, h, 0x40000000u);
        p.fill(x - z, y, w + 2 * z, h, ink(0x15101A, a));
        p.fill(x, y - z, w, h + 2 * z, ink(0x15101A, a));
        p.fill(x, y, w, h, ink(face, a));
        p.fill(x, y, w, z, ink(0x4B4254, a));
    }
    void right_text(Painter& p, const Line& s, int right, int y, int z, uint32_t color) const { hud->text(p, s.c_str(), right - text_width(s.c_str()) * z, y, z, color); }

    // The small button that folds the statistics away and brings them back, like the Tab key.
    // It stands on the left of the line above the numbers, where HD 2D++ has nothing to click.
    static constexpr int kKeyOnly = 31;
    static Px25Box fold_box(bool open, int top, int z, int shut = kKeyOnly) {
        return open ? Px25Box{ static_cast<int16_t>(10 + 5 * z), static_cast<int16_t>(top + 12 * z), static_cast<int16_t>(kKeyOnly * z), static_cast<int16_t>(9 * z) }
                    : Px25Box{ 10, static_cast<int16_t>(top), static_cast<int16_t>(shut * z), static_cast<int16_t>(11 * z) };
    }
    static Line title(bool ru) { return pixel_text(ru ? "МАТЧ" : "STATS"); }
    // Folded away it says what it will bring back, and names the key as well where there is room:
    // the button of HD 2D++ underneath still takes the clicks that fall on it.
    static int shut_width(bool ru, int z, int room) {
        const int name = 11 + text_width(title(ru).c_str()) + 3, both = name + 4 + text_width("TAB");
        return both * z <= room ? both : (name * z <= room ? name : kKeyOnly);
    }
    void fold(Painter& p, bool open, int top, float a, int z, int shut = kKeyOnly, bool ru = false) const {
        const Px25Box b = fold_box(open, top, z, shut);
        const int     y = b.y + (b.h - 7 * z) / 2;
        if (!open) p.fill(b.x - z, b.y - z, b.w + 2 * z, b.h + 2 * z, ink(0x15101A, a));
        p.fill(b.x, b.y, b.w, b.h, ink(open ? 0x3E3548 : 0x2A2430, a));
        p.fill(b.x, b.y, b.w, z, ink(0x5E5368, a));
        for (int i = 0; i < 3; ++i) // which way it goes
            if (open) p.fill(b.x + (3 + i) * z, y + (4 - i) * z, (5 - 2 * i) * z, z, ink(0xF2C255, a));
            else      p.fill(b.x + (3 + i) * z, y + (2 + i) * z, (5 - 2 * i) * z, z, ink(0xF2C255, a));
        if (open || shut == kKeyOnly) { hud->text(p, "TAB", b.x + 11 * z, y, z, ink(0xF4ECD9, a), false); return; }
        const Line name = title(ru);
        hud->text(p, name.c_str(), b.x + 11 * z, y, z, ink(0xF4ECD9, a), false);
        if (shut > 11 + text_width(name.c_str()) + 3) hud->text(p, "TAB", b.x + b.w - (text_width("TAB") + 3) * z, y, z, ink(0xA79C90, a), false);
    }

    // The numbers of the match, top left, where HD 2D++ has them.
    // What the shots were worth. While a highlight is shown again the game has nothing to say about it: then
    // the shots themselves are added up, and if there is none either, there is no number to show.
    static bool worth(const Px25Stats& s, bool replay, float (&xg)[2]) {
        xg[0] = s.xg[0]; xg[1] = s.xg[1];
        if (!(xg[0] >= 0.0f && xg[1] >= 0.0f && xg[0] < 50.0f && xg[1] < 50.0f)) xg[0] = xg[1] = 0.0f; // not a number, or none that can be
        if (xg[0] + xg[1] > 0.0f) return true;
        for (int i = 0; i < s.shot_count && i < static_cast<int>(sizeof(s.shot) / sizeof(s.shot[0])); ++i) xg[s.shot[i].side ? 1 : 0] += static_cast<float>(s.shot[i].xg) * 0.01f;
        return xg[0] + xg[1] > 0.0f || (!replay && s.shots[0] + s.shots[1] == 0); // before the first shot it is nought indeed
    }
    void statistics(Painter& p, const Px25Extra& e, int z, int top = 10, bool replay = false, bool free_top = false) const { // free_top: our own scoreboard is where the game has its button
        const Px25Stats& s  = e.stats;
        const bool       ru = e.russian != 0;
        const int        W = kW, row = 10, x = 10, y = top;
        float            xg[2];
        const bool       valued = worth(s, replay, xg), with_time = s.view == 1 && valued, breaks = s.breaks_max > 0, changes = s.subs_max > 0;
        const int        lines = 5 + (valued ? 1 : 0) + (changes ? 1 : 0) + (breaks ? 1 : 0), H = 14 + 9 + lines * row + 34 + (with_time ? 36 : 0) + 12;
        plate(p, x, y, W * z, H * z, z);
        auto T = [&](const char* en, const char* rus) { return pixel_text(ru ? rus : en); };
        int  at = y + 3 * z;
        hud->text(p, title(ru).c_str(), x + 5 * z, at, z, ink(0xF2C255));
        at += 11 * z;
        const int c1 = x + 90 * z, c2 = x + (W - 5) * z; // the wider of the two headings has to fit between them, with air
        right_text(p, T("HOME", "ДОМА"), c1, at, z, ink(kSideHome));
        right_text(p, T("AWAY", "ГОСТИ"), c2, at, z, ink(kSideAway));
        fold(p, true, top, 1.0f, z);
        at += 9 * z;
        int  n = 0;
        char a[24], b[24];
        auto pair = [&](const Line& name) {
            if (n++ & 1) p.fill(x, at - z, W * z, row * z, 0x10FFFFFFu);
            hud->text(p, fitting(name, 60).c_str(), x + 5 * z, at, z, ink(0xCFC6B8), false);
            right_text(p, a, c1, at, z, ink(0xF4ECD9)); right_text(p, b, c2, at, z, ink(0xF4ECD9));
            at += row * z;
        };
        auto number = [&](const char* f, double u, double v) { std::snprintf(a, sizeof(a), f, u); std::snprintf(b, sizeof(b), f, v); };
        if (valued) { number("%.2f", xg[0], xg[1]);                   pair(T("XG", "ОЖ.ГОЛЫ")); }
        number("%.0f", s.shots[0], s.shots[1]);                       pair(T("SHOTS", "УДАРЫ"));
        number("%.0f", s.on_target[0], s.on_target[1]);               pair(T("ON TARGET", "В СТВОР"));
        number("%.0f%%", s.possession[0], s.possession[1]);           pair(T("POSSESSION", "ВЛАДЕНИЕ"));
        number("%.0f%%", s.territory, 100.0 - s.territory);           pair(T("TERRITORY", "ТЕРРИТОР."));
        for (int i = 0; i < 2; ++i) { char* o = i ? b : a; if (s.pressing[i] < 0.0f) std::snprintf(o, 24, "-"); else std::snprintf(o, 24, "%.1f", std::min(99.9, static_cast<double>(s.pressing[i]))); }
        pair(T("PRESSING", "ПРЕССИНГ"));
        auto sub_pair = [&](const Line& name, int used_h, int used_a, int most) {
            if (n++ & 1) p.fill(x, at - z, W * z, row * z, 0x10FFFFFFu);
            hud->text(p, fitting(name, 60).c_str(), x + 5 * z, at, z, ink(0xCFC6B8), false);
            right_text(p, decimal(used_h) + "/" + decimal(most), c1, at, z, ink(used_h >= most ? 0xE58A4A : 0xF4ECD9));
            right_text(p, decimal(used_a) + "/" + decimal(most), c2, at, z, ink(used_a >= most ? 0xE58A4A : 0xF4ECD9));
            at += row * z;
        };
        if (changes) sub_pair(T("SUBS", "ЗАМЕНЫ"), s.subs, s.subs_away, s.subs_max);
        if (breaks) sub_pair(T("SUB BREAKS", "ПАУЗЫ ЗАМЕН"), s.breaks, s.breaks_away, s.breaks_max);
        // Who was on top, minute by minute: the home side above the line.
        hud->text(p, T("MOMENTUM", "ДАВЛЕНИЕ").c_str(), x + 5 * z, at + 2 * z, z, ink(0xB9A98F));
        at += 11 * z;
        const int mid = at + 10 * z, bars = W - 10, count = std::max<int>(s.momentum_count, 1);
        p.fill(x + 5 * z, mid, bars * z, z, 0x30FFFFFFu);
        for (int i = 0; i < bars; ++i) {
            const int m = i * count / bars;
            if (m >= s.momentum_count) break;
            const int v = s.momentum[m], h = std::abs(v) * 10 / 100;
            if (h) p.fill(x + (5 + i) * z, v > 0 ? mid - h * z : mid + z, z, h * z, ink(v > 0 ? kSideHome : kSideAway));
        }
        at += 23 * z;
        if (with_time) { // expected goals, one step per shot
            hud->text(p, T("XG BY MINUTE", "ОЖ.ГОЛЫ ПО МИН.").c_str(), x + 5 * z, at, z, ink(0xB9A98F));
            at += 10 * z;
            const int   base = at + 22 * z, last = std::max<int>(90, s.minute);
            float all[2] = {};
            for (int i = 0; i < s.shot_count; ++i) all[s.shot[i].side ? 1 : 0] += static_cast<float>(s.shot[i].xg) * 0.01f;
            const float most = std::max(1.5f, std::max(all[0], all[1])) * 1.05f;
            p.fill(x + 5 * z, base, bars * z, z, 0x30FFFFFFu);
            for (int side = 0; side < 2; ++side) {
                float sum = 0.0f;
                int   px_ = 0;
                auto level = [&](float v) { return iround(v / most * 21.0f); };
                for (int i = 0; i <= s.shot_count; ++i) {
                    const bool end = i == s.shot_count;
                    if (!end && (s.shot[i].side ? 1 : 0) != side) continue;
                    const int  nx = clampv((end ? std::max<int>(s.minute, 0) : s.shot[i].minute) * bars / last, px_, bars);
                    p.fill(x + (5 + px_) * z, base - level(sum) * z, std::max(1, nx - px_) * z, z, ink(side ? kSideAway : kSideHome));
                    if (end) break;
                    const int from = level(sum);
                    sum += static_cast<float>(s.shot[i].xg) * 0.01f;
                    p.fill(x + (5 + nx) * z, base - level(sum) * z, z, (level(sum) - from + 1) * z, ink(side ? kSideAway : kSideHome));
                    if (s.shot[i].outcome == 1) p.fill(x + (4 + nx) * z, base - (level(sum) + 1) * z, 3 * z, 3 * z, ink(0x5FBF72));
                    px_ = nx;
                }
            }
            at += 26 * z;
        }
        static const char* const en[4] = { "PITCH: CLEAR", "PITCH: SHOTS", "PITCH: HEAT", "PITCH: PASSES" };
        static const char* const rus[4] = { "ПОЛЕ: ЧИСТО", "ПОЛЕ: УДАРЫ", "ПОЛЕ: ТЕПЛО", "ПОЛЕ: ПАСЫ" };
        hud->text(p, T(en[s.view & 3], rus[s.view & 3]).c_str(), x + 5 * z, at, z, ink(0x9A8F86), false);
        right_text(p, "F6", c2, at, z, ink(0x9A8F86));
        if (e.save_button.w > 0 && !free_top) button(p, e.save_button, T("SAVE", "СНИМОК"), z);
    }

    // A place of the game that takes a click: drawn where HD 2D++ has it.
    void button(Painter& p, const Px25Box& b, const Line& text, int z) const {
        // The words never stand out of the frame; the frame stays strictly inside the viewport right margin.
        int k = std::max(1, std::min(z, b.h / 11));
        while (k > 1 && (text_width(text.c_str()) + 6) * k > b.w + 18) --k;
        const int w = text_width(text.c_str()) * k, wide = std::max<int>(b.w, w + 6 * k);
        const int max_left = std::max(4, p.view_w - wide - 8);
        const int left = clampv(b.x + (b.w - wide) / 2, 4, max_left);
        p.fill(left, b.y, wide, b.h, ink(0x15101A, 0.92f));
        p.fill(left + k, b.y + k, wide - 2 * k, b.h - 2 * k, ink(0x3B5C86, 0.94f));
        p.fill(left + k, b.y + k, wide - 2 * k, k, ink(0x6E93C0, 0.94f));
        hud->text(p, text.c_str(), left + (wide - w) / 2, b.y + (b.h - 7 * k) / 2, k, ink(0xF4ECD9));
    }

    // What the grass shows and whose it is.
    void caption(Painter& p, const Px25Extra& e, int left, int z) const {
        const Px25Stats& s = e.stats;
        if (s.view == 0 || s.view > 3) return;
        const bool        ru = e.russian != 0;
        const Line home = pixel_text(e.home_name), away = pixel_text(e.away_name), own = s.own_side ? away : home;
        Line       who;
        if (s.view == 1) who = home + (ru ? pixel_text(" АТАКУЮТ ВПРАВО") : " ATTACK RIGHT");
        else if (s.view == 3) who = s.net_side ? away : home;
        else switch (s.heat_mode) {
            case 0: who = home; break;
            case 1: who = away; break;
            case 2: who = own + (ru ? pixel_text(", АТАКА") : ", ATTACK"); break;
            case 3: who = own + (ru ? pixel_text(", ОБОРОНА") : ", DEFENCE"); break;
            case 4: who = own + (ru ? pixel_text(", 1 И 2 ТАЙМ") : ", 1ST AND 2ND HALF"); break;
            default: who = s.heat_who[0] ? pixel_text(s.heat_who) : own; break;
        }
        static const char* const en[4] = { "", "SHOT MAP", "HEAT MAP", "PASS NETWORK" };
        static const char* const rus[4] = { "", "КАРТА УДАРОВ", "ТЕПЛОВАЯ КАРТА", "СЕТЬ ПЕРЕДАЧ" };
        const Line title = pixel_text(ru ? rus[s.view] : en[s.view]);
        const int w = (text_width(title.c_str()) + text_width(who.c_str()) + 22) * z, x = std::max(left, (p.view_w - w) / 2), y = 10;
        plate(p, x, y, w, 13 * z, z);
        hud->text(p, title.c_str(), x + 6 * z, y + 3 * z, z, ink(0xF2C255));
        hud->text(p, who.c_str(), x + (16 + text_width(title.c_str())) * z, y + 3 * z, z, ink(0xF4ECD9));
    }

    // The table as it would stand now (F8), top right below the button.
    void table(Painter& p, const Px25Extra& e, int z) const {
        const Px25Stats& s  = e.stats;
        const bool       ru = e.russian != 0;
        const int        W = 116, H = 24 + s.rows * 10 + 3, x = p.view_w - W * z - 12, y = 42;
        plate(p, x, y, W * z, H * z, z);
        hud->text(p, pixel_text(ru ? "ТАБЛИЦА СЕЙЧАС" : "LIVE TABLE").c_str(), x + 5 * z, y + 3 * z, z, ink(0xF2C255));
        right_text(p, pixel_text(ru ? "РМ" : "GD"), x + 92 * z, y + 13 * z, z, ink(0x9A8F86));
        right_text(p, pixel_text(ru ? "О" : "PTS"), x + 112 * z, y + 13 * z, z, ink(0x9A8F86));
        for (int i = 0; i < s.rows; ++i) {
            const Px25Row& r = s.row[i];
            const int      ry = y + (23 + i * 10) * z;
            if (r.own) p.fill(x, ry - z, W * z, 10 * z, ink(0x4A3F57, 0.95f));
            static constexpr uint32_t zone[4] = { 0, 0x5FBF72, 0x5C94C4, 0xCF5B46 };
            if (r.zone && r.zone < 4) p.fill(x, ry - z, 2 * z, 9 * z, ink(zone[r.zone]));
            char diff[12];
            std::snprintf(diff, sizeof(diff), "%+d", r.difference);
            const uint32_t c = ink(r.own ? 0xFFFFFF : 0xE4DBCB);
            right_text(p, decimal(r.place), x + 17 * z, ry, z, ink(0x9A8F86));
            hud->text(p, fitting(pixel_text(r.name), 52).c_str(), x + 21 * z, ry, z, c);
            right_text(p, diff, x + 92 * z, ry, z, c);
            right_text(p, decimal(r.points), x + 112 * z, ry, z, c);
        }
    }

    // The referee's screen: checking, then the verdict. The card lies where HD 2D++
    // has it, so a click on it skips the wait here too.
    void video_referee(Painter& p, const Px25Extra& e, float t, int scale) const {
        const int z = std::min(scale, 2); // the card has HD 2D++'s height on every screen: larger letters would not fit
        const Px25Var& v = e.var;
        if (v.phase != 1 && v.phase != 2) return;
        const uint32_t whole = v.duration_ms ? v.duration_ms : 3000u;
        if (v.phase == 2 && v.elapsed_ms >= whole + 300u) return;
        const bool ru = e.russian != 0, checking = v.phase == 1;
        const int  w = p.view_w < 424 ? std::max(264, p.view_w - 24) : 380, h = 62, x = (p.view_w - w) / 2, y = 12 - (checking && v.elapsed_ms < 180u ? static_cast<int>((180u - v.elapsed_ms) / 18u) : 0);
        const uint32_t accent = checking ? 0xE8B33C : (v.positive ? 0x4FAE68 : 0xCF4B42);
        plate(p, x, y, w, h, z, checking ? 0x2A2430 : (v.positive ? 0x20332A : 0x3A2228), 0.96f);
        // The badge: a small screen.
        const int bx = x + 4 * z, by = y + 4 * z, bw = 33 * z, bh = h - 8 * z;
        p.fill(bx, by, bw, bh, ink(accent));
        p.fill(bx + z, by + z, bw - 2 * z, bh - 2 * z, ink(checking ? 0x2A2430 : 0x1B1620));
        for (int i = 0; i < 4; ++i) p.fill(bx + 2 * z + (i & 1) * (bw - 9 * z), by + 2 * z + (i >> 1) * (bh - 5 * z), 5 * z, z, ink(accent));
        hud->text(p, "VAR", bx + (bw - text_width("VAR") * z) / 2, by + (bh - 7 * z) / 2, z, ink(accent));
        const int   tx = bx + bw + 7 * z;
        static const char* const why[6][2] = { { "CHECKING INCIDENT", "ПРОВЕРКА ЭПИЗОДА" }, { "POSSIBLE OFFSIDE", "ВОЗМОЖЕН ОФСАЙД" }, { "POSSIBLE PENALTY", "ВОЗМОЖЕН ПЕНАЛЬТИ" }, { "POSSIBLE RED CARD", "ВОЗМОЖНО УДАЛЕНИЕ" }, { "FOUL IN BUILD-UP?", "ФОЛ В АТАКЕ?" }, { "POSSIBLE 2ND YELLOW", "ВТОРАЯ ЖЁЛТАЯ?" } };
        static const char* const end[10][2] = { { "CHECK COMPLETE", "ПРОВЕРКА ОКОНЧЕНА" }, { "GOAL STANDS", "ГОЛ ЗАСЧИТАН" }, { "NO GOAL - OFFSIDE", "НЕТ ГОЛА: ОФСАЙД" }, { "NO GOAL - FOUL", "НЕТ ГОЛА: ФОЛ" }, { "PENALTY AWARDED", "ПЕНАЛЬТИ НАЗНАЧЕН" }, { "NO PENALTY", "ПЕНАЛЬТИ НЕТ" }, { "RED CARD", "КРАСНАЯ КАРТОЧКА" }, { "NO RED CARD", "КРАСНОЙ НЕТ" }, { "RED CARD - 2ND YELLOW", "УДАЛЕНИЕ: 2-Я ЖЁЛТАЯ" }, { "NO SECOND YELLOW", "ВТОРОЙ ЖЁЛТОЙ НЕТ" } };
        const Line head = pixel_text(checking ? (v.extended ? (v.check_id & 1u ? (ru ? "ПРОСМОТР" : "VAR REVIEW") : (ru ? "ДОЛГАЯ ПРОВЕРКА" : "EXTENDED CHECK")) : (ru ? "ПРОВЕРКА" : "CHECKING")) : (ru ? "РЕШЕНИЕ" : "DECISION"));
        const Line body = pixel_text(checking ? why[v.reason < 6 ? v.reason : 0][ru] : end[v.verdict < 10 ? v.verdict : 0][ru]);
        Line dots = checking ? Line(static_cast<size_t>(static_cast<int>(t * 3.0f) % 4), '.') : Line();
        hud->text(p, (head + dots).c_str(), tx, y + 5 * z, z, ink(accent));
        hud->text(p, fitting(body, (x + w - tx) / z - 6).c_str(), tx, y + 15 * z, z, ink(0xF8F2E4));
        if (checking) { // a bar that fills in steps
            const int cells = (x + w - tx) / (4 * z) - 1, full = clampv(static_cast<int>(static_cast<uint64_t>(v.elapsed_ms) * static_cast<uint64_t>(cells) / whole), 1, cells);
            for (int i = 0; i < cells; ++i) p.fill(tx + i * 4 * z, y + h - 6 * z, 3 * z, 3 * z, i < full ? ink(accent) : 0x30FFFFFFu);
        }
    }

    // How many came: ten heads, one for every tenth of the seats.
    void attendance(Painter& p, const Px25Extra& e, float alpha, int z) const {
        const Px25Ground& g = e.ground;
        if (!g.known || g.capacity < 200 || alpha <= 0.02f) return;
        auto thousands = [](int v) { char s[24]; if (v >= 1000) std::snprintf(s, sizeof(s), "%d %03d", v / 1000, v % 1000); else std::snprintf(s, sizeof(s), "%d", v); return Line(s); };
        const int         pct = clampv(static_cast<int>((static_cast<int64_t>(g.attendance) * 100 + g.capacity / 2) / g.capacity), 0, 100);
        const Line t = g.attendance > 0 ? thousands(g.attendance) + " / " + thousands(g.capacity) + "  " + decimal(pct) + "%" : thousands(g.capacity);
        const int w = (text_width(t.c_str()) + 10 * 6 + 14) * z, x = p.view_w - w - 10, y = p.view_h - 13 * z - 9;
        p.fill(x, y, w, 13 * z, ink(0x2A2430, 0.80f * alpha));
        hud->text(p, t.c_str(), x + 5 * z, y + 3 * z, z, ink(0xF4ECD9, alpha));
        for (int i = 0; i < 10; ++i) {
            const int      hx = x + (text_width(t.c_str()) + 10 + i * 6) * z, hy = y + 4 * z;
            const uint32_t c = i * 10 + 5 <= pct ? ink(0xF2C255, alpha) : ink(0x6B6070, alpha);
            p.fill(hx + z, hy, 2 * z, z, c); p.fill(hx, hy + z, 4 * z, 3 * z, c); p.fill(hx + z, hy + 4 * z, 2 * z, z, c);
        }
    }

    void message(Painter& p, const Line& t, int z) const {
        const int w = (text_width(t.c_str()) + 12) * z, x = (p.view_w - w) / 2, y = p.view_h - 42 * z;
        plate(p, x, y, w, 13 * z, z);
        hud->text(p, t.c_str(), x + 6 * z, y + 3 * z, z, ink(0xF4ECD9));
    }
};

} // namespace px
