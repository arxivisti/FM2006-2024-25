// =============================================================================
// scene.h - puts a match on the screen: people, ball, goals, crowd, light.
// CC0-1.0.
// =============================================================================
#pragma once

#include "anim.h"
#include "appearance.h"
#include "camera.h"
#include "crowd.h"
#include "drama.h"
#include "extra.h"
#include "fx.h"
#include "goal.h"
#include "grounds.h"
#include "match_info.h"
#include "weather.h"

namespace px {

struct SceneOptions {
    std::string home = "HOME", away = "AWAY"; // the telemetry carries no club names
    KitPattern  home_pattern = KitPattern::Plain, away_pattern = KitPattern::Plain;
    bool        cast = false;                 // demo: a hand-picked cast that celebrates by its own script
    bool        show_hud = true;
    bool        snap = false;                 // everything on one pixel grid (captures)
    bool        in_game = false;              // over the pitch of FM 2006, which shows score, clock and club names itself
    bool        russian = false;              // the language of the lettering; in the game that of the game
    bool        stats = true;                 // the statistics are unfolded (Tab)
    // The self-test takes things away to see what they cover. Goals: 1 what is behind a man in the mouth, 2 what is before him.
    int         goals = 3;
    bool        shadows = true;
};

inline Rgb from_contract(uint32_t rrggbbaa) { return hex(rrggbbaa >> 8); }

inline Look demo_look(int i) { // twenty-four different men
    static constexpr struct { uint8_t skin, color, style, beard; int8_t tall, wide; } k[24] = {
        { 1, HC_BROWN, HS_BUZZ, BD_STUBBLE, 2, 1 }, { 6, HC_BLACK, HS_CURLY, BD_GOATEE, 1, 2 }, { 0, HC_BLOND, HS_QUIFF, BD_NONE, 0, 1 }, { 3, HC_BLACK, HS_SHORT, BD_FULL, 2, 2 },
        { 1, HC_LIGHT, HS_BALD, BD_FULL, 1, 1 }, { 7, HC_BLACK, HS_DREADS, BD_NONE, 0, 1 }, { 1, HC_LIGHT, HS_MEDIUM, BD_STUBBLE, -1, 0 }, { 4, HC_BLACK, HS_BAND, BD_NONE, -2, 1 },
        { 0, HC_RED, HS_SHORT, BD_FULL, 0, 1 }, { 1, HC_BLOND, HS_LONG, BD_NONE, 1, 0 }, { 5, HC_BLACK, HS_MOHAWK, BD_STUBBLE, 0, 0 },
        { 1, HC_BLOND, HS_SHORT, BD_NONE, 3, 1 }, { 2, HC_BROWN, HS_MEDIUM, BD_GOATEE, 0, 1 }, { 7, HC_BLACK, HS_AFRO, BD_NONE, -1, 1 }, { 1, HC_LIGHT, HS_QUIFF, BD_STUBBLE, 1, 1 },
        { 1, HC_DARK, HS_RECEDING, BD_LONG, 1, 2 }, { 4, HC_BLACK, HS_BUN, BD_FULL, 0, 1 }, { 1, HC_RED, HS_CURLY, BD_NONE, -2, 0 }, { 6, HC_BLACK, HS_BUZZ, BD_GOATEE, 2, 1 },
        { 2, HC_DARK, HS_LONG, BD_FULL, 0, 1 }, { 0, HC_PLATINUM, HS_MEDIUM, BD_NONE, -1, 0 }, { 7, HC_BLACK, HS_BALD, BD_FULL, 1, 2 }, { 2, HC_BLACK, HS_QUIFF, BD_STUBBLE, -2, 1 }, { 3, HC_BLACK, HS_SHORT, BD_MOUSTACHE, 0, 1 } };
    const auto& c = k[clampv(i, 0, 23)];
    return { c.skin, c.color, c.style, hash01(static_cast<uint32_t>(i) + 40u) * 2.0f - 1.0f, c.beard, c.color, static_cast<uint8_t>(build_index(c.tall, c.wide)) };
}

class Scene {
public:
    SceneOptions    options;
    const Px25Extra* extra = nullptr; // what HD 2D++ knows, when the game shares it
    TraitTable      traits;           // everybody the facepack and the database know, read once at the start
    AppearanceCache looks;            // the older cache of the mod, for a viewer without that file
    Camera          camera;

    Atlas      atlas;
    SpriteBank people;
    PropBank   props;
    CrowdBank  fans;
    HudBank    letters;
    Hud        hud;
    Stadium    stadium;
    Ambience   ambience;
    Drama      drama; // restarts, cards, flags, celebrations
    TurfFx     fx;    // grass, water and snow

    // What the view decided about the ball; the tests look here too.
    struct BallView {
        float x = 0, y = 0, z = 0; // metres, after it was tied to a boot or a pair of gloves
        float roll = 0.0f;         // turns
        int   dir = 0, holder = -1;
        bool  visible = false;
        bool  over_net = false;    // above the bar or behind the net: nothing of the goal hides it
    } ball;

    void build_art() {
        people.build(atlas);
        props.build(atlas);
        fans.build(atlas);
        letters.build(atlas);
        hud.bank = &letters;
        chalk.place = atlas.reserve(Chalk::kMaxW, Chalk::kMaxH);
        chalk.make_room();
        list_.reserve(Gpu::kMaxSprites);
        big_flags_.reserve(1024);
        panels.hud = &hud;
    }
    void finish_art() { people.start_rest(); people.wait(); people.settle(atlas, [](int, int, const Image8&) {}); } // all figures at once, for pictures that must not depend on the clock

    bool upload(Gpu& gpu) {
        std::vector<Palette> rows(static_cast<size_t>(kPaletteRows));
        rows[ROW_TEXT]       = HudBank::text_palette();
        rows[ROW_BANNER]     = HudBank::banner_palette(0);
        rows[ROW_BANNER + 1] = HudBank::banner_palette(1);
        rows[ROW_CLOTH] = rows[ROW_CLOTH + 1] = make_cloth_palette(Kit{}, {});
        for (auto& s : man_key_) s = 0;
        crowd_key_ = ground_key_ = light_key_ = 0;
        net_drawn_[0] = net_drawn_[1] = false;
        for (auto& s : sub_key_) s = 0;
        chalk.forget();
        chalk_key_ = 0;
        stadium_dirty_ = true;
        return gpu.upload_atlas(atlas.sheet) && gpu.upload_palettes(rows);
    }

    // ---- time ------------------------------------------------------------------
    void reset() {
        for (Animator& a : actors_) a = {};
        camera.snap();
        net_[0] = net_[1] = {};
        goal_age_ = 99.0f; mood_[0] = mood_[1] = 0.05f; had_score_ = false; scorer_ = 0; tied_ = {}; ball = {};
        was_in_net_ = in_goal_ = false; last_over_ = -99.0f;
        stadium_doubt_ = 99.0f; // a new match may be somewhere else: look at once
        crowd_known_ = false;
        tag_uid_ = 0; tag_left_ = tag_new_ = 0.0f; arrival_ = 0.0f;
        drama.reset(); fx = {};
        for (Trace& t : trace_) t = {};
        for (int i = 0; i < 2; ++i) { coach_[i] = {}; waving_[i] = 0.0f; }
        ball_fall_ = ball_run_ = 0.0f; caption_ = {}; var_offside_ = false;
        clock_ = 0.0f; // the same start always gives the same picture, crowd included
    }

    void update(float dt, const World& seen, int view_w, int view_h) {
        dt = clampv(dt, 0.0f, 0.1f);
        clock_ += dt;
        World w = seen;
        if (w.cut) { for (Animator& a : actors_) a.uid = 0; camera.snap(); tied_ = {}; net_[0].hit_age = net_[1].hit_age = 99.0f; goal_age_ = 99.0f; }
        // Who celebrates is read off the score. The telemetry guesses the side from the goal
        // the ball is in, which is wrong for one half of every match, and it lets them go on
        // celebrating into the replay.
        const bool live = !options.cast;
        if (live) urge_keepers(w);
        // A goal is over with the next cut, with its own repetition and with the kick-off: from then on nobody cheers or hangs his head.
        if (w.cut || w.phase == FM3D_PHASE_REPLAY || drama.kicked_off()) goal_age_ = std::max(goal_age_, 30.0f);
        for (int i = 0; i < w.count; ++i) w.men[i].low = goal_age_ > 0.25f && goal_age_ < 9.0f && w.men[i].footballer() && w.men[i].side != goal_side_;
        if (live)
            for (int i = 0; i < w.count; ++i) {
                Man& m = w.men[i];
                if (m.hint == FM3D_ANIM_CELEBRATE) m.hint = FM3D_ANIM_IDLE;
                if (goal_age_ > 0.15f && goal_age_ < 9.0f && m.footballer() && m.side == goal_side_) m.hint = FM3D_ANIM_CELEBRATE;
            }
        const bool flagged = options.in_game && extra && extra->var.phase == 2 && extra->var.verdict == 2; // no goal: offside
        // The game's own list of events, brought to the clock of the picture.
        GameEvent events[PX25_EVENTS];
        int       n = 0;
        const bool told = options.in_game && extra && extra->events_known;
        if (told) for (uint32_t i = 0; i < extra->event_count; ++i) { const Px25Event& e = extra->event[i]; events[n++] = { static_cast<double>(extra->stamp_us) * 1.0e-6 + e.at_ms * 0.001, e.index, e.id, e.side, e.slot }; }
        drama.update(dt, w, { goal_age_, goal_side_, scorer_, live, flagged && !var_offside_, events, n, told });
        var_offside_ = flagged;
        if (told) heed_saves(w);
        if (drama.woodwork && w.ball.valid) net_[w.ball.x > 0.0f].strike(w.ball.y, GoalNet::kBar, 7.0f); // post or bar: the net trembles with it
        choose_stadium(dt, w, view_w, view_h);
        choose_ambience(w);
        learn_colors(dt, w);
        for (int i = 0; i < w.count; ++i) {
            seat_actor(i, w.men[i], w);
            actors_[i].update(dt, w.men[i], w);
        }
        for (int i = w.count; i < kMaxMen; ++i) actors_[i].uid = 0;
        place_ball(dt, w);
        watch_goals(dt, w);
        kick_up(dt, w);
        move_coaches(dt);
        note_events(dt, w);

        const Man* star = goal_age_ > 0.9f && goal_age_ < 9.0f && scorer_ ? w.find(scorer_) : nullptr;
        Camera::Focus at;
        if (star) at = { { star->x, star->y }, { star->vx, star->vy }, options.show_hud && goal_age_ < 4.1f ? static_cast<float>(Hud::banner_foot(view_h, camera.base_zoom)) / static_cast<float>(camera.zoom(stadium, view_w, view_h)) : 0.0f };
        camera.update(dt, w, stadium, view_w, view_h, star ? &at : nullptr);
        world_ = w;
        if (note_left_ > 0.0f) note_left_ -= dt;
        folded_for_ += dt;
        arrival_ = w.phase == FM3D_PHASE_PAUSED ? std::min(arrival_, 4.0f) : arrival_ + dt;
        follow_holder(dt, w);
    }

