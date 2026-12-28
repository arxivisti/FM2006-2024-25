// =============================================================================
// common.h - small shared vocabulary: math, colours, indexed images, hashing.
// Original code for FM2006 Pixel 2.5D Match Viewer. CC0-1.0.
// =============================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace px {

inline constexpr float kPi  = 3.14159265358979f;
inline constexpr float kTau = 6.28318530717959f;

template <class T> constexpr T clampv(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
constexpr float lerpf(float a, float b, float t) { return a + (b - a) * t; }
constexpr float sat(float v) { return clampv(v, 0.0f, 1.0f); }
constexpr float smooth01(float t) { t = sat(t); return t * t * (3.0f - 2.0f * t); }
constexpr float deg(float d) { return d * (kPi / 180.0f); }
inline int iround(float v) { return static_cast<int>(std::floor(v + 0.5f)); }
inline int ifloor(float v) { return static_cast<int>(std::floor(v)); }

// Wraps an angle into (-pi, pi].
inline float wrap_pi(float a) {
    if (!(std::fabs(a) < 1.0e6f)) return 0.0f;
    a = std::fmod(a + kPi, kTau);
    if (a < 0.0f) a += kTau;
    return a - kPi;
}

struct Vec2 {
    float x = 0.0f, y = 0.0f;
    Vec2 operator+(Vec2 o) const { return { x + o.x, y + o.y }; }
    Vec2 operator-(Vec2 o) const { return { x - o.x, y - o.y }; }
    Vec2 operator*(float s) const { return { x * s, y * s }; }
    float len() const { return std::sqrt(x * x + y * y); }
};
struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3 operator+(Vec3 o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator-(Vec3 o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    float len() const { return std::sqrt(x * x + y * y + z * z); }
};
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3  cross(Vec3 a, Vec3 b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
inline Vec3 norm(Vec3 v) { const float l = v.len(); return l > 1.0e-6f ? v * (1.0f / l) : Vec3{ 0, 0, 1 }; }

// -----------------------------------------------------------------------------
// Colour. Stored the way the GPU reads R8G8B8A8: R in the lowest byte.
// -----------------------------------------------------------------------------
struct Rgb {
    float r = 0.0f, g = 0.0f, b = 0.0f; // 0..1, display-referred
};
constexpr Rgb hex(uint32_t rrggbb) {
    return { static_cast<float>((rrggbb >> 16) & 0xFFu) / 255.0f,
             static_cast<float>((rrggbb >> 8) & 0xFFu) / 255.0f,
             static_cast<float>(rrggbb & 0xFFu) / 255.0f };
}
constexpr Rgb mix(Rgb a, Rgb b, float t) {
    return { lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t) };
}
constexpr Rgb mul(Rgb a, float s) { return { a.r * s, a.g * s, a.b * s }; }
constexpr Rgb mul(Rgb a, Rgb b) { return { a.r * b.r, a.g * b.g, a.b * b.b }; }
constexpr float luma(Rgb c) { return c.r * 0.299f + c.g * 0.587f + c.b * 0.114f; }
constexpr uint8_t to8(float v) { return static_cast<uint8_t>(clampv(v, 0.0f, 1.0f) * 255.0f + 0.5f); }
constexpr uint32_t rgba8(Rgb c, float a = 1.0f) {
    return static_cast<uint32_t>(to8(c.r)) | (static_cast<uint32_t>(to8(c.g)) << 8) |
           (static_cast<uint32_t>(to8(c.b)) << 16) | (static_cast<uint32_t>(to8(a)) << 24);
}
constexpr Rgb from_rgba8(uint32_t v) {
    return { static_cast<float>(v & 0xFFu) / 255.0f, static_cast<float>((v >> 8) & 0xFFu) / 255.0f,
             static_cast<float>((v >> 16) & 0xFFu) / 255.0f };
}
// Perceptual enough for "are these two kits easy to tell apart": weighted RGB distance, 0..~3.
inline float color_distance(Rgb a, Rgb b) {
    const float rm = (a.r + b.r) * 0.5f;
    const float dr = a.r - b.r, dg = a.g - b.g, db = a.b - b.b;
    return std::sqrt((2.0f + rm) * dr * dr + 4.0f * dg * dg + (3.0f - rm) * db * db);
}

// -----------------------------------------------------------------------------
// Deterministic hashing and random numbers (no global state, no libc rand).
// -----------------------------------------------------------------------------
constexpr uint32_t mix32(uint32_t x) {
    x += 0x9E3779B9u;
    x = (x ^ (x >> 16)) * 0x85EBCA6Bu;
    x = (x ^ (x >> 13)) * 0xC2B2AE35u;
    return x ^ (x >> 16);
}
constexpr uint32_t hash2(int x, int y, uint32_t seed = 0u) {
    return mix32(static_cast<uint32_t>(x) * 0x27D4EB2Du ^ mix32(static_cast<uint32_t>(y) + seed * 0x165667B1u));
}
constexpr float hash01(uint32_t h) { return static_cast<float>(mix32(h) >> 8) * (1.0f / 16777216.0f); }

struct Rng {
    uint32_t s = 1u;
    explicit Rng(uint32_t seed) : s(mix32(seed) | 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float    f01() { return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f); }
    float    range(float a, float b) { return a + (b - a) * f01(); }
    int      below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
};

// 4x4 ordered dither threshold in (0, 1). The backbone of the 16-bit look.
constexpr float bayer4(int x, int y) {
    constexpr uint8_t m[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    return (static_cast<float>(m[((y & 3) << 2) | (x & 3)]) + 0.5f) * (1.0f / 16.0f);
}

// -----------------------------------------------------------------------------
// Indexed image: every texel is a palette slot, slot 0 is transparent.
// -----------------------------------------------------------------------------
struct Image8 {
    int                  w = 0, h = 0;
    std::vector<uint8_t> px;

    Image8() = default;
    Image8(int w_, int h_, uint8_t fill = 0)
        : w(w_), h(h_), px(static_cast<size_t>(w_) * static_cast<size_t>(h_), fill) {}

    void    wipe(int w_, int h_, uint8_t fill = 0) { w = w_; h = h_; px.assign(static_cast<size_t>(w_) * static_cast<size_t>(h_), fill); } // afresh, in the same memory
    bool    inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    size_t  at(int x, int y) const { return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x); }
    uint8_t get(int x, int y) const { return inside(x, y) ? px[at(x, y)] : uint8_t{ 0 }; }
    void    set(int x, int y, uint8_t v) { if (inside(x, y)) px[at(x, y)] = v; }
    void    fill_rect(int x0, int y0, int rw, int rh, uint8_t v) {
        const int xa = std::max(x0, 0), xb = std::min(x0 + rw, w);
        const int ya = std::max(y0, 0), yb = std::min(y0 + rh, h);
        for (int y = ya; y < yb; ++y)
            if (xb > xa) std::memset(&px[at(xa, y)], v, static_cast<size_t>(xb - xa));
    }
    void blit(const Image8& src, int dx, int dy, bool flip_x = false) {
        for (int y = 0; y < src.h; ++y)
            for (int x = 0; x < src.w; ++x) {
                const uint8_t v = src.px[src.at(flip_x ? src.w - 1 - x : x, y)];
                if (v) set(dx + x, dy + y, v);
            }
    }
    Image8 mirrored() const {
        Image8 m(w, h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) m.px[m.at(x, y)] = px[at(w - 1 - x, y)];
        return m;
    }
};

struct ImageRgba {
    int                   w = 0, h = 0;
    std::vector<uint32_t> px;
    ImageRgba() = default;
    ImageRgba(int w_, int h_, uint32_t fill = 0xFF000000u)
        : w(w_), h(h_), px(static_cast<size_t>(w_) * static_cast<size_t>(h_), fill) {}
    size_t at(int x, int y) const { return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x); }
};

// A plain 1-px line, inclusive of both ends.
template <class Plot> inline void line_px(int x0, int y0, int x1, int y1, Plot plot) {
    const int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int       err = dx + dy;
    for (;;) {
        plot(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

} // namespace px
