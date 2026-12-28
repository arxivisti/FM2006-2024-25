// =============================================================================
// camera.h - a television camera on whole-pixel zoom.
// Positions are in art pixels, the origin is the centre spot. CC0-1.0.
// =============================================================================
#pragma once

#include "stadium.h"
#include "telemetry.h"

namespace px {

class Camera {
public:
    enum Mode : uint8_t { Broadcast, Wide, Close, ModeCount };

    Mode mode      = Broadcast;
    int  base_zoom = 3; // 2, 3 or 4 screen pixels per art pixel

    static const char* name(Mode m) { return m == Wide ? "WIDE TACTICAL" : (m == Close ? "CLOSE FOLLOW" : "BROADCAST"); }
    static int natural_zoom(int view_h) { return clampv(iround(static_cast<float>(view_h) / 360.0f), 2, 4); }

    int zoom(const Stadium& st, int view_w, int view_h) const {
        if (mode == Close) return base_zoom + 1;
        if (mode == Broadcast) return base_zoom;
        for (int z = base_zoom; z > 1; --z) // the largest whole zoom that still shows the entire pitch
            if (view_w / z >= 2 * st.hl + 40 && view_h / z >= 2 * st.hw + 70) return z;
        return 1;
    }

    void snap() { fresh_ = true; }

    // A man to stay with (a scorer): where he is, where he runs, and how much of the top of the
    // picture a banner covers just now, in art pixels. He is kept below it.
    struct Focus { Vec2 at, run; float covered = 0.0f; };

    // focus: null to follow the ball.
    void update(float dt, const World& w, const Stadium& st, int view_w, int view_h, const Focus* focus) {
        const int   z  = zoom(st, view_w, view_h);
        const float vw = static_cast<float>(view_w) / static_cast<float>(z), vh = static_cast<float>(view_h) / static_cast<float>(z);
        Vec2        want{ 0.0f, 0.0f };
        float       tx = 0.42f, ty = 0.55f;
        if (mode == Wide) {
            want = { 0.0f, 0.5f * static_cast<float>(st.boards_y - 58 + st.hw + st.margin_near + 8) };
            if (w.ball.valid && vw < static_cast<float>(2 * st.hl)) want.x = w.ball.x * kPxX * 0.8f;
            if (w.ball.valid && vh < static_cast<float>(2 * st.hw)) want.y = w.ball.y * kPxY * 0.8f;
        } else {
            const Vec2 lead_max = mode == Close ? Vec2{ 34.0f, 20.0f } : Vec2{ 84.0f, 40.0f };
            if (mode == Close) { tx = 0.26f; ty = 0.30f; }
            const float k = mode == Close ? 0.24f : 0.42f; // seconds of flight the camera looks ahead
            const float kx = focus ? tx : k, ky = focus ? ty : k; // for a runner just what it lags behind
            Vec2 at = focus ? focus->at : Vec2{ w.ball.x, w.ball.y };
            if (!focus && !w.ball.valid) at = {};
            const Vec2 v = focus ? focus->run : Vec2{ w.ball.vx, w.ball.vy };
            lead_.x += (clampv(v.x * kPxX * kx, -lead_max.x, lead_max.x) - lead_.x) * (1.0f - std::exp(-dt * 4.0f));
            lead_.y += (clampv(v.y * kPxY * ky, -lead_max.y, lead_max.y) - lead_.y) * (1.0f - std::exp(-dt * 4.0f));
            const float up = std::max(vh * 0.075f, focus && focus->covered > 0.0f ? focus->covered + 42.0f - vh * 0.5f : 0.0f); // a little high: boards and crowd stay in the picture
            want = { at.x * kPxX + lead_.x, at.y * kPxY + lead_.y - up };
            if (!focus) want.y -= std::min(w.ball.z, 7.0f) * 3.2f;
        }
        float x0 = static_cast<float>(st.x0) + vw * 0.5f, x1 = static_cast<float>(st.right()) - vw * 0.5f;
        if (mode != Wide) { // a wide window shows the goal and the stand, not the street behind them
            const float most = static_cast<float>(st.hl) + std::max(110.0f, vw * 0.26f) - vw * 0.5f;
            x0 = std::max(x0, -most); x1 = std::min(x1, most);
        }
        const float y0 = static_cast<float>(mode == Wide ? st.y0 : st.view_top) + vh * 0.5f, y1 = static_cast<float>(mode == Wide ? st.bottom() : st.view_bottom) - vh * 0.5f;
        want.x = x0 < x1 ? clampv(want.x, x0, x1) : (x0 + x1) * 0.5f;
        want.y = y0 < y1 ? clampv(want.y, y0, y1) : (y0 + y1) * 0.5f;
        if (fresh_ || mode != last_mode_ || z != last_zoom_) {
            pos_ = want; vel_ = {}; lead_ = {}; fresh_ = false;
        } else {
            pos_.x = glide(pos_.x, want.x, vel_.x, tx, dt);
            pos_.y = glide(pos_.y, want.y, vel_.y, ty, dt);
        }
        last_mode_ = mode;
        last_zoom_ = z;
    }
    Vec2 pos() const { return pos_; }
    void place(Vec2 p) { pos_ = p; vel_ = {}; fresh_ = false; }

private:
    static float glide(float x, float target, float& v, float time, float dt) { // critically damped spring
        const float o = 2.0f / time, e = o * dt, k = 1.0f / (1.0f + e + 0.48f * e * e + 0.235f * e * e * e);
        const float d = x - target, t = (v + o * d) * dt;
        v = (v - o * t) * k;
        return target + (d + t) * k;
    }
    Vec2 pos_, vel_, lead_;
    bool fresh_ = true;
    Mode last_mode_ = Broadcast;
    int  last_zoom_ = 0;
};

} // namespace px