    void say(const Line& s) { note_ = s; note_left_ = 1.8f; }
    void say(const char* en, const char* ru) { say(pixel_text(russian() ? ru : en)); }
    bool russian() const { return options.in_game && extra ? extra->russian != 0 : options.russian; }
    // Tab, or a click on the small button: the numbers of the match step aside for the pitch and come back.
    void fold_stats() { options.stats = !options.stats; folded_for_ = 0.0f; }
    bool has_stats() const { return extra && extra->has_stats && (!options.in_game || extra->stats.panel); }
    Px25Box fold_button(int view_w, int view_h) const { // where a click folds or unfolds them; w 0 when there is nothing to fold
        if (!options.show_hud || !has_stats() || view_w < 460 || view_h < 240) return {};
        return InfoPanels::fold_box(options.stats, stats_top(), panel_zoom(view_w), shut_width(panel_zoom(view_w)));
    }
    const Animator& actor(int i) const { return actors_[i]; }
    const World&    world() const { return world_; }
    float           goal_age() const { return goal_age_; }
    uint32_t        scorer() const { return scorer_; }
    int             stadium_builds() const { return stadium_builds_; }
    float           seconds() const { return clock_; }
    // For the tests: a net that was struck `age` seconds ago, and a picture of other people on the same ground.
    void strike_net(int g, float y, float z, float speed, float age) { net_[g].strike(y, z, speed); net_[g].hit_age = age; net_drawn_[g] = false; }
    void show_only(const World& w) { world_ = w; ball.visible = w.ball.valid; }
    const Chalk&    chalk_layer() const { return chalk; }
    Kit             dress(const Man& m) const { return kit_of(m); }
    uint8_t         seat_palette(size_t i) const { return i < seat_row_.size() ? seat_row_[i] : uint8_t{ 0xFF }; } // 0xFF: nobody

    // Screen offset between a man's spot on the grass and his nearest boot, art px.
    Vec2 boot_near_ball(int i) const {
        const AnimOut&     o = actors_[i].out();
        const SpriteFrame& f = people.get(o.anim, o.frame, o.dir, man_look_[i].build);
        const Vec2 b = to_art(ball.x, ball.y, ball.z) - to_art(world_.men[i].x, world_.men[i].y);
        const Vec2 l{ f.boot_l.x, f.boot_l.y - o.lift }, r{ f.boot_r.x, f.boot_r.y - o.lift };
        return (b - l).len() < (b - r).len() ? l : r;
    }

    // ---- picture ----------------------------------------------------------------
    void draw(Gpu& gpu, int view_w, int view_h) {
        people.settle(atlas, [&gpu](int x, int y, const Image8& page) { gpu.update_atlas(x, y, page); }, 1);
        sync(gpu);
        const int  z = camera.zoom(stadium, view_w, view_h), hz = camera.base_zoom;
        const Vec2 c = camera.pos();
        list_.clear();
        Painter p{ list_, view_w, view_h, z, options.snap ? iround(c.x) * z : iround(c.x * static_cast<float>(z)), options.snap ? iround(c.y) * z : iround(c.y * static_cast<float>(z)), options.snap };
        draw_masts(p, false);
        draw_crowd(p, false);
        draw_chalk(gpu, p);
        fx.draw_marks(p, props, clock_, soil() == Soil::Water);
        draw_shadows(p);
        draw_world(gpu, p);
        draw_crowd(p, true);
        draw_beams(p);
        draw_masts(p, true);
        draw_weather(p, props, ambience, stadium, clock_, static_cast<float>(world_.wind));
        if (options.in_game) draw_tag(p, hz);
        if (options.show_hud) draw_hud(p, hz);
        gpu.draw({ p.cam_x, p.cam_y, z, stadium.x0, stadium.y0 }, list_);
    }
    size_t sprites() const { return list_.size(); }
    const std::vector<Inst>& instances() const { return list_; }
    int    looks_made() const { return looks_made_; }
    const GoalNet& net(int side) const { return net_[side]; }
    float mood() const { return std::max(mood_[0], mood_[1]); } // of the louder side
    float mood(int side) const { return mood_[side & 1]; }
    // What the ground is like: HD 2D++ knows it in the game, elsewhere the number of seats decides.
    const Px25Ground& ground() const { return from_game() ? extra->ground : own_ground_; }
    Carry carry(size_t i) const { return i < carry_.size() ? carry_[i] : CARRY_NONE; }

    // The picture shown while there is no match.
    void draw_waiting(Gpu& gpu, int view_w, int view_h, float t, const char* title, const char* hint) {
        if (stadium.map.w == 0) { stadium.build(105.0f, 68.0f, plan_of(own_ground_, view_w / 2, view_h / 2)); stadium_dirty_ = true; ++stadium_builds_; }
        ambience = make_ambience(Daytime::Dusk, 0);
        turf_    = Turf::Good;
        sync(gpu);
        const int  z = clampv(camera.base_zoom, 2, 4), big = z + 1;
        const float vh = static_cast<float>(view_h) / static_cast<float>(z), vw = static_cast<float>(view_w) / static_cast<float>(z);
        const float sway = std::max(0.0f, std::min(90.0f, (static_cast<float>(stadium.map.w) - vw) * 0.5f));
        const Vec2  c{ sway * std::sin(t * 0.07f), static_cast<float>(stadium.boards_y) + vh * 0.10f };
        list_.clear();
        Painter p{ list_, view_w, view_h, z, iround(c.x * static_cast<float>(z)), iround(c.y * static_cast<float>(z)), false };
        draw_masts(p, false);
        // A lone player keeps the ball up in the meantime.
        const int gx = view_w / 2, gy = view_h / 2 + 14 * z;
        Kit k; k.shirt = tame(hex(0xF0B429)); k.trim = tame(hex(0x2A2430)); k.shorts = tame(hex(0x2A2430)); k.socks = k.shirt; k.contrast_sleeves = true;
        const uint64_t key = 0x57414954u;
        if (man_key_[0] != key) { gpu.update_palette(ROW_MEN, make_player_palette(k, { 2, 2, HS_MEDIUM, 0.0f }, ambience.grade)); man_key_[0] = key; }
        constexpr float period = 0.92f;
        const float u = t / period - std::floor(t / period), h = 27.0f * 4.0f * u * (1.0f - u);
        const bool  strike = u < 0.16f || u > 0.90f;
        const int   anim = strike ? A_PASS : A_IDLE, frame = strike ? 2 : static_cast<int>(t * 2.6f) % 4;
        const SpriteFrame& f = people.get(anim, frame, 1);
        p.at(props.shadow_man, gx - (props.shadow_man.w / 2) * big, gy - (props.shadow_man.h / 2) * big, big, ROW_PROPS, shade(ambience.shadow));
        p.at(props.shadow_ball[clampv(static_cast<int>(h / 9.0f), 0, 3)], gx + 5 * big, gy + 1 * big, big, ROW_PROPS, shade(ambience.shadow));
        p.at({ f.atlas_x, f.atlas_y, f.img.w, f.img.h }, gx + f.ox * big, gy + f.oy * big, big, ROW_MEN, 0xFFFFFFFFu);
        p.at(people.heads[HS_MEDIUM][0][1], gx + f.head_x * big, gy + f.head_y * big, big, ROW_MEN, 0xFFFFFFFFu);
        p.at(props.ball[1][static_cast<int>(t * 9.0f) % kBallPhases], gx + 6 * big, gy + (-6 - iround(h)) * big, big, ROW_PROPS, 0xFFFFFFFFu);

        const int w = std::max(text_width(title), text_width(hint)) + 28, x = view_w / 2 - w * z / 2, y = gy + 20 * z;
        p.fill(x - z, y, (w + 2) * z, 34 * z, rgba8(hex(0x15101A)));
        p.fill(x, y - z, w * z, 36 * z, rgba8(hex(0x15101A)));
        p.fill(x, y, w * z, 34 * z, rgba8(hex(0x2A2430)));
        p.fill(x, y, w * z, z, rgba8(hex(0x4B4254)));
        const int dots = static_cast<int>(t * 2.0f) % 4;
        std::string line(title);
        const int   tx = view_w / 2 - text_width((line + "...").c_str()) * z / 2;
        line.append(static_cast<size_t>(dots), '.');
        hud.text(p, line.c_str(), tx, y + 7 * z, z, rgba8(hex(0xF4ECD9)));
        hud.centered(p, hint, view_w / 2, y + 20 * z, z, rgba8(hex(0xB9A98F)));
        gpu.draw({ p.cam_x, p.cam_y, z, stadium.x0, stadium.y0 }, list_);
    }

private:
    static constexpr float kUphill = 0.52f;

    static uint32_t shade(float a) { return (static_cast<uint32_t>(to8(a)) << 24) | 0x00FFFFFFu; }
    uint32_t lit(float art_x, float art_y, float alpha = 1.0f) const { return rgba8(light_color(ambience, light_at(stadium, ambience, art_x, art_y)), alpha); }

    // ---- slow decisions ----------------------------------------------------------
    bool from_game() const { return options.in_game && extra && extra->has_ground; }

    void choose_stadium(float dt, const World& w, int view_w, int view_h) {
        // A new ground only when the same new facts have held for a while: live
        // telemetry has been seen to blink.
        if (!from_game()) {
            if ((w.context & FM3D_CTX_CROWD_VALID) && w.capacity >= 200u) { own_ground_ = ground_for(w.capacity, w.attendance); crowd_known_ = true; }
            own_ground_.home_primary = club_[0].shirt_raw >> 8; own_ground_.home_secondary = club_[0].trim_raw >> 8;
            own_ground_.away_primary = club_[1].shirt_raw >> 8; own_ground_.away_secondary = club_[1].trim_raw >> 8;
        }
        int z = camera.base_zoom; // paint as much of the neighbourhood as the widest picture shows
        const int hl = iround(w.length * 0.5f * kPxX), hw = iround(w.width * 0.5f * kPxY);
        while (z > 1 && !(view_w / z >= 2 * hl + 40 && view_h / z >= 2 * hw + 70)) --z;
        const Line home = from_game() ? pixel_text(extra->home_name) : Line(options.home), away = from_game() ? pixel_text(extra->away_name) : Line(options.away);
        const GroundPlan want = plan_of(ground(), view_w / z + 2, view_h / z + 2, home.c_str(), away.c_str());
        const bool same = stadium.map.w && std::fabs(stadium.length - w.length) < 0.3f && std::fabs(stadium.width - w.width) < 0.3f && stadium.plan == want;
        const bool sure = from_game() || (crowd_known_ && !options.in_game); // in the game HD 2D++ knows the ground and says so a moment later
        if (sure && guessed_) { guessed_ = false; stadium_doubt_ = 99.0f; }   // so far it was only a guess: build the right one at once
        stadium_doubt_ = same ? 0.0f : stadium_doubt_ + dt;
        if (stadium.map.w == 0 || stadium_doubt_ > (sure ? 1.5f : 100.5f)) { // the ground of the waiting screen is good enough until the facts are here
            guessed_ = !sure;
            stadium.build(w.length, w.width, want);
            stadium_dirty_ = true;
            stadium_doubt_ = 0.0f;
            seated_key_ = 0;
            chalk.forget();
            ++stadium_builds_;
        }
    }

