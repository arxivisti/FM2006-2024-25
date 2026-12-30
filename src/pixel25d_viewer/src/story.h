// =============================================================================
// story.h - eleven more passages of play, the ones an attack does not have: a corner
// with a header and a save, a late tackle and a card, an offside, a throw-in, a
// penalty, a keeper's two busy minutes, a shot against the post, a diving header, an
// overhead kick, a keeper on one knee and one with arms and legs wide. Like the attack of
// demo_match.h it speaks the contract of the real game and nothing else: that it is a
// throw-in, a flag, a card, a punch or the woodwork, the view finds out.
//
//    0.0 corner from the far side      7.5 foul and yellow card
//   16.0 offside                      23.5 throw-in         29.0 penalty, goal
//   43.0 cross punched away, shot caught, carried and punted, duel in the air
//   54.5 against the post, saved along the grass, saved in the top corner
//   65.0 cross held with both hands, rolled out, the full back is brought down
//   75.5 diving header, wide             80.5 overhead kick, held
//   86.5 along the ground into his arms, thrown to the wrong man, blocked from close by
// CC0-1.0.
// =============================================================================
#pragma once

#include "demo_match.h"

namespace px {

class StoryMatch final : public ScriptedMatch {
public:
    enum Passage : int { Corner, Foul, Offside, ThrowIn, Penalty, Keeper, Chances, Cross, Diving, Overhead, Doorstep, kPassages };
    static constexpr float  kStart[kPassages + 1] = { 0.0f, 7.5f, 16.0f, 23.5f, 29.0f, 43.0f, 54.5f, 65.0f, 75.5f, 80.5f, 86.5f, 94.5f };
    static constexpr double kLoop = 94.5;
    static constexpr int    kTakesIt = 6; // the penalty
    // When it happens, seconds from the beginning of its passage.
    static constexpr float kKickAt = 2.25f, kHeadAt = 3.75f, kSaveAt = 4.15f, kFoulAt = 1.75f, kPassAt = 1.1f, kThrowAt = 2.3f, kShotAt = 3.3f, kInAt = 3.72f;
    static constexpr float kCrossAt = 0.9f, kPunchAt = 2.15f, kAgainAt = 3.35f, kCatchAt = 4.15f, kPuntAt = 7.5f, kDuelAt = 9.9f;
    static constexpr float kWideAt = 1.2f, kPostAt = 1.85f, kLowAt = 4.5f, kLowSaveAt = 5.0f, kHighAt = 7.4f, kHighSaveAt = 7.95f; // Chances
    static constexpr float kSwingAt = 0.9f, kClaimAt = 2.2f, kRollAt = 5.0f, kTripAt = 8.15f;                                    // Cross
    static constexpr float kLowCrossAt = 0.9f, kNodAt = 2.05f;                                                                  // Diving
    static constexpr float kLobAt = 1.0f, kUpsideAt = 2.5f, kHeldAt = 3.0f;                                                     // Overhead
    static constexpr float kSkidAt = 0.8f, kScoopAt = 1.9f, kLooseAt = 3.5f, kNearAt = 5.1f, kBlockAt = 5.44f;                  // Doorstep
    bool red = false; // the tackle was worse than that

protected:
    double length() const override { return kLoop; }
    int passage(float t) const override { int p = 0; while (p + 1 < kPassages && t >= kStart[p + 1]) ++p; return p; }

