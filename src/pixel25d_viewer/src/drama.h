// =============================================================================
// drama.h - what happens round the play and is told by nobody.
//
// Football Manager plays a match back from a list of events: corner, throw-in, goal
// kick, offside, free kick, penalty, who takes them and when. The DLL passes it on
// (Px25Event), and what the game says counts. The telemetry alone, without that
// list, has no word for any of it; then the same is read off the numbers: a ball
// that lies still on the touchline is a throw-in, a booking that was not there a
// moment ago is a card in the referee's hand, a pass to a man beyond the last
// defender followed by a stop is a flag.
//
// One thing is added for the eye. After a goal the game lets its men stand where
// they are until the next highlight begins. In a live match the scorer runs to the
// corner instead, slides on his knees, spreads his arms or pumps his fist, and those
// nearest to him run after him; now and then they put their heads together in a ring. As
// soon as the game cuts to the next passage every man is where it says he is.
// CC0-1.0.
// =============================================================================
#pragma once

#include "goal.h"
#include "telemetry.h"

namespace px {

struct Restart {
    enum Kind : uint8_t { None, Throw, Corner, GoalKick, Penalty, KickOff, FreeKick };
    Kind     kind = None;
    bool     told = false; // by the game, not guessed
    float    age = 0.0f;   // seconds since the ball came to rest
    uint32_t taker = 0;
    Vec2     at;
};

struct DramaCues {
    float    goal_age = 99.0f;
    int      goal_side = 0;
    uint32_t scorer = 0;
    bool     live = false;          // a real match: its men stand still after a goal
    bool     offside_call = false;  // the video referee has just found one
    const GameEvent* events = nullptr; // what the game says, the oldest first
    int      event_count = 0;
    bool     told = false;          // the game does say it: no guessing about offside
};

class Drama {
public:
    Restart  restart;
    struct Card { uint32_t who = 0; bool red = false, second = false; float t = 99.0f; } card; // being shown now while t < kCardTime
    struct Flag { uint32_t who = 0; bool offside = false; float t = 99.0f, aim = 0.0f; } flag;
    int      cards_shown = 0, offsides = 0, throws = 0, corners = 0, penalties = 0, slides = 0, parties = 0; // since the start: the tests look here
    int      told = 0, saves = 0, told_restarts = 0; // how much of it came from the game
    int      punches = 0, planes = 0, fists = 0, wides = 0, pumps = 0, huddles = 0, strikes = 0;
    struct Knock { float t = 99.0f, y = 0.0f, z = 0.0f, power = 0.0f; int goal = 0; bool bar = false; } knock; // the ball against post or bar, and how long ago
    int      knocks = 0, sighs = 0, falls = 0, walls = 0, pleas = 0; // walls that jumped; men who lifted an arm or both palms
    float    save_in = -1.0f;       // seconds until the keeper acts, as the game says; negative when there is nothing
    bool     save_high = false, rooted = false, woodwork = false; // over the bar with it; he does not even move; post or bar was hit just now

    static constexpr float kCardTime = 2.7f, kFlagTime = 2.6f, kThrowSign = 1.4f, kKneesTime = 2.5f, kSighTime = 1.55f, kFallTime = 1.16f, kPleaTime = 1.5f;

    bool card_up() const { return card.t < kCardTime && card.t > 0.24f; }
    bool card_red() const { return card.red && (!card.second || card.t > 1.35f); } // a second booking: first the yellow one, then the red one
    bool partying() const { return party_; }

    void reset() { *this = Drama{}; }

    void update(float dt, World& w, const DramaCues& c) {
        since_cut_ = w.cut ? 0.0f : since_cut_ + dt;
        if (w.cut) { restart = {}; still_ = 0.0f; end_party(); watch_n_ = 0; card.t = flag.t = 99.0f; pointing_ = 0.0f; sliding_ = false; }
        for (int i = 0; i < w.count; ++i) if (w.men[i].keeper() && w.men[i].footballer()) defends_[w.men[i].x > 0.0f] = w.men[i].side;
        const bool replay = w.phase == FM3D_PHASE_REPLAY;
        listen(dt, w, c);
        see_ball(dt, w, c.told);
        see_hands(dt, w, c.told);
        see_cards(dt, w);
        see_woodwork(dt, w);
        see_misses(dt, w, c);
        see_falls(dt, w);
        see_offside(dt, w, c);
        officials(dt, w, c);
        see_wall(dt, w);
        plead(dt, w, c);
        takers(dt, w);
        if (replay || restart.kind == Restart::KickOff || kicked_off_) { end_party(); sliding_ = false; top_speed_ = 0.0f; } // joy belongs to the moment itself: not to its repetition, and not to what comes after it
        else celebrate(dt, w, c);
    }
    bool kicked_off() const { return kicked_off_ || restart.kind == Restart::KickOff; }

    // Where a side is going: +1 to the right, -1 to the left.
    float attack(int side) const { return defends_[1] == static_cast<uint8_t>(side) ? -1.0f : 1.0f; }

private:
    static float speed_of(const Man& m) { return std::hypot(m.vx, m.vy); }

