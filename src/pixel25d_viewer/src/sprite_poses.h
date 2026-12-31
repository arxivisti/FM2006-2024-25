// =============================================================================
// sprite_poses.h - every animation as joint angles, in degrees.
//
// A pose is written for a man looking "forward"; the forge turns it into eight
// views. Swing is positive toward the front, spread is positive away from the
// body, knees and elbows only bend the way they do in life.
// CC0-1.0.
// =============================================================================
#pragma once

#include "common.h"

namespace px {

enum AnimId : uint8_t {
    A_IDLE, A_WALK, A_RUN, A_SPRINT, A_DRIBBLE,
    A_PASS, A_KICK, A_VOLLEY, A_SLIDE, A_HEADER,
    A_GK_READY, A_GK_DIVE_L, A_GK_DIVE_R, A_GK_CATCH,
    A_CELEB_RUN, A_CELEB_JUMP, A_THROW,
    A_DOWN,    // not steps of a movement but five ways to take a goal against
    A_KNEES,   // the scorer drops, slides on his knees with open arms, stays there, gets up
    A_HUG,     // two moments of a crowd round the scorer
    A_SIGNAL,  // one arm goes up: a card, a flag, a corner about to be taken
    A_POINT,   // to the spot, to the centre, to a man who should be somewhere else
    A_GK_LEAP, // straight up for a high ball
    A_GK_PUNCH, // the same, but with both fists through the ball
    A_GK_CARRY, // running with the ball held to the chest
    A_GK_PUNT,  // out of the hands and far up the pitch
    A_GK_THROW, // rolled or thrown out to a full back
    A_TIRED,    // hands on the hips, breathing hard
    A_BENT,     // hands on the knees
    A_PLANE,    // the aeroplane: arms out like wings, banking from side to side
    A_FISTS,    // both fists up, again and again
    A_GK_LOW_L, A_GK_LOW_R,   // along the grass, never off the ground: a shot at his feet
    A_GK_HIGH_L, A_GK_HIGH_R, // off one leg into the top corner, down on the shoulder and over
    A_GK_CLAIM, // comes for a cross, takes it over all heads with both hands and brings it down to his chest
    A_BRAKE,    // both heels in, the body back: he was running a moment ago
    A_LEAN_L, A_LEAN_R, // a sharp turn: the body lies into it
    A_HEADHOLD, // so close: both hands to the head
    A_FALL,     // brought down: trips, goes to the ground, pushes himself up, is on his feet again
    A_DIVE_HEAD, // full length through the air at a ball too low for a jump, down on the chest, up again
    A_BICYCLE,  // his back to the goal: up, legs like scissors, the ball struck over his own head, down on his shoulders, up again
    A_WIDE,     // stands before the stand with his arms wide open, and calls for more
    A_PUMP,     // one knee up, the fist pulled down
    A_HUDDLE,   // arms on the shoulders left and right, heads together
    A_GK_STAR,  // a shot from close by: arms and legs as wide as they go
    A_GK_SCOOP, // a ball along the ground straight at him: down on one knee behind it, up to the chest with it
    A_WALL,     // shoulder to shoulder at a free kick, hands before him; bends his knees, jumps
    A_PLEAD,    // both palms up: what have I done?
    A_STRETCH,  // a substitute warms up: a lunge, a heel to the seat, a bend to the side
    A_COUNT
};
inline constexpr int kFrameCount[A_COUNT] = { 6, 8, 8, 8, 8, 6, 7, 6, 5, 6, 4, 6, 6, 4, 8, 4, 5, 5, 4, 2, 3, 2, 4, 4, 8, 6, 4, 4, 4, 8, 4, 5, 5, 8, 8, 5, 3, 2, 2, 3, 7, 8, 8, 4, 4, 3, 4, 5, 3, 2, 3 };
inline constexpr int kMaxFrames = 8, kDirs = 8;

inline const char* anim_name(int a) {
    static const char* const n[A_COUNT] = { "IDLE", "WALK", "RUN", "SPRINT", "DRIBBLE", "PASS", "KICK", "VOLLEY", "SLIDE", "HEADER",
                                            "GK READY", "GK DIVE L", "GK DIVE R", "GK CATCH", "CELEBRATE", "GOAL JUMP", "THROW IN", "DOWNCAST", "KNEE SLIDE", "HUG", "SIGNAL", "POINT", "GK LEAP",
                                            "GK PUNCH", "GK CARRY", "GK PUNT", "GK THROW", "TIRED", "OUT OF BREATH", "AEROPLANE", "FISTS UP",
                                            "GK LOW L", "GK LOW R", "GK HIGH L", "GK HIGH R", "GK CLAIM", "BRAKE", "LEAN L", "LEAN R", "HANDS TO HEAD", "FALL",
                                            "DIVING HEADER", "OVERHEAD KICK", "ARMS WIDE", "FIST PUMP", "HUDDLE", "GK STAR", "GK SCOOP", "THE WALL", "WHO, ME?", "WARMING UP" };
    return (a >= 0 && a < A_COUNT) ? n[a] : "?";
}

inline constexpr bool is_dive(int a) { return a == A_GK_DIVE_L || a == A_GK_DIVE_R || (a >= A_GK_LOW_L && a <= A_GK_HIGH_R); }
// Stretched out on the ground, or about to be: his shadow is long then.
inline constexpr bool is_lying(int a, int f) {
    return a == A_SLIDE || ((a == A_GK_DIVE_L || a == A_GK_DIVE_R) && f > 0) || ((a == A_GK_LOW_L || a == A_GK_LOW_R) && f > 0 && f < 4) || ((a == A_GK_HIGH_L || a == A_GK_HIGH_R) && f > 2 && f < 7) || (a == A_FALL && f > 0 && f < 5) || (a == A_DIVE_HEAD && f > 0 && f < 7) || (a == A_BICYCLE && f > 4 && f < 7);
}
// Hair with some length flies up while the body comes down: twice in a full turn of the legs, and after every jump.
inline constexpr bool hair_flies(int a, int f) {
    switch (a) {
        case A_RUN: case A_SPRINT: case A_DRIBBLE: case A_CELEB_RUN: case A_PLANE: case A_GK_CARRY: return (f & 3) == 1 || (f & 3) == 2;
        case A_HEADER: return f == 3 || f == 4;
        case A_CELEB_JUMP: case A_FISTS: case A_GK_LEAP: case A_GK_PUNCH: case A_GK_CLAIM: return f == 3;
        case A_BRAKE: case A_LEAN_L: case A_LEAN_R: return f == 0;
        case A_FALL: return f == 1;
        case A_WALL: return f == 2;
        case A_DIVE_HEAD: return f > 0 && f < 4;
        case A_BICYCLE: return f > 1 && f < 5;
        case A_KNEES: return f == 1;
        default: return is_dive(a) && f > 0 && f < 4;
    }
}

struct LegPose { float swing = 0, spread = 4, knee = 4; };
struct ArmPose { float swing = 0, spread = 10, elbow = 14, fore_spread = 6; };

struct Pose {
    float   lift = 0.0f;   // pixels between the lowest boot and the grass
    float   lean = 0.0f;   // torso forward
    float   side = 0.0f;   // torso to the right
    float   twist = 0.0f;  // shoulders turned to the right about the spine
    LegPose left, right;
    ArmPose arm_l, arm_r;
    float   body_pitch = 0.0f, body_roll = 0.0f; // whole body about the pelvis: slides and dives
    float   body_yaw = 0.0f;
    float   pelvis = -1.0f;                      // absolute pelvis height; negative means "stand on the feet"
    float   head_fwd = 0.0f, head_up = 0.0f;     // extra head travel in pixels
    float   open = 0.0f;                         // turn the shoulders toward the camera in side views
    float   reach = 1.0f;                        // longer arms, or the big head would hide them
    float   tail = 0.0f, tail_up = 0.0f;         // the hem of the shirt behind him: how far it stands out, and how high, pixels
};

namespace pose_detail {

struct Gait {
    float thigh, thigh_bias, knee, knee_stance, lean, arm, elbow, arm_spread, flight;
};

inline LegPose gait_leg(float phase, const Gait& g) { // phase 0 reaches forward, 0.5 pushes off behind
    phase -= std::floor(phase);
    LegPose l;
    l.swing  = g.thigh * std::cos(kTau * phase) + g.thigh_bias;
    l.spread = 2.0f;
    if (phase < 0.5f) {
        l.knee = g.knee_stance * std::sin(kTau * phase) + 6.0f;
    } else {
        const float s = std::sin(kPi * (phase - 0.5f) * 2.0f);
        l.knee        = 6.0f + g.knee * s;
        l.swing += 20.0f * s; // the knee drives through ahead of the hip
    }
    return l;
}

inline Pose gait(float phase, const Gait& g) {
    Pose p;
    p.left  = gait_leg(phase, g);
    p.right = gait_leg(phase + 0.5f, g);
    const float c = std::cos(kTau * phase);
    p.arm_l  = { -g.arm * c, g.arm_spread, g.elbow, 0.0f };
    p.arm_r  = { g.arm * c, g.arm_spread, g.elbow, 0.0f };
    p.lean   = g.lean;
    p.twist  = -7.0f * c * (g.arm / 45.0f);
    p.lift   = g.flight * std::fabs(c);
    // The shirt fills with air at every push and falls back while he is in the air; at a walk it hangs.
    const float s = std::sin(2.0f * kTau * phase + 0.6f);
    p.tail    = g.flight > 1.0f ? (g.flight > 1.6f ? 1.55f : 0.75f) + 0.75f * s : 0.0f;
    p.tail_up = g.flight > 1.6f ? 0.9f + 0.9f * s : 0.35f;
    return p;
}

inline constexpr Gait kWalk   = { 24.0f, 0.0f, 34.0f, 6.0f, 2.0f, 24.0f, 18.0f, 9.0f, 0.0f };
inline constexpr Gait kRun    = { 40.0f, 2.0f, 74.0f, 18.0f, 9.0f, 42.0f, 74.0f, 14.0f, 1.3f };
inline constexpr Gait kClose  = { 36.0f, 6.0f, 62.0f, 24.0f, 13.0f, 30.0f, 52.0f, 34.0f, 0.8f };
inline constexpr Gait kSprint = { 54.0f, 4.0f, 98.0f, 22.0f, 18.0f, 60.0f, 88.0f, 14.0f, 1.9f };

} // namespace pose_detail

inline Pose make_pose(int anim, int frame) {
    using namespace pose_detail;
    Pose        p;
    const float t = static_cast<float>(frame) / static_cast<float>(kFrameCount[anim]);
    switch (anim) {
        case A_IDLE: {
            const float b = std::sin(kTau * t);
            p.left  = { 3.0f, 7.0f, 8.0f };
            p.right = { -2.0f, 7.0f, 6.0f };
            p.arm_l = { -4.0f + 3.0f * b, 15.0f, 24.0f, 4.0f };
            p.arm_r = { 2.0f + 3.0f * b, 15.0f, 24.0f, 4.0f };
            p.lean    = 2.0f;
            p.head_up = b > 0.5f ? 1.0f : 0.0f;
            break;
        }
        case A_WALK:   return gait(t, kWalk);
        case A_RUN:    return gait(t, kRun);
        case A_SPRINT: return gait(t, kSprint);
        case A_DRIBBLE: return gait(t, kClose); // shorter steps, arms out for balance

        case A_PASS: { // a short back-lift from the knee, the side of the boot, and the foot stays low
            static constexpr LegPose kick[6]  = { { -18, 4, 30 }, { -32, 5, 48 }, { 2, 6, 24 }, { 32, 6, 5 }, { 42, 3, 4 }, { 18, 2, 14 } };
            static constexpr float   lean[6]  = { 8, 10, 7, 3, 2, 5 }, fore[6] = { 16, 34, 20, 4, -6, 2 };
            p.right = kick[frame];
            p.left  = { frame < 3 ? 10.0f : 2.0f, 5.0f, frame < 3 ? 18.0f : 13.0f };
            p.arm_l = { fore[frame], 38.0f, 26.0f, 30.0f };
            p.arm_r = { 4.0f - fore[frame], 34.0f, 30.0f, 26.0f };
            p.lean  = lean[frame];
            break;
        }
        case A_KICK: { // a long last stride, the heel up behind, the whip, the strike, and the leg swings through as high as the chest
            static constexpr LegPose kick[7] = { { -34, 5, 44 }, { -64, 7, 98 }, { -18, 6, 86 }, { 38, 3, 8 }, { 78, 3, 4 }, { 100, 3, 12 }, { 42, 3, 34 } };
            static constexpr float   lean[7] = { 12, 14, 11, -3, -12, -16, -3 }, lift[7] = { 0, 0, 0, 0, 0.7f, 2.4f, 0 }, fore[7] = { 30, 46, 34, -20, -36, -40, -14 };
            p.right = kick[frame];
            p.left  = { frame < 3 ? 14.0f : (frame < 5 ? -6.0f : -14.0f), 5.0f, frame < 3 ? 22.0f : (frame == 5 ? 22.0f : 10.0f) };
            p.arm_l = { fore[frame], 62.0f, 20.0f, 58.0f };
            p.arm_r = { -fore[frame] * 1.05f, 52.0f, 22.0f, 48.0f };
            p.lean  = lean[frame];
            p.side  = frame < 4 ? -8.0f : -3.0f;
            p.twist = frame < 2 ? 14.0f : (frame < 5 ? -8.0f : -14.0f);
            p.lift  = lift[frame];
            break;
        }
        case A_VOLLEY: { // meets a dropping ball at hip height, body falling away from it
            static constexpr LegPose kick[6] = { { -46, 12, 96 }, { 8, 16, 92 }, { 52, 14, 46 }, { 82, 12, 2 }, { 100, 6, 8 }, { 48, 4, 34 } };
            static constexpr float   lean[6] = { 6, -6, -16, -24, -20, -4 }, lift[6] = { 0, 0.4f, 1.0f, 1.6f, 1.2f, 0 };
            p.right = kick[frame];
            p.left  = { frame < 2 ? 8.0f : -10.0f, 6.0f, 14.0f };
            p.arm_l = { frame < 2 ? 34.0f : -28.0f, 74.0f, 16.0f, 70.0f };
            p.arm_r = { frame < 2 ? -40.0f : 30.0f, 64.0f, 18.0f, 60.0f };
            p.lean  = lean[frame];
            p.side  = -9.0f;
            p.lift  = lift[frame];
            break;
        }
        case A_SLIDE: { // the leg goes out, down on the hip, slide with the right boot leading, hold, get up
            static constexpr float pelvis[5] = { 6.4f, 4.4f, 3.1f, 3.0f, 4.8f };
            static constexpr float pitch[5]  = { -20, -44, -59, -62, -30 };
            static constexpr LegPose lead[5]  = { { 66, 4, 24 }, { 88, 4, 8 }, { 93, 4, 2 }, { 96, 4, 0 }, { 80, 6, 58 } };
            static constexpr LegPose tuck[5]  = { { 26, 12, 70 }, { 56, 22, 108 }, { 74, 26, 118 }, { 78, 28, 120 }, { 42, 10, 104 } };
            p.pelvis     = pelvis[frame];
            p.body_pitch = pitch[frame];
            // Legs are given against the ground; the body leans back underneath them.
            p.right      = { lead[frame].swing + pitch[frame], lead[frame].spread, lead[frame].knee };
            p.left       = { tuck[frame].swing + pitch[frame], tuck[frame].spread, tuck[frame].knee };
            p.arm_l = { -30.0f, 44.0f, 14.0f, 40.0f };
            p.arm_r = { 46.0f, 48.0f, 24.0f, 46.0f };
            break;
        }
        case A_HEADER: { // gather, take off, arch like a bow, snap, nod it down, land
            static constexpr float lean[6]  = { 18, 2, -19, 12, 27, 13 };
            static constexpr float knee[6]  = { 62, 16, 62, 40, 26, 46 };
            static constexpr float swing[6] = { 34, 4, -15, 6, 16, 25 };
            static constexpr float arm[6]   = { -46, 62, 86, 14, -26, 8 };
            static constexpr float fwd[6]   = { 0, 0, -1.3f, 1.4f, 2.2f, 0.5f }, up[6] = { 0, 0, 0.6f, 0, -1.9f, -0.6f };
            p.left  = { swing[frame], 8.0f, knee[frame] };
            p.right = { swing[frame] - 14.0f, 8.0f, knee[frame] + 8.0f };
            p.arm_l = { arm[frame], 40.0f, 58.0f, 30.0f };
            p.arm_r = { arm[frame], 40.0f, 58.0f, 30.0f };
            p.lean     = lean[frame];
            p.head_fwd = fwd[frame];
            p.head_up  = up[frame];
            break;
        }
        case A_GK_READY: { // knees bent, weight forward, gloves wide
            const float b = std::sin(kTau * t);
            p.left  = { 34.0f, 17.0f, 58.0f + 6.0f * b };
            p.right = { 34.0f, 17.0f, 58.0f + 6.0f * b };
            p.arm_l = { 30.0f, 42.0f + 5.0f * b, 44.0f, 40.0f };
            p.arm_r = { 30.0f, 42.0f + 5.0f * b, 44.0f, 40.0f };
            p.lean  = 17.0f;
            break;
        }
        case A_GK_DIVE_L:
        case A_GK_DIVE_R: { // push, launch, rising, full stretch, land, lie
            const float s = anim == A_GK_DIVE_R ? 1.0f : -1.0f;
            static constexpr float roll[6]   = { 24, 50, 72, 86, 90, 90 };
            static constexpr float pelvis[6] = { 7.0f, 8.0f, 8.3f, 7.4f, 3.6f, 3.0f };
            static constexpr float reach[6]  = { 96, 140, 164, 174, 168, 150 };
            p.pelvis    = pelvis[frame];
            p.body_roll = s * roll[frame];
            p.body_yaw  = s * (frame == 0 ? -0.35f : -1.0f); // scaled by the forge: side views turn further
            p.reach     = frame == 0 ? 1.1f : (frame == 3 ? 1.64f : 1.42f); // on the tips of his fingers
            const bool flying = frame == 2 || frame == 3;                    // the upper knee pulled up, the other leg one line with the body
            LegPose push  = { frame == 0 ? 20.0f : (flying ? -18.0f : -12.0f), 6.0f, frame == 0 ? 54.0f : (flying ? 5.0f : 14.0f) };
            LegPose trail = { frame == 0 ? 34.0f : (flying ? 44.0f : 26.0f), 10.0f, frame == 0 ? 60.0f : (flying ? 84.0f : 52.0f) };
            ArmPose top   = { reach[frame], 10.0f, frame == 3 ? 4.0f : 10.0f, 6.0f };
            ArmPose low   = { reach[frame] - (frame == 3 ? 27.0f : 14.0f), 14.0f, 14.0f, 10.0f };
            if (s > 0) { p.right = push; p.left = trail; p.arm_r = low; p.arm_l = top; }
            else       { p.left = push; p.right = trail; p.arm_l = low; p.arm_r = top; }
            break;
        }
        case A_GK_CATCH: { // hands out to it, gives with it, curls up round it, stands with it
            static constexpr float arm[4] = { 92, 66, 56, 48 }, elb[4] = { 4, 44, 72, 76 }, lean[4] = { 11, 9, 25, 7 }, knee[4] = { 44, 34, 48, 26 }, swing[4] = { 25, 18, 30, 14 };
            p.left  = { swing[frame], 10.0f, knee[frame] };
            p.right = { swing[frame] - 5.0f, 10.0f, knee[frame] - 4.0f };
            p.arm_l = p.arm_r = { arm[frame], frame == 0 ? 3.0f : -4.0f, elb[frame], frame == 0 ? -4.0f : -16.0f };
            p.lean    = lean[frame];
            p.head_up = frame == 2 ? -1.0f : 0.0f; // his chin on the ball
            p.reach   = frame == 0 ? 1.42f : 1.0f;
            break;
        }
        case A_CELEB_RUN: { // aeroplane run, chin up
            p       = gait(t, kRun);
            p.lean  = 3.0f;
            const float w = 9.0f * std::sin(kTau * t);
            p.arm_l = { 6.0f, 118.0f + w, 4.0f, 122.0f + w };
            p.arm_r = { 6.0f, 118.0f - w, 4.0f, 122.0f - w };
            p.open  = 62.0f;
            p.reach = 1.12f;
            break;
        }
        case A_CELEB_JUMP: { // crouch, leap, fists high, land
            static constexpr float lift[4] = { 0, 3.0f, 5.0f, 1.0f };
            static constexpr float knee[4] = { 54, 12, 40, 28 };
            p.left  = { knee[frame] * 0.5f, 9.0f, knee[frame] };
            p.right = { knee[frame] * 0.4f, 9.0f, knee[frame] };
            const float up = frame == 0 ? 58.0f : 122.0f, fist = frame == 0 ? 74.0f : 152.0f;
            p.arm_l = { 8.0f, up, 12.0f, fist };
            p.arm_r = { 8.0f, up, 12.0f, fist };
            p.reach = 1.22f;
            p.open  = 62.0f;
            p.lift  = lift[frame];
            break;
        }
        case A_THROW: { // both hands: ball over the head, bent back like a bow, over the top, release, follow through on one toe
            static constexpr float arm[5]  = { 200, 214, 176, 128, 92 };
            static constexpr float lean[5] = { -9, -19, 1, 17, 25 };
            p.left  = { frame < 2 ? 12.0f : 20.0f, 6.0f, 14.0f };
            p.right = { frame < 2 ? -12.0f : -26.0f, 6.0f, frame < 3 ? 10.0f : 34.0f };
            p.arm_l = { arm[frame], 22.0f, 10.0f, -4.0f };
            p.arm_r = { arm[frame], 22.0f, 10.0f, -4.0f };
            p.reach = 1.75f;
            p.lean  = lean[frame];
            break;
        }
        case A_DOWN: { // hands on hips, on the knees, hanging, over the face; a keeper on his knees
            static constexpr float lean[5] = { 5, 40, 10, 12, 16 }, fwd[5] = { 0.9f, 0.5f, 1.3f, 0.6f, 1.0f }, head[5] = { -1.6f, -1.2f, -2.2f, -1.4f, -1.8f };
            static constexpr ArmPose arm[5] = { { -8.0f, 44.0f, 22.0f, -46.0f }, { 34.0f, 16.0f, 8.0f, 6.0f }, { 5.0f, 7.0f, 6.0f, 3.0f }, { 62.0f, 26.0f, 92.0f, -30.0f }, { 26.0f, 14.0f, 16.0f, -4.0f } };
            p.lean = lean[frame]; p.head_fwd = fwd[frame]; p.head_up = head[frame];
            p.arm_l = p.arm_r = arm[frame];
            p.left  = { 4.0f, 7.0f, 8.0f };
            p.right = { -2.0f, 7.0f, 6.0f };
            if (frame == 1) { p.left = { 16.0f, 9.0f, 30.0f }; p.right = { 12.0f, 9.0f, 28.0f }; }
            if (frame == 4) { p.left = { 14.0f, 8.0f, 106.0f }; p.right = { 6.0f, 8.0f, 98.0f }; p.pelvis = 5.0f; }
            break;
        }
        case A_KNEES: { // down, slide, slide with the chest out, sit on the heels with both fists up
            static constexpr float pelvis[4] = { 7.0f, 5.2f, 5.0f, 5.0f }, lean[4] = { -4, -17, -21, -8 };
            static constexpr float up[4] = { 62, 104, 118, 128 }, fist[4] = { 70, 108, 124, 156 };
            p.pelvis = pelvis[frame]; p.lean = lean[frame];
            p.left  = { frame == 0 ? 30.0f : 14.0f, 12.0f, frame == 0 ? 84.0f : 106.0f };
            p.right = { frame == 0 ? 18.0f : 6.0f, 12.0f, frame == 0 ? 76.0f : 99.0f };
            p.arm_l = { frame == 3 ? 8.0f : -10.0f, up[frame], frame == 3 ? 12.0f : 6.0f, fist[frame] };
            p.arm_r = p.arm_l;
            p.open  = 62.0f;
            p.reach = 1.16f;
            break;
        }
        case A_HUG: { // both arms round somebody, weight on the toes
            p.left  = { frame ? 10.0f : 4.0f, 8.0f, frame ? 22.0f : 8.0f };
            p.right = { frame ? -2.0f : -6.0f, 8.0f, frame ? 18.0f : 10.0f };
            p.arm_l = { 72.0f, 40.0f, 26.0f, -14.0f };
            p.arm_r = { frame ? 96.0f : 80.0f, 34.0f, 22.0f, -18.0f };
            p.lean  = 11.0f;
            p.reach = 1.18f;
            p.lift  = frame ? 1.4f : 0.0f;
            break;
        }
        case A_SIGNAL: { // hand to the pocket, on its way, straight up
            static constexpr ArmPose arm[3] = { { 34.0f, 10.0f, 96.0f, -22.0f }, { 118.0f, 24.0f, 34.0f, 8.0f }, { 178.0f, 9.0f, 3.0f, 5.0f } };
            p.left  = { 2.0f, 8.0f, 6.0f };
            p.right = { -2.0f, 8.0f, 6.0f };
            p.arm_l = { -6.0f, 16.0f, 22.0f, 4.0f };
            p.arm_r = arm[frame];
            p.lean  = frame == 2 ? -3.0f : 2.0f;
            p.reach = frame == 0 ? 1.1f : (frame == 1 ? 1.6f : 2.25f); // what he holds has to be seen above his head
            break;
        }
        case A_POINT: { // arm out toward it, a little above the shoulder, a step in the same direction
            p.left  = { 16.0f, 6.0f, 14.0f };
            p.right = { -14.0f, 6.0f, 10.0f };
            p.arm_l = { -14.0f, 16.0f, 26.0f, 6.0f };
            p.arm_r = { frame ? 102.0f : 96.0f, 5.0f, 2.0f, 4.0f };
            p.lean  = frame ? 8.0f : 5.0f;
            p.reach = 1.75f;
            break;
        }
        case A_GK_LEAP: { // gather, stretch with both gloves, hang, fall
            static constexpr float knee[4] = { 66, 12, 34, 30 }, swing[4] = { 36, -4, 8, 10 }, arm[4] = { 40, 166, 176, 150 }, lift[4] = { 0, 2.0f, 3.2f, 1.2f };
            p.left  = { swing[frame], 9.0f, knee[frame] };
            p.right = { swing[frame] - 10.0f, 9.0f, knee[frame] + 6.0f };
            p.arm_l = { arm[frame], 14.0f, frame == 0 ? 40.0f : 4.0f, 6.0f };
            p.arm_r = { arm[frame] + 6.0f, 14.0f, frame == 0 ? 40.0f : 4.0f, 6.0f };
            p.lean  = frame == 0 ? 14.0f : -5.0f;
            p.reach = frame == 0 ? 1.1f : 1.5f;
            p.lift  = lift[frame];
            break;
        }
        case A_GK_PUNCH: { // gather, one knee up and the fists to the shoulders, both through the ball, fall
            static constexpr float knee[4] = { 64, 14, 10, 34 }, swing[4] = { 36, -4, -14, 14 }, arm[4] = { 44, 84, 126, 70 }, elb[4] = { 70, 112, 2, 40 }, lift[4] = { 0, 1.6f, 3.4f, 1.0f };
            p.left  = { swing[frame], 9.0f, knee[frame] };
            p.right = { frame == 0 ? 14.0f : (frame == 1 ? 66.0f : (frame == 2 ? 54.0f : 4.0f)), 9.0f, frame == 0 ? 40.0f : (frame == 1 ? 100.0f : (frame == 2 ? 88.0f : 26.0f)) };
            p.arm_l = { arm[frame], frame == 2 ? 15.0f : 10.0f, elb[frame], frame == 2 ? 6.0f : -4.0f };
            p.arm_r = { arm[frame] + 5.0f, frame == 2 ? 15.0f : 10.0f, elb[frame], frame == 2 ? 6.0f : -4.0f };
            p.lean  = frame == 0 ? 15.0f : (frame == 2 ? 14.0f : 1.0f);
            p.reach = frame == 2 ? 1.92f : 1.15f;
            p.lift  = lift[frame];
            break;
        }
        case A_GK_CARRY: { // the legs run, the arms are round the ball
            p       = gait(t, kRun);
            p.twist = 0.0f;
            p.lean  = 8.0f;
            p.arm_l = { 50.0f, -4.0f, 80.0f, -18.0f };
            p.arm_r = { 50.0f, -4.0f, 80.0f, -18.0f };
            break;
        }
        case A_GK_PUNT: { // holds it out, lets it drop, leg back, meets it at the knee, swings through, lands
            static constexpr LegPose kick[6] = { { -8, 4, 12 }, { -26, 5, 48 }, { -46, 6, 88 }, { 50, 4, 10 }, { 106, 3, 6 }, { 40, 3, 32 } };
            static constexpr float   lean[6] = { 9, 11, 9, -8, -17, -3 }, lift[6] = { 0, 0, 0, 0.6f, 2.6f, 0 };
            p.right = kick[frame];
            p.left  = { frame < 3 ? 12.0f : -8.0f, 5.0f, frame < 3 ? 20.0f : 11.0f };
            p.arm_l = frame == 0 ? ArmPose{ 72.0f, -2.0f, 16.0f, -8.0f } : (frame < 3 ? ArmPose{ 56.0f, 30.0f, 12.0f, 26.0f } : ArmPose{ -14.0f, 70.0f, 14.0f, 66.0f });
            p.arm_r = frame == 0 ? ArmPose{ 72.0f, -2.0f, 16.0f, -8.0f } : (frame < 3 ? ArmPose{ -34.0f, 48.0f, 20.0f, 42.0f } : ArmPose{ 44.0f, 46.0f, 20.0f, 40.0f });
            p.lean  = lean[frame];
            p.lift  = lift[frame];
            break;
        }
        case A_GK_THROW: { // the arm goes back, over the shoulder, lets go, follows
            static constexpr ArmPose arm[4] = { { -74.0f, 34.0f, 14.0f, 26.0f }, { 176.0f, 24.0f, 34.0f, 10.0f }, { 112.0f, 10.0f, 8.0f, 4.0f }, { 46.0f, 6.0f, 14.0f, 0.0f } };
            static constexpr float   lean[4] = { -8, -3, 14, 21 }, other[4] = { 74, 48, -18, -34 };
            p.arm_r = arm[frame];
            p.arm_l = { other[frame], 24.0f, 14.0f, 18.0f };
            p.left  = { frame < 2 ? 26.0f : 18.0f, 6.0f, frame < 2 ? 12.0f : 26.0f };
            p.right = { frame < 2 ? -12.0f : -28.0f, 6.0f, frame < 2 ? 18.0f : 26.0f };
            p.lean  = lean[frame];
            p.twist = frame == 0 ? 20.0f : (frame == 1 ? 8.0f : -14.0f);
            p.reach = 1.35f;
            break;
        }
        case A_TIRED: { // hands on the hips; chest and shoulders go up and down
            const float b = std::sin(kTau * t);
            p.left  = { 5.0f, 8.0f, 7.0f };
            p.right = { -4.0f, 8.0f, 9.0f };
            p.arm_l = p.arm_r = { -8.0f, 46.0f + 4.0f * b, 24.0f, -46.0f };
            p.lean     = 5.0f - 4.0f * b;
            p.head_fwd = 0.6f;
            p.head_up  = b > 0.5f ? 0.0f : (b < -0.5f ? -1.6f : -0.8f);
            break;
        }
        case A_BENT: { // hands on the knees, the whole back breathes
            const float b = std::sin(kTau * t);
            p.left  = { 17.0f, 9.0f, 30.0f };
            p.right = { 12.0f, 9.0f, 27.0f };
            p.arm_l = p.arm_r = { 35.0f - 2.0f * b, 17.0f, 8.0f, 6.0f };
            p.lean     = 39.0f - 5.0f * b;
            p.head_fwd = 0.6f;
            p.head_up  = b > 0.5f ? 0.2f : (b < -0.5f ? -1.8f : -1.0f);
            break;
        }
        case A_PLANE: { // wings out, banking with every stride
            const float b = std::sin(kTau * t);
            p       = gait(t, kRun);
            p.twist = 0.0f;
            p.lean  = 7.0f;
            p.side  = 11.0f * b;
            p.arm_l = { 3.0f, 91.0f - 15.0f * b, 2.0f, 93.0f - 15.0f * b };
            p.arm_r = { 3.0f, 91.0f + 15.0f * b, 2.0f, 93.0f + 15.0f * b };
            p.open  = 70.0f;
            p.reach = 1.24f;
            break;
        }
        case A_FISTS: { // from the chest up into the air, and down again
            static constexpr float up[4] = { 62, 112, 146, 120 }, fist[4] = { 112, 142, 162, 146 }, lift[4] = { 0, 0.7f, 2.0f, 0.4f }, knee[4] = { 34, 12, 6, 18 };
            p.left  = { knee[frame] * 0.5f, 9.0f, knee[frame] };
            p.right = { knee[frame] * 0.4f, 9.0f, knee[frame] };
            p.arm_l = p.arm_r = { 10.0f, up[frame], 10.0f, fist[frame] };
            p.lean  = frame == 0 ? 5.0f : -5.0f;
            p.open  = 62.0f;
            p.reach = 1.14f;
            p.lift  = lift[frame];
            break;
        }
        case A_GK_LOW_L:
        case A_GK_LOW_R: { // the knee gives way, down on the hip, long and flat, the ball smothered, up on one knee
            const float s = anim == A_GK_LOW_R ? 1.0f : -1.0f;
            static constexpr float roll[5]   = { 34, 70, 91, 90, 40 };
            static constexpr float pelvis[5] = { 5.2f, 3.4f, 2.5f, 2.5f, 4.8f };
            static constexpr float reach[5]  = { 84, 138, 172, 112, 58 };
            p.pelvis    = pelvis[frame];
            p.body_roll = s * roll[frame];
            p.body_yaw  = s * (frame == 0 ? -0.30f : (frame == 4 ? -0.35f : -1.0f));
            p.reach     = frame == 2 ? 1.62f : (frame == 1 ? 1.30f : 1.10f);
            const LegPose under = { frame < 2 ? 34.0f : (frame == 2 ? 8.0f : 30.0f), 7.0f, frame < 2 ? 88.0f : (frame == 2 ? 30.0f : 86.0f) }; // the leg he falls over
            const LegPose upper = { frame < 2 ? -8.0f : (frame == 2 ? -20.0f : 22.0f), 9.0f, frame == 2 ? 12.0f : 40.0f };
            const ArmPose top = { reach[frame], 8.0f, frame == 3 ? 66.0f : 8.0f, frame == 3 ? -10.0f : 4.0f }, low = { reach[frame] - 8.0f, 12.0f, frame == 3 ? 70.0f : 10.0f, frame == 3 ? -8.0f : 8.0f };
            if (s > 0) { p.right = under; p.left = upper; p.arm_r = low; p.arm_l = top; }
            else       { p.left = under; p.right = upper; p.arm_l = low; p.arm_r = top; }
            break;
        }
        case A_GK_HIGH_L:
        case A_GK_HIGH_R: { // deep, off one leg, rising, all of him one line up to the corner, coming down, on the shoulder, rolled up and over, on one knee
            const float s = anim == A_GK_HIGH_R ? 1.0f : -1.0f;
            static constexpr float roll[8]   = { 12, 22, 32, 40, 66, 98, 158, 24 };
            static constexpr float pelvis[8] = { 6.6f, 9.6f, 11.0f, 11.4f, 8.0f, 4.4f, 4.6f, 5.2f };
            static constexpr float reach[8]  = { 60, 150, 172, 180, 176, 150, 60, 50 };
            p.pelvis    = pelvis[frame];
            p.body_roll = s * roll[frame];
            p.body_yaw  = s * (frame == 0 || frame == 7 ? -0.30f : -0.85f);
            p.reach     = frame == 3 ? 1.72f : (frame > 0 && frame < 5 ? 1.50f : 1.10f);
            LegPose push  = { frame == 0 ? 26.0f : (frame < 5 ? -16.0f : 60.0f), 5.0f, frame == 0 ? 72.0f : (frame < 5 ? 6.0f : 108.0f) };
            LegPose trail = { frame == 0 ? 36.0f : (frame < 3 ? 58.0f : (frame < 5 ? 30.0f : 66.0f)), 9.0f, frame == 0 ? 70.0f : (frame < 3 ? 92.0f : (frame < 5 ? 48.0f : 112.0f)) };
            const bool tucked = frame == 6;
            ArmPose top = { reach[frame], 6.0f, tucked ? 84.0f : 4.0f, tucked ? -14.0f : 2.0f }, low = { reach[frame] - (frame == 3 ? 34.0f : 16.0f), 14.0f, tucked ? 84.0f : 14.0f, tucked ? -14.0f : 10.0f };
            if (frame == 7) { push = { 30.0f, 8.0f, 100.0f }; trail = { 62.0f, 9.0f, 74.0f }; top = { 44.0f, 14.0f, 30.0f, 4.0f }; low = { 40.0f, 14.0f, 30.0f, 4.0f }; }
            if (s > 0) { p.right = push; p.left = trail; p.arm_r = low; p.arm_l = top; }
            else       { p.left = push; p.right = trail; p.arm_l = low; p.arm_r = top; }
            break;
        }
        case A_GK_CLAIM: { // gather, up off one leg with the other knee high, both gloves on it over his head, down to the chest, landed
            static constexpr float arm[5] = { 46, 150, 172, 84, 52 }, elb[5] = { 46, 18, 6, 78, 78 }, lift[5] = { 0, 2.4f, 3.6f, 1.4f, 0 }, lean[5] = { 15, -2, -5, 4, 12 };
            p.left  = { frame == 0 ? 34.0f : (frame == 4 ? 26.0f : -6.0f), 7.0f, frame == 0 ? 62.0f : (frame == 4 ? 52.0f : 8.0f) };
            p.right = { frame == 0 ? 26.0f : (frame == 4 ? 14.0f : 74.0f), 7.0f, frame == 0 ? 58.0f : (frame == 4 ? 46.0f : 96.0f) };
            p.arm_l = p.arm_r = { arm[frame], frame == 1 || frame == 2 ? 13.0f : -4.0f, elb[frame], frame < 3 ? -10.0f : -18.0f };
            p.lean  = lean[frame];
            p.reach = frame == 2 ? 1.60f : (frame == 1 ? 1.42f : 1.12f);
            p.lift  = lift[frame];
            break;
        }
        case A_BRAKE: { // the front leg stiff before him, sits back into it, gathers himself
            static constexpr float lean[3] = { -17, -24, 6 }, down[3] = { 26, 44, 40 };
            p.left  = { frame == 2 ? 22.0f : 52.0f, 8.0f, frame == 2 ? 40.0f : 10.0f };
            p.right = { frame == 2 ? 4.0f : 12.0f, 8.0f, down[frame] + 18.0f };
            p.arm_l = { frame == 2 ? 10.0f : -44.0f, 44.0f, 22.0f, 40.0f };
            p.arm_r = { frame == 2 ? 16.0f : 34.0f, 46.0f, 30.0f, 42.0f };
            p.lean  = lean[frame];
            p.head_fwd = frame == 2 ? 0.0f : 1.2f; // his eyes stay on the ball
            break;
        }
        case A_LEAN_L:
        case A_LEAN_R: { // the outer leg pushes, the body lies into the turn, the arms balance
            const float s = anim == A_LEAN_R ? 1.0f : -1.0f;
            p.side  = s * (frame ? 21.0f : 29.0f);
            p.lean  = 7.0f;
            p.twist = s * 16.0f;
            const LegPose outer = { frame ? 6.0f : -20.0f, 21.0f, frame ? 26.0f : 8.0f }, inner = { frame ? 14.0f : 30.0f, 3.0f, frame ? 30.0f : 60.0f };
            const ArmPose high = { -14.0f, 74.0f, 24.0f, 70.0f }, low = { 24.0f, 26.0f, 40.0f, 22.0f };
            if (s > 0) { p.left = outer; p.right = inner; p.arm_l = high; p.arm_r = low; }
            else       { p.right = outer; p.left = inner; p.arm_r = high; p.arm_l = low; }
            break;
        }
        case A_HEADHOLD: { // on their way up, both on the head, bent over with it
            static constexpr float up[3] = { 74, 116, 112 }, fore[3] = { 140, 228, 226 };
            p.left  = { 5.0f, 8.0f, frame == 2 ? 22.0f : 8.0f };
            p.right = { -3.0f, 8.0f, frame == 2 ? 20.0f : 7.0f };
            p.arm_l = p.arm_r = { frame == 2 ? 20.0f : 6.0f, up[frame], 8.0f, fore[frame] };
            p.open  = 40.0f;
            p.lean     = frame == 2 ? 20.0f : (frame == 1 ? -7.0f : 2.0f);
            p.head_up  = frame == 2 ? -1.4f : (frame == 1 ? 0.6f : 0.0f);
            p.head_fwd = frame == 2 ? 0.8f : (frame == 1 ? -0.6f : 0.0f);
            p.reach = frame ? 1.30f : 1.12f;
            break;
        }
        case A_FALL: { // the trip, out at full length, on the ground, lies, up on his hands, one knee, stands
            static constexpr float pitch[7] = { 0, 56, 88, 90, 52, 0, 0 }, pelvis[7] = { -1, 7.4f, 2.9f, 2.6f, 4.8f, 5.6f, -1 }, lean[7] = { 38, 0, 0, 0, 0, 24, 22 };
            p.body_pitch = pitch[frame];
            p.pelvis     = pelvis[frame];
            p.lean       = lean[frame];
            static constexpr LegPose a[7] = { { -34, 6, 30 }, { -14, 7, 34 }, { -4, 8, 10 }, { -2, 9, 26 }, { 40, 8, 96 }, { 60, 8, 78 }, { 20, 8, 34 } };
            static constexpr LegPose b[7] = { { 30, 6, 52 }, { 14, 6, 62 }, { 6, 6, 24 }, { 4, 7, 8 }, { 30, 7, 100 }, { 6, 8, 100 }, { 2, 8, 24 } };
            p.left = a[frame]; p.right = b[frame];
            static constexpr ArmPose arm[7] = { { 64, 34, 20, 30 }, { 116, 22, 18, 18 }, { 140, 28, 22, 22 }, { 122, 40, 62, 30 }, { 86, 20, 10, 16 }, { 42, 18, 26, 12 }, { 14, 20, 30, 12 } };
            p.arm_l = p.arm_r = arm[frame];
            p.reach = frame > 0 && frame < 5 ? 1.25f : 1.05f;
            break;
        }
        case A_DIVE_HEAD: { // drives off one leg, launched, at full stretch when he meets it, down, on the chest, slides, up on his hands, one knee
            static constexpr float pitch[8] = { 0, 50, 80, 92, 92, 88, 52, 0 }, pelvis[8] = { -1, 8.0f, 8.6f, 6.0f, 2.8f, 2.6f, 4.8f, 5.6f }, lean[8] = { 42, 8, 2, -6, -12, -8, 0, 24 };
            static constexpr LegPose a[8] = { { 38, 6, 74 }, { -12, 7, 14 }, { -10, 9, 8 }, { -14, 8, 30 }, { -6, 9, 16 }, { 4, 9, 62 }, { 40, 8, 96 }, { 60, 8, 78 } };
            static constexpr LegPose b[8] = { { -34, 6, 34 }, { -30, 7, 40 }, { -20, 8, 34 }, { -8, 8, 56 }, { 0, 8, 38 }, { -2, 8, 40 }, { 30, 7, 100 }, { 6, 8, 100 } };
            static constexpr ArmPose arm[8] = { { -52, 30, 26, 24 }, { 34, 50, 20, 44 }, { 22, 72, 14, 70 }, { 112, 40, 20, 32 }, { 142, 32, 26, 26 }, { 122, 40, 66, 28 }, { 86, 20, 10, 16 }, { 42, 18, 26, 12 } };
            p.body_pitch = pitch[frame]; p.pelvis = pelvis[frame]; p.lean = lean[frame];
            p.left = a[frame]; p.right = b[frame];
            p.arm_l = p.arm_r = arm[frame];
            p.head_fwd = frame == 2 ? 1.4f : 0.0f;
            p.head_up  = frame == 2 || frame == 3 ? -1.0f : 0.0f;
            p.reach = frame > 0 && frame < 7 ? 1.24f : 1.05f;
            break;
        }
        case A_BICYCLE: { // sits into it, the first knee goes up, scissors, the boot above his head, swings on, down on his shoulders, rolls, one knee
            static constexpr float pitch[8] = { -8, -38, -74, -100, -108, -90, -46, 0 }, pelvis[8] = { -1, 9.4f, 12.0f, 13.0f, 9.6f, 3.0f, 3.6f, 5.6f };
            static constexpr LegPose lead[8] = { { 12, 8, 54 }, { 18, 8, 30 }, { 74, 7, 66 }, { 124, 5, 4 }, { 134, 5, 26 }, { 92, 8, 52 }, { 54, 7, 74 }, { 60, 8, 78 } }; // the one that strikes
            static constexpr LegPose help[8] = { { 26, 8, 60 }, { 94, 8, 46 }, { 92, 9, 34 }, { 48, 10, 74 }, { 58, 10, 88 }, { 68, 10, 70 }, { 34, 12, 100 }, { 6, 8, 100 } };
            static constexpr ArmPose arm[8] = { { -34, 42, 30, 34 }, { 26, 74, 16, 70 }, { 8, 82, 12, 80 }, { -14, 80, 10, 78 }, { -52, 62, 12, 56 }, { -30, 78, 14, 74 }, { -44, 36, 12, 30 }, { 42, 18, 26, 12 } };
            p.body_pitch = pitch[frame]; p.pelvis = pelvis[frame];
            p.lean  = frame == 7 ? 24.0f : 0.0f;
            p.right = lead[frame]; p.left = help[frame];
            p.arm_l = p.arm_r = arm[frame];
            p.head_up = frame == 3 || frame == 4 ? -6.0f : (frame == 2 ? -3.0f : (frame == 5 ? -1.0f : 0.0f)); // the head is drawn upright: down with it when he hangs in the air upside down
            p.reach = frame > 0 && frame < 6 ? 1.22f : 1.05f;
            break;
        }
        case A_WIDE: { // opens them, wide, wider with the chin up, both hands wave: louder
            static constexpr float up[4] = { 62, 98, 108, 84 }, fore[4] = { 66, 106, 120, 134 };
            p.left  = { 6.0f, 14.0f, 7.0f };
            p.right = { -5.0f, 14.0f, 8.0f };
            p.arm_l = p.arm_r = { frame == 3 ? 12.0f : -12.0f, up[frame], frame == 3 ? 30.0f : 4.0f, fore[frame] };
            p.lean     = frame == 0 ? 0.0f : (frame == 2 ? -14.0f : -9.0f);
            p.head_up  = frame == 2 ? 0.8f : 0.0f;
            p.head_fwd = frame == 2 ? -0.6f : 0.0f;
            p.open  = 66.0f;
            p.reach = 1.24f;
            break;
        }
        case A_PUMP: { // the fist beside his ear, pulled down with the knee coming up, clenched, on its way up again
            static constexpr ArmPose arm[4] = { { 92, 30, 104, 24 }, { 34, 26, 118, 14 }, { 8, 26, 108, 14 }, { 58, 28, 112, 18 } };
            static constexpr float   knee[4] = { 30, 96, 54, 14 }, swing[4] = { 14, 68, 30, 6 }, lean[4] = { -9, 9, 15, -2 };
            p.right = { swing[frame], 7.0f, knee[frame] };
            p.left  = { frame == 1 ? -4.0f : 4.0f, 7.0f, frame == 2 ? 30.0f : 10.0f };
            p.arm_r = arm[frame];
            p.arm_l = { 14.0f, 24.0f, 72.0f, 10.0f };
            p.lean    = lean[frame];
            p.head_up = frame == 2 ? -1.0f : 0.0f;
            p.open    = 46.0f;
            p.reach   = 1.12f;
            break;
        }
        case A_HUDDLE: { // leaning in, up on the toes, down again
            p.left  = { frame == 1 ? 16.0f : 10.0f, 9.0f, frame == 1 ? 26.0f : 14.0f };
            p.right = { frame == 1 ? 2.0f : -4.0f, 9.0f, frame == 1 ? 24.0f : 12.0f };
            p.arm_l = p.arm_r = { 44.0f, 84.0f, 6.0f, 78.0f };
            p.lean     = frame == 1 ? 31.0f : 25.0f;
            p.head_fwd = 0.7f;
            p.head_up  = frame == 2 ? -0.6f : -1.4f;
            p.lift     = frame == 2 ? 1.0f : 0.0f;
            p.reach    = 1.10f;
            break;
        }
        case A_GK_STAR: { // drops his weight, throws everything out, holds it, gathers himself
            p.left  = p.right = frame == 0 ? LegPose{ 32.0f, 26.0f, 66.0f } : (frame == 3 ? LegPose{ 34.0f, 20.0f, 66.0f } : LegPose{ 16.0f, frame == 1 ? 52.0f : 58.0f, 12.0f });
            if (frame == 1 || frame == 2) { p.left.swing = 20.0f; p.right.swing = 6.0f; p.right.knee = 24.0f; }
            p.arm_l = p.arm_r = frame == 0 ? ArmPose{ 30.0f, 58.0f, 30.0f, 56.0f } : (frame == 3 ? ArmPose{ 32.0f, 40.0f, 40.0f, 36.0f } : ArmPose{ 8.0f, frame == 1 ? 92.0f : 102.0f, 4.0f, frame == 1 ? 96.0f : 110.0f });
            p.lean  = frame == 1 || frame == 2 ? 4.0f : 15.0f;
            p.open  = frame == 1 || frame == 2 ? 60.0f : 0.0f;
            p.reach = frame == 1 || frame == 2 ? 1.36f : 1.08f;
            break;
        }
        case A_GK_SCOOP: { // a step, down on one knee with the gloves on the grass, rolls it in, holds it there, stands
            static constexpr float lean[5] = { 30, 50, 38, 20, 7 }, pelvis[5] = { -1, 5.4f, 5.0f, 5.2f, -1 };
            static constexpr ArmPose arm[5] = { { 40, 4, 12, -4 }, { 52, 2, 6, -6 }, { 50, -2, 62, -14 }, { 50, -4, 80, -18 }, { 48, -4, 76, -16 } };
            p.lean = lean[frame]; p.pelvis = pelvis[frame];
            p.left  = frame == 0 ? LegPose{ 38.0f, 7.0f, 62.0f } : (frame == 4 ? LegPose{ 14.0f, 10.0f, 26.0f } : LegPose{ 66.0f, 9.0f, 88.0f });
            p.right = frame == 0 ? LegPose{ 2.0f, 7.0f, 60.0f } : (frame == 4 ? LegPose{ 8.0f, 10.0f, 22.0f } : LegPose{ 6.0f, 8.0f, 98.0f });
            p.arm_l = p.arm_r = arm[frame];
            p.head_up  = frame == 1 ? -1.2f : (frame == 2 ? -0.6f : 0.0f);
            p.reach = frame == 1 ? 1.34f : 1.08f;
            break;
        }
        case A_WALL: { // stands, bends his knees, is in the air with his legs tucked under him; the hands stay where they are
            p.left  = frame == 1 ? LegPose{ 34.0f, 4.0f, 62.0f } : (frame == 2 ? LegPose{ -4.0f, 3.0f, 34.0f } : LegPose{ 2.0f, 3.0f, 5.0f });
            p.right = frame == 1 ? LegPose{ 26.0f, 4.0f, 56.0f } : (frame == 2 ? LegPose{ -16.0f, 3.0f, 52.0f } : LegPose{ -2.0f, 3.0f, 5.0f });
            p.arm_l = p.arm_r = frame == 2 ? ArmPose{ 26.0f, 6.0f, 34.0f, -22.0f } : ArmPose{ 20.0f, 4.0f, 34.0f, -26.0f };
            p.lean    = frame == 1 ? 15.0f : (frame == 2 ? -4.0f : 4.0f);
            p.head_up = frame == 2 ? 0.8f : (frame == 1 ? -0.8f : -0.4f); // he pulls it in
            p.lift    = frame == 2 ? 1.0f : 0.0f;
            p.reach   = 1.06f;
            break;
        }
        case A_PLEAD: { // the shoulders go up with the hands
            p.left  = { 4.0f, 10.0f, 7.0f };
            p.right = { -4.0f, 10.0f, 7.0f };
            p.arm_l = p.arm_r = { 14.0f, frame ? 44.0f : 34.0f, 58.0f, frame ? 98.0f : 84.0f };
            p.lean     = frame ? 1.0f : 5.0f;
            p.head_up  = frame ? -0.7f : 0.0f;
            p.open  = 58.0f;
            p.reach = 1.20f;
            break;
        }
        case A_STRETCH: {
            if (frame == 0) { p.left = { 62.0f, 5.0f, 66.0f }; p.right = { -34.0f, 5.0f, 8.0f }; p.arm_l = p.arm_r = { 48.0f, 6.0f, 22.0f, 4.0f }; p.lean = 12.0f; }
            if (frame == 1) { p.left = { 2.0f, 4.0f, 6.0f }; p.right = { -10.0f, 5.0f, 128.0f }; p.arm_r = { -34.0f, 12.0f, 20.0f, 8.0f }; p.arm_l = { 30.0f, 62.0f, 20.0f, 58.0f }; p.lean = 3.0f; }
            if (frame == 2) { p.left = { 3.0f, 19.0f, 5.0f }; p.right = { -3.0f, 19.0f, 5.0f }; p.arm_l = { 10.0f, 164.0f, 14.0f, 176.0f }; p.arm_r = { 6.0f, 34.0f, 60.0f, -4.0f }; p.side = 20.0f; p.open = 40.0f; p.reach = 1.18f; }
            break;
        }
        default: break;
    }
    return p;
}

} // namespace px
