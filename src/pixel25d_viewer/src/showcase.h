// =============================================================================
// showcase.h - thirty seconds that show what is new, played by the viewer itself.
//
//    0  the years up to 2012, a sunny afternoon: painted boards, the scoreboard of that
//       time, leather boots, men of every height, a captain with his armband who plays
//       a ball of fifty metres; its shadow runs along under it
//    1  today, floodlights and rain: four shadows for everybody, boards of light, a tackle
//       that leaves its mark on the wet grass
//    2  a free kick: the wall jumps, the camera leans in, the net bulges, the cameras flash
//       and the scorer slides to the corner on his knees
//    3  winter: snow, the orange ball, a goalmouth that has seen too many matches
//
// The telemetry is that of a real match (see demo_match.h). Every passage is a match of its
// own, with its own year, sky and shirts. Clubs and men are made up. CC0-1.0.
// =============================================================================
#pragma once

#include "demo_match.h"
#include "scene.h"

namespace px {

class ShowcaseMatch final : public ScriptedMatch {
public:
    static constexpr int   kScenes = 4;
    static constexpr float kLead = 1.3f;                              // played before anybody sees it: the camera finds the ball
    static constexpr float kLasts[kScenes] = { 8.0f, 8.0f, 8.4f, 6.0f };
    static constexpr int   kYear[kScenes] = { 2006, 2024, 2025, 2025 };
    // When it happens, seconds from the first picture of its scene.
    static constexpr float kLongBall = 2.2f, kDown = 4.8f, kHit = 6.95f, kParry = 7.40f;                          // scene 0
    static constexpr float kPass = 2.0f, kGets = 2.85f, kTackle = 4.4f, kClear = 6.5f;                            // scene 1
    static constexpr float kKick = 1.3f, kIn = 2.5f;                                                               // scene 2
    static constexpr float kCross = 1.1f, kNod = 2.15f, kSave = 2.6f;                                              // scene 3
    static constexpr int   kCaptain = 5;
    static constexpr uint32_t kSlides = 812375u;                                                                   // somebody who celebrates on his knees, see Drama::way_of
    int scene = 0;

protected:
    double length() const override { return 1.0e6; }
    DemoWeather sky() const override {
        static constexpr DemoWeather k[kScenes] = { { FM3D_WX_DRY, 17, 5, FM3D_PITCH_GOOD, 1, 21 }, { FM3D_WX_HEAVY_RAIN, 20, 10, FM3D_PITCH_GOOD, 2, 9 }, { FM3D_WX_DRY, 20, 4, FM3D_PITCH_GOOD, 1, 13 }, { FM3D_WX_SNOW, 13, 1, FM3D_PITCH_SNOWY, 1, -3 } };
        return k[scene];
    }

    static constexpr Leg kBall[] = {
        { 0, -9.0f, kLongBall, Carry, {}, {}, kCaptain },
        { 0, kLongBall, kDown, Fly, { -7.1f, 4.7f, 0.1f }, { 34.9f, -19.4f, 0.35f }, -1 },
        { 0, kDown, kHit, Carry, {}, {}, 9 },
        { 0, kHit, kParry, Fly, { 45.0f, -10.7f, 0.1f }, { 51.0f, -2.1f, 1.25f }, -1 },
        { 0, kParry, 8.6f, Fly, { 51.0f, -2.1f, 1.25f }, { 55.6f, -10.4f, 0.0f }, -1 },
        { 1, -9.0f, kPass, Carry, {}, {}, 9 },
        { 1, kPass, kGets, Skid, { 8.9f, -20.7f, 0.0f }, { 15.6f, -9.7f, 0.0f }, -1 },
        { 1, kGets, kTackle, Carry, {}, {}, 8 },
        { 1, kTackle, 5.4f, Roll, { 25.0f, -13.0f, 0.0f }, { 30.0f, -17.9f, 0.0f }, -1 },
        { 1, 5.4f, kClear, Carry, {}, {}, kAway + 1 },
        { 1, kClear, 8.6f, Fly, { 25.4f, -20.9f, 0.1f }, { -8.0f, -9.0f, 0.4f }, -1 },
        { 2, -9.0f, kKick, Still, { 33.5f, -16.5f, 0.0f }, {}, -1 },
        { 2, kKick, kIn, Fly, { 33.5f, -16.5f, 0.1f }, { 52.5f, 2.05f, 1.85f }, -1, 1.8f },
        { 2, kIn, 2.58f, Fly, { 52.5f, 2.05f, 1.85f }, { 54.3f, 2.20f, 1.70f }, -1 },
        { 2, 2.58f, 3.30f, Fly, { 54.3f, 2.20f, 1.70f }, { 53.9f, 2.10f, 0.0f }, -1 },
        { 3, -9.0f, kCross, Carry, {}, {}, 6 },
        { 3, kCross, kNod, Fly, { 44.4f, 22.6f, 0.1f }, { 45.7f, 0.7f, 2.25f }, -1 },
        { 3, kNod, kSave, Fly, { 45.7f, 0.7f, 2.25f }, { 50.8f, -1.7f, 0.55f }, -1 },
        { 3, kSave, 3.4f, Roll, { 50.7f, -2.1f, 0.0f }, { 46.0f, -9.0f, 0.0f }, -1 },
        { 3, 3.4f, 99.0f, Carry, {}, {}, kAway + 1 },
    };
    Vec3 ball_path(double td) const override {
        const float t = static_cast<float>(td), u = t - kLead;
        const Leg*  l = nullptr;
        for (const Leg& q : kBall) if (q.in == scene && u >= q.t0) l = &q;
        return on_leg(*l, u, t);
    }

