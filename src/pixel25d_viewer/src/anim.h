// =============================================================================
// anim.h - the animation state machine of one footballer.
//
// Running is driven by distance, not by time: the legs turn exactly as fast as
// the man covers ground. Everything with a moment of contact (pass, shot,
// header) is started early enough for the boot to meet the ball on time.
// CC0-1.0.
// =============================================================================
#pragma once

#include "sprite_poses.h"
#include "telemetry.h"

namespace px {

struct ActionClip { AnimId anim; float hold[kMaxFrames]; float contact; bool boot; }; // seconds per frame; when the ball is struck, and whether it is led to the boot that does it (to his forehead in a diving header)
inline constexpr ActionClip kClipPass   = { A_PASS, { 0.035f, 0.045f, 0.035f, 0.060f, 0.080f, 0.070f }, 0.115f, true };
inline constexpr ActionClip kClipKick   = { A_KICK, { 0.045f, 0.060f, 0.040f, 0.050f, 0.070f, 0.110f, 0.090f }, 0.145f, true };
inline constexpr ActionClip kClipVolley = { A_VOLLEY, { 0.060f, 0.045f, 0.035f, 0.060f, 0.110f, 0.090f }, 0.140f, true };
inline constexpr ActionClip kClipHeader = { A_HEADER, { 0.060f, 0.060f, 0.080f, 0.070f, 0.100f, 0.100f }, 0.200f, false };
inline constexpr ActionClip kClipSlide  = { A_SLIDE, { 0.060f, 0.070f, 0.170f, 0.200f, 0.140f }, 0.0f, false };
inline constexpr ActionClip kClipDiveL  = { A_GK_DIVE_L, { 0.060f, 0.060f, 0.110f, 0.170f, 0.130f, 0.420f }, 0.0f, false };
inline constexpr ActionClip kClipDiveR  = { A_GK_DIVE_R, { 0.060f, 0.060f, 0.110f, 0.170f, 0.130f, 0.420f }, 0.0f, false };
inline constexpr ActionClip kClipCatch  = { A_GK_CATCH, { 0.070f, 0.080f, 0.150f, 0.700f }, 0.0f, false };
inline constexpr ActionClip kClipLeap   = { A_GK_LEAP, { 0.080f, 0.140f, 0.200f, 0.140f }, 0.0f, false };
inline constexpr ActionClip kClipPunch  = { A_GK_PUNCH, { 0.070f, 0.070f, 0.170f, 0.150f }, 0.140f, false };
inline constexpr ActionClip kClipPunt   = { A_GK_PUNT, { 0.060f, 0.060f, 0.060f, 0.050f, 0.130f, 0.120f }, 0.180f, true };
inline constexpr ActionClip kClipRoll   = { A_GK_THROW, { 0.080f, 0.060f, 0.090f, 0.140f }, 0.140f, false };
inline constexpr ActionClip kClipLowL   = { A_GK_LOW_L, { 0.050f, 0.060f, 0.200f, 0.300f, 0.180f }, 0.0f, false };
inline constexpr ActionClip kClipLowR   = { A_GK_LOW_R, { 0.050f, 0.060f, 0.200f, 0.300f, 0.180f }, 0.0f, false };
inline constexpr ActionClip kClipHighL  = { A_GK_HIGH_L, { 0.050f, 0.060f, 0.090f, 0.170f, 0.080f, 0.090f, 0.120f, 0.170f }, 0.0f, false };
inline constexpr ActionClip kClipHighR  = { A_GK_HIGH_R, { 0.050f, 0.060f, 0.090f, 0.170f, 0.080f, 0.090f, 0.120f, 0.170f }, 0.0f, false };
inline constexpr ActionClip kClipClaim  = { A_GK_CLAIM, { 0.060f, 0.080f, 0.170f, 0.120f, 0.260f }, 0.150f, false };
inline constexpr ActionClip kClipBrake  = { A_BRAKE, { 0.050f, 0.100f, 0.070f }, 0.0f, false };
inline constexpr ActionClip kClipLeanL  = { A_LEAN_L, { 0.070f, 0.080f }, 0.0f, false };
inline constexpr ActionClip kClipLeanR  = { A_LEAN_R, { 0.070f, 0.080f }, 0.0f, false };
inline constexpr ActionClip kClipThrow  = { A_THROW, { 0.100f, 0.140f, 0.070f, 0.090f, 0.180f }, 0.310f, false };

// Down on his chest or on his shoulders he stays for a moment; see hurry().
inline constexpr ActionClip kClipDiveHead = { A_DIVE_HEAD, { 0.060f, 0.055f, 0.085f, 0.110f, 0.100f, 0.170f, 0.140f, 0.120f }, 0.150f, true };
inline constexpr ActionClip kClipOverhead = { A_BICYCLE, { 0.080f, 0.070f, 0.055f, 0.075f, 0.090f, 0.180f, 0.150f, 0.120f }, 0.230f, true };
inline constexpr ActionClip kClipStar     = { A_GK_STAR, { 0.045f, 0.110f, 0.290f, 0.160f }, 0.0f, false };
inline constexpr ActionClip kClipScoop    = { A_GK_SCOOP, { 0.075f, 0.120f, 0.130f, 0.300f, 0.220f }, 0.130f, false };

inline float clip_length(const ActionClip& c) { float s = 0.0f; for (int i = 0; i < kFrameCount[c.anim]; ++i) s += c.hold[i]; return s; }
inline int   clip_frame(const ActionClip& c, float t) {
    int f = 0;
    while (f + 1 < kFrameCount[c.anim] && t >= c.hold[f]) t -= c.hold[f++];
    return f;
}

// Metres covered by one full turn of the legs, measured from the drawn stride.
inline float cycle_length(AnimId a) {
    switch (a) {
        case A_WALK:    return 1.55f;
        case A_DRIBBLE: return 2.35f;
        case A_SPRINT:  return 3.70f;
        default:        return 2.75f;
    }
}

struct AnimOut { AnimId anim = A_IDLE; int frame = 0, dir = 2; float lift = 0.0f; bool grounded = true; int droop = 0; }; // droop: how far the head hangs, px

class Animator {
public:
    uint32_t uid = 0;

