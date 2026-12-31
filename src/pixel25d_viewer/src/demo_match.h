// =============================================================================
// demo_match.h - a fifteen-second attack, the same every time.
//
// It speaks the contract of the real game: whole match frames, positions that
// change fifteen times a second and are repeated in between, goal and kick
// flags, animation hints. The view cannot tell it from FM 2006, so everything
// seen in the demo has gone through the live code path.
//
//   0.0 dribble through midfield, a sliding tackle comes too late
//   3.0 through ball behind the defence        6.0 cross, over four metres high
//   7.7 volley first time                      8.1 goal, net, celebration
// CC0-1.0.
// =============================================================================
#pragma once

#include "telemetry.h"

namespace px {

struct DemoWeather { uint8_t type, hour, month, turf, wind; int16_t temp; };
inline constexpr DemoWeather kDemoWeather[] = {
    { FM3D_WX_DRY, 15, 5, FM3D_PITCH_GOOD, 1, 19 },            // sunny afternoon
    { FM3D_WX_HEAVY_RAIN, 20, 10, FM3D_PITCH_WATERLOGGED, 2, 8 }, // night, rain, floodlights
    { FM3D_WX_SNOW, 13, 1, FM3D_PITCH_SNOWY, 1, -2 },
    { FM3D_WX_DRY, 20, 10, FM3D_PITCH_GOOD, 1, 12 },           // clear night
    { FM3D_WX_RAIN, 14, 11, FM3D_PITCH_MUDDY, 2, 9 },
};
inline constexpr int kDemoWeatherCount = 5;

// Twenty-four men, a ball and a clock. Those who follow a script are led by the class that
// derives from this one; everybody else keeps his shape around the ball.
class ScriptedMatch {
public:
    static constexpr int kMen = 24, kHome = 0, kAway = 11, kRef = 22, kLines = 23;

    int weather = 0; // index into kDemoWeather

    virtual ~ScriptedMatch() = default;
    void restart() { loop_ = -1; tick_ = 0; }

    // Runs `sink(frame, time)` for every frame the game would have published up to `t`.
    template <class Sink> void advance(double t, Sink sink) {
        const int64_t target = static_cast<int64_t>(std::floor(t * 60.0 + 1.0e-6));
        while (tick_ <= target) {
            simulate(static_cast<double>(tick_) / 60.0);
            sink(frame_, static_cast<double>(tick_) / 60.0);
            ++tick_;
        }
    }
    int loop() const { return loop_; }

protected:
    struct Key { float t, x, y; };
    struct Body { float x = 0, y = 0, vx = 0, vy = 0, face = 0; };

    // ---- the script ----------------------------------------------------------------
    virtual double length() const = 0;                              // of one round, seconds
    virtual int    passage(float) const { return 0; }               // play is cut whenever this changes
    virtual Vec3   ball_path(double t) const = 0;
    virtual bool   leads(int man, float t, Vec2& at) const = 0;     // where the script wants him
    virtual Vec2   station(int man, float t, Vec3 ball) const = 0;  // and where he belongs otherwise
    virtual void   tell(Fm3dMatchFrame& f, float t) const = 0;      // score, events, hints, jumps
    virtual Vec2   official(int man, float, Vec3 b) const { return man == kRef ? Vec2{ b.x * 0.80f - 7.0f, b.y * 0.55f + 6.5f } : Vec2{ clampv(b.x * 0.55f + 20.0f, 0.0f, 51.0f), 35.3f }; }

    virtual DemoWeather sky() const { return kDemoWeather[clampv(weather, 0, kDemoWeatherCount - 1)]; }

