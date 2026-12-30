// =============================================================================
// sprite_forge.h - builds every footballer frame from a pose.
//
// The body is a small set of solids (limbs as capsules, trunk as an elliptic
// cone) seen from the 3/4 camera. Sixteen samples vote for the slot of each
// pixel, so shapes come out clean instead of blurred: there is no blending
// anywhere. Then comes the part a pixel artist does by hand: a dark line where
// one limb crosses another and a one-pixel contour around the silhouette.
// CC0-1.0.
// =============================================================================
#pragma once

#include <atomic>
#include <thread>

#include "font.h"
#include "heads.h"
#include "sprite_poses.h"

namespace px {

struct SpriteFrame {
    Image8 img;                       // body without the head, cropped
    int    ox = 0, oy = 0;            // top-left corner relative to the spot on the grass
    int    head_x = 0, head_y = 0;    // top-left corner of the head cell, same origin
    int    crown = 0;                 // height of an ordinary head's highest pixel, same origin
    Vec2   boot_l, boot_r;            // where the boots are, same origin
    Vec2   hands, hand_r;             // between the hands; the right one, which holds cards and flags
    Vec2   back;                      // middle of the shirt's back
    bool   back_visible = false;
    bool   clipped = false;           // the scratch cell was too small; a test keeps this false
    int    atlas_x = 0, atlas_y = 0;
};

namespace forge {

inline constexpr float kGround = 0.62f; // how much depth along the grass shows up vertically on a body

struct Basis { Vec3 f, r, u; };
inline Basis heading(float a) { return { { std::cos(a), std::sin(a), 0 }, { -std::sin(a), std::cos(a), 0 }, { 0, 0, 1 } }; }
inline Basis pitched(const Basis& b, float a) { return { b.f * std::cos(a) - b.u * std::sin(a), b.r, b.u * std::cos(a) + b.f * std::sin(a) }; }
inline Basis rolled(const Basis& b, float a)  { return { b.f, b.r * std::cos(a) - b.u * std::sin(a), b.u * std::cos(a) + b.r * std::sin(a) }; }
inline Basis twisted(const Basis& b, float a) { return { b.f * std::cos(a) + b.r * std::sin(a), b.r * std::cos(a) - b.f * std::sin(a), b.u }; }
inline Vec2  project(Vec3 p) { return { p.x, p.y * kGround - p.z }; }

enum Group : uint8_t { G_NONE, G_TRUNK, G_HIPS, G_LEG_L, G_LEG_R, G_ARM_L, G_ARM_R };
enum Mat : uint8_t { M_SHORTS, M_SKIN, M_SOCK, M_SOCK_TOP, M_BOOT, M_SLEEVE, M_CUFF, M_RSLEEVE, M_RCUFF, M_FOREARM, M_HAND, M_TAIL };

inline uint8_t slot_of(Mat m, int tone) {
    tone = clampv(tone, 0, 2);
    switch (m) {
        case M_SHORTS:   return static_cast<uint8_t>(IX_SHORTS_L + tone);
        case M_SKIN:     return static_cast<uint8_t>(IX_SKIN_L + tone);
        case M_SOCK:     return tone == 2 ? IX_SOCK_D : IX_SOCK;
        case M_SOCK_TOP: return IX_SOCK_TRIM;
        case M_BOOT:     return tone == 2 ? IX_BOOT_D : IX_BOOT;
        case M_SLEEVE:   return static_cast<uint8_t>(IX_SLEEVE_L + tone);
        case M_CUFF:     return IX_CUFF;
        case M_RSLEEVE:  return static_cast<uint8_t>(IX_RSLEEVE_L + tone);
        case M_RCUFF:    return IX_RCUFF;
        case M_FOREARM:  return tone == 2 ? IX_FOREARM_D : IX_FOREARM;
        case M_HAND:     return tone == 2 ? IX_HAND_D : IX_HAND;
        case M_TAIL:     return jersey_ix(tone, 0, 0); // the lowest cell of the shirt's back
    }
    return IX_OUTLINE;
}

// The same slot one step darker: used where a limb passes behind another.
inline uint8_t shaded(uint8_t ix) {
    if (is_jersey(ix)) {
        const int rel = ix - IX_JERSEY0, n = kJerseyU * kJerseyV;
        return static_cast<uint8_t>(IX_JERSEY0 + 2 * n + rel % n);
    }
    switch (ix) {
        case IX_SKIN_L: case IX_SKIN:                 return IX_SKIN_D;
        case IX_SHORTS_L: case IX_SHORTS:             return IX_SHORTS_D;
        case IX_SOCK: case IX_SOCK_TRIM:              return IX_SOCK_D;
        case IX_BOOT:                                 return IX_BOOT_D;
        case IX_FOREARM:                              return IX_FOREARM_D;
        case IX_HAND:                                 return IX_HAND_D;
        case IX_COLLAR:                               return IX_COLLAR_D;
        case IX_SLEEVE_L: case IX_SLEEVE: case IX_CUFF: return IX_SLEEVE_D;
        case IX_RSLEEVE_L: case IX_RSLEEVE: case IX_RCUFF: return IX_RSLEEVE_D;
        default:                                      return ix;
    }
}

struct Box     { float x0 = 1.0e9f, y0 = 1.0e9f, x1 = -1.0e9f, y1 = -1.0e9f;
                 void add(Vec2 p, float r) { x0 = std::min(x0, p.x - r); y0 = std::min(y0, p.y - r); x1 = std::max(x1, p.x + r); y1 = std::max(y1, p.y + r); }
                 bool near_px(float x, float y) const { return x + 1.0f >= x0 && x <= x1 && y + 1.0f >= y0 && y <= y1; } };
struct Capsule {
    Vec2 a, b; float ra, rb, da, db; Mat mat; uint8_t group; Box box{};
    bool touches(float x, float y) const { // could any sample of the pixel round (x, y) lie on it?
        const float bx = b.x - a.x, by = b.y - a.y, px_ = x - a.x, py = y - a.y, ll = bx * bx + by * by;
        const float t = ll > 1.0e-5f ? clampv((px_ * bx + py * by) / ll, 0.0f, 1.0f) : 0.0f, ex = px_ - bx * t, ey = py - by * t, r = std::max(ra, rb) + 0.72f;
        return ex * ex + ey * ey <= r * r;
    }
};
struct Cone    { Vec3 c, axis, right, front; float h, w, t, k1; bool jersey; uint8_t group; Box box{}; };
struct Hit     { float depth = -1.0e9f; uint8_t slot = 0, group = 0; };

inline constexpr Vec3 kLight = { -0.52f, 0.40f, 0.755f }; // upper left, a little in front

inline int tone_of(Vec3 n) {
    const float l = dot(n, kLight);
    return l > 0.60f ? 0 : (l < -0.10f ? 2 : 1);
}

inline void hit_capsule(const Capsule& c, float x, float y, Hit& best) {
    const float bx = c.b.x - c.a.x, by = c.b.y - c.a.y, px_ = x - c.a.x, py = y - c.a.y;
    const float ll = bx * bx + by * by;
    const float t  = ll > 1.0e-5f ? clampv((px_ * bx + py * by) / ll, 0.0f, 1.0f) : 0.0f;
    const float r  = lerpf(c.ra, c.rb, t);
    const float ex = px_ - bx * t, ey = py - by * t, d2 = ex * ex + ey * ey;
    if (d2 > r * r) return;
    const float bulge = std::sqrt(r * r - d2);
    const float depth = lerpf(c.da, c.db, t) + bulge * 0.8f;
    if (depth <= best.depth) return;
    const float nx = ex / r, ny = ey / r, nz = bulge / r;
    best.depth = depth;
    best.group = c.group;
    best.slot  = slot_of(c.mat, tone_of({ nx, ny * 0.527f + nz * 0.850f, -ny * 0.850f + nz * 0.527f }));
}

inline void hit_cone(const Cone& c, float x, float y, Hit& best) {
    const Vec3  o = Vec3{ x, 0.0f, -y } - c.c, d = { 0.0f, 1.0f, kGround };
    const float v0 = dot(o, c.axis), vd = dot(d, c.axis);
    const float x0 = dot(o, c.right) / c.w, xd = dot(d, c.right) / c.w;
    const float y0 = dot(o, c.front) / c.t, yd = dot(d, c.front) / c.t;
    const float g = (c.k1 - 1.0f) / c.h, k0 = 1.0f + g * v0, k1 = g * vd;
    float       s = -1.0e9f, v = 0.0f, ex = 0.0f, ey = 0.0f;
    bool        cap = false;
    const float qa = xd * xd + yd * yd - k1 * k1, qb = x0 * xd + y0 * yd - k0 * k1, qc = x0 * x0 + y0 * y0 - k0 * k0;
    const float disc = qb * qb - qa * qc;
    if (disc >= 0.0f && std::fabs(qa) > 1.0e-7f) {
        const float root = std::sqrt(disc);
        for (float cand : { (-qb + root) / qa, (-qb - root) / qa }) {
            const float cv = v0 + cand * vd;
            if (cv >= 0.0f && cv <= c.h && cand > s) { s = cand; v = cv; ex = x0 + cand * xd; ey = y0 + cand * yd; }
        }
    }
    if (std::fabs(vd) > 1.0e-4f) {
        const float cv = vd > 0.0f ? c.h : 0.0f, cand = (cv - v0) / vd;
        const float cx = x0 + cand * xd, cy = y0 + cand * yd, k = vd > 0.0f ? c.k1 : 1.0f;
        if (cand > s && cx * cx + cy * cy <= k * k) { s = cand; v = cv; ex = cx; ey = cy; cap = true; }
    }
    if (s <= best.depth) return;
    const Vec3 n    = cap ? (vd > 0.0f ? c.axis : c.axis * -1.0f) : norm(c.right * (ex / c.w) + c.front * (ey / c.t));
    const int  tone = tone_of(n);
    best.depth = s;
    best.group = c.group;
    if (!c.jersey) { best.slot = slot_of(M_SHORTS, tone); return; }
    const float around = std::atan2(ex, ey); // 0 in front, + toward the player's right
    const float up     = v / c.h;
    if (up > 0.87f && std::fabs(around) < deg(30.0f) && !cap) { best.slot = tone == 2 ? IX_COLLAR_D : IX_COLLAR; return; }
    const int u = clampv(ifloor((around + kPi) / kTau * static_cast<float>(kJerseyU)), 0, kJerseyU - 1);
    best.slot   = jersey_ix(tone, u, clampv(ifloor(up * static_cast<float>(kJerseyV)), 0, kJerseyV - 1));
}

// The proportions of one of the sixteen figures. The head is as big on all of them: it is
// what the eye looks for, and a taller man looks taller for it.
struct Figure {
    float legs = 1.0f, trunk = 1.0f, arms = 1.0f, limb = 1.0f; // lengths, and how thick arms and legs are
    float chest = 3.85f, depth = 3.50f, shoulder = 4.55f, hip = 3.80f, seat = 3.35f;
};
inline Figure figure_of(int build) {
    const float tall = static_cast<float>(build_tall(build));
    const int   wide = build_wide(build);
    Figure      f;
    f.legs  = 1.0f + tall * 0.6f / 7.6f; // six tenths of every pixel in the legs, the rest in the trunk
    f.trunk = 1.0f + tall * 0.4f / 7.2f;
    f.arms  = 1.0f + tall * 0.042f;
    if (wide == 0) { f.chest = 3.38f; f.depth = 3.05f; f.shoulder = 4.10f; f.hip = 3.40f; f.seat = 3.00f; f.limb = 0.93f; }
    if (wide == 2) { f.chest = 4.40f; f.depth = 4.05f; f.shoulder = 5.05f; f.hip = 4.25f; f.seat = 3.85f; f.limb = 1.09f; }
    return f;
}

struct Skeleton {
    std::array<Capsule, 21> caps;
    std::array<Cone, 2>     cones;
    int                     n_caps = 0;
    Vec3                 neck, hand_l, hand_r, toe_l, toe_r, back;
    Vec3                 front;
};

inline Skeleton assemble(const Pose& p, float yaw, const Figure& fig) {
    const float     kThigh = 3.9f * fig.legs, kShin = 3.7f * fig.legs, kHip = 2.05f * fig.hip / 3.80f, kTrunk = 7.2f * fig.trunk, kShoulder = fig.shoulder, kUpper = 3.4f * fig.arms, kFore = 3.1f * fig.arms;
    Skeleton        k;
    // A dive toward the far or near post is foreshortened when seen from the side,
    // so there the keeper launches further forward and the stretch stays readable.
    const float     turn  = lerpf(20.0f, 50.0f, std::fabs(std::cos(yaw)));
    const Basis     world = heading(yaw + deg(p.body_yaw * turn));
    const Basis     body  = rolled(pitched(world, deg(p.body_pitch)), deg(p.body_roll));

    struct Leg { Vec3 hip, knee, ankle, toe; } leg[2];
    float low = 1.0e9f;
    for (int i = 0; i < 2; ++i) {
        const LegPose& lp  = i ? p.right : p.left;
        const float    sgn = i ? 1.0f : -1.0f;
        auto limb = [&](float ang, float spread) {
            return (body.f * std::sin(ang) - body.u * std::cos(ang)) * std::cos(spread) + body.r * (sgn * std::sin(spread));
        };
        const float th = deg(lp.swing), sh = deg(lp.swing - lp.knee);
        Leg&        l  = leg[i];
        l.hip          = body.r * (sgn * kHip);
        l.knee         = l.hip + limb(th, deg(lp.spread)) * kThigh;
        l.ankle        = l.knee + limb(sh, deg(lp.spread * 0.5f)) * kShin;
        const float ft = clampv(sh, deg(-80.0f), deg(50.0f));
        l.toe          = l.ankle + (body.f * std::cos(ft) + body.u * std::sin(ft)) * 1.75f;
        low            = std::min({ low, l.ankle.z, l.toe.z });
    }
    const float pelvis_z = p.pelvis >= 0.0f ? p.pelvis : 1.0f - low + p.lift;
    const Vec3  pelvis   = { 0.0f, 0.0f, pelvis_z };

    auto cap = [&](Vec3 a, Vec3 b, float ra, float rb, Mat m, uint8_t g) {
        k.caps[static_cast<size_t>(k.n_caps++)] = { project(a), project(b), ra * fig.limb, rb * fig.limb, a.y, b.y, m, g };
    };
    for (int i = 0; i < 2; ++i) {
        const uint8_t g = i ? G_LEG_R : G_LEG_L;
        const Leg&    l = leg[i];
        auto          at = [&](Vec3 v) { Vec3 q = v + pelvis; q.z = std::max(q.z, 0.8f); return q; };
        const Vec3    hip = at(l.hip), knee = at(l.knee), ankle = at(l.ankle), toe = at(l.toe);
        const Vec3    hem = hip + (knee - hip) * 0.62f, sock = knee + (ankle - knee) * 0.22f, cuff = knee + (ankle - knee) * 0.42f;
        cap(hem, knee, 1.45f, 1.40f, M_SKIN, g);
        cap(knee, sock, 1.40f, 1.40f, M_SKIN, g);
        cap(sock, cuff, 1.42f, 1.42f, M_SOCK_TOP, g);
        cap(cuff, ankle, 1.42f, 1.25f, M_SOCK, g);
        cap(ankle, toe, 1.15f, 1.00f, M_BOOT, g);
        cap(hip, hem, 2.05f, 2.00f, M_SHORTS, g);
        (i ? k.toe_r : k.toe_l) = toe;
    }

    const Basis trunk = rolled(pitched(body, deg(p.lean)), deg(p.side));
    // Open arms are only seen when the shoulders lie across the picture: turn them
    // toward the camera, or squarely away from it when his back is to us.
    const float across = std::sin(yaw) > -0.2f ? kPi / 2.0f : -kPi / 2.0f;
    const Basis chest  = twisted(trunk, deg(p.twist) + clampv(wrap_pi(across - yaw), -deg(p.open), deg(p.open)));
    k.cones[0] = { pelvis - body.u * 1.5f, body.u, body.r, body.f, 2.4f, fig.hip, fig.seat, 1.0f, false, G_HIPS };
    // The shirt itself does not twist with the shoulders: stripes stay put while he runs.
    k.cones[1] = { pelvis + trunk.u * 0.3f, trunk.u, trunk.r, trunk.f, kTrunk - 0.3f, fig.chest, fig.depth, 1.13f, true, G_TRUNK };
    if (p.tail > 0.3f) { // the shirt hangs out behind and catches the air
        const Vec3 hem = pelvis + trunk.u * 0.6f - trunk.f * (fig.depth - 1.3f);
        cap(hem, hem - trunk.f * (0.9f + p.tail) + Vec3{ 0, 0, p.tail_up - 0.7f }, 1.25f, 0.85f, M_TAIL, G_TRUNK);
    }
    k.front = trunk.f;
    k.back  = pelvis + trunk.u * (kTrunk * 0.60f) - trunk.f * (fig.depth - 0.2f);
    k.neck  = pelvis + trunk.u * (kTrunk + 0.2f) + trunk.f * (0.5f + p.head_fwd) + Vec3{ 0, 0, p.head_up };

    for (int i = 0; i < 2; ++i) {
        const ArmPose& a   = i ? p.arm_r : p.arm_l;
        const float    sgn = i ? 1.0f : -1.0f;
        const uint8_t  g   = i ? G_ARM_R : G_ARM_L;
        auto limb = [&](float ang, float spread) {
            return (chest.f * std::sin(ang) - chest.u * std::cos(ang)) * std::cos(spread) + chest.r * (sgn * std::sin(spread));
        };
        const Vec3 sh    = pelvis + trunk.u * (kTrunk - 1.25f) + chest.r * (sgn * kShoulder);
        const Vec3 elbow = sh + limb(deg(a.swing), deg(a.spread)) * (kUpper * p.reach);
        const Vec3 hand  = elbow + limb(deg(a.swing + a.elbow), deg(a.fore_spread)) * (kFore * p.reach);
        auto       up    = [](Vec3 v) { v.z = std::max(v.z, 1.0f); return v; };
        const Vec3 cuff  = sh + (elbow - sh) * 0.74f;
        cap(up(sh), up(cuff), 1.50f, 1.40f, i ? M_RSLEEVE : M_SLEEVE, g);
        cap(up(cuff), up(elbow), 1.40f, 1.36f, i ? M_RCUFF : M_CUFF, g);
        cap(up(elbow), up(hand), 1.18f, 1.10f, M_FOREARM, g);
        cap(up(hand), up(hand + (hand - elbow) * 0.12f), 1.25f, 1.25f, M_HAND, g);
        (i ? k.hand_r : k.hand_l) = up(hand);
    }
    return k;
}

inline constexpr int kW = 72, kH = 64, kOx = 36, kOy = 48; // the scratch cell, and the spot on the grass inside it
struct Bench { // one for each thread that builds sprites
    Image8             img{ kW, kH }, group{ kW, kH }, out{ kW, kH }, rim{ kW, kH };
    std::vector<float> depth = std::vector<float>(static_cast<size_t>(kW * kH));
    void clear() {
        for (Image8* i : { &img, &group, &out, &rim }) std::fill(i->px.begin(), i->px.end(), uint8_t{ 0 });
        std::fill(depth.begin(), depth.end(), -1.0e9f);
    }
};

inline SpriteFrame render(const Pose& p, int dir, const Figure& fig, Bench& bench) {
    Skeleton k = assemble(p, static_cast<float>(dir) * (kPi / 4.0f), fig);
    bench.clear();
    Image8&             img = bench.img;
    Image8&             group = bench.group;
    std::vector<float>& depth = bench.depth;

    Box all;
    for (int i = 0; i < k.n_caps; ++i) {
        Capsule& c = k.caps[static_cast<size_t>(i)];
        c.box.add(c.a, std::max(c.ra, c.rb));
        c.box.add(c.b, std::max(c.ra, c.rb));
        all.add(c.a, std::max(c.ra, c.rb));
        all.add(c.b, std::max(c.ra, c.rb));
    }
    for (Cone& c : k.cones)
        for (float v : { 0.0f, c.h }) {
            const float r = c.w * std::max(1.0f, c.k1) + 0.5f;
            c.box.add(project(c.c + c.axis * v), r);
            all.add(project(c.c + c.axis * v), r);
        }
    const int x0 = clampv(ifloor(all.x0) + kOx, 1, kW - 2), x1 = clampv(ifloor(all.x1) + kOx, 1, kW - 2);
    const int y0 = clampv(ifloor(all.y0) + kOy, 1, kH - 2), y1 = clampv(ifloor(all.y1) + kOy, 1, kH - 2);

    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            Hit         s[16];
            const float left = static_cast<float>(x - kOx), top_ = static_cast<float>(y - kOy);
            auto        sample = [&](int i) { return Vec2{ left + (static_cast<float>(i & 3) + 0.5f) * 0.25f, top_ + (static_cast<float>(i >> 2) + 0.5f) * 0.25f }; };
            for (int n = 0; n < k.n_caps; ++n) {
                const Capsule& c = k.caps[static_cast<size_t>(n)];
                if (c.box.near_px(left, top_) && c.touches(left + 0.5f, top_ + 0.5f)) for (int i = 0; i < 16; ++i) hit_capsule(c, sample(i).x, sample(i).y, s[i]);
            }
            for (const Cone& c : k.cones)
                if (c.box.near_px(left, top_)) for (int i = 0; i < 16; ++i) hit_cone(c, sample(i).x, sample(i).y, s[i]);
            int covered = 0;
            for (const Hit& h : s) covered += h.group != 0;
            if (covered < 8) continue;
            int votes[8] = {}, g = 0;
            for (const Hit& h : s) if (h.group) ++votes[h.group];
            for (int i = 1; i < 8; ++i) if (votes[i] > votes[g]) g = i;
            int     top = 0;
            uint8_t slot = 0;
            float   d = -1.0e9f;
            for (const Hit& h : s) {
                if (h.group != g) continue;
                int same = 0;
                for (const Hit& o : s) same += o.group == g && o.slot == h.slot;
                if (same > top) { top = same; slot = h.slot; }
                d = std::max(d, h.depth);
            }
            img.set(x, y, slot);
            group.set(x, y, static_cast<uint8_t>(g));
            depth[img.at(x, y)] = d;
        }