    // ---- the ball ---------------------------------------------------------------
    enum Way : uint8_t { Still, Fly, Roll, Skid, Carry, Hold }; // Skid: along the ground and hardly slower for it
    struct Leg { int in; float t0, t1; Way way; Vec3 a, b; int man; };
    static constexpr Leg kBall[] = {
        { Corner, 0.0f, kKickAt, Still, { 52.2f, -33.7f, 0 }, {}, -1 },
        { Corner, kKickAt, kHeadAt, Fly, { 52.2f, -33.7f, 0.1f }, { 43.3f, 0.7f, 2.30f }, -1 },
        { Corner, kHeadAt, kSaveAt, Fly, { 43.3f, 0.7f, 2.30f }, { 51.3f, -2.85f, 1.95f }, -1 },
        { Corner, kSaveAt, 4.85f, Fly, { 51.3f, -2.85f, 1.95f }, { 54.4f, -9.0f, 0.0f }, -1 },
        { Corner, 4.85f, 6.4f, Roll, { 54.4f, -9.0f, 0.0f }, { 56.0f, -12.6f, 0.0f }, -1 },
        { Foul, 0.0f, kFoulAt, Carry, {}, {}, 20 },
        { Foul, kFoulAt, 2.7f, Roll, { -0.7f, -15.3f, 0 }, { -3.4f, -13.6f, 0 }, -1 },
        { Offside, 0.0f, kPassAt, Carry, {}, {}, 7 },
        { Offside, kPassAt, 2.5f, Roll, { 15.4f, 3.7f, 0 }, { 43.4f, -12.5f, 0 }, -1 },
        { ThrowIn, 0.0f, kThrowAt, Still, { 18.0f, -33.95f, 0 }, {}, -1 },
        { ThrowIn, kThrowAt, 3.15f, Fly, { 18.0f, -33.95f, 2.0f }, { 26.6f, -24.4f, 0.25f }, -1 },
        { ThrowIn, 3.15f, 5.5f, Carry, {}, {}, 9 },
        { Penalty, 0.0f, kShotAt, Still, { 41.5f, 0.0f, 0 }, {}, -1 },
        { Penalty, kShotAt, kInAt, Fly, { 41.5f, 0.0f, 0.1f }, { 52.5f, -2.75f, 0.90f }, -1 },
        { Penalty, kInAt, 3.80f, Fly, { 52.5f, -2.75f, 0.90f }, { 54.65f, -3.0f, 0.65f }, -1 },
        { Penalty, 3.80f, 4.3f, Fly, { 54.65f, -3.0f, 0.65f }, { 54.40f, -2.9f, 0.0f }, -1 },
        { Keeper, 0.0f, kCrossAt, Carry, {}, {}, 9 },
        { Keeper, kCrossAt, kPunchAt, Fly, { 44.4f, -24.4f, 0.1f }, { 47.9f, -1.4f, 2.50f }, -1 },
        { Keeper, kPunchAt, 2.95f, Fly, { 47.9f, -1.4f, 2.50f }, { 36.6f, 2.5f, 0.0f }, -1 },
        { Keeper, 2.95f, kAgainAt, Roll, { 36.6f, 2.5f, 0.0f }, { 35.2f, 3.0f, 0.0f }, -1 },
        { Keeper, kAgainAt, kCatchAt, Fly, { 35.2f, 3.0f, 0.1f }, { 50.4f, 1.2f, 1.05f }, -1 },
        { Keeper, kCatchAt, kPuntAt, Hold, {}, {}, kAway }, // the game lays it on the grass beside a keeper who has it
        { Keeper, kPuntAt, kDuelAt, Fly, { 40.7f, 3.1f, 0.4f }, { 2.0f, -6.0f, 2.35f }, -1 },
        { Keeper, kDuelAt, 10.8f, Fly, { 2.0f, -6.0f, 2.35f }, { 13.0f, -10.4f, 0.0f }, -1 },
        { Keeper, 10.8f, 11.5f, Roll, { 13.0f, -10.4f, 0.0f }, { 15.6f, -11.4f, 0.0f }, -1 },
        { Chances, 0.0f, kWideAt, Carry, {}, {}, 10 },
        { Chances, kWideAt, kPostAt, Fly, { 37.9f, -5.2f, 0.1f }, { 52.38f, 3.62f, 1.10f }, -1 },
        { Chances, kPostAt, 2.5f, Fly, { 52.38f, 3.62f, 1.10f }, { 44.2f, 8.6f, 0.0f }, -1 },
        { Chances, 2.5f, 3.2f, Roll, { 44.2f, 8.6f, 0.0f }, { 40.6f, 10.6f, 0.0f }, -1 },
        { Chances, 3.2f, kLowAt, Carry, {}, {}, 9 },
        { Chances, kLowAt, kLowSaveAt, Fly, { 43.4f, 4.8f, 0.1f }, { 51.35f, -2.55f, 0.12f }, -1 },
        { Chances, kLowSaveAt, 6.2f, Roll, { 51.35f, -2.55f, 0.0f }, { 43.4f, -12.6f, 0.0f }, -1 },
        { Chances, 6.2f, kHighAt, Carry, {}, {}, 8 },
        { Chances, kHighAt, kHighSaveAt, Fly, { 44.6f, -7.1f, 0.1f }, { 51.5f, 2.75f, 2.25f }, -1 },
        { Chances, kHighSaveAt, 9.05f, Fly, { 51.5f, 2.75f, 2.25f }, { 56.0f, 4.6f, 0.0f }, -1 }, // over the bar
        { Chances, 9.05f, 10.5f, Roll, { 56.0f, 4.6f, 0.0f }, { 57.4f, 5.2f, 0.0f }, -1 },
        { Cross, 0.0f, kSwingAt, Carry, {}, {}, 6 },
        { Cross, kSwingAt, kClaimAt, Fly, { 44.4f, 24.5f, 0.1f }, { 48.7f, 0.9f, 2.45f }, -1 },
        { Cross, kClaimAt, kRollAt, Hold, {}, {}, kAway },
        { Cross, kRollAt, 6.5f, Roll, { 44.7f, 2.2f, 0.0f }, { 34.0f, 11.6f, 0.0f }, -1 },
        { Cross, 6.5f, kTripAt, Carry, {}, {}, kAway + 2 },
        { Cross, kTripAt, 9.4f, Roll, { 21.9f, 10.3f, 0.0f }, { 24.8f, 15.0f, 0.0f }, -1 },
        { Diving, 0.0f, kLowCrossAt, Carry, {}, {}, 7 },
        { Diving, kLowCrossAt, kNodAt, Fly, { 43.7f, -25.7f, 0.1f }, { 46.9f, -2.6f, 0.95f }, -1 },
        { Diving, kNodAt, 2.77f, Fly, { 46.9f, -2.6f, 0.95f }, { 52.9f, 4.4f, 0.35f }, -1 },
        { Diving, 2.77f, 4.4f, Roll, { 52.9f, 4.4f, 0.0f }, { 57.3f, 9.4f, 0.0f }, -1 },
        { Overhead, 0.0f, kLobAt, Carry, {}, {}, 6 },
        { Overhead, kLobAt, kUpsideAt, Fly, { 29.7f, 19.4f, 0.1f }, { 43.3f, 2.6f, 1.80f }, -1 },
        { Overhead, kUpsideAt, kHeldAt, Fly, { 43.3f, 2.6f, 1.80f }, { 50.9f, -0.5f, 1.10f }, -1 },
        { Overhead, kHeldAt, 6.0f, Hold, {}, {}, kAway },
        { Doorstep, 0.0f, kSkidAt, Carry, {}, {}, 8 },
        { Doorstep, kSkidAt, kScoopAt, Skid, { 35.7f, 3.6f, 0.0f }, { 50.6f, 0.7f, 0.0f }, -1 },
        { Doorstep, kScoopAt, kLooseAt, Hold, {}, {}, kAway },
        { Doorstep, kLooseAt, 4.15f, Skid, { 49.2f, 0.8f, 0.0f }, { 43.6f, -2.6f, 0.0f }, -1 },
        { Doorstep, 4.15f, kNearAt, Carry, {}, {}, 10 },
        { Doorstep, kNearAt, kBlockAt, Fly, { 46.6f, -1.6f, 0.1f }, { 51.1f, -0.5f, 0.60f }, -1 },
        { Doorstep, kBlockAt, 6.15f, Fly, { 51.1f, -0.5f, 0.60f }, { 44.8f, 8.4f, 0.0f }, -1 },
        { Doorstep, 6.15f, 7.6f, Roll, { 44.8f, 8.4f, 0.0f }, { 41.0f, 13.4f, 0.0f }, -1 },
    };
    Vec3 ball_path(double td) const override {
        const float t = static_cast<float>(td);
        const int   e = passage(t);
        const float u = t - kStart[e];
        const Leg*  l = nullptr;
        for (const Leg& q : kBall) if (q.in == e && u >= q.t0) l = &q;
        if (!l) for (const Leg& q : kBall) if (q.in == e) { l = &q; break; }
        const float s = clampv(u - l->t0, 0.0f, l->t1 - l->t0), dur = l->t1 - l->t0, k = s / dur;
        switch (l->way) {
            case Still: return l->a;
            case Fly: {
                constexpr float g = 9.81f;
                const float vz = (l->b.z - l->a.z + 0.5f * g * dur * dur) / dur;
                return { lerpf(l->a.x, l->b.x, k), lerpf(l->a.y, l->b.y, k), std::max(0.0f, l->a.z + vz * s - 0.5f * g * s * s) };
            }
            case Roll: { const float r = 1.0f - std::pow(1.0f - k, 1.6f); return { lerpf(l->a.x, l->b.x, r), lerpf(l->a.y, l->b.y, r), 0.0f }; }
            case Skid: return { lerpf(l->a.x, l->b.x, k), lerpf(l->a.y, l->b.y, k), 0.0f };
            case Hold: { Vec2 p; leads(l->man, t, p); return { p.x - 0.7f, p.y, 0.0f }; }
            default: { // at his feet
                Vec2 p, q;
                leads(l->man, t, p); leads(l->man, t + 0.05f, q);
                const Vec2  d = q - p;
                const float n = std::max(d.len(), 1.0e-3f);
                return { p.x + d.x / n * 0.9f, p.y + d.y / n * 0.9f, 0.0f };
            }
        }
    }

