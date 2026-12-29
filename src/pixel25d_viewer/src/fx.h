// =============================================================================
// fx.h - what boots, knees and the ball do to the turf: grass, water and snow in
// the air for a moment, and marks on the ground that stay for a while.
//
// One pool of 512 particles, all of them there from the start. A new one takes the
// place of the oldest, so there is never more to draw than that and nothing is ever
// allocated. A particle is where, when and how it started; everything else follows
// from its age, so the same moment always looks the same.
// CC0-1.0.
// =============================================================================
#pragma once

#include "hud.h"

namespace px {

enum class Soil : uint8_t { Grass, Water, Snow };

class TurfFx {
public:
    enum Kind : uint8_t { Bit, Puff, Ring }; // a blade, a drop or a flake; a puff of dust; a ring on standing water
    struct Mark { float x = 0, y = 0, born = -1.0f; uint8_t look = 0; };        // metres, seconds
    struct Particle {
        float   x = 0, y = 0, vx = 0, vy = 0, vz = 0, born = -1.0f, life = 0.0f; // metres, metres a second, seconds
        Soil    soil = Soil::Grass;
        Kind    kind = Bit;
        uint8_t look = 0;
        bool    flip = false;
    };
    static constexpr int   kSlots = 512, kMarks = 320;
    static constexpr float kMarkLife = 26.0f, kLongest = 0.85f;

    void clear() { for (Mark& m : marks_) m.born = -1.0f; for (Particle& p : pool_) p.born = -1.0f; next_mark_ = next_ = 0; count_ = 0; }

    // look: 0 a knee or a boot, 1 the broad skid of a body
    void mark(float x, float y, float now, uint8_t look) { marks_[next_mark_] = { x, y, now, look }; next_mark_ = (next_mark_ + 1) % kMarks; }
    // (dx, dy): which way it flies, metres a second; power 0..1; big: a whole body, with a ring on wet ground and a cloud of dust on dry
    void burst(Soil soil, float x, float y, float dx, float dy, float power, int bits, float now, bool big = false) {
        const uint32_t seed = mix32(count_ * 7919u + 13u);
        ++count_;
        if (big && soil == Soil::Water) add({ x, y, 0.0f, 0.0f, 0.0f, now, 0.42f, soil, Ring, 0, false });
        if (big && soil == Soil::Grass) // three or four puffs that drift apart, open up and are gone within half a second
            for (int n = 0; n < 3 + static_cast<int>(power * 1.9f); ++n) {
                const uint32_t k = mix32(seed ^ (static_cast<uint32_t>(n) * 5471u + 77u));
                const float a = hash01(k ^ 5u) * kTau, out = 1.5f + 3.3f * hash01(k ^ 9u);
                add({ x, y, dx * 0.45f + std::cos(a) * out, dy * 0.45f + std::sin(a) * out * 0.6f, 0.0f, now + 0.035f * static_cast<float>(n), 0.40f + 0.16f * hash01(k), soil, Puff, 0, (k & 1u) != 0u });
            }
        const bool snow = soil == Soil::Snow;
        for (int n = 0; n < clampv(bits, 0, 24); ++n) {
            const uint32_t k = mix32(seed + static_cast<uint32_t>(n) * 977u);
            const float a = hash01(k) * kTau, side = (0.35f + 0.9f * hash01(k ^ 1u)) * (snow ? 0.8f : 1.1f), up = (1.7f + 2.6f * hash01(k ^ 2u)) * (0.45f + 0.75f * power) * (snow ? 0.75f : 1.0f);
            add({ x, y, dx + std::cos(a) * side, dy + std::sin(a) * side, up, now + 0.05f * hash01(k ^ 3u), std::min(2.0f * up / gravity(soil), kLongest), soil, Bit, static_cast<uint8_t>((k >> 9) % 3u), false });
        }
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

    // One after the other, so that the scene can put each where it belongs between the men.
    bool  flying(int i, float now) const { const Particle& q = pool_[i]; return q.born >= 0.0f && now >= q.born && now - q.born <= q.life; }
    float place(int i, float now) const { return spot(pool_[i], now - pool_[i].born).y * kPxY; } // how far down the picture it stands
    template <class Light> void draw(int i, Painter& p, const PropBank& props, float now, Light light) const { // `light` turns a place into a tint
        const Particle& q = pool_[i];
        const float     t = now - q.born;
        const Vec3      s = spot(q, t);
        const Vec2      ground = to_art(s.x, s.y), at = to_art(s.x, s.y, s.z);
        const uint32_t  tint = light(ground.x, ground.y);
        if (q.kind == Ring) { const AtlasRect& r = props.ripple[clampv(static_cast<int>(t / 0.14f), 0, 2)]; p.world(r, at.x, at.y, -r.w / 2, -r.h / 2, ROW_PROPS, tint); return; }
        if (q.kind == Puff) {
            const AtlasRect& r = props.dust[clampv(static_cast<int>(t / q.life * 3.0f), 0, 2)];
            const uint32_t fade = static_cast<uint32_t>(255.0f * clampv((q.life - t) / (q.life * 0.55f), 0.0f, 1.0f));
            p.world(r, at.x, at.y, -r.w / 2, -r.h / 2, ROW_PROPS, (tint & 0x00FFFFFFu) | fade << 24, q.flip);
            return;
        }
        const AtlasRect& r = props.bit[static_cast<int>(q.soil)][q.look];
        p.world(r, at.x, at.y, -r.w / 2, -r.h / 2, ROW_PROPS, tint);
    }
    const Particle& slot(int i) const { return pool_[i]; }
    static float height(const Particle& p, float t) { return spot(p, t).z; } // above the grass, metres
    int      marks(float now) const { int n = 0; for (const Mark& m : marks_) n += m.born >= 0.0f && now - m.born <= kMarkLife; return n; }
    int      alive(float now) const { int n = 0; for (int i = 0; i < kSlots; ++i) n += flying(i, now); return n; }
    uint32_t bursts() const { return count_; } // since the start: the tests look here
    uint32_t bursts_of(Soil s) const { uint32_t n = 0; for (const Particle& p : pool_) n += p.born >= 0.0f && p.soil == s; return n; } // particles of a kind that are in the pool

private:
    static constexpr float gravity(Soil s) { return s == Soil::Snow ? 5.0f : 9.8f; }
    static Vec3 spot(const Particle& q, float t) {
        if (q.kind == Bit) return { q.x + q.vx * t, q.y + q.vy * t, std::max(0.0f, q.vz * t - 0.5f * gravity(q.soil) * t * t) };
        if (q.kind == Puff) { const float out = (1.0f - std::exp(-t * 6.0f)) / 6.0f; return { q.x + q.vx * out, q.y + q.vy * out, 0.10f + 0.55f * t }; }
        return { q.x, q.y, 0.0f };
    }
    void add(const Particle& p) { pool_[next_] = p; next_ = (next_ + 1) % kSlots; }

    Particle pool_[kSlots];
    Mark     marks_[kMarks];
    int      next_mark_ = 0, next_ = 0;
    uint32_t count_ = 0;
};

} // namespace px