    // A stretch of the ball's way, between two moments of a passage.
    enum Way : uint8_t { Still, Fly, Roll, Skid, Carry, Hold }; // Skid: along the ground and hardly slower for it
    struct Leg { int in; float t0, t1; Way way; Vec3 a, b; int man; float swerve = 0.0f; }; // swerve: how far it bends out of the straight line, metres
    Vec3 on_leg(const Leg& l, float u, float t) const { // u: in the passage, t: on the clock of the men
        const float s = clampv(u - l.t0, 0.0f, l.t1 - l.t0), dur = l.t1 - l.t0, k = s / dur;
        switch (l.way) {
            case Still: return l.a;
            case Fly: {
                constexpr float g = 9.81f;
                const float vz = (l.b.z - l.a.z + 0.5f * g * dur * dur) / dur;
                return { lerpf(l.a.x, l.b.x, k), lerpf(l.a.y, l.b.y, k) + l.swerve * std::sin(k * kPi), std::max(0.0f, l.a.z + vz * s - 0.5f * g * s * s) };
            }
            case Roll: { const float r = 1.0f - std::pow(1.0f - k, 1.6f); return { lerpf(l.a.x, l.b.x, r), lerpf(l.a.y, l.b.y, r), 0.0f }; }
            case Skid: return { lerpf(l.a.x, l.b.x, k), lerpf(l.a.y, l.b.y, k), 0.0f };
            case Hold: { Vec2 p; leads(l.man, t, p); return { p.x - 0.7f, p.y, 0.0f }; }
            default: { // at his feet
                Vec2 p, q;
                leads(l.man, t, p); leads(l.man, t + 0.05f, q);
                const Vec2  d = q - p;
                const float n = std::max(d.len(), 1.0e-3f);
                return { p.x + d.x / n * 0.9f, p.y + d.y / n * 0.9f, 0.0f };
            }
        }
    }

    static Vec2 path(const Key* k, size_t n, float t) { // Catmull-Rom through timed points
        if (t <= k[0].t) return { k[0].x, k[0].y };
        for (size_t i = 0; i + 1 < n; ++i) {
            if (t > k[i + 1].t) continue;
            const Key &a = k[i], &b = k[i + 1], &p = k[i ? i - 1 : 0], &q = k[i + 2 < n ? i + 2 : n - 1];
            const float h = b.t - a.t, u = (t - a.t) / h, u2 = u * u, u3 = u2 * u;
            auto axis = [&](float pv, float av, float bv, float nv) {
                const float m0 = i ? (bv - pv) / (b.t - p.t) : (bv - av) / h, m1 = i + 2 < n ? (nv - av) / (q.t - a.t) : (bv - av) / h;
                return (2 * u3 - 3 * u2 + 1) * av + (u3 - 2 * u2 + u) * h * m0 + (-2 * u3 + 3 * u2) * bv + (u3 - u2) * h * m1;
            };
            return { axis(p.x, a.x, b.x, q.x), axis(p.y, a.y, b.y, q.y) };
        }
        return { k[n - 1].x, k[n - 1].y };
    }
    template <size_t N> static Vec2 path(const Key (&k)[N], float t) { return path(k, N, t); }

    Body           body_[kMen];
    Fm3dMatchFrame frame_{};

private:
    void settle(float t) { // everybody to his place, and a few seconds to find it
        const Vec3 b = ball_path(t);
        for (int i = 0; i < 22; ++i) { Vec2 p; if (!leads(i, t, p)) p = station(i, t, b); body_[i] = { p.x, p.y, 0, 0, 0 }; }
        for (int i : { kRef, kLines }) { const Vec2 p = official(i, t, b); body_[i] = { p.x, p.y, 0, 0, 0 }; }
        for (int k = 180; k > 0; --k) move(passage_ ? t : t - static_cast<float>(k) / 60.0f, 1.0f / 60.0f, t);
    }
    void simulate(double T) {
        const int   n = static_cast<int>(std::floor(T / length() + 1.0e-9));
        const float t = static_cast<float>(T - static_cast<double>(n) * length());
        if (n != loop_ || passage(t) != passage_) { // from the top, or another passage of play
            if (n != loop_) next_step_ = 0.0;
            loop_    = n;
            passage_ = passage(t);
            settle(t);
        }
        move(t, 1.0f / 60.0f, t);
        const double s = T - static_cast<double>(n) * length();
        if (s + 1.0e-9 >= next_step_) { // the game's own rhythm: fifteen steps a second
            next_step_ = std::max(next_step_ + 1.0 / 15.0, s - 1.0 / 30.0);
            publish(t);
        }
        frame_.timestamp_us = static_cast<uint64_t>(T * 1.0e6);
    }

