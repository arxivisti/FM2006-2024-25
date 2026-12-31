// =============================================================================
// app.h - window, keyboard, the main loop and the unattended modes.
// CC0-1.0.
// =============================================================================
#pragma once

#include <memory>

#include "extra.h"
#include "gpu.h"
#include "overlay.h"
#include "png.h"
#include "sample.h"
#include "scene.h"
#include "sheet.h"
#include "shm_client.h"
#include "showcase.h"
#include "story.h"

#include <mmsystem.h>
#include <shellapi.h>

namespace px {

inline constexpr char kVersion[] = "2.4";

struct AppOptions {
    bool         showcase = false, classic = false; // thirty seconds of what is new; a camera that never leans in
    bool         demo = false, attach = false, bench = false, warp = false, claim = true, hidden = false, behind = false, bad = false;
    int          russian = -1; // -1: whatever the game says
    std::wstring self_test, anchors;
    std::wstring capture, shm = FM3D_SHM_NAME, extra = PX25_NAME, appearance, traits, traits_then, leaders, db, report, sequence, waiting, shots, film;
    std::string  home = "HOME", away = "AWAY";
    std::wstring home_as, away_as; // the same as they were typed
    int          frames = 0, weather = -1, zoom = 0, mode = 0, year = 0;
    double       from = 0.0, to = 0.0;
    int          width = 0, height = 0;
};

inline std::string narrow(const wchar_t* w) {
    char buf[128] = {};
    WideCharToMultiByte(CP_UTF8, 0, w, -1, buf, sizeof(buf) - 1, nullptr, nullptr);
    return buf;
}

inline AppOptions parse_options(const wchar_t* line) {
    AppOptions o;
    int        n    = 0;
    LPWSTR*    argv = CommandLineToArgvW(line, &n);
    for (int i = 1; argv && i < n; ++i) {
        const std::wstring a = argv[i];
        auto next = [&]() -> const wchar_t* { if (i + 1 < n) return argv[++i]; o.bad = true; return L""; };
        if (a == L"--demo") o.demo = true;
        else if (a == L"--showcase") o.demo = o.showcase = true;
        else if (a == L"--film") o.film = next();       // the showcase picture by picture, as raw RGBA: "-" is the standard output, see tools/make_showcase.py
        else if (a == L"--shots") o.shots = next();     // and one picture of every scene
        else if (a == L"--classic-camera") o.classic = true;
        else if (a == L"--attach") o.attach = true; // the game starts us like this on F10
        else if (a == L"--capture") o.capture = next();
        else if (a == L"--bench") o.bench = true;
        else if (a == L"--home") { o.home_as = next(); o.home = pixel_text(narrow(o.home_as.c_str()).c_str(), 14).str(); }
        else if (a == L"--away") { o.away_as = next(); o.away = pixel_text(narrow(o.away_as.c_str()).c_str(), 14).str(); }
        else if (a == L"--lang") { const std::wstring l = next(); o.russian = l == L"ru"; o.bad = o.bad || (l != L"ru" && l != L"en"); }
        else if (a == L"--self-test") { o.self_test = i + 1 < n && argv[i + 1][0] != L'-' ? argv[++i] : L"self_test"; }
        else if (a == L"--anchors") o.anchors = next();
        else if (a == L"--appearance") o.appearance = next();
        else if (a == L"--traits") o.traits = next();
        else if (a == L"--traits-retro") o.traits_then = next();
        else if (a == L"--leaders") o.leaders = next();
        else if (a == L"--year") { o.year = _wtoi(next()); o.bad = o.bad || o.year < 1990 || o.year > 2150; } // whatever the game says
        else if (a == L"--db") o.db = next(); // the folder with server_db.dat and lang_db.dat
        else if (a == L"--no-claim") o.claim = false;
        else if (a == L"--zoom") o.zoom = clampv(_wtoi(next()), 2, 4);
        else if (a == L"--camera") o.mode = clampv(_wtoi(next()), 0, 2);
        else if (a == L"--weather") o.weather = clampv(_wtoi(next()), 0, kDemoWeatherCount - 1);
        // Below: for tests only.
        else if (a == L"--shm") o.shm = next();
        else if (a == L"--extra") o.extra = next();
        else if (a == L"--frames") o.frames = _wtoi(next());
        else if (a == L"--hidden") o.hidden = true;
        else if (a == L"--behind") o.behind = true; // a real window, but under all others and without the focus
        else if (a == L"--warp") o.warp = true;
        else if (a == L"--report") o.report = next();
        else if (a == L"--sequence") o.sequence = next();
        else if (a == L"--waiting") o.waiting = next();
        else if (a == L"--from") o.from = _wtof(next());
        else if (a == L"--to") o.to = _wtof(next());
        else if (a == L"--size") { o.width = _wtoi(next()); o.height = _wtoi(next()); }
        else o.bad = true;
    }
    if (argv) LocalFree(argv);
    if (o.attach) { // the game passes no options on, so the rehearsal leaves its wishes in the environment
        wchar_t v[MAX_PATH] = {};
        if (GetEnvironmentVariableW(L"PIXEL25D_REPORT", v, MAX_PATH)) o.report = v;
        if (GetEnvironmentVariableW(L"PIXEL25D_SHOTS", v, MAX_PATH)) o.shots = v;
        if (GetEnvironmentVariableW(L"PIXEL25D_DB", v, MAX_PATH)) o.db = v;
        if (GetEnvironmentVariableW(L"PIXEL25D_YEAR", v, MAX_PATH)) o.year = _wtoi(v);
    }
    return o;
}

inline std::wstring exe_dir() {
    wchar_t p[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, p, MAX_PATH - 1);
    std::wstring s(p);
    return s.substr(0, s.find_last_of(L'\\') + 1);
}

inline void load_looks(Scene& scene, const AppOptions& o) {
    if (!o.traits_then.empty()) scene.traits_then.load(o.traits_then);
    else scene.traits_then.load(exe_dir() + L"assets\\pixel25d_player_traits_retro.bin");
    scene.traits_99.load(exe_dir() + L"assets\\pixel25d_player_traits_1999.bin"); // every season has the faces of its own pictures
    scene.traits_13.load(exe_dir() + L"assets\\pixel25d_player_traits_2013.bin");
    scene.leaders.load(o.leaders.empty() ? exe_dir() + L"assets\\pixel25d_leaders.bin" : o.leaders);
    if (!o.traits.empty()) scene.traits.load(o.traits);
    else if (!scene.traits.load(exe_dir() + L"assets\\pixel25d_player_traits.bin")) scene.traits.load(exe_dir() + L"pixel25d_player_traits.bin");
    if (!o.appearance.empty()) { scene.looks.load(o.appearance); return; }
    if (!scene.looks.load(exe_dir() + L"assets\\player_appearance.bin")) scene.looks.load(exe_dir() + L"player_appearance.bin");
}

// Years and nicknames of the clubs, out of the database of the game this viewer lies in. Read
// beside the drawing of the sprites and over before the first picture.
class ClubLoader {
public:
    ClubLoader(ClubBook& book, const AppOptions& o, const Calendar& c) : thread_([&book, folder = (o.db.empty() ? c.databases() : o.db) + L"\\"] { try { book.open(folder); } catch (...) {} }) {} // no memory, no book: the banners do without it
    ~ClubLoader() { thread_.join(); }
    ClubLoader(const ClubLoader&) = delete;
    ClubLoader& operator=(const ClubLoader&) = delete;
private:
    std::thread thread_;
};

struct WaitWords { const char *title, *hint, *hidden, *odd, *reads; };
inline constexpr WaitWords kWait[2] = {
    { "Waiting for FM 2006 match", "In the match press F10 to send telemetry", "Connected. The pitch is hidden right now", "Unknown telemetry version", "This viewer reads version 2" },
    { "Жду матча FM 2006", "В матче нажмите F10, чтобы пошла телеметрия", "Связь есть. Поле сейчас скрыто", "Неизвестная версия телеметрии", "Эта программа читает версию 2" },
};

inline void dress_demo(Scene& s) {
    s.options.cast = true;
    s.options.home = "PIXELTON";
    s.options.away = "BYTEHAM";
    s.options.home_pattern = KitPattern::Stripes;
}

// Runs a scripted match through the whole pipeline at a fixed rate, without a clock.
template <class Match> struct Runner {
    Match          match;
    SnapshotBuffer buffer;
    World          world;
    double         t = 0.0;

    void restart(Scene& scene, int weather) { match.weather = weather; match.restart(); buffer.reset(); scene.reset(); t = 0.0; }
    void step(Scene& scene, double dt, int w, int h) {
        t += dt;
        match.advance(t, [&](const Fm3dMatchFrame& f, double at) { buffer.push(f, at); });
        if (buffer.sample(t, dt, world)) scene.update(static_cast<float>(dt), world, w, h);
    }
    void run_to(Scene& scene, double until, int w, int h) { while (t + 1.0e-9 < until) step(scene, 1.0 / 60.0, w, h); }
};
using DemoRunner  = Runner<DemoMatch>;
using StoryRunner = Runner<StoryMatch>;

// The film: sixty pictures a second, one after the other, however long each of them takes. Whoever
// reads them makes a video of it. Beside it lies one picture of every scene.
inline int run_film(const AppOptions& o) {
    const int W = o.width ? o.width : 1920, H = o.height ? o.height : 1080;
    Gpu       gpu;
    auto      scene = std::make_unique<Scene>();
    if (!gpu.init(o.warp, false) || !gpu.offscreen(W, H)) return 2;
    scene->build_art();
    scene->finish_art();
    if (scene->atlas.overflow || scene->people.overflow() || !scene->upload(gpu)) return 3;
    const HANDLE out = o.film == L"-" ? GetStdHandle(STD_OUTPUT_HANDLE) : CreateFileW(o.film.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (!out || out == INVALID_HANDLE_VALUE) return 5;
    if (!o.shots.empty()) CreateDirectoryW(o.shots.c_str(), nullptr);
    static constexpr struct { const wchar_t* name; double at; } kShot[ShowcaseMatch::kScenes] = { { L"scene1_retro_day.png", 5.2 }, { L"scene2_floodlights_rain.png", 5.2 }, { L"scene3_goal.png", 2.85 }, { L"scene4_winter.png", 2.40 } };
    Showcase show;
    show.russian = o.russian == 1;
    int  code = 0;
    ImageRgba img;
    for (int k = 0; k < ShowcaseMatch::kScenes && !code; ++k) {
        show.begin(*scene, k, W, H);
        for (bool shot = false; !show.over() && !code; show.step(*scene, 1.0 / 60.0, W, H)) {
            scene->draw(gpu, W, H);
            if (!gpu.read_back(img)) { code = 4; break; }
            const uint8_t* p = reinterpret_cast<const uint8_t*>(img.px.data());
            for (size_t left = img.px.size() * 4u; left && !code;) {
                DWORD done = 0;
                if (!WriteFile(out, p, static_cast<DWORD>(std::min<size_t>(left, 1u << 22)), &done, nullptr) || !done) code = 5;
                p += done; left -= done;
            }
            if (!shot && show.shown() >= kShot[k].at - 1.0e-6) { shot = true; if (!o.shots.empty() && !write_png(o.shots + L"\\" + kShot[k].name, img)) code = 6; }
        }
    }
    if (o.film != L"-") CloseHandle(out);
    return code;
}

// What the window shows with --demo: the attack, then the six other passages, and round again.
struct Show {
    DemoRunner  attack;
    StoryRunner story;
    bool        second = false;
    int         weather = 0;
    void restart(Scene& s, int w) { weather = w; second = false; attack.restart(s, w); }
    void step(Scene& s, double dt, int w, int h, bool changing) { // changing: another weather every time
        if (!second && attack.t + dt >= DemoMatch::kLoop) { second = true; if (changing) weather = (weather + 1) % kDemoWeatherCount; story.restart(s, weather); }
        else if (second && story.t + dt >= StoryMatch::kLoop) { if (changing) weather = (weather + 1) % kDemoWeatherCount; second = false; attack.restart(s, weather); }
        attack.match.weather = story.match.weather = weather;
        if (second) story.step(s, dt, w, h); else attack.step(s, dt, w, h);
    }
};

inline int run_capture(const AppOptions& o) {
    constexpr int W = 1920, H = 1080;
    Gpu   gpu;
    auto  scene = std::make_unique<Scene>();
    CreateDirectoryW(o.capture.c_str(), nullptr);
    if (!gpu.init(o.warp, false) || !gpu.offscreen(W, H)) { std::printf("Direct3D failed: 0x%08lX\n%s\n", static_cast<unsigned long>(gpu.last_error()), gpu.compile_log().c_str()); return 2; }
    scene->build_art();
    dress_demo(*scene);
    if (o.year) scene->season = { o.year, Season::Asked };
    scene->finish_art();
    scene->options.snap = true;
    if (scene->atlas.overflow || scene->people.overflow() || !scene->upload(gpu)) return 3;

    int  failed = 0;
    auto save = [&](const wchar_t* name) {
        ImageRgba img;
        const bool ok = gpu.read_back(img) && write_png(o.capture + L"\\" + name, img);
        failed += !ok;
        std::printf("%s %ls\n", ok ? "saved" : "FAILED", name);
    };
    draw_sprite_sheet(gpu, *scene, W, H, 3);
    save(L"shot1_sprite_sheet.png");
    draw_sprite_sheet(gpu, *scene, W, H, 3, 1);
    save(L"shot5_who_is_who.png");
    draw_sprite_sheet(gpu, *scene, W, H, 3, 2);
    save(L"shot6_saves_and_misses.png");
    draw_sprite_sheet(gpu, *scene, W, H, 3, 3);
    save(L"shot7_then_and_now.png");
    if (!scene->upload(gpu)) return 3;

    DemoRunner run;
    struct Shot { const wchar_t* name; int weather; double at; Camera::Mode mode; int zoom; };
    static constexpr Shot kShots[] = {
        { L"shot2_broadcast_action.png", 0, 2.62, Camera::Wide, 3 },
        { L"shot3_goal_moment.png", 0, 8.25, Camera::Broadcast, 4 },
        { L"shot4_night_rain.png", 1, 5.75, Camera::Broadcast, 3 },
    };
    for (const Shot& s : kShots) {
        scene->camera.mode = s.mode;
        scene->camera.base_zoom = s.zoom;
        run.restart(*scene, s.weather);
        run.run_to(*scene, s.at, W, H);
        scene->draw(gpu, W, H);
        save(s.name);
    }
    std::printf("device: %ls\n", gpu.adapter_name().c_str());
    return failed ? 4 : 0;
}

// Numbered frames of any stretch of the demo: for film strips and clips.
inline int run_sequence(const AppOptions& o) {
    const int W = o.width ? o.width : 1280, H = o.height ? o.height : 720;
    Gpu       gpu;
    auto      scene = std::make_unique<Scene>();
    CreateDirectoryW(o.sequence.c_str(), nullptr);
    if (!gpu.init(o.warp, false) || !gpu.offscreen(W, H)) return 2;
    scene->build_art();
    dress_demo(*scene);
    scene->finish_art();
    scene->options.snap = true;
    if (!scene->upload(gpu)) return 3;
    scene->camera.mode = static_cast<Camera::Mode>(o.mode);
    scene->camera.base_zoom = o.zoom ? o.zoom : Camera::natural_zoom(H);
    DemoRunner run;
    run.restart(*scene, std::max(o.weather, 0));
    run.run_to(*scene, o.from, W, H);
    const int every = std::max(1, o.frames);
    for (int n = 0, k = 0; run.t <= o.to; ++k) {
        if (k % every == 0) {
            wchar_t name[32];
            std::swprintf(name, 32, L"\\f%04d.png", n++);
            scene->draw(gpu, W, H);
            ImageRgba img;
            if (!gpu.read_back(img) || !write_png(o.sequence + name, img)) return 4;
        }
        run.step(*scene, 1.0 / 60.0, W, H);
    }
    return 0;
}

// The waiting screen as a picture.
inline int run_waiting(const AppOptions& o) {
    const int W = o.width ? o.width : 1920, H = o.height ? o.height : 1080;
    Gpu       gpu;
    auto      scene = std::make_unique<Scene>();
    if (!gpu.init(o.warp, false) || !gpu.offscreen(W, H)) return 2;
    scene->build_art();
    if (!scene->upload(gpu)) return 3;
    scene->camera.base_zoom = Camera::natural_zoom(H);
    const WaitWords& words = kWait[o.russian == 1];
    scene->draw_waiting(gpu, W, H, static_cast<float>(o.from), pixel_text(words.title).c_str(), pixel_text(words.hint).c_str());
    ImageRgba img;
    return gpu.read_back(img) && write_png(o.waiting, img) ? 0 : 4;
}

struct Stats {
    std::vector<double> v;
    void   add(double x) { v.push_back(x); }
    double mean() const { double s = 0; for (double x : v) s += x; return v.empty() ? 0.0 : s / static_cast<double>(v.size()); }
    double pct(double q) { if (v.empty()) return 0.0; std::sort(v.begin(), v.end()); return v[static_cast<size_t>(q * static_cast<double>(v.size() - 1))]; }
};

inline int run_bench(const AppOptions& o) {
    const int W = o.width ? o.width : 1920, H = o.height ? o.height : 1080;
    Gpu       gpu;
    auto      scene = std::make_unique<Scene>();
    if (!gpu.init(o.warp, false) || !gpu.offscreen(W, H)) return 2;
    const double a0 = now_seconds();
    scene->build_art();
    const double art = (now_seconds() - a0) * 1000.0;
    dress_demo(*scene);
    scene->finish_art();
    const double all = (now_seconds() - a0) * 1000.0;
    if (!scene->upload(gpu)) return 3;
    std::string json = "{\n  \"device\": \"" + narrow(gpu.adapter_name().c_str()) + "\", \"width\": " + std::to_string(W) + ", \"height\": " + std::to_string(H) + ", \"art_ms\": " + std::to_string(art) + ", \"all_figures_ms\": " + std::to_string(all) + ",\n  \"scenes\": [\n";
    struct Case { const char* name; int weather; Camera::Mode mode; int year = 0; };
    static constexpr Case kCases[] = { { "day, broadcast", 0, Camera::Broadcast }, { "night rain, broadcast", 1, Camera::Broadcast }, { "night rain, wide", 1, Camera::Wide }, { "snow, close", 2, Camera::Close },
                                      { "1999, day, broadcast", 0, Camera::Broadcast, 1999 }, { "1999, night rain, wide", 1, Camera::Wide, 1999 }, { "2008, day, broadcast", 0, Camera::Broadcast, 2008 }, { "2025, day, broadcast", 0, Camera::Broadcast, 2025 } };
    DemoRunner run;
    bool       first = true;
    for (const Case& c : kCases) {
        scene->camera.mode = c.mode;
        scene->camera.base_zoom = Camera::natural_zoom(H);
        run.restart(*scene, c.weather);
        scene->season = c.year ? Season{ c.year, Season::Asked } : Season{};
        Stats  cpu, card;
        size_t most = 0;
        for (int i = 0; i < 900; ++i) { // the whole episode
            const double t0 = now_seconds();
            run.step(*scene, 1.0 / 60.0, W, H);
            scene->draw(gpu, W, H);
            gpu.flush();
            const double t1 = now_seconds();
            most = std::max(most, scene->sprites());
            if (i > 20) cpu.add((t1 - t0) * 1000.0);
            Gpu::Timing g = gpu.gpu_time();
            for (int spin = 0; !g.valid && spin < 20000; ++spin) { YieldProcessor(); g = gpu.gpu_time(); } // one frame in flight, like a real display
            if (g.valid && i > 20) card.add(g.gpu_ms);
        }
        char line[400];
        std::snprintf(line, sizeof(line), "    %s{\"scene\": \"%s\", \"cpu_ms\": %.3f, \"cpu_p95\": %.3f, \"cpu_p99\": %.3f, \"cpu_max\": %.3f, \"gpu_ms\": %.3f, \"gpu_p95\": %.3f, \"gpu_p99\": %.3f, \"sprites\": %zu}\n",
                      first ? "" : ",", c.name, cpu.mean(), cpu.pct(0.95), cpu.pct(0.99), cpu.pct(1.0), card.mean(), card.pct(0.95), card.pct(0.99), most);
        json += line;
        first = false;
    }
    // The four scenes of the showcase, the lively camera and all: how many pictures a second there would be if nobody waited for the display.
    Showcase show;
    for (int k = 0; k < ShowcaseMatch::kScenes; ++k) {
        show.begin(*scene, k, W, H);
        Stats  cpu, card;
        size_t most = 0;
        double spent = 0.0;
        for (int i = 0; !show.over(); ++i) {
            const double t0 = now_seconds();
            show.step(*scene, 1.0 / 60.0, W, H);
            scene->draw(gpu, W, H);
            gpu.flush();
            const double t1 = now_seconds();
            most = std::max(most, scene->sprites());
            Gpu::Timing g = gpu.gpu_time();
            for (int spin = 0; !g.valid && spin < 20000; ++spin) { YieldProcessor(); g = gpu.gpu_time(); }
            if (i > 5) { spent += now_seconds() - t0; cpu.add((t1 - t0) * 1000.0); if (g.valid) card.add(g.gpu_ms); }
        }
        char line[400];
        std::snprintf(line, sizeof(line), "    ,{\"scene\": \"showcase %d\", \"fps\": %.0f, \"cpu_ms\": %.3f, \"cpu_p95\": %.3f, \"cpu_p99\": %.3f, \"cpu_max\": %.3f, \"gpu_ms\": %.3f, \"gpu_p95\": %.3f, \"gpu_p99\": %.3f, \"sprites\": %zu}\n",
                      k + 1, static_cast<double>(cpu.v.size()) / std::max(spent, 1.0e-9), cpu.mean(), cpu.pct(0.95), cpu.pct(0.99), cpu.pct(1.0), card.mean(), card.pct(0.95), card.pct(0.99), most);
        json += line;
    }
    json += "  ]\n}\n";
    std::fputs(json.c_str(), stdout);
    if (!o.report.empty()) write_file(o.report, json.data(), json.size());
    return 0;
}

// -----------------------------------------------------------------------------
class App {
public:
    struct Numbers { int frames = 0, shows = 0, folds = 0, stadiums = 0; } numbers; // of the mode in the game, once it has ended

    int run(HINSTANCE inst, const AppOptions& o) {
        opt_ = o;
        const ViewerFlag flag(!o.demo && o.claim && o.shm == FM3D_SHM_NAME);
        calendar_.open(o.year, exe_dir() + L"..\\");
        if (!o.demo || !o.db.empty()) { const ClubLoader reading(clubs_, o, calendar_); scene_->build_art(); } else scene_->build_art();
        scene_->clubs = &clubs_;
        scene_->options.russian = o.russian == 1;
        if (o.demo) { // the statistics are there, but folded away: Tab brings them
            dress_demo(*scene_);
            if (o.year) scene_->season = { o.year, Season::Asked };
            told_season_ = scene_->season;
            *numbers_ = sample_extra(sample_ground(52000, 3, 7, 2, 11), o.russian == 1);
            scene_->extra = numbers_.get();
            scene_->options.stats = false;
        } else { scene_->options.home = o.home; scene_->options.away = o.away; load_looks(*scene_, o); }
        if (!o.home_as.empty() && !o.away_as.empty()) { scene_->options.home = o.home; scene_->options.away = o.away; scene_->call_clubs(reinterpret_cast<const uint16_t*>(o.home_as.c_str()), reinterpret_cast<const uint16_t*>(o.away_as.c_str())); }
        scene_->camera.mode = static_cast<Camera::Mode>(o.mode);
        scene_->camera.lively = likes_lively();
        scene_->options.tube = likes_tube();
        if (!open_window(inst)) return 1;
        int code = start_graphics() ? 0 : 2;
        if (code) {
            if (!o.hidden) MessageBoxW(hwnd_, L"Direct3D 11 could not be started.", kTitle, MB_ICONERROR | MB_OK);
        } else { scene_->people.start_rest(); loop(); }
        gpu_.shutdown();
        if (hwnd_) DestroyWindow(hwnd_);
        UnregisterClassW(kClass, inst);
        return code;
    }

    // Over the pitch in the game's own window. The game starts and stops the show; we only follow.
    int run_attached(HINSTANCE inst, const AppOptions& o) {
        opt_ = o;
        const bool       real = o.shm == FM3D_SHM_NAME;
        const ViewerFlag flag(o.claim && real);
        if (o.claim && real && !flag.held()) return 0; // somebody shows this match already
        calendar_.open(o.year, exe_dir() + L"..\\");
        { const ClubLoader reading(clubs_, o, calendar_); scene_->build_art(); }
        scene_->clubs = &clubs_;
        scene_->options.in_game = true;
        scene_->camera.lively = likes_lively();
        scene_->options.tube = likes_tube();
        load_looks(*scene_, o);
        OverlayWindow win;
        if (!win.create(inst, &App::overlay_proc, this)) return 1;
        hwnd_ = win.hwnd();
        const int code = start_graphics() ? 0 : 2;
        if (!code) { scene_->people.start_rest(); attached_loop(win); }
        gpu_.shutdown();
        win.destroy(inst);
        return code;
    }

private:
    static constexpr const wchar_t* kClass = L"FM2006PixelMatchViewer";
    static constexpr const wchar_t* kTitle = L"FM2006 Pixel 2.5D Match Viewer";

    bool open_window(HINSTANCE inst) {
        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = &App::proc;
        wc.hInstance     = inst;
        wc.hCursor       = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
        wc.lpszClassName = kClass;
        if (!RegisterClassExW(&wc)) return false;
        RECT r{ 0, 0, opt_.width ? opt_.width : 1280, opt_.height ? opt_.height : 720 };
        AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
        const DWORD ex = opt_.hidden ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : (opt_.behind ? WS_EX_NOACTIVATE : 0);
        hwnd_ = CreateWindowExW(ex, kClass, kTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, this);
        if (hwnd_ && opt_.behind) SetWindowPos(hwnd_, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        else if (hwnd_ && !opt_.hidden) ShowWindow(hwnd_, SW_SHOW);
        return hwnd_ != nullptr;
    }

    bool start_graphics() {
        if (!gpu_.init(opt_.warp, false) || !gpu_.attach(hwnd_) || !scene_->upload(gpu_)) return false;
        fit();
        return true;
    }
    void fit() { if (!chose_zoom_) scene_->camera.base_zoom = opt_.zoom ? opt_.zoom : Camera::natural_zoom(gpu_.height()); }

    void loop() {
        timeBeginPeriod(1);
        ShmClient      shm(opt_.shm.c_str());
        ExtraClient    extra(opt_.extra.c_str()); // only for the language and the names of the clubs
        SnapshotBuffer buffer;
        World          world;
        Fm3dMatchFrame frame;
        double         last = now_seconds(), first = last;
        bool           playing = false;
        int            shown = 0, revived = 0, live_frames = 0, waiting_frames = 0, cuts = 0;
        double         live_time = 0.0;
        if (opt_.demo && !opt_.showcase) demo_.restart(*scene_, std::max(opt_.weather, 0));
        film_.russian = opt_.russian == 1;
        double scene_time[ShowcaseMatch::kScenes] = {}; // how long each scene of the showcase was on the screen, and in how many pictures
        int    scene_shown[ShowcaseMatch::kScenes] = {}, rounds = 0;
        // One picture; false when it was the last. Windows keeps the thread to itself while somebody drags the
        // edge of the window, so the window procedure draws from there: the pitch follows the edge at once.
        auto picture = [&]() -> bool {
            if (IsIconic(hwnd_)) { MsgWaitForMultipleObjects(0, nullptr, FALSE, 100, QS_ALLINPUT); last = now_seconds(); if (!opt_.demo) shm.poll(last, frame); return true; }
            if (new_w_ > 0 && new_h_ > 0) { gpu_.resize(new_w_, new_h_); new_w_ = new_h_ = 0; fit(); }
            const int    w = gpu_.width(), h = gpu_.height();
            const double now = now_seconds(), gone = now - last, dt = clampv(gone, 0.0, 0.1);
            last = now;

            if (opt_.showcase) {
                if (film_.scene < 0) film_.begin(*scene_, 0, w, h);
                else if (!paused_) {
                    film_.step(*scene_, dt, w, h);
                    if (film_.over()) { rounds += film_.scene + 1 == ShowcaseMatch::kScenes; film_.begin(*scene_, (film_.scene + 1) % ShowcaseMatch::kScenes, w, h); last = now_seconds(); }
                    else if (!rounds) { scene_time[film_.scene] += dt; ++scene_shown[film_.scene]; }
                }
                if (!liked_) scene_->camera.lively = false; // the film would have it otherwise
                scene_->draw(gpu_, w, h);
                if (rounds && opt_.frames < 0) return false; // tests: once through
            } else if (opt_.demo) {
                if (!paused_) demo_.step(*scene_, dt, w, h, opt_.weather < 0 && !chose_weather_);
                scene_->draw(gpu_, w, h);
            } else {
                if (shm.poll(now, frame)) { to_metres(frame); buffer.push(frame, now); }
                if (extra.poll(now) && extra.get()) {
                    if (opt_.russian < 0) scene_->options.russian = extra.get()->russian != 0;
                    if (opt_.home == "HOME") if (const Line n = pixel_text(extra.get()->home_name, 14); !n.empty()) scene_->options.home = n.c_str();
                    if (opt_.away == "AWAY") if (const Line n = pixel_text(extra.get()->away_name, 14); !n.empty()) scene_->options.away = n.c_str();
                    if (opt_.home_as.empty() && opt_.away_as.empty()) scene_->call_clubs(extra.get()->home_name, extra.get()->away_name);
                }
                const bool live = shm.status() == ShmClient::Status::Live && !buffer.empty();
                if (live) {
                    if (!playing) { scene_->reset(); playing = true; begin_season(shm.game_pid(), frame.month); }
                    buffer.sample(now, dt, world);
                    cuts += world.cut;
                    scene_->update(static_cast<float>(dt), world, w, h);
                    scene_->draw(gpu_, w, h);
                    ++live_frames; live_time += gone;
                } else {
                    if (playing) { buffer.reset(); playing = false; }
                    const bool       odd = shm.status() == ShmClient::Status::WrongVersion;
                    const WaitWords& words = kWait[scene_->options.russian];
                    scene_->draw_waiting(gpu_, w, h, static_cast<float>(now - first), pixel_text(odd ? words.odd : words.title).c_str(),
                                         pixel_text(odd ? words.reads : (shm.attached() ? words.hidden : words.hint)).c_str());
                    ++waiting_frames;
                }
            }
            const HRESULT hr = gpu_.present(!opt_.hidden);
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || lost_) { // driver update, sleep, card switched off
                gpu_.shutdown();
                Sleep(200);
                lost_ = false;
                ++revived;
                if (!start_graphics()) return false;
            } else if (opt_.hidden) Sleep(4);
            else if (hr == DXGI_STATUS_OCCLUDED) Sleep(30); // nobody can see the window
            ++shown;
            return opt_.frames <= 0 || shown < opt_.frames;
        };
        using Picture = decltype(picture);
        draw_ = [](void* p) { return (*static_cast<Picture*>(p))(); }; draw_with_ = &picture;
        while (!quit_) {
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
                if (m.message == WM_QUIT) quit_ = true;
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
            if (quit_ || !picture()) break;
        }
        draw_ = nullptr; draw_with_ = nullptr;
        timeEndPeriod(1);
        if (!opt_.report.empty()) {
            char text[640];
            std::snprintf(text, sizeof(text), "{\"frames\": %d, \"resized\": %d, \"dragged\": %d, \"width\": %d, \"height\": %d, \"year\": %d, \"tube\": %d, \"live\": %d, \"waiting\": %d, \"cuts\": %d, \"stadiums\": %d, \"camera\": %d, \"zoom\": %d, \"shown_zoom\": %d, \"hud\": %d, \"stats\": %d, \"lively\": %d, \"weather\": %d, \"protect\": %lu, \"revived\": %d, \"live_seconds\": %.2f, \"seconds\": %.2f}\n",
                          shown, resized_, dragged_frames_, gpu_.width(), gpu_.height(), scene_->season.year, scene_->options.tube ? 1 : 0, live_frames, waiting_frames, cuts, scene_->stadium_builds(), static_cast<int>(scene_->camera.mode), scene_->camera.base_zoom, scene_->camera.zoom(scene_->stadium, gpu_.width(), gpu_.height()), scene_->options.show_hud ? 1 : 0, scene_->options.stats ? 1 : 0, scene_->camera.lively ? 1 : 0, demo_.weather,
                          static_cast<unsigned long>(shm.protection()), revived, live_time, now_seconds() - first);
            if (opt_.showcase) { // pictures a second, scene by scene, as the display took them
                int n = std::snprintf(text, sizeof(text), "{\"frames\": %d, \"fps\": [", shown);
                for (int k = 0; k < ShowcaseMatch::kScenes; ++k) n += std::snprintf(text + n, sizeof(text) - static_cast<size_t>(n), "%s%.2f", k ? ", " : "", scene_time[k] > 0.0 ? scene_shown[k] / scene_time[k] : 0.0);
                std::snprintf(text + n, sizeof(text) - static_cast<size_t>(n), "]}\n");
            }
            write_file(opt_.report, text, std::strlen(text));
        }
    }

    void attached_loop(OverlayWindow& win) {
        timeBeginPeriod(1);
        ShmClient      shm(opt_.shm.c_str());
        ExtraClient    extra(opt_.extra.c_str());
        SnapshotBuffer buffer;
        SidePeople     side;
        World          world;
        PitchPlace     place;
        Fm3dMatchFrame frame;
        const double   first = now_seconds();
        double         last = first, busy = first, shot = 0.0, since = first;
        uint32_t       keys = 0;
        double         begun = first;
        bool           told = true; // the second channel has spoken about this match
        bool           met = false, stale = true; // stale: what we hold is older than the last interruption
        int            shown = 0, shows = 0, revived = 0, shots = 0, extras = 0, received = 0;
        while (!quit_) {
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) quit_ = true; DispatchMessageW(&m); }
            const double now = now_seconds(), dt = clampv(now - last, 0.0, 0.1);
            last = now;
            if (shm.poll(now, frame)) {
                if (stale) { count_drama(); buffer.reset(); scene_->reset(); side.reset(); stale = false; told = false; begun = now; begin_season(shm.game_pid(), frame.month); } // another highlight, maybe another match
                to_metres(frame);
                buffer.push(frame, now);
                ++received;
                place.learn(frame.viewport, frame.viewport.game_pid);
            }
            if (!shm.attached()) {
                if (met || now - first > 30.0) break; // the game has ended, or there is none
                Sleep(20);
                continue;
            }
            if (!met) { met = true; keys = shm.commands(); }
            game_keys(shm.commands(), keys);
            if (extra.poll(now)) { side.push(*extra.get(), now); ++extras; told = !stale; }
            fold_key(extra.get(), win, place);
            zoom_keys(win, place);
            if (!told && now - begun < 0.25) { Sleep(2); continue; } // the ground of this match is on its way

            RECT       r{};
            const bool on = shm.enabled();
            if (!on) { since = now; stale = true; }
            // A window of the mod was open and is closed again: play may be paused, so
            // after a moment the picture from before comes back by itself.
            if (!on || buffer.empty() || (stale && now - since < 0.25) || !place.now(r)) {
                win.hide();
                hear_wheel(false);
                Sleep(now - busy > 3.0 ? 25 : 5); // between highlights be ready, between matches be quiet
                continue;
            }
            busy = now;
            win.move(r);
            const int w = static_cast<int>(r.right - r.left), h = static_cast<int>(r.bottom - r.top);
            if (w != gpu_.width() || h != gpu_.height()) { gpu_.resize(w, h); fit(); }
            buffer.sample(now, dt, world);
            side.add_to(world, world.time, dt, scene_->stadium.medic_station);
            scene_->extra = extra.get();
            scene_->update(static_cast<float>(dt), world, w, h);
            scene_->draw(gpu_, w, h);
            if (!opt_.shots.empty() && now - shot > 1.0) { // rehearsal: one picture a second
                wchar_t name[32];
                ImageRgba img;
                std::swprintf(name, 32, L"\\attached_%03d.png", shots++);
                if (gpu_.read_back(img)) write_png(opt_.shots + name, img);
                shot = now;
            }
            const bool    fresh = !win.shown();
            const HRESULT hr    = gpu_.present(!fresh); // the first picture is ready before the window appears
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || lost_) {
                win.hide();
                gpu_.shutdown();
                Sleep(200);
                lost_ = false;
                ++revived;
                if (!start_graphics()) break;
                continue;
            }
            shows += fresh;
            if (fresh) { win.show(place.game()); hear_wheel(true); } else win.stack(place.game());
            if (hr == DXGI_STATUS_OCCLUDED) Sleep(15);
            ++shown;
        }
        timeEndPeriod(1);
        hear_wheel(false);
        count_drama();
        numbers = { shown, shows, folds_, scene_->stadium_builds() };
        if (!opt_.report.empty()) {
            char text[1400];
            std::snprintf(text, sizeof(text), "{\"frames\": %d, \"shows\": %d, \"folds\": %d, \"camera\": %d, \"zoom\": %d, \"shown_zoom\": %d, \"revived\": %d, \"received\": %d, \"extras\": %d, \"stadiums\": %d, \"told\": %d, \"told_restarts\": %d, \"penalties\": %d, \"throws\": %d, \"corners\": %d, \"offsides\": %d, \"clubs\": %zu, \"founded_home\": %d, \"founded_away\": %d, \"width\": %d, \"height\": %d, \"year\": %d, \"year_from\": \"%s\", \"retro\": %d, \"nineties\": %d, \"tube\": %d, \"ball\": %d, \"looks_1999\": %zu, \"looks_then\": %zu, \"looks_2013\": %zu, \"leaders\": %zu, \"captain_home\": %u, \"captain_away\": %u, \"captains_told\": %d, \"seconds\": %.2f}\n",
                          shown, shows, folds_, static_cast<int>(scene_->camera.mode), scene_->camera.base_zoom, scene_->camera.zoom(scene_->stadium, gpu_.width(), gpu_.height()), revived, received, extras, scene_->stadium_builds(), told_, told_restarts_, penalties_, throws_, corners_, offsides_, clubs_.size(), scene_->cloth(0).year, scene_->cloth(1).year, gpu_.width(), gpu_.height(), scene_->season.year, scene_->season.source(), scene_->then() ? 1 : 0, scene_->nineties() ? 1 : 0, scene_->tube() ? 1 : 0, scene_->season.ball(), scene_->traits_99.size(), scene_->traits_then.size(), scene_->traits_13.size(), scene_->leaders.size(), scene_->captain(0), scene_->captain(1), (scene_->told_captain(0) ? 1 : 0) + (scene_->told_captain(1) ? 1 : 0), now_seconds() - first);
            write_file(opt_.report, text, std::strlen(text));
        }
    }

    // The game keeps C, F11 and F12 to itself while the mode is on and counts them for us.
    void game_keys(uint32_t now, uint32_t& before) {
        if (now == before) return;
        int c = static_cast<uint16_t>(now - before), z = static_cast<uint16_t>((now >> 16) - (before >> 16)); // presses since the last look
        for (c %= Camera::ModeCount; c > 0; --c) key('C');
        for (z %= 3; z > 0; --z) key(static_cast<WPARAM>('1' + (scene_->camera.base_zoom - 1) % 3)); // 2x, 3x, 4x and round again
        before = now;
    }

    // Tab, or a click on the small button of the statistics. The game's own thread takes the key
    // for us and counts it; an older DLL does not, then we look at the keyboard ourselves. The
    // window lets every click through to the game, so the button is watched the same way.
    void fold_key(const Px25Extra* e, const OverlayWindow& win, const PitchPlace& place) {
        const bool ours = place.game() && GetForegroundWindow() == place.game();
        bool       press = false;
        const uint8_t count = e ? e->panel_key : uint8_t{ 0 };
        const bool    tab = ours && (GetAsyncKeyState(VK_TAB) & 0x8000) && !(GetAsyncKeyState(VK_MENU) & 0x8000) && !(GetAsyncKeyState(VK_CONTROL) & 0x8000);
        if (count) { press = tab_count_ && ((count - tab_count_ + 255) % 255 & 1); } // 1..255, and 1 again
        else press = tab && !tab_down_;
        tab_count_ = count; tab_down_ = tab;
        const bool button = ours && (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000);
        if (button && !button_down_ && win.shown()) {
            RECT  r{};
            POINT c{};
            if (place.now(r) && GetCursorPos(&c) && inside(scene_->fold_button(gpu_.width(), gpu_.height()), c.x - r.left, c.y - r.top)) press = true;
        }
        button_down_ = button;
        if (press) { scene_->fold_stats(); ++folds_; }
    }
    void count_drama() { const Drama& d = scene_->drama; told_ += d.told; told_restarts_ += d.told_restarts; penalties_ += d.penalties; throws_ += d.throws; corners_ += d.corners; offsides_ += d.offsides; } // before it forgets
    static bool inside(const Px25Box& b, LONG x, LONG y) { return b.w > 0 && x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h; }

    static LRESULT CALLBACK overlay_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        App* a = reinterpret_cast<App*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        switch (msg) {
            case WM_NCHITTEST: return HTTRANSPARENT;
            case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
            case WM_ERASEBKGND: return 1;
            case WM_INPUT: {
                RAWINPUT raw{};
                UINT     size = sizeof(raw);
                if (a && GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1) && raw.header.dwType == RIM_TYPEMOUSE && (raw.data.mouse.usButtonFlags & RI_MOUSE_WHEEL)) a->wheel_ += static_cast<SHORT>(raw.data.mouse.usButtonData);
                return DefWindowProcW(h, msg, wp, lp);
            }
            case WM_CLOSE: if (a) a->quit_ = true; return 0;
            case WM_APP + 1: if (a) a->lost_ = true; return 0; // tests: behave as if the graphics device had gone
            case WM_APP + 2: if (a) a->turned_ += static_cast<int>(wp) - 8; return 0; // tests: so many notches of the wheel, 8 for none
            default: return DefWindowProcW(h, msg, wp, lp);
        }
    }

    // ---- nearer and farther --------------------------------------------------------------------
    void turn_zoom(int by) { // one notch of the wheel, + or -; 0 goes back to what the camera chooses itself
        Camera&    c = scene_->camera;
        const bool moved = c.turn(by, scene_->stadium, gpu_.width(), gpu_.height());
        if (!moved && by) return; // this is as near, or as far, as it goes
        Line en("ZOOM: "), ru("МАСШТАБ: ");
        en += decimal(c.zoom(scene_->stadium, gpu_.width(), gpu_.height())); en += "x";
        ru += decimal(c.zoom(scene_->stadium, gpu_.width(), gpu_.height())); ru += "x";
        scene_->say(en.c_str(), ru.c_str());
    }
    void turn_wheel() { // fine wheels send parts of a notch
        for (; wheel_ >= WHEEL_DELTA; wheel_ -= WHEEL_DELTA) turn_zoom(1);
        for (; wheel_ <= -WHEEL_DELTA; wheel_ += WHEEL_DELTA) turn_zoom(-1);
    }
    // Over the game the wheel and the keys go to the game, as they should. We only look on: Windows
    // tells a window in the background about the wheel if it asks for it, and only while our picture is there.
    void hear_wheel(bool on) {
        if (on == hears_) return;
        hears_ = on; wheel_ = 0;
        const RAWINPUTDEVICE d{ 1, 2, on ? static_cast<DWORD>(RIDEV_INPUTSINK) : static_cast<DWORD>(RIDEV_REMOVE), on ? hwnd_ : nullptr }; // the mouse
        RegisterRawInputDevices(&d, 1, sizeof(d));
    }
    // A camera that leans in, or the classic one. What somebody has chosen is remembered beside the viewer.
    static std::wstring settings() { return exe_dir() + L"pixel25d_viewer.ini"; }
    bool likes_lively() { liked_ = !opt_.classic && GetPrivateProfileIntW(L"Camera", L"Lively", 1, settings().c_str()) != 0; return liked_; }
    void turn_lively() {
        liked_ = scene_->camera.lively = !liked_;
        if (!opt_.frames && !opt_.hidden) WritePrivateProfileStringW(L"Camera", L"Lively", liked_ ? L"1" : L"0", settings().c_str());
        scene_->say(liked_ ? "CAMERA: LEANS IN" : "CAMERA: CLASSIC", liked_ ? "КАМЕРА: ЖИВАЯ" : "КАМЕРА: КЛАССИЧЕСКАЯ");
    }
    // ---- the years ------------------------------------------------------------------------------
    // The game's own date decides. Y goes round: 1999 to 2004, 2005 to 2014, from 2015 on, and back to the
    // date. It holds until the viewer is closed and is not remembered: the next match is in its own time again.
    static constexpr int kStyles = 4;
    Season chosen(Season s) const {
        static constexpr int kYear[kStyles] = { 0, 2000, 2008, 2025 };
        return style_ ? Season{ kYear[style_], Season::Chosen, s.begun } : s;
    }
    void begin_season(uint32_t pid, int month) { told_season_ = calendar_.look(pid, month); scene_->season = chosen(told_season_); }
    void turn_years() {
        static constexpr const char* const en[3] = { "1999-2004", "2005-2014", "2015+" };
        style_ = (style_ + 1) % kStyles;
        scene_->season = chosen(told_season_);
        const char* const now = en[static_cast<int>(scene_->season.style())];
        Line a("STYLE: "), b("СТИЛЬ: ");
        if (!style_) { a += "AUTO, "; b += "АВТО, "; }
        a += now; b += now;
        scene_->say(a.c_str(), b.c_str());
    }
    bool likes_tube() const { return GetPrivateProfileIntW(L"Picture", L"WarmTV", 1, settings().c_str()) != 0; }
    void turn_tube() {
        if (!scene_->nineties()) { scene_->say("WARM TV: ONLY UP TO 2004", "ТЁПЛЫЙ ТВ: ТОЛЬКО ДО 2004"); return; }
        bool& on = scene_->options.tube;
        on = !on;
        if (!opt_.frames && !opt_.hidden) WritePrivateProfileStringW(L"Picture", L"WarmTV", on ? L"1" : L"0", settings().c_str());
        scene_->say(on ? "WARM TV: ON" : "WARM TV: OFF", on ? "ТЁПЛЫЙ ТВ: ВКЛ" : "ТЁПЛЫЙ ТВ: ВЫКЛ");
    }

    void zoom_keys(const OverlayWindow& win, const PitchPlace& place) {
        const bool ours = win.shown() && place.game() && GetForegroundWindow() == place.game();
        const bool plain = ours && !(GetAsyncKeyState(VK_CONTROL) & 0x8000) && !(GetAsyncKeyState(VK_MENU) & 0x8000) && !(GetAsyncKeyState(VK_LWIN) & 0x8000) && !(GetAsyncKeyState(VK_RWIN) & 0x8000); // Ctrl+Alt and + is the mod's own: the size of the game's windows
        static constexpr int kKeys[3][2] = { { VK_OEM_PLUS, VK_ADD }, { VK_OEM_MINUS, VK_SUBTRACT }, { '0', VK_NUMPAD0 } }, kBy[3] = { 1, -1, 0 };
        for (int i = 0; i < 3; ++i) {
            const bool down = plain && ((GetAsyncKeyState(kKeys[i][0]) | GetAsyncKeyState(kKeys[i][1])) & 0x8000);
            if (down && !zoom_down_[i]) turn_zoom(kBy[i]);
            zoom_down_[i] = down;
        }
        const bool v = plain && (GetAsyncKeyState('V') & 0x8000);
        if (v && !lively_down_) turn_lively();
        lively_down_ = v;
        const bool y = plain && (GetAsyncKeyState('Y') & 0x8000), t = plain && (GetAsyncKeyState('T') & 0x8000);
        if (y && !years_down_) turn_years();
        if (t && !tube_down_) turn_tube();
        years_down_ = y; tube_down_ = t;
        RECT  r{};
        POINT c{};
        if (!ours || !place.now(r) || !GetCursorPos(&c) || !PtInRect(&r, c)) wheel_ = 0; // beside the pitch it scrolls the game's lists
        turn_wheel();
        for (; turned_ > 0; --turned_) turn_zoom(1);
        for (; turned_ < 0; ++turned_) turn_zoom(-1);
    }

    void key(WPARAM k) {
        Camera& c = scene_->camera;
        switch (k) {
            case 'C':
                c.mode = static_cast<Camera::Mode>((c.mode + 1) % Camera::ModeCount);
                c.steps = 0;
                if (opt_.attach) { static const char* const ru[3] = { "КАМЕРА: ТРАНСЛЯЦИЯ", "КАМЕРА: ВСЁ ПОЛЕ", "КАМЕРА: ВБЛИЗИ" }; scene_->say((std::string("CAMERA: ") + Camera::name(c.mode)).c_str(), ru[c.mode]); }
                else scene_->say(std::string("CAMERA: ") + Camera::name(c.mode));
                break;
            case '1': case '2': case '3':
                c.base_zoom  = static_cast<int>(k - '1') + 2;
                c.steps      = 0;
                chose_zoom_  = true;
                scene_->say(("PIXELS: " + std::to_string(c.base_zoom) + "x").c_str(), ("ПИКСЕЛИ: " + std::to_string(c.base_zoom) + "x").c_str());
                break;
            case VK_OEM_PLUS: case VK_ADD: turn_zoom(1); break;
            case VK_OEM_MINUS: case VK_SUBTRACT: turn_zoom(-1); break;
            case '0': case VK_NUMPAD0: turn_zoom(0); break;
            case 'V': turn_lively(); break;
            case 'Y': turn_years(); break;
            case 'T': turn_tube(); break;
            case 'H': scene_->options.show_hud = !scene_->options.show_hud; break;
            case VK_TAB: if (scene_->has_stats()) { scene_->fold_stats(); ++folds_; } break;
            case VK_F12:
                if (!opt_.demo || opt_.showcase) break;
                chose_weather_      = true;
                demo_.weather = (demo_.weather + 1) % kDemoWeatherCount;
                { const DemoWeather& w = kDemoWeather[demo_.weather]; scene_->say(std::string("WEATHER: ") + make_ambience(daytime_of(w.hour, w.month, 4000u), w.type).name); }
                break;
            case VK_SPACE: if (opt_.demo) paused_ = !paused_; break;
            case VK_F11: full_screen(); break;
            case VK_ESCAPE: if (full_) full_screen(); else quit_ = true; break;
            default: break;
        }
    }

    void full_screen() { // a borderless window: whole pixels stay whole
        if (!full_) {
            GetWindowRect(hwnd_, &before_);
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
            SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(hwnd_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
        } else {
            SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
            SetWindowPos(hwnd_, nullptr, before_.left, before_.top, before_.right - before_.left, before_.bottom - before_.top, SWP_FRAMECHANGED | SWP_NOZORDER);
        }
        full_ = !full_;
    }

    void draw_now() { // from inside the window procedure, and never from inside a picture
        if (!draw_ || drawing_ || quit_) return;
        drawing_ = true; ++dragged_frames_;
        if (!draw_(draw_with_)) quit_ = true;
        drawing_ = false;
    }

    static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        App* a = reinterpret_cast<App*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (!a) return DefWindowProcW(h, msg, wp, lp);
        switch (msg) {
            case WM_SIZE:
                if (wp != SIZE_MINIMIZED) { a->new_w_ = LOWORD(lp); a->new_h_ = HIWORD(lp); ++a->resized_; if (a->dragged_) a->draw_now(); }
                return 0;
            case WM_ENTERSIZEMOVE: a->dragged_ = true; SetTimer(h, 1, 15, nullptr); return 0;
            case WM_EXITSIZEMOVE: a->dragged_ = false; KillTimer(h, 1); return 0;
            case WM_TIMER: if (a->dragged_) a->draw_now(); return 0; // the edge is held but does not move: the match goes on
            case WM_KEYDOWN: if (!(lp & 0x40000000)) a->key(wp); return 0;
            case WM_MOUSEWHEEL: a->wheel_ += GET_WHEEL_DELTA_WPARAM(wp); a->turn_wheel(); return 0; // at once, like a key: on a busy computer several of them come in one picture
            case WM_LBUTTONDOWN: if (inside(a->scene_->fold_button(a->gpu_.width(), a->gpu_.height()), static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)))) a->key(VK_TAB); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = { 480, 320 }; return 0;
            case WM_DPICHANGED: {
                const RECT* r = reinterpret_cast<const RECT*>(lp);
                SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_CLOSE: a->quit_ = true; return 0;
            case WM_APP + 1: a->lost_ = true; return 0; // tests: behave as if the graphics device had gone
            case WM_APP + 3: { // tests: Windows holds the thread for so many milliseconds, as when somebody drags the edge
                SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
                const double until = now_seconds() + static_cast<double>(wp) * 0.001;
                RECT r{}; GetWindowRect(h, &r);
                for (int k = 0; now_seconds() < until; ++k) {
                    MSG m;
                    if (GetMessageW(&m, nullptr, 0, 0) <= 0) break;
                    DispatchMessageW(&m);
                    if (k % 4 == 0) { const int d = std::abs(k / 4 % 40 - 20) * 12; SetWindowPos(h, nullptr, 0, 0, r.right - r.left - d, r.bottom - r.top - d / 2, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); }
                }
                SetWindowPos(h, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
                return 0;
            }
            default: return DefWindowProcW(h, msg, wp, lp);
        }
    }

    AppOptions             opt_;
    Gpu                    gpu_;
    ClubBook               clubs_;
    Calendar               calendar_; // in which season the game was started, and what day it is there
    std::unique_ptr<Scene> scene_ = std::make_unique<Scene>();
    std::unique_ptr<Px25Extra> numbers_ = std::make_unique<Px25Extra>(); // made up, for the demo
    Show                   demo_;
    Showcase               film_;
    HWND                   hwnd_ = nullptr;
    RECT                   before_{};
    int                    new_w_ = 0, new_h_ = 0;
    int                    folds_ = 0, told_ = 0, told_restarts_ = 0, penalties_ = 0, throws_ = 0, corners_ = 0, offsides_ = 0;
    uint8_t                tab_count_ = 0;
    bool                   tab_down_ = false, button_down_ = false;
    int                    wheel_ = 0, turned_ = 0;
    bool                   hears_ = false, zoom_down_[3] = {}, lively_down_ = false, liked_ = true;
    Season                 told_season_;   // what the calendar said when this match began
    int                    style_ = 0, resized_ = 0, dragged_frames_ = 0;
    bool                   years_down_ = false, tube_down_ = false, dragged_ = false, drawing_ = false;
    bool                 (*draw_)(void*) = nullptr; // one picture of the loop that runs now
    void*                  draw_with_ = nullptr;
    bool                   lost_ = false, quit_ = false, paused_ = false, full_ = false, chose_zoom_ = false, chose_weather_ = false;
};

