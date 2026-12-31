// =============================================================================
// telemetry.h - from raw match frames to smooth motion.
//
// The game moves its men 10-18 times a second but repaints far more often, so
// most frames repeat the last position. The buffer keeps only real steps, plays
// them back a little late and blends between them. The delay has a second use:
// a kick is already known before it is shown, so the leg can swing in time.
//
// Both the live game and the built-in demo go through this one path.
// CC0-1.0.
// =============================================================================
#pragma once


#include "../contracts_readonly/fm2006_3d_shm.h"
#include "common.h"

namespace px {

inline constexpr int kMaxMen = static_cast<int>(FM3D_MAX_PLAYERS) + 8; // the 24 of the contract, and room for three officials and four medics

// FM lays its world out in yards: 110 by 75 for an ordinary pitch, a penalty area 18
// deep. The mod's telemetry hands these numbers on and calls them metres. Everything the
// game sends is brought to real metres here, so that players and ball meet the lines
// where the match engine has them: 18 yards are 16.5 m, 10 are 9.15 m, 8 are 7.32 m.
inline constexpr float kYard = 0.9144f;
inline void to_metres(Fm3dMatchFrame& f) {
    for (float* v : { &f.pitch_length_m, &f.pitch_width_m, &f.ball.x, &f.ball.y, &f.ball.vx, &f.ball.vy }) *v *= kYard;
    for (int i = 0; i < f.player_count && i < static_cast<int>(FM3D_MAX_PLAYERS); ++i)
        for (float* v : { &f.players[i].x, &f.players[i].y, &f.players[i].vx, &f.players[i].vy }) *v *= kYard;
}

// -----------------------------------------------------------------------------
// Never trust a frame. Live telemetry has been seen with coordinates that are
// not numbers and with fields that flicker; nothing of that may reach the view.
// -----------------------------------------------------------------------------
struct FrameIssues { int bad_men = 0; bool bad_ball = false; };

inline FrameIssues sanitize(Fm3dMatchFrame& f) {
    FrameIssues out;
    auto finite = [](float v) { return std::isfinite(v) && std::fabs(v) < 1.0e5f; };
    f.pitch_length_m = finite(f.pitch_length_m) ? clampv(f.pitch_length_m, 80.0f, 120.0f) : 105.0f;
    f.pitch_width_m  = finite(f.pitch_width_m) ? clampv(f.pitch_width_m, 40.0f, 90.0f) : 68.0f;
    if (!finite(f.wind_dir_rad)) f.wind_dir_rad = 0.45f;
    if (f.match_phase > FM3D_PHASE_PAUSED) f.match_phase = FM3D_PHASE_LIVE;
    if (f.weather_type > FM3D_WX_FOG) f.weather_type = FM3D_WX_DRY;
    if (f.pitch_condition > FM3D_PITCH_SNOWY) f.pitch_condition = FM3D_PITCH_GOOD;
    if (f.kickoff_hour > 23u) f.kickoff_hour = 15u;
    if (f.month < 1u || f.month > 12u) f.month = 9u;
    if (f.player_count > FM3D_MAX_PLAYERS) f.player_count = static_cast<uint8_t>(FM3D_MAX_PLAYERS);
    const float lx = f.pitch_length_m * 0.5f + 12.0f, ly = f.pitch_width_m * 0.5f + 9.0f;

    Fm3dBall& b = f.ball;
    if (!finite(b.x) || !finite(b.y) || !finite(b.z)) { b.valid = 0u; out.bad_ball = true; }
    if (b.valid) { b.x = clampv(b.x, -lx, lx); b.y = clampv(b.y, -ly, ly); b.z = clampv(b.z, 0.0f, 30.0f); }
    else b.x = b.y = b.z = 0.0f;
    if (b.owner_slot < -1 || b.owner_slot >= static_cast<int32_t>(f.player_count)) b.owner_slot = -1;

    for (int i = 0; i < f.player_count; ++i) {
        Fm3dPlayer& p = f.players[i];
        if (!finite(p.x) || !finite(p.y)) { p.role_flags &= static_cast<uint8_t>(~FM3D_ROLE_ACTIVE); p.x = p.y = 0.0f; ++out.bad_men; }
        p.x = clampv(p.x, -lx, lx);
        p.y = clampv(p.y, -ly, ly);
        p.z = finite(p.z) ? clampv(p.z, 0.0f, 3.0f) : 0.0f;
        p.facing_rad = finite(p.facing_rad) ? wrap_pi(p.facing_rad) : 0.0f;
        if (p.team_side > FM3D_SIDE_LINESMAN) p.team_side = FM3D_SIDE_HOME;
        if (p.anim_hint > FM3D_ANIM_PROTEST) p.anim_hint = FM3D_ANIM_IDLE;
        p.short_name[9] = '\0';
    }
    return out;
}

// -----------------------------------------------------------------------------
// What the view works with at one instant.
// -----------------------------------------------------------------------------
// What the view lets somebody do besides running and kicking, see drama.h.
enum Act : uint8_t { ACT_NONE, ACT_KNEES, ACT_HUG, ACT_CARD, ACT_POINT, ACT_FLAG_UP, ACT_FLAG_OUT, ACT_HOLD, ACT_RAISE, ACT_PLANE, ACT_FISTS, ACT_PUNCH, ACT_HEAD, ACT_FALL, ACT_WIDE, ACT_PUMP, ACT_HUDDLE, ACT_WALL, ACT_PLEAD };

// The captain of the match. The contract names bits 0 to 4 of Fm3dPlayer::role_flags and leaves the others
// free, so its layout stays as it is: a game that sets bit 5 for a man says that he leads his side right
// now. One that never does (every DLL so far) says nothing, and Scene::choose_captains has to guess.
inline constexpr uint8_t kRoleCaptain = 1u << 5;

struct Man {
    uint32_t uid = 0;
    float    x = 0, y = 0, z = 0, vx = 0, vy = 0, facing = 0;
    uint8_t  side = 0, number = 0, role = 0, hint = 0;
    bool     snapped = false; // he jumped here: start afresh, do not slide
    bool     low = false;     // his side has just let one in
    bool     hands = false;   // a keeper who may have picked the ball up
    uint8_t  act = ACT_NONE;  // for how long he has been at it, and which way he looks
    float    act_t = 0.0f, aim = 0.0f;
    uint32_t kit_shirt = 0, kit_trim = 0, kit_shorts = 0, kit_socks = 0, kit_number = 0;
    uint32_t nation = 0, nation2 = 0;
    uint8_t  cm = 0, kg = 0;  // height and weight
    char     name[10] = {};   // plain capitals and small letters, as the telemetry has room for
    bool keeper() const { return (role & FM3D_ROLE_GK) != 0; }
    bool captain() const { return (role & kRoleCaptain) != 0; }
    bool footballer() const { return side == FM3D_SIDE_HOME || side == FM3D_SIDE_AWAY; }
};
struct BallState { float x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0; int owner = -1; bool valid = false; };

struct Touch { // a boot, a head or a glove changing the ball's flight
    double   time = -1.0;
    uint32_t uid = 0;
    float    height = 0.0f, speed = 0.0f, rise = 0.0f, dir = 0.0f;
    float    before = 0.0f; // ball speed just ahead of the touch
    Vec3     ball;          // where the ball was struck, and where the man stood
    Vec2     man;
};

// How a ball is struck, if the game has a word for it: see Drama::listen.
enum Strike : uint8_t { STRIKE_ANY, STRIKE_OVERHEAD, STRIKE_DIVING };

// What the game itself says has happened or is about to, see Px25Event.
struct GameEvent { double at = 0.0; int index = 0; uint16_t id = 0; uint8_t side = 0xFF, slot = 0; }; // `at` on the clock of World::time

struct World {
    bool      live = false, cut = false;
    double    time = 0.0;
    Man       men[kMaxMen];
    int       count = 0;
    BallState ball;
    Touch     next_touch; // the closest one still ahead, or time < 0
    Touch     next_catch; // the same for a ball that ends in a keeper's gloves
    Strike    strike = STRIKE_ANY; // how the touch at strike_at comes about, in the game's own words
    double    strike_at = -1.0;
    bool      spread = false;      // the game says: he blocks it with whatever is in its way
    uint8_t   phase = 0, score_home = 0, score_away = 0;
    bool      score_valid = false;
    uint32_t  clock = 0, events = 0;
    float     length = 105.0f, width = 68.0f;
    uint8_t   weather = 0, wind = 0, turf = 0, hour = 15, month = 9, context = 0;
    int       temp = 15; // degrees
    float     wind_dir = 0.45f;
    uint32_t  capacity = 25000, attendance = 18500;