    // A limb behind the trunk sits in shade, so left and right legs read apart in profile.
    float limb_depth[8] = {};
    int   limb_n[8]     = {};
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            if (const uint8_t g = group.get(x, y)) { limb_depth[g] += depth[img.at(x, y)]; ++limb_n[g]; }
    for (int g = 1; g < 8; ++g) if (limb_n[g]) limb_depth[g] /= static_cast<float>(limb_n[g]);
    auto behind = [&](uint8_t g, uint8_t other) { return limb_n[g] && limb_n[other] && limb_depth[g] < limb_depth[other] - 1.9f; };
    const bool dark_leg_l = behind(G_LEG_L, G_LEG_R), dark_leg_r = behind(G_LEG_R, G_LEG_L);
    const bool dark_arm_l = behind(G_ARM_L, G_TRUNK), dark_arm_r = behind(G_ARM_R, G_TRUNK);

    Image8& out = bench.out;
    std::copy(img.px.begin(), img.px.end(), out.px.begin());
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const uint8_t g = group.get(x, y);
            if (!g) continue;
            bool dark = (g == G_LEG_L && dark_leg_l) || (g == G_LEG_R && dark_leg_r) || (g == G_ARM_L && dark_arm_l) || (g == G_ARM_R && dark_arm_r);
            const float d = depth[img.at(x, y)];
            for (auto [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                const uint8_t o = group.get(x + dx, y + dy);
                if (!o || o == g) continue;
                if (g == G_HIPS && o == G_TRUNK) dark = true; // the shirt throws a line of shade on the shorts
                const bool cloth = o == G_HIPS || g == G_HIPS;
                if (!cloth && d < depth[img.at(x + dx, y + dy)] - 0.35f) dark = true;
            }
            if (dark) out.set(x, y, shaded(img.get(x, y)));
        }