    void move(float t, float dt, float seen) { // t may lie before the curtain rises at `seen`
        const Vec3 b = ball_path(std::max(t, seen));
        for (int i = 0; i < kMen; ++i) {
            Vec2       want;
            const bool scripted = leads(i, t, want);
            if (!scripted) want = i < kRef ? station(i, t, b) : official(i, t, b);
            Body& m = body_[i];
            if (scripted) {
                m.vx = (want.x - m.x) / dt; m.vy = (want.y - m.y) / dt;
                if (std::hypot(m.vx, m.vy) > 12.0f) m.vx = m.vy = 0.0f;
                m.x = want.x; m.y = want.y;
            } else {
                Vec2 to = want - Vec2{ m.x, m.y };
                for (int j = 0; j < 22; ++j) { // nobody stands on anybody
                    if (j == i) continue;
                    const Vec2 d = Vec2{ m.x, m.y } - Vec2{ body_[j].x, body_[j].y };
                    const float l = d.len();
                    if (l < 2.3f && l > 1.0e-3f) to = to + d * ((2.3f - l) / l * 1.6f);
                }
                const float dist = to.len(), top = i == kLines ? 6.0f : 7.0f, v = std::min(dist * 1.5f, top);
                const Vec2  goal = dist > 0.25f ? to * (v / dist) : Vec2{};
                const float a = 1.0f - std::exp(-dt * 4.5f);
                m.vx += (goal.x - m.vx) * a; m.vy += (goal.y - m.vy) * a;
                m.x += m.vx * dt; m.y += m.vy * dt;
            }
            m.face = std::hypot(m.vx, m.vy) > 0.35f ? std::atan2(m.vy, m.vx) : std::atan2(b.y - m.y, b.x - m.x);
        }
    }