inline int run_self_test(HINSTANCE inst, const AppOptions& o); // selftest.h

inline int run_app(HINSTANCE inst, const AppOptions& o) {
    if (o.bad) {
        const wchar_t* help = L"--demo            the built-in match\n--showcase      what is new in version 2.3, in thirty seconds\n--classic-camera   a camera that never leans in (V)\n--self-test [DIR]     the viewer examines itself, unseen\n--capture DIR     four showcase PNGs\n--bench           frame times\n\n"
                              L"--lang ru, --lang en   language of the lettering\n--home NAME, --away NAME   club names for the live scoreboard\n--appearance FILE   another player_appearance.bin\n--no-claim   let the game start its own 3D viewer on F10\n"
                              L"--zoom 2..4, --camera 0..2, --weather 0..4\n--year 1999   the look of that season (Y goes round the styles, T is the warm TV)";
        if (o.hidden) { std::printf("%ls\n", help); return 64; }
        MessageBoxW(nullptr, help, L"FM2006 Pixel 2.5D Match Viewer", MB_OK);
        return 64;
    }
    if (!o.self_test.empty()) return run_self_test(inst, o);
    if (!o.capture.empty()) return run_capture(o);
    if (!o.sequence.empty()) return run_sequence(o);
    if (!o.film.empty()) return run_film(o);
    if (!o.waiting.empty()) return run_waiting(o);
    if (o.bench) return run_bench(o);
    App app;
    return o.attach ? app.run_attached(inst, o) : app.run(inst, o);
}

} // namespace px