    void choose_ambience(const World& w) {
        const Daytime t = daytime_of(w.hour, w.month, w.clock);
        if (t == ambience.time && w.weather == weather_ && ambience_known_) { turf_ = turf_of(w); return; }
        ambience       = make_ambience(t, w.weather);
        weather_       = w.weather;
        turf_          = turf_of(w);
        ambience_known_ = true;
    }
    static Turf turf_of(const World& w) {
        switch (w.turf) {
            case FM3D_PITCH_WORN:        return Turf::Worn;
            case FM3D_PITCH_MUDDY:       return Turf::Muddy;
            case FM3D_PITCH_WATERLOGGED: return Turf::Waterlogged;
            case FM3D_PITCH_FROZEN:      return Turf::Frozen;
            case FM3D_PITCH_SNOWY:       return Turf::Snowy;
            default:                     return Turf::Good;
        }
    }

    void learn_colors(float dt, const World& w) { // club colours for crowd, seats and scoreboard
        for (uint8_t side : { uint8_t{ 0 }, uint8_t{ 1 } }) {
            for (int i = 0; i < w.count; ++i) {
                const Man& m = w.men[i];
                if (m.side != side || m.keeper()) continue;
                Club& c = club_[side];
                const uint32_t second = second_of(m);
                if (m.kit_shirt == c.shirt_raw && second == c.trim_raw) { c.doubt = 0.0f; break; }
                c.doubt += dt;
                if (c.known && c.doubt < 1.0f) break;
                c = { m.kit_shirt, second, tame(from_contract(m.kit_shirt)), tame(from_contract(second)), 0.0f, true };
                break;
            }
        }
    }

    // The strip the game keeps for his side; nobody else's shirt is taken for it.
    const Px25Kit* strip_of(const Man& m) const {
        const bool known = options.in_game && extra && m.footballer() && !m.keeper() && extra->kits[m.side & 1].first == m.kit_shirt;
        return known ? &extra->kits[m.side & 1] : nullptr;
    }
    uint32_t second_of(const Man& m) const { // the telemetry's own second colour is the ring around FM's dots
        const Px25Kit* g = strip_of(m);
        return g && color_distance(from_contract(g->second), from_contract(g->first)) > 0.12f ? g->second : m.kit_trim;
    }
    Kit kit_of(const Man& m) const {
        Kit k;
        k.shirt  = tame(from_contract(m.kit_shirt));
        k.trim   = tame(from_contract(m.kit_trim));
        k.shorts = tame(from_contract(m.kit_shorts));
        k.socks  = tame(from_contract(m.kit_socks));
        k.number = tame(from_contract(m.kit_number));
        k.keeper = m.keeper();
        if (m.footballer() && !m.keeper()) k.pattern = m.side == 0 ? options.home_pattern : options.away_pattern;
        k.contrast_sleeves = k.pattern == KitPattern::Plain && color_distance(k.shirt, k.trim) > 0.35f;
        if (options.in_game && m.footballer()) {
            const Px25Kit* g = strip_of(m);
            k.strip = g && g->pattern < 34 ? g->pattern : 1;
            k.third = k.trim;
            if (g) {
                k.trim = tame(from_contract(g->second)); k.third = tame(from_contract(g->third));
                if (color_distance(k.trim, k.shirt) > 0.45f) k.shorts = k.trim; // FM keeps no shorts: the second colour is the likeliest
            }
            k.number = number_on(k);
        }
        static constexpr uint32_t kBoots[5] = { 0x2C2830, 0x2C2830, 0xE9E3D6, 0xC9553C, 0x3B5C86 };
        k.boots = hex(kBoots[mix32(m.uid) % 5u]);
        k.gloves = hex(0xF1EADB);
        return k;
    }

    void seat_actor(int i, const Man& m, const World& w) { // the same man keeps his animator even if his slot moves
        if (actors_[i].uid == m.uid && !m.snapped) return;
        if (!m.snapped)
            for (int j = 0; j < kMaxMen; ++j)
                if (j != i && actors_[j].uid == m.uid && (j >= w.count || w.men[j].uid != m.uid)) { std::swap(actors_[i], actors_[j]); return; }
        actors_[i].reset(m);
    }

    // ---- the ball ------------------------------------------------------------------
    // While a man has it, the ball belongs to his feet: it is touched when the
    // right boot reaches forward, rolls ahead and is caught up with. The telemetry
    // only decides where he runs. In flight the data has the ball to itself.
    void place_ball(float dt, const World& w) {
        ball.visible = w.ball.valid;
        if (!w.ball.valid) return;
        Vec3  want{ w.ball.x, w.ball.y, w.ball.z };
        float pull = 0.0f, rate = 14.0f;
        bool  striking = false;
        ball.holder = -1;
        for (int i = 0; i < w.count; ++i) {
            const Animator& a = actors_[i];
            const Man&      m = w.men[i];
            const float     d = std::hypot(w.ball.x - m.x, w.ball.y - m.y);
            const float     h = a.heading(), c = std::cos(h), s = std::sin(h);
            const float     tc = a.since_contact();
            if (tc > -0.14f && tc <= 0.0f) {
                // The swing. Where ball and boot will meet is known: the frame of the
                // strike shows the boot, the telemetry has both places. Spend the time
                // that is left on closing the difference, all of it, exactly then.
                const Touch&       hit = a.touch();
                const int          dir = a.out().dir, at = clip_frame(*a.clip(), a.clip()->contact + 0.001f);
                const uint8_t      fig = man_look_[i].build;
                const SpriteFrame& f   = people.get(a.clip()->anim, at, dir, fig);
                const float up   = std::max(0.0f, -people.get(a.clip()->anim, at, 0, fig).boot_r.y - 0.8f); // seen in profile, height is all there is
                const float dc   = std::cos(static_cast<float>(dir) * kPi / 4.0f), ds = std::sin(static_cast<float>(dir) * kPi / 4.0f);
                const Vec3  meet = { hit.man.x + (f.boot_r.x + dc * 3.0f) / kPxX, hit.man.y + (f.boot_r.y + up + 0.6f + ds * 1.8f) / kPxY, up / kPxZ };
                tied_ = tied_ + (meet - hit.ball - tied_) * clampv(dt / std::max(dt - tc, 1.0e-4f), 0.0f, 1.0f);
                ball.holder = i;
                striking    = true;
                break;
            }
            if (m.keeper() && (a.in_hands() || a.out().anim == A_GK_CATCH) && d < 3.0f) { // in his arms, wherever the game thinks it lies
                want = { m.x + c * 0.42f, m.y + s * 0.42f + 0.05f, 0.92f };
                pull = 1.0f; ball.holder = i;
                break;
            }
            if (a.out().anim == A_THROW && a.out().frame < 3 && d < 2.0f) { want = { m.x, m.y + 0.02f, 2.05f }; pull = 1.0f; ball.holder = i; break; }
            if (a.carrying() && !a.busy() && drama.restart.kind == Restart::None) {
                const float u = a.phase() - 0.5f - std::floor(a.phase() - 0.5f);        // 0 at the touch
                const float roll = (0.88f + (a.gait() == A_SPRINT ? 0.40f : 0.30f) * 4.0f * u * (1.0f - u));
                const float side = 0.10f * (1.0f - 2.0f * u);
                // Seen from the near side, a ball rolling away up the screen would seem to
                // hang at his hip. Keep it lower, and to the right when he runs straight up.
                const float up = s < 0.0f ? -s : 0.0f;
                want = { m.x + c * roll - s * side + 0.42f * up * up * (c < -0.38f ? -1.0f : 1.0f), m.y + s * roll * (s < 0.0f ? kUphill : 1.0f) + c * side, 0.0f };
                pull = clampv((2.1f - d) / 0.6f, 0.0f, 1.0f); rate = 20.0f; ball.holder = i;
                break;
            }
        }
        // The correction itself glides, so the ball never hops from one owner to the next.
        const Vec3 raw{ w.ball.x, w.ball.y, w.ball.z };
        if (!striking) tied_ = tied_ + ((want - raw) * pull - tied_) * (1.0f - std::exp(-dt * rate));
        const Vec3 now{ raw.x + tied_.x, raw.y + tied_.y, std::max(0.0f, raw.z + tied_.z) };

        const float dx = now.x - ball.x, dy = now.y - ball.y, moved = std::hypot(dx, dy);
        if (!w.cut && moved < 4.0f) {
            ball.roll += moved / 2.3f;
            ball.roll -= std::floor(ball.roll);
            if (moved > 0.012f) ball.dir = Animator::sector(std::atan2(dy, dx));
        }
        ball.x = now.x; ball.y = now.y; ball.z = now.z;

        // Inside the goal the net has the last word. How the ball came over the line decides
        // where it is afterwards: a shot over the bar comes down behind the net, not in it.
        const float line = w.length * 0.5f, over = std::fabs(ball.x) - line;
        const bool  mouth = std::fabs(ball.y) < GoalNet::kHalf + 0.05f, below = ball.z < GoalNet::kBar;
        if (w.cut) { was_in_net_ = false; last_over_ = -99.0f; }
        if (over <= 0.0f) { in_goal_ = false; if (over < -1.0f) was_in_net_ = false; }
        else if (last_over_ <= 0.0f) in_goal_ = mouth && below && over < GoalNet::depth_at(ball.z) + 0.9f; // FM lets it roll 2.65 m
        last_over_ = over;
        if (in_goal_) {
            GoalNet&    n = net_[ball.x > 0.0f];
            const float depth = GoalNet::depth_at(ball.z) - 0.14f;
            const float limit = depth + std::max(0.0f, n.bulge(ball.y, ball.z)) * 0.8f;
            if (over > depth - 0.18f && !was_in_net_) { n.strike(ball.y, ball.z, std::hypot(w.ball.vx, w.ball.vy, w.ball.vz)); was_in_net_ = true; }
            if (over > limit) ball.x = std::copysign(line + limit, ball.x);
            ball.y = clampv(ball.y, -GoalNet::kHalf + 0.12f, GoalNet::kHalf - 0.12f);
            ball.z = std::min(ball.z, GoalNet::kBar - 0.12f);
        } else if (over > 0.0f && mouth && below && over < GoalNet::depth_at(ball.z) + 0.16f) {
            ball.x = std::copysign(line + GoalNet::depth_at(ball.z) + 0.16f, ball.x); // it runs down the outside of the net
        }
        ball.over_net = !in_goal_ && GoalNet::above_or_behind(std::fabs(ball.x) - line, ball.y, ball.z);
    }