    void reset(const Man& m) {
        *this   = Animator{};
        uid     = m.uid;
        phase_  = hash01(m.uid);
        clock_  = hash01(m.uid ^ 77u) * 5.0f;
        angle_  = m.facing;
        dir_    = sector(m.facing);
        gait_   = A_IDLE;
        quick_  = lately_ = { m.vx, m.vy };
    }

    const AnimOut& update(float dt, const Man& m, const World& w) {
        const float raw = std::hypot(m.vx, m.vy);
        speed_ += (raw - speed_) * (1.0f - std::exp(-dt / 0.07f));
        clock_ += dt;
        const float bx = w.ball.x - m.x, by = w.ball.y - m.y, ball_far = w.ball.valid ? std::hypot(bx, by) : 99.0f;
        // At his feet, near the ground, and travelling with him: a pass that whips
        // past must not stick to a boot on the way.
        const float apart = std::hypot(w.ball.vx - m.vx, w.ball.vy - m.vy);
        carrying_ = m.footballer() && !m.keeper() && ball_far < 1.9f && w.ball.z < 0.45f && speed_ > 0.7f && apart < (carrying_ ? 7.5f : 5.0f) && carries(m, w);

        notice_turns(dt, m);
        if (m.act == ACT_KNEES || m.act == ACT_HUG || m.act == ACT_PLANE || m.act == ACT_FISTS || m.act == ACT_FALL || m.act == ACT_HEAD || m.act == ACT_WIDE || m.act == ACT_PUMP || m.act == ACT_HUDDLE || m.act == ACT_WALL) clip_ = nullptr;
        else start_actions(m, w, ball_far, by);
        // He had it, and it is gone again: parried after all. He does not go on hugging nothing.
        if (clip_ && (clip_->anim == A_GK_CATCH || clip_->anim == A_GK_SCOOP) && clip_t_ > 0.24f && ball_far > 2.2f && w.ball.owner < 0) { clip_ = nullptr; held_ = false; }
        if (clip_) {
            clip_t_ += dt * hurry(raw);
            if (clip_t_ >= clip_length(*clip_)) {
                if (is_dive(clip_->anim)) { rising_ = clip_->anim; rise_left_ = 0.17f; }
                clip_ = nullptr;
            }
        }

        rise_left_ -= dt;
        low_ = m.low ? low_ + dt : 0.0f;
        choose_gait(dt, m);
        tire(dt, m, w);
        phase_ += speed_ * dt / cycle_length(gait_);
        phase_ -= std::floor(phase_);
        turn(dt, m, w, bx, by, ball_far);
        return compose(m, w);
    }

