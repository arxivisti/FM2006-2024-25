// =============================================================================
// weather.h - rain, snow, hail and fog as plain pixel sprites.
//
// Every drop is a pure function of time and its own number, repeated over the
// plane. There is no state to keep, nothing to allocate, and the same moment
// always looks the same.
// CC0-1.0.
// =============================================================================
#pragma once

#include "hud.h"
#include "stadium.h"

namespace px {

inline float wrapf(float v, float n) { return v - std::floor(v / n) * n; }

inline void draw_weather(Painter& p, const PropBank& props, const Ambience& a, const Stadium& st, float t, float wind) {
    const int   z  = p.zoom;
    const float vw = static_cast<float>(p.view_w) / static_cast<float>(z), vh = static_cast<float>(p.view_h) / static_cast<float>(z);
    const float cx = static_cast<float>(p.cam_x) / static_cast<float>(z) - vw * 0.5f, cy = static_cast<float>(p.cam_y) / static_cast<float>(z) - vh * 0.5f;
    const float area = vw * vh / (640.0f * 360.0f);
    auto put = [&](const AtlasRect& r, float x, float y, uint32_t tint) { p.at(r, iround(x) * z, iround(y) * z, z, ROW_PROPS, tint); };

    if (a.rain > 0) {
        // Splashes stay where they fell on the ground.
        static constexpr float kSplash[4] = { 0, 26, 60, 105 };
        const int ns = static_cast<int>(kSplash[a.rain] * area);
        for (int i = 0; i < ns; ++i) {
            const uint32_t id = mix32(static_cast<uint32_t>(i) + 9000u);
            const float    life = 0.42f + 0.25f * hash01(id), k = t / life + hash01(id ^ 5u);
            const uint32_t turn = id + static_cast<uint32_t>(static_cast<int>(std::floor(k))) * 7919u;
            const float    x = wrapf(hash01(turn) * vw - cx, vw), y = wrapf(hash01(turn ^ 99u) * vh - cy, vh), gy = y + cy;
            if (gy < static_cast<float>(st.boards_y) || gy > static_cast<float>(st.hw + st.margin_near)) continue;
            const int f = clampv(static_cast<int>((k - std::floor(k)) * 4.0f), 0, 3);
            if (f < 3) put(props.splash[f], x - static_cast<float>(1 + f), y, 0xFFFFFFFFu);
        }
        static constexpr float kDrops[4] = { 0, 85, 165, 270 };
        const int   n     = static_cast<int>(kDrops[a.rain] * area);
        const float slant = 0.30f + 0.10f * wind;
        for (int i = 0; i < n; ++i) {
            const uint32_t id    = mix32(static_cast<uint32_t>(i) + 100u);
            const int      size  = static_cast<int>(id % 3u);
            const float    speed = 330.0f + 95.0f * static_cast<float>(size), span = vh + 24.0f;
            const float    fall  = hash01(id ^ 1u) * span + t * speed;
            const float    y     = wrapf(fall - cy * 1.05f, span) - 12.0f;
            const float    x     = wrapf(hash01(id ^ 2u) * vw - fall * slant - cx * 1.05f, vw + 12.0f) - 6.0f;
            put(props.rain[size], x, y, size == 2 ? 0xFFFFFFFFu : 0xD0FFFFFFu);
        }
    }
    if (a.flakes > 0) {
        const int n = static_cast<int>((a.flakes == 1 ? 80.0f : 400.0f) * area);
        for (int i = 0; i < n; ++i) {
            const uint32_t id   = mix32(static_cast<uint32_t>(i) + 5000u);
            const int      size = id % 9u == 0u ? 2 : (id % 2u == 0u ? 1 : 0);
            const float    fall = hash01(id ^ 1u) * (vh + 10.0f) + t * (26.0f + 13.0f * static_cast<float>(size));
            const float    sway = 5.0f * std::sin(t * (0.9f + hash01(id ^ 3u)) + static_cast<float>(i));
            put(props.flake[size], wrapf(hash01(id ^ 2u) * vw - t * (6.0f + 9.0f * wind) + sway - cx * 1.03f, vw), wrapf(fall - cy * 1.03f, vh + 10.0f) - 5.0f, 0xFFFFFFFFu);
        }
    }
    if (a.hail > 0) {
        const int n = static_cast<int>(130.0f * area);
        for (int i = 0; i < n; ++i) {
            const uint32_t id   = mix32(static_cast<uint32_t>(i) + 7000u);
            const float    fall = hash01(id ^ 1u) * (vh + 8.0f) + t * 430.0f;
            put(props.hail, wrapf(hash01(id ^ 2u) * vw - fall * 0.10f - cx, vw), wrapf(fall - cy, vh + 8.0f) - 4.0f, 0xFFFFFFFFu);
        }
    }
    if (a.fog || a.haze) { // banks that drift by, the nearer ones faster, and a thin veil over all of it
        const int n = std::max(a.fog ? 5 : 3, static_cast<int>((a.fog ? 13.0f : 6.0f) * area));
        for (int i = 0; i < n; ++i) {
            const uint32_t id = mix32(static_cast<uint32_t>(i) + 8800u);
            const AtlasRect& r = props.haze[id % 3u];
            const float deep = 0.90f + 0.16f * hash01(id ^ 4u), w = static_cast<float>(r.w), h = static_cast<float>(r.h);
            const float x = wrapf(hash01(id ^ 1u) * (vw + w) + t * (3.0f + 5.0f * hash01(id ^ 2u) + 3.0f * wind) - cx * deep, vw + w) - w;
            const float y = wrapf(hash01(id ^ 3u) * (vh + h) - cy * deep, vh + h) - h;
            const float far_ = 1.0f - 0.55f * sat((y + h * 0.5f) / vh); // thinner towards us
            const uint32_t fade = to8((a.fog ? 0.95f : 0.46f) * (0.74f + 0.26f * std::sin(t * 0.21f + static_cast<float>(i) * 1.9f)) * (a.fog ? 1.0f : far_));
            p.at(r, iround(x) * z, iround(y) * z, z, ROW_PROPS, fade << 24 | 0x00FFFFFFu, (id >> 9 & 1u) != 0u);
        }
        p.fill(0, 0, p.view_w, p.view_h, rgba8(hex(0xDDE1E1), a.fog ? 0.17f : 0.045f));
    }
}

} // namespace px
