// =============================================================================
// goal.h - the goals: woodwork on the goal line, a net behind it that ripples.
//
// Everything goes through the projection of the pitch itself: a point d metres
// behind the line, y along it and z above the grass lies at (d, y, z) on the
// screen, with nothing turned or leaned for the sake of looks. So the posts stand
// on the white line, the bar runs along it at its own height, and the whole net
// is on the far side of it: not one of its pixels is on the pitch.
//
// The net is a lattice of nodes on three panels. A shot leaves a travelling,
// dying wave that starts where the ball struck.
// CC0-1.0.
// =============================================================================
#pragma once

#include "props.h"
#include "stadium.h"

namespace px {

struct GoalNet {
    static constexpr float kHalf = 3.66f, kBar = 2.44f, kDepthTop = 1.55f, kDepthLow = 2.30f; // metres
    static constexpr int   kW = 72, kH = 112; // cell size
    // The goal line is two pixels wide. Its middle, x = 0 of the goal, lies between the
    // cell columns kAx - 1 and kAx; the axis of the pitch is at the top of row kAy.
    static constexpr int   kAx = 12, kAy = 84;

    // Up to 2004 most goals had a deep box behind them: the net hangs from a frame that goes back almost
    // as far as it stands on the grass, and it is so loose that roof and back sag.
    static constexpr float kBoxTop = 2.18f, kBoxLow = 2.56f;
    bool box = false;

    float hit_age = 99.0f;            // seconds since the ball struck the net
    float hit_y = 0.0f, hit_z = 1.0f; // where, metres
    float power = 0.0f;

    float knock_age = 99.0f;          // seconds since the ball struck a post or the bar

    // The woodwork gives a jolt: a pixel out, a pixel back, a pixel out again, and it stands. Its
    // feet are in the ground and never leave the line.
    void knock(float y, float z, float speed) { strike(y, z, speed * 0.42f); knock_age = 0.0f; }
    static constexpr float kJolt = 0.034f; // of one of its three swings, two pictures of a display with 60 Hz
    int jolt() const { return knock_age < kJolt || (knock_age >= 2.0f * kJolt && knock_age < 3.0f * kJolt) ? 1 : (knock_age < 2.0f * kJolt ? -1 : 0); }

    void strike(float y, float z, float speed) {
        hit_age = 0.0f;
        hit_y   = clampv(y, -kHalf, kHalf);
        hit_z   = clampv(z, 0.1f, kBar);
        power   = clampv(speed / 22.0f, 0.35f, 1.15f);
    }
    void advance(float dt) { hit_age = std::min(hit_age + dt, 99.0f); knock_age = std::min(knock_age + dt, 99.0f); }
    bool moving() const { return hit_age < kSwing || knock_age < 4.0f * kJolt; }

    static constexpr float kSwing = 2.8f; // seconds until the cloth hangs still again

    static float depth_at(float z, bool box = false) { return box ? lerpf(kBoxLow, kBoxTop, sat(z / kBar)) : lerpf(kDepthLow, kDepthTop, sat(z / kBar)); } // how far behind the line the net hangs

    // How far the cloth has gone out at a place, metres. Pegs and bars hold the rim of every panel.
    float bulge(float y, float z) const { return wave(std::hypot(y - hit_y, (z - hit_z) * 1.2f), 1.0f); }

    // Where a thing belongs in the order of drawing, far to near, in art pixels. Seen
    // from here the bar, the roof and the back of the net hide what is below or inside,
    // but not a ball that flies over the bar nor a man who stands behind the net.
    static constexpr float kFarKey = -kHalf * kPxY - 1.0f, kNearKey = kHalf * kPxY + 0.5f;
    static bool  above_or_behind(float over, float y, float z, bool box = false) { // over: metres beyond the goal line
        return std::fabs(y) <= kHalf && ((over > -0.6f && z > kBar - 0.05f) || over > depth_at(z, box) + 0.12f);
    }
    static float depth_key(float y, bool in_front_of_net) {
        const float k = y * kPxY;
        return in_front_of_net && k < kNearKey + 0.1f ? kNearKey + 0.1f + 0.2f * sat((k - kFarKey) / (kNearKey - kFarKey)) : k;
    }