    const AnimOut& out() const { return out_; }
    float  phase() const { return phase_; }
    float  heading() const { return angle_; }
    float  speed() const { return speed_; }
    bool   carrying() const { return carrying_; }
    AnimId gait() const { return gait_; }
    bool   busy() const { return clip_ != nullptr; }
    float  jump() const { return jump_; }     // how far off the ground he is at the height of it, pixels
    // Seconds since the swing met the ball, negative before; 9 when no kick is on.
    float  since_contact() const { return clip_ && clip_->boot ? clip_t_ - clip_->contact : 9.0f; }
    const ActionClip* clip() const { return clip_; }
    const Touch&      touch() const { return touch_; }
    float  weary() const { return weary_; }   // 0 fresh, 1 done in
    bool   in_hands() const { return held_; } // a keeper with the ball in his arms
    float  ball_height() const { return arrives_; } // at which he expected the shot he last went for, metres
    int    turns() const { return turns_; }         // sharp ones and full stops since he is here: the tests look here

    static int sector(float a) { return static_cast<int>(std::floor(wrap_pi(a) / (kPi / 4.0f) + 0.5f)) & 7; }

private:
    bool carries(const Man& m, const World& w) const {
        if (w.ball.owner >= 0 && w.ball.owner < w.count) return w.men[w.ball.owner].uid == m.uid;
        return (m.role & FM3D_ROLE_HAS_BALL) != 0;
    }

    void play(const ActionClip& c, float from = 0.0f) { clip_ = &c; clip_t_ = from; }

    // The game has him on his feet and running again while he still lies there: then he gets up quickly.
    float hurry(float raw) const {
        if (!clip_ || (clip_->anim != A_DIVE_HEAD && clip_->anim != A_BICYCLE) || raw < 3.2f) return 1.0f;
        return clip_t_ > clip_->contact + 0.20f ? 2.4f : 1.0f;
    }

    // With his head at full length, over his own head, or just so? What the game calls it counts. When it
    // says nothing the flight does: nobody heads a ball at fourteen metres a second to where his back is.
    // Both are rare, so it takes a shot from close by, and a man who is given to such things.
    Strike strike_of(const World& w, const Touch& c) const {
        if (w.strike != STRIKE_ANY && std::fabs(w.strike_at - c.time) < 0.35) return w.strike;
        const float look = speed_ > 1.5f ? std::atan2(quick_.y, quick_.x) : angle_, turned = std::fabs(wrap_pi(c.dir - look)), cx = std::cos(c.dir);
        const float line = w.length * 0.5f, ahead = line - (cx > 0.0f ? c.ball.x : -c.ball.x), at_line = std::fabs(cx) > 0.2f ? c.ball.y + std::tan(c.dir) * std::copysign(ahead, cx) : 99.0f;
        const bool  shot = ahead < 15.0f && std::fabs(at_line) < 8.0f && std::fabs(c.ball.y) < 12.0f; // the first step after a touch still knows where it came from
        const bool  acrobat = mix32(uid ^ 0xACE5u) % 100u < 25u, brave = mix32(uid ^ 0xD1FEu) % 100u < 55u; // not everybody throws his head where others put a boot
        if (acrobat && shot && c.height > 1.15f && c.height < 2.30f && c.speed > 14.0f && turned > 2.15f) return STRIKE_OVERHEAD;
        if (brave && c.height > 0.60f && c.height < 1.30f && c.speed > 6.0f && c.speed < 14.5f && /* harder is a volley */ c.before > 7.0f && turned < 0.95f && speed_ > 2.8f && shot && ahead < 14.0f) return STRIKE_DIVING;
        return STRIKE_ANY;
    }

    // Nobody tells how tired he is. Sprints cost breath, standing gives it back, and the
    // longer the match has lasted the less of it comes back.
    void tire(float dt, const Man& m, const World& w) {
        breath_ = clampv(breath_ + dt * (speed_ > 5.4f ? 0.105f : (speed_ > 3.2f ? 0.020f : -0.030f)), 0.0f, 1.0f);
        weary_  = sat(0.62f * breath_ + 0.52f * sat(static_cast<float>(w.clock) / 5400.0f) + 0.24f * (hash01(m.uid ^ 0x51u) - 0.5f));
        still_  = gait_ == A_IDLE && !clip_ && m.act == ACT_NONE ? still_ + dt : 0.0f;
    }