    // One-pixel contour.
    Image8& rim = bench.rim;
    std::copy(out.px.begin(), out.px.end(), rim.px.begin());
    for (int y = y0 - 1; y <= y1 + 1; ++y)
        for (int x = x0 - 1; x <= x1 + 1; ++x)
            if (!out.get(x, y) && (out.get(x + 1, y) || out.get(x - 1, y) || out.get(x, y + 1) || out.get(x, y - 1)))
                rim.set(x, y, IX_OUTLINE);

    int cx0 = kW, cy0 = kH, cx1 = -1, cy1 = -1;
    for (int y = y0 - 1; y <= y1 + 1; ++y)
        for (int x = x0 - 1; x <= x1 + 1; ++x)
            if (rim.get(x, y)) { cx0 = std::min(cx0, x); cx1 = std::max(cx1, x); cy0 = std::min(cy0, y); cy1 = std::max(cy1, y); }

    SpriteFrame f;
    f.clipped = cx0 <= 0 || cy0 <= 0 || cx1 >= kW - 1 || cy1 >= kH - 1;
    f.img = Image8(cx1 - cx0 + 1, cy1 - cy0 + 1);
    for (int y = 0; y < f.img.h; ++y)
        for (int x = 0; x < f.img.w; ++x) f.img.set(x, y, rim.get(cx0 + x, cy0 + y));
    f.ox = cx0 - kOx;
    f.oy = cy0 - kOy;
    const Vec2 neck = project(k.neck);
    f.head_x = iround(neck.x - 7.0f) + 7 - kHeadMidX;
    f.crown  = iround(neck.y + 1.6f - 13.0f) + 1;
    f.head_y = f.crown + 12 - kHeadChin;
    f.boot_l = project(k.toe_l);
    f.boot_r = project(k.toe_r);
    f.hands  = (project(k.hand_l) + project(k.hand_r)) * 0.5f;
    f.hand_r = project(k.hand_r);
    f.back   = project(k.back);
    f.back_visible = k.front.y < -0.55f;
    return f;
}

} // namespace forge

