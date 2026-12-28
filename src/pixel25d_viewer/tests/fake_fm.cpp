// =============================================================================
// fake_fm.cpp - plays the part of FM 2006 for the live tests.
//
//   fake_fm NAME SCRIPT
//
// Creates a shared memory section called NAME, the way the mod does, and acts
// out SCRIPT. NAME is always a private one: the real section is never touched.
// Exit code 0 means that the viewer left every byte of the header alone.
// CC0-1.0.
// =============================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>

#include <cstdio>
#include <limits>

#include "../src/demo_match.h"
#include "../src/shm_client.h"

using namespace px;

int main(int argc, char** argv) {
    if (argc < 3) return 64;
    const std::string script = argv[2];
    wchar_t           name[128] = {};
    MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, name, 127);
    if (std::wcscmp(name, FM3D_SHM_NAME) == 0) { std::puts("refusing to use the game's own section name"); return 65; }

    HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Fm3dSharedMemory), name);
    if (!h) return 66;
    auto* shm = static_cast<Fm3dSharedMemory*>(MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Fm3dSharedMemory)));
    if (!shm) return 67;
    fm3d_shm_init_header(shm, GetCurrentProcessId());
    if (script == "version") shm->version = 99u;
    std::printf("ready\n");
    std::fflush(stdout);
    timeBeginPeriod(1);

    DemoMatch    demo;
    const double t0 = now_seconds();
    double       demo_t = 0.0;
    int          published = 0;
    Rng          rng(5u);
    auto play = [&](double seconds, bool dirty) { // the game's rhythm: about sixty publications a second
        const double until = now_seconds() + seconds;
        while (now_seconds() < until) {
            demo_t += 1.0 / 60.0;
            Fm3dMatchFrame f{};
            demo.advance(demo_t, [&](const Fm3dMatchFrame& g, double) { f = g; });
            f.timestamp_us = static_cast<uint64_t>(now_seconds() * 1.0e6);
            if (dirty) { // everything that has been seen to go wrong, all at once
                const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
                if (rng.below(4) == 0) f.ball.x = nan;
                if (rng.below(5) == 0) f.players[rng.below(24)].x = inf;
                if (rng.below(5) == 0) f.players[rng.below(24)].facing_rad = nan;
                if (rng.below(3) == 0) { f.attendance = 0; f.stadium_capacity = 0; }
                if (rng.below(6) == 0) f.context_flags = 0;
                if (rng.below(6) == 0) for (auto& p : f.players) p.kit_primary_rgba = 0x000000FFu;
                if (rng.below(9) == 0) { f.weather_type = 200; f.pitch_condition = 99; f.match_phase = 77; f.month = 0; }
                if (rng.below(9) == 0) f.pitch_length_m = nan;
                if (rng.below(12) == 0) f.player_count = 255;
            }
            shm->game_heartbeat_us = f.timestamp_us;
            fm3d_atomic_store_u32(&shm->viewer_enabled, 1u);
            fm3d_shm_write_frame(shm, f);
            ++published;
            Sleep(15);
        }
    };
    auto hide = [&](double seconds) { fm3d_atomic_store_u32(&shm->viewer_enabled, 0u); Sleep(static_cast<DWORD>(seconds * 1000.0)); };

    if (script == "match") {
        Sleep(700);          // connected, but nothing published yet
        play(3.0, false);
        demo_t += 5.0;       // the next highlight begins somewhere else
        play(2.0, false);
        hide(3.2);           // tactics screen
        play(1.6, false);
    } else if (script == "dirty") {
        play(6.0, true);
    } else if (script == "version") {
        Sleep(2500);
    }
    fm3d_atomic_store_u32(&shm->shutdown_requested, 1u);
    Sleep(400);
    const bool clean = shm->viewer_pid == 0u && shm->viewer_heartbeat_us == 0ull && shm->viewer_fps_x10 == 0u && shm->viewer_status == 0u && shm->viewer_cmd_packed == 0u;
    std::printf("published %d frames in %.1f s, viewer fields %s\n", published, now_seconds() - t0, clean ? "untouched" : "WRITTEN TO");
    timeEndPeriod(1);
    UnmapViewOfFile(shm);
    CloseHandle(h);
    return clean ? 0 : 1;
}