    void publish(float t) {
        Fm3dMatchFrame&    f = frame_;
        const DemoWeather  w = sky();
        std::memset(&f, 0, sizeof(f));
        f.tick_id         = static_cast<uint32_t>(tick_);
        f.match_clock_sec = 67u * 60u + 12u + static_cast<uint32_t>(t);
        f.pitch_length_m = 105.0f; f.pitch_width_m = 68.0f;
        f.match_phase     = static_cast<uint8_t>(FM3D_PHASE_LIVE);
        f.score_home = 1u; f.score_away = 1u;
        f.player_count    = kMen;
        f.stadium_capacity = 52000u; f.attendance = 48900u; f.away_attendance = 3100u;
        f.stadium_flags   = FM3D_STAD_FLOODLIGHTS | FM3D_STAD_ROOF;
        f.wind_dir_rad = 0.35f; f.temperature_c = w.temp; f.weather_type = w.type; f.wind_strength = w.wind;
        f.pitch_condition = w.turf; f.kickoff_hour = w.hour; f.month = w.month;
        f.context_flags   = FM3D_CTX_WX_VALID | FM3D_CTX_CROWD_VALID | FM3D_CTX_TIME_VALID | FM3D_CTX_SCORE_VALID;

        const Vec3 b = ball_path(t), b1 = ball_path(static_cast<double>(t) + 0.02);
        f.ball.x = b.x; f.ball.y = b.y; f.ball.z = b.z;
        f.ball.vx = (b1.x - b.x) * 50.0f; f.ball.vy = (b1.y - b.y) * 50.0f; f.ball.vz = (b1.z - b.z) * 50.0f;
        f.ball.valid = 1u;
        f.ball.owner_slot = -1;

        static constexpr uint8_t kShirt[22] = { 1, 2, 3, 4, 5, 6, 7, 8, 14, 11, 9, 1, 2, 3, 5, 4, 7, 6, 8, 16, 9, 10 };
        static constexpr const char* kName[22] = { "BRICK", "LANE", "MOSS", "TOWER", "STONE", "GEAR", "SPARK", "DRIFT", "QUILL", "COMET", "FALCON",
                                                   "GLOVE", "RIDGE", "HOLT", "WALL", "FORGE", "TEMPO", "HAMMER", "PIVOT", "SWIFT", "ARROW", "VOLT" };
        struct Colors { uint32_t shirt, trim, shorts, socks, number; };
        static constexpr Colors kKit[5] = {
            { 0xD8262AFFu, 0xF8F6F0FFu, 0x26242EFFu, 0xD8262AFFu, 0x26242EFFu }, // home: red and white stripes, black shorts
            { 0xEC86BEFFu, 0x2B1B30FFu, 0x2B1B30FFu, 0xEC86BEFFu, 0xF8F6F0FFu }, // home keeper: pink, unlike anybody else
            { 0x2F63C9FFu, 0xF4F1E6FFu, 0xF4F1E6FFu, 0x2F63C9FFu, 0xF4F1E6FFu }, // away: blue, white sleeves and shorts
            { 0xF4C321FFu, 0x26242EFFu, 0x26242EFFu, 0xF4C321FFu, 0x26242EFFu }, // away keeper
            { 0x2B2A33FFu, 0xB9E03CFFu, 0x2B2A33FFu, 0x2B2A33FFu, 0xF4F1E6FFu }, // officials
        };
        for (int i = 0; i < kMen; ++i) {
            Fm3dPlayer& p = f.players[i];
            const Body& m = body_[i];
            const bool  man = i < 22, away = i >= kAway && man, gk = i == 0 || i == kAway;
            p.x = m.x; p.y = m.y; p.vx = m.vx; p.vy = m.vy; p.facing_rad = m.face;
            p.team_side = static_cast<uint8_t>(i == kRef ? FM3D_SIDE_REFEREE : (i == kLines ? FM3D_SIDE_LINESMAN : (away ? FM3D_SIDE_AWAY : FM3D_SIDE_HOME)));
            const Colors& c = kKit[man ? (away ? 2 : 0) + (gk ? 1 : 0) : 4];
            p.kit_primary_rgba = c.shirt; p.kit_secondary_rgba = c.trim; p.kit_shorts_rgba = c.shorts; p.kit_socks_rgba = c.socks; p.kit_number_rgba = c.number;
            p.uid = 700100u + static_cast<uint32_t>(i) * 37u;
            p.shirt_number = man ? kShirt[i] : uint8_t{ 0 };
            if (man) std::strncpy(p.short_name, kName[i], sizeof(p.short_name) - 1);
            p.role_flags = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (gk ? FM3D_ROLE_GK : 0));
            p.nation_id = 765u; p.height_cm = 180u; p.weight_kg = 76u;
            const float v = std::hypot(m.vx, m.vy);
            p.anim_hint = static_cast<uint8_t>(v > 4.6f ? FM3D_ANIM_SPRINT : (v > 1.7f ? FM3D_ANIM_JOG : (v > 0.22f ? FM3D_ANIM_WALK : FM3D_ANIM_IDLE)));
        }
        tell(f, t);
        if (f.ball.owner_slot >= 0) f.players[f.ball.owner_slot].role_flags |= FM3D_ROLE_HAS_BALL;
    }

protected:
    // Whoever is within reach of a ball that is not too high.
    int nearest_to_ball(const Fm3dMatchFrame& f, float reach, int but = -1) const {
        int   who = -1;
        for (int i = 0; i < 22; ++i) {
            const float d = std::hypot(f.players[i].x - f.ball.x, f.players[i].y - f.ball.y);
            if (d < reach && f.ball.z < 2.2f && i != but) { reach = d; who = i; }
        }
        return who;
    }

private:
    int64_t tick_ = 0;
    double  next_step_ = 0.0;
    int     loop_ = -1, passage_ = 0;
};

class DemoMatch final : public ScriptedMatch {
public:
    static constexpr double kLoop = 15.0, kPassAt = 3.0, kCrossAt = 6.0, kVolleyAt = 7.7, kGoalAt = 8.12;
    static constexpr int    kCarrier = 7, kWinger = 9, kScorer = 10, kSlider = kAway + 6, kKeeper = kAway;