    static constexpr Key kLeader[]  = { { -2, -0.6f, -8.6f }, { 0, -5.4f, -2.0f }, { 0.8f, -7.6f, 1.2f }, { 1.4f, -9.0f, 3.4f }, { 1.8f, -9.0f, 4.5f }, { 2.2f, -8.0f, 4.7f }, { 2.9f, -6.6f, 4.3f }, { 9, 5.0f, 2.0f } }; // towards us, so that everybody sees his left arm
    static constexpr Key kPresser[] = { { -2, 3.4f, -13.0f }, { 0, -1.8f, -6.2f }, { 1.0f, -5.4f, -2.4f }, { 1.8f, -8.8f, 0.8f }, { 2.4f, -10.4f, 2.2f }, { 9, 2.0f, 1.0f } };
    static constexpr Key kFlyer[]   = { { -2, 2.0f, -13.0f }, { 0, 8.0f, -14.4f }, { 2.2f, 17.0f, -16.2f }, { 3.5f, 26.0f, -18.4f }, { 4.8f, 34.0f, -19.4f }, { 5.6f, 38.9f, -18.2f }, { 6.3f, 42.2f, -14.7f }, { 6.95f, 44.3f, -11.3f }, { 7.4f, 45.2f, -9.6f }, { 9, 46.0f, -8.0f } };
    static constexpr Key kChaser[]  = { { -2, 16.0f, -11.4f }, { 0, 18.0f, -12.2f }, { 2.2f, 23.6f, -14.6f }, { 3.6f, 29.8f, -16.6f }, { 4.8f, 36.2f, -17.0f }, { 5.6f, 40.4f, -15.8f }, { 6.3f, 43.6f, -12.4f }, { 6.95f, 46.4f, -9.4f }, { 9, 48.0f, -6.0f } };
    static constexpr Key kBusy[]    = { { -2, 46.4f, 0.2f }, { 2.2f, 48.4f, -0.4f }, { 4.8f, 50.4f, -1.9f }, { 6.4f, 51.0f, -2.9f }, { 6.95f, 50.9f, -3.2f }, { 7.4f, 50.8f, -1.9f }, { 7.8f, 50.8f, -1.6f }, { 9, 50.8f, -1.5f } };
    static constexpr Key kWinger[]  = { { -2, -12.0f, -20.6f }, { 0, -3.0f, -21.8f }, { 1.0f, 2.2f, -22.6f }, { 2.0f, 8.0f, -21.2f }, { 2.6f, 10.8f, -19.8f }, { 4, 14.0f, -17.4f }, { 9, 20.0f, -14.0f } };
    static constexpr Key kRunner[]  = { { -2, 7.6f, -6.2f }, { 0, 10.0f, -7.0f }, { 1.5f, 12.4f, -8.2f }, { 2.85f, 14.8f, -9.4f }, { 3.6f, 19.2f, -11.2f }, { 4.35f, 24.0f, -12.7f }, { 4.7f, 25.6f, -13.1f }, { 5.1f, 26.2f, -13.2f }, { 9, 25.6f, -12.4f } };
    static constexpr Key kSlider[]  = { { -2, 27.0f, -1.6f }, { 2.4f, 26.8f, -2.6f }, { 3.3f, 27.0f, -5.4f }, { 3.85f, 26.4f, -8.9f }, { 4.4f, 25.5f, -12.3f }, { 4.9f, 24.7f, -14.9f }, { 5.4f, 24.4f, -15.7f }, { 6.2f, 24.5f, -15.5f }, { 9, 23.0f, -12.0f } };
    static constexpr Key kBack[]    = { { -2, 34.0f, -14.6f }, { 3.4f, 32.0f, -16.6f }, { 4.6f, 31.4f, -17.2f }, { 5.4f, 30.8f, -18.1f }, { 6.0f, 28.4f, -20.0f }, { 6.5f, 26.3f, -20.8f }, { 7.2f, 24.6f, -20.6f }, { 9, 21.0f, -18.0f } };
    static constexpr Key kTaker[]   = { { -2, 31.9f, -17.5f }, { 0.55f, 31.9f, -17.5f }, { 0.9f, 32.2f, -17.3f }, { 1.3f, 33.0f, -16.9f }, { 1.7f, 34.3f, -15.9f }, { 2.5f, 35.8f, -14.9f }, { 2.85f, 36.0f, -16.6f }, { 3.35f, 36.6f, -20.0f }, { 3.85f, 37.9f, -23.4f }, { 4.35f, 40.2f, -26.3f }, { 4.85f, 43.3f, -28.2f }, { 5.25f, 46.2f, -29.1f }, { 5.65f, 48.3f, -29.6f }, { 6.05f, 49.6f, -29.85f }, { 6.45f, 50.0f, -29.9f }, { 10, 50.1f, -29.9f } }; // in a wide bend to the touchline, and the last metres along it on his knees
    static constexpr Key kGuard[]   = { { -2, 51.6f, -1.0f }, { 1.3f, 51.6f, -0.9f }, { 1.9f, 51.5f, -0.4f }, { 2.2f, 51.4f, 0.1f }, { 2.5f, 51.0f, 1.2f }, { 2.8f, 50.9f, 1.7f }, { 4.4f, 50.9f, 1.7f }, { 10, 51.0f, 1.0f } };
    static constexpr Key kWide[]    = { { -2, 31.0f, 23.4f }, { 0, 39.0f, 23.7f }, { 1.1f, 43.6f, 23.0f }, { 1.8f, 45.0f, 22.0f }, { 7, 39.0f, 17.0f } };
    static constexpr Key kTall[]    = { { -2, 33.6f, -5.0f }, { 0, 38.4f, -2.8f }, { 1.1f, 42.4f, -1.0f }, { 1.8f, 44.6f, 0.2f }, { 2.15f, 45.3f, 0.6f }, { 2.7f, 46.2f, 0.7f }, { 7, 43.6f, 2.0f } };
    static constexpr Key kTight[]   = { { -2, 40.0f, 3.4f }, { 1.1f, 44.0f, 2.4f }, { 2.15f, 46.2f, 1.7f }, { 3, 46.6f, 1.4f }, { 7, 44.8f, 0.0f } };
    static constexpr Key kFrozen[]  = { { -2, 51.2f, 1.5f }, { 1.1f, 51.2f, 1.0f }, { 2.0f, 51.1f, 0.2f }, { 2.6f, 50.9f, -1.3f }, { 3.0f, 50.8f, -1.9f }, { 4.2f, 50.8f, -1.8f }, { 7, 51.0f, -0.6f } };
    static constexpr Key kSweeper[] = { { -2, 46.0f, -8.0f }, { 2.4f, 46.4f, -8.4f }, { 3.4f, 45.6f, -9.6f }, { 4.4f, 41.4f, -12.6f }, { 6, 34.0f, -15.4f }, { 8, 26.0f, -17.0f } };
    struct Part { int in, man; const Key* k; size_t n; };
#define PX_PART(in, man, keys) Part{ in, man, keys, sizeof(keys) / sizeof(Key) }
    static constexpr Part kParts[] = {
        PX_PART(0, kCaptain, kLeader), PX_PART(0, kAway + 10, kPresser), PX_PART(0, 9, kFlyer), PX_PART(0, kAway + 1, kChaser), PX_PART(0, kAway, kBusy),
        PX_PART(1, 9, kWinger), PX_PART(1, 8, kRunner), PX_PART(1, kAway + 5, kSlider), PX_PART(1, kAway + 1, kBack),
        PX_PART(2, 10, kTaker), PX_PART(2, kAway, kGuard),
        PX_PART(3, 6, kWide), PX_PART(3, 10, kTall), PX_PART(3, kAway + 3, kTight), PX_PART(3, kAway, kFrozen), PX_PART(3, kAway + 1, kSweeper),
    };
#undef PX_PART
    bool leads(int man, float t, Vec2& at) const override {
        const float u = t - kLead;
        for (const Part& p : kParts) if (p.in == scene && p.man == man) { at = path(p.k, p.n, u); return true; }
        if (scene == 2 && man >= kAway + 2 && man <= kAway + 5) { // four men shoulder to shoulder, ten yards from the ball
            const float q = static_cast<float>(man - kAway - 2) - 1.5f, gone = smooth01((u - kIn - 0.5f) / 3.0f);
            at = { 40.4f - 0.656f * 0.94f * q + gone * (1.5f + q), -10.5f + 0.755f * 0.94f * q + gone * (3.2f - 1.9f * q) };
            return true;
        }
        return false;
    }