// -----------------------------------------------------------------------------
// Atlas: all art of the game in one indexed sheet.
// -----------------------------------------------------------------------------
struct AtlasRect { int x = 0, y = 0, w = 0, h = 0; };

struct Atlas {
    // The upper part belongs to the sixteen figures, a page for each; everything else is
    // packed into the strip below, the chalk layer of match_info.h too.
    static constexpr int kPageW = 2048, kPageH = 640, kPagesH = kPageH * (kBuilds / 2);
    Image8 sheet{ kPageW * 2, kPagesH + 1024 };
    int    pen_x = 1, pen_y = kPagesH + 1, shelf = 0;
    bool   overflow = false;

    AtlasRect reserve(int w, int h) {
        if (pen_x + w + 1 > sheet.w) { pen_x = 1; pen_y += shelf + 1; shelf = 0; }
        if (pen_y + h + 1 > sheet.h) { overflow = true; return { 0, 0, 0, 0 }; }
        const AtlasRect r{ pen_x, pen_y, w, h };
        pen_x += w + 1;
        shelf = std::max(shelf, h);
        return r;
    }
    AtlasRect add(const Image8& img) {
        const AtlasRect r = reserve(img.w, img.h);
        if (r.w) sheet.blit(img, r.x, r.y);
        return r;
    }
    static int page_x(int build) { return (build & 1) * kPageW; }
    static int page_y(int build) { return (build >> 1) * kPageH; }
};