    // ---- those who matter -------------------------------------------------------------
    static constexpr Key kTaker[]    = { { -1, 54.3f, -36.1f }, { 1.40f, 54.3f, -36.1f }, { 1.75f, 53.8f, -35.4f }, { 2.25f, 52.75f, -34.35f }, { 2.7f, 51.6f, -33.0f }, { 3.6f, 49.4f, -29.4f }, { 7.5f, 45, -21 } };
    static constexpr Key kAttacker[] = { { -1, 36, 7 }, { 1.5f, 37.2f, 5.6f }, { 2.7f, 39.3f, 3.8f }, { 3.6f, 42.4f, 1.1f }, { 3.8f, 42.9f, 0.8f }, { 4.6f, 44.6f, -0.4f }, { 7.5f, 44, -3 } };
    static constexpr Key kDefender[] = { { -1, 42, 5 }, { 1.5f, 42.6f, 4.6f }, { 2.9f, 42.8f, 3.2f }, { 3.6f, 43.6f, 1.9f }, { 3.8f, 43.8f, 1.7f }, { 4.6f, 45.4f, 0.8f }, { 7.5f, 47, -1 } };
    static constexpr Key kSaver[]    = { { -1, 51.2f, 0.4f }, { 2.6f, 51.2f, 0.5f }, { 3.5f, 51.0f, 0.7f }, { 3.82f, 51.0f, 0.2f }, { 4.15f, 51.0f, -1.9f }, { 4.4f, 50.9f, -2.7f }, { 5.6f, 50.9f, -2.7f }, { 7.5f, 51.0f, -1.6f } };
    static constexpr Key kDribbler[] = { { -1, 15.5f, -18.2f }, { 0, 10.0f, -17.3f }, { 1.0f, 4.2f, -16.4f }, { 1.75f, 0.2f, -15.6f }, { 2.05f, -0.9f, -15.2f }, { 2.6f, -1.5f, -14.9f }, { 8.5f, -1.7f, -14.7f } };
    static constexpr Key kTackler[]  = { { -1, -13, -5.6f }, { 0.6f, -8.6f, -8.7f }, { 1.35f, -3.2f, -12.9f }, { 1.80f, -0.2f, -15.4f }, { 2.25f, 1.7f, -17.0f }, { 2.7f, 2.3f, -17.4f }, { 3.6f, 1.9f, -16.8f }, { 8.5f, 1.3f, -16.0f } };
    static constexpr Key kJudge[]    = { { -1, -8, 1.5f }, { 1.6f, -6.5f, -4.2f }, { 3.1f, -3.4f, -11.2f }, { 3.6f, -3.0f, -11.9f }, { 8.5f, -3.0f, -12.0f } };
    static constexpr Key kPasser[]   = { { -1, 7.5f, 5.2f }, { 0, 10.2f, 4.6f }, { 1.1f, 14.5f, 3.9f }, { 1.9f, 16.8f, 3.2f }, { 7.5f, 21, 1 } };
    static constexpr Key kRunner[]   = { { -1, 24.5f, -8.6f }, { 1.1f, 33.4f, -9.9f }, { 2.2f, 41.4f, -12.0f }, { 2.6f, 43.6f, -12.4f }, { 3.1f, 45.6f, -11.8f }, { 4.0f, 45.4f, -9.6f }, { 7.5f, 38, -5 } };
    static constexpr Key kLineA[]    = { { -1, 31.6f, -17 }, { 1.1f, 29.8f, -17.4f }, { 2.2f, 31.6f, -17.2f }, { 3.6f, 36, -15 }, { 7.5f, 37, -15 } };
    static constexpr Key kLineB[]    = { { -1, 31.8f, 12 }, { 1.1f, 30.2f, 12.2f }, { 2.4f, 32.0f, 11 }, { 7.5f, 33, 9 } };
    static constexpr Key kLineC[]    = { { -1, 31.4f, 3.4f }, { 1.1f, 29.9f, 3.2f }, { 2.3f, 32.6f, 1.6f }, { 7.5f, 35, -1 } };
    static constexpr Key kLineD[]    = { { -1, 32.0f, -5.4f }, { 1.1f, 30.4f, -5.8f }, { 2.0f, 32.8f, -7.6f }, { 3.1f, 41.4f, -11.8f }, { 3.6f, 42.7f, -12.4f }, { 7.5f, 42.8f, -12.4f } };
    static constexpr Key kThrower[]  = { { -1, 18.0f, -34.25f }, { 2.3f, 18.0f, -34.25f }, { 2.9f, 18.4f, -33.9f }, { 4.0f, 20.5f, -31.0f }, { 5.5f, 25, -28 } };
    static constexpr Key kCatcher[]  = { { -1, 30, -20 }, { 1.8f, 29.0f, -21.6f }, { 2.7f, 27.4f, -23.8f }, { 3.15f, 27.0f, -24.0f }, { 3.6f, 28.6f, -22.6f }, { 4.4f, 32.6f, -20.4f }, { 5.5f, 38.6f, -17.6f } };
    static constexpr Key kShooter[]  = { { -1, 36.3f, 1.9f }, { 2.30f, 36.3f, 1.9f }, { 2.7f, 37.8f, 1.35f }, { 3.3f, 40.95f, 0.22f }, { 3.7f, 42.4f, -0.5f }, { 4.4f, 44.2f, -3.2f }, { 5.4f, 46.9f, -11.0f }, { 6.4f, 48.6f, -19.6f }, { 7.1f, 49.2f, -25.6f }, { 7.6f, 49.4f, -28.4f }, { 8.2f, 49.5f, -29.6f }, { 14, 49.5f, -29.8f } };
    static constexpr Key kGuesser[]  = { { -1, 52.0f, 0.0f }, { 3.15f, 52.0f, 0.0f }, { 3.32f, 51.8f, 0.35f }, { 3.72f, 51.2f, 2.1f }, { 4.0f, 51.1f, 2.6f }, { 5.4f, 51.1f, 2.6f }, { 8.0f, 51.3f, 1.6f }, { 14, 51.3f, 1.2f } };
    static constexpr Key kCrosser[]  = { { -1, 33.0f, -23.0f }, { 0, 38.6f, -24.3f }, { 0.9f, 43.5f, -24.5f }, { 1.6f, 45.4f, -23.6f }, { 3, 45, -20 }, { 6, 33, -17 }, { 11.5f, 14, -17 } };
    static constexpr Key kGloves[]   = { { -1, 51.3f, -0.6f }, { 0.9f, 51.2f, -1.0f }, { 1.6f, 49.6f, -1.3f }, { 2.15f, 48.4f, -1.4f }, { 2.5f, 48.3f, -1.3f }, { 3.3f, 50.0f, 0.4f }, { 3.9f, 51.0f, 1.15f }, { 4.3f, 51.1f, 1.2f }, { 4.9f, 51.0f, 1.2f }, { 5.5f, 49.2f, 1.6f }, { 7.0f, 43.0f, 2.8f }, { 7.5f, 41.4f, 3.1f }, { 7.9f, 41.0f, 3.2f }, { 9, 42, 3 }, { 11.5f, 46.5f, 1.5f } };
    static constexpr Key kSecond[]   = { { -1, 28.0f, 5.4f }, { 1.6f, 30.2f, 4.6f }, { 2.6f, 32.4f, 3.7f }, { 3.35f, 34.5f, 3.2f }, { 3.8f, 35.9f, 2.7f }, { 5, 36, 2 }, { 7.5f, 26, 1 }, { 11.5f, 14, -2 } };
    static constexpr Key kBack[]     = { { -1, 6, -8.4f }, { 5, 5, -8 }, { 8.5f, 3.3f, -7.4f }, { 9.6f, 2.6f, -6.5f }, { 10.0f, 2.2f, -6.2f }, { 11.5f, 1.5f, -7 } };
    static constexpr Key kTarget[]   = { { -1, 7, -4 }, { 5, 5, -4.4f }, { 8.5f, 0.6f, -4.7f }, { 9.6f, 1.2f, -5.5f }, { 10.0f, 1.5f, -5.7f }, { 11.5f, -1.5f, -7.4f } };
    static constexpr Key kWhistler[] = { { -1, 37.6f, 9.6f }, { 3.3f, 37.6f, 9.6f }, { 6, 30, 7 }, { 14, 18, 3 } };
    static constexpr Key kUnlucky[]  = { { -1, 26.6f, -9.8f }, { 0, 31.4f, -8.0f }, { 1.2f, 37.0f, -5.6f }, { 1.7f, 39.0f, -4.7f }, { 2.2f, 40.0f, -4.2f }, { 2.6f, 40.2f, -4.1f }, { 5.5f, 40.4f, -3.6f }, { 10.5f, 41, -2 } };
    static constexpr Key kFollow[]   = { { -1, 33, 17 }, { 1.85f, 35.4f, 14.4f }, { 2.6f, 37.6f, 12.6f }, { 3.2f, 39.9f, 11.0f }, { 3.7f, 41.2f, 9.2f }, { 4.5f, 43.0f, 5.6f }, { 5.0f, 43.8f, 4.0f }, { 6, 44, 3 }, { 10.5f, 43, 3 } };
    static constexpr Key kThird[]    = { { -1, 35, -19 }, { 5.0f, 37.6f, -16.4f }, { 6.2f, 42.6f, -13.2f }, { 6.7f, 43.6f, -11.2f }, { 7.4f, 44.4f, -8.0f }, { 8.0f, 44.8f, -6.6f }, { 9, 45, -6 }, { 10.5f, 45, -6 } };
    static constexpr Key kBusy[]     = { { -1, 51.3f, -1.2f }, { 1.2f, 51.2f, -1.0f }, { 1.45f, 51.1f, -0.4f }, { 1.85f, 51.0f, 1.5f }, { 2.1f, 51.0f, 1.9f }, { 3.0f, 51.1f, 1.7f }, { 3.8f, 51.3f, 1.0f }, { 4.5f, 51.3f, 0.6f }, { 4.7f, 51.2f, 0.1f }, { 5.0f, 51.1f, -1.5f },
                                         { 5.3f, 51.1f, -1.9f }, { 6.1f, 51.1f, -1.8f }, { 7.0f, 51.3f, -1.2f }, { 7.4f, 51.3f, -0.8f }, { 7.6f, 51.2f, -0.2f }, { 7.95f, 51.1f, 1.6f }, { 8.3f, 51.1f, 2.0f }, { 9.4f, 51.1f, 2.0f }, { 10.5f, 51.3f, 1.4f } };
    static constexpr Key kWinger[]   = { { -1, 33.0f, 23.0f }, { 0, 38.6f, 24.3f }, { 0.9f, 43.5f, 24.5f }, { 1.6f, 45.4f, 23.6f }, { 3, 45, 20 }, { 6, 33, 17 }, { 10.5f, 18, 16 } };
    static constexpr Key kSure[]     = { { -1, 51.3f, 0.6f }, { 0.9f, 51.2f, 1.0f }, { 1.5f, 50.2f, 1.1f }, { 2.2f, 49.1f, 0.9f }, { 2.6f, 48.9f, 0.8f }, { 3.4f, 48.6f, 1.0f }, { 4.4f, 46.2f, 1.6f }, { 5.0f, 45.4f, 2.0f }, { 5.4f, 45.2f, 2.1f }, { 7, 47, 1.5f }, { 10.5f, 50, 0.6f } };
    static constexpr Key kFullBack[] = { { -1, 44, 9 }, { 2.2f, 43, 9.5f }, { 4.6f, 37, 12.2f }, { 5.6f, 34.6f, 12.3f }, { 6.5f, 33.4f, 11.9f }, { 7.0f, 30.8f, 11.3f }, { 8.15f, 22.8f, 10.4f }, { 8.45f, 21.6f, 10.3f }, { 8.8f, 21.3f, 10.3f }, { 10.5f, 21.0f, 10.2f } };
    static constexpr Key kSlider[]   = { { -1, 26, -2 }, { 5.6f, 22, 1 }, { 6.9f, 19.5f, 4.2f }, { 7.7f, 20.2f, 8.0f }, { 8.15f, 22.2f, 10.0f }, { 8.6f, 23.9f, 11.4f }, { 9.0f, 24.4f, 11.8f }, { 10.5f, 24.0f, 11.6f } };
    static constexpr Key kRight[]    = { { -1, 33.0f, -24.4f }, { 0, 38.4f, -25.2f }, { 0.9f, 42.8f, -25.7f }, { 1.6f, 44.6f, -25.0f }, { 3, 44.6f, -22 }, { 5, 42, -19 } };
    static constexpr Key kDiver[]    = { { -1, 31.4f, -14.0f }, { 0, 35.8f, -10.8f }, { 0.9f, 40.2f, -7.6f }, { 1.6f, 43.8f, -5.0f }, { 2.05f, 46.2f, -3.2f }, { 2.35f, 47.5f, -2.0f }, { 2.7f, 48.2f, -1.4f }, { 3.4f, 48.4f, -1.2f }, { 5, 48.4f, -1.0f } };
    static constexpr Key kBeaten[]   = { { -1, 51.4f, -1.4f }, { 1.2f, 51.4f, -1.2f }, { 2.05f, 51.3f, -0.6f }, { 2.32f, 51.3f, 0.2f }, { 2.66f, 51.2f, 1.9f }, { 2.9f, 51.2f, 2.4f }, { 4.0f, 51.2f, 2.3f }, { 5, 51.3f, 1.6f } };
    static constexpr Key kLeft[]     = { { -1, 20.0f, 18.4f }, { 0, 24.6f, 19.2f }, { 1.0f, 28.9f, 19.5f }, { 1.7f, 30.6f, 19.2f }, { 3, 32.2f, 18 }, { 6, 33, 16 } };
    static constexpr Key kUpside[]   = { { -1, 39.6f, 5.4f }, { 0.6f, 43.4f, 3.6f }, { 1.4f, 45.2f, 2.8f }, { 2.1f, 44.2f, 2.7f }, { 2.5f, 43.9f, 2.7f }, { 3.4f, 43.7f, 2.6f }, { 4.4f, 42.4f, 2.4f }, { 6, 39.6f, 2.2f } };
    static constexpr Key kDecoy[]    = { { -1, 44, -9 }, { 1.0f, 46.6f, -7.4f }, { 3, 47.4f, -6.2f }, { 6, 46, -6 } };
    static constexpr Key kHolds[]    = { { -1, 51.4f, 1.0f }, { 1.6f, 51.4f, 0.8f }, { 2.5f, 51.4f, 0.1f }, { 3.0f, 51.4f, -0.4f }, { 4.0f, 51.0f, -0.4f }, { 6, 48.0f, -0.2f } };
    static constexpr Key kFar[]      = { { -1, 28.6f, 6.0f }, { 0, 32.4f, 4.8f }, { 0.8f, 35.0f, 3.9f }, { 1.4f, 36.4f, 3.3f }, { 4, 38, 2 }, { 8, 38, 2 } };
    static constexpr Key kKneeling[] = { { -1, 51.5f, 0.9f }, { 0.9f, 51.4f, 0.8f }, { 1.9f, 51.3f, 0.7f }, { 2.7f, 51.2f, 0.7f }, { 3.2f, 50.4f, 0.8f }, { 3.5f, 50.0f, 0.8f }, { 4.2f, 50.2f, 0.3f }, { 5.0f, 51.0f, -0.5f }, { 5.5f, 51.0f, -0.5f }, { 6.4f, 51.0f, -0.3f }, { 8, 51.2f, 0.4f } };
    static constexpr Key kThief[]    = { { -1, 36, -9 }, { 2.6f, 38.4f, -7.4f }, { 3.4f, 40.2f, -5.6f }, { 4.15f, 43.0f, -2.9f }, { 4.7f, 45.0f, -2.0f }, { 5.1f, 46.0f, -1.7f }, { 5.6f, 46.8f, -1.4f }, { 8, 46, 0 } };
    struct Part { int in, man; const Key* k; size_t n; };
#define PX_PART(in, man, keys) Part{ in, man, keys, sizeof(keys) / sizeof(Key) }
    static constexpr Part kParts[] = {
        PX_PART(Corner, 9, kTaker), PX_PART(Corner, 10, kAttacker), PX_PART(Corner, kAway + 3, kDefender), PX_PART(Corner, kAway, kSaver),
        PX_PART(Foul, kAway + 9, kDribbler), PX_PART(Foul, 5, kTackler), PX_PART(Foul, kRef, kJudge),
        PX_PART(Offside, 7, kPasser), PX_PART(Offside, 10, kRunner), PX_PART(Offside, kAway + 1, kLineA), PX_PART(Offside, kAway + 2, kLineB), PX_PART(Offside, kAway + 3, kLineC), PX_PART(Offside, kAway + 4, kLineD),
        PX_PART(ThrowIn, 2, kThrower), PX_PART(ThrowIn, 9, kCatcher),
        PX_PART(Penalty, kTakesIt, kShooter), PX_PART(Penalty, kAway, kGuesser), PX_PART(Penalty, kRef, kWhistler),
        PX_PART(Keeper, 9, kCrosser), PX_PART(Keeper, kAway, kGloves), PX_PART(Keeper, 8, kSecond), PX_PART(Keeper, 4, kBack), PX_PART(Keeper, kAway + 10, kTarget),
        PX_PART(Chances, 10, kUnlucky), PX_PART(Chances, 9, kFollow), PX_PART(Chances, 8, kThird), PX_PART(Chances, kAway, kBusy),
        PX_PART(Cross, 6, kWinger), PX_PART(Cross, kAway, kSure), PX_PART(Cross, kAway + 2, kFullBack), PX_PART(Cross, 5, kSlider),
        PX_PART(Diving, 7, kRight), PX_PART(Diving, 10, kDiver), PX_PART(Diving, kAway, kBeaten),
        PX_PART(Overhead, 6, kLeft), PX_PART(Overhead, 10, kUpside), PX_PART(Overhead, 9, kDecoy), PX_PART(Overhead, kAway, kHolds),
        PX_PART(Doorstep, 8, kFar), PX_PART(Doorstep, kAway, kKneeling), PX_PART(Doorstep, 10, kThief),
    };
#undef PX_PART
    bool leads(int man, float t, Vec2& at) const override {
        const int   in = passage(std::max(t, 0.0f));
        for (const Part& p : kParts) if (p.in == in && p.man == man) { at = path(p.k, p.n, t - kStart[in]); return true; }
        return false;
    }