    // FM moves its men like curling stones: from full speed to nothing, or round a corner, between
    // two steps. What he does now against what he did a fifth of a second ago tells when that is.
    void notice_turns(float dt, const Man& m) {
        const Vec2 v{ m.vx, m.vy };
        quick_ = quick_ + (v - quick_) * (1.0f - std::exp(-dt / 0.045f));
        lately_ = lately_ + (v - lately_) * (1.0f - std::exp(-dt / 0.20f));
        since_turn_ += dt;
        const float was = lately_.len();
        if (was < 3.4f || since_turn_ < 0.60f || clip_ || carrying_ || held_ || m.act != ACT_NONE || !m.footballer() || m.low || party_) return;
        const float along = (quick_.x * lately_.x + quick_.y * lately_.y) / (was * was), aside = (lately_.x * quick_.y - lately_.y * quick_.x) / (was * was);
        const bool  stop = quick_.len() < 0.45f * was || along < 0.05f;
        if (!stop && std::fabs(aside) < 0.60f) return;
        since_turn_ = 0.0f; ++turns_;
        angle_ = std::atan2(lately_.y, lately_.x); // his feet are still where he was going
        dir_   = sector(angle_);
        play(stop ? kClipBrake : (aside > 0.0f ? kClipLeanR : kClipLeanL));
    }

    // How high the ball will be when it is beside him, metres. A shot falls on its way.
    static float height_beside(const Man& m, const BallState& b, float ball_far) {
        if (!b.valid || ball_far > 26.0f) return 1.0f;
        const float ahead = std::fabs(m.x - b.x), t = clampv(ahead / std::max(std::fabs(b.vx), 6.0f), 0.0f, 0.45f);
        return std::max(0.0f, b.z + b.vz * t - (b.z > 0.12f ? 4.9f * t * t : 0.0f));
    }