    Vec2 station(int i, float t, Vec3 b) const override {
        const float u = t - kLead;
        const Vec2  drift = { 0.6f * std::sin(t * 0.8f + static_cast<float>(i) * 1.7f), 0.6f * std::cos(t * 0.63f + static_cast<float>(i) * 2.3f) };
        if (scene == 2) { // everybody has his place at a free kick, and after it there is only one place to be
            static constexpr float at[22][2] = { { -36, 0 }, { 8, 14 }, { 9, -16 }, { 42.6f, 6.4f }, { 43.6f, -1.2f }, { 24, -3.4f }, { 34, 7.5f }, { 39.6f, -21.6f }, { 30.0f, -9.0f }, { 45.6f, -4.6f }, { 0, 0 },
                                                 { 0, 0 }, { 46.6f, -6.4f }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 45.0f, -2.6f }, { 43.8f, 4.6f }, { 36, 9.5f }, { 17, 3 }, { 15, -9 } };
            const float party = u - kIn - 0.35f;
            if (party > 0.0f && i < kAway && i != 0) {
                Vec2 s; leads(10, t, s);
                static constexpr float slot[11] = { 0, 0.56f, 1.06f, 0.30f, 0.44f, 0.92f, 0.20f, 1.10f, 0.78f, 0.62f, 0 }; // he keeps his face to us
                const float a = kPi * slot[i], r = lerpf(4.6f, i == 7 || i == 8 || i == 9 || i == 4 ? 1.5f : 3.3f, smooth01((u - 5.2f) / 1.0f));
                return { s.x + r * std::cos(a) * 0.9f - 0.4f, s.y + 0.4f + r * std::sin(a) };
            }
            return Vec2{ at[i][0], at[i][1] } + drift * 0.45f;
        }
        static constexpr struct { float kx, ox, ky, oy; } S[22] = {
            { 0.10f, -44.5f, 0.06f, 0 }, { 0.72f, -10, 0.12f, 21 }, { 0.72f, -9, 0.12f, -16.0f }, { 0.62f, -21, 0.18f, 7.5f }, { 0.62f, -22, 0.18f, -7 }, { 0.74f, -7, 0.20f, -1 },
            { 0.78f, 3, 0.10f, 20 }, { 0.80f, 2, 0.16f, 8 }, { 0.78f, -2, 0.22f, -6.5f }, { 0.80f, 8, 0.14f, -19 }, { 0.62f, 16, 0.12f, 3 },
            { 0.10f, 46.0f, 0.06f, 0 }, { 0.50f, 20, 0.12f, -17 }, { 0.50f, 21, 0.10f, 18 }, { 0.50f, 20, 0.12f, 5 }, { 0.50f, 20.5f, 0.12f, -5 }, { 0.58f, 13, 0.12f, -9.5f },
            { 0.58f, 12, 0.14f, 6 }, { 0.60f, 11, 0.20f, -3 }, { 0.58f, 10, 0.12f, 14.5f }, { 0.36f, -7, 0.14f, 6 }, { 0.36f, -11, 0.14f, -7 },
        };
        auto s = S[i];
        if (scene == 0 && i == 20) s = { 0.36f, 4, 0.14f, -9 }; // out of the captain's way
        if (scene == 0 && i == 7) s = { 0.80f, -4, 0.16f, 17 };
        Vec2 p = Vec2{ clampv(b.x * s.kx + s.ox, -47.5f, 47.0f), clampv(b.y * s.ky + s.oy, -32.0f, 32.0f) } + drift, off = p - Vec2{ b.x, b.y };
        if (b.z < 3.0f && off.len() < 6.0f) p = Vec2{ b.x, b.y } + off * (6.0f / std::max(off.len(), 0.3f)); // whoever plays the main part is seen
        if (scene == 1 && u > kGets) { constexpr Vec2 mark{ 25.6f, -11.0f }; off = p - mark; if (off.len() < 6.5f) p = mark + off * (6.5f / std::max(off.len(), 0.3f)); } // and nobody stands on what the tackle has left
        return p;
    }
    Vec2 official(int man, float t, Vec3 b) const override {
        if (scene == 2 && man == kRef) return { 36.4f, -5.6f };
        return man == kRef ? Vec2{ b.x * 0.80f - 9.0f, b.y * 0.55f + 9.5f } : ScriptedMatch::official(man, t, b);
    }