    const Man* find(uint32_t uid) const { for (int i = 0; i < count; ++i) if (men[i].uid == uid) return &men[i]; return nullptr; }
};

// A short queue in one block of memory: once it stands, nothing more is asked for.
template <class T, size_t N> class Ring {
public:
    bool   empty() const { return n_ == 0; }
    size_t size() const { return n_; }
    void   clear() { n_ = at_ = 0; }
    T&       operator[](size_t i) { return slot_[(at_ + i) % N]; }
    const T& operator[](size_t i) const { return slot_[(at_ + i) % N]; }
    T&       front() { return (*this)[0]; }
    T&       back() { return (*this)[n_ - 1]; }
    const T& back() const { return (*this)[n_ - 1]; }
    void pop_front() { at_ = (at_ + 1) % N; --n_; }
    void push_back(const T& v) { if (n_ == N) pop_front(); slot_[(at_ + n_) % N] = v; ++n_; }
private:
    std::vector<T> slot_ = std::vector<T>(N);
    size_t         at_ = 0, n_ = 0;
};

class SnapshotBuffer {
public:
    void reset() { steps_.clear(); interval_ = 0.066; delay_ = 0.18; touches_.clear(); catches_.clear(); shown_ = -1.0; }
    bool   empty() const { return steps_.empty(); }
    double delay() const { return delay_; }
    double interval() const { return interval_; }
    size_t size() const { return steps_.size(); }
    double newest() const { return steps_.empty() ? -1.0 : steps_.back().time; }