    void start_actions(const Man& m, const World& w, float ball_far, float ball_dy) {
        const bool fresh_hint = m.hint != hint_;
        hint_ = m.hint;
        const bool diving = clip_ && (is_dive(clip_->anim) || clip_->anim == A_GK_LEAP || clip_->anim == A_GK_PUNCH || clip_->anim == A_GK_CLAIM);
        if (diving) return; // nothing interrupts a dive

        // A touch we already know about: begin so that contact lands on the beat.
        const Touch& c = w.next_touch;
        if (c.time > 0.0 && c.uid == m.uid && c.time != served_) {
            const float lead = static_cast<float>(c.time - w.time);
            const bool out = m.keeper() && held_; // it leaves his hands: far up the pitch, or to a full back
            const Strike how = m.keeper() || !m.footballer() || m.hint == FM3D_ANIM_THROW_IN ? STRIKE_ANY : strike_of(w, c);
            const ActionClip& k = m.hint == FM3D_ANIM_THROW_IN ? kClipThrow
                                : how == STRIKE_OVERHEAD       ? kClipOverhead
                                : how == STRIKE_DIVING         ? kClipDiveHead
                                : out && (c.speed > 16.0f || c.rise > 5.5f) ? kClipPunt
                                : out                          ? kClipRoll
                                : c.height > 1.45f             ? kClipHeader
                                : c.height > 0.45f             ? kClipVolley
                                : (c.speed > 19.0f || c.rise > 4.5f) ? kClipKick : kClipPass;
            // A keeper who parries a shot is not kicking it.
            if (m.keeper() && c.before > 6.0f && !out) served_ = c.time;
            else if (lead <= k.contact) {
                served_ = c.time;
                touch_  = c;
                play(k, k.contact - lead);
                angle_ = k.anim == A_BICYCLE ? wrap_pi(c.dir + kPi) : c.dir; // the whole body goes into the strike; over his own head it goes the other way
                dir_   = sector(angle_);
                if (k.anim == A_HEADER) jump_ = clampv((c.height - 1.85f) * kLiftPerMetre, 3.0f, 9.0f);
                if (k.anim == A_BICYCLE) jump_ = clampv((c.height - 1.30f) * kLiftPerMetre, 0.0f, 9.0f);
                if (k.anim == A_DIVE_HEAD) jump_ = clampv((c.height - 0.75f) * kLiftPerMetre, 0.0f, 7.0f);
                if (out) held_ = false;
                return;
            }
        }
        // A ball in the air is never one man's alone: whoever of the other side stands beside him goes up too, a moment late.
        if (!clip_ && !m.keeper() && m.footballer() && c.time > 0.0 && c.uid != m.uid && c.height > 1.6f && c.time != duel_) {
            const float   lead = static_cast<float>(c.time - w.time), d = std::hypot(c.ball.x - m.x, c.ball.y - m.y);
            const Man*    him = w.find(c.uid);
            if (lead <= kClipHeader.contact - 0.035f && d < 1.9f && him && him->footballer() && him->side != m.side && speed_ < 6.5f) {
                duel_ = c.time;
                jump_ = clampv((c.height - 2.05f) * kLiftPerMetre, 2.5f, 7.0f);
                angle_ = std::atan2(c.ball.y - m.y, c.ball.x - m.x); dir_ = sector(angle_);
                play(kClipHeader, std::max(0.0f, kClipHeader.contact - 0.035f - lead));
                return;
            }
        }
        // A cross that he will hold: up for it with both hands, in time to meet it above all heads.
        if (const Touch& g = w.next_catch; m.keeper() && g.time > 0.0 && g.uid == m.uid && g.time != claimed_ && g.height > 1.55f) {
            const float lead = static_cast<float>(g.time - w.time);
            if (lead <= kClipClaim.contact) {
                claimed_ = g.time;
                jump_  = clampv((g.height - 1.80f) * kLiftPerMetre, 2.0f, 9.0f);
                angle_ = std::atan2(g.ball.y - m.y, g.ball.x - m.x); dir_ = sector(angle_);
                held_  = true;
                play(kClipClaim, std::max(0.0f, kClipClaim.contact - lead));
                return;
            }
        }
        if (clip_ && !(m.keeper() && clip_->anim >= A_BRAKE && clip_->anim <= A_LEAN_R)) return; // a keeper never finishes a turn while a shot is on its way
        // A ball he will have without a dive: on one knee behind it when it comes along the ground, else with his hands out to it.
        const Touch& g = w.next_catch;
        const bool   coming = m.keeper() && g.time > 0.0 && g.uid == m.uid;
        const float  aside = coming ? std::fabs(g.ball.y - m.y) : 9.0f;
        if (coming && !held_ && g.time != claimed_ && g.height <= 1.55f && m.z < 0.3f && speed_ < 3.0f && aside < (m.hint == FM3D_ANIM_GK_DIVE ? 0.75f : 1.2f)) {
            const float       lead = static_cast<float>(g.time - w.time);
            const bool        low = g.height < 0.45f && aside < 0.9f;
            const ActionClip& k = low ? kClipScoop : kClipCatch;
            const float       meet = low ? kClipScoop.contact : 0.070f;
            if (lead <= meet) {
                claimed_ = g.time; held_ = true; leaping_ = m.hint == FM3D_ANIM_GK_DIVE;
                angle_ = ball_far > 0.5f ? std::atan2(w.ball.y - m.y, w.ball.x - m.x) : angle_; dir_ = sector(angle_);
                play(k, std::max(0.0f, meet - lead));
            }
            return; // it comes to him: nothing to dive for
        }

        if (m.keeper()) {
            if (m.act == ACT_PUNCH) { // the game says so
                if (!punched_) { punched_ = true; jump_ = 4.5f; angle_ = m.aim; dir_ = sector(angle_); play(kClipPunch); }
                return;
            }
            punched_ = false;
            const bool leap = m.hint == FM3D_ANIM_GK_DIVE || m.z >= 0.45f;
            if (leap && !leaping_) { // one dive per leap, however long the game keeps reporting it
                // Which side? Where he is already going, else where the ball is.
                const float a = static_cast<float>(dir_) * kPi / 4.0f;
                Vec2        to{ m.vx, m.vy };
                if (to.len() < 0.8f) to = { 0.0f, ball_dy };
                // How high? As high as the ball will be beside him. Along the ground he never leaves the grass,
                // into the top corner he flies, and straight above him he only stretches.
                arrives_ = height_beside(m, w.ball, ball_far);
                const bool right = to.y * std::cos(a) - to.x * std::sin(a) >= 0.0f;
                fly_ = clampv(arrives_ - 0.8f, 0.0f, 1.5f) * kLiftPerMetre * 0.55f;
                const bool straight = std::hypot(w.ball.vx, w.ball.vy) > 11.0f && std::fabs(ball_dy) < 1.4f && arrives_ < 1.35f && std::fabs(m.vy) < 2.6f;
                if (straight && !w.spread && ball_far > 4.2f && ball_far < 9.0f) return; // straight at him: there is time to see whether he will hold it
                if (w.spread || straight) { angle_ = std::atan2(w.ball.y - m.y, w.ball.x - m.x); dir_ = sector(angle_); play(kClipStar); } // no time for anything else
                else if (arrives_ > 1.75f && std::fabs(ball_dy) < 0.75f && std::hypot(m.vx, m.vy) < 2.4f) play(kClipLeap);
                else if (arrives_ < 0.55f) play(right ? kClipLowR : kClipLowL);
                else if (arrives_ > 1.45f) { fly_ = clampv(arrives_ - 0.55f, 0.9f, 1.7f) * kLiftPerMetre * 0.58f; play(right ? kClipHighR : kClipHighL); }
                else play(right ? kClipDiveR : kClipDiveL);
                leaping_ = true;
                return;
            }
            leaping_ = leap;
            // The game lets the ball lie on the grass beside a keeper who has it. Whether it is in his
            // arms follows from who played it to him: m.hands, see Drama.
            const bool holds = m.hands && ball_far < 2.9f && w.ball.owner >= 0 && w.ball.owner < w.count && w.men[w.ball.owner].uid == m.uid;
            if (holds && !held_ && speed_ < 2.0f) play(kClipCatch);
            held_ = holds;
            return;
        }
        if (m.hint == FM3D_ANIM_TACKLE && fresh_hint) {
            if (w.ball.valid && w.ball.z > 1.3f && ball_far < 3.0f) { jump_ = 5.0f; play(kClipHeader); }
            else play(kClipSlide);
            return;
        }
        if (m.hint == FM3D_ANIM_HEADER && fresh_hint && ball_far < 2.2f) { jump_ = 5.0f; play(kClipHeader); }
    }