    // FM slides its keepers sideways and never says that one of them dives. The ball
    // tells: a shot that will pass him out of reach, or a dash across the goal toward it.
    static void urge_keepers(World& w) {
        if (!w.ball.valid) return;
        for (int i = 0; i < w.count; ++i) {
            Man& m = w.men[i];
            const float s = m.x < 0.0f ? -1.0f : 1.0f, line = w.length * 0.5f;
            if (!m.keeper() || line - std::fabs(m.x) > 11.0f || w.ball.owner == i) continue;
            const float toward = w.ball.vx * s, ahead = (m.x - w.ball.x) * s;
            if (toward > 7.0f && ahead > -0.4f && ahead < 14.0f) {
                const float t = std::max(ahead, 0.0f) / toward, y = w.ball.y + w.ball.vy * t, d = std::fabs(y - m.y);
                if (t < 0.32f && d > 0.35f && d < 3.8f && std::fabs(y) < GoalNet::kHalf + 1.0f) m.hint = FM3D_ANIM_GK_DIVE;
            }
            const float dx = w.ball.x - m.x, dy = w.ball.y - m.y;
            if (line - std::fabs(m.x) < 5.0f && std::fabs(m.vy) > 3.8f && m.vy * dy > 0.0f && dx * dx + dy * dy < 7.5f && std::hypot(w.ball.vx, w.ball.vy) > 5.0f) m.hint = FM3D_ANIM_GK_DIVE;
        }
    }

    // A save the game speaks of: the keeper nearest to the ball goes for it at that moment. And when
    // the game says that he did not move, he does not.
    void heed_saves(World& w) {
        if (drama.save_in < 0.0f && !drama.rooted) return;
        for (int i = 0; i < w.count; ++i) {
            Man& m = w.men[i];
            if (!m.keeper() || !m.footballer() || m.x * w.ball.x <= 0.0f || w.length * 0.5f - std::fabs(m.x) > 14.0f) continue;
            if (drama.rooted) { if (m.hint == FM3D_ANIM_GK_DIVE) m.hint = FM3D_ANIM_IDLE; continue; }
            const float dx = w.ball.x - m.x, dy = w.ball.y - m.y;
            if (drama.save_in < 0.14f && std::hypot(dx, dy) < 9.0f && std::fabs(w.ball.vx) > 5.0f && (std::fabs(dy) > 0.45f || drama.save_high)) m.hint = FM3D_ANIM_GK_DIVE;
        }
    }

    void watch_goals(float dt, const World& w) {
        net_[0].advance(dt);
        net_[1].advance(dt);
        goal_age_ = std::min(goal_age_ + dt, 99.0f);
        const uint32_t ev = w.events & (FM3D_EV_GOAL_HOME | FM3D_EV_GOAL_AWAY);
        int side = -1;
        if (w.score_valid) { // the score is the truth: a disallowed goal never shows the banner
            if (had_score_ && !w.cut) {
                if (w.score_home == home_ + 1 && w.score_away == away_) side = 0;
                if (w.score_away == away_ + 1 && w.score_home == home_) side = 1;
            }
            home_ = w.score_home; away_ = w.score_away; had_score_ = true;
        } else if (ev && !events_) side = (ev & FM3D_EV_GOAL_HOME) ? 0 : 1;
        events_ = ev;
        // Whoever of the attacking side touched it last gets the credit.
        if (w.next_touch.time > 0.0 && w.next_touch.time - w.time < 0.10) if (const Man* m = w.find(w.next_touch.uid)) if (m->footballer()) last_touch_[m->side] = m->uid;
        if (side >= 0) { goal_age_ = 0.0f; goal_side_ = side; scorer_ = last_touch_[side]; }

        feel(dt, w);
    }

    // What either side's people feel. The nearer the ball to a goal, the higher the flags of
    // those who attack it; a goal lifts one half of the ground and silences the other.
    void feel(float dt, const World& w) {
        for (int i = 0; i < w.count; ++i) if (w.men[i].keeper() && w.men[i].footballer()) defends_[w.men[i].x > 0.0f] = w.men[i].side;
        const int   g = w.ball.x > 0.0f, attackers = defends_[g] ^ 1;
        const float near_goal = w.ball.valid ? sat((std::fabs(w.ball.x) - w.length * 0.5f + 26.0f) / 16.0f) : 0.0f;
        const float shot = w.ball.valid && std::fabs(w.ball.x) > w.length * 0.5f - 26.0f && w.ball.vx * w.ball.x > 0.0f && std::fabs(w.ball.vx) > 12.0f ? 0.22f : 0.0f;
        for (int side = 0; side < 2; ++side) {
            float want = 0.045f + (side == attackers ? 0.34f * near_goal + shot : 0.09f * near_goal);
            if (drama.restart.kind == Restart::Penalty) want = side == attackers ? 0.62f : 0.34f;
            if (goal_age_ < 6.5f) want = side == goal_side_ ? 0.96f : 0.02f;
            mood_[side] += (want - mood_[side]) * (1.0f - std::exp(-dt * (want > mood_[side] ? 5.0f : 0.8f)));
            waving_[side] += dt * (0.42f + 0.85f * mood_[side]);
        }
    }

    // ---- uploads ---------------------------------------------------------------------
    void sync(Gpu& gpu) {
        const uint64_t look = static_cast<uint64_t>(ambience.time) | (static_cast<uint64_t>(ambience.rain) << 4) | (static_cast<uint64_t>(ambience.flakes) << 8) |
                              (static_cast<uint64_t>(ambience.hail) << 12) | (ambience.fog ? 1ull << 16 : 0ull) | (static_cast<uint64_t>(turf_) << 20);
        uint64_t ground_id = (look << 32) ^ 0x1ull; // everything after the attendance decides about colours
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&ground());
        for (size_t i = offsetof(Px25Ground, tier); i < sizeof(Px25Ground); ++i) ground_id = (ground_id ^ b[i]) * 1099511628211ull;
        ground_id |= 1u;
        const uint64_t light  = static_cast<uint64_t>(ambience.night) * 2u + static_cast<uint64_t>(ambience.snow) + 5u;
        if (stadium_dirty_ || light != light_key_) { gpu.upload_ground(stadium.map, bake_light(stadium, ambience)); light_key_ = light; stadium_dirty_ = false; }
        if (ground_id != ground_key_) {
            auto colors = ground_colors(turf_, hex(ground().home_primary), ambience.snow);
            dress_ground(colors, ground(), ambience.snow || turf_ == Turf::Snowy);
            if (ambience.night) { colors[BG_LAMP] = hex(0xFFF6D6); colors[BG_LAMP_D] = hex(0xC9B98E); colors[BG_EXIT] = hex(0x6FCB92); colors[BG_WINDOW] = hex(0xD9BE7C); }
            gpu.upload_ground_palette(bake_ground_palette(colors, ambience));
            gpu.update_palette(ROW_PROPS, make_props_palette(ambience.grade, ambience.snow || turf_ == Turf::Snowy, ambience.night));
            ground_key_ = ground_id;
        }
        const uint64_t crowd = (look << 24) ^ (static_cast<uint64_t>(club_[0].shirt_raw) << 13) ^ club_[0].trim_raw ^ (static_cast<uint64_t>(club_[1].shirt_raw) << 27) ^ club_[1].trim_raw ^ 0x9E37ull;
        if (crowd != crowd_key_) {
            Kit h, a;
            h.shirt = club_[0].shirt; h.trim = club_[0].trim; a.shirt = club_[1].shirt; a.trim = club_[1].trim;
            for (int i = 0; i < kFanPalettes; ++i) gpu.update_palette(ROW_FANS + i, make_fan_palette(i, h, a, ambience.grade));
            gpu.update_palette(ROW_CLOTH, make_cloth_palette(h, ambience.grade));
            gpu.update_palette(ROW_CLOTH + 1, make_cloth_palette(a, ambience.grade));
            for (int i = 0; i < 4; ++i) gpu.update_palette(ROW_STEWARD + i, make_steward_palette(i, ambience.grade));
            dress_coaches(gpu);
            crowd_key_ = crowd;
        }
        for (int i = 0; i < world_.count; ++i) {
            const Man& m = world_.men[i];
            uint64_t   key = look * 0x9E3779B97F4A7C15ull;
            for (uint32_t v : { m.uid, m.kit_shirt, m.kit_trim, m.kit_shorts, m.kit_socks, m.kit_number, static_cast<uint32_t>(m.role & FM3D_ROLE_GK), m.nation, static_cast<uint32_t>(m.cm) << 8 | m.kg }) key = (key ^ v) * 0x100000001B3ull;
            if (const Px25Kit* g = strip_of(m)) for (uint32_t v : { g->second, g->third, static_cast<uint32_t>(g->pattern) + 1u }) key = (key ^ v) * 0x100000001B3ull;
            key |= 1u;
            if (key == man_key_[i]) continue;
            man_key_[i]  = key;
            ++looks_made_; // once per man, and again when another one comes on
            man_look_[i] = options.cast ? demo_look(i) : look_of({ m.uid, m.nation, m.nation2, m.footballer() ? m.cm : 0, m.footballer() ? m.kg : 0, m.keeper() }, traits.size() ? &traits : nullptr, &looks);
            gpu.update_palette(ROW_MEN + i, make_player_palette(kit_of(m), man_look_[i], ambience.grade));
        }
        if (!options.in_game || !extra) return;
        const uint64_t clubs = (static_cast<uint64_t>(extra->ground.home_primary) << 32) ^ extra->ground.away_primary ^ 0x5ull;
        if (clubs != chalk_key_) { gpu.update_palette(ROW_CHALK, chalk_palette(extra->ground.home_primary, extra->ground.away_primary)); chalk_key_ = clubs; }
        int slot = 0;
        for (uint32_t i = 0; i < extra->people_count && slot < kSubs; ++i) { // the bench
            const Px25Person& s = extra->people[i];
            if (s.kind != PX25_SUBSTITUTE) continue;
            const int ix = slot++;
            uint64_t  key = look * 0x9E3779B97F4A7C15ull;
            for (uint32_t v : { s.uid, s.nation, s.shirt, s.trim }) key = (key ^ v) * 0x100000001B3ull;
            key |= 1u;
            if (key == sub_key_[ix]) continue;
            sub_key_[ix]  = key;
            sub_look_[ix] = look_of({ s.uid, s.nation, s.nation2, 0, 0, false }, traits.size() ? &traits : nullptr, &looks);
            Kit k;
            k.shirt = mix(tame(from_contract(s.shirt)), hex(0x7D7573), 0.18f); k.trim = mix(tame(from_contract(s.trim)), hex(0x7D7573), 0.18f); k.shorts = k.shirt; k.socks = k.shirt;
            Palette p = make_player_palette(k, sub_look_[ix], ambience.grade);
            if (sub_look_[ix].hair_style == HS_BALD) { p[IX_HAIR_L] = p[IX_SKIN_L]; p[IX_HAIR] = p[IX_SKIN]; p[IX_HAIR_D] = p[IX_SKIN_D]; } // the figures on the bench always have a crown of hair
            gpu.update_palette(ROW_BENCH + ix, p);
        }
    }

