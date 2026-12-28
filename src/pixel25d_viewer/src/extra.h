// =============================================================================
// extra.h - the second channel: what HD 2D++ knows about the match.
//
// The layout is game_mode/pixel25d_extra.h. Like the telemetry it is mapped with
// FILE_MAP_READ and never written to. Without it (an older DLL, HD 2D++ switched
// off) everything still works, only plainer.
// CC0-1.0.
// =============================================================================
#pragma once

#include <memory>

#include "../game_mode/pixel25d_extra.h"
#include "shm_client.h"

namespace px {

inline constexpr uint8_t kSideMedic = 4; // after home, away, referee, linesman

class ExtraClient {
public:
    explicit ExtraClient(const wchar_t* name = PX25_NAME) : name_(name) {}
    ~ExtraClient() { close(); }
    ExtraClient(const ExtraClient&) = delete;
    ExtraClient& operator=(const ExtraClient&) = delete;

    void close() {
        if (view_) UnmapViewOfFile(view_);
        if (section_) CloseHandle(section_);
        view_ = nullptr; section_ = nullptr; seq_ = 0; known_ = false;
    }
    bool poll(double now) { // true when there is news
        if (!view_) {
            if (now < retry_) return false;
            retry_   = now + 0.25;
            section_ = OpenFileMappingW(FILE_MAP_READ, FALSE, name_.c_str());
            if (!section_) return false;
            view_ = static_cast<const Px25Extra*>(MapViewOfFile(section_, FILE_MAP_READ, 0, 0, 0)); // all of it: an older DLL has a shorter one
            if (!view_) { CloseHandle(section_); section_ = nullptr; return false; }
        }
        uint32_t seq = 0;
        if (__atomic_load_n(&view_->seq, __ATOMIC_ACQUIRE) == seq_ || !px25_read(view_, &next_, &seq)) return false;
        seq_   = seq;
        known_ = clean(next_);
        to_metres(next_);
        return known_;
    }
    const Px25Extra* get() const { return known_ ? &next_ : nullptr; }
    void set(const Px25Extra& e) { next_ = e; known_ = clean(next_); } // demo and tests
    void receive(const Px25Extra& e) { set(e); to_metres(next_); }     // a recorded match

private:
    static bool finite(float v) { return std::isfinite(v) && std::fabs(v) < 1.0e4f; }
    // Counts index arrays and floats become places: never trust either.
    static bool clean(Px25Extra& e) {
        e.people_count = std::min<uint32_t>(e.people_count, PX25_PEOPLE);
        e.names_count  = std::min<uint32_t>(e.names_count, PX25_PLAYERS);
        for (uint32_t i = 0; i < e.people_count; ++i) {
            Px25Person& p = e.people[i];
            if (!finite(p.x) || !finite(p.y)) { p.x = p.y = 0.0f; p.waiting = 1u; }
            if (!finite(p.facing)) p.facing = 0.0f;
            p.name[13] = 0u;
        }
        for (auto& n : e.names) n.name[25] = 0u;
        e.home_name[23] = e.away_name[23] = 0u;
        for (auto& k : e.kits) if (k.pattern > 33u) k.pattern = 0xFFu;
        Px25Stats& s = e.stats;
        s.shot_count     = std::min<uint16_t>(s.shot_count, PX25_SHOTS);
        s.node_count     = std::min<uint8_t>(s.node_count, PX25_NODES);
        s.edge_count     = std::min<uint8_t>(s.edge_count, PX25_EDGES);
        s.rows           = std::min<uint8_t>(s.rows, PX25_ROWS);
        s.momentum_count = std::min<uint8_t>(s.momentum_count, PX25_MINUTES);
        s.heat_who[23]   = 0u;
        for (int i = 0; i < 2; ++i) {
            for (float* f : { &s.xg[i], &s.possession[i], &s.length_m[i], &s.line_x[i][0], &s.line_x[i][1], &s.line_x[i][2] }) if (!finite(*f)) *f = 0.0f;
            if (!finite(s.pressing[i])) s.pressing[i] = -1.0f;
        }
        if (!finite(s.territory)) s.territory = 50.0f;
        for (auto& x : s.shot) if (!finite(x.x) || !finite(x.y)) x = {};
        for (auto& x : s.node) { x.name[13] = 0u; if (!finite(x.x) || !finite(x.y)) x.x = x.y = 0.0f; }
        for (auto& x : s.edge) if (x.a >= PX25_NODES || x.b >= PX25_NODES) x = {};
        for (auto& x : s.trail) if (!finite(x.x0) || !finite(x.y0) || !finite(x.x1) || !finite(x.y1)) x = {};
        for (auto& x : s.row) x.name[15] = 0u;
        e.event_count = std::min<uint32_t>(e.event_count, PX25_EVENTS);
        if (!finite(e.var.defender_x) || !finite(e.var.attacker_x) || !finite(e.var.attacker_y)) e.var.lines = 0u;
        return true;
    }