    static float leap(float u, float at, float dur, float top) { const float k = (u - at) / dur; return k > 0.0f && k < 1.0f ? top * 4.0f * k * (1.0f - k) : 0.0f; }

    void tell(Fm3dMatchFrame& f, float t) const override {
        const float u = t - kLead;
        static constexpr uint32_t clock[kScenes] = { 27u * 60u + 14u, 71u * 60u + 40u, 83u * 60u + 5u, 88u * 60u + 30u }, seats[kScenes] = { 44000u, 61000u, 61000u, 38000u };
        static constexpr uint8_t  goals[kScenes][2] = { { 0, 0 }, { 1, 1 }, { 1, 1 }, { 2, 1 } };
        f.match_clock_sec = clock[scene] + static_cast<uint32_t>(std::max(u, 0.0f));
        f.score_home = goals[scene][0]; f.score_away = goals[scene][1];
        f.stadium_capacity = seats[scene]; f.attendance = seats[scene] * 94u / 100u;
        struct Colors { uint32_t shirt, trim, shorts, socks, number; };
        static constexpr Colors kit[kScenes][5] = { // home, home keeper, away, away keeper, officials
            { { 0xD8262AFFu, 0xF8F6F0FFu, 0x26242EFFu, 0xD8262AFFu, 0x26242EFFu }, { 0x8A8F98FFu, 0x1D1F27FFu, 0x1D1F27FFu, 0x8A8F98FFu, 0xF4F1E6FFu }, { 0x7DB4E6FFu, 0xF4F1E6FFu, 0xF4F1E6FFu, 0x7DB4E6FFu, 0x1E2A4AFFu }, { 0xF4C321FFu, 0x26242EFFu, 0x26242EFFu, 0xF4C321FFu, 0x26242EFFu }, { 0x2B2A33FFu, 0xF4F1E6FFu, 0x2B2A33FFu, 0x2B2A33FFu, 0xF4F1E6FFu } },
            { { 0xCF2030FFu, 0x6E0F1CFFu, 0xCF2030FFu, 0xCF2030FFu, 0xF8F6F0FFu }, { 0x38C47AFFu, 0x10301FFFu, 0x38C47AFFu, 0x38C47AFFu, 0x10301FFFu }, { 0xF4F2ECFFu, 0x2E57C4FFu, 0x20408FFFu, 0xF4F2ECFFu, 0x20408FFFu }, { 0xF28A2EFFu, 0x3A1E0CFFu, 0xF28A2EFFu, 0xF28A2EFFu, 0x26160AFFu }, { 0xB9E03CFFu, 0x2B2A33FFu, 0x2B2A33FFu, 0x2B2A33FFu, 0x2B2A33FFu } },
            { { 0xCF2030FFu, 0x6E0F1CFFu, 0xCF2030FFu, 0xCF2030FFu, 0xF8F6F0FFu }, { 0x38C47AFFu, 0x10301FFFu, 0x38C47AFFu, 0x38C47AFFu, 0x10301FFFu }, { 0x2A54C8FFu, 0xF4C94AFFu, 0x1C2E6EFFu, 0x2A54C8FFu, 0xF4F1E6FFu }, { 0xF28A2EFFu, 0x3A1E0CFFu, 0xF28A2EFFu, 0xF28A2EFFu, 0x26160AFFu }, { 0x2B2A33FFu, 0xB9E03CFFu, 0x2B2A33FFu, 0x2B2A33FFu, 0xF4F1E6FFu } },
            { { 0xCF2030FFu, 0x6E0F1CFFu, 0xCF2030FFu, 0xCF2030FFu, 0xF8F6F0FFu }, { 0x38C47AFFu, 0x10301FFFu, 0x38C47AFFu, 0x38C47AFFu, 0x10301FFFu }, { 0x24408FFFu, 0xF4C94AFFu, 0x1A2B60FFu, 0x24408FFFu, 0xF4F1E6FFu }, { 0xE05AA8FFu, 0x35152AFFu, 0xE05AA8FFu, 0xE05AA8FFu, 0x35152AFFu }, { 0x2B2A33FFu, 0xB9E03CFFu, 0x2B2A33FFu, 0x2B2A33FFu, 0xF4F1E6FFu } } };
        for (int i = 0; i < kMen; ++i) {
            Fm3dPlayer& p = f.players[i];
            const bool man = i < 22, away = i >= kAway, gk = i == 0 || i == kAway;
            const Colors& c = kit[scene][man ? (away ? 2 : 0) + (gk ? 1 : 0) : 4];
            p.kit_primary_rgba = c.shirt; p.kit_secondary_rgba = c.trim; p.kit_shorts_rgba = c.shorts; p.kit_socks_rgba = c.socks; p.kit_number_rgba = c.number;
            p.uid = 810000u + static_cast<uint32_t>(scene) * 1000u + static_cast<uint32_t>(i) * 37u;
            if (scene == 2 && i == 10) p.uid = kSlides;
            if (i == kCaptain || i == kAway + 4) p.role_flags |= kRoleCaptain; // as the game would say it
        }
        auto touch = [&](float at) { if (u > at && u <= at + 1.0f / 15.0f + 0.002f) f.event_flags |= FM3D_EV_KICK; };
        for (const Leg& l : kBall) if (l.in == scene && l.way >= Carry && u >= l.t0 && u < l.t1) f.ball.owner_slot = l.man;
        Fm3dPlayer& gk = f.players[kAway];
        if (scene == 0) {
            touch(kLongBall); touch(kHit);
            gk.z = leap(u, kParry - 0.34f, 0.50f, 0.9f);
            if (u > 0.9f && u < 1.4f) f.players[kAway + 10].anim_hint = FM3D_ANIM_JOCKEY;
        }
        if (scene == 1) {
            touch(kPass); touch(kClear);
            if (u > 3.88f && u < 4.45f) f.players[kAway + 5].anim_hint = FM3D_ANIM_TACKLE;
        }
        if (scene == 2) {
            touch(kKick);
            gk.z = leap(u, kIn - 0.36f, 0.50f, 1.15f);
            if (u >= kIn) f.score_home = 2u;
            if (u >= kIn + 0.1f) { f.match_phase = static_cast<uint8_t>(FM3D_PHASE_GOAL); f.event_flags |= FM3D_EV_GOAL_HOME; for (int i = 1; i < kAway; ++i) f.players[i].anim_hint = FM3D_ANIM_CELEBRATE; }
        }
        if (scene == 3) {
            touch(kCross); touch(kNod);
            if (u > kNod - 0.25f && u < kNod + 0.2f) f.players[10].anim_hint = f.players[kAway + 3].anim_hint = FM3D_ANIM_HEADER;
            gk.z = leap(u, kSave - 0.30f, 0.42f, 0.6f);
        }
        if (gk.z >= 0.30f) gk.anim_hint = FM3D_ANIM_GK_DIVE;
    }
};