    // ---- layers -----------------------------------------------------------------------
    // Who sits where. HD 2D++'s rule: ten steps of attendance, fuller towards the middle and
    // the front, the visitors in their own sector with an empty strip beside them.
    void take_seats() {
        const Px25Ground& g = ground();
        const uint64_t key = (static_cast<uint64_t>(stadium_builds_) << 40) ^ (static_cast<uint64_t>(g.fill) << 8 | 1u);
        if (key == seated_key_) return;
        seated_key_ = key;
        seat_row_.assign(stadium.seats.size(), 0xFF);
        carry_.assign(stadium.seats.size(), CARRY_NONE);
        for (size_t i = 0; i < stadium.seats.size(); ++i) {
            const Seat&    s  = stadium.seats[i];
            const uint32_t id = seat_id(i);
            const float along = s.block == 0 ? span(s.x, stadium.far_l, stadium.far_r) : (s.block == 1 ? span(s.x, stadium.near_l, stadium.near_r) : span(s.y, stadium.side_t, stadium.side_b));
            const bool  guest = is_guest(s);
            const float base = std::min(0.24f + 0.070f * static_cast<float>(g.fill), 0.94f);
            const float cluster = guest ? 1.18f : 1.16f - 0.32f * std::fabs(along - 0.5f) * 2.0f, decay = std::max(1.0f - static_cast<float>(s.row) * 0.028f, 0.65f);
            if (hash01(id) > std::min(base * cluster * decay, 0.96f)) continue;
            const uint32_t tone = (id >> 8) % 100u, pick = id >> 16;
            const bool     first = tone < (guest ? 62u : 46u), other = !first && tone < (guest ? 80u : 66u);
            if (!first && !other) { seat_row_[i] = static_cast<uint8_t>(40u + pick % 24u); continue; } // everyday clothes
            const uint32_t n = pick % (guest ? 4u : 6u) * 4u + (other ? 3u : pick / 7u % 3u); // every fourth palette leads with the second colour
            seat_row_[i] = static_cast<uint8_t>((guest ? 24u : 0u) + n);
            carry_[i]    = carried(id, s.block, s.row, guest);
        }
    }
    static uint32_t seat_id(size_t i) { return mix32(static_cast<uint32_t>(i) * 31u + 7u); }
    bool is_guest(const Seat& s) const { return s.block == 0 ? s.x >= stadium.guest_x : (s.block == 3 && s.y <= stadium.guest_y); }
    static float span(int v, int a, int b) { return b > a ? static_cast<float>(v - a) / static_cast<float>(b - a) : 0.5f; }

    // A flag swings from side to side, its cloth trails behind; the louder the terrace, the wider and faster.
    template <size_t L, size_t W> void wave_flag(Painter& p, const AtlasRect (&set)[L][W], uint32_t id, int side, float x, float y, uint32_t tint) {
        const float m = mood_[side], swing = (0.42f + 0.62f * m), turn = waving_[side] * (0.85f + 0.3f * hash01(id ^ 5u)) * kTau * 0.5f + hash01(id ^ 9u) * kTau;
        const float to = std::sin(turn) * swing, going = std::cos(turn);
        const bool  flip = going < 0.0f;                                     // the cloth trails: drawn for a pole that moves to the right
        const int   middle = static_cast<int>(L) / 2, lean = clampv(iround(to * static_cast<float>(middle) * 1.15f), -middle, middle);
        const int   frame = static_cast<int>(waving_[side] * 7.0f + static_cast<float>(id % 13u)) % static_cast<int>(W);
        const AtlasRect& r = set[static_cast<size_t>(middle + (flip ? -lean : lean))][static_cast<size_t>(frame)];
        p.world(r, x, y, -r.w / 2, -r.h + 1, static_cast<uint16_t>(ROW_CLOTH + side), tint, flip);
    }

    void draw_crowd(Painter& p, bool nearest) {
        take_seats();
        const float wave = goal_age_ > 1.1f && goal_age_ < 7.0f ? static_cast<float>(stadium.x0) - 60.0f + (goal_age_ - 1.1f) * 400.0f : -1.0e6f;
        big_flags_.clear();
        for (size_t i = 0; i < stadium.seats.size(); ++i) {
            const Seat& s = stadium.seats[i];
            if ((s.block == 1) != nearest || seat_row_[i] == 0xFF) continue;
            const int sx = p.dev_x(static_cast<float>(s.x)), sy = p.dev_y(static_cast<float>(s.y)), room = 40 * p.zoom;
            if (sx < -room || sy < -room || sx > p.view_w + room || sy > p.view_h + 60 * p.zoom) continue;
            const uint32_t id = seat_id(i);
            const int  row = seat_row_[i], side = is_guest(s) ? 1 : 0, view = s.view == 2 ? 0 : (s.view == 6 ? 1 : 2);
            const Carry c = carry_[i];
            const bool up = c != CARRY_NONE && raised(id, c, clock_, mood_[side]);
            FanFrame   f = fan_frame(id, clock_, mood_[side], static_cast<float>(s.x), side == goal_side_ ? wave : -1.0e6f);
            if (up) f.pose = c == CARRY_SCARF ? 2 : (view == 2 ? 1 : (f.pose == 2 ? 2 : 1));
            const uint32_t tint = lit(static_cast<float>(s.x), static_cast<float>(s.y));
            const int  jx = static_cast<int>((id >> 9) % 3u) - 1;
            p.world(fans.fan[view][f.pose][(id >> 5) % 11u < 6u ? 0 : ((id >> 5) % 11u < 9u ? 1 : 2)], s.x, s.y, -kFanW / 2 + jx, -kFanH - f.lift, static_cast<uint16_t>(ROW_FANS + row), tint, s.view == 4);
            if (!up) continue;
            if (c == CARRY_FLAG) big_flags_.push_back(static_cast<uint32_t>(i));
            else if (c == CARRY_PENNANT) wave_flag(p, fans.pennant[id >> 20 & 1u], id, side, static_cast<float>(s.x + jx + 4), static_cast<float>(s.y - 8 - f.lift), tint);
            else { const float beat = waving_[side] * 2.4f + hash01(id ^ 3u) * 3.0f; p.world(fans.scarf[static_cast<int>(beat) % kScarfFrames], s.x, s.y, -9 + jx, -kFanH - f.lift - 5, static_cast<uint16_t>(ROW_CLOTH + side), tint); }
        }
        // The large flags fly over everybody's head.
        for (const uint32_t i : big_flags_) {
            const Seat& s = stadium.seats[i];
            const uint32_t id = seat_id(i);
            wave_flag(p, fans.flag[(id >> 21) % static_cast<uint32_t>(kFlagDesigns)], id, is_guest(s) ? 1 : 0, static_cast<float>(s.x), static_cast<float>(s.y - 9), lit(static_cast<float>(s.x), static_cast<float>(s.y)));
        }
        if (nearest) return;
        for (const Seat& s : stadium.stewards) {
            const bool turned = static_cast<int>(clock_ * 0.23f + hash01(s.row * 77u) * 9.0f) % 4 == 0; // most of the time he watches the visitors
            p.world(fans.fan[s.view == 2 ? 2 : (turned ? 0 : 1)][0][0], s.x, s.y, -kFanW / 2, -kFanH, static_cast<uint16_t>(ROW_STEWARD + s.row % 4), lit(static_cast<float>(s.x), static_cast<float>(s.y)), false);
        }
        draw_bench(p);
    }

    // The men who really sit there today, each with his own hair and shirt.
    // More than nine a side sit in two rows, those behind a step higher and between the
    // shoulders in front; however many the game names, the rows only move closer.
    void draw_bench(Painter& p) {
        struct Sub { uint32_t id; int side; uint16_t row; bool long_hair; } subs[kSubs];
        int count[2] = { 0, 0 }, n = 0;
        if (from_game()) {
            for (uint32_t i = 0; i < extra->people_count && n < kSubs; ++i) {
                const Px25Person& q = extra->people[i];
                if (q.kind != PX25_SUBSTITUTE) continue;
                const Look& l = sub_look_[n];
                subs[n] = { mix32(q.uid), q.side & 1, static_cast<uint16_t>(ROW_BENCH + n), l.hair_style == HS_LONG || l.hair_style == HS_MEDIUM || l.hair_style == HS_DREADS || l.hair_style == HS_AFRO };
                ++count[q.side & 1]; ++n;
            }
        } else for (int i = 0; i < 14; ++i) { // nobody has told their names: training tops
            const uint32_t id = 777u + static_cast<uint32_t>(i) * 13u;
            subs[n++] = { id, i / 7, static_cast<uint16_t>(ROW_FANS + (i / 7 ? 24 : 0) + static_cast<int>(id % 3u)), id % 5u >= 3u };
            ++count[i / 7];
        }
        for (int row = 1; row >= 0; --row) for (int i = 0, seen[2] = { 0, 0 }; i < n; ++i) {
            const Sub& q = subs[i];
            const int  k = seen[q.side]++, first = count[q.side] > 9 ? (count[q.side] + 1) / 2 : count[q.side];
            if ((k < first) != (row == 0)) continue;
            const float room = static_cast<float>(Stadium::kShelterW - 24), step = first > 1 ? room / static_cast<float>(first - 1) : 0.0f;
            const float x = static_cast<float>((q.side ? Stadium::kShelterIn : -Stadium::kShelterIn - Stadium::kShelterW) + 12) + (first > 1 ? 0.0f : room * 0.5f)
                          + (row ? (static_cast<float>(k - first) + 0.5f) * room / static_cast<float>(count[q.side] - first) : static_cast<float>(k) * step);
            const float y = static_cast<float>(-stadium.hw - stadium.margin_far - 2 - row * 7);
            const FanFrame f = fan_frame(q.id, clock_, goal_age_ < 60.0f ? mood_[q.side] : 0.02f, 1.0e5f, -1.0e6f);
            p.world(fans.fan[0][f.pose][q.long_hair ? 1 : 0], x, y, -kFanW / 2, -kFanH - f.lift, q.row, lit(x, y));
        }
    }

    // ---- what HD 2D++ writes on the grass --------------------------------------------
    void draw_chalk(Gpu& gpu, Painter& p) {
        if (!options.in_game || !extra) return;
        if (chalk.paint(*extra, stadium) && !chalk.empty()) gpu.update_atlas(chalk.place.x, chalk.place.y, chalk.image());
        if (chalk.empty()) return;
        const AtlasRect r{ chalk.place.x, chalk.place.y, chalk.image().w, chalk.image().h };
        p.world(r, 0.0f, 0.0f, -r.w / 2, -r.h / 2, ROW_CHALK, 0xFFFFFFFFu);
    }

