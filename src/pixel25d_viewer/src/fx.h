// =============================================================================
// fx.h - what boots, knees and the ball do to the turf: grass, water and snow in
// the air for a moment, and marks on the ground that stay for a while.
//
// A burst is a pure function of its age and its number, so nothing is simulated
// and the same moment always looks the same. Two rings of fixed size hold the
// bursts and the marks: nothing is allocated while a match is on.
// CC0-1.0.
// =============================================================================
#pragma once

#include "hud.h"

namespace px {

enum class Soil : uint8_t { Grass, Water, Snow };

class TurfFx {
public:
    struct Mark { float x = 0, y = 0, born = -1.0f; uint8_t look = 0; };        // metres, seconds
    struct Burst { float x = 0, y = 0, dx = 0, dy = 0, born = -1.0f, power = 0; Soil soil = Soil::Grass; uint8_t bits = 0; uint32_t seed = 0; bool ring = false, dust = false; };
    static constexpr int   kMarks = 320, kBursts = 48;
    static constexpr float kMarkLife = 26.0f, kBurstLife = 0.75f;

    void clear() { for (Mark& m : marks_) m.born = -1.0f; for (Burst& b : bursts_) b.born = -1.0f; next_mark_ = next_burst_ = 0; }

    // look: 0 a knee or a boot, 1 the broad skid of a body
    void mark(float x, float y, float now, uint8_t look) { marks_[next_mark_] = { x, y, now, look }; next_mark_ = (next_mark_ + 1) % kMarks; }
    // (dx, dy): which way it flies, metres a second; power 0..1; big: a whole body, with a ring on wet ground and a cloud of dust on dry
    void burst(Soil soil, float x, float y, float dx, float dy, float power, int bits, float now, bool big = false) {
        bursts_[next_burst_] = { x, y, dx, dy, now, power, soil, static_cast<uint8_t>(clampv(bits, 0, 24)), mix32(count_ * 7919u + 13u), big && soil == Soil::Water, big && soil == Soil::Grass };
        next_burst_ = (next_burst_ + 1) % kBursts;
        ++count_;
    }

    void draw_marks(Painter& p, const PropBank& props, float now, bool wet) const {
        for (int i = 0; i < kMarks; ++i) {
            const Mark& m = marks_[(next_mark_ + i) % kMarks];
            const float age = now - m.born;
            if (m.born < 0.0f || age < 0.0f || age > kMarkLife) continue;
            const float a = clampv((kMarkLife - age) / 8.0f, 0.0f, 1.0f);
            const Vec2  at = to_art(m.x, m.y);
            const AtlasRect& r = props.mark[m.look & 1][wet ? 1 : 0];
            p.world(r, at.x, at.y, -r.w / 2, -r.h / 2, ROW_PROPS, (static_cast<uint32_t>(to8(a)) << 24) | 0x00FFFFFFu);
        }
    }

    // One burst after the other, so that the scene can put each where it belongs between the men.
    bool  flying(int i, float now) const { return bursts_[i].born >= 0.0f && now >= bursts_[i].born && now - bursts_[i].born <= kBurstLife; }
    float place(int i) const { return bursts_[i].y * kPxY; }
    template <class Light> void draw_burst(int i, Painter& p, const PropBank& props, float now, Light light) const { // `light` turns a place into a tint
        const Burst&   b    = bursts_[i];
        const float    age  = now - b.born;
        const Vec2     at   = to_art(b.x, b.y);
        const uint32_t tint = light(at.x, at.y);
        if (b.ring && age < 0.42f) { const AtlasRect& r = props.ripple[clampv(static_cast<int>(age / 0.14f), 0, 2)]; p.world(r, at.x, at.y, -r.w / 2, -r.h / 2, ROW_PROPS, tint); }
        if (b.dust) // three or four puffs that drift apart, open up and are gone within half a second
            for (int n = 0; n < 3 + static_cast<int>(b.power * 1.9f); ++n) {
                const uint32_t k = mix32(b.seed ^ (static_cast<uint32_t>(n) * 5471u + 77u));
                const float t = age - 0.035f * static_cast<float>(n), life = 0.40f + 0.16f * hash01(k);
                if (t < 0.0f || t > life) continue;
                const float a = hash01(k ^ 5u) * kTau, out = (0.25f + 0.55f * hash01(k ^ 9u)) * (1.0f - std::exp(-t * 6.0f));
                const Vec2  q = to_art(b.x + b.dx * 0.45f * t + std::cos(a) * out, b.y + b.dy * 0.45f * t + std::sin(a) * out * 0.6f, 0.10f + 0.55f * t);
                const AtlasRect& r = props.dust[clampv(static_cast<int>(t / life * 3.0f), 0, 2)];
                const uint32_t fade = static_cast<uint32_t>(255.0f * clampv((life - t) / (life * 0.55f), 0.0f, 1.0f));
                p.world(r, q.x, q.y, -r.w / 2, -r.h / 2, ROW_PROPS, (tint & 0x00FFFFFFu) | fade << 24, (k & 1u) != 0u);
            }
        const bool snow = b.soil == Soil::Snow;
        for (int n = 0; n < b.bits; ++n) {
            const uint32_t k = mix32(b.seed + static_cast<uint32_t>(n) * 977u);
            const float a = hash01(k) * kTau, side = (0.35f + 0.9f * hash01(k ^ 1u)) * (snow ? 0.8f : 1.1f), up = (1.7f + 2.6f * hash01(k ^ 2u)) * (0.45f + 0.75f * b.power) * (snow ? 0.75f : 1.0f);
            const float t = age - 0.05f * hash01(k ^ 3u);
            if (t < 0.0f) continue;
            const float g = snow ? 5.0f : 9.8f, z = up * t - 0.5f * g * t * t;
            if (z < 0.0f) continue;
            const Vec2  q = to_art(b.x + (b.dx + std::cos(a) * side) * t, b.y + (b.dy + std::sin(a) * side) * t, z);
            const AtlasRect& r = props.bit[static_cast<int>(b.soil)][static_cast<int>(k >> 9) % 3];
            p.world(r, q.x, q.y, -r.w / 2, -r.h / 2, ROW_PROPS, tint);
        }
    }
    int      marks(float now) const { int n = 0; for (const Mark& m : marks_) n += m.born >= 0.0f && now - m.born <= kMarkLife; return n; }
    uint32_t bursts() const { return count_; } // since the start: the tests look here
    uint32_t bursts_of(Soil s) const { uint32_t n = 0; for (const Burst& b : bursts_) n += b.born >= 0.0f && b.soil == s; return n; }

private:
    Mark     marks_[kMarks];
    Burst    bursts_[kBursts];
    int      next_mark_ = 0, next_burst_ = 0;
    uint32_t count_ = 0;
};

} // namespace px