// Twice twenty-four men: the hair of 2005 and that of today, from one metre sixty-eight to two metres.
inline const Look* showcase_men(bool then) {
    static const auto men = [] {
        struct Row { uint8_t skin, color, style, beard; int8_t tall, wide; };
        static constexpr Row a[24] = {
            { 1, HC_BROWN, HS_MEDIUM, BD_NONE, 2, 1 }, { 6, HC_BLACK, HS_DREADS, BD_GOATEE, 1, 2 }, { 0, HC_BLOND, HS_CURTAIN, BD_NONE, 0, 1 }, { 1, HC_DARK, HS_BUZZ, BD_STUBBLE, 3, 1 },
            { 1, HC_LIGHT, HS_BALD, BD_GOATEE, 2, 2 }, { 2, HC_DARK, HS_LONG, BD_STUBBLE, 1, 1 }, { 1, HC_LIGHT, HS_SPIKY, BD_NONE, -1, 0 }, { 4, HC_BLACK, HS_BAND, BD_NONE, -2, 1 },
            { 0, HC_RED, HS_SHORT, BD_NONE, 0, 1 }, { 5, HC_BLACK, HS_LONGCURL, BD_NONE, -2, 0 }, { 1, HC_PLATINUM, HS_MOHAWK, BD_NONE, 1, 1 },
            { 1, HC_BLOND, HS_LONG, BD_NONE, 3, 1 }, { 3, HC_BLACK, HS_SHORT, BD_FULL, 3, 1 }, { 7, HC_BLACK, HS_AFRO, BD_NONE, -1, 1 }, { 1, HC_LIGHT, HS_CURTAIN, BD_STUBBLE, 1, 1 },
            { 1, HC_DARK, HS_RECEDING, BD_NONE, 1, 2 }, { 4, HC_BLACK, HS_CURLY, BD_GOATEE, 0, 1 }, { 1, HC_RED, HS_LONGCURL, BD_NONE, -2, 0 }, { 6, HC_BLACK, HS_BUZZ, BD_GOATEE, 2, 1 },
            { 2, HC_DARK, HS_MEDIUM, BD_FULL, 0, 1 }, { 0, HC_BLOND, HS_SPIKY, BD_NONE, -1, 0 }, { 7, HC_BLACK, HS_BALD, BD_NONE, -2, 1 }, { 2, HC_GREY, HS_SHORT, BD_NONE, 0, 1 }, { 3, HC_BLACK, HS_SHORT, BD_MOUSTACHE, 0, 1 } };
        static constexpr Row b[24] = {
            { 1, HC_BROWN, HS_QUIFF, BD_STUBBLE, 3, 1 }, { 6, HC_BLACK, HS_CURLY, BD_GOATEE, 1, 1 }, { 0, HC_BLOND, HS_QUIFF, BD_NONE, 0, 1 }, { 3, HC_BLACK, HS_SHORT, BD_FULL, 3, 1 },
            { 1, HC_LIGHT, HS_BUZZ, BD_FULL, 2, 2 }, { 7, HC_BLACK, HS_DREADS, BD_NONE, 0, 1 }, { 1, HC_LIGHT, HS_MEDIUM, BD_STUBBLE, -1, 0 }, { 4, HC_BLACK, HS_BAND, BD_NONE, -2, 1 },
            { 0, HC_RED, HS_SHORT, BD_FULL, 0, 1 }, { 1, HC_BLOND, HS_BUN, BD_FULL, 1, 0 }, { 5, HC_BLACK, HS_MOHAWK, BD_STUBBLE, 1, 0 },
            { 1, HC_BLOND, HS_SHORT, BD_NONE, 3, 1 }, { 2, HC_BROWN, HS_MEDIUM, BD_GOATEE, 0, 1 }, { 7, HC_BLACK, HS_AFRO, BD_NONE, 1, 1 }, { 1, HC_LIGHT, HS_QUIFF, BD_STUBBLE, 2, 1 },
            { 1, HC_DARK, HS_SHORT, BD_LONG, 1, 2 }, { 4, HC_BLACK, HS_BUN, BD_FULL, 0, 1 }, { 1, HC_RED, HS_CURLY, BD_NONE, -2, 0 }, { 6, HC_BLACK, HS_BUZZ, BD_GOATEE, 2, 1 },
            { 2, HC_DARK, HS_LONG, BD_FULL, 0, 1 }, { 0, HC_PLATINUM, HS_MEDIUM, BD_NONE, -1, 0 }, { 7, HC_BLACK, HS_BALD, BD_FULL, 1, 2 }, { 2, HC_BLACK, HS_QUIFF, BD_STUBBLE, -1, 1 }, { 3, HC_BLACK, HS_SHORT, BD_MOUSTACHE, 0, 1 } };
        std::array<Look, 48> l;
        for (size_t i = 0; i < 48; ++i) { const Row& c = i < 24 ? a[i] : b[i - 24]; l[i] = { c.skin, c.color, c.style, hash01(static_cast<uint32_t>(i) + 40u) * 2.0f - 1.0f, c.beard, c.color, static_cast<uint8_t>(build_index(c.tall, c.wide)) }; }
        return l;
    }();
    return men.data() + (then ? 0 : 24);
}

