// =============================================================================
// selftest.h - the viewer examines itself: fm2006_pixel25d_viewer.exe --self-test
//
// No window is ever seen. A staged match with a goal, a card, an offside, rain and
// night runs through the same code as a real one, and the promises are checked on
// the pictures that come out, pixel by pixel where that is possible:
//
//   GOAL_BYLINE_ALIGN_PASS   the woodwork stands on the painted line, the net is outside
//   DEPTH_SORT_PASS          ball, keeper, bar, posts and net hide each other as in life
//   STANDS_BANNERS_PASS      banners of both clubs, a visitors' sector, nothing on the pitch
//   ANIM_COVERAGE_PASS       knee slide, cards, flag, dives, splashes, a wave on the stands
//   LOOKS_PASS               faces, figures, everybody dressed once
//   ERA_SEASONS_PASS         up to 2004 and up to 2014 the men, boots, ball of that time, from 2015 on those of today
//   PERF_AND_LEAK_PASS       60 frames a second, F9/F10, nothing left behind
//
// It leaves six pictures and a report, and compares the files of the game that nobody
// may touch with their checksums (tests/anchors.txt), before and after.
// CC0-1.0.
// =============================================================================
#pragma once

#include <atomic>
#include <set>

#include "app.h"
#include "sha256.h"

#include <dxgidebug.h>

namespace px {

namespace selftest {

inline std::atomic<int> g_faults{ 0 };
inline LONG CALLBACK on_exception(EXCEPTION_POINTERS* e) { // faults of the machine only: a C++ exception is none
    switch (e->ExceptionRecord->ExceptionCode) {
        case EXCEPTION_ACCESS_VIOLATION: case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: case EXCEPTION_DATATYPE_MISALIGNMENT: case EXCEPTION_ILLEGAL_INSTRUCTION: case EXCEPTION_IN_PAGE_ERROR:
        case EXCEPTION_INT_DIVIDE_BY_ZERO: case EXCEPTION_INT_OVERFLOW: case EXCEPTION_PRIV_INSTRUCTION: case EXCEPTION_STACK_OVERFLOW: case EXCEPTION_FLT_DIVIDE_BY_ZERO: case EXCEPTION_FLT_INVALID_OPERATION:
            ++g_faults;
            break;
        default: break;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// The other side of the telemetry, in this process: a window far outside every screen, the two
// sections under names of our own, and a match that is switched on, off and on again.
class FakeGame {
public:
    std::wstring shm_name, extra_name;

    bool start(HINSTANCE inst) {
        wchar_t n[96];
        std::swprintf(n, 96, L"Local\\FM2006_Pixel25D_SelfTest_%lu", GetCurrentProcessId());
        shm_name = n; extra_name = shm_name + L"_Extra";
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc); wc.lpfnWndProc = DefWindowProcW; wc.hInstance = inst; wc.lpszClassName = L"Pixel25DSelfTestGame";
        RegisterClassExW(&wc);
        hwnd_ = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, -31000, -31000, 1026, 741, nullptr, nullptr, inst, nullptr);
        if (!hwnd_) return false;
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE); // "visible" for Windows, but nowhere near a screen
        a_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Fm3dSharedMemory), shm_name.c_str());
        b_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Px25Extra), extra_name.c_str());
        shm_ = a_ ? static_cast<Fm3dSharedMemory*>(MapViewOfFile(a_, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Fm3dSharedMemory))) : nullptr;
        ext_ = b_ ? static_cast<Px25Extra*>(MapViewOfFile(b_, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Px25Extra))) : nullptr;
        if (!shm_ || !ext_) return false;
        fm3d_shm_init_header(shm_, GetCurrentProcessId());
        ext_->version = PX25_VERSION; ext_->size = sizeof(Px25Extra); ext_->magic = PX25_MAGIC;
        thread_ = std::thread([this] { play(); });
        return true;
    }
    void stop(HINSTANCE inst) {
        if (thread_.joinable()) thread_.join();
        if (shm_) UnmapViewOfFile(shm_);
        if (ext_) UnmapViewOfFile(ext_);
        if (a_) CloseHandle(a_);
        if (b_) CloseHandle(b_);
        if (hwnd_) DestroyWindow(hwnd_);
        UnregisterClassW(L"Pixel25DSelfTestGame", inst);
        shm_ = nullptr; ext_ = nullptr; a_ = b_ = nullptr; hwnd_ = nullptr;
    }
    bool viewer_wrote() const { return wrote_; }

private:
    void play() {
        StoryMatch     match;
        auto           extra = std::make_unique<Px25Extra>(sample_extra(sample_ground(52000, 3, 7, 2, 11), false));
        const double   t0 = now_seconds();
        uint32_t       tabs = 1;
        for (;;) {
            const double t = now_seconds() - t0;
            if (t > 3.3) break;
            const bool on = t < 1.2 || t > 1.9; // F10, F10 again (now HD 2D++ is seen, as with F9), and F10 once more
            if (t > 2.6) tabs = 2;              // and Tab
            match.advance(9.0 + t, [&](const Fm3dMatchFrame& f, double) { frame_ = f; });
            Fm3dMatchFrame f = frame_;
            for (float* v : { &f.pitch_length_m, &f.pitch_width_m, &f.ball.x, &f.ball.y, &f.ball.vx, &f.ball.vy }) *v /= kYard; // the game counts in yards
            for (auto& p : f.players) { p.x /= kYard; p.y /= kYard; p.vx /= kYard; p.vy /= kYard; }
            f.timestamp_us = static_cast<uint64_t>(now_seconds() * 1.0e6);
            f.viewport.game_hwnd = reinterpret_cast<uintptr_t>(hwnd_); f.viewport.game_pid = GetCurrentProcessId();
            f.viewport.left = -31000; f.viewport.top = -31000; f.viewport.right = -31000 + 1026; f.viewport.bottom = -31000 + 741; f.viewport.viewer_enabled = on;
            __atomic_store_n(&shm_->viewer_enabled, on ? 1u : 0u, __ATOMIC_SEQ_CST);
            if (on) fm3d_shm_write_frame(shm_, f);
            extra->panel_key = static_cast<uint8_t>(tabs);
            extra->stamp_us = f.timestamp_us;
            px25_write(ext_, *extra);
            Sleep(14);
        }
        wrote_ = shm_->viewer_pid != 0u || shm_->viewer_heartbeat_us != 0ull || shm_->viewer_fps_x10 != 0u || shm_->viewer_status != 0u;
        __atomic_store_n(&shm_->shutdown_requested, 1u, __ATOMIC_SEQ_CST);
    }
    HWND              hwnd_ = nullptr;
    HANDLE            a_ = nullptr, b_ = nullptr;
    Fm3dSharedMemory* shm_ = nullptr;
    Px25Extra*        ext_ = nullptr;
    Fm3dMatchFrame    frame_{};
    std::thread       thread_;
    bool              wrote_ = false;
};

// Writing on a finished picture, for the captions of the proofs.
inline void stamp(ImageRgba& img, const std::string& s, int x, int y, int z, uint32_t color) {
    Image8 t(text_width(s.c_str()) + 2, 8);
    stamp_text(t, s.c_str(), 0, 0, 1);
    for (int j = 0; j < t.h * z; ++j) for (int i = 0; i < t.w * z; ++i) if (t.get(i / z, j / z) && x + i >= 0 && x + i < img.w && y + j >= 0 && y + j < img.h) img.px[img.at(x + i, y + j)] = color;
}
inline void plate(ImageRgba& img, int x, int y, int w, int h, uint32_t color) {
    for (int j = std::max(y, 0); j < std::min(y + h, img.h); ++j) for (int i = std::max(x, 0); i < std::min(x + w, img.w); ++i) img.px[img.at(i, j)] = color;
}
inline ImageRgba beside(const ImageRgba& a, const ImageRgba& b) { // two halves of one picture, a dark seam between them
    ImageRgba out(a.w + b.w, a.h);
    for (int y = 0; y < a.h; ++y) { std::copy_n(&a.px[a.at(0, y)], a.w, &out.px[out.at(0, y)]); std::copy_n(&b.px[b.at(0, y)], b.w, &out.px[out.at(a.w, y)]); }
    plate(out, a.w - 3, 0, 6, a.h, rgba8(hex(0x15101A)));
    return out;
}

} // namespace selftest