    // Exact positions, for tests that measure what the view made of them.
    Vec3 ball_at(double t) const { return ball_path(t); }

protected:
    double length() const override { return kLoop; }

    // ---- the leading men, by the clock ----------------------------------------
    static Vec2 carrier(float t) {
        static constexpr Key k[] = { { -1.0f, -21, 8 }, { 0, -15.5f, 9.0f }, { 1.0f, -10.0f, 10.2f }, { 1.9f, -5.6f, 7.2f }, { 2.6f, -2.2f, 3.4f }, { 3.0f, 0.2f, 2.0f }, { 3.7f, 3.4f, 1.0f }, { 5.5f, 14, -1 }, { 8.1f, 30, -2 }, { 10.4f, 42, -17 }, { 11.6f, 44.2f, -22.5f }, { 15, 44.6f, -23.4f } };
        return path(k, t);
    }
    static Vec2 winger(float t) {
        static constexpr Key k[] = { { -1.0f, -6, -17 }, { 1.5f, 1.5f, -16.0f }, { 3.0f, 8.5f, -13.5f }, { 4.45f, 20.2f, -17.0f }, { 5.2f, 26.8f, -19.6f }, { 6.0f, 33.6f, -21.2f }, { 6.8f, 37.8f, -20.6f }, { 8.2f, 41.0f, -18.0f }, { 9.6f, 45.0f, -22.0f }, { 10.8f, 47.0f, -25.6f }, { 15, 47.4f, -26.0f } };
        return path(k, t);
    }
    static Vec2 scorer(float t) {
        static constexpr Key k[] = { { -1.0f, 6, 7 }, { 2.0f, 13, 6 }, { 4.0f, 21, 6.5f }, { 6.0f, 32.5f, 6.0f }, { 7.0f, 38.8f, 3.6f }, { 7.7f, 42.0f, 1.4f }, { 8.1f, 43.4f, 0.4f }, { 8.8f, 45.2f, -4.0f }, { 9.8f, 47.6f, -14.0f }, { 10.7f, 48.6f, -22.6f }, { 11.15f, 48.9f, -26.4f }, { 11.6f, 49.1f, -28.9f }, { 12.2f, 49.2f, -30.0f }, { 15, 49.2f, -30.2f } }; // the last metres on his knees
        return path(k, t);
    }
    static Vec2 slider(float t) {
        static constexpr Key k[] = { { -1.0f, 5, 2.0f }, { 0.6f, 1.5f, 3.6f }, { 1.5f, -2.2f, 8.6f }, { 1.95f, -4.4f, 11.6f }, { 2.7f, -6.0f, 12.9f }, { 3.6f, -5.4f, 12.0f }, { 6.0f, 6, 7 }, { 8.0f, 17, 5 }, { 15, 16, 6 } };
        return path(k, t);
    }
    static Vec2 keeper(float t) {
        static constexpr Key k[] = { { -1.0f, 47.5f, 0.0f }, { 3.0f, 47.8f, -0.2f }, { 5.2f, 50.2f, -1.4f }, { 6.2f, 51.0f, -1.5f }, { 7.2f, 51.1f, 0.2f }, { 7.72f, 51.0f, 0.5f }, { 8.12f, 50.0f, -1.2f }, { 8.4f, 49.7f, -1.7f }, { 9.6f, 49.7f, -1.7f }, { 11.5f, 50.2f, -1.0f }, { 15, 50.6f, -0.6f } };
        return path(k, t);
    }
    static float keeper_leap(float t) { const float u = (t - 7.74f) / 0.46f; return u > 0.0f && u < 1.0f ? 1.05f * 4.0f * u * (1.0f - u) : 0.0f; }
    static Vec2 marker(float t) { // the full back who chases the winger
        static constexpr Key k[] = { { -1.0f, 16, -14 }, { 3.0f, 17.5f, -13.0f }, { 4.4f, 20.6f, -14.0f }, { 5.4f, 25.2f, -16.2f }, { 6.1f, 29.4f, -17.6f }, { 7.0f, 34.4f, -15.4f }, { 9.0f, 41, -9 }, { 15, 40, -6 } }; // a step too slow all the way
        return path(k, t);
    }
    static Vec2 stopper(float t) { // the centre back who loses the scorer
        static constexpr Key k[] = { { -1.0f, 19, 4.5f }, { 4.0f, 27, 5 }, { 6.0f, 37, 4.6f }, { 7.0f, 41.6f, 4.0f }, { 7.7f, 44.0f, 3.9f }, { 8.4f, 45.6f, 4.4f }, { 10.5f, 46, 5 }, { 15, 45, 5.5f } };
        return path(k, t);
    }