    // ---- the game's own words ------------------------------------------------------------
    void listen(float dt, World& w, const DramaCues& c) {
        word_age_ += dt; rooted_ -= dt; rooted = rooted_ > 0.0f; woodwork = false; save_in = -1.0f; taken_in_ = 99.0f; kicked_off_ = false;
        punch_t_ += dt; fouled_ += dt;
        for (int i = 0; i < c.event_count; ++i) {
            const GameEvent& e = c.events[i];
            const float in = static_cast<float>(e.at - w.time);
            if (in < -1.6f || in > 3.0f) continue;
            // How somebody strikes it. The DLL of today keeps these to itself; one that passes them on is understood.
            const Strike how = e.id == 81 || e.id == 105 || e.id == 119 || e.id == 839 || e.id == 840 ? STRIKE_OVERHEAD : (e.id == 92 || e.id == 110 || e.id == 124 ? STRIKE_DIVING : STRIKE_ANY);
            if (how != STRIKE_ANY && in > -0.35f && (w.strike == STRIKE_ANY || std::fabs(in) < std::fabs(static_cast<float>(w.strike_at - w.time)))) { w.strike = how; w.strike_at = e.at; }
            if (e.id == 167 && in > -0.10f && in < 0.45f) w.spread = true; // EVENT_GOALKEEPER_BLOCK
            const bool taken = (e.id >= 59 && e.id <= 64) || e.id == 141 || e.id == 496 || e.id == 497;
            const bool save  = (e.id >= 163 && e.id <= 167) || e.id == 404 || e.id == 406 || (e.id >= 463 && e.id <= 466) || e.id == 482 || (e.id >= 488 && e.id <= 491) || (e.id >= 512 && e.id <= 514) || e.id == 595 || e.id == 597 || e.id == 598;
            if (taken && in > -0.05f) taken_in_ = std::min(taken_in_, in);
            if ((e.id == 163 || e.id == 404) && in > -0.05f && in < 0.16f && punch_t_ > 1.2f) { punch_t_ = 0.0f; ++punches; } // with his fists
            if (save && in > -0.10f && in < 0.6f && (save_in < 0.0f || in < save_in)) { save_in = std::max(in, 0.0f); save_high = e.id == 488 || e.id == 490; }
            if (in > 0.0f) continue; // still to come
            const uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(e.index)) << 16) | e.id;
            bool heard = false;
            for (uint64_t k : heard_) heard = heard || k == key;
            if (heard) continue;
            heard_[heard_n_++ % 48] = key;
            if (since_cut_ < 0.10f && in < -0.5f) continue; // of the passage before
            ++told; saves += save; strikes += how != STRIKE_ANY;
            if (e.id == 405) rooted_ = 0.8f;
            if (e.id == 52) kicked_off_ = true;
            if (e.id >= 136 && e.id <= 139) woodwork = true;
            if (e.id >= 168 && e.id <= 180) { fouled_ = 0.0f; if (e.side <= 1) complain(w, w.ball.x, w.ball.y, e.side ^ 1, nearest_of(w, e.side, w.ball.x, w.ball.y, 6.0f)); }
            if (e.id < 52 || e.id > 58) continue;
            static constexpr Restart::Kind kKind[7] = { Restart::KickOff, Restart::Corner, Restart::Throw, Restart::GoalKick, Restart::FreeKick, Restart::FreeKick, Restart::Penalty };
            word_ = kKind[e.id - 52]; word_side_ = e.side <= 1 ? e.side : -1; word_age_ = 0.0f;
            if (e.id == 56) { call_offside(w, w.ball.x, w.ball.y, word_side_); if (word_side_ >= 0) word_side_ ^= 1; } // the side that was caught does not get the ball
            if (restart.kind == word_) { told_restarts += !restart.told; restart.told = true; word_ = Restart::None; continue; } // the ball lay there already
            restart = {}; still_ = 0.0f; // whatever lay still before is over
            sign(w, word_, w.ball.x, w.ball.y, word_side_ >= 0 ? attack(word_side_) : 0.0f);
        }
    }
    // The referee shows where it goes on, for a throw-in his assistant does.
    void sign(const World& w, Restart::Kind kind, float x, float y, float dir) {
        const float gx = (x > 0.0f ? 1.0f : -1.0f) * w.length * 0.5f, cy = (y > 0.0f ? 1.0f : -1.0f) * w.width * 0.5f;
        if (kind == Restart::Throw) raise(w, x, y, false, dir >= 0.0f ? 0.0f : kPi);
        else if (kind != Restart::KickOff && kind != Restart::None) {
            pointing_ = kind == Restart::Penalty ? 2.4f : 1.3f;
            point_at_ = kind == Restart::Corner ? Vec2{ gx, cy } : (kind == Restart::GoalKick ? Vec2{ gx * 0.9f, 0.0f } : (kind == Restart::Penalty ? Vec2{ gx - (x > 0.0f ? 11.0f : -11.0f), 0.0f } : Vec2{ x + dir * 30.0f, y }));
        }
    }
    void call_offside(const World& w, float x, float y, int caught = -1) { // caught: the side whose man stood there
        if (flag.t <= kFlagTime) return;
        ++offsides; watch_n_ = 0; raise(w, x, y, true, 0.0f);
        if (caught < 0) caught = attack(0) * x > 0.0f ? 0 : 1; // nobody says so: those who attack this goal
        complain(w, x, y, caught ^ 1, nearest_of(w, caught, x, y, 14.0f));
    }

    // ---- a ball at rest ---------------------------------------------------------------
    void see_ball(float dt, const World& w, bool game_tells) {
        const BallState& b = w.ball;
        if (!b.valid) return;
        const float v = std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz);
        still_ = v < 0.35f && b.z < 0.7f ? still_ + dt : 0.0f;
        if (restart.kind != Restart::None) {
            restart.age += dt;
            if (!restart.taker || restart.age < 3.0f) { // whoever stands there when it matters will take it
                const Man* now = restart.taker ? w.find(restart.taker) : nullptr;
                float      best = 2.2f;
                if (!now || std::hypot(now->x - b.x, now->y - b.y) > 1.6f)
                    for (int i = 0; i < w.count; ++i) { const float d = std::hypot(w.men[i].x - b.x, w.men[i].y - b.y); if (w.men[i].footballer() && d < best && (back_uid_ != w.men[i].uid)) { best = d; restart.taker = w.men[i].uid; } }
            }
            if (v > 1.6f || std::hypot(b.x - restart.at.x, b.y - restart.at.y) > 1.2f) restart = {};
            return;
        }
        if (still_ < 0.20f || since_cut_ < 0.15f) return;
        const float hl = w.length * 0.5f, hw = w.width * 0.5f, ax = std::fabs(b.x), ay = std::fabs(b.y);
        if (ax > hl + 0.6f || ay > hw + 0.9f) return; // in the net or in the crowd
        int   near_ = -1, box = 0;
        float best = 2.2f;
        for (int i = 0; i < w.count; ++i) {
            const Man& m = w.men[i];
            if (!m.footballer()) continue;
            const float d = std::hypot(m.x - b.x, m.y - b.y);
            if (d < best) { best = d; near_ = i; }
            if (!m.keeper() && std::fabs(m.x) > hl - 16.0f && m.x * b.x > 0.0f && std::fabs(m.y) < 19.5f) ++box;
        }
        Restart r;
        r.at = { b.x, b.y };
        const bool said = word_ != Restart::None && word_age_ < 25.0f; // fits the place, or it was about something else
        if (said && ((word_ == Restart::Throw && ay > hw - 2.0f) || (word_ == Restart::Corner && ax > hl - 3.0f && ay > hw - 3.0f) || (word_ == Restart::GoalKick && ax > hl - 8.0f && ay < 11.0f) ||
                     (word_ == Restart::Penalty && std::fabs(ax - (hl - 11.0f)) < 1.6f && ay < 1.5f) || (word_ == Restart::KickOff && ax < 1.5f && ay < 1.5f) || (word_ == Restart::FreeKick && ax < hl - 1.0f && ay < hw - 0.5f))) { r.kind = word_; r.told = true; }
        else if (ax > hl - 1.7f && ay > hw - 1.7f) r.kind = Restart::Corner;
        else if (ay > hw - 0.75f) r.kind = Restart::Throw;
        else if (std::fabs(ax - (hl - 11.0f)) < 0.8f && ay < 0.6f && box <= 1) r.kind = Restart::Penalty;
        else if (ax < 0.7f && ay < 0.7f) r.kind = Restart::KickOff;
        else if (std::fabs(ax - (hl - 5.5f)) < 0.7f && ay < 9.6f && near_ >= 0 && w.men[near_].keeper()) r.kind = Restart::GoalKick; // on the edge of the small box, not in his hands
        else if (still_ > 0.75f && !game_tells) r.kind = Restart::FreeKick; // a man may well stop the ball for a moment; the game would have said that it is a free kick
        else return;
        if (r.kind == Restart::FreeKick && !r.told && near_ >= 0 && w.men[near_].uid == hands_) return; // the keeper simply has it
        if (near_ < 0 && !r.told && r.kind != Restart::Penalty && r.kind != Restart::KickOff && r.kind != Restart::Corner) return;
        word_ = Restart::None;
        r.taker = near_ >= 0 ? w.men[near_].uid : 0u;
        r.age   = still_;
        restart = r;
        told_restarts += r.told;
        throws += r.kind == Restart::Throw; corners += r.kind == Restart::Corner; penalties += r.kind == Restart::Penalty;
        if (r.told && near_ >= 0) { // it was shown at once; whose ball it is, those who take it know best
            const float dir = attack(w.men[near_].side);
            if (r.kind == Restart::Throw) flag.aim = dir > 0.0f ? 0.0f : kPi;
            if (r.kind == Restart::FreeKick) point_at_ = { b.x + dir * 30.0f, b.y };
        }
        if (!r.told || r.kind == Restart::Penalty) sign(w, r.kind, b.x, b.y, near_ >= 0 ? attack(w.men[near_].side) : (b.x > 0.0f ? 1.0f : -1.0f)); // else he has shown it already
    }

    // ---- a keeper's hands ----------------------------------------------------------------
    // The game does not say whether he has picked it up. From a foe, or out of the air, he
    // may; what one of his own plays back to his feet stays at his feet.
    void see_hands(float dt, World& w, bool game_tells) {
        const Touch& t = w.next_touch;
        if (w.cut) { hands_ = 0; hand_side_ = 9; }
        if (!game_tells && t.time > 0.0 && t.time != fist_touch_ && t.time - w.time < 0.15) { // fists or gloves? a high ball that goes back where it came from was punched
            fist_touch_ = t.time;
            const Man* m = w.find(t.uid);
            const bool held = w.next_catch.time > 0.0 && w.next_catch.uid == t.uid && std::fabs(w.next_catch.time - t.time) < 0.25; // it stays with him
            if (!held && m && m->footballer() && m->keeper() && t.height > 1.75f && t.before > 6.0f && t.speed > 8.0f && std::cos(t.dir) * (m->x > 0.0f ? -1.0f : 1.0f) > 0.35f && punch_t_ > 1.2f) { punch_t_ = 0.0f; ++punches; }
        }
        if (t.time > 0.0 && t.time != hand_touch_ && t.time - w.time < 0.03) {
            hand_touch_ = t.time;
            if (const Man* m = w.find(t.uid); m && m->footballer()) {
                if (!m->keeper() || punch_t_ < 0.5f) hands_ = 0; else take(w, *m, t.height > 1.1f || t.before > 14.0f);
                hand_side_ = m->side;
            }
        }
        const Man* has = w.ball.owner >= 0 && w.ball.owner < w.count ? &w.men[w.ball.owner] : nullptr;
        if (has && has->footballer()) { if (has->keeper() && has->uid != hands_ && hand_side_ != has->side) take(w, *has, false); hand_side_ = has->side; }
        loose_ = has && has->uid == hands_ ? 0.0f : loose_ + dt;
        if (loose_ > 0.5f || restart.kind == Restart::GoalKick || restart.kind == Restart::FreeKick) hands_ = 0;
        for (int i = 0; i < w.count; ++i) {
            Man& m = w.men[i];
            if (!m.keeper() || !m.footballer()) continue;
            m.hands = m.uid == hands_;
            if (punch_t_ < 0.42f && m.x * w.ball.x > 0.0f && w.length * 0.5f - std::fabs(m.x) < 18.0f) give(m, ACT_PUNCH, punch_t_, std::atan2(w.ball.y - m.y, w.ball.x - m.x));
        }
    }
    void take(const World& w, const Man& m, bool surely) {
        const bool box = w.length * 0.5f - std::fabs(m.x) < 17.5f && std::fabs(m.y) < 21.0f;
        if (box && (surely || (hand_side_ < 2 && hand_side_ != m.side))) { hands_ = m.uid; loose_ = 0.0f; }
    }

    // ---- the woodwork ----------------------------------------------------------------------
    // The game says so, or the ball does: it was fast, and beside a post or the bar it
    // suddenly goes somewhere else although nobody stands there.
    void see_woodwork(float dt, const World& w) {
        const BallState& ball = w.ball;
        const Vec3  v{ ball.vx, ball.vy, ball.vz }, was = last_v_, here{ ball.x, ball.y, ball.z }, there = last_p_;
        const float line = w.length * 0.5f;
        knock.t = std::min(knock.t + dt, 99.0f);
        last_v_ = v; last_p_ = here;
        if (w.cut || !ball.valid) { last_v_ = {}; return; }
        // It happened between the picture before and this one: whichever of the two places is nearer to the frame.
        auto off = [&](const Vec3& p) { // how far from a post, and from the bar, metres
            const float x = std::fabs(p.x) - line, side = std::fabs(std::fabs(p.y) - GoalNet::kHalf), up = std::fabs(p.z - GoalNet::kBar);
            return Vec2{ std::hypot(x, side, std::max(0.0f, p.z - GoalNet::kBar)), std::hypot(x, up, std::max(0.0f, std::fabs(p.y) - GoalNet::kHalf)) };
        };
        auto nearest = [](Vec2 d) { return std::min(d.x, d.y); };
        const Vec3 b = was.len() > 0.0f && nearest(off(there)) < nearest(off(here)) ? there : here;
        const Vec2 d = off(b);
        bool felt = ball.owner < 0 && was.len() > 9.0f && nearest(d) < 1.0f && (v - was).len() > 0.55f * was.len() && // whoever has it has headed it, or put his boot to it
                    (std::fabs(std::fabs(b.y) - GoalNet::kHalf) < 0.45f ? b.z < GoalNet::kBar + 0.20f : std::fabs(b.z - GoalNet::kBar) < 0.35f && std::fabs(b.y) < GoalNet::kHalf);
        // A keeper at full stretch reaches further than anybody else: the nearer he is, the closer to the frame it has to have been.
        for (int i = 0; i < w.count && felt; ++i) felt = !w.men[i].footballer() || std::hypot(w.men[i].x - b.x, w.men[i].y - b.y) > (w.men[i].keeper() ? 1.2f + 1.5f * nearest(d) : 1.2f);
        if (knock.t < 0.5f || (!felt && !(woodwork && std::fabs(b.x) > line - 25.0f))) return;
        const bool on_bar = d.y < d.x;
        knock = { 0.0f, on_bar ? clampv(b.y, -GoalNet::kHalf, GoalNet::kHalf) : std::copysign(GoalNet::kHalf, b.y), on_bar ? GoalNet::kBar : clampv(b.z, 0.12f, GoalNet::kBar), clampv(std::max(was.len(), v.len()) / 25.0f, 0.35f, 1.0f), b.x > 0.0f, on_bar };
        ++knocks;
    }

    // ---- so close --------------------------------------------------------------------------------
    // A shot that passes a post or the bar by little, or comes back off it: whoever took it, and the
    // two of his side nearest to him, put their hands to their heads.
    void see_misses(float dt, World& w, const DramaCues& c) {
        const Touch& t = w.next_touch;
        if (w.cut || w.phase == FM3D_PHASE_REPLAY || c.goal_age < 9.0f) { shot_ = {}; for (Sigh& s : sigh_) s = {}; before_over_ = -99.0f; if (w.cut) return; }
        shot_.t += dt;
        if (t.time > 0.0 && t.time != shot_touch_ && t.time - w.time < std::max(0.03, 1.2 * static_cast<double>(dt))) {
            shot_touch_ = t.time;
            const Man*  m = w.find(t.uid);
            const bool  own = m && m->footballer() && !m->keeper();
            const float way = own ? attack(m->side) : 0.0f;
            if (own && t.speed > 12.0f && std::cos(t.dir) * way > 0.55f && way * t.ball.x > w.length * 0.5f - 34.0f) shot_ = { t.uid, m->side, 0.0f, way };
            else if (own) shot_ = {}; // somebody else has it now; a keeper's glove changes nothing
        }
        const float over = shot_.uid ? w.ball.x * shot_.way - w.length * 0.5f : -99.0f;
        if (shot_.uid && shot_.t < 2.6f && w.ball.valid) {
            const float wide = std::max(0.0f, std::fabs(w.ball.y) - GoalNet::kHalf), high = std::max(0.0f, w.ball.z - GoalNet::kBar);
            const bool  past = before_over_ > -50.0f && before_over_ <= 0.0f && over > 0.0f;
            if (knock.t < 0.05f || (past && (wide > 0.10f || high > 0.05f) && wide < 2.6f && high < 1.9f)) despair(w);
            if (past || knock.t < 0.05f) shot_ = {};
        }
        before_over_ = over;
        for (Sigh& s : sigh_) {
            if (!s.uid) continue;
            Man* m = nullptr;
            for (int i = 0; i < w.count; ++i) if (w.men[i].uid == s.uid) m = &w.men[i];
            s.wait += dt;
            if (!m || s.t > kSighTime || (s.t <= 0.0f && s.wait > 1.5f)) { s = {}; continue; }
            if (s.t <= 0.0f && (s.wait < s.late || speed_of(*m) > 3.0f)) continue; // first he comes to a stop
            s.t += dt;
            give(*m, ACT_HEAD, s.t, s.uid & 1u ? kPi * 0.5f : std::atan2(1.0f, 0.7f * s.way)); // half turned away from the goal, so that everybody sees his face
        }
    }
    void despair(const World& w) {
        const Man* star = w.find(shot_.uid);
        if (!star) return;
        ++sighs;
        sigh_[0] = { star->uid, 0.0f, 0.0f, 0.10f, shot_.way };
        for (int n = 1; n < 3; ++n) {
            float best = 17.0f;
            sigh_[n] = {};
            for (int i = 0; i < w.count; ++i) {
                const Man& m = w.men[i];
                const float d = std::hypot(m.x - star->x, m.y - star->y);
                if (m.side == star->side && m.footballer() && !m.keeper() && m.uid != star->uid && m.uid != sigh_[1].uid && d < best) { best = d; sigh_[n] = { m.uid, 0.0f, 0.0f, 0.10f + 0.14f * static_cast<float>(n), shot_.way }; }
            }
        }
    }

    // ---- brought down --------------------------------------------------------------------------------
    // Somebody goes in with a slide. The nearest man of the other side, best the one with the ball,
    // falls when it stops him, or when the game speaks of a foul in the same moment.
    void see_falls(float dt, World& w) {
        if (w.cut) { tackle_ = {}; for (Fall& f : fall_) f = {}; }
        tackle_.t += dt;
        for (int i = 0; i < w.count; ++i) {
            const Man& m = w.men[i];
            if (!m.footballer() || m.hint != FM3D_ANIM_TACKLE || (tackle_.by == m.uid && tackle_.t < 1.6f)) continue; // one slide, one man
            const Man* on = nullptr;
            float      best = 4.2f;
            for (int j = 0; j < w.count; ++j) {
                const Man& q = w.men[j];
                if (!q.footballer() || q.side == m.side || q.keeper()) continue;
                const float d = std::hypot(q.x - m.x, q.y - m.y) - (w.ball.owner == j ? 1.4f : 0.0f);
                if (d < best) { best = d; on = &q; }
            }
            if (on) tackle_ = { m.uid, on->uid, 0.0f, speed_of(*on), false, std::atan2(on->vy, on->vx) };
        }
        if (tackle_.on && tackle_.t < 0.90f) {
            const Man *by = w.find(tackle_.by), *on = w.find(tackle_.on);
            if (by && on) {
                const float v = speed_of(*on);
                if (v > tackle_.was) { tackle_.was = v; }
                if (v > 1.2f) tackle_.aim = std::atan2(on->vy, on->vx);
                tackle_.met = tackle_.met || std::hypot(by->x - on->x, by->y - on->y) < 1.7f;
                if (tackle_.met && tackle_.was > 2.6f && (v < 0.62f * tackle_.was || fouled_ < 0.25f)) { drop(w, on->uid, tackle_.aim); tackle_.on = 0; }
            }
        }
        for (Fall& f : fall_) {
            if (!f.uid) continue;
            f.t += dt;
            Man* m = nullptr;
            for (int i = 0; i < w.count; ++i) if (w.men[i].uid == f.uid) m = &w.men[i];
            if (!m || f.t > kFallTime) { f = {}; continue; }
            if (speed_of(*m) > 3.6f && f.t > 0.30f) f.t = std::max(f.t, 0.84f); // the game has him on his feet already
            give(*m, ACT_FALL, f.t, f.aim);
        }
    }
    void drop(const World& w, uint32_t uid, float aim) {
        for (const Fall& f : fall_) if (f.uid == uid) return;
        Fall& f = fall_[0].uid ? fall_[1] : fall_[0];
        f = { uid, 0.0f, aim };
        ++falls;
        if (const Man* on = w.find(uid)) complain(w, on->x, on->y, on->side, tackle_.by);
    }

    // ---- bookings -----------------------------------------------------------------------
    void see_cards(float dt, const World& w) {
        card.t = std::min(card.t + dt, 99.0f);
        for (int i = 0; i < w.count; ++i) {
            const Man& m = w.men[i];
            if (!m.footballer()) continue;
            const uint8_t now = m.role & (FM3D_ROLE_YELLOW | FM3D_ROLE_RED);
            Known* k = nullptr;
            for (Known& q : known_) if (q.uid == m.uid) { k = &q; break; }
            if (!k) { k = &known_[known_n_++ % 40]; *k = { m.uid, now }; continue; }
            const uint8_t fresh = now & static_cast<uint8_t>(~k->cards);
            if (fresh && since_cut_ > 0.35f) { // what was booked while nobody watched is not shown afterwards
                const bool red = (fresh & FM3D_ROLE_RED) != 0;
                card = { m.uid, red, red && (now & FM3D_ROLE_YELLOW) != 0, 0.0f };
                ++cards_shown;
            }
            k->cards = now;
        }
    }

    // ---- offside --------------------------------------------------------------------------
    // Who stood beyond the last defender but one when the ball was played? If play stops
    // beside him within a few seconds, and he does not get the ball, the flag was up.
    void see_offside(float dt, const World& w, const DramaCues& c) {
        const Touch& t = w.next_touch;
        watch_t_ += dt;
        if (t.time > 0.0 && t.time != seen_touch_ && t.time - w.time < 0.03) {
            seen_touch_ = t.time;
            watch_n_ = 0; watch_t_ = 0.0f;
            const Man* m = w.find(t.uid);
            if (m && m->footballer() && t.speed > 5.0f && restart.kind != Restart::Throw && restart.kind != Restart::Corner && restart.kind != Restart::GoalKick) {
                const float dir = attack(m->side);
                float first = -99.0f, second = -99.0f;
                for (int i = 0; i < w.count; ++i) if (w.men[i].footballer() && w.men[i].side != m->side) { const float x = w.men[i].x * dir; if (x > first) { second = first; first = x; } else second = std::max(second, x); }
                const float line = std::max({ second, w.ball.x * dir, 0.0f });
                watch_side_ = m->side;
                for (int i = 0; i < w.count && watch_n_ < 5; ++i) {
                    const Man& a = w.men[i];
                    if (a.footballer() && a.side == m->side && a.uid != m->uid && a.x * dir > line + 0.25f) watch_[watch_n_++] = { a.uid, { a.x, a.y } };
                }
            }
        }
        if (c.offside_call) call_offside(w, w.ball.x, w.ball.y);
        if (c.told) return; // the game says it itself
        const Man* taker = restart.taker ? w.find(restart.taker) : nullptr;
        const bool stopped = restart.kind == Restart::FreeKick && restart.age < 3.5f && watch_t_ < 8.0f && watch_n_ > 0 && taker && taker->side != watch_side_ && !taker->keeper();
        bool call = false;
        if (stopped) for (int i = 0; i < watch_n_; ++i) {
            const Man* a = w.find(watch_[i].uid);
            if (std::hypot(watch_[i].at.x - restart.at.x, watch_[i].at.y - restart.at.y) < 9.0f || (a && std::hypot(a->x - restart.at.x, a->y - restart.at.y) < 6.0f)) call = true;
        }
        if (call) call_offside(w, restart.at.x, restart.at.y, watch_side_);
    }

    // ---- arms in the air ------------------------------------------------------------------------
    // After a foul, and when somebody was offside: two or three of the side that wants the whistle lift an
    // arm, and the one it is about shows his empty hands. Whoever runs on has other things to do.
    static uint32_t nearest_of(const World& w, int side, float x, float y, float reach) {
        uint32_t who = 0;
        for (int i = 0; i < w.count; ++i) {
            const Man& m = w.men[i];
            const float d = std::hypot(m.x - x, m.y - y);
            if (m.footballer() && !m.keeper() && m.side == side && d < reach) { reach = d; who = m.uid; }
        }
        return who;
    }
    void complain(const World& w, float x, float y, int side, uint32_t about) {
        if (plea_t_ < 3.0f) return; // one thing at a time
        plea_t_ = 0.0f;
        for (Plea& p : plea_) p = {};
        if (about) plea_[0] = { about, 0.0f, 0.30f, true };
        bool used[kMaxMen] = {};
        for (int n = 1; n < 4; ++n) {
            int   best = -1;
            float bd = n < 3 ? 24.0f : 14.0f;
            for (int i = 0; i < w.count; ++i) {
                const Man& m = w.men[i];
                const float d = std::hypot(m.x - x, m.y - y);
                if (!used[i] && m.footballer() && !m.keeper() && m.side == side && d < bd && d > 1.2f) { bd = d; best = i; } // not the one who lies there
            }
            if (best < 0) break;
            used[best] = true;
            plea_[n] = { w.men[best].uid, 0.0f, 0.06f + 0.13f * static_cast<float>(n), false };
        }
    }
    void plead(float dt, World& w, const DramaCues& c) {
        plea_t_ += dt;
        if (w.cut || c.goal_age < 9.0f || w.phase == FM3D_PHASE_REPLAY) { for (Plea& p : plea_) p = {}; if (w.cut) plea_t_ = 9.0f; return; }
        const Man* judge = nullptr;
        for (int i = 0; i < w.count; ++i) if (w.men[i].side == FM3D_SIDE_REFEREE) { judge = &w.men[i]; break; }
        for (Plea& p : plea_) {
            if (!p.uid) continue;
            if (plea_t_ > 3.4f || p.t > kPleaTime) { p = {}; continue; }
            for (int i = 0; i < w.count; ++i) {
                Man& m = w.men[i];
                if (m.uid != p.uid || plea_t_ < p.late || m.act != ACT_NONE || w.ball.owner == i || m.uid == restart.taker || m.hint == FM3D_ANIM_TACKLE || speed_of(m) > (p.t > 0.0f ? 3.4f : 2.4f)) continue;
                if (p.t <= 0.0f) ++pleas;
                p.t += dt;
                give(m, p.palms ? ACT_PLEAD : ACT_RAISE, p.t, judge ? std::atan2(judge->y - m.y, judge->x - m.x) : m.facing);
            }
        }
    }

    // ---- the wall -------------------------------------------------------------------------------
    // At a free kick within reach of the goal: those who stand shoulder to shoulder ten yards from the
    // ball, in its way to the goal, are the wall. As the ball is struck they jump.
    static constexpr float kWallFrom = 6.0f, kWallTo = 12.5f, kWallReach = 38.0f;
    void see_wall(float dt, World& w) {
        if (w.cut || w.phase == FM3D_PHASE_REPLAY) { wall_n_ = 0; wall_t_ = -1.0f; if (w.cut) return; }
        const Touch& t = w.next_touch;
        if (restart.kind == Restart::FreeKick && restart.taker && restart.age > 0.25f && wall_t_ < 0.0f) {
            const Man*  taker = w.find(restart.taker);
            const float gx = taker ? attack(taker->side) * w.length * 0.5f : 0.0f;
            const Vec2  to{ gx - restart.at.x, -restart.at.y };
            wall_n_ = 0;
            if (taker && to.len() < kWallReach && to.len() > 10.0f) {
                int near_[kWall], n = 0;
                for (int i = 0; i < w.count && n < kWall; ++i) {
                    const Man& m = w.men[i];
                    if (!m.footballer() || m.keeper() || m.side == taker->side || speed_of(m) > 1.8f) continue;
                    const Vec2 d{ m.x - restart.at.x, m.y - restart.at.y };
                    const float l = d.len();
                    if (l > kWallFrom && l < kWallTo && (d.x * to.x + d.y * to.y) / (l * to.len()) > 0.88f) near_[n++] = i;
                }
                for (int a = 0; a < n; ++a) { // nobody is a wall alone
                    bool beside = false;
                    for (int b = 0; b < n; ++b) beside = beside || (a != b && std::hypot(w.men[near_[a]].x - w.men[near_[b]].x, w.men[near_[a]].y - w.men[near_[b]].y) < 1.9f);
                    if (beside) wall_[wall_n_++] = w.men[near_[a]].uid;
                }
            }
            wall_at_ = restart.at;
        }
        if (wall_n_ && wall_t_ < 0.0f) {
            const bool struck = t.time > 0.0 && t.time - w.time < std::max(0.02, static_cast<double>(dt)) && std::hypot(t.ball.x - wall_at_.x, t.ball.y - wall_at_.y) < 2.0f;
            if (struck || (restart.kind == Restart::None && since_cut_ > 0.1f)) { wall_t_ = 0.0f; if (std::hypot(w.ball.vx, w.ball.vy) > 9.0f || (struck && t.speed > 9.0f)) ++walls; else wall_n_ = 0; } // laid off to somebody else: they stay where they are
        } else if (wall_t_ >= 0.0f) { wall_t_ += dt; if (wall_t_ > 0.80f) { wall_n_ = 0; wall_t_ = -1.0f; } }
        for (int k = 0; k < wall_n_; ++k)
            for (int i = 0; i < w.count; ++i) {
                Man& m = w.men[i];
                if (m.uid != wall_[k] || speed_of(m) > (wall_t_ >= 0.0f ? 4.5f : 2.0f)) continue;
                const float lag = 0.022f * static_cast<float>(mix32(m.uid) % 4u); // four men never leave the ground as one
                give(m, ACT_WALL, wall_t_ >= 0.0f ? std::max(0.0f, wall_t_ - lag) : -1.0f, std::atan2(wall_at_.y - m.y, wall_at_.x - m.x));
            }
    }

    // The assistant nearest to the spot puts up his flag.
    void raise(const World& w, float x, float y, bool offside, float aim) {
        const Man* best = nullptr;
        float      far_ = 1.0e9f;
        for (int i = 0; i < w.count; ++i) if (w.men[i].side == FM3D_SIDE_LINESMAN) { const float d = std::fabs(w.men[i].x - x) + 0.15f * std::fabs(w.men[i].y - y); if (d < far_) { far_ = d; best = &w.men[i]; } }
        if (best) flag = { best->uid, offside, 0.0f, aim };
    }

    // ---- the officials --------------------------------------------------------------------------
    static void give(Man& m, uint8_t act, float t, float aim) { m.act = act; m.act_t = t; m.aim = aim; }
    void officials(float dt, World& w, const DramaCues& c) {
        flag.t = std::min(flag.t + dt, 99.0f);
        if (c.goal_age < 0.2f) centre_ = 0.0f;
        if (c.goal_age > 0.7f && c.goal_age < 6.5f && centre_ < 1.9f) { pointing_ = 0.1f; point_at_ = { 0.0f, 0.0f }; } // back to the centre: as soon as he stands, and for almost two seconds
        pointing_ -= dt;
        for (int i = 0; i < w.count; ++i) {
            Man& m = w.men[i];
            if (m.side == FM3D_SIDE_LINESMAN && m.uid == flag.who && flag.t < (flag.offside ? kFlagTime : kThrowSign)) {
                if (speed_of(m) > 3.2f) { flag.t = std::max(0.0f, flag.t - dt); continue; } // first he stops
                give(m, flag.offside ? ACT_FLAG_UP : ACT_FLAG_OUT, flag.t, flag.offside ? (m.y < 0.0f ? kPi * 0.5f : -kPi * 0.5f) : flag.aim);
            }
            if (m.side != FM3D_SIDE_REFEREE) continue;
            if (card.t < kCardTime) {
                const Man* who = w.find(card.who);
                if (speed_of(m) > 3.0f && card.t < 0.2f && (card_wait_ += dt) < 1.5f) { card.t = 0.0f; continue; }
                card_wait_ = 0.0f;
                give(m, ACT_CARD, card.t, who ? std::atan2(who->y - m.y, who->x - m.x) : m.facing);
            } else if (pointing_ > 0.0f && speed_of(m) < 2.6f) {
                point_t_ += dt; centre_ += dt;
                give(m, ACT_POINT, point_t_, std::atan2(point_at_.y - m.y, point_at_.x - m.x));
            } else point_t_ = 0.0f;
        }
        if (card.t < kCardTime) // the sinner hangs his head, as far as he stands still
            for (int i = 0; i < w.count; ++i) if (w.men[i].uid == card.who) w.men[i].low = true;
    }

    // ---- those who put the ball back into play ----------------------------------------------------
    void takers(float dt, World& w) {
        const Touch& t = w.next_touch;
        for (int i = 0; i < w.count; ++i) {
            Man& m = w.men[i];
            const bool taker = restart.kind != Restart::None && m.uid == restart.taker && m.footballer();
            if (taker && restart.kind == Restart::Throw) {
                m.hint = FM3D_ANIM_THROW_IN; // the ball goes behind his head, and from there back into play
                if (speed_of(m) < 1.2f) give(m, ACT_HOLD, restart.age, std::atan2(m.y > 0.0f ? -1.0f : 1.0f, 0.45f * attack(m.side)));
            }
            // For everything that is kicked he takes two steps back, and comes in again with the kick.
            if (taker && restart.kind != Restart::Throw && restart.kind != Restart::KickOff && speed_of(m) < 0.6f && std::hypot(m.x - restart.at.x, m.y - restart.at.y) < 1.1f) {
                const Vec2 goal{ attack(m.side) * (w.length * 0.5f - 5.0f), 0.0f };
                Vec2       to = goal - restart.at;
                if (restart.kind == Restart::GoalKick) to = { attack(m.side), 0.0f };
                to = to * (1.0f / std::max(to.len(), 0.1f));
                const bool  kick = t.time > 0.0 && t.uid == m.uid && t.time - w.time < 0.3;
                // The game tells when the kick will come: then there is time for a real run-up. Else two steps have to do.
                const bool  known = taken_in_ < 90.0f || (restart.told && restart.age > 0.6f);
                const float want = kick || taken_in_ < 0.62f ? 0.0f : (known ? 2.6f : 1.25f) * smooth01((restart.age - 0.45f) / 0.8f);
                if (kick) back_ *= 1.0f - clampv(dt / std::max(static_cast<float>(t.time - w.time) - 0.02f, dt), 0.0f, 1.0f);
                else back_ += clampv(want - back_, -(taken_in_ < 0.62f ? 5.2f : 2.0f) * dt, 2.0f * dt);
                back_dir_ = to; back_uid_ = m.uid;
                if (restart.kind == Restart::Corner && !kick && restart.age > 1.7f && restart.age < 2.7f && taken_in_ > 0.8f) give(m, ACT_RAISE, restart.age - 1.7f, std::atan2(to.y, to.x)); // everybody ready?
                m.facing = std::atan2(to.y, to.x);
            }
            if (m.uid == back_uid_ && back_ > 0.0f) {
                if (!taker) back_ = std::max(0.0f, back_ - 6.0f * dt);
                const float before = shown_back_;
                shown_back_ = back_;
                m.x -= back_dir_.x * back_; m.y -= back_dir_.y * back_;
                if (dt > 1.0e-4f && speed_of(m) < 0.6f) { m.vx -= back_dir_.x * (back_ - before) / dt; m.vy -= back_dir_.y * (back_ - before) / dt; }
            }
        }
        if (back_ <= 0.0f) { back_uid_ = 0; shown_back_ = 0.0f; }
    }

    // ---- joy ------------------------------------------------------------------------------------------
    struct Puppet { uint32_t uid = 0; Vec2 p, v; float wait = 0.0f, angle = 0.0f; };
    void end_party() { party_ = false; cast_n_ = 0; knees_t_ = -1.0f; fists_t_ = -1.0f; huddle_t_ = -1.0f; }
    // Four in ten slide on their knees, some spread their wings, some stop before the stand: with both
    // fists up, with their arms wide open, or with one fist that is pulled down again and again.