    void choose_gait(float dt, const Man& m) {
        // Thresholds come in pairs and every gait lasts a moment, so a speed that
        // hovers around one of them does not make the legs flicker between two.
        const float  s = speed_;
        const AnimId was = gait_;
        party_ = m.hint == FM3D_ANIM_CELEBRATE && w_replay_ == false;
        if ((gait_age_ += dt) < 0.14f) return;
        switch (gait_) {
            case A_IDLE:   if (s > 0.62f) gait_ = A_WALK; break;
            case A_WALK:   if (s > 2.0f) gait_ = A_RUN; else if (s < 0.24f) gait_ = A_IDLE; break;
            case A_RUN:    if (s > 5.4f) gait_ = A_SPRINT; else if (s < 1.6f) gait_ = A_WALK; break;
            case A_SPRINT: if (s < 4.6f) gait_ = A_RUN; break;
            default:       gait_ = s > 5.4f ? A_SPRINT : (s > 2.0f ? A_RUN : (s > 0.55f ? A_WALK : A_IDLE)); break;
        }
        if (gait_ != was) gait_age_ = 0.0f;
    }

    void turn(float dt, const Man& m, const World& w, float bx, float by, float ball_far) {
        w_replay_ = w.phase == FM3D_PHASE_REPLAY;
        if (clip_ && clip_->anim != A_GK_CATCH && clip_->anim != A_LEAN_L && clip_->anim != A_LEAN_R) return; // committed to the action
        if (m.act != ACT_NONE) { // he has something to show, and somebody to show it to
            angle_ = m.act == ACT_KNEES || m.act == ACT_PLANE || m.act == ACT_FALL ? m.aim : wrap_pi(angle_ + wrap_pi(m.aim - angle_) * (1.0f - std::exp(-16.0f * dt)));
            if (std::fabs(wrap_pi(angle_ - static_cast<float>(dir_) * kPi / 4.0f)) > kPi / 8.0f + 0.05f) dir_ = sector(angle_);
            return;
        }
        float want = angle_;
        const bool look = m.hint == FM3D_ANIM_JOCKEY || (m.keeper() && speed_ < 3.4f);
        if (speed_ > 0.5f && !look) want = std::atan2(m.vy, m.vx);
        else if (w.ball.valid && ball_far > 0.6f && !party_) want = std::atan2(by, bx);
        else if (speed_ <= 0.5f && ball_far <= 0.6f) want = m.facing;
        const float rate = speed_ > 0.5f ? 13.0f : 6.0f;
        angle_ = wrap_pi(angle_ + wrap_pi(want - angle_) * (1.0f - std::exp(-rate * dt)));
        // Keep the drawn direction until the man has really turned away from it.
        const float centre = static_cast<float>(dir_) * kPi / 4.0f;
        if (std::fabs(wrap_pi(angle_ - centre)) > kPi / 8.0f + 0.13f) dir_ = sector(angle_);
    }