    // The name of the man with the ball, as the game's own pitch shows it. He keeps
    // it for a moment after the pass; in a scrum it does not flicker.
    void follow_holder(float dt, const World& w) {
        const uint32_t now = ball.holder >= 0 && ball.holder < w.count && w.men[ball.holder].footballer() ? w.men[ball.holder].uid : 0u;
        if (now && now == tag_uid_) { tag_left_ = 0.9f; tag_new_ = 0.0f; return; }
        tag_left_ -= dt;
        if (!now) { tag_new_ = 0.0f; return; }
        tag_new_ = now == tag_next_ ? tag_new_ + dt : 0.0f;
        tag_next_ = now;
        if (tag_new_ > 0.12f || tag_left_ <= 0.0f) { tag_uid_ = now; tag_left_ = 0.9f; tag_new_ = 0.0f; }
    }
    Line name_of(const Man& m) const {
        if (extra) for (uint32_t i = 0; i < extra->names_count; ++i) if (extra->names[i].uid == m.uid && extra->names[i].name[0]) return pixel_text(extra->names[i].name, 26);
        return std::strchr(m.name, '?') ? Line() : pixel_text(m.name);
    }
    void draw_tag(Painter& p, int z) {
        const Man* m = tag_left_ > 0.0f && tag_uid_ ? world_.find(tag_uid_) : nullptr;
        if (!m) return;
        Line t = name_of(*m);
        if (m->number) t = decimal(m->number) + (t.empty() ? "" : " ") + t;
        const Vec2 g = to_art(m->x, m->y);
        const int  x = p.dev_x(g.x), y = p.dev_y(g.y) + 4 * p.zoom, w = text_width(t.c_str()) * z;
        const uint32_t a = static_cast<uint32_t>(clampv(tag_left_ / 0.25f, 0.0f, 1.0f) * 255.0f) << 24;
        for (int i : { -1, 1 }) { hud.text(p, t.c_str(), x - w / 2 + i * z, y, z, a | 0x261C21u, false); hud.text(p, t.c_str(), x - w / 2, y + i * z, z, a | 0x261C21u, false); }
        hud.text(p, t.c_str(), x - w / 2, y, z, a | 0xE0F0F6u, false);
    }

    void draw_shadows(Painter& p) {
        if (!options.shadows) return;
        for (int i = 0; i < world_.count; ++i) {
            const Man&     m = world_.men[i];
            const AnimOut& o = actors_[i].out();
            const Vec2     g = to_art(m.x, m.y);
            const bool     lying = o.anim == A_SLIDE || ((o.anim == A_GK_DIVE_L || o.anim == A_GK_DIVE_R) && o.frame > 0);
            const float    a = ambience.shadow * (0.55f + 0.45f * light_at(stadium, ambience, g.x, g.y));
            if (ambience.night && !lying) // four masts, four soft shadows: the nearer the lamps, the deeper
                for (int k = 0; k < 4; ++k) {
                    const bool  from_right = (k & 1) != 0, from_below = (k & 2) != 0;
                    const float dx = (g.x - (from_right ? 1.0f : -1.0f) * static_cast<float>(stadium.hl) * 1.15f) / static_cast<float>(stadium.hl), dy = (g.y - (from_below ? 1.0f : -1.0f) * static_cast<float>(stadium.hw) * 1.4f) / static_cast<float>(stadium.hw);
                    const float near_ = std::exp(-0.30f * (dx * dx + dy * dy));
                    const AtlasRect& c = props.shadow_cast[from_below];
                    p.world(c, g.x, g.y, from_right ? -c.w : 0, from_below ? -c.h + 1 : 0, ROW_PROPS, shade(a * (0.24f + 0.62f * near_)), from_right);
                }
            const AtlasRect& r = lying ? props.shadow_long : props.shadow_man;
            const Vec2       off = lying ? body_shift(o, man_look_[i].build) : Vec2{};
            p.world(r, g.x + off.x, g.y + off.y, -r.w / 2, -r.h / 2, ROW_PROPS, shade(a * (o.lift > 2.0f ? 0.8f : 1.0f)));
        }
        if (ball.visible) { // straight below the ball, a little smaller the higher it flies
            const Vec2       g = to_art(ball.x, ball.y);
            const AtlasRect& r = props.shadow_ball[clampv(static_cast<int>(ball.z / 1.7f), 0, 3)];
            // In the air it is the shadow that tells where the ball is: it gets firmer, not fainter.
            p.world(r, g.x, g.y, -r.w / 2, -r.h / 2, ROW_PROPS, shade(ball.z > 0.9f ? std::max(0.52f, ambience.shadow * 1.5f) : ambience.shadow * 1.15f));
        }
    }
    // A lying man is longer than he is wide: centre the shadow under the body.
    Vec2 body_shift(const AnimOut& o, int build) const {
        const SpriteFrame& f = people.get(o.anim, o.frame, o.dir, build);
        return { static_cast<float>(f.ox) + static_cast<float>(f.img.w) * 0.5f, 0.0f };
    }

    void draw_man(Painter& p, int i) {
        const Man&         m = world_.men[i];
        const AnimOut&     o = actors_[i].out();
        const SpriteFrame& f = people.get(o.anim, o.frame, o.dir, man_look_[i].build);
        const Vec2         g = to_art(m.x, m.y);
        const int          up = iround(o.lift);
        const uint16_t     row = static_cast<uint16_t>(ROW_MEN + i);
        const uint32_t     tint = lit(g.x, g.y);
        p.world({ f.atlas_x, f.atlas_y, f.img.w, f.img.h }, g.x, g.y, f.ox, f.oy - up, row, tint);
        if (f.back_visible && m.number > 0 && m.number < 100 && o.anim <= A_VOLLEY) { // the number on his back
            const int bx = iround(f.back.x), by = iround(f.back.y) - up - 2;
            if (m.number < 10) p.world(props.digits[m.number], g.x, g.y, bx - 1, by, row, tint);
            else {
                p.world(props.digits[m.number / 10], g.x, g.y, bx - 3 - (m.number / 10 == 1 ? 0 : 0), by, row, tint);
                p.world(props.digits[m.number % 10], g.x, g.y, bx + 1, by, row, tint);
            }
        }
        p.world(people.head(man_look_[i], o.dir), g.x, g.y, f.head_x, f.head_y - up + o.droop, row, tint);
        const int hx = iround(f.hand_r.x), hy = iround(f.hand_r.y) - up; // what he holds in his right hand
        if (m.side == FM3D_SIDE_LINESMAN) {
            const int pose = m.act == ACT_FLAG_UP && m.act_t > 0.13f ? 1 : (m.act == ACT_FLAG_OUT ? 2 : 0), frame = static_cast<int>(clock_ * (pose ? 9.0f : 5.0f + std::hypot(m.vx, m.vy))) & 3;
            const bool left = pose == 2 ? std::cos(m.aim) < 0.0f : std::cos(static_cast<float>(o.dir) * kPi / 4.0f) < -0.1f;
            p.world(props.penny[pose][frame], g.x, g.y, hx - (left ? kPennyW - 1 - kPennyX : kPennyX), hy - kPennyY, ROW_PROPS, tint, left);
        }
        if (m.act == ACT_CARD && drama.card_up()) p.world(props.card[drama.card_red()], g.x, g.y, hx - 3, hy - 8, ROW_PROPS, 0xFFFFFFFFu);
        if (m.side == kSideMedic && f.back_visible) { // a white cross on the back
            const int bx = p.dev_x(g.x) + iround(f.back.x) * p.zoom, by = p.dev_y(g.y) + (iround(f.back.y) - up) * p.zoom;
            p.fill(bx - p.zoom, by - 2 * p.zoom, 3 * p.zoom, 5 * p.zoom, 0xFFF0F4F6u); p.fill(bx - 2 * p.zoom, by - p.zoom, 5 * p.zoom, 3 * p.zoom, 0xFFF0F4F6u);
        }
        if (m.role & (FM3D_ROLE_YELLOW | FM3D_ROLE_RED)) { // a booked man carries his card
            const int bx = p.dev_x(g.x) + 6 * p.zoom, by = p.dev_y(g.y) + (f.crown - up - 5) * p.zoom;
            p.fill(bx - p.zoom, by - p.zoom, 5 * p.zoom, 6 * p.zoom, rgba8(hex(kOutlineHex)));
            p.fill(bx, by, 3 * p.zoom, 4 * p.zoom, rgba8((m.role & FM3D_ROLE_RED) ? hex(0xD0392F) : hex(0xF2C230)));
        }
    }

    void draw_world(Gpu& gpu, Painter& p) {
        struct Item { float y; int kind, index; }; // 0 man, 1 ball, 2 flag, 3 goal, 4 manager, 5 turf in the air
        Item items[kMaxMen + 18 + TurfFx::kBursts];
        coaches_y_ = static_cast<float>(-stadium.hw - 12);
        int  n = 0;
        const float line = world_.length * 0.5f;
        for (int i = 0; i < world_.count; ++i) items[n++] = { GoalNet::depth_key(world_.men[i].y, GoalNet::above_or_behind(std::fabs(world_.men[i].x) - line, world_.men[i].y, 0.0f)), 0, i };
        if (ball.visible) items[n++] = { ball.over_net ? GoalNet::depth_key(ball.y, true) + 0.01f : std::min(ball.y * kPxY + 0.6f, std::fabs(ball.y) < GoalNet::kHalf ? GoalNet::kNearKey - 0.05f : 1.0e6f), 1, 0 };
        const float hw = static_cast<float>(stadium.hw);
        for (int c = 0; c < 4; ++c) items[n++] = { (c & 2) ? hw : -hw, 2, c };
        for (int c = 0; c < 2; ++c) items[n++] = { coaches_y_, 4, c };
        for (int k = 0; k < TurfFx::kBursts; ++k) if (fx.flying(k, clock_)) items[n++] = { fx.place(k), 5, k };
        for (int g = 0; options.goals && g < 2; ++g) {
            draw_net(gpu, g);
            items[n++] = { GoalNet::kFarKey, 3, g * 2 };
            items[n++] = { GoalNet::kNearKey, 3, g * 2 + 1 };
        }
        std::sort(items, items + n, [](const Item& a, const Item& b) { return a.y != b.y ? a.y < b.y : a.kind < b.kind; });
        for (int k = 0; k < n; ++k) {
            const Item& it = items[k];
            if (it.kind == 0) draw_man(p, it.index);
            else if (it.kind == 4) draw_coach(p, it.index);
            else if (it.kind == 5) fx.draw_burst(it.index, p, props, clock_, [this](float x, float y) { return lit(x, y); });
            else if (it.kind == 1) {
                const Vec2 g = to_art(ball.x, ball.y);
                const Vec2 a = to_art(ball.x, ball.y, ball.z);
                p.world(props.ball[ball.dir][static_cast<int>(ball.roll * static_cast<float>(kBallPhases)) % kBallPhases], a.x, a.y, -kBallCell / 2, -kBallCell + 2, ROW_PROPS, lit(g.x, g.y));
            } else if (it.kind == 2) {
                const float x = (it.index & 1 ? 1.0f : -1.0f) * static_cast<float>(stadium.hl);
                const int   f = static_cast<int>(clock_ * (5.0f + 3.0f * static_cast<float>(world_.wind)) + static_cast<float>(it.index) * 2.3f) % kFlagFrames;
                p.world(props.shadow_ball[2], x + 3.0f, it.y + 0.0f, -2, -1, ROW_PROPS, shade(ambience.shadow));
                p.world(props.flag[std::cos(world_.wind_dir) >= 0.0f][f], x, it.y, -6, -23, ROW_PROPS, lit(x, it.y));
            } else {
                const int  g = it.index >> 1, layer = it.index & 1;
                if (!(options.goals & (1 << layer))) continue;
                const float x = (g ? 1.0f : -1.0f) * static_cast<float>(stadium.hl);
                p.world(props.goal[g][layer], x, 0.0f, GoalNet::offset_x(g == 0), GoalNet::offset_y(), ROW_PROPS, lit(x, 0.0f));
            }
        }
    }