// All frames of all figures. The ordinary figure is drawn before anything is shown; the
// other fifteen follow in the background within a second of the start, and until a figure
// is there the ordinary one stands in for it. After that nothing is ever drawn again:
// neither a kick-off nor a substitution makes any work.
class SpriteBank {
public:
    AtlasRect heads[HS_COUNT][2][2][2][kDirs]; // [cut][with a long beard][with a headband][its ends in the air][direction]

    SpriteBank() = default;
    SpriteBank(const SpriteBank&) = delete;
    SpriteBank& operator=(const SpriteBank&) = delete;
    ~SpriteBank() { stop_ = true; for (std::thread& t : pool_) t.join(); }

    static size_t key(int anim, int frame, int dir) { return static_cast<size_t>((anim * kMaxFrames + frame) * kDirs + dir); }
    const SpriteFrame& get(int anim, int frame, int dir, int build = kNormalBuild) const {
        const Set& s = sets_[build & 15].state.load(std::memory_order_acquire) == kReady ? sets_[build & 15] : sets_[kNormalBuild];
        return s.frames[key(anim, frame, dir)];
    }
    const AtlasRect& head(const Look& l, int dir, bool flying = false) const { return heads[l.hair_style][l.beard == BD_LONG][l.band][flying][dir]; }
    bool ready(int build) const { return sets_[build & 15].state.load(std::memory_order_acquire) == kReady; }
    int  fullest() const { int h = 0; for (const Set& s : sets_) h = std::max(h, s.used); return h; } // rows of the fullest page
    bool overflow() const { for (const Set& s : sets_) if (s.overflow) return true; return false; }