    // `now` is our clock. The frame's own stamp is preferred when both clocks agree.
    void push(const Fm3dMatchFrame& raw, double now) {
        Fm3dMatchFrame f = raw;
        sanitize(f);
        const double stamp = static_cast<double>(f.timestamp_us) * 1.0e-6;
        double       t     = std::fabs(stamp - now) < 0.5 ? stamp : now;
        if (!steps_.empty()) {
            Step& last = steps_.back();
            if (t < last.time - 1.0) { reset(); }                 // the game's clock was restarted
            else {
                repair(f, last.frame);
                if (!moved(last.frame, f)) { refresh(last.frame, f); return; }
                t = std::max(t, last.time + 0.004);
            }
        }
        Step s;
        s.frame = f;
        s.time  = t;
        if (!steps_.empty()) {
            const Step&  p  = steps_.back();
            const double dt = t - p.time;
            s.cut = is_cut(p.frame, f, static_cast<float>(dt));
            if (!s.cut && dt < 0.5) {
                interval_ += (clampv(dt, 0.012, 0.25) - interval_) * (dt > interval_ ? 0.25 : 0.06); // quick to widen, slow to tighten
                find_touch(f, static_cast<float>(dt), t);
                find_catch(f, static_cast<float>(dt), t);
            }
            if (!s.cut && dt > 3.0 * interval_) { // play stood still: wait in place, then take one normal step
                Step hold = p;
                hold.time = t - interval_;
                hold.cut  = false;
                steps_.push_back(hold);
            }
        }
        steps_.push_back(s);
        while (steps_.size() > 40) steps_.pop_front();
        while (!touches_.empty() && touches_.front().time < t - 2.0) touches_.pop_front();
        while (!catches_.empty() && catches_.front().time < t - 2.0) catches_.pop_front();
    }

    bool sample(double now, double dt, World& w) {
        if (steps_.empty()) return false;
        const double want = clampv(interval_ * 1.15 + 0.105, 0.13, 0.30); // one step to blend, the rest is look-ahead
        delay_ += clampv(want - delay_, -0.08 * dt, 0.20 * dt);
        double t = now - delay_;
        if (shown_ >= 0.0 && t < shown_) t = shown_; // time never runs backwards
        bool crossed = false;
        if (shown_ >= 0.0) for (size_t i = 0; i < steps_.size(); ++i) crossed = crossed || (steps_[i].cut && steps_[i].time > shown_ && steps_[i].time <= t);
        while (steps_.size() > 3 && steps_[2].time < t) steps_.pop_front();
        size_t i = 0;
        while (i + 1 < steps_.size() && steps_[i + 1].time <= t) ++i;
        const Step& a = steps_[i];
        const Step& b = i + 1 < steps_.size() ? steps_[i + 1] : a;
        float       k = b.time > a.time ? sat(static_cast<float>((t - a.time) / (b.time - a.time))) : 0.0f;
        if (b.cut) k = 0.0f; // hold the old picture until the new passage of play begins
        blend(a, b, k, w);
        w.time = t;
        w.cut  = crossed;
        w.strike = STRIKE_ANY; w.strike_at = -1.0; w.spread = false;
        shown_ = t;
        w.next_touch = {};
        for (size_t n = 0; n < touches_.size(); ++n) if (touches_[n].time >= t - 1.0e-6) { w.next_touch = touches_[n]; break; }
        w.next_catch = {};
        for (size_t n = 0; n < catches_.size(); ++n) if (catches_[n].time >= t - 1.0e-6) { w.next_catch = catches_[n]; break; }
        w.live = true;
        return true;
    }

private:
    struct Step { Fm3dMatchFrame frame; double time = 0.0; bool cut = false; };

