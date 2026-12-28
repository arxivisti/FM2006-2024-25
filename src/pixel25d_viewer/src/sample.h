// =============================================================================
// sample.h - a made-up second channel for the demo, the self-test and the tests: any
// ground, a bench, medics, statistics and a video referee. The telemetry comes from
// the scripted matches.
// CC0-1.0.
// =============================================================================
#pragma once

#include "extra.h"
#include "font.h"

namespace px {

inline void set_name(uint16_t* out, size_t cap, const char* utf8) {
    wchar_t w[64] = {};
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 63);
    for (size_t i = 0; i < cap; ++i) out[i] = i + 1 < cap ? static_cast<uint16_t>(w[i]) : uint16_t{ 0 };
}

inline Px25Ground sample_ground(int capacity, int tier, int shape, int apron, uint32_t seed) {
    static constexpr uint8_t stands[8] = { 1, 3, 5, 7, 15, 15, 15, 15 };
    Px25Ground g{};
    g.stadium_uid = 990000u + seed; g.seed = seed; g.known = 1; g.capacity = capacity; g.attendance = capacity * 87 / 100; g.fill = 9;
    g.tier = static_cast<uint8_t>(tier); g.shape = static_cast<uint8_t>(shape); g.apron = static_cast<uint8_t>(apron); g.stands = stands[shape & 7];
    g.barrier = static_cast<uint8_t>(std::min(tier + 1, 3)); g.roof = static_cast<uint8_t>(std::min(tier + (tier ? 0 : static_cast<int>(seed & 1u)), 3)); g.banners = static_cast<uint8_t>(std::min(tier + 1, 3));
    g.pylons = shape < 5; g.mow = static_cast<uint8_t>(seed % 5u); g.quality = static_cast<uint8_t>(tier == 0 ? 2 : 0); g.details = static_cast<uint8_t>(1u << (seed % 8u));
    g.home_primary = 0xC8322E; g.home_secondary = 0xF4F0E6; g.away_primary = 0x2F5FB0; g.away_secondary = 0xF4F0E6;
    return g;
}