    static void to_metres(Px25Extra& e) { // yards, as in the telemetry; the lengths of the tactical lines are metres already
        auto m = [](float& v) { v *= kYard; };
        for (auto& p : e.people) { m(p.x); m(p.y); }
        for (auto& s : e.stats.shot) { m(s.x); m(s.y); }
        for (auto& n : e.stats.node) { m(n.x); m(n.y); }
        for (auto& t : e.stats.trail) { m(t.x0); m(t.y0); m(t.x1); m(t.y1); }
        for (auto& side : e.stats.line_x) for (float& x : side) m(x);
        m(e.var.defender_x); m(e.var.attacker_x); m(e.var.attacker_y);
    }

    std::wstring     name_;
    HANDLE           section_ = nullptr;
    const Px25Extra* view_    = nullptr;
    uint32_t         seq_ = 0;
    bool             known_ = false;
    double           retry_ = 0.0;
    Px25Extra        next_{};
};

// -----------------------------------------------------------------------------
// Officials and medics on the move. They take the steps of the game as the
// players do, so they are played back with the same delay.
// -----------------------------------------------------------------------------
class SidePeople {
public:
    void reset() { for (Track& t : tracks_) t = {}; }

    void push(const Px25Extra& e, double now) {
        const double stamp = static_cast<double>(e.stamp_us) * 1.0e-6, t = std::fabs(stamp - now) < 0.5 ? stamp : now;
        for (Track& k : tracks_) k.seen = false;
        for (uint32_t i = 0; i < e.people_count; ++i) {
            const Px25Person& p = e.people[i];
            if (p.kind == PX25_SUBSTITUTE) continue;
            Track* k = nullptr;
            for (Track& c : tracks_) if (c.used && c.who.uid == p.uid && c.who.kind == p.kind) { k = &c; break; }
            if (!k) for (Track& c : tracks_) if (!c.used) { k = &c; *k = {}; k->used = true; break; }
            if (!k) continue;
            k->who  = p;
            k->seen = true;
            const Step& last = k->step[k->n ? (k->n - 1) : 0];
            if (k->n && std::fabs(last.x - p.x) + std::fabs(last.y - p.y) < 0.012f) continue;
            if (k->n && t <= last.t) continue;
            if (k->n && t - last.t > 0.35) { Step hold = last; hold.t = t - 0.08; k->add(hold); } // he stood still until now
            k->add({ t, p.x, p.y });
        }
        for (Track& k : tracks_) if (!k.seen) k.used = false;
    }