    static const Fm3dPlayer* find(const Fm3dMatchFrame& f, uint32_t uid, int hint) {
        if (hint < f.player_count && f.players[hint].uid == uid) return &f.players[hint];
        for (int i = 0; i < f.player_count; ++i) if (f.players[i].uid == uid) return &f.players[i];
        return nullptr;
    }
    static void repair(Fm3dMatchFrame& f, const Fm3dMatchFrame& last) { // broken values: keep what we knew
        if (!f.ball.valid && last.ball.valid) { const int32_t owner = f.ball.owner_slot; f.ball = last.ball; f.ball.owner_slot = owner; }
        for (int i = 0; i < f.player_count; ++i) {
            Fm3dPlayer& p = f.players[i];
            if (p.role_flags & FM3D_ROLE_ACTIVE) continue;
            if (const Fm3dPlayer* o = find(last, p.uid, i)) { p.x = o->x; p.y = o->y; p.z = o->z; p.facing_rad = o->facing_rad; p.role_flags |= static_cast<uint8_t>(o->role_flags & FM3D_ROLE_ACTIVE); }
        }
    }
    static bool moved(const Fm3dMatchFrame& a, const Fm3dMatchFrame& b) {
        if (a.player_count != b.player_count) return true;
        auto far_ = [](float x0, float y0, float x1, float y1) { return std::fabs(x0 - x1) + std::fabs(y0 - y1) > 0.012f; };
        if (far_(a.ball.x, a.ball.y, b.ball.x, b.ball.y) || std::fabs(a.ball.z - b.ball.z) > 0.012f) return true;
        for (int i = 0; i < a.player_count; ++i)
            if (a.players[i].uid != b.players[i].uid || far_(a.players[i].x, a.players[i].y, b.players[i].x, b.players[i].y)) return true;
        return false;
    }
    static void refresh(Fm3dMatchFrame& a, const Fm3dMatchFrame& b) { // same positions: take the news only
        a.event_flags |= b.event_flags;
        a.match_phase = b.match_phase; a.score_home = b.score_home; a.score_away = b.score_away;
        a.match_clock_sec = b.match_clock_sec; a.context_flags = b.context_flags;
        for (int i = 0; i < a.player_count; ++i) { a.players[i].anim_hint = b.players[i].anim_hint; a.players[i].role_flags = b.players[i].role_flags; }
    }
    static bool jumped(float x0, float y0, float x1, float y1, float dt, float top_speed) {
        const float d = std::hypot(x1 - x0, y1 - y0);
        return d > 1.6f + top_speed * dt;
    }
    static bool is_cut(const Fm3dMatchFrame& a, const Fm3dMatchFrame& b, float dt) { // a new highlight, kick-off, replay
        dt = std::min(dt, 0.35f); // after a pause the men are still where they stood
        int same = 0, jumps = 0;
        for (int i = 0; i < b.player_count; ++i)
            if (const Fm3dPlayer* o = find(a, b.players[i].uid, i)) { ++same; jumps += jumped(o->x, o->y, b.players[i].x, b.players[i].y, dt, 13.0f); }
        if (same < b.player_count / 2) return true;
        const bool ball_jump = a.ball.valid && b.ball.valid && jumped(a.ball.x, a.ball.y, b.ball.x, b.ball.y, dt, 48.0f);
        return jumps * 3 >= same || (ball_jump && jumps >= 3);
    }