    const AnimOut& compose(const Man& m, const World& w) {
        out_          = {};
        out_.dir      = dir_;
        out_.grounded = true;
        if (clip_) {
            out_.anim  = clip_->anim;
            out_.frame = clip_frame(*clip_, clip_t_);
            if (clip_->anim == A_HEADER) { // up and down round the moment of contact
                const float u = clampv((clip_t_ - 0.06f) / (2.0f * (clip_->contact - 0.06f)), 0.0f, 1.0f);
                out_.lift     = jump_ * 4.0f * u * (1.0f - u);
            }
            const AnimId a = clip_->anim;
            if (a == A_BICYCLE || a == A_DIVE_HEAD) { // highest when he meets it
                const float from = a == A_BICYCLE ? 0.09f : 0.05f, u = clampv((clip_t_ - from) / (2.0f * (clip_->contact - from)), 0.0f, 1.0f);
                out_.lift = jump_ * 4.0f * u * (1.0f - u);
            }
            const bool dive = a == A_GK_DIVE_L || a == A_GK_DIVE_R, top = a == A_GK_HIGH_L || a == A_GK_HIGH_R;
            if (dive || top || a == A_GK_LEAP || a == A_GK_PUNCH || a == A_GK_CLAIM) { // in the air between push and landing
                const float from = clip_->hold[0], till = from + clip_->hold[1] + clip_->hold[2] + (dive ? clip_->hold[3] * 0.65f : (top ? clip_->hold[3] + clip_->hold[4] : (a == A_GK_CLAIM ? clip_->hold[3] : 0.0f))), u = clampv((clip_t_ - from) / (till - from), 0.0f, 1.0f);
                out_.lift = (a == A_GK_PUNCH || a == A_GK_CLAIM ? jump_ : fly_) * 4.0f * u * (1.0f - u);
            }
            return out_;
        }
        const float t = m.act_t;
        switch (m.act) {
            case ACT_KNEES: out_.anim = A_KNEES; out_.frame = t < 0.09f || t > 2.34f ? 0 : (t < 0.46f ? 1 : (t < 0.95f ? 2 : (std::fmod(t, 0.44f) < 0.25f ? 3 : 2))); return out_;
            case ACT_HUG:   out_.anim = A_HUG; out_.frame = static_cast<int>(t * 3.6f) & 1; return out_;
            case ACT_CARD: case ACT_RAISE: case ACT_FLAG_UP: out_.anim = A_SIGNAL; out_.frame = t < 0.13f ? 0 : (t < 0.24f ? 1 : 2); return out_;
            case ACT_POINT: case ACT_FLAG_OUT: out_.anim = A_POINT; out_.frame = static_cast<int>(t * 2.4f) & 1; return out_;
            case ACT_HOLD:  out_.anim = A_THROW; out_.frame = t > 0.6f && std::fmod(t, 1.5f) > 1.22f ? 1 : 0; return out_; // rocks back now and then, looking for somebody
            case ACT_PLANE: out_.anim = A_PLANE; out_.frame = stride(A_PLANE); return out_;
            case ACT_HEAD:  out_.anim = A_HEADHOLD; out_.frame = t < 0.13f ? 0 : (t < 0.95f ? 1 : 2); return out_;
            case ACT_FALL: { static constexpr float till[6] = { 0.10f, 0.22f, 0.38f, 0.66f, 0.84f, 1.02f }; int f = 0; while (f < 6 && t >= till[f]) ++f; out_.anim = A_FALL; out_.frame = f; return out_; }
            case ACT_FISTS: out_.anim = A_FISTS; out_.frame = beat(t * 1.9f, 0.26f, 0.42f, 0.78f); return out_;
            case ACT_WIDE:  out_.anim = A_WIDE; out_.frame = t < 0.11f ? 0 : 1 + std::max(0, beat((t - 0.11f) * 0.52f, 0.0f, 0.30f, 0.72f) - 1); return out_;
            case ACT_PUMP:  out_.anim = A_PUMP; out_.frame = beat(t * 1.35f, 0.24f, 0.40f, 0.76f); return out_;
            case ACT_WALL: // t below 0: the kick is still to come
                out_.anim  = A_WALL;
                out_.frame = t < 0.0f || t > kWallUp + kWallAir + 0.10f ? 0 : (t < kWallUp || t > kWallUp + kWallAir ? 1 : 2);
                if (out_.frame == 2) { const float u = (t - kWallUp) / kWallAir; out_.lift = kWallJump * 4.0f * u * (1.0f - u); }
                return out_;
            case ACT_PLEAD: out_.anim = A_PLEAD; out_.frame = static_cast<int>(t * 3.0f) & 1; return out_;
            case ACT_HUDDLE: { static constexpr int kSway[4] = { 0, 1, 0, 2 }; out_.anim = A_HUDDLE; out_.frame = kSway[static_cast<int>(t * 4.4f) & 3]; return out_; }
            default: break;
        }
        if (rise_left_ > 0.0f) { out_.anim = rising_; out_.frame = 0; return out_; } // up off the ground, not in one jump
        if (party_ && m.footballer()) {
            const uint32_t way = mix32(m.uid ^ 0xCE1Eu); // everybody has his own way
            if (speed_ > 1.1f) { out_.anim = way % 5u == 0u ? A_PLANE : A_CELEB_RUN; out_.frame = stride(out_.anim); return out_; }
            out_.anim  = way % 7u < 2u ? A_FISTS : (way % 7u < 4u ? A_PUMP : (way % 7u == 4u ? A_WIDE : A_CELEB_JUMP));
            out_.frame = out_.anim == A_WIDE ? 1 + beat(clock_ * 0.6f, 0.34f, 0.72f, 1.0f) : beat(clock_ * (out_.anim == A_CELEB_JUMP ? 1.55f : (out_.anim == A_PUMP ? 1.35f : 1.9f)), 0.24f, 0.42f, 0.74f);
            return out_;
        }
        if (m.low && m.footballer()) { // heads down: nobody of the beaten side looks for the ball now
            if (speed_ < 0.55f) {
                out_.anim  = A_DOWN;
                out_.frame = m.keeper() ? (low_ < 4.0f ? 4 : 2) : static_cast<int>(mix32(m.uid + static_cast<uint32_t>(low_ / 3.1f) * 7919u) % 4u);
                return out_;
            }
            out_.droop = 2;
        }
        if (m.hint == FM3D_ANIM_THROW_IN && speed_ < 1.2f) { out_.anim = A_THROW; out_.frame = 0; return out_; }
        if (m.hint == FM3D_ANIM_PROTEST && speed_ < 0.6f) { out_.anim = A_CELEB_JUMP; out_.frame = 0; return out_; }
        if (gait_ == A_IDLE) {
            const float far_ = w.ball.valid ? std::hypot(w.ball.x - m.x, w.ball.y - m.y) : 99.0f;
            if (held_) { out_.anim = A_GK_CATCH; out_.frame = 3; return out_; }
            if (m.keeper() && far_ < 42.0f) { out_.anim = A_GK_READY; out_.frame = static_cast<int>(clock_ * 5.0f) % 4; return out_; }
            // Play is elsewhere or has stopped: hands go to the hips, or to the knees when the breath is short.
            if (m.footballer() && !m.keeper() && still_ > 0.9f && (far_ > 8.0f || w.phase == FM3D_PHASE_PAUSED)) {
                const float roll = hash01(m.uid * 31u + static_cast<uint32_t>(still_ / 6.0f) * 7919u), knees = 0.62f * sat((weary_ - 0.52f) * 2.2f), hips = knees + 0.14f + 0.55f * weary_;
                if (roll < hips) { out_.anim = roll < knees ? A_BENT : A_TIRED; out_.frame = static_cast<int>(clock_ * (3.2f + 3.6f * weary_)) % 4; return out_; }
            }
            out_.anim  = A_IDLE;
            out_.frame = static_cast<int>(clock_ * (3.6f + 2.4f * weary_)) % kFrameCount[A_IDLE]; // he breathes
            return out_;
        }
        out_.anim  = held_ ? A_GK_CARRY : ((carrying_ && gait_ != A_SPRINT && gait_ != A_WALK) ? A_DRIBBLE : gait_);
        out_.frame = stride(out_.anim);
        return out_;
    }
    int stride(AnimId a) const { return static_cast<int>(phase_ * static_cast<float>(kFrameCount[a])) % kFrameCount[a]; }
    static int beat(float t, float a, float b, float c) { const float u = t - std::floor(t); return u < a ? 0 : (u < b ? 1 : (u < c ? 2 : 3)); }