// The film: one scene after the other, each fades out of and into the dark.
struct Showcase {
    ShowcaseMatch  match;
    SnapshotBuffer buffer;
    World          world;
    int            scene = -1;
    double         t = 0.0;       // of the match, which begins before its first picture
    bool           russian = false;
    static constexpr float kFade = 0.32f;

    static double length() { double s = 0.0; for (const float q : ShowcaseMatch::kLasts) s += static_cast<double>(q); return s; }
    static double starts(int k) { double s = 0.0; for (int i = 0; i < k; ++i) s += static_cast<double>(ShowcaseMatch::kLasts[i]); return s; }
    double shown() const { return t - static_cast<double>(ShowcaseMatch::kLead); }
    bool   over() const { return scene >= 0 && shown() >= static_cast<double>(ShowcaseMatch::kLasts[scene]) - 1.0e-6; }

    void begin(Scene& s, int k, int w, int h) {
        scene = k; t = 0.0;
        s.season = { ShowcaseMatch::kYear[k], Season::Asked };
        s.options.cast = true; s.options.cast_looks = showcase_men(s.then());
        s.options.home = "PIXELTON"; s.options.away = "BYTEHAM";
        s.options.home_pattern = k == 0 ? KitPattern::Stripes : KitPattern::Plain; s.options.away_pattern = k == 3 ? KitPattern::Hoops : KitPattern::Plain;
        s.options.russian = russian;
        s.extra = nullptr;
        s.options.hud_zoom = Camera::natural_zoom(h);
        s.camera.mode = Camera::Broadcast; s.camera.steps = 0; s.camera.lively = true;
        s.camera.base_zoom = Camera::natural_zoom(h) + (k == 0 ? 0 : 1); // a step nearer than in a match: it is a film
        match.scene = k; match.weather = 0; match.restart();
        buffer.reset(); s.reset();
        while (t + 1.0e-9 < static_cast<double>(ShowcaseMatch::kLead)) step(s, 1.0 / 60.0, w, h);
    }
    void step(Scene& s, double dt, int w, int h) {
        t += dt;
        match.advance(t, [&](const Fm3dMatchFrame& f, double at) { buffer.push(f, at); });
        s.camera.steps = scene == 0 && shown() < 1.75 ? 1 : 0; // the captain from close by, then the whole of his pass
        if (buffer.sample(t, dt, world)) s.update(static_cast<float>(dt), world, w, h);
        bill(s);
    }
    // What is written below: where we are, and what there is to see.
    void bill(Scene& s) const {
        struct Words { float at; const char *title[2], *text[2]; };
        static const Words k[ShowcaseMatch::kScenes][2] = {
            { { 0.4f, { "SEASON 2005/06", "СЕЗОН 2005/06" }, { "captain's armband  -  true heights  -  hair of those years", "повязка капитана  -  настоящий рост  -  причёски тех лет" } }, { 4.2f, { "SEASON 2005/06", "СЕЗОН 2005/06" }, { "painted boards  -  sunlight and long shadows  -  leather boots", "рисованные щиты  -  солнце и длинные тени  -  кожаные бутсы" } } },
            { { 0.5f, { "SEASON 2024/25", "СЕЗОН 2024/25" }, { "four floodlight shadows  -  LED boards  -  rain", "четыре тени от прожекторов  -  LED-борта  -  дождь" } }, { 4.5f, { "SEASON 2024/25", "СЕЗОН 2024/25" }, { "a slide tackle leaves its mark on the wet grass", "подкат оставляет след на мокром газоне" } } },
            { { 0.2f, { "FREE KICK", "ШТРАФНОЙ" }, { "the wall jumps  -  the camera leans in", "стенка подпрыгивает  -  камера приближается" } }, { 4.5f, { "GOAL", "ГОЛ" }, { "the net bulges  -  cameras flash  -  knees and hugs", "сетка вспучивается  -  вспышки камер  -  на коленях к флажку" } } },
            { { 0.3f, { "WINTER", "ЗИМА" }, { "snow  -  the orange ball  -  a worn goalmouth", "снег  -  оранжевый мяч  -  вытоптанная вратарская" } }, { 99.0f, { "", "" }, { "", "" } } } };
        const float u = static_cast<float>(shown()), end = ShowcaseMatch::kLasts[scene];
        const Words& q = k[scene][u >= k[scene][1].at ? 1 : 0];
        Hud::Billing& b = s.billing;
        b.on = true;
        b.t = u - q.at; b.title = pixel_text(q.title[russian]); b.text = pixel_text(q.text[russian]);
        b.dark = std::max(1.0f - u / kFade, (u - (end - kFade)) / kFade);
        b.end = scene + 1 == ShowcaseMatch::kScenes ? u - 3.0f : -1.0f;
        if (b.end >= 0.0f) b.dark = std::max(1.0f - u / kFade, (u - (end - 0.45f)) / 0.45f);
    }
};

} // namespace px
