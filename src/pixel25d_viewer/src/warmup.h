// =============================================================================
// warmup.h - the substitutes who get ready beside the pitch.
//
// From the sixteenth minute on two of either side leave the bench, in the last forty
// minutes a third one: up and down the grass behind the linesman, a sprint back, a
// stretch, a few jumps. Where each of them is and what he does follows from the clock
// alone; there is nothing to remember. CC0-1.0.
// =============================================================================
#pragma once

#include "anim.h"
#include "stadium.h"

namespace px {

struct WarmUp {
    static constexpr int   kMen = 3;                       // of either side
    static constexpr float kFrom = 29.5f, kLane = 13.0f;   // metres from halfway, and how far they run
    static constexpr float kJog = 4.4f, kSprint = 2.35f, kHop = 0.52f;

    static int men(uint32_t clock) { return clock < 960u ? 0 : (clock < 3000u ? 2 : kMen); }

    struct Pose { float x = 0.0f, y = 0.0f, lift = 0.0f; AnimId anim = A_IDLE; int frame = 0, dir = 2; }; // art pixels
    static Pose at(const Stadium& st, int side, int k, float t) {
        const float out = side ? 1.0f : -1.0f, lane = kFrom + 1.9f * static_cast<float>(k), round = 17.5f + 2.3f * static_cast<float>(k);
        float u = t + 5.3f * static_cast<float>(k) + 3.1f * static_cast<float>(side);
        const int turn = static_cast<int>(std::floor(u / round));
        u -= std::floor(u / round) * round;
        Pose p;
        p.y = static_cast<float>(-st.hw - 9 - 3 * (k % 2));
        auto stride = [&](AnimId a, float metres) { p.anim = a; p.frame = static_cast<int>(metres / cycle_length(a) * static_cast<float>(kFrameCount[a])) % kFrameCount[a]; };
        auto stand  = [&](AnimId a, int frame) { p.anim = a; p.frame = frame; p.dir = 2; };
        float metres = 0.0f; // along his lane
        if (u < kJog) { metres = kLane * u / kJog; stride(A_RUN, metres); p.dir = out > 0.0f ? 0 : 4; }
        else if (u < 7.8f) { metres = kLane; stand(A_STRETCH, (k + turn + static_cast<int>((u - kJog) / 1.7f)) % kFrameCount[A_STRETCH]); }
        else if (u < 7.8f + 4.0f * kHop) {
            const float h = (u - 7.8f) / kHop, v = h - std::floor(h), a = clampv((v - 0.22f) / 0.62f, 0.0f, 1.0f);
            metres = kLane; stand(A_WALL, a > 0.0f && a < 1.0f ? 2 : 1); p.lift = 7.0f * 4.0f * a * (1.0f - a);
        } else if (u < 10.4f) { metres = kLane; stand(A_IDLE, static_cast<int>(u * 4.0f) % kFrameCount[A_IDLE]); }
        else if (u < 10.4f + kSprint) { const float s = (u - 10.4f) / kSprint; metres = kLane * (1.0f - s); stride(A_SPRINT, kLane * s); p.dir = out > 0.0f ? 4 : 0; }
        else if (u < 15.0f) stand(A_TIRED, static_cast<int>(u * 5.0f) % 4);
        else stand(A_STRETCH, (k + turn + 2) % kFrameCount[A_STRETCH]);
        p.x = out * (lane + metres) * kPxX;
        return p;
    }

    // A bib over the training top: of all the colours a kit man has, the one nobody on the pitch wears.
    static Rgb bib(Rgb home, Rgb away) {
        static constexpr uint32_t k[5] = { 0xF08A24, 0xD9EE45, 0xF25FA6, 0x46CDEB, 0xF4F1E6 };
        Rgb   best = hex(k[0]);
        float far_ = -1.0f;
        for (const uint32_t c : k) { const float d = std::min(color_distance(hex(c), home), color_distance(hex(c), away)); if (d > far_ + 0.04f) { far_ = d; best = hex(c); } }
        return best;
    }
};

} // namespace px