    Vec3 ball_path(double td) const override {
        const float t = static_cast<float>(td);
        auto ahead = [](Vec2 (*who)(float), float at, float reach) {
            const Vec2  p = who(at), q = who(at + 0.05f), d = q - p;
            const float l = std::max(d.len(), 1.0e-3f);
            return Vec2{ p.x + d.x / l * reach, p.y + d.y / l * reach };
        };
        constexpr float tp = static_cast<float>(kPassAt), tc = static_cast<float>(kCrossAt), tv = static_cast<float>(kVolleyAt), tg = static_cast<float>(kGoalAt);
        constexpr float control = 4.62f;
        if (t <= tp) { const Vec2 b = ahead(carrier, t, 0.9f); return { b.x, b.y, 0.0f }; }
        if (t <= control) { // hit hard, slows on the grass, two small hops
            const Vec2  a = ahead(carrier, tp, 0.9f), b = ahead(winger, control, 0.95f);
            const float u = (t - tp) / (control - tp), s = 1.0f - std::pow(1.0f - u, 1.45f);
            const float hop = u < 0.30f ? 0.40f * std::sin(u / 0.30f * kPi) : (u < 0.48f ? 0.12f * std::sin((u - 0.30f) / 0.18f * kPi) : 0.0f);
            return { lerpf(a.x, b.x, s), lerpf(a.y, b.y, s), hop };
        }
        if (t <= tc) { const Vec2 b = ahead(winger, t, 0.95f); return { b.x, b.y, 0.0f }; }
        const Vec2      from = ahead(winger, tc, 0.95f), at_foot = ahead(scorer, tv, 0.85f);
        constexpr float zv = 0.60f, g = 9.81f;
        if (t <= tv) {
            const float dur = tv - tc, s = t - tc, u = s / dur, vz = (zv - 0.1f + 0.5f * g * dur * dur) / dur;
            return { lerpf(from.x, at_foot.x, u), lerpf(from.y, at_foot.y, u) - 1.3f * std::sin(u * kPi), 0.1f + vz * s - 0.5f * g * s * s };
        }
        constexpr float line = 52.5f, yg = -2.55f, zg = 1.80f; // the top far corner
        const float     dur = tg - tv, vz = (zg - zv + 0.5f * g * dur * dur) / dur;
        if (t <= tg) {
            const float s = t - tv, u = s / dur;
            return { lerpf(at_foot.x, line, u), lerpf(at_foot.y, yg, u), zv + vz * s - 0.5f * g * s * s };
        }
        const float s = t - tg, stop = 0.07f; // into the net, held, dropped
        if (s < stop) return { line + 1.70f * s / stop, yg - 0.30f * s / stop, zg - 0.04f };
        const float f = s - stop, fall = std::sqrt(2.0f * zg / g);
        float       z = zg - 0.5f * g * f * f;
        if (f > fall) { const float r = f - fall, v = 2.1f; z = r < 2.0f * v / g ? v * r - 0.5f * g * r * r : 0.0f; }
        return { line + 1.70f - 0.30f * smooth01(f / 1.2f), yg - 0.30f + 0.35f * smooth01(f / 1.4f), std::max(z, 0.0f) };
    }