    // Step n shows the ball after a touch; the touch itself happened at step n-1.
    void find_touch(const Fm3dMatchFrame& now, float dt, double t) {
        const size_t n = steps_.size();
        if (n < 2 || steps_[n - 1].cut || dt < 0.004f) return;
        const Fm3dMatchFrame &p0 = steps_[n - 2].frame, &p1 = steps_[n - 1].frame;
        const float           d0 = static_cast<float>(steps_[n - 1].time - steps_[n - 2].time);
        if (d0 < 0.004f || !now.ball.valid || !p1.ball.valid || !p0.ball.valid) return;
        const Vec3 v0 = Vec3{ p1.ball.x - p0.ball.x, p1.ball.y - p0.ball.y, p1.ball.z - p0.ball.z } * (1.0f / d0);
        const Vec3 v1 = Vec3{ now.ball.x - p1.ball.x, now.ball.y - p1.ball.y, now.ball.z - p1.ball.z } * (1.0f / dt);
        const float s1 = std::hypot(v1.x, v1.y), change = (v1 - v0).len();
        const bool  flagged = ((now.event_flags & ~p1.event_flags) & FM3D_EV_KICK) != 0;
        if (!(change > 6.5f && s1 > 5.0f) && !(flagged && s1 > 5.0f)) return;
        int   best = -1;
        float bd   = 2.3f;
        for (int i = 0; i < p1.player_count; ++i) {
            const Fm3dPlayer& m = p1.players[i];
            if (m.team_side > FM3D_SIDE_AWAY) continue;
            const float d = std::hypot(m.x - p1.ball.x, m.y - p1.ball.y) - (i == p1.ball.owner_slot ? 0.8f : 0.0f); // whoever had it is the likeliest, however close somebody marks him
            if (d < bd) { bd = d; best = i; }
        }
        if (best < 0 || p1.ball.z > 3.2f) return;
        const double when = t - static_cast<double>(dt);
        if (!touches_.empty() && when - touches_.back().time < 0.12) return;
        touches_.push_back({ when, p1.players[best].uid, p1.ball.z, v1.len(), v1.z, std::atan2(v1.y, v1.x), v0.len(),
                             { p1.ball.x, p1.ball.y, p1.ball.z }, { p1.players[best].x, p1.players[best].y } });
    }

    // Step n is the first one in which a keeper has the ball. When it has slowed down by then, it reached
    // his gloves at step n-1. Far more often the game gives it to him while it is still two metres away:
    // then it will be there as soon as it has flown on to where he is.
    void find_catch(const Fm3dMatchFrame& now, float dt, double t) {
        const size_t n = steps_.size();
        const int    k = now.ball.owner_slot;
        if (n < 2 || steps_[n - 1].cut || dt < 0.004f || k < 0 || k >= now.player_count || !(now.players[k].role_flags & FM3D_ROLE_GK) || now.players[k].team_side > FM3D_SIDE_AWAY) return;
        const Fm3dMatchFrame &p0 = steps_[n - 2].frame, &p1 = steps_[n - 1].frame;
        const float           d0 = static_cast<float>(steps_[n - 1].time - steps_[n - 2].time);
        if (d0 < 0.004f || !now.ball.valid || !p1.ball.valid || !p0.ball.valid) return;
        const int was = p1.ball.owner_slot;
        if (was >= 0 && was < p1.player_count && p1.players[was].uid == now.players[k].uid) return;
        const float before = Vec3{ p1.ball.x - p0.ball.x, p1.ball.y - p0.ball.y, p1.ball.z - p0.ball.z }.len() / d0, after = std::hypot(now.ball.x - p1.ball.x, now.ball.y - p1.ball.y) / dt;
        const Fm3dPlayer* m = find(p1, now.players[k].uid, k);
        if (before < 4.0f || !m || after > 45.0f) return;
        if (after > 0.7f * before) {
            const Fm3dPlayer& q = now.players[k];
            const float tx = q.x - now.ball.x, ty = q.y - now.ball.y, vx = (now.ball.x - p1.ball.x) / dt, vy = (now.ball.y - p1.ball.y) / dt, vz = (now.ball.z - p1.ball.z) / dt, v = std::max(after, 1.0f);
            const float in = (tx * vx + ty * vy) / (v * v), beside = std::fabs(tx * vy - ty * vx) / v;
            if (in < 0.0f || in > 0.45f || beside > 1.3f) return;
            const float z = std::max(0.0f, now.ball.z + vz * in - (now.ball.z > 0.12f ? 4.9f * in * in : 0.0f));
            catches_.push_back({ t + static_cast<double>(in), q.uid, z, after, 0.0f, 0.0f, before, { now.ball.x + vx * in, now.ball.y + vy * in, z }, { q.x, q.y } });
            return;
        }
        if (std::hypot(m->x - p1.ball.x, m->y - p1.ball.y) > 2.6f) return;
        catches_.push_back({ t - static_cast<double>(dt), m->uid, std::max(p1.ball.z, now.ball.z), after, 0.0f, 0.0f, before, { p1.ball.x, p1.ball.y, p1.ball.z }, { m->x, m->y } });
    }