class SelfTest {
public:
    int run(HINSTANCE inst, const AppOptions& o) {
        opt_ = o; inst_ = inst;
        if (opt_.self_test == L"self_test") opt_.self_test = exe_dir() + opt_.self_test; // beside the program, wherever it was called from
        const double t0 = now_seconds();
        CreateDirectoryW(opt_.self_test.c_str(), nullptr);
        PVOID veh = AddVectoredExceptionHandler(1, &selftest::on_exception);
        say("FM2006 Pixel 2.5D Match Viewer: self-test, nothing is shown on the screen\n");
        const bool known = read_anchors();
        const int  before = check_anchors(false);

        if (!gpu_.init(o.warp, false) || !gpu_.offscreen(kW, kH)) { say("Direct3D could not be started\n"); return 2; }
        scene_ = std::make_unique<Scene>();
        scene_->build_art();
        scene_->finish_art();
        load_looks(*scene_, opt_);
        if (scene_->atlas.overflow || scene_->people.overflow() || !scene_->upload(gpu_)) { say("the sprites do not fit\n"); return 3; }
        say("device     %s, %dx%d, %d poses\n", narrow(gpu_.adapter_name().c_str()).c_str(), kW, kH, poses());
        // The performance and leak check comes first: its counters should see everything that follows its warm-up.
        count_objects(0);
        verdict("GOAL_BYLINE_ALIGN_PASS", goals_on_the_line());
        verdict("DEPTH_SORT_PASS", depth());
        verdict("STANDS_BANNERS_PASS", stands());
        verdict("ANIM_COVERAGE_PASS", animations());
        verdict("LOOKS_PASS", looks());
        verdict("ERA_SEASONS_PASS", seasons());
        verdict("PERF_AND_LEAK_PASS", performance());
        pictures();

        const int after = check_anchors(true);
        const bool anchors = !known || (before == static_cast<int>(anchors_.size()) && after == before);
        if (known) say("anchors    %d/%d SHA-256 unchanged%s\n", after, static_cast<int>(anchors_.size()), anchors ? "" : "   FAILED");
        else say("anchors    no list here: only the author's computer has these files\n");
        const bool ok = passed_ == 7 && anchors && saved_ == 6;
        say("result     %d/7 checks, %d/6 pictures, VEH_FAULTS=%d, %.1f s: %s\n", passed_, saved_, selftest::g_faults.load(), now_seconds() - t0, ok ? "ALL PASSED" : "FAILED");
        write_file(opt_.self_test + L"\\report.txt", report_.data(), report_.size());
        RemoveVectoredExceptionHandler(veh);
        scene_.reset();
        gpu_.shutdown();
        return ok ? 0 : 1;
    }

private:
    static constexpr int kW = 1920, kH = 1080;

    template <class... A> void say(const char* f, A... a) {
        char t[1200];
        if constexpr (sizeof...(A) == 0) std::snprintf(t, sizeof(t), "%s", f); else std::snprintf(t, sizeof(t), f, a...);
        report_ += t;
        std::fputs(t, stdout);
        std::fflush(stdout);
    }
    // A finding: what was measured, and whether it is as it should be.
    template <class... A> bool find(bool ok, const char* f, A... a) {
        char t[1000];
        if constexpr (sizeof...(A) == 0) std::snprintf(t, sizeof(t), "%s", f); else std::snprintf(t, sizeof(t), f, a...);
        findings_ += std::string("             ") + (ok ? "ok      " : "FAILED  ") + t + "\n";
        return ok;
    }
    void verdict(const char* name, bool ok) {
        say("[%s] %s\n", ok ? "PASS" : "FAIL", name);
        report_ += findings_;
        std::fputs(findings_.c_str(), stdout);
        findings_.clear();
        passed_ += ok;
    }
    static int poses() { int n = 0; for (int k : kFrameCount) n += k; return n; }

    // ---- files nobody may touch -----------------------------------------------------------
    struct Anchor { std::string sha; std::wstring path, shown; };
    bool read_anchors() {
        const std::wstring list = opt_.anchors.empty() ? exe_dir() + L"tests\\anchors.txt" : opt_.anchors;
        std::FILE* f = _wfopen(list.c_str(), L"rb");
        if (!f) return false;
        char line[700];
        while (std::fgets(line, sizeof(line), f)) {
            std::string s = line;
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
            if (s.size() < 67 || s[0] == '#') continue;
            wchar_t raw[600] = {}, full[600] = {};
            MultiByteToWideChar(CP_UTF8, 0, s.c_str() + 65, -1, raw, 599);
            ExpandEnvironmentStringsW(raw, full, 599);
            anchors_.push_back({ s.substr(0, 64), full, raw });
        }
        std::fclose(f);
        return !anchors_.empty();
    }
    int check_anchors(bool aloud) {
        int same = 0;
        for (const Anchor& a : anchors_) {
            const std::string now = sha256_of_file(a.path.c_str());
            same += now == a.sha;
            if (aloud) say("[%s] %s... %ls\n", now == a.sha ? "SAME" : (now.empty() ? "GONE" : "DIFF"), now.empty() ? "----------------" : now.substr(0, 16).c_str(), a.shown.c_str());
        }
        return same;
    }