    void draw_net(Gpu& gpu, int g) { // redrawn only while it moves
        const bool moving = net_[g].moving();
        if (!moving && net_drawn_[g]) return;
        net_[g].draw(g == 0, net_back_, net_front_);
        gpu.update_atlas(props.goal[g][0].x, props.goal[g][0].y, net_back_);
        gpu.update_atlas(props.goal[g][1].x, props.goal[g][1].y, net_front_);
        net_drawn_[g] = !moving;
    }

    // Light that hangs in the evening air, thicker when it rains or when there is fog.
    void draw_beams(Painter& p) {
        if (!ambience.night) return;
        const uint32_t tint = shade(ambience.rain || ambience.fog || ambience.flakes ? 1.0f : 0.72f);
        for (int i = 0; i < std::min(stadium.masts, 2); ++i) {
            const AtlasRect& r = props.beam;
            const bool right = stadium.mast_x[i] > 0.0f;
            p.world(r, stadium.mast_x[i], stadium.mast_y[i], right ? -r.w - 8 : 8, -props.mast.h + 12, ROW_PROPS, tint, right);
        }
    }

    // ---- turf in the air and marks on the ground -------------------------------------------
    Soil soil() const { return ambience.snow || turf_ == Turf::Snowy ? Soil::Snow : (ambience.wet || turf_ == Turf::Muddy || turf_ == Turf::Waterlogged ? Soil::Water : Soil::Grass); }
    bool in_puddle(float x, float y) const {
        const Vec2 a = to_art(x, y);
        const uint8_t v = stadium.map.get(ifloor(a.x) - stadium.x0, ifloor(a.y) - stadium.y0);
        return turf_ == Turf::Waterlogged && v >= BG_PUDDLE_A && v <= BG_PUDDLE_RIM_B;
    }
    struct Trace { uint32_t uid = 0; float run = 0.0f; int anim = 0, frame = 0, step = 0, n = 0; };

    void kick_up(float dt, const World& w) {
        if (w.cut) { fx.clear(); ball_fall_ = 0.0f; }
        const Soil ground = soil();
        const int  more = ground == Soil::Grass ? 0 : 3; // water and snow fly further than grass
        for (int i = 0; i < w.count; ++i) {
            const Man&     m = w.men[i];
            const AnimOut& o = actors_[i].out();
            Trace&         t = trace_[i];
            if (t.uid != m.uid) { t = {}; t.uid = m.uid; }
            const float v = std::hypot(m.vx, m.vy), h = v > 0.3f ? std::atan2(m.vy, m.vx) : actors_[i].heading(), c = std::cos(h), s = std::sin(h);
            const bool  knees = o.anim == A_KNEES && m.act_t < 1.0f, slide = o.anim == A_SLIDE && o.frame < 4, dive = o.anim == A_GK_DIVE_L || o.anim == A_GK_DIVE_R;
            if ((knees || slide) && v > 0.7f) { // he ploughs along
                if (t.anim != o.anim) fx.burst(ground, m.x + c * 0.5f, m.y + s * 0.5f, m.vx * 0.30f, m.vy * 0.30f, sat(v / 7.0f), 8 + more, clock_, true);
                t.run += v * dt;
                while (t.run > 0.24f) {
                    t.run -= 0.24f;
                    if (knees) for (float q : { -0.24f, 0.24f }) fx.mark(m.x - s * q - c * t.run, m.y + c * q * 0.8f - s * t.run, clock_, 0);
                    else { fx.mark(m.x - c * t.run, m.y - s * t.run, clock_, 1); if (t.n & 1) fx.mark(m.x + c * (0.75f - t.run), m.y + s * (0.75f - t.run), clock_, 0); }
                    if (++t.n % 2 == 0) fx.burst(ground, m.x + c * 0.8f, m.y + s * 0.8f, m.vx * 0.40f, m.vy * 0.40f, sat(v / 8.0f), 2 + more, clock_);
                }
            } else t.run = 0.0f;
            if (dive && (t.anim != o.anim || t.frame != o.frame)) {
                const Vec2 b = body_shift(o, man_look_[i].build);
                if (o.frame == 1) fx.burst(ground, m.x, m.y, 0.0f, 0.0f, 0.35f, 4 + more, clock_);
                if (o.frame == 4) { // he comes down at full length
                    fx.burst(ground, m.x + b.x / kPxX, m.y + 0.1f, m.vx * 0.2f, m.vy * 0.2f, 0.75f, 13 + more, clock_, true);
                    for (int k = -2; k <= 2; ++k) fx.mark(m.x + (b.x + static_cast<float>(k) * 4.0f) / kPxX, m.y, clock_, 1);
                }
            }
            if (ground != Soil::Grass && o.anim >= A_RUN && o.anim <= A_DRIBBLE) { // every other step in the wet
                const int step = static_cast<int>(actors_[i].phase() * 2.0f);
                if (step != t.step) {
                    const bool pool = in_puddle(m.x, m.y);
                    if (pool || (hash2(iround(m.x * 3.0f), iround(m.y * 3.0f), m.uid) & 3u) == 0u) fx.burst(ground, m.x - c * 0.15f, m.y, -m.vx * 0.05f, -m.vy * 0.05f, pool ? 0.55f : 0.20f, pool ? 7 : 2, clock_, pool);
                }
                t.step = step;
            }
            t.anim = o.anim; t.frame = o.frame;
        }
        if (!w.ball.valid || w.cut) return;
        // The ball: where it comes down, and the spray behind it on a wet pitch.
        if (ball_fall_ < -1.6f && w.ball.vz > -0.4f && ball.z < 0.45f && std::fabs(ball.x) < w.length * 0.5f + 3.0f) {
            const float hard = sat(-ball_fall_ / 9.0f);
            if (ground != Soil::Grass || hard > 0.3f) fx.burst(ground, ball.x, ball.y, w.ball.vx * 0.10f, w.ball.vy * 0.10f, 0.25f + 0.6f * hard, ground == Soil::Grass ? 3 : 6 + iround(8.0f * hard), clock_, true);
        }
        ball_fall_ = w.ball.vz;
        const float v = std::hypot(w.ball.vx, w.ball.vy);
        if (ground == Soil::Water && ball.z < 0.15f && v > 6.0f && ball.holder < 0) {
            ball_run_ += v * dt;
            if (ball_run_ > 0.9f) { ball_run_ = 0.0f; fx.burst(ground, ball.x, ball.y, -w.ball.vx * 0.06f, -w.ball.vy * 0.06f, 0.20f, in_puddle(ball.x, ball.y) ? 6 : 2, clock_, in_puddle(ball.x, ball.y)); }
        }
    }

    // ---- the managers -------------------------------------------------------------------------
    // One in front of either dugout. He walks up and down, shows his men the way when they
    // attack, jumps for joy and buries his face in his hands.
    struct Coach { float x = 0.0f, to = 0.0f, wait = 1.0f, walked = 0.0f, waves = 0.0f; int n = 0; bool here = false; };
    void move_coaches(float dt) {
        for (int side = 0; side < 2; ++side) {
            Coach&      c = coach_[side];
            const float home = (side ? 1.0f : -1.0f) * (static_cast<float>(Stadium::kShelterIn) + static_cast<float>(Stadium::kShelterW) * 0.36f);
            if (!c.here) { c.x = c.to = home; c.here = true; c.wait = 1.5f + static_cast<float>(side); }
            c.waves -= dt;
            if (goal_age_ < 7.0f) continue; // he has other things to do
            if (c.wait > 0.0f) { c.wait -= dt; if (c.wait <= 0.0f) { ++c.n; const uint32_t k = hash2(c.n, side, 41u); c.to = home + (hash01(k) - 0.5f) * 76.0f; if (mood_[side] > 0.2f || (k & 3u) == 0u) { c.waves = 1.3f; c.wait = 1.5f; c.to = c.x; } } continue; }
            const float d = c.to - c.x, can = 9.5f * dt; // a little over a metre a second
            if (std::fabs(d) <= can) { c.x = c.to; c.wait = 2.0f + 4.0f * hash01(static_cast<uint32_t>(c.n * 31 + side)); continue; }
            c.x += d > 0.0f ? can : -can;
            c.walked += can / kPxX;
        }
    }
    void draw_coach(Painter& p, int side) {
        const Coach& c = coach_[side];
        if (!c.here) return;
        int anim = A_IDLE, frame = static_cast<int>(clock_ * 2.2f + static_cast<float>(side)) & 3, dir = 2;
        float lift = 0.0f;
        if (goal_age_ < 4.5f && goal_side_ == side) { const float u = clock_ * 1.6f + 0.3f * static_cast<float>(side), k = u - std::floor(u); anim = A_CELEB_JUMP; frame = k < 0.24f ? 0 : (k < 0.42f ? 1 : (k < 0.74f ? 2 : 3)); }
        else if (goal_age_ < 7.0f && goal_side_ != side) { anim = A_DOWN; frame = goal_age_ < 3.2f ? 3 : 0; }
        else if (c.waves > 0.0f) { anim = A_POINT; frame = static_cast<int>(clock_ * 4.0f) & 1; dir = drama.attack(side) > 0.0f ? 1 : 3; }
        else if (c.wait <= 0.0f && std::fabs(c.to - c.x) > 0.5f) { anim = A_WALK; frame = static_cast<int>(c.walked / cycle_length(A_WALK) * 6.0f) % 6; dir = c.to > c.x ? 0 : 4; }
        const SpriteFrame& f = people.get(anim, frame, dir, coach_look_[side].build);
        const uint16_t row = static_cast<uint16_t>(ROW_COACH + side * 2);
        const uint32_t tint = lit(c.x, coaches_y_);
        p.world(props.shadow_man, c.x, coaches_y_, -props.shadow_man.w / 2, -props.shadow_man.h / 2, ROW_PROPS, shade(ambience.shadow * 0.8f));
        p.world({ f.atlas_x, f.atlas_y, f.img.w, f.img.h }, c.x, coaches_y_, f.ox, f.oy - iround(lift), row, tint);
        p.world(people.head(coach_look_[side], dir), c.x, coaches_y_, f.head_x, f.head_y - iround(lift), static_cast<uint16_t>(row + 1), tint);
    }
    void dress_coaches(Gpu& gpu) { // one in a dark coat with the club's scarf, the other in the club's tracksuit
        static constexpr uint32_t coats[4] = { 0x2E3340, 0x4A3B34, 0x39424A, 0x23262E };
        for (int side = 0; side < 2; ++side) {
            const uint32_t k = mix32(ground().seed * 5u + static_cast<uint32_t>(side) * 97u + 3u);
            static constexpr uint8_t kCoachHair[6] = { HC_GREY, HC_BROWN, HC_GREY, HC_DARK, HC_BLACK, HC_WHITE }, kCoachCut[6] = { HS_BALD, HS_SHORT, HS_RECEDING, HS_SHORT, HS_BUZZ, HS_MEDIUM }, kCoachBeard[6] = { BD_NONE, BD_STUBBLE, BD_FULL, BD_NONE, BD_GOATEE, BD_NONE };
            Look l; l.skin = static_cast<uint8_t>(k % 5u); l.hair_color = l.beard_color = kCoachHair[(k >> 3) % 6u]; l.hair_style = kCoachCut[(k >> 8) % 6u]; l.beard = kCoachBeard[(k >> 14) % 6u];
            l.build = static_cast<uint8_t>(build_index(static_cast<int>((k >> 18) % 3u) - 1, 1 + static_cast<int>((k >> 21) % 2u))); // the years after the career show
            Kit kit;
            const bool suit = ((k >> 11) & 1u) != 0u;
            kit.shirt = suit ? hex(coats[(k >> 12) & 3u]) : mix(club_[side].shirt, hex(0x3A3F49), 0.30f);
            kit.trim = suit ? club_[side].shirt : club_[side].trim;
            kit.shorts = suit ? mul(kit.shirt, 0.86f) : hex(0x2B2E37); kit.socks = kit.shorts; kit.boots = hex(0x1E1B20); kit.keeper = true;
            kit.gloves = skin_ramp(l.skin).base;
            Palette head = make_player_palette(kit, l, ambience.grade), body = head;
            const Ramp cloth = ramp_of(kit.shorts); // long trousers: his legs take their colour
            body[IX_SKIN_L] = rgba8(graded(cloth.light, ambience.grade)); body[IX_SKIN] = rgba8(graded(cloth.base, ambience.grade)); body[IX_SKIN_D] = rgba8(graded(cloth.shade, ambience.grade));
            body[IX_SOCK_TRIM] = body[IX_SOCK];
            gpu.update_palette(ROW_COACH + side * 2, body); gpu.update_palette(ROW_COACH + side * 2 + 1, head);
            coach_look_[side] = l;
        }
    }