    // ---- and the others ----------------------------------------------------------------------
    Vec2 station(int i, float t, Vec3 b) const override {
        const int  e = passage(std::max(t, 0.0f));
        const Vec2 drift = { 0.6f * std::sin(t * 0.8f + static_cast<float>(i) * 1.7f), 0.6f * std::cos(t * 0.63f + static_cast<float>(i) * 2.3f) };
        if (e == Corner) { // a full penalty area
            static constexpr float at[22][2] = { { -40, 0 }, { 6, 14 }, { 4, -12 }, { 41, -4.5f }, { 45.5f, 5.5f }, { 30, 3 }, { 33.5f, 13 }, { 34, -9 }, { 47.6f, -1.8f }, { 0, 0 }, { 0, 0 },
                                                 { 0, 0 }, { 50.6f, -4.4f }, { 50.4f, 4.0f }, { 0, 0 }, { 46.4f, 4.2f }, { 42.4f, -3.2f }, { 47.4f, -3.4f }, { 38, 9 }, { 37, -6 }, { 16, 4 }, { 12, -8 } };
            return Vec2{ at[i][0], at[i][1] } + drift * 0.6f;
        }
        if (e == Penalty) { // everybody waits behind the arc, then half of them run
            static constexpr float at[22][2] = { { -38, 0 }, { 4, 15 }, { 2, -14 }, { 33.5f, -11.5f }, { 6, 2 }, { 32.6f, 7.2f }, { 0, 0 }, { 31.4f, -4.6f }, { 34.4f, 13.4f }, { 34.6f, -15 }, { 31.0f, 3.4f },
                                                 { 0, 0 }, { 34.8f, -13 }, { 34.6f, 15.4f }, { 32.2f, -8.8f }, { 32.4f, 9.6f }, { 31.0f, -1.6f }, { 33.6f, 11.2f }, { 31.2f, 5.4f }, { 33.0f, -6.8f }, { 12, 3 }, { 10, -9 } };
            const float u = t - kStart[Penalty] - 4.2f;
            if (u > 0.0f && i < kAway && i != 0) {
                Vec2 s; leads(kTakesIt, t, s);
                const float a = kPi * (0.16f + 0.115f * static_cast<float>(i));
                return { s.x - 3.2f * std::cos(a * 0.8f) - 1.2f, s.y + 1.0f + 2.9f * std::sin(a) };
            }
            return Vec2{ at[i][0], at[i][1] } + drift * 0.5f;
        }
        static constexpr struct { float kx, ox, ky, oy; } S[22] = {
            { 0.10f, -44.5f, 0.06f, 0 }, { 0.72f, -10, 0.12f, 21 }, { 0.72f, -9, 0.12f, -16.0f }, { 0.62f, -21, 0.18f, 7.5f }, { 0.62f, -22, 0.18f, -7 }, { 0.74f, -7, 0.20f, -1 },
            { 0.78f, 3, 0.10f, 20 }, { 0.80f, 2, 0.16f, 8 }, { 0.78f, -2, 0.22f, -6.5f }, { 0.80f, 8, 0.14f, -19 }, { 0.62f, 16, 0.12f, 3 },
            { 0.10f, 46.0f, 0.06f, 0 }, { 0.50f, 20, 0.12f, -17 }, { 0.50f, 21, 0.10f, 18 }, { 0.50f, 20, 0.12f, 5 }, { 0.50f, 20.5f, 0.12f, -5 }, { 0.58f, 13, 0.12f, -9.5f },
            { 0.58f, 12, 0.14f, 6 }, { 0.60f, 11, 0.20f, -3 }, { 0.58f, 10, 0.12f, 14.5f }, { 0.36f, -7, 0.14f, 6 }, { 0.36f, -11, 0.14f, -7 },
        };
        const auto& s = S[i];
        return Vec2{ clampv(b.x * s.kx + s.ox, -47.5f, 47.0f), clampv(b.y * s.ky + s.oy, -32.0f, 32.0f) } + drift;
    }