    // ---- everybody else keeps his shape around the ball -------------------------
    Vec2 station(int i, float t, Vec3 b) const override {
        const float bx = b.x, by = b.y, party = t - static_cast<float>(kGoalAt) - 0.35f;
        const Vec2  drift = { 0.7f * std::sin(t * 0.8f + static_cast<float>(i) * 1.7f), 0.7f * std::cos(t * 0.63f + static_cast<float>(i) * 2.3f) };
        static constexpr struct { float kx, ox, ky, oy; } S[22] = {
            { 0.10f, -44.5f, 0.06f, 0 }, { 0.72f, -10, 0.12f, 21 }, { 0.72f, -9, 0.12f, -16.0f }, { 0.62f, -21, 0.18f, 7.5f }, { 0.62f, -22, 0.18f, -7 }, { 0.74f, -7, 0.20f, -1 },
            { 0.78f, 3, 0.10f, 20 }, { 0, 0, 0, 0 }, { 0.78f, -2, 0.22f, -6.5f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
            { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0.50f, 21, 0.10f, 18 }, { 0, 0, 0, 0 }, { 0.50f, 20.5f, 0.12f, -5 }, { 0.58f, 13, 0.12f, -9.5f },
            { 0, 0, 0, 0 }, { 0.60f, 11, 0.20f, -3 }, { 0.58f, 10, 0.12f, 14.5f }, { 0.36f, -7, 0.14f, 6 }, { 0.36f, -11, 0.14f, -7 },
        };
        if (party > 0.0f && i < kAway && i != 0) { // run to the man of the moment, each to his own place
            const Vec2  s = scorer(t);
            const float a = kPi * (0.16f + 0.115f * static_cast<float>(i));
            return { s.x - 4.4f * std::cos(a * 0.8f) - 1.6f, s.y + 1.2f + 3.8f * std::sin(a) };
        }
        const auto& s = S[i];
        Vec2        p = { clampv(bx * s.kx + s.ox, -47.5f, 47.0f), clampv(by * s.ky + s.oy, -32.0f, 32.0f) };
        if (party > 0.0f && i > kAway) p.x = lerpf(p.x, p.x * 0.55f + 9.0f, sat(party / 5.0f)); // back to halfway, slowly
        return p + drift;
    }

    bool leads(int i, float t, Vec2& at) const override {
        switch (i) {
            case kCarrier:  at = carrier(t); return true;
            case kWinger:   at = winger(t); return true;
            case kScorer:   at = scorer(t); return true;
            case kSlider:   at = slider(t); return true;
            case kKeeper:   at = keeper(t); return true;
            case kAway + 1: at = marker(t); return true;
            case kAway + 3: at = stopper(t); return true;
            default:        return false;
        }
    }

    void tell(Fm3dMatchFrame& f, float t) const override {
        const bool scored = t >= static_cast<float>(kGoalAt), party = t >= static_cast<float>(kGoalAt) + 0.12f;
        if (party) f.match_phase = static_cast<uint8_t>(FM3D_PHASE_GOAL);
        f.score_home = scored ? 2u : 1u;
        if (party && t < static_cast<float>(kGoalAt) + 4.5f) f.event_flags |= FM3D_EV_GOAL_HOME;
        for (double k : { kPassAt, kCrossAt, kVolleyAt }) if (t > static_cast<float>(k) && t <= static_cast<float>(k) + 1.0f / 15.0f + 0.002f) f.event_flags |= FM3D_EV_KICK;
        f.ball.owner_slot = nearest_to_ball(f, 1.7f, kSlider);
        if (t > 1.55f && t < 2.05f) f.players[kSlider].anim_hint = FM3D_ANIM_TACKLE;
        Fm3dPlayer& gk = f.players[kKeeper];
        gk.z = keeper_leap(t);
        if (gk.z >= 0.30f) gk.anim_hint = FM3D_ANIM_GK_DIVE;
        if (party) for (int i = 1; i < kAway; ++i) f.players[i].anim_hint = FM3D_ANIM_CELEBRATE;
    }
};

} // namespace px