    // Adds them behind the players of `w`; `t` is the moment being shown.
    void add_to(World& w, double t, double dt, const float (&station)[2][2]) {
        bool any = false;
        for (const Track& k : tracks_) any = any || (k.used && k.n && k.who.kind != PX25_MEDIC);
        if (any) { // the telemetry had room for two officials at most: take all three from here
            int n = 0;
            for (int i = 0; i < w.count; ++i) if (w.men[i].footballer()) { if (n != i) w.men[n] = w.men[i]; if (w.ball.owner == i) w.ball.owner = n; ++n; }
            w.count = n;
        }
        int medic = 0;
        for (Track& k : tracks_) {
            if (!k.used || !k.n || w.count >= kMaxMen) continue;
            Man m;
            float x = 0, y = 0;
            k.at(t, x, y);
            if (k.who.kind == PX25_MEDIC) {
                if (station[0][0] == station[1][0]) continue; // the ground is not built yet: there is no dugout to wait beside
                const int ix = medic++, s = ix & 1; // the game keeps up to four of them: two beside either dugout
                // Off the pitch and where he was first seen: he has nothing to do. FM leaves
                // two of them on one spot at halfway and two behind the corner flag.
                const bool off = std::fabs(x) > w.length * 0.5f + 0.4f || std::fabs(y) > w.width * 0.5f + 0.4f;
                if (off && !k.homed) { k.home_x = x; k.home_y = y; k.homed = true; }
                if (k.who.waiting || (off && std::hypot(x - k.home_x, y - k.home_y) < 1.5f)) {
                    x = station[s][0] + static_cast<float>(ix >> 1) * (s ? 1.9f : -1.9f); y = station[s][1];
                    if (x != k.post_x || y != k.post_y) { k.post_x = x; k.post_y = y; k.placed = false; } // another ground has been built: he is simply there
                }
                if (!k.placed) { k.x = x; k.y = y; k.placed = true; }
                const float dx = x - k.x, dy = y - k.y, d = std::hypot(dx, dy), can = 7.5f * static_cast<float>(dt); // he runs there, he does not appear there
                const float u = d > can && d > 1.0e-4f ? can / d : 1.0f;
                x = k.x + dx * u; y = k.y + dy * u;
            }
            if (dt > 1.0e-4 && k.placed) { m.vx = (x - k.x) / static_cast<float>(dt); m.vy = (y - k.y) / static_cast<float>(dt); }
            if (std::hypot(m.vx, m.vy) > 30.0f) { m.vx = m.vy = 0.0f; m.snapped = true; }
            k.x = x; k.y = y; k.placed = true;
            m.uid = k.who.uid; m.x = x; m.y = y;
            m.side = k.who.kind == PX25_MEDIC ? kSideMedic : (k.who.kind == PX25_LINESMAN ? uint8_t{ FM3D_SIDE_LINESMAN } : uint8_t{ FM3D_SIDE_REFEREE });
            m.role = FM3D_ROLE_ACTIVE;
            m.facing = k.who.kind == PX25_REFEREE ? k.who.facing : (y < 0.0f ? kPi * 0.5f : -kPi * 0.5f); // toward the pitch
            // The colours the telemetry gives them; medics wear red with white.
            const bool medic_kit = k.who.kind == PX25_MEDIC;
            m.kit_shirt  = medic_kit ? 0xC23A36FFu : 0x181C22FFu;
            m.kit_trim   = medic_kit ? 0xF4F1EAFFu : (k.who.kind == PX25_LINESMAN ? 0xFAD424FFu : 0xC2F534FFu);
            m.kit_shorts = medic_kit ? 0x2B3140FFu : 0x12141AFFu;
            m.kit_socks  = m.kit_shorts; m.kit_number = 0xF0F0F0FFu;
            w.men[w.count++] = m;
        }
    }

private:
    struct Step { double t = 0.0; float x = 0, y = 0; };
    struct Track {
        bool       used = false, seen = false, placed = false;
        Px25Person who{};
        Step       step[12];
        int        n = 0;
        float      x = 0, y = 0, post_x = 0, post_y = 0, home_x = 0, home_y = 0;
        bool       homed = false;
        void add(const Step& s) {
            if (n == 12) { for (int i = 1; i < 12; ++i) step[i - 1] = step[i]; --n; }
            step[n++] = s;
        }
        void at(double t, float& ox, float& oy) const {
            int i = 0;
            while (i + 1 < n && step[i + 1].t <= t) ++i;
            const Step &a = step[i], &b = i + 1 < n ? step[i + 1] : a;
            const float k = b.t > a.t ? sat(static_cast<float>((t - a.t) / (b.t - a.t))) : 0.0f;
            ox = lerpf(a.x, b.x, k); oy = lerpf(a.y, b.y, k);
        }
    };
    Track tracks_[12];
};

} // namespace px