    void build(Atlas& atlas) {
        for (int h = 0; h < HS_COUNT; ++h)
            for (int k = 0; k < 8; ++k) {
                const bool beard = (k & 1) != 0, band = (k & 2) != 0, flying = (k & 4) != 0;
                for (int d = 0; d < kDirs; ++d) heads[h][beard][band][flying][d] = flying && sway_of(h) < 0 ? heads[h][beard][band][0][d] : atlas.add(make_head(h, d, beard, band, flying));
            }
        jobs_.clear();
        for (int a = 0; a < A_COUNT; ++a) for (int f = 0; f < kFrameCount[a]; ++f) for (int d = 0; d < kDirs; ++d) jobs_.push_back({ a, f, d });
        for (Set& s : sets_) { s.frames.assign(key(A_COUNT, 0, 0), {}); s.next = 0; s.done = 0; s.state = kEmpty; }
        std::vector<std::thread> pool;
        for (int w = 0; w < workers(); ++w) pool.emplace_back([this] { forge::Bench bench; work(kNormalBuild, bench); });
        for (std::thread& t : pool) t.join();
        settle(atlas, [](int, int, const Image8&) {});
    }
    // The other fifteen, those most often needed first.
    void start_rest() {
        if (!pool_.empty()) return;
        for (int w = 0; w < workers(); ++w)
            pool_.emplace_back([this] {
                forge::Bench bench;
                static constexpr int kOrder[kBuilds - 1] = { 6, 10, 4, 9, 3, 13, 12, 8, 1, 0, 11, 14, 5, 2, 15 };
                for (int b : kOrder) work(b, bench);
            });
    }
    // Hands at most `most` finished pages over to the card; true when all sixteen are there.
    template <class Upload> bool settle(Atlas& atlas, Upload&& upload, int most = kBuilds) {
        int ready = 0;
        for (int b = 0; b < kBuilds; ++b) {
            Set& s = sets_[b];
            if (s.state.load(std::memory_order_acquire) == kDrawn && most-- > 0) {
                const int x = Atlas::page_x(b), y = Atlas::page_y(b);
                for (int r = 0; r < s.page.h; ++r) std::memcpy(&atlas.sheet.px[atlas.sheet.at(x, y + r)], &s.page.px[s.page.at(0, r)], static_cast<size_t>(s.page.w));
                upload(x, y, s.page);
                s.page = Image8();
                s.state.store(kReady, std::memory_order_release);
            }
            ready += s.state.load(std::memory_order_acquire) == kReady;
        }
        return ready == kBuilds;
    }
    void wait() { for (std::thread& t : pool_) t.join(); pool_.clear(); } // for pictures that have to be the same every time

private:
    enum : int { kEmpty, kDrawn, kReady };
    struct Job { int anim, frame, dir; };
    struct Set {
        std::vector<SpriteFrame> frames; // [anim][frame][dir]
        Image8                   page;
        std::atomic<int>         next{ 0 }, done{ 0 }, state{ kEmpty };
        int                      used = 0;
        bool                     overflow = false;
    };
    static int workers() { return clampv(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 8); }