public:
    enum Way : uint8_t { Knees, Plane, Fists, Wide, Pump };
    static Way way_of(uint32_t uid) { const uint32_t r = mix32(uid ^ 0x60A1u) % 100u; return r < 40u ? Knees : (r < 60u ? Plane : (r < 74u ? Fists : (r < 89u ? Wide : Pump))); }
    // A ring with arms on shoulders instead of a crowd round the scorer: for every third goal or so.
    static bool ring_for(uint32_t uid, int goal) { return mix32(uid * 31u + static_cast<uint32_t>(goal) * 7919u) % 100u < 38u; }
private:
    void stop_before_the_stand(float y) { // whatever he does there
        fists_t_ = 0.0f; knees_aim_ = y > 0.0f ? kPi * 0.5f : -kPi * 0.5f;
        planes += way_ == Plane; fists += way_ == Fists; wides += way_ == Wide; pumps += way_ == Pump;
    }

    void celebrate(float dt, World& w, const DramaCues& c) {
        const bool on = c.goal_age > 0.0f && c.goal_age < 12.0f && c.scorer != 0;
        if (!on) { end_party(); sliding_ = false; top_speed_ = 0.0f; return; }
        Man* star = nullptr;
        for (int i = 0; i < w.count; ++i) if (w.men[i].uid == c.scorer) star = &w.men[i];
        if (!star || !star->footballer()) return;

        if (c.live && !party_ && c.goal_age > 0.55f && c.goal_age < 1.6f && !star->keeper()) begin_party(w, *star);
        if (party_) lead(dt, w, *star);
        else { // his own run ends: he goes down on his knees as he slows, or comes to a stop before the stand
            const float v = speed_of(*star);
            top_speed_ = std::max(top_speed_, v);
            way_ = way_of(star->uid);
            const bool tired = !sliding_ && c.goal_age > 1.0f && top_speed_ > 5.0f && v < 0.80f * top_speed_;
            if (way_ == Knees && tired && knees_t_ < 0.0f && v > 2.2f) { knees_t_ = 0.0f; sliding_ = true; knees_aim_ = std::atan2(star->vy, star->vx); ++slides; }
            if (way_ != Knees && tired && fists_t_ < 0.0f && v < 1.6f) { sliding_ = true; stop_before_the_stand(star->y); }
        }
        if (knees_t_ >= 0.0f) {
            knees_t_ += dt;
            if (knees_t_ < kKneesTime) give(*star, ACT_KNEES, knees_t_, knees_aim_);
            else knees_t_ = 1.0e6f; // once is enough
        }
        if (fists_t_ >= 0.0f) { fists_t_ += dt; if (fists_t_ < 3.4f && huddle_t_ < 0.0f) give(*star, way_ == Wide ? ACT_WIDE : (way_ == Pump ? ACT_PUMP : ACT_FISTS), fists_t_, knees_aim_); }
        else if ((party_ || c.goal_age > 0.9f) && way_ == Plane && !sliding_ && speed_of(*star) > 2.0f) give(*star, ACT_PLANE, party_t_, std::atan2(star->vy, star->vx));
        const bool stands = (knees_t_ < 0.0f && fists_t_ < 0.0f) || knees_t_ > 1.5f || fists_t_ > 1.3f;
        for (int i = 0; i < w.count; ++i) { // those who have reached him
            Man& m = w.men[i];
            if (&m == star || m.side != star->side || m.keeper() || !m.footballer()) continue;
            const Vec2 d{ star->x - m.x, star->y - m.y };
            if (m.act == ACT_HUDDLE) continue; // the ring has its own middle
            if (stands && c.goal_age > 1.2f && speed_of(m) < 1.0f && d.len() < 2.5f) give(m, ACT_HUG, c.goal_age + static_cast<float>(m.uid % 7u) * 0.13f, std::atan2(d.y, d.x));
        }
    }

    void begin_party(const World& w, const Man& star) {
        const float gx = w.ball.x > 0.0f ? 1.0f : -1.0f, sy = star.y >= 0.0f ? 1.0f : -1.0f;
        const Vec2  corner{ gx * (w.length * 0.5f - 1.9f), sy * (w.width * 0.5f - 2.2f) }, from{ star.x, star.y };
        Vec2        way = corner - from;
        const float far_ = way.len();
        target_ = far_ > 27.0f ? from + way * (27.0f / far_) : corner;
        party_ = true; party_t_ = 0.0f; ++parties;
        way_ = way_of(star.uid);
        ring_ = ring_for(star.uid, w.score_home + w.score_away);
        huddle_t_ = -1.0f;
        cast_n_ = 0;
        cast_[cast_n_++] = { star.uid, from, { star.vx, star.vy }, 0.0f, 0.0f };
        // Five of his own side, the nearest first.
        bool used[kMaxMen] = {};
        for (int n = 0; n < 5; ++n) {
            int   best = -1;
            float bd = 45.0f;
            for (int i = 0; i < w.count; ++i) {
                const Man& m = w.men[i];
                if (used[i] || m.uid == star.uid || m.side != star.side || m.keeper() || !m.footballer()) continue;
                const float d = std::hypot(m.x - star.x, m.y - star.y);
                if (d < bd) { bd = d; best = i; }
            }
            if (best < 0) break;
            used[best] = true;
            const Man& m = w.men[best];
            static constexpr float kSlot[5] = { 0.0f, 0.9f, -0.9f, 1.7f, -1.7f };
            cast_[cast_n_++] = { m.uid, { m.x, m.y }, { m.vx, m.vy }, 0.10f + 0.16f * static_cast<float>(n), kSlot[n] };
        }
    }
    static void steer(Puppet& q, Vec2 to, float top, float dt) {
        const Vec2  d = to - q.p;
        const float l = d.len(), v = std::min(top, l * 3.2f);
        const Vec2  want = l > 0.05f ? d * (v / l) : Vec2{};
        const float a = 1.0f - std::exp(-dt * 4.0f);
        q.v = q.v + (want - q.v) * a;
        q.p = q.p + q.v * dt;
    }
    void lead(float dt, World& w, Man& star) {
        party_t_ += dt;
        for (int n = 0; n < cast_n_ && huddle_t_ < 0.0f; ++n) {
            Puppet& q = cast_[n];
            Man*    m = nullptr;
            for (int i = 0; i < w.count; ++i) if (w.men[i].uid == q.uid) m = &w.men[i];
            if (!m) continue;
            if (n == 0) {
                if (knees_t_ < 0.0f && fists_t_ < 0.0f) {
                    Vec2 way = target_ - q.p;
                    const float left = way.len();
                    if (way_ == Plane && left > 5.0f) { const float s = 0.55f * std::sin(party_t_ * 2.1f); way = way + Vec2{ -way.y, way.x } * s; } // he does not fly straight
                    steer(q, (way_ == Plane ? q.p + way : target_) + way * (4.0f / std::max(way.len(), 0.5f)), way_ == Plane ? 6.6f : 7.4f, dt); // at full pace until he drops
                    if (left < 3.1f || party_t_ > (way_ == Plane ? 6.0f : 5.2f)) {
                        if (way_ == Knees) { knees_t_ = 0.0f; sliding_ = true; knees_aim_ = std::atan2(q.v.y, q.v.x); ++slides; }
                        else stop_before_the_stand(q.p.y);
                    }
                } else { // friction
                    const float v = q.v.len(), next = std::max(0.0f, v - (fists_t_ >= 0.0f ? 12.0f : 7.5f) * dt);
                    q.v = v > 0.01f ? q.v * (next / v) : Vec2{};
                    q.p = q.p + q.v * dt;
                }
            } else if (party_t_ < q.wait) { q.p = { m->x, m->y }; q.v = { m->vx, m->vy }; continue; }
            else { // to a place of his own round the scorer, coming from the pitch
                const Vec2  s = cast_[0].p, back = s * -1.0f;
                const float a = std::atan2(back.y, back.x) + q.angle, r = knees_t_ >= 0.0f && knees_t_ < 1.6f ? 2.3f : 1.45f;
                steer(q, { s.x + r * std::cos(a), s.y + r * std::sin(a) }, 7.1f, dt);
            }
            m->x = q.p.x; m->y = q.p.y; m->vx = q.v.x; m->vy = q.v.y;
            m->hint = FM3D_ANIM_CELEBRATE; // the game forgets after four seconds, he does not
        }
        gather(dt, w);
        (void)star;
    }
    // As soon as three have reached him and he is on his feet, they make a ring: arms on the
    // shoulders left and right, heads together, and all of it sways.
    static constexpr float kRing = 1.62f;
    void gather(float dt, World& w) {
        if (!ring_ || cast_n_ < 4) return;
        if (huddle_t_ < 0.0f) {
            int here = 0;
            for (int n = 1; n < cast_n_; ++n) here += (cast_[n].p - cast_[0].p).len() < 3.0f;
            if (here < 3 || !(knees_t_ > 1.9f || fists_t_ > 1.7f)) return;
            huddle_t_ = 0.0f; ++huddles;
            const Vec2 s = cast_[0].p, back = s * (-1.0f / std::max(s.len(), 1.0f)); // the ring lies on the pitch side of him
            ring_at_ = s + back * kRing;
            // Everybody takes the free place nearest to him, the scorer his own first.
            bool taken[6] = {};
            for (int n = 0; n < cast_n_; ++n) {
                int   best = 0;
                float bd = 1.0e9f;
                for (int k = 0; k < cast_n_; ++k) if (!taken[k]) { const float d = (ring_place(k) - cast_[n].p).len(); if (d < bd) { bd = d; best = k; } }
                taken[best] = true; slot_[n] = best;
            }
            return; // everybody has made his step already
        }
        huddle_t_ += dt;
        for (int n = 0; n < cast_n_; ++n) {
            Puppet& q = cast_[n];
            Man*    m = nullptr;
            for (int i = 0; i < w.count; ++i) if (w.men[i].uid == q.uid) m = &w.men[i];
            if (!m) continue;
            const Vec2 to = ring_place(slot_[n]);
            steer(q, to, 4.6f, dt);
            m->x = q.p.x; m->y = q.p.y; m->vx = q.v.x; m->vy = q.v.y;
            m->hint = FM3D_ANIM_CELEBRATE;
            if ((to - q.p).len() < 0.45f && q.v.len() < 1.6f) give(*m, ACT_HUDDLE, huddle_t_, std::atan2(ring_at_.y - q.p.y, ring_at_.x - q.p.x));
        }
    }
    Vec2 ring_place(int k) const { const float a = kTau * (static_cast<float>(k) + 0.5f) / static_cast<float>(cast_n_); return { ring_at_.x + kRing * std::cos(a), ring_at_.y + kRing * std::sin(a) }; }

    struct Shot { uint32_t uid = 0; int side = 0; float t = 99.0f, way = 1.0f; } shot_;        // the last one, and toward which goal
    struct Sigh { uint32_t uid = 0; float t = 0.0f, wait = 0.0f, late = 0.0f, way = 1.0f; } sigh_[3];
    struct Tackle { uint32_t by = 0, on = 0; float t = 99.0f, was = 0.0f; bool met = false; float aim = 0.0f; } tackle_;
    struct Fall { uint32_t uid = 0; float t = 0.0f, aim = 0.0f; } fall_[2];
    Vec3     last_v_, last_p_;            // of the ball, a picture ago
    double   shot_touch_ = -1.0;
    float    before_over_ = -99.0f, fouled_ = 99.0f;
    struct Plea { uint32_t uid = 0; float t = 0.0f, late = 0.0f; bool palms = false; } plea_[4]; // the first is the one it is about
    float    plea_t_ = 9.0f;
    static constexpr int kWall = 7;
    uint32_t wall_[kWall] = {};
    int      wall_n_ = 0;
    float    wall_t_ = -1.0f;             // since the ball was struck; below 0 it still lies there
    Vec2     wall_at_;
    struct Known { uint32_t uid = 0; uint8_t cards = 0; };
    struct Watched { uint32_t uid = 0; Vec2 at; };
    uint8_t  defends_[2] = { 0, 1 };
    uint64_t heard_[48] = {};             // events that have had their moment
    int      heard_n_ = 0;
    Restart::Kind word_ = Restart::None;  // what the game has announced and the ball has not yet shown
    int      word_side_ = -1;
    float    word_age_ = 99.0f, taken_in_ = 99.0f, rooted_ = 0.0f;
    float    still_ = 0.0f, since_cut_ = 0.0f;
    Known    known_[40];
    int      known_n_ = 0;
    float    card_wait_ = 0.0f, pointing_ = 0.0f, point_t_ = 0.0f, centre_ = 0.0f;
    Vec2     point_at_;
    double   seen_touch_ = -1.0;
    Watched  watch_[5];
    int      watch_n_ = 0, watch_side_ = 0;
    float    watch_t_ = 99.0f;
    float    back_ = 0.0f, shown_back_ = 0.0f;
    Vec2     back_dir_;
    uint32_t back_uid_ = 0;
    bool     party_ = false, sliding_ = false;
    float    party_t_ = 0.0f, knees_t_ = -1.0f, knees_aim_ = 0.0f, top_speed_ = 0.0f, fists_t_ = -1.0f;
    Way      way_ = Knees;
    bool     ring_ = false;
    float    huddle_t_ = -1.0f;
    Vec2     ring_at_;
    int      slot_[6] = {};
    bool     kicked_off_ = false;
    float    punch_t_ = 99.0f, loose_ = 9.0f;
    double   hand_touch_ = -1.0, fist_touch_ = -1.0;
    uint32_t hands_ = 0;
    uint8_t  hand_side_ = 9;
    Vec2     target_;
    Puppet   cast_[6];
    int      cast_n_ = 0;
};

} // namespace px