inline Px25Extra sample_extra(const Px25Ground& ground, bool russian) {
    Px25Extra e{};
    e.magic = PX25_MAGIC; e.version = PX25_VERSION; e.size = sizeof(e); e.seq = 2; e.russian = russian; e.has_ground = 1; e.has_stats = 1;
    e.ground = ground;
    e.kits[0] = { 0xD8262AFFu, 0xF8F6F0FFu, 0x26242EFFu, 3, 0, {} };  // the shirts of the demo match
    e.kits[1] = { 0x2F63C9FFu, 0xF4F1E6FFu, 0xE3B32AFFu, 15, 1, {} };
    set_name(e.home_name, 24, russian ? "Карпаты Львов" : "Pixelton United");
    set_name(e.away_name, 24, russian ? "Рух" : "Bayern München");
    auto person = [&](Px25Kind kind, int side, float x, float y, int number, bool waiting, const char* name) {
        Px25Person& p = e.people[e.people_count++];
        p.kind = kind; p.side = static_cast<uint8_t>(side); p.x = x; p.y = y; p.number = static_cast<uint8_t>(number); p.waiting = waiting; p.uid = kind == PX25_SUBSTITUTE ? 710000u + e.people_count : 0xE0000000u + e.people_count;
        p.shirt = side ? 0x2F5FB0FFu : 0xC8322EFFu; p.trim = 0xF4F0E6FFu; p.nation = 800u;
        set_name(p.name, 14, name);
    };
    person(PX25_REFEREE, 0, 4.0f, 6.0f, 0, false, "");
    person(PX25_LINESMAN, 0, -12.0f, -35.0f, 0, false, "");
    person(PX25_LINESMAN, 0, 14.0f, 35.0f, 0, false, "");
    person(PX25_MEDIC, 0, -18.0f, -39.0f, 0, true, "");
    person(PX25_MEDIC, 0, 18.0f, -39.0f, 0, true, "");
    person(PX25_MEDIC, 0, -20.0f, -39.0f, 0, true, "");
    person(PX25_MEDIC, 0, 20.0f, -39.0f, 0, true, "");
    for (int i = 0; i < 30; ++i) person(PX25_SUBSTITUTE, i / 15, 0.0f, -39.5f, 12 + i % 15, true, "Reserve"); // fifteen a side, the longest bench of the mod's rules
    Px25Stats& s = e.stats;
    s.panel = 1; s.own_side = 0; s.minute = 67; s.xg[0] = 1.62f; s.xg[1] = 0.94f; s.possession[0] = 57.0f; s.possession[1] = 43.0f; s.territory = 61.0f; s.pressing[0] = 9.4f; s.pressing[1] = -1.0f;
    s.shots[0] = 11; s.shots[1] = 6; s.on_target[0] = 5; s.on_target[1] = 2; s.subs = 3; s.subs_max = 5; s.breaks = 2; s.breaks_max = 3;
    s.shot_count = 17;
    Rng r(99);
    for (int i = 0; i < s.shot_count; ++i) { const int side = i % 3 == 2; s.shot[i] = { (side ? -1.0f : 1.0f) * r.range(30.0f, 50.0f), r.range(-20.0f, 20.0f), static_cast<uint8_t>(side), static_cast<uint8_t>(i % 6 == 0 ? 1 : 2 + i % 2), static_cast<uint8_t>(4 + r.below(40)), static_cast<uint8_t>(3 + i * 4) }; }
    for (int m = 0; m < 91; ++m) s.momentum[m] = static_cast<int8_t>(std::lround(90.0 * std::sin(m * 0.21) * std::cos(m * 0.05)));
    s.momentum_count = 91;
    for (int y = 0; y < PX25_HEAT_H; ++y) for (int x = 0; x < PX25_HEAT_W; ++x) {
        const float u = (static_cast<float>(x) - 62.0f) / 26.0f, v = (static_cast<float>(y) - 24.0f) / 17.0f, h = std::exp(-(u * u + v * v)) + 0.6f * std::exp(-((u + 1.2f) * (u + 1.2f) + (v - 1.3f) * (v - 1.3f)) * 2.0f);
        s.heat[y * PX25_HEAT_W + x] = h < 0.04f ? uint8_t{ 0 } : static_cast<uint8_t>(255.0f * (0.12f + 0.62f * std::pow(std::min(h, 1.0f), 0.78f)));
    }
    s.heat_version = 3;
    static const char* const names[11] = { "Лунин", "Караваев", "Забарный", "Матвиенко", "Миколенко", "Степаненко", "Малиновский", "Зинченко", "Ярмоленко", "Довбик", "Мудрик" };
    static constexpr float at[11][2] = { { -46, 0 }, { -24, 22 }, { -30, 8 }, { -30, -8 }, { -24, -22 }, { -12, 0 }, { 2, 10 }, { 2, -11 }, { 20, 20 }, { 27, 0 }, { 20, -20 } };
    s.node_count = 11;
    for (int i = 0; i < 11; ++i) { s.node[i].x = at[i][0]; s.node[i].y = at[i][1]; s.node[i].size = static_cast<uint8_t>(110 + i * 6); s.node[i].number = static_cast<uint8_t>(i + 1); set_name(s.node[i].name, 14, names[i]); }
    for (int a = 0; a < 11; ++a) for (int b = a + 1; b < 11; ++b) if ((a * 7 + b * 3) % 4 == 0 && s.edge_count < PX25_EDGES) s.edge[s.edge_count++] = { static_cast<uint8_t>(a), static_cast<uint8_t>(b), static_cast<uint8_t>(3 + (a * b) % 12), 0 };
    s.trail[0] = { -10.0f, 4.0f, 12.0f, -9.0f, 0, 1, 230, 0 }; s.trail[1] = { 12.0f, -9.0f, 24.0f, 2.0f, 0, 0, 140, 0 };
    s.line_valid[0] = s.line_valid[1] = 1; s.length_m[0] = 34.2f; s.length_m[1] = 29.8f;
    for (int i = 0; i < 3; ++i) { s.line_x[0][i] = -22.0f + 17.0f * static_cast<float>(i); s.line_x[1][i] = 28.0f - 14.0f * static_cast<float>(i); }
    s.rows = 8;
    static const char* const clubs[8] = { "Динамо", "Шахтёр", "Кривбасс", "Карпаты Львов", "Полесье", "Рух", "Заря", "Ворскла" };
    for (int i = 0; i < 8; ++i) { s.row[i].place = static_cast<int16_t>(i + 1); s.row[i].points = static_cast<int16_t>(48 - i * 4); s.row[i].difference = static_cast<int16_t>(25 - i * 6); s.row[i].zone = i == 0 ? 1 : (i < 4 ? 2 : (i == 7 ? 3 : 0)); s.row[i].own = i == 3 || i == 5; set_name(s.row[i].name, 16, clubs[i]); }
    e.skip_button = { 908, 10, 104, 26 };
    e.save_button = { 128, 12, 76, 18 };
    return e;
}

} // namespace px