    static constexpr float kLiftPerMetre = 14.0f;
    static constexpr float kWallUp = 0.08f, kWallAir = 0.44f, kWallJump = 8.5f; // knees bent, in the air, pixels at the top of it

    float   speed_ = 0.0f, phase_ = 0.0f, clock_ = 0.0f, angle_ = 0.0f, jump_ = 0.0f, fly_ = 0.0f;
    int     dir_ = 2;
    AnimId  gait_ = A_IDLE, rising_ = A_IDLE;
    float   low_ = 0.0f;
    float   rise_left_ = 0.0f, gait_age_ = 9.0f;
    uint8_t hint_ = 0;
    bool    carrying_ = false, held_ = false, party_ = false, leaping_ = false, punched_ = false, w_replay_ = false;
    float   breath_ = 0.0f, weary_ = 0.0f, still_ = 0.0f;
    Vec2    quick_, lately_;                       // his velocity now and a little while ago
    float   since_turn_ = 9.0f, arrives_ = 0.0f;
    int     turns_ = 0;
    double  duel_ = -1.0, claimed_ = -1.0;
    const ActionClip* clip_ = nullptr;
    float   clip_t_ = 0.0f;
    double  served_ = -1.0;
    Touch   touch_;
    AnimOut out_;
};

} // namespace px