    // ---- a word about what has just happened ---------------------------------------------------
    struct Caption { int kind = 0; Line text; float t = 99.0f; }; // 1 yellow card, 2 red card, 3 offside, 4 penalty
    void note_events(float dt, const World& w) {
        caption_.t += dt;
        auto tell = [&](int kind, const char* en, const char* ru, const Man* who) {
            caption_ = { kind, pixel_text(russian() ? ru : en), 0.0f };
            if (who) { const Line n = name_of(*who); if (!n.empty()) { caption_.text += "  "; if (who->number) caption_.text += decimal(who->number) + " "; caption_.text += n; } }
        };
        if (drama.cards_shown != told_cards_) { if (drama.cards_shown > told_cards_) tell(drama.card.red ? 2 : 1, drama.card.red ? "RED CARD" : "YELLOW CARD", drama.card.red ? "УДАЛЕНИЕ" : "ЖЁЛТАЯ КАРТОЧКА", w.find(drama.card.who)); told_cards_ = drama.cards_shown; }
        if (drama.offsides != told_offsides_) { if (drama.offsides > told_offsides_) tell(3, "OFFSIDE", "ОФСАЙД", nullptr); told_offsides_ = drama.offsides; }
        if (drama.penalties != told_penalties_) { if (drama.penalties > told_penalties_) tell(4, "PENALTY", "ПЕНАЛЬТИ", nullptr); told_penalties_ = drama.penalties; }
    }

    void draw_masts(Painter& p, bool nearest) { // the two behind the far side come first, the others after everything
        for (int i = nearest ? 2 : 0; i < std::min(stadium.masts, nearest ? 4 : 2); ++i) {
            const AtlasRect& r = props.mast;
            p.world(r, stadium.mast_x[i], stadium.mast_y[i], -r.w / 2, -r.h, ROW_PROPS, rgba8(light_color(ambience, ambience.night ? 0.9f : 0.8f)));
            if (ambience.night) p.world(props.glow, stadium.mast_x[i], stadium.mast_y[i], -46, -r.h + 13 - 46, ROW_PROPS, 0xFFFFFFFFu);
        }
    }

    void draw_hud(Painter& p, int z) {
        const Hud::Side h{ options.home, club_[0].shirt, club_[0].trim }, a{ options.away, club_[1].shirt, club_[1].trim };
        if (!options.in_game) hud.scoreboard(p, h, a, world_.score_home, world_.score_away, world_.clock, z);
        if (goal_age_ < 4.2f) {
            char line[64];
            Line who = goal_side_ ? options.away : options.home;
            if (options.in_game) { // the game's header has the clubs; here stands who it was
                const Man* m = scorer_ ? world_.find(scorer_) : nullptr;
                who = m ? name_of(*m) : Line();
                if (who.empty() && extra) who = fitting(pixel_text(goal_side_ ? extra->away_name : extra->home_name), 90);
            }
            std::snprintf(line, sizeof(line), "%s  %d-%d  %u'", who.c_str(), world_.score_home, world_.score_away, world_.clock / 60u + 1u);
            hud.goal_banner(p, goal_age_ - 0.05f, line, z, russian());
        }
        if (note_left_ > 0.0f) hud.note(p, note_.c_str(), z);
        if (caption_.kind && caption_.t < 3.0f && goal_age_ > 4.5f) hud.event(p, caption_.kind, caption_.text.c_str(), caption_.t, z);
        const char* tag = world_.phase == FM3D_PHASE_REPLAY ? "REPLAY" : (world_.phase == FM3D_PHASE_PAUSED ? "PAUSE" : nullptr);
        if (options.in_game) {
            if (world_.phase == FM3D_PHASE_REPLAY && std::fmod(clock_, 1.0f) < 0.7f) hud.text(p, pixel_text(russian() ? "ПОВТОР" : "REPLAY").c_str(), 10, p.view_h - 40 * z, z, rgba8(hex(0xF4ECD9)));
            if (extra) draw_panels(p);
        } else if (has_stats() && p.view_w >= 460 && p.view_h >= 240) draw_stats(p, panel_zoom(p.view_w));
        if (!options.in_game && tag && std::fmod(clock_, 1.0f) < 0.7f) hud.text(p, tag, p.view_w - (text_width(tag) + 10) * z, 13 * z, z, rgba8(hex(0xF4ECD9)));
    }
    int panel_zoom(int view_w) const { return clampv(std::min(camera.base_zoom, view_w / 500), 1, 3); } // the lettering of the panels
    int stats_top() const { return options.in_game ? 10 : 33 * camera.base_zoom; }                       // below our own scoreboard
    void draw_stats(Painter& p, int z) {
        if (options.stats) panels.statistics(p, *extra, z, stats_top());
        else panels.fold(p, false, stats_top(), folded_for_ < 3.0f ? 1.0f : std::max(0.80f, 1.0f - (folded_for_ - 3.0f) * 0.4f), z, shut_width(z), russian()); // the way back
    }
    int shut_width(int z) const { return InfoPanels::shut_width(russian(), z, options.in_game && extra && extra->save_button.w > 0 ? extra->save_button.x - 14 : 1 << 20); }
    void draw_panels(Painter& p) {
        const Px25Extra& e = *extra;
        const int        z = panel_zoom(p.view_w);
        if (e.has_stats) {
            const bool panel = has_stats() && p.view_w >= 460 && p.view_h >= 240;
            if (panel) draw_stats(p, z);
            if (e.stats.table && e.stats.rows) panels.table(p, e, z);
            if (e.var.phase == 0) panels.caption(p, e, panel ? 14 + (options.stats ? InfoPanels::kW : shut_width(z) + 2) * z : 10, z);
        }
        panels.attendance(p, e, clampv((9.0f - arrival_) / 1.5f, 0.0f, 1.0f), z);
        if (e.skip_button.w > 0) panels.button(p, e.skip_button, pixel_text(russian() ? "ДО КОНЦА" : "SKIP TO FT"), z);
        if (e.toast[0]) panels.message(p, fitting(pixel_text(e.toast), p.view_w / z - 40), z);
        panels.video_referee(p, e, clock_, z);
    }

    struct Club { uint32_t shirt_raw = 0xC8403AFFu, trim_raw = 0xF0E8DAFFu; Rgb shirt = hex(0xC8403A), trim = hex(0xF0E8DA); float doubt = 0.0f; bool known = false; };

    World             world_;
    Animator          actors_[kMaxMen];
    Look              man_look_[kMaxMen];
    uint64_t          man_key_[kMaxMen] = {};
    Club              club_[2];
    GoalNet           net_[2];
    bool              net_drawn_[2] = {};
    std::vector<Inst> list_;
    Turf              turf_ = Turf::Good;
    Px25Ground        own_ground_ = [] { Px25Ground g = ground_for(25000u, 18000u); g.home_primary = 0x4E74A8u; g.home_secondary = 0xF0E8DAu; g.away_primary = 0xC8403Au; g.away_secondary = 0xF0E8DAu; return g; }();
    uint8_t           weather_ = 0;
    bool              ambience_known_ = false, stadium_dirty_ = true, guessed_ = false, crowd_known_ = false;
    uint64_t          ground_key_ = 0, crowd_key_ = 0, light_key_ = 0;
    int               stadium_builds_ = 0;
    float             clock_ = 0.0f, stadium_doubt_ = 0.0f, mood_[2] = { 0.05f, 0.05f }, waving_[2] = {};
    uint8_t           defends_[2] = { 0, 1 }; // whose keeper stands in the left and in the right goal
    float             goal_age_ = 99.0f;
    int               goal_side_ = 0, home_ = 0, away_ = 0;
    bool              had_score_ = false, was_in_net_ = false, in_goal_ = false;
    float             last_over_ = -99.0f; // metres beyond the goal line, a picture ago
    uint32_t          events_ = 0, scorer_ = 0, last_touch_[2] = {};
    Vec3              tied_; // how far the shown ball is from the reported one, metres
    Line              note_;
    float             note_left_ = 0.0f;
    // Only in the game:
    static constexpr int kSubs = 36; // the game holds 27 men a side: sixteen on either bench at the most
    Chalk                chalk;
    InfoPanels           panels;
    std::vector<uint8_t> seat_row_;       // which palette sits there, 0xFF an empty seat
    std::vector<Carry>   carry_;          // and what he has with him
    std::vector<uint32_t> big_flags_;
    Trace                trace_[kMaxMen];
    float                ball_fall_ = 0.0f, ball_run_ = 0.0f, coaches_y_ = 0.0f;
    Coach                coach_[2];
    int                  looks_made_ = 0;
    Image8               net_back_{ GoalNet::kW, GoalNet::kH }, net_front_{ GoalNet::kW, GoalNet::kH };
    Look                 coach_look_[2];
    Caption              caption_;
    int                  told_cards_ = 0, told_offsides_ = 0, told_penalties_ = 0;
    bool                 var_offside_ = false;
    float                folded_for_ = 9.0f;
    uint64_t             seated_key_ = 0, chalk_key_ = 0, sub_key_[kSubs] = {};
    Look                 sub_look_[kSubs];
    uint32_t             tag_uid_ = 0, tag_next_ = 0;
    float                tag_left_ = 0.0f, tag_new_ = 0.0f, arrival_ = 0.0f;
};

} // namespace px