    static void blend(const Step& a, const Step& b, float k, World& w) {
        const Fm3dMatchFrame &f = a.frame, &g = b.frame;
        const float dt = std::max(static_cast<float>(b.time - a.time), 1.0e-3f);
        const bool  move = &a != &b && !b.cut;
        w.count = f.player_count;
        for (int i = 0; i < f.player_count; ++i) {
            const Fm3dPlayer& p = f.players[i];
            const Fm3dPlayer* q = move ? find(g, p.uid, i) : nullptr;
            Man&              m = w.men[i];
            m.uid = p.uid; m.side = p.team_side; m.number = p.shirt_number; m.role = p.role_flags;
            m.hint = (q && k > 0.5f) ? q->anim_hint : p.anim_hint;
            m.kit_shirt = p.kit_primary_rgba; m.kit_trim = p.kit_secondary_rgba; m.kit_shorts = p.kit_shorts_rgba;
            m.kit_socks = p.kit_socks_rgba; m.kit_number = p.kit_number_rgba;
            m.nation = p.nation_id; m.nation2 = p.second_nation_id;
            m.cm = p.height_cm; m.kg = p.weight_kg;
            std::memcpy(m.name, p.short_name, sizeof(m.name));
            m.x = p.x; m.y = p.y; m.z = p.z; m.facing = p.facing_rad; m.vx = m.vy = 0.0f; m.snapped = false;
            if (!q) continue;
            if (jumped(p.x, p.y, q->x, q->y, dt, 13.0f)) { m.snapped = true; if (k > 0.5f) { m.x = q->x; m.y = q->y; m.z = q->z; } continue; }
            m.x = lerpf(p.x, q->x, k); m.y = lerpf(p.y, q->y, k); m.z = lerpf(p.z, q->z, k);
            m.vx = (q->x - p.x) / dt; m.vy = (q->y - p.y) / dt;
            m.facing = p.facing_rad + wrap_pi(q->facing_rad - p.facing_rad) * k;
        }
        BallState& s = w.ball;
        s = {};
        s.valid = f.ball.valid != 0; s.owner = f.ball.owner_slot;
        s.x = f.ball.x; s.y = f.ball.y; s.z = f.ball.z;
        if (move && g.ball.valid && s.valid) {
            s.x = lerpf(f.ball.x, g.ball.x, k); s.y = lerpf(f.ball.y, g.ball.y, k); s.z = lerpf(f.ball.z, g.ball.z, k);
            s.vx = (g.ball.x - f.ball.x) / dt; s.vy = (g.ball.y - f.ball.y) / dt; s.vz = (g.ball.z - f.ball.z) / dt;
        }
        w.phase = f.match_phase; w.score_home = f.score_home; w.score_away = f.score_away;
        w.score_valid = (f.context_flags & FM3D_CTX_SCORE_VALID) != 0;
        w.clock = f.match_clock_sec; w.events = f.event_flags;
        w.length = f.pitch_length_m; w.width = f.pitch_width_m;
        w.weather = f.weather_type; w.wind = f.wind_strength; w.wind_dir = f.wind_dir_rad; w.turf = f.pitch_condition;
        w.hour = f.kickoff_hour; w.month = f.month; w.context = f.context_flags;
        w.temp = (f.context_flags & FM3D_CTX_WX_VALID) ? clampv<int>(f.temperature_c, -30, 45) : 15;
        w.capacity = f.stadium_capacity; w.attendance = f.attendance;
    }

    Ring<Step, 48>    steps_;
    Ring<Touch, 32>   touches_;
    Ring<Touch, 8>    catches_;
    double            interval_ = 0.066, delay_ = 0.18, shown_ = -1.0;
};

} // namespace px
