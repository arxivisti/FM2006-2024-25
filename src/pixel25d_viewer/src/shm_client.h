// =============================================================================
// shm_client.h - looks at the match through FM 2006's shared memory.
//
// Strictly read-only: the section is opened and mapped with FILE_MAP_READ, so
// Windows itself would stop a write. The viewer therefore reports nothing back;
// the viewer_* fields of the contract stay exactly as the game left them.
// CC0-1.0.
// =============================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "telemetry.h"

namespace px {

inline double now_seconds() {
    static const double inv = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1.0 / static_cast<double>(f.QuadPart); }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * inv;
}

class ShmClient {
public:
    enum class Status { NoGame, WrongVersion, Idle, Live };

    explicit ShmClient(const wchar_t* name = FM3D_SHM_NAME) : name_(name) {}
    ~ShmClient() { close(); }
    ShmClient(const ShmClient&) = delete;
    ShmClient& operator=(const ShmClient&) = delete;

    void close() {
        if (view_) UnmapViewOfFile(view_);
        if (section_) CloseHandle(section_);
        if (game_) CloseHandle(game_);
        view_ = nullptr; section_ = nullptr; game_ = nullptr; seq_ = 1u; last_new_ = -1.0;
    }

    // Returns true when `out` received a frame that has not been seen before.
    bool poll(double now, Fm3dMatchFrame& out) {
        if (!view_ && !open(now)) return false;
        const uint32_t alive = fm3d_atomic_load_u32(&view_->shutdown_requested);
        if (alive != 0u || (game_ && WaitForSingleObject(game_, 0) == WAIT_OBJECT_0)) { // the game is gone: let go and look again
            close();
            status_ = Status::NoGame;
            retry_  = now + 0.5;
            return false;
        }
        if (view_->magic != FM3D_SHM_MAGIC || view_->version != FM3D_SHM_VERSION || view_->struct_size != sizeof(Fm3dSharedMemory)) {
            seen_version_ = view_->magic == FM3D_SHM_MAGIC ? view_->version : 0u;
            status_       = view_->magic == 0u ? Status::Idle : Status::WrongVersion;
            return false;
        }
        const bool enabled = fm3d_atomic_load_u32(&view_->viewer_enabled) != 0u;
        uint32_t   seq     = 0u;
        bool       fresh   = false;
        if (enabled && fm3d_atomic_load_u32(&view_->seq) != seq_ && fm3d_shm_read_frame(view_, &out, &seq)) {
            seq_ = seq;
            if (seq != 0u && (out.player_count > 0u || out.ball.valid)) { // seq 0 means that nothing was published yet
                fresh     = true;
                last_new_ = now;
            }
        }
        // Between highlights the game hides the pitch for up to eight seconds. The
        // men simply wait where they are; swapping screens each time would blink.
        const double quiet = last_new_ < 0.0 ? 1.0e9 : now - last_new_;
        status_ = quiet < 12.0 ? Status::Live : Status::Idle;
        return fresh;
    }

    Status   status() const { return status_; }
    // For the display mode in the game: is the mode on right now, and which keys has the game passed on?
    bool     enabled() const { return usable() && fm3d_atomic_load_u32(&view_->viewer_enabled) != 0u; }
    uint32_t commands() const { return usable() ? fm3d_atomic_load_u32(&view_->viewer_cmd_packed) : 0u; }
    uint32_t game_pid() const { return usable() ? view_->game_pid : 0u; }
    uint32_t seen_version() const { return seen_version_; }
    bool     attached() const { return view_ != nullptr; }
    const Fm3dSharedMemory* raw() const { return view_; }
    DWORD    protection() const { // PAGE_READONLY when everything is as promised
        MEMORY_BASIC_INFORMATION m{};
        return view_ && VirtualQuery(view_, &m, sizeof(m)) ? m.Protect : 0;
    }

private:
    bool usable() const { return view_ && view_->magic == FM3D_SHM_MAGIC && view_->version == FM3D_SHM_VERSION && view_->struct_size == sizeof(Fm3dSharedMemory); }
    bool open(double now) {
        if (now < retry_) return false;
        retry_   = now + 0.25;
        section_ = OpenFileMappingW(FILE_MAP_READ, FALSE, name_.c_str());
        if (!section_) { status_ = Status::NoGame; return false; }
        view_ = static_cast<const Fm3dSharedMemory*>(MapViewOfFile(section_, FILE_MAP_READ, 0, 0, sizeof(Fm3dSharedMemory)));
        if (!view_) { CloseHandle(section_); section_ = nullptr; status_ = Status::NoGame; return false; }
        if (const uint32_t pid = view_->game_pid) game_ = OpenProcess(SYNCHRONIZE, FALSE, pid);
        return true;
    }

    std::wstring            name_;
    HANDLE                  section_ = nullptr, game_ = nullptr;
    const Fm3dSharedMemory* view_    = nullptr;
    Status                  status_  = Status::NoGame;
    uint32_t                seq_ = 1u, seen_version_ = 0u;
    double                  retry_ = 0.0, last_new_ = -1.0;
};

// While this name is taken the game does not start its own 3D viewer on F10, it
// only sends telemetry. It is a named flag, not a part of the shared memory. If
// another viewer holds it already we simply watch alongside.
class ViewerFlag {
public:
    explicit ViewerFlag(bool want) {
        if (!want) return;
        h_ = CreateMutexW(nullptr, FALSE, FM3D_VIEWER_MUTEX_NAME);
        if (h_ && GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(h_); h_ = nullptr; }
    }
    ~ViewerFlag() { if (h_) CloseHandle(h_); }
    ViewerFlag(const ViewerFlag&) = delete;
    ViewerFlag& operator=(const ViewerFlag&) = delete;
    bool held() const { return h_ != nullptr; }
private:
    HANDLE h_ = nullptr;
};

} // namespace px