    // Every thread takes the next frame of the figure until none is left; the one that finishes the last frame packs the page.
    void work(int b, forge::Bench& bench) {
        Set&                s   = sets_[b];
        const forge::Figure fig = forge::figure_of(b);
        const int           n   = static_cast<int>(jobs_.size());
        for (int i = s.next.fetch_add(1); i < n && !stop_; i = s.next.fetch_add(1)) {
            const Job& j = jobs_[static_cast<size_t>(i)];
            s.frames[key(j.anim, j.frame, j.dir)] = forge::render(make_pose(j.anim, j.frame), j.dir, fig, bench);
            if (s.done.fetch_add(1) + 1 == n) pack(b);
        }
    }
    void pack(int b) { // the tallest first, so the shelves are full and the sheet is the same every time
        Set& s = sets_[b];
        std::vector<SpriteFrame*> order;
        for (const Job& j : jobs_) order.push_back(&s.frames[key(j.anim, j.frame, j.dir)]);
        std::stable_sort(order.begin(), order.end(), [](const SpriteFrame* l, const SpriteFrame* r) { return l->img.h > r->img.h; });
        s.page = Image8(Atlas::kPageW, Atlas::kPageH);
        int x = 1, y = 1, shelf = 0;
        for (SpriteFrame* f : order) {
            if (x + f->img.w + 1 > s.page.w) { x = 1; y += shelf + 1; shelf = 0; }
            if (y + f->img.h + 1 > s.page.h) { s.overflow = true; break; }
            s.page.blit(f->img, x, y);
            f->atlas_x = Atlas::page_x(b) + x; f->atlas_y = Atlas::page_y(b) + y;
            x += f->img.w + 1;
            shelf = std::max(shelf, f->img.h);
        }
        s.used = y + shelf + 1;
        for (SpriteFrame* f : order) if (b != kNormalBuild) f->img.px = {}; // only the size is needed from here on
        s.state.store(kDrawn, std::memory_order_release);
    }

    Set                      sets_[kBuilds];
    std::vector<Job>         jobs_;
    std::vector<std::thread> pool_;
    std::atomic<bool>        stop_{ false };
};

} // namespace px