    // ---- a match that stands still ----------------------------------------------------------
    static World still(float length, float width) {
        World w;
        w.live = true; w.time = 10.0; w.length = length; w.width = width; w.capacity = 52000; w.attendance = 48900; w.context = 15; w.score_valid = true; w.hour = 15; w.month = 5;
        w.ball = { 0, 0, 0, 0, 0, 0, -1, true };
        return w;
    }
    static Man man(uint32_t uid, float x, float y, uint8_t side, bool keeper) {
        Man m;
        m.uid = uid; m.x = x; m.y = y; m.side = side; m.number = keeper ? 1 : 9; m.role = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (keeper ? FM3D_ROLE_GK : 0));
        m.kit_shirt = keeper ? 0xF4C321FFu : 0xD8262AFFu; m.kit_trim = 0xF8F6F0FFu; m.kit_shorts = 0x26242EFFu; m.kit_socks = m.kit_shirt; m.kit_number = 0x26242EFFu; m.nation = 765;
        return m;
    }
    ImageRgba shot() { ImageRgba img; scene_->draw(gpu_, gpu_.width(), gpu_.height()); gpu_.read_back(img); return img; }
    void plain(bool on) { SceneOptions o; o.show_hud = !on; o.cast = true; o.home = "PIXELTON"; o.away = "BYTEHAM"; o.home_pattern = KitPattern::Stripes; scene_->options = o; scene_->extra = nullptr; }

    // 1. ------------------------------------------------------------------------------------------
    // The painted line is looked for in a picture without the goals, the woodwork in one with them.
    bool goals_on_the_line() {
        gpu_.offscreen(720, 720);
        plain(true);
        int   cases = 0, inside = 0, rim = 0, worst_foot = 0, worst = 0, crooked = 0, net_px = 0, blind = 0;
        float widest = 0.0f;
        for (auto [len, wid] : { std::pair{ 105.0f, 68.0f }, { 100.584f, 68.58f }, { 110.0f, 75.0f } }) {
            World w = still(len, wid);
            w.ball.x = 0.0f; w.ball.y = -20.0f;
            scene_->reset();
            scene_->update(0.016f, w, 720, 720);
            for (int zoom : { 2, 3, 4, 8 }) for (float off : { 0.0f, 0.37f }) for (int g : { 0, 1 }) {
                const float line = (g ? 1.0f : -1.0f) * static_cast<float>(scene_->stadium.hl);
                scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = zoom; scene_->camera.place({ line + off, -16.0f + off });
                scene_->options.goals = 0;
                const ImageRgba bare = shot();
                scene_->options.goals = 3;
                const int cx = 360, cy = 360 + static_cast<int>(std::lround((16.0f - off) * static_cast<float>(zoom))); // the crossing of line and axis on this picture
                auto run = [&](auto is, int y) { // the stretch of matching pixels nearest to the middle
                    for (int d = 0; d < 60; ++d) for (int x : { cx - d, cx + d }) if (is(x, y)) { int a = x, b = x; while (is(a - 1, y)) --a; while (is(b + 1, y)) ++b; return std::pair{ a, b }; }
                    return std::pair{ -1, -2 };
                };
                auto bright = [&](const ImageRgba& i, int x, int y) { return x >= 0 && y >= 0 && x < i.w && y < i.h && luma(from_rgba8(i.px[i.at(x, y)])) > 0.62f; };
                const auto painted = run([&](int x, int y) { return bright(bare, x, y); }, cy + 24 * zoom); // below the foot of the post there is only the line
                for (float age : { 99.0f, 0.05f, 0.12f, 0.30f, 0.62f, 1.1f }) {
                    scene_->strike_net(g, age < 1.0f ? -1.2f : 2.6f, 1.3f, 30.0f, age);
                    const ImageRgba full = shot();
                    ++cases;
                    auto wood = [&](int x, int y) { return x >= 0 && y >= 0 && x < full.w && y < full.h && full.px[full.at(x, y)] != bare.px[bare.at(x, y)] && bright(full, x, y); };
                    // The near post at two heights, the bar at three.
                    for (int art : { 15, 2, -20, -34, -50 }) {
                        const auto found = run([&](int x, int y) { return (wood(x, y) || (bright(full, x, y) && x >= painted.first && x <= painted.second)) && std::abs(x - cx) < 3 * zoom; }, cy + art * zoom);
                        if (found.first < 0 || painted.first < 0) { ++blind; continue; }
                        const int d = std::max(std::abs(found.first - painted.first), std::abs(found.second - painted.second));
                        (art > -10 ? worst : crooked) = std::max(art > -10 ? worst : crooked, d);
                    }
                    // Its foot: the last row of the post, where the grass is 3.66 m from the axis.
                    int foot = cy - 4 * zoom;
                    const int mid = (painted.first + painted.second) / 2;
                    while (foot < full.h - 1 && luma(from_rgba8(full.px[full.at(mid, foot)])) > 0.45f) ++foot;
                    worst_foot = std::max(worst_foot, std::abs(foot - (cy + 20 * zoom)));
                    // Everything the goal has changed on the pitch side of the line.
                    const int edge = g ? painted.first : painted.second;
                    for (int y = 0; y < full.h; ++y) for (int x = 0; x < full.w; ++x) {
                        if (full.px[full.at(x, y)] == bare.px[bare.at(x, y)]) continue;
                        const int in = g ? edge - x : x - edge; // how far on the pitch
                        if (in > zoom) ++inside; else if (in > 0) ++rim; else { ++net_px; widest = std::max(widest, static_cast<float>(-in) / static_cast<float>(zoom) / kPxX); }
                    }
                }
            }
        }
        gpu_.offscreen(kW, kH);
        bool ok = find(blind == 0 && worst <= 1, "both goals, 3 pitches, zoom 2/3/4/8, sub-pixel cameras, %d pictures: front posts against the painted line, delta %d px", cases, worst);
        ok &= find(crooked <= 1, "the crossbar runs parallel to it: delta %d px over its whole length", crooked);
        ok &= find(worst_foot <= 1, "foot of the near post at 3.66 m: delta %d px", worst_foot);
        ok &= find(inside == 0 && net_px > 0, "net and tubes on the pitch: %d px (outside: up to %.1f m behind the line, also while the net ripples)", inside, static_cast<double>(widest));
        ok &= find(rim > 0, "on the pitch side there is only the contour of the woodwork, one pixel of the art wide");
        delta_ = worst;
        return ok;
    }

    // 2. --------------------------------------------------------------------------------------------
    // Four pictures of the same moment: with both, without the front of the goal, without the thing,
    // with neither. Where thing and front overlap, the first picture tells which one is nearer.
    bool depth() {
        gpu_.offscreen(480, 480);
        plain(true);
        struct Case { const char* what; bool ball; float over[3], y[3], z[3]; bool in_front; };
        static constexpr Case kCases[] = {
            { "ball under the bar", true, { -1.0f, -0.4f, 0.05f }, { -1.0f, -1.0f, -1.0f }, { 1.3f, 1.3f, 1.3f }, false },
            { "ball over the bar", true, { -1.0f, -0.4f, 0.05f }, { -1.0f, -1.0f, -1.0f }, { 2.9f, 2.95f, 2.95f }, true },
            { "ball in the net", true, { -0.6f, 0.4f, 1.3f }, { 0.4f, 0.4f, 0.4f }, { 0.6f, 0.5f, 0.4f }, false },
            { "ball behind the net", true, { -0.6f, 0.4f, 2.55f }, { 1.0f, 1.0f, 1.0f }, { 3.2f, 3.2f, 0.15f }, true },
            { "ball before the near post", true, { -0.6f, -0.3f, 0.0f }, { 4.2f, 4.2f, 4.2f }, { 0.3f, 0.3f, 0.3f }, true },
            { "ball beyond the far post", true, { -0.6f, -0.1f, 0.35f }, { -4.5f, -4.5f, -4.5f }, { 0.9f, 0.9f, 0.9f }, false },
            { "keeper on his line", false, { -0.1f, -0.1f, -0.1f }, { 0.0f, 0.0f, 0.0f }, {}, false },
            { "keeper before the near post", false, { 0.0f, 0.0f, 0.0f }, { 4.4f, 4.4f, 4.4f }, {}, true },
            { "keeper inside the goal", false, { 1.1f, 1.1f, 1.1f }, { -0.5f, -0.5f, -0.5f }, {}, false },
            { "man behind the net", false, { 2.75f, 2.75f, 2.75f }, { 0.5f, 0.5f, 0.5f }, {}, true },
        };
        bool ok = true;
        std::string fine;
        for (const Case& c : kCases) for (int g : { 0, 1 }) {
            World w = still(105.0f, 68.0f);
            const float s = g ? 1.0f : -1.0f, line = 52.5f;
            scene_->reset();
            for (int i = 0; i < 3; ++i) {
                w.count = 0;
                if (c.ball) w.ball = { s * (line + c.over[i]), c.y[i], c.z[i], 0, 0, 0, -1, true };
                else { w.ball = { 0, 0, 0, 0, 0, 0, -1, true }; w.men[w.count++] = man(77, s * (line + c.over[i]), c.y[i], g ? 1 : 0, true); }
                w.time += 0.02;
                scene_->update(0.02f, w, 480, 480);
            }
            scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = 4; scene_->camera.place({ s * static_cast<float>(scene_->stadium.hl), -16.0f });
            scene_->options.shadows = false; // they lie on the grass, whoever stands where
            const ImageRgba both = shot();
            scene_->options.goals = 1; const ImageRgba thing = shot();
            World empty = w; empty.count = 0; empty.ball.valid = false; empty.time += 0.0001;
            scene_->show_only(empty);
            const ImageRgba neither = shot();
            scene_->options.goals = 3; const ImageRgba goal = shot();
            int overlap = 0, front = 0;
            for (size_t i = 0; i < both.px.size(); ++i) {
                if (thing.px[i] == neither.px[i] || goal.px[i] == neither.px[i] || goal.px[i] == thing.px[i]) continue; // two dark contours tell nothing
                ++overlap;
                front += both.px[i] == thing.px[i];
            }
            const double share = overlap ? static_cast<double>(front) / overlap : -1.0;
            const bool   right = overlap >= 8 && (c.in_front ? share > 0.98 : share < 0.05);
            if (!right) { ok = false; find(false, "%s, %s goal: %d common pixels, in front on %.0f%%", c.what, g ? "right" : "left", overlap, share * 100.0); }
            else if (g) fine += (fine.empty() ? "" : ", ") + std::string(c.what) + (c.in_front ? " (in front)" : " (behind)");
        }
        { // the ball and a man: whoever is nearer to the viewer
            int wrong = 0;
            for (float dy : { -0.5f, 0.5f }) {
                World w = still(105.0f, 68.0f);
                w.men[w.count++] = man(77, 50.0f, 1.0f, 1, true);
                w.ball = { 50.1f, 1.0f + dy, 0.5f, 0, 0, 0, -1, true };
                scene_->reset(); scene_->update(0.02f, w, 480, 480); scene_->camera.place({ 400.0f, 0.0f }); shot();
                int man_at = -1, ball_at = -1, n = 0;
                for (const Inst& q : scene_->instances()) { if (q.pal == ROW_MEN) man_at = n; for (const auto& set : scene_->props.ball) for (const auto& d : set) for (const AtlasRect& r : d) if (q.pal == ROW_PROPS && q.u == r.x && q.v == r.y) ball_at = n; ++n; }
                wrong += man_at < 0 || ball_at < 0 || (ball_at > man_at) != (dy > 0.0f);
            }
            ok &= find(wrong == 0, "ball and keeper: the nearer one is drawn later");
        }
        find(ok, "%s", fine.c_str());
        gpu_.offscreen(kW, kH);
        return ok;
    }

    // 3. ----------------------------------------------------------------------------------------------
    bool stands() {
        plain(false);
        StoryRunner run;
        run.restart(*scene_, 3); // a clear night
        scene_->camera.mode = Camera::Wide; scene_->camera.base_zoom = 2;
        run.run_to(*scene_, 30.0, kW, kH);
        const Stadium& st = scene_->stadium;
        int cloth[4] = {}, plain_seats = 0, tunnels = 0;
        for (uint8_t v : st.map.px) {
            if (v >= BG_CLOTH0 && v <= BG_CLOTH_LAST) ++cloth[v - BG_CLOTH0];
            if (v >= BG_FOLD0 && v <= BG_FOLD_LAST) ++cloth[v - BG_FOLD0];
            plain_seats += v == BG_SEAT3; tunnels += v == BG_TUNNEL;
        }
        // On the pitch itself there may be grass, lines and nothing else.
        int foreign = 0;
        for (int y = -st.hw; y < st.hw; ++y) for (int x = -st.hl; x < st.hl; ++x) foreign += st.map.get(x - st.x0, y - st.y0) > BG_LINE;
        int guests = 0, homes = 0, mixed = 0;
        for (size_t i = 0; i < st.seats.size(); ++i) {
            const Seat& s = st.seats[i];
            const uint8_t r = scene_->seat_palette(i);
            const bool sector = s.block == 0 ? s.x >= st.guest_x : (s.block == 3 && s.y <= st.guest_y);
            if (r >= 24 && r < 40) { ++guests; mixed += !sector; } else if (r < 24) { ++homes; mixed += sector; }
        }
        bool ok = find(cloth[0] > 400 && cloth[1] > 200, "home banners: %d px in the first colour, %d in the second", cloth[0], cloth[1]);
        ok &= find(cloth[2] > 150 && cloth[3] > 60, "visitors' banners: %d px and %d px", cloth[2], cloth[3]);
        ok &= find(guests > 60 && homes > 500 && mixed == 0 && plain_seats > 0 && !st.stewards.empty(), "visitors' sector: %d in their colours, %zu stewards beside it, %d home shirts strayed in; %d at home", guests, st.stewards.size(), mixed, homes);
        ok &= find(tunnels > 200 && st.masts == 4, "%d entrances' pixels, %d floodlight masts in the corners", tunnels, st.masts);
        ok &= find(foreign == 0, "stands on the pitch: %d px", foreign);

        // Flags and scarves in quiet minutes and after a goal; nothing of the crowd over the pitch or the scoreboard.
        int calm = 0, joy = 0, over = 0, late = 0, frames = 0, away_flags = 0;
        float lowest = 0.0f;
        auto look = [&](int& up) {
            shot();
            ++frames;
            const int z = scene_->camera.zoom(st, kW, kH);
            const Vec2 c = scene_->camera.pos();
            const int left = iround((static_cast<float>(-st.hl) - c.x) * static_cast<float>(z)) + kW / 2, right = left + 2 * st.hl * z, top = iround((static_cast<float>(-st.hw) - c.y) * static_cast<float>(z)) + kH / 2, bottom = top + 2 * st.hw * z;
            int n = 0, first_letter = 1 << 30, last_fan = -1;
            up = 0;
            for (const Inst& q : scene_->instances()) {
                const bool fan = q.pal >= ROW_FANS && q.pal < ROW_FANS + kFanPalettes, flag = q.pal == ROW_CLOTH || q.pal == ROW_CLOTH + 1, guard = q.pal >= ROW_STEWARD && q.pal < ROW_STEWARD + 4;
                if (flag) { ++up; away_flags += q.pal == ROW_CLOTH + 1; }
                if (fan || flag || guard) {
                    last_fan = n;
                    if (q.x + q.w * q.zoom > left + z && q.x < right - z && q.y + q.h * q.zoom > top + z && q.y < bottom - z) { ++over; lowest = std::max(lowest, static_cast<float>(bottom - q.y) / static_cast<float>(z)); }
                }
                if (q.pal == ROW_TEXT && !(q.flags & (IF_WORLD | IF_SHADOW))) first_letter = std::min(first_letter, n); // those in the world run along the boards
                ++n;
            }
            late += last_fan > first_letter;
        };
        run.restart(*scene_, 3);
        for (double t : { 24.2, 25.2, 26.2 }) { run.run_to(*scene_, t, kW, kH); int n = 0; look(n); calm = std::max(calm, n); }
        for (double t : { 34.2, 35.0, 35.8, 36.6, 37.4 }) { run.run_to(*scene_, t, kW, kH); int n = 0; look(n); joy = std::max(joy, n); }
        ok &= find(calm > 20 && joy > calm * 3 / 2 && away_flags > 0, "flags, pennants and scarves in the air: %d in a quiet minute, %d after the goal", calm, joy);
        ok &= find(over == 0 && late == 0, "crowd over the pitch: %d sprites%s, over the scoreboard: %d, in %d pictures", over, over ? " too low" : "", late, frames);
        (void)lowest;
        return ok;
    }

    // 4. ----------------------------------------------------------------------------------------------------
    bool animations() {
        plain(false);
        std::set<int> seen, frames_seen;
        int  odd = 0, marks = 0, wave = 0, card[2] = {}, flags = 0, ripple = 0, pictures_ = 0, thrown = 0, pointed = 0;
        uint32_t water = 0, snow = 0, grass = 0;
        int  offsides = 0, slides = 0, glad = 0, punches = 0, duels = 0, late = 0, knocks = 0, sighs = 0, falls = 0, bits = 0, aside = 0, cameras = 0, trail = 0;
        const size_t limit = Gpu::kMaxSprites;
        auto watch = [&](const World& w) {
            for (int i = 0; i < w.count; ++i) {
                const AnimOut& a = scene_->actor(i).out();
                seen.insert(a.anim); frames_seen.insert(a.anim * 8 + a.frame);
                const Man& m = scene_->world().men[i];
                odd += !std::isfinite(m.x) || !std::isfinite(m.y) || !std::isfinite(a.lift) || a.frame >= kFrameCount[a.anim] || a.dir < 0 || a.dir > 7;
                if (m.act == ACT_CARD && scene_->drama.card_up()) ++card[scene_->drama.card_red()];
                late += m.act != ACT_NONE && (w.phase == FM3D_PHASE_REPLAY || scene_->drama.kicked_off()) && (a.anim == A_KNEES || a.anim == A_PLANE || a.anim == A_FISTS || a.anim == A_HUG || a.anim == A_WIDE || a.anim == A_PUMP || a.anim == A_HUDDLE);
                flags += m.act == ACT_FLAG_UP; pointed += m.act == ACT_POINT; thrown += a.anim == A_THROW;
            }
            int up = 0; // two men in the air for the same ball
            for (int i = 0; i < w.count; ++i) up += scene_->actor(i).out().anim == A_HEADER && scene_->actor(i).out().lift > 1.5f;
            duels += up >= 2;
            marks = std::max(marks, scene_->fx.marks(scene_->seconds()));
            bits  = std::max(bits, scene_->fx.alive(scene_->seconds()));
            trail += scene_->trail() > 0.3f;
            for (int i = 0; i < w.count; ++i) aside += scene_->aside(i).len() > 1.0f;
            ripple += scene_->net(0).moving() || scene_->net(1).moving();
            wave += scene_->mood() > 0.8f;
        };
        auto draw = [&] {
            shot(); ++pictures_;
            cameras += scene_->flashes() > 0;
            odd += scene_->sprites() >= limit;
            for (const Inst& q : scene_->instances()) {
                if (q.flags & IF_SOLID) continue;
                const bool cast = (q.flags & IF_SHADOW) != 0; // where a shadow has the size of the sprite that throws it, others name their palette
                const int  w = cast ? q.pal & 255 : q.w, h = cast ? q.pal >> 8 : q.h;
                odd += w == 0 || h == 0 || q.w == 0 || q.h == 0 || q.u + w > scene_->atlas.sheet.w || q.v + h > scene_->atlas.sheet.h || (!cast && q.pal >= kPaletteRows);
            }
        };
        gpu_.offscreen(960, 540);
        scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = 2;
        for (int round = 0; round < 3; ++round) { // rain and night with a red card, snow, a dry day
            static constexpr int kSky[3] = { 1, 2, 0 };
            StoryRunner run;
            run.match.red = round == 0;
            run.restart(*scene_, kSky[round]);
            for (int k = 0; run.t < StoryMatch::kLoop - 0.2; ++k) {
                run.step(*scene_, 1.0 / 30.0, 960, 540);
                if (run.world.live) watch(run.world);
                if (k % 12 == 0) draw();
                water += scene_->fx.bursts_of(Soil::Water) > 0; snow += scene_->fx.bursts_of(Soil::Snow) > 0; grass += scene_->fx.bursts_of(Soil::Grass) > 0;
            }
            offsides += scene_->drama.offsides; slides += scene_->drama.slides; punches += scene_->drama.punches;
            glad += scene_->drama.slides + scene_->drama.planes + scene_->drama.fists + scene_->drama.wides + scene_->drama.pumps;
            knocks += scene_->drama.knocks; sighs += scene_->drama.sighs; falls += scene_->drama.falls;
        }
        { DemoRunner run; run.restart(*scene_, 1); while (run.t < DemoMatch::kLoop - 0.1) { run.step(*scene_, 1.0 / 30.0, 960, 540); if (run.world.live) watch(run.world); } slides += scene_->drama.slides; }
        gpu_.offscreen(kW, kH);
        auto has = [&](std::initializer_list<int> all) { for (int a : all) if (!seen.count(a)) return false; return true; };
        bool ok = find(has({ A_KNEES, A_HUG, A_CELEB_RUN, A_CELEB_JUMP }) && (seen.count(A_PLANE) || seen.count(A_FISTS) || seen.count(A_WIDE) || seen.count(A_PUMP)) && slides >= 1 && glad == 3 && late == 0, "goal: knee slide %d times, a scorer glad in his own way %d times, team mates run up and hug him; in replays and after the kick-off %d pictures of it", slides, glad, late);
        // All five ways to be glad, and the ring, in a match of its own: nobody of the demo has them all.
        std::set<int> ways; int rings = 0;
        for (uint32_t u = 1; u <= 24; ++u) {
            Drama d;
            DramaCues c;
            c.goal_side = 0; c.scorer = 5000u + u; c.live = true;
            for (int k = 0; k < 60 * 10; ++k) {
                World w = still(105.0f, 68.0f);
                w.time = 10.0 + k / 60.0; w.score_home = 1; w.count = 11; w.ball = { 54.0f, 1.0f, 0.0f, 0, 0, 0, -1, true };
                for (int i = 0; i < 11; ++i) { w.men[i] = man(i == 9 ? c.scorer : 100u + static_cast<uint32_t>(i), i ? 30.0f + static_cast<float>(i) * 1.6f : -50.0f, i ? 3.0f + static_cast<float>(i % 5) * 2.4f : 0.0f, FM3D_SIDE_HOME, i == 0); w.men[i].act = ACT_NONE; }
                c.goal_age = 0.1f + static_cast<float>(k) / 60.0f;
                d.update(1.0f / 60.0f, w, c);
                ways.insert(w.men[9].act);
            }
            rings += d.huddles;
        }
        ok &= find(ways.count(ACT_KNEES) && ways.count(ACT_PLANE) && ways.count(ACT_FISTS) && ways.count(ACT_WIDE) && ways.count(ACT_PUMP) && rings > 2 && rings < 20, "24 scorers: on the knees, with wings, both fists up, arms wide open, a fist pulled down; %d times they put their heads together in a ring", rings);
        ok &= find(card[0] > 20 && card[1] > 20, "referee: yellow card held up for %.1f s, red card for %.1f s, pointing for %.1f s", card[0] / 30.0, card[1] / 30.0, pointed / 30.0);
        ok &= find(flags > 20 && offsides == 3, "linesman: flag up %d times for offside", offsides);
        std::string missing;
        for (int a : { A_GK_READY, A_HEADER, A_SLIDE, A_THROW, A_KICK, A_VOLLEY, A_DOWN, A_SIGNAL, A_POINT }) if (!seen.count(a)) missing += std::string(" ") + anim_name(a);
        ok &= find(missing.empty() && thrown > 20, "tackles, headers, two-handed throw-ins, corner with a run-up%s%s", missing.empty() ? "" : "; never seen:", missing.c_str());
        ok &= find(has({ A_DIVE_HEAD, A_BICYCLE, A_GK_STAR, A_GK_SCOOP }), "a diving header, a kick over his own head; the keeper on one knee behind a low ball, and with arms and legs wide when there is no time left");
        auto either = [&](int l, int r) { return seen.count(l) || seen.count(r); };
        ok &= find(either(A_GK_LOW_L, A_GK_LOW_R) && either(A_GK_DIVE_L, A_GK_DIVE_R) && either(A_GK_HIGH_L, A_GK_HIGH_R), "keeper: along the grass, a dive, and into the top corner with a roll after it: the height of the ball decides");
        ok &= find(has({ A_GK_PUNCH, A_GK_CLAIM, A_GK_CATCH, A_GK_CARRY, A_GK_PUNT, A_GK_THROW }) && punches == 3, "keeper: punches one cross away and holds the other with both hands (%d times each), runs with the ball in his arms, kicks it out of his hands, rolls it out", punches);
        ok &= find(knocks == 3 && sighs >= 3 && has({ A_HEADHOLD }) && falls == 6 && has({ A_FALL }), "against the post %d times: the frame jolts, a spark, hands to the head; %d men brought down, and up again", knocks, falls);
        ok &= find((seen.count(A_BRAKE) || seen.count(A_LEAN_L) || seen.count(A_LEAN_R)) && trail > 20 && cameras > 0 && aside > 100, "heels in at a sudden stop, a trail behind %d pictures of hard shots, cameras behind the goals, neighbours a few pixels aside", trail);
        ok &= find(duels > 10 && has({ A_PASS, A_KICK }), "two men jump for the same ball; a short pass and a hard shot have a swing of their own");
        ok &= find(has({ A_SPRINT, A_IDLE, A_TIRED }), "sprint, breathing at rest, hands on the hips when out of breath%s", seen.count(A_BENT) ? " and on the knees" : "");
        ok &= find(water > 0 && snow > 0 && grass > 0 && marks > 10, "turf: splashes in the rain, powder in the snow, blades on a dry day; up to %d of %d particles in the air and %d marks on the ground", bits, TurfFx::kSlots, marks);
        ok &= find(ripple > 30 && wave > 60, "the net rippled, the stands rose in a wave after every goal");
        ok &= find(odd == 0, "%zu animations, %zu of %d poses, %d pictures: %d crashes or broken sprites", seen.size(), frames_seen.size(), poses(), pictures_, odd + selftest::g_faults.load());
        return ok;
    }

    // 5. ------------------------------------------------------------------------------------------------------
    // Men of all sizes and looks, invented ones: what the traits file says about real players is their own.
    static World gathering() {
        static constexpr uint32_t kNations[12] = { 765, 769, 771, 776, 788, 796, 1649, 1651, 1657, 354, 11, 110 };
        static constexpr uint8_t  kBody[12][2] = { { 164, 58 }, { 168, 66 }, { 171, 60 }, { 174, 72 }, { 177, 70 }, { 180, 82 }, { 183, 74 }, { 186, 80 }, { 189, 90 }, { 192, 84 }, { 196, 92 }, { 201, 94 } };
        World w = still(105.0f, 68.0f);
        w.ball.valid = false;
        w.count = 24;
        for (int i = 0; i < 24; ++i) {
            Man& m = w.men[i];
            m = man(3900000000u + static_cast<uint32_t>(i) * 977u, (static_cast<float>(i % 12) - 5.5f) * 3.2f, i < 12 ? -2.0f : 5.0f, i < 12 ? FM3D_SIDE_HOME : FM3D_SIDE_AWAY, i % 12 == 11);
            m.facing = kPi * 0.5f; m.nation = kNations[(i * 5 + i / 12) % 12]; m.cm = kBody[i % 12][0]; m.kg = kBody[i % 12][1]; m.number = static_cast<uint8_t>(i + 1);
            if (i >= 12 && i % 12 != 11) { m.kit_shirt = m.kit_socks = 0x2F63C9FFu; m.kit_shorts = 0xF4F1E6FFu; m.kit_number = 0xF4F1E6FFu; }
        }
        return w;
    }
    bool looks() {
        const TraitTable& t = scene_->traits;
        bool ok = true;
        if (t.size()) ok &= find(t.size() > 100000 && t.nations() > 100, "pixel25d_player_traits.bin: %zu players, decks of looks for %zu nations", t.size(), t.nations());
        else find(true, "no pixel25d_player_traits.bin beside the program: everybody gets a look from his nation and his id");
        // Whoever is in no file: a whole man, and the same one every time.
        int torn = 0, other = 0; std::set<int> cuts, tones, beards;
        for (uint32_t i = 0; i < 4000; ++i) {
            const WhoIs who{ 3000000000u + i * 7919u, i % 5u ? 760u + i % 60u : i, 0u, 0, 0, i % 11u == 0u };
            const Look a = look_of(who, t.size() ? &t : nullptr, nullptr), b = look_of(who, t.size() ? &t : nullptr, nullptr);
            torn += a.skin >= kSkinTones || a.hair_style >= HS_COUNT || a.hair_color >= HC_COUNT || a.beard >= BD_COUNT || a.beard_color >= HC_COUNT || a.build >= kBuilds || scene_->people.head(a, 2).w == 0 || !scene_->people.ready(a.build);
            other += a.skin != b.skin || a.hair_style != b.hair_style || a.hair_color != b.hair_color || a.beard != b.beard || a.build != b.build;
            cuts.insert(a.hair_style); tones.insert(a.skin); beards.insert(a.beard);
        }
        ok &= find(torn == 0 && other == 0 && tones.size() == static_cast<size_t>(kSkinTones), "4000 players nobody has a picture of: %d broken, %d different at a second look; %zu skin tones, %zu haircuts, %zu kinds of beard among them", torn, other, tones.size(), cuts.size(), beards.size());
        // Centimetres and kilograms on the pitch.
        auto figure = [&](int cm, int kg) { const SpriteFrame& f = scene_->people.get(A_IDLE, 0, 2, build_of(cm, kg, 1u, false)); return std::pair{ f.oy + f.img.h - f.crown, f.img.w }; };
        const int cm[6] = { 168, 175, 181, 187, 193, 201 };
        int tall[6], steps = 0;
        for (int i = 0; i < 6; ++i) { tall[i] = figure(cm[i], cm[i] * cm[i] * 23 / 10000).first; steps += i && tall[i] == tall[i - 1] + 1; }
        const int slim = figure(181, 68).second, broad = figure(181, 88).second;
        ok &= find(steps == 5 && slim < broad, "168 cm: %d px, 181 cm: %d px, 201 cm: %d px; at 181 cm 68 kg are %d px wide, 88 kg %d px", tall[0], tall[2], tall[5], slim, broad);
        // Dressed once: a whole match, two substitutes, no second look at anybody.
        plain(false);
        scene_->options.cast = false;
        StoryRunner run;
        run.restart(*scene_, 0);
        run.run_to(*scene_, 0.5, kW, kH); shot();
        const int first = scene_->looks_made();
        for (int k = 0; k < 40; ++k) { run.run_to(*scene_, 0.5 + k * 1.3, kW, kH); scene_->draw(gpu_, kW, kH); }
        const int during = scene_->looks_made() - first;
        World w = scene_->world();
        w.men[3].uid += 5u; w.men[14].uid += 5u;
        scene_->update(0.016f, w, kW, kH); scene_->draw(gpu_, kW, kH);
        const int swapped = scene_->looks_made() - first - during;
        ok &= find(during == 0 && swapped >= 2 && swapped <= 4, "looks are put together when a man comes on: %d more during the match, %d with two substitutes, the armband handed on included", during, swapped);
        return ok;
    }

    // 6. ------------------------------------------------------------------------------------------------------
    // The same men on the same grass in 2006 and in 2024. Nothing of the later picture may depend on the earlier one.
    bool seasons() {
        bool ok = true;
        const TraitTable& t = scene_->traits_then;
        if (t.size()) ok &= find(t.size() > 100000 && t.nations() >= 80, "pixel25d_player_traits_retro.bin: %zu players of 2005 to 2008, decks of looks for %zu nations", t.size(), t.nations());
        else find(true, "no pixel25d_player_traits_retro.bin beside the program: up to 2014 everybody looks as he does today");
        for (const auto& [table, name] : { std::pair{ &scene_->traits_99, "1999" }, { &scene_->traits_13, "2013" } })
            if (table->size()) ok &= find(table->size() > 50000 && table->nations() >= 80, "pixel25d_player_traits_%s.bin: %zu players, decks of looks for %zu nations", name, table->size(), table->nations());
        find(true, "pixel25d_leaders.bin: %zu men; the one the others listen to most wears the armband", scene_->leaders.size());
        int right = 0;
        for (int y = 1990; y <= 2060; ++y) right += Season{ y, Season::Asked }.style() == (y <= 2004 ? Style::Nineties : (y <= 2014 ? Style::Thousands : Style::Today));
        GameDate mine{ 250, 2006 }, got;
        const bool read = read_game_date(GetCurrentProcessId(), got, reinterpret_cast<uintptr_t>(&mine)) && got.year == 2006 && got.sane(9) && !got.sane(3);
        ok &= find(right == 71 && !Season{}.retro() && read, "the years up to 2004 are one style, 2005 to 2014 another, 2015 and later, or none at all, today; four bytes of another program can be read, and a date that does not fit the month is none");

        plain(false);
        scene_->options.cast = false; scene_->options.snap = true;
        World w = gathering();
        w.ball = { 0.0f, 1.4f, 0.0f, 0, 0, 0, -1, true };
        ImageRgba img[4]; int bands[4] = {}, ball[4] = {}, made[4] = {}, odd = 0; std::set<uint32_t> boots[4];
        for (int k = 0; k < 4; ++k) { // 2024, 2006, 2024 again, and a year nobody knows
            scene_->season = k == 3 ? Season{} : Season{ k == 1 ? 2006 : 2024, Season::Asked };
            scene_->reset(); w.time += 1.0;
            for (int i = 0; i < 4; ++i) { w.time += 0.016; scene_->update(0.016f, w, kW, kH); }
            scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = 5; scene_->camera.place({ 0.0f, 0.0f });
            const int before = scene_->looks_made();
            img[k] = shot(); made[k] = scene_->looks_made() - before;
            for (int i = 0; i < w.count; ++i) { const Kit q = scene_->dress(w.men[i]); bands[k] += q.captain; boots[k].insert(rgba8(q.boots) ^ (q.two_tone ? rgba8(q.boot_trim) * 31u : 0u)); }
            for (const Inst& q : scene_->instances()) for (int then = 0; then < PropBank::kBalls; ++then) for (const auto& d : scene_->props.ball[then]) for (const AtlasRect& r : d) if (q.pal == ROW_PROPS && q.u == r.x && q.v == r.y && q.w == r.w) ball[k] = then + 1;
            for (const Inst& q : scene_->instances()) if (!(q.flags & IF_SOLID)) odd += q.w == 0 || q.h == 0;
        }
        int differ = 0, again = 0, unknown = 0;
        for (size_t i = 0; i < img[0].px.size(); ++i) { differ += img[0].px[i] != img[1].px[i]; again += img[0].px[i] != img[2].px[i]; unknown += img[0].px[i] != img[3].px[i]; }
        ok &= find(differ > 4000 && again == 0 && unknown == 0 && odd == 0, "24 men in 2006 and in 2024: %d pixels differ; back in 2024 %d, and without a year %d", differ, again, unknown);
        ok &= find(ball[1] == 2 && ball[0] == 1 && ball[2] == 1 && ball[3] == 1 && boots[0] == boots[2] && boots[0] == boots[3] && boots[0] != boots[1], "the ball and the boots change with the year: %zu kinds of boots then, %zu today", boots[1].size(), boots[0].size());
        ok &= find(made[1] == 24 && made[2] == 24 && made[3] == 0, "everybody is dressed afresh when the year changes (%d, %d), and only then (%d)", made[1], made[2], made[3]);
        ok &= find(scene_->leaders.size() ? bands[0] == 2 && bands[1] == 2 : bands[0] == 0, "%d captains on the pitch", bands[1]);
        scene_->season = {};
        return ok;
    }

    // 7. ------------------------------------------------------------------------------------------------------
    void count_objects(int i) {
        gdi_[i] = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS); user_[i] = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &handles_[i]);
    }
    bool performance() {
        bool ok = true;
        plain(false);
        struct Look { const char* what; Camera::Mode mode; int zoom; };
        for (const Look& l : { Look{ "evening rain, 52,000 seats, broadcast camera", Camera::Broadcast, 3 }, Look{ "the same, the whole ground in the picture", Camera::Wide, 2 } }) {
            StoryRunner run;
            run.restart(*scene_, 1);
            scene_->camera.mode = l.mode; scene_->camera.base_zoom = l.zoom;
            run.run_to(*scene_, 28.0, kW, kH);
            Stats cost;
            int   slow = 0;
            const double t0 = now_seconds();
            for (int i = 0; i < 600; ++i) { // the penalty, the goal and the celebration
                const double a = now_seconds();
                run.step(*scene_, 1.0 / 60.0, kW, kH);
                scene_->draw(gpu_, kW, kH);
                gpu_.flush();
                double ms = (now_seconds() - a) * 1000.0;
                Gpu::Timing g = gpu_.gpu_time();
                for (int spin = 0; !g.valid && spin < 200000; ++spin) { YieldProcessor(); g = gpu_.gpu_time(); } // one frame in flight, like a real display
                if (g.valid) ms += g.gpu_ms;
                if (i > 5) { cost.add(ms); slow += ms > 1000.0 / 60.0; }
            }
            const double fps = 600.0 / (now_seconds() - t0), p99 = cost.pct(0.99);
            ok &= find(p99 < 1000.0 / 60.0 && slow <= 3 && fps >= 60.0, "600 frames at 1920x1080, %s: %.2f ms a frame, 99%% below %.2f ms, %.0f frames a second without a display to wait for (needed: 60)", l.what, cost.mean(), p99, fps);
        }
        // F10 on, off, on, and Tab: the real loop of the mode in the game, against a game of our own.
        {
            selftest::FakeGame game;
            AppOptions o;
            App        app;
            const bool up = game.start(inst_);
            o.attach = true; o.claim = false; o.shm = game.shm_name; o.extra = game.extra_name; o.warp = opt_.warp;
            const int code = up ? app.run_attached(inst_, o) : -1;
            game.stop(inst_);
            const App::Numbers& n = app.numbers;
            ok &= find(up && code == 0 && n.shows == 2 && n.frames > 60 && n.folds == 1 && !game.viewer_wrote(), "F9/F10: the picture came %d times and went as often, %d frames, Tab folded the statistics %d time, nothing written into the game's memory", n.shows, n.frames, n.folds);
        }
        // Start and stop everything again and again: nothing may stay.
        Com<IDXGIInfoQueue> queue; Com<IDXGIDebug> debug;
        const HMODULE dll = LoadLibraryExW(L"dxgidebug.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        using GetFn = HRESULT(WINAPI*)(REFIID, void**);
        const GetFn get = dll ? reinterpret_cast<GetFn>(reinterpret_cast<void*>(GetProcAddress(dll, "DXGIGetDebugInterface"))) : nullptr;
        const bool  layer = get && SUCCEEDED(get(IID_PPV_ARGS(queue.put()))) && SUCCEEDED(get(IID_PPV_ARGS(debug.put())));
        static constexpr GUID kAll = { 0xe48ae283, 0xda80, 0x490b, { 0x87, 0xe6, 0x43, 0xe9, 0xa9, 0xcf, 0xda, 0x08 } };
        gpu_.shutdown();
        ULONG left = 0;
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc); wc.lpfnWndProc = DefWindowProcW; wc.hInstance = inst_; wc.lpszClassName = L"Pixel25DSelfTestLeak";
        RegisterClassExW(&wc);
        for (int i = 0; i < 14; ++i) {
            if (i == 4) count_objects(0); // by now the driver has loaded what it keeps
            const HWND hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 640, 400, nullptr, nullptr, inst_, nullptr); // never shown
            {
                Gpu g;
                const bool up = (g.init(opt_.warp, layer) || g.init(opt_.warp, false)) && g.attach(hwnd) && scene_->upload(g);
                StoryRunner run;
                run.restart(*scene_, i % kDemoWeatherCount);
                run.run_to(*scene_, 0.4, 640, 400);
                for (int k = 0; up && k < 12; ++k) { run.step(*scene_, 0.25, 640, 400); scene_->draw(g, 640, 400); g.present(false); }
                left += up ? g.shutdown() : 1u;
            }
            DestroyWindow(hwnd);
        }
        count_objects(1);
        int alive = 0;
        if (layer) {
            queue->ClearStoredMessages(kAll);
            debug->ReportLiveObjects(kAll, static_cast<DXGI_DEBUG_RLO_FLAGS>(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
            for (UINT64 i = 0; i < queue->GetNumStoredMessages(kAll); ++i) {
                SIZE_T size = 0;
                queue->GetMessage(kAll, i, nullptr, &size);
                std::vector<uint8_t> raw(size);
                auto* m = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(raw.data());
                alive += SUCCEEDED(queue->GetMessage(kAll, i, m, &size)) && m->Severity <= DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING;
            }
        }
        UnregisterClassW(wc.lpszClassName, inst_);
        const int dgdi = static_cast<int>(gdi_[1]) - static_cast<int>(gdi_[0]), duser = static_cast<int>(user_[1]) - static_cast<int>(user_[0]);
        ok &= find(dgdi <= 0 && duser <= 0, "dGDI=%+d, dUSER=%+d after ten more starts and stops (handles %lu -> %lu)", dgdi, duser, handles_[0], handles_[1]);
        ok &= find(left == 0 && alive == 0, "Direct3D 11: %lu references left, %d objects alive%s", left, alive, layer ? " by its own debug layer" : " (no debug layer here, references only)");
        ok &= find(selftest::g_faults.load() == 0, "VEH_FAULTS=%d", selftest::g_faults.load());
        // The pictures that follow need the card once more.
        ok &= find(gpu_.init(opt_.warp, false) && gpu_.offscreen(kW, kH) && scene_->upload(gpu_), "and it starts again");
        return ok;
    }

    // 8. --------------------------------------------------------------------------------------------------------
    void save(const wchar_t* name, const ImageRgba& img) {
        const bool ok = write_png(opt_.self_test + L"\\" + name, img);
        saved_ += ok;
        say("[%s] %ls, %dx%d\n", ok ? "SAVED" : "FAILED", name, img.w, img.h);
    }
    template <class Run> ImageRgba at(Run& run, double t, int w, int h, int zoom, Vec2 look, bool hud) {
        plain(!hud);
        scene_->options.snap = true;
        scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = zoom;
        run.run_to(*scene_, t, w, h);
        scene_->camera.place(look);
        return shot();
    }
    void pictures() {
        using namespace selftest;
        const uint32_t cream = rgba8(hex(0xF4ECD9)), dark = rgba8(hex(0x2A2430)), gold = rgba8(hex(0xF2C255));
        { // both goals from close by, the painted line carried on to the edges of the picture
            gpu_.offscreen(kW / 2, kH);
            StoryRunner run;
            run.restart(*scene_, 0);
            const float hl = 420.0f;
            ImageRgba half[2] = { at(run, 3.0, kW / 2, kH, 8, { -hl + 9.0f, -14.0f }, false), at(run, 32.83, kW / 2, kH, 8, { hl - 9.0f, -14.0f }, false) };
            for (int g = 0; g < 2; ++g) {
                ImageRgba& i = half[g];
                const int x = kW / 4 + (g ? 9 : -9) * 8;
                for (int s : { 0, 1 }) for (int y = 0; y < 44; ++y) for (int q : { -9, 8 }) i.px[i.at(x + q, s ? kH - 1 - y : y)] = rgba8(hex(0xE4574E)); // marks on either side of the line
                char t[64];
                std::snprintf(t, sizeof(t), g ? "RIGHT GOAL  X=105 M  DELTA %d PX" : "LEFT GOAL  X=0  DELTA %d PX", delta_);
                plate(i, 20, 20, text_width(t) * 3 + 30, 41, dark); stamp(i, t, 35, 30, 3, cream);
            }
            save(L"1_goals_on_the_byline.png", beside(half[0], half[1]));
        }
        gpu_.offscreen(kW, kH);
        { // an evening in a ground for fifty thousand, just after the goal
            StoryRunner run;
            run.restart(*scene_, 3);
            save(L"2_evening_52000_flags_banners.png", at(run, 36.1, kW, kH, 2, { 140.0f, -166.0f }, true));
        }
        { // joy of two kinds, and a card
            gpu_.offscreen(kW / 3, kH);
            DemoRunner attack; attack.restart(*scene_, 3);
            ImageRgba knees = at(attack, 12.0, kW / 3, kH, 5, { 384.0f, -160.0f }, false);
            StoryRunner run; run.restart(*scene_, 3);
            ImageRgba card = at(run, 12.0, kW / 3, kH, 5, { -8.0f, -92.0f }, false);
            ImageRgba wings = at(run, 38.1, kW / 3, kH, 5, { 384.0f, -178.0f }, false);
            static constexpr const char* kWay[5] = { "KNEE SLIDE", "PLANE", "FISTS UP", "ARMS WIDE", "FIST PUMP" };
            const char* how = kWay[Drama::way_of(scene_->scorer())];
            for (auto [i, t] : { std::pair{ &knees, "KNEE SLIDE" }, { &wings, how }, { &card, "YELLOW CARD" } }) { plate(*i, 20, 20, text_width(t) * 3 + 30, 41, dark); stamp(*i, t, 35, 30, 3, gold); }
            save(L"3_celebration_and_card.png", beside(beside(knees, wings), card));
        }
        gpu_.offscreen(kW, kH);
        { // a sliding tackle in the rain
            StoryRunner run;
            run.restart(*scene_, 1);
            save(L"4_rain_splashes.png", at(run, 9.32, kW, kH, 5, { -4.0f, -92.0f }, true));
        }
        { // who can be told from whom
            plain(true);
            scene_->options.cast = false; scene_->options.snap = true;
            World w = gathering();
            for (const int year : { 2024, 2006 }) { // and the same men twenty years ago
                scene_->season = { year, Season::Asked };
                scene_->reset();
                for (int k = 0; k < 4; ++k) { w.time += 0.016; scene_->update(0.016f, w, kW, kH); }
                scene_->camera.mode = Camera::Broadcast; scene_->camera.base_zoom = 6; scene_->camera.place({ 0.0f, 0.0f });
                ImageRgba img = shot();
                for (int i = 0; i < 24; ++i) {
                    char s[24];
                    std::snprintf(s, sizeof(s), "%d/%d", w.men[i].cm, w.men[i].kg);
                    const int x = kW / 2 + iround(w.men[i].x * kPxX * 6.0f), y = kH / 2 + iround(w.men[i].y * kPxY * 6.0f) + 24, tw = text_width(s) * 3;
                    plate(img, x - tw / 2 - 8, y, tw + 16, 33, dark); stamp(img, s, x - tw / 2, y + 6, 3, cream);
                }
                const std::string t = std::to_string(year);
                plate(img, 20, 20, text_width(t.c_str()) * 5 + 40, 61, dark); stamp(img, t.c_str(), 40, 33, 5, gold);
                save(year == 2024 ? L"5_heights_haircuts_beards.png" : L"6_the_same_men_in_2006.png", img);
            }
            scene_->season = {};
        }
    }

    AppOptions             opt_;
    HINSTANCE              inst_ = nullptr;
    Gpu                    gpu_;
    std::unique_ptr<Scene> scene_;
    std::vector<Anchor>    anchors_;
    std::string            report_, findings_;
    int                    passed_ = 0, saved_ = 0, delta_ = 0;
    DWORD                  gdi_[2] = {}, user_[2] = {}, handles_[2] = {};
};

inline int run_self_test(HINSTANCE inst, const AppOptions& o) {
    if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN && AttachConsole(ATTACH_PARENT_PROCESS)) { // started by hand from a console
        std::FILE* f = nullptr;
        if (freopen_s(&f, "CONOUT$", "w", stdout) == 0) std::printf("\n");
    }
    auto test = std::make_unique<SelfTest>();
    return test->run(inst, o);
}

} // namespace px