    static float leap(float u, float at, float dur, float top) { const float k = (u - at) / dur; return k > 0.0f && k < 1.0f ? top * 4.0f * k * (1.0f - k) : 0.0f; }

    void tell(Fm3dMatchFrame& f, float t) const override {
        const int   e = passage(t);
        const float u = t - kStart[e];
        f.match_clock_sec = 71u * 60u + static_cast<uint32_t>(t) * 6u;
        auto touch = [&](float at) { if (u > at && u <= at + 1.0f / 15.0f + 0.002f) f.event_flags |= FM3D_EV_KICK; };
        for (const Leg& l : kBall) if (l.in == e && l.way >= Carry && u >= l.t0 && u < l.t1) f.ball.owner_slot = l.man;
        if (e == Corner) {
            touch(kKickAt); touch(kHeadAt);
            if (u > 3.50f && u < 3.95f) f.players[10].anim_hint = f.players[kAway + 3].anim_hint = FM3D_ANIM_HEADER;
            f.players[kAway].z = leap(u, 3.86f, 0.46f, 1.2f);
        }
        if (e == Foul && u > 1.30f && u < 1.85f) f.players[5].anim_hint = FM3D_ANIM_TACKLE;
        if (t >= kStart[Foul] + 3.6f) f.players[5].role_flags |= red ? FM3D_ROLE_RED : FM3D_ROLE_YELLOW;
        if (e == Offside) touch(kPassAt);
        if (e == ThrowIn) touch(kThrowAt);
        if (e == Penalty) {
            touch(kShotAt);
            f.players[kAway].z = leap(u, 3.34f, 0.46f, 1.0f);
            if (u >= kInAt) f.score_home = 2u;
            if (u >= kInAt + 0.1f) { f.match_phase = static_cast<uint8_t>(FM3D_PHASE_GOAL); f.event_flags |= FM3D_EV_GOAL_HOME; for (int i = 1; i < kAway; ++i) f.players[i].anim_hint = FM3D_ANIM_CELEBRATE; }
        }
        if (e >= Keeper) f.score_home = 2u;
        if (e == Keeper) for (float at : { kCrossAt, kPunchAt, kAgainAt, kPuntAt, kDuelAt }) touch(at);
        if (e == Chances) {
            for (float at : { kWideAt, kLowAt, kHighAt }) touch(at);
            for (float at : { kPostAt, kLowSaveAt, kHighSaveAt }) if (u > at - 0.30f && u < at + 0.12f) f.players[kAway].anim_hint = FM3D_ANIM_GK_DIVE; // whether he leaves the ground is not said
        }
        if (e == Cross) {
            for (float at : { kSwingAt, kRollAt }) touch(at);
            if (u > 7.72f && u < 8.25f) f.players[5].anim_hint = FM3D_ANIM_TACKLE;
        }
        if (e == Diving) {
            for (float at : { kLowCrossAt, kNodAt }) touch(at);
            if (u > 2.30f && u < 2.62f) f.players[kAway].anim_hint = FM3D_ANIM_GK_DIVE;
        }
        // The game gives a ball to the keeper as soon as it is sure that he will have it, a step or two before he has.
        if ((e == Overhead && u > kHeldAt - 0.13f && u < kHeldAt) || (e == Doorstep && u > kScoopAt - 0.13f && u < kScoopAt)) f.ball.owner_slot = kAway;
        if (e == Overhead) for (float at : { kLobAt, kUpsideAt }) touch(at);
        if (e == Doorstep) {
            for (float at : { kSkidAt, kLooseAt, kNearAt, kBlockAt }) touch(at);
            if (u > kNearAt + 0.08f && u < kBlockAt + 0.08f) f.players[kAway].anim_hint = FM3D_ANIM_GK_DIVE;
        }
        if (f.players[kAway].z >= 0.30f) f.players[kAway].anim_hint = FM3D_ANIM_GK_DIVE;
    }
};

} // namespace px