    // Draws both layers: what stands behind a man in the goalmouth, and what is in front of him.
    void draw(bool left, Image8& behind, Image8& front, float sway = 0.0f) const {
        behind.wipe(kW, kH);
        front.wipe(kW, kH);
        // From goal space to the cell. Cloth never comes nearer than the column behind the woodwork.
        auto column = [](float d) { return std::max(kAx + 1, kAx + ifloor(d * kPxX)); };
        auto row    = [](float y, float z) { return kAy + iround(y * kPxY - z * kPxZ); };
        struct Pt { int x, y; };
        auto at   = [&](float d, float y, float z) { return Pt{ column(d), row(y, z) }; };
        auto line = [](Image8& img, Pt a, Pt b, uint8_t ix) { line_px(a.x, a.y, b.x, b.y, [&](int x, int y) { img.set(x, y, ix); }); };

        const float top_ = box ? kBoxTop : kDepthTop, low_ = box ? kBoxLow : kDepthLow, slack = box ? 0.30f : 0.10f;
        for (int y = row(-kHalf, 0.0f); y < row(kHalf, 0.0f); ++y) // shade on the grass inside the goal
            for (int x = kAx + 1; x < column(low_); ++x) behind.set(x, y, PX_SHADE_SOFT);

        constexpr int nu = 10, nv = 7, nd = 4; // meshes along the goal, up, and from front to back
        auto part = [](int i, int n) { return static_cast<float>(i) / static_cast<float>(n); };
        auto rim  = [&](float u, float v) { return 0.30f + 0.70f * sat(4.0f * std::min(std::min(u, 1.0f - u), std::min(v, 1.0f - v))); };
        auto breeze = [&](float a, float b) { return sway * 0.11f * std::sin(a * 1.7f + b * 2.3f + sway * 6.0f); };
        auto back = [&](int u, int v) {
            const float y = lerpf(-kHalf, kHalf, part(u, nu)), z = kBar * part(v, nv);
            const float b = wave(std::hypot(y - hit_y, (z - hit_z) * 1.2f), rim(part(u, nu), part(v, nv))) + breeze(y, z) * (1.0f - part(v, nv));
            const float belly = box ? 0.17f * std::sin(kPi * part(v, nv)) * (0.55f + 0.45f * std::sin(part(u, nu) * kPi * 3.0f)) : 0.0f; // it is looser than it need be
            return at(std::max(0.12f, depth_at(z, box) + b + belly), y, z + std::fabs(b) * 0.16f);
        };
        auto roof = [&](int u, int d) {
            const float y = lerpf(-kHalf, kHalf, part(u, nu)), far_ = top_ * part(d, nd);
            const float b = wave(std::hypot(y - hit_y, top_ - far_, (kBar - hit_z) * 1.4f), rim(part(u, nu), part(d, nd))) * 0.55f;
            return at(far_, y, kBar + b - slack * 4.0f * part(d, nd) * (1.0f - part(d, nd))); // it sags a little
        };
        auto side = [&](Image8& img, float y, uint8_t ix) {
            const float s   = y > 0.0f ? 1.0f : -1.0f;
            auto        pt  = [&](int d, int v) {
                const float z = kBar * part(v, nv), far_ = depth_at(z, box) * part(d, nd);
                const float b = wave(std::hypot(y - hit_y, top_ - far_, (z - hit_z) * 1.2f), rim(part(d, nd), part(v, nv))) * 0.6f;
                return at(far_, y + s * b, z);
            };
            for (int v = 1; v < nv; ++v) for (int d = 0; d < nd; ++d) line(img, pt(d, v), pt(d + 1, v), ix);
            for (int d = 1; d < nd; ++d) for (int v = 0; v < nv; ++v) line(img, pt(d, v), pt(d, v + 1), ix);
        };

        side(behind, -kHalf, PX_NET_D);
        // The back is seen at a steep angle: every mesh would make it a solid sheet. Only where the ball has
        // pushed the cloth out it is drawn thread by thread, and catches the light: a bag that swells and sinks.
        auto pushed = [&](int u, int v) { const float y = lerpf(-kHalf, kHalf, part(u, nu)), z = kBar * part(v, nv); return wave(std::hypot(y - hit_y, (z - hit_z) * 1.2f), rim(part(u, nu), part(v, nv))) > 0.24f; };
        for (int u = 1; u < nu; ++u) for (int v = 0; v < nv; ++v) { const bool out = pushed(u, v) || pushed(u, v + 1); if (out || (u - 1) % 3 == 0) line(front, back(u, v), back(u, v + 1), out ? PX_NET_L : PX_NET_D); }
        for (int v = 1; v < nv; ++v) for (int u = 0; u < nu; ++u) { const bool out = pushed(u, v) || pushed(u + 1, v); if (out || v % 2 == 0) line(front, back(u, v), back(u + 1, v), out ? PX_NET_L : PX_NET_D); }
        for (int u = 1; u < nu; ++u) for (int d = 0; d < nd; ++d) line(front, roof(u, d), roof(u, d + 1), PX_NET);
        for (int d = 2; d < nd; d += 2) for (int u = 0; u < nu; ++u) line(front, roof(u, d), roof(u + 1, d), PX_NET);
        side(front, kHalf, PX_NET);

        // What holds the net up: a frame of thin tubes behind the line.
        auto tubes = [&](Image8& img, float y) {
            line(img, at(0.0f, y, kBar), at(top_, y, kBar), PX_POST_D);
            line(img, at(top_, y, kBar), at(low_, y, 0.0f), PX_POST_D);
            line(img, at(0.0f, y, 0.0f), at(low_, y, 0.0f), PX_POST_D);
        };
        tubes(behind, -kHalf);
        for (int u = 0; u < nu; ++u) { // the rope along the top and the bar on the grass
            line(front, roof(u, nd), roof(u + 1, nd), PX_POST_D);
            line(front, back(u, 0), back(u + 1, 0), PX_POST_D);
        }
        tubes(front, kHalf);

        // The woodwork, as wide as the line it stands on, inside a dark contour. The light
        // comes from the left of the picture for both goals.
        const uint8_t lit = left ? PX_POST_D : PX_POST, shaded_ = left ? PX_POST : PX_POST_D;
        const int shake = jolt();
        auto wood = [&](Image8& img, int y0, int y1, uint8_t a, uint8_t b, int bent) { // rows y0 to y1 - 1; the rows above `bent` swing with a jolt
            for (int y = y0 - 1; y <= y1; ++y) {
                const int dx = y < bent ? shake : 0;
                for (int x = kAx - 2; x <= kAx + 1; ++x) {
                    const bool in = y >= y0 && y < y1 && x >= kAx - 1 && x <= kAx;
                    if (in) img.set(x + dx, y, x < kAx ? a : b);
                    else if ((y >= y0 && y < y1) || (x >= kAx - 1 && x <= kAx)) img.set(x + dx, y, PX_OUTLINE);
                }
            }
        };
        wood(behind, row(-kHalf, kBar), row(-kHalf, 0.0f), lit, shaded_, 1000);                   // far post; nobody sees its foot behind the bar
        wood(front, row(-kHalf, kBar), row(kHalf, kBar), PX_POST, PX_POST, 1000);                 // bar
        wood(front, row(kHalf, kBar), row(kHalf, 0.0f), lit, shaded_, row(kHalf, 0.9f));          // near post
        front.set(kAx - 1 + shake, row(kHalf, kBar) - 1, PX_POST); front.set(kAx + shake, row(kHalf, kBar) - 1, PX_POST); // where the two meet
        if (left) { behind = behind.mirrored(); front = front.mirrored(); }
    }
    // Cell corner relative to the crossing of goal line and pitch axis. The two columns of
    // the woodwork fall on the two columns of the painted line, on either side.
    static int offset_x(bool left) { return left ? kAx - kW : -kAx; }
    static int offset_y() { return -kAy; }

private:
    float wave(float dist, float held) const {
        if (hit_age >= kSwing) return 0.0f;
        const float amp = 1.95f * power * std::exp(-1.6f * hit_age) * std::exp(-dist * dist / (2.0f * 1.30f * 1.30f)); // a good deal more than in life, or nobody would see it from up here
        return std::min(amp * held * sat(hit_age / 0.07f) * (0.46f + 0.62f * std::cos(8.8f * hit_age - 1.5f * dist)), 1.75f);
    }
};

} // namespace px
