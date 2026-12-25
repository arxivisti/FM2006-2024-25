// =============================================================================
// Module 41: HD 2D++ Polyphonic Match Sound Effects Engine ([HD2DAudio])
//            (v0.4.0-beta)
// =============================================================================
// Adds rich, layered stadium audio specifically for HD 2D++ matches using
// WinMM waveOut (44.1 kHz 16-bit stereo software mixer — true polyphony so
// crowd ambience, ball kicks, passes, woodwork clanks, referee whistles,
// goal roars, and VAR broadcast chimes layer seamlessly without clipping!).
//   * Loads authentic match WAVs directly from <game_dir>\data\sounds\*.wav
//     (resampling cleanly to 44.1 kHz stereo PCM on load) with built-in clean
//     synthesized fallbacks (e.g. modern two-tone broadcast VAR chime!).
//   * Strictly active ONLY during live unpaused HD 2D++ matches — 100% SILENT
//     in the Main Menu, pause screens, and non-match screens!
//   * Controlled by [HD2DAudio] in fm2006_speedup.ini & env FM2006_NO_HD2D_AUDIO=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <atomic>

enum Hd2dSfxKind : uint8_t {
    HD2D_SFX_KICK_SOFT = 0,
    HD2D_SFX_KICK_HARD = 1,
    HD2D_SFX_POST      = 2,
    HD2D_SFX_WHISTLE   = 3,
    HD2D_SFX_GOAL_ROAR = 4,
    HD2D_SFX_CROWD_OOH = 5,
    HD2D_SFX_CARD      = 6,
    HD2D_SFX_SUB       = 7,
    HD2D_SFX_VAR_CHIME = 8,
    HD2D_SFX_AMBIENCE  = 9,
    HD2D_SFX_COUNT     = 10
};

struct Hd2dAudioConfig {
    bool enabled;
    int  master_volume;   // 0..100 (default 72)
    int  ambience_volume; // 0..100 (default 28)
    bool kicks;
    bool whistles;
    bool woodwork;
    bool goals;
    bool var_chime;
    bool ambience;
};

static Hd2dAudioConfig g_h2a_cfg = { true, 72, 28, true, true, true, true, true, true };
static bool g_h2a_cfg_loaded = false;

struct Hd2dPcmClip {
    int16_t* samples;     // mono 44.1 kHz 16-bit signed PCM
    uint32_t sample_count;
};

struct Hd2dVoice {
    std::atomic<uint8_t>  active;
    uint8_t               sfx_id;
    bool                  loop;
    float                 gain_l;
    float                 gain_r;
    uint32_t              pos;
};

static constexpr uint32_t H2A_SAMPLE_RATE = 44100u;
static constexpr int      H2A_MAX_VOICES  = 12;
static constexpr int      H2A_BUF_FRAMES  = 1024;
static constexpr int      H2A_NUM_BUFS    = 3;

static Hd2dPcmClip           g_h2a_clips[HD2D_SFX_COUNT] = {};
static Hd2dVoice             g_h2a_voices[H2A_MAX_VOICES] = {};
static std::atomic<bool>     g_h2a_match_active{ false };
static std::atomic<bool>     g_h2a_paused{ false };
static std::atomic<bool>     g_h2a_app_focused{ true };
static std::atomic<bool>     g_h2a_running{ false };
static std::atomic<bool>     g_h2a_initialized{ false };
static std::atomic<uint32_t> g_h2a_triggers_total{ 0u };
static HANDLE                g_h2a_thread = nullptr;

// Clears all active voices immediately (e.g., match exit, save load, Alt+Tab focus loss)
static inline void hd2d_audio_clear_all_voices() {
    for (int i = 0; i < H2A_MAX_VOICES; ++i) {
        g_h2a_voices[i].active.store(0u, std::memory_order_release);
        g_h2a_voices[i].pos = 0u;
    }
}

static inline int hd2d_audio_active_voice_count() {
    int c = 0;
    for (int i = 0; i < H2A_MAX_VOICES; ++i) {
        if (g_h2a_voices[i].active.load(std::memory_order_acquire) != 0u) ++c;
    }
    return c;
}

static inline void hd2d_audio_set_app_focused(bool focused) {
    g_h2a_app_focused.store(focused, std::memory_order_release);
    if (!focused) {
        // Instantly clear transient goal/whistle/ambience voices on Alt+Tab so crowd sound NEVER sticks!
        hd2d_audio_clear_all_voices();
    }
}

static inline void hd2d_audio_reset_match() {
    g_h2a_match_active.store(false, std::memory_order_release);
    g_h2a_paused.store(true, std::memory_order_release);
    hd2d_audio_clear_all_voices();
}

static inline void hd2d_audio_shutdown() {
    g_h2a_match_active.store(false, std::memory_order_release);
    g_h2a_running.store(false, std::memory_order_release);
    hd2d_audio_clear_all_voices();
    if (g_h2a_thread) {
        WaitForSingleObject(g_h2a_thread, 1500);
        CloseHandle(g_h2a_thread);
        g_h2a_thread = nullptr;
    }
    g_h2a_initialized.store(false, std::memory_order_release);
    for (int i = 0; i < HD2D_SFX_COUNT; ++i) {
        if (g_h2a_clips[i].samples) {
            HeapFree(GetProcessHeap(), 0, g_h2a_clips[i].samples);
            g_h2a_clips[i].samples = nullptr;
            g_h2a_clips[i].sample_count = 0u;
        }
    }
}

// Dynamic WinMM resolution (zero hard import dependency!)
using FnWaveOutOpen_t          = MMRESULT (WINAPI*)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
using FnWaveOutPrepareHeader_t = MMRESULT (WINAPI*)(HWAVEOUT, LPWAVEHDR, UINT);
using FnWaveOutWrite_t         = MMRESULT (WINAPI*)(HWAVEOUT, LPWAVEHDR, UINT);
using FnWaveOutUnprepare_t     = MMRESULT (WINAPI*)(HWAVEOUT, LPWAVEHDR, UINT);
using FnWaveOutReset_t         = MMRESULT (WINAPI*)(HWAVEOUT);
using FnWaveOutClose_t         = MMRESULT (WINAPI*)(HWAVEOUT);

struct H2aWinmmApi {
    HMODULE                  dll;
    FnWaveOutOpen_t          waveOutOpen;
    FnWaveOutPrepareHeader_t waveOutPrepareHeader;
    FnWaveOutWrite_t         waveOutWrite;
    FnWaveOutUnprepare_t     waveOutUnprepareHeader;
    FnWaveOutReset_t         waveOutReset;
    FnWaveOutClose_t         waveOutClose;
};
static H2aWinmmApi g_h2a_mm = {};

// =============================================================================
// 1. Clean WAV Loader + Procedural Broadcast Fallbacks (Unit-Testable!)
// =============================================================================
static bool h2a_load_wav_mono44k(const wchar_t* path, Hd2dPcmClip* out) {
    if (!path || !out) return false;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 44 || fsz.QuadPart > 8 * 1024 * 1024) {
        CloseHandle(h);
        return false;
    }
    uint32_t sz = static_cast<uint32_t>(fsz.QuadPart);
    uint8_t* raw = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, sz));
    if (!raw) { CloseHandle(h); return false; }
    DWORD got = 0;
    bool ok = ReadFile(h, raw, sz, &got, nullptr) && got == sz;
    CloseHandle(h);
    if (!ok || memcmp(raw, "RIFF", 4) != 0 || memcmp(raw + 8, "WAVE", 4) != 0) {
        HeapFree(GetProcessHeap(), 0, raw);
        return false;
    }

    uint16_t audio_fmt = 0, ch = 0, bps = 0;
    uint32_t srate = 0, data_off = 0, data_sz = 0;
    uint32_t pos = 12;
    while (pos + 8 <= sz) {
        uint32_t csz = 0;
        memcpy(&csz, raw + pos + 4, 4);
        if (pos + 8 + csz > sz) break;
        if (memcmp(raw + pos, "fmt ", 4) == 0 && csz >= 16) {
            memcpy(&audio_fmt, raw + pos + 8, 2);
            memcpy(&ch,        raw + pos + 10, 2);
            memcpy(&srate,     raw + pos + 12, 4);
            memcpy(&bps,       raw + pos + 22, 2);
        } else if (memcmp(raw + pos, "data", 4) == 0) {
            data_off = pos + 8;
            data_sz  = csz;
        }
        pos += 8 + ((csz + 1u) & ~1u);
    }

    if (audio_fmt != 1u || (ch != 1u && ch != 2u) || (bps != 8u && bps != 16u) ||
        srate < 4000u || srate > 96000u || data_sz < 16u) {
        HeapFree(GetProcessHeap(), 0, raw);
        return false;
    }

    uint32_t bytes_per_frame = ch * (bps / 8u);
    uint32_t in_frames = data_sz / bytes_per_frame;
    if (in_frames < 8u) { HeapFree(GetProcessHeap(), 0, raw); return false; }

    // Linear resample to 44.1 kHz mono int16_t
    uint32_t out_frames = static_cast<uint32_t>((static_cast<uint64_t>(in_frames) * H2A_SAMPLE_RATE) / srate);
    if (out_frames < 16u || out_frames > H2A_SAMPLE_RATE * 15u) {
        HeapFree(GetProcessHeap(), 0, raw);
        return false;
    }
    int16_t* dst = reinterpret_cast<int16_t*>(HeapAlloc(GetProcessHeap(), 0, out_frames * sizeof(int16_t)));
    if (!dst) { HeapFree(GetProcessHeap(), 0, raw); return false; }

    auto read_in = [&](uint32_t idx) -> float {
        if (idx >= in_frames) idx = in_frames - 1u;
        const uint8_t* p = raw + data_off + idx * bytes_per_frame;
        if (bps == 16u) {
            int16_t l = 0, r = 0;
            memcpy(&l, p, 2);
            if (ch == 2u) { memcpy(&r, p + 2, 2); return (static_cast<float>(l) + static_cast<float>(r)) * 0.5f; }
            return static_cast<float>(l);
        } else {
            float l = (static_cast<float>(p[0]) - 128.0f) * 256.0f;
            if (ch == 2u) { float r = (static_cast<float>(p[1]) - 128.0f) * 256.0f; return (l + r) * 0.5f; }
            return l;
        }
    };

    double step = static_cast<double>(srate) / static_cast<double>(H2A_SAMPLE_RATE);
    for (uint32_t i = 0; i < out_frames; ++i) {
        double fpos = i * step;
        uint32_t i0 = static_cast<uint32_t>(fpos);
        float frac  = static_cast<float>(fpos - i0);
        float s0 = read_in(i0);
        float s1 = read_in(i0 + 1u);
        float v  = s0 + (s1 - s0) * frac;
        if (v > 32767.0f) v = 32767.0f;
        if (v < -32768.0f) v = -32768.0f;
        dst[i] = static_cast<int16_t>(v);
    }

    HeapFree(GetProcessHeap(), 0, raw);
    out->samples = dst;
    out->sample_count = out_frames;
    return true;
}

// Procedural studio broadcast synth for VAR chime (and fallback SFX if any WAV is missing)
static void h2a_synth_clip(Hd2dSfxKind kind, Hd2dPcmClip* out) {
    if (!out || out->samples) return;
    uint32_t n = 0;
    if (kind == HD2D_SFX_VAR_CHIME) n = H2A_SAMPLE_RATE * 55 / 100; // 0.55s crisp 2-tone broadcast chime (A5 -> E6)
    else if (kind == HD2D_SFX_KICK_SOFT || kind == HD2D_SFX_KICK_HARD) n = H2A_SAMPLE_RATE * 12 / 100;
    else if (kind == HD2D_SFX_POST) n = H2A_SAMPLE_RATE * 35 / 100;
    else if (kind == HD2D_SFX_WHISTLE) n = H2A_SAMPLE_RATE * 32 / 100;
    else return;

    int16_t* buf = reinterpret_cast<int16_t*>(HeapAlloc(GetProcessHeap(), 0, n * sizeof(int16_t)));
    if (!buf) return;
    uint32_t rng = 0x48443244u ^ static_cast<uint32_t>(kind * 2654435761u);
    auto noise = [&rng]() -> float {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return (static_cast<float>(rng & 0xFFFFu) / 32768.0f) - 1.0f;
    };

    for (uint32_t i = 0; i < n; ++i) {
        double t = static_cast<double>(i) / static_cast<double>(H2A_SAMPLE_RATE);
        double v = 0.0;
        if (kind == HD2D_SFX_VAR_CHIME) {
            // Two-note broadcast cue: 880 Hz (0..0.22s) -> 1318.5 Hz (0.16..0.55s) with gentle envelope
            if (t < 0.28) {
                double env = (t < 0.01 ? t / 0.01 : 1.0) * exp(-t * 9.5);
                v += sin(2.0 * 3.14159265 * 880.0 * t) * env * 0.42;
            }
            if (t >= 0.14) {
                double t2 = t - 0.14;
                double env = (t2 < 0.01 ? t2 / 0.01 : 1.0) * exp(-t2 * 7.5);
                v += (sin(2.0 * 3.14159265 * 1318.5 * t2) + 0.25 * sin(2.0 * 3.14159265 * 2637.0 * t2)) * env * 0.45;
            }
        } else if (kind == HD2D_SFX_KICK_SOFT || kind == HD2D_SFX_KICK_HARD) {
            double f = (kind == HD2D_SFX_KICK_HARD ? 125.0 : 95.0) * exp(-t * 28.0) + 42.0;
            double env = exp(-t * 32.0);
            v = (sin(2.0 * 3.14159265 * f * t) * 0.75 + noise() * 0.25 * exp(-t * 70.0)) * env * 0.85;
        } else if (kind == HD2D_SFX_POST) {
            double env = exp(-t * 11.0);
            v = (sin(2.0 * 3.14159265 * 540.0 * t) * 0.55 + sin(2.0 * 3.14159265 * 1185.0 * t) * 0.35) * env * 0.80;
        } else if (kind == HD2D_SFX_WHISTLE) {
            double env = (t < 0.02 ? t / 0.02 : 1.0) * (t > 0.26 ? (0.32 - t) / 0.06 : 1.0);
            double pea = 1.0 + 0.22 * sin(2.0 * 3.14159265 * 36.0 * t);
            v = sin(2.0 * 3.14159265 * 2850.0 * t) * pea * env * 0.55;
        }
        int iv = static_cast<int>(v * 26000.0);
        if (iv > 32767) iv = 32767;
        if (iv < -32768) iv = -32768;
        buf[i] = static_cast<int16_t>(iv);
    }
    out->samples = buf;
    out->sample_count = n;
}

// =============================================================================
// 2. Polyphonic Trigger & Physics Event Detector (Pure + Thread-Safe)
// =============================================================================
static inline bool h2a_is_sfx_enabled(Hd2dSfxKind kind) {
    if (!g_h2a_cfg.enabled) return false;
    switch (kind) {
        case HD2D_SFX_KICK_SOFT:
        case HD2D_SFX_KICK_HARD: return g_h2a_cfg.kicks;
        case HD2D_SFX_POST:      return g_h2a_cfg.woodwork;
        case HD2D_SFX_WHISTLE:   return g_h2a_cfg.whistles;
        case HD2D_SFX_GOAL_ROAR:
        case HD2D_SFX_CROWD_OOH:
        case HD2D_SFX_CARD:
        case HD2D_SFX_SUB:       return g_h2a_cfg.goals;
        case HD2D_SFX_VAR_CHIME: return g_h2a_cfg.var_chime;
        case HD2D_SFX_AMBIENCE:  return g_h2a_cfg.ambience;
        default: return false;
    }
}

static inline void hd2d_audio_trigger(Hd2dSfxKind kind, float vol = 1.0f, float pan = 0.0f) {
    if (!g_h2a_initialized.load(std::memory_order_acquire)) return;
    if (!g_h2a_match_active.load(std::memory_order_acquire) ||
        g_h2a_paused.load(std::memory_order_acquire) ||
        !g_h2a_app_focused.load(std::memory_order_acquire)) return;
    if (!h2a_is_sfx_enabled(kind)) return;
    if (!g_h2a_clips[kind].samples || g_h2a_clips[kind].sample_count == 0u) return;

    if (vol < 0.05f) vol = 0.05f;
    if (vol > 1.0f)  vol = 1.0f;
    if (pan < -0.75f) pan = -0.75f;
    if (pan >  0.75f) pan =  0.75f;

    float master = static_cast<float>(g_h2a_cfg.master_volume) / 100.0f;
    float gl = vol * master * (0.5f * (1.0f - pan) + 0.5f);
    float gr = vol * master * (0.5f * (1.0f + pan) + 0.5f);

    // Slot 0 is reserved for looped stadium ambience; slots 1..H2A_MAX_VOICES-1 are polyphonic SFX!
    int start_idx = (kind == HD2D_SFX_AMBIENCE) ? 0 : 1;
    int end_idx   = (kind == HD2D_SFX_AMBIENCE) ? 1 : H2A_MAX_VOICES;
    for (int i = start_idx; i < end_idx; ++i) {
        uint8_t expected = 0u;
        if (g_h2a_voices[i].active.compare_exchange_strong(expected, 2u, std::memory_order_acq_rel)) {
            g_h2a_voices[i].sfx_id = static_cast<uint8_t>(kind);
            g_h2a_voices[i].loop   = (kind == HD2D_SFX_AMBIENCE);
            g_h2a_voices[i].gain_l = gl;
            g_h2a_voices[i].gain_r = gr;
            g_h2a_voices[i].pos    = 0u;
            g_h2a_voices[i].active.store(1u, std::memory_order_release);
            g_h2a_triggers_total.fetch_add(1u, std::memory_order_relaxed);
            return;
        }
    }
}

// Pure physics-to-SFX impulse classifier (unit-tested!):
//   Detects crisp ball kicks, powerful shots, and woodwork ricochets from consecutive
//   pitch-normalized ball velocity vectors (0..1 x 0..1) without touching Match Engine!
struct Hd2dBallAudioState {
    float    prev_x, prev_y;
    float    prev_vx, prev_vy;
    uint32_t last_kick_ms;
    uint32_t last_post_ms;
    uint32_t last_var_id;
    bool     has_prev;
};
static Hd2dBallAudioState g_h2a_ball_st = {};

static inline Hd2dSfxKind h2a_classify_ball_impulse_pure(float bx, float by,
                                                         float prev_vx, float prev_vy,
                                                         float vx, float vy,
                                                         uint32_t now_ms,
                                                         uint32_t last_kick_ms,
                                                         uint32_t last_post_ms) {
    float dvx = vx - prev_vx;
    float dvy = vy - prev_vy;
    float impulse = sqrtf(dvx * dvx + dvy * dvy);
    float speed   = sqrtf(vx * vx + vy * vy);

    // Woodwork / goalpost bounce: sudden X-velocity reversal right at goal mouth (x < 0.03 or x > 0.97, y in 0.40..0.60)
    bool near_post = ((bx <= 0.035f || bx >= 0.965f) && (by >= 0.40f && by <= 0.60f));
    bool x_reversed = (prev_vx * vx < -0.0002f) && (impulse > 0.045f);
    if (near_post && x_reversed && (now_ms - last_post_ms >= 900u)) {
        return HD2D_SFX_POST;
    }

    // Crisp pass or powerful shot impulse
    if (impulse > 0.028f && speed > 0.018f && (now_ms - last_kick_ms >= 220u)) {
        return (impulse > 0.075f || speed > 0.085f) ? HD2D_SFX_KICK_HARD : HD2D_SFX_KICK_SOFT;
    }
    return HD2D_SFX_COUNT; // none
}

// Called from HD 2D++ frame update on live match (strictly ignored when paused or in menu!)
static inline void hd2d_audio_on_match_frame(bool match_visible, bool paused,
                                             float ball_nx, float ball_ny,
                                             uint32_t active_var_check_id) {
    g_h2a_match_active.store(match_visible, std::memory_order_release);
    g_h2a_paused.store(paused, std::memory_order_release);

    if (!match_visible || paused || !g_h2a_cfg.enabled || !g_h2a_app_focused.load(std::memory_order_acquire)) {
        if (!match_visible) {
            g_h2a_ball_st.has_prev = false;
            hd2d_audio_clear_all_voices();
        }
        return;
    }

    // Keep subtle stadium ambience running on voice 0 during live unpaused match
    if (g_h2a_cfg.ambience && g_h2a_voices[0].active.load(std::memory_order_acquire) == 0u) {
        hd2d_audio_trigger(HD2D_SFX_AMBIENCE, static_cast<float>(g_h2a_cfg.ambience_volume) / 100.0f, 0.0f);
    }

    // VAR check chime cue
    if (active_var_check_id != 0u && active_var_check_id != g_h2a_ball_st.last_var_id) {
        g_h2a_ball_st.last_var_id = active_var_check_id;
        hd2d_audio_trigger(HD2D_SFX_VAR_CHIME, 0.78f, 0.0f);
    }

    uint32_t now_ms = GetTickCount();
    if (!g_h2a_ball_st.has_prev) {
        g_h2a_ball_st.prev_x = ball_nx;
        g_h2a_ball_st.prev_y = ball_ny;
        g_h2a_ball_st.prev_vx = 0.0f;
        g_h2a_ball_st.prev_vy = 0.0f;
        g_h2a_ball_st.has_prev = true;
        return;
    }

    float vx = ball_nx - g_h2a_ball_st.prev_x;
    float vy = ball_ny - g_h2a_ball_st.prev_y;
    Hd2dSfxKind ev = h2a_classify_ball_impulse_pure(
        ball_nx, ball_ny, g_h2a_ball_st.prev_vx, g_h2a_ball_st.prev_vy, vx, vy,
        now_ms, g_h2a_ball_st.last_kick_ms, g_h2a_ball_st.last_post_ms);

    float pan = (ball_nx - 0.5f) * 1.1f;
    if (ev == HD2D_SFX_POST) {
        g_h2a_ball_st.last_post_ms = now_ms;
        hd2d_audio_trigger(HD2D_SFX_POST, 0.90f, pan);
        hd2d_audio_trigger(HD2D_SFX_CROWD_OOH, 0.72f, 0.0f);
    } else if (ev == HD2D_SFX_KICK_HARD) {
        g_h2a_ball_st.last_kick_ms = now_ms;
        hd2d_audio_trigger(HD2D_SFX_KICK_HARD, 0.80f, pan);
    } else if (ev == HD2D_SFX_KICK_SOFT) {
        g_h2a_ball_st.last_kick_ms = now_ms;
        hd2d_audio_trigger(HD2D_SFX_KICK_SOFT, 0.52f, pan);
    }

    g_h2a_ball_st.prev_x  = ball_nx;
    g_h2a_ball_st.prev_y  = ball_ny;
    g_h2a_ball_st.prev_vx = vx;
    g_h2a_ball_st.prev_vy = vy;
}

static DWORD WINAPI h2a_mixer_thread(LPVOID) {
    WAVEFORMATEX wf{};
    wf.wFormatTag      = WAVE_FORMAT_PCM;
    wf.nChannels       = 2;
    wf.nSamplesPerSec  = H2A_SAMPLE_RATE;
    wf.wBitsPerSample  = 16;
    wf.nBlockAlign     = 4;
    wf.nAvgBytesPerSec = H2A_SAMPLE_RATE * 4;

    HWAVEOUT hwo = nullptr;
    if (g_h2a_mm.waveOutOpen(&hwo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR || !hwo) {
        g_h2a_running.store(false, std::memory_order_release);
        return 0;
    }

    static int16_t pcm_bufs[H2A_NUM_BUFS][H2A_BUF_FRAMES * 2];
    WAVEHDR hdrs[H2A_NUM_BUFS] = {};
    for (int b = 0; b < H2A_NUM_BUFS; ++b) {
        hdrs[b].lpData         = reinterpret_cast<LPSTR>(pcm_bufs[b]);
        hdrs[b].dwBufferLength = sizeof(pcm_bufs[b]);
        g_h2a_mm.waveOutPrepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR));
        hdrs[b].dwFlags |= WHDR_DONE;
    }

    while (g_h2a_running.load(std::memory_order_acquire)) {
        bool any_queued = false;
        bool live = g_h2a_match_active.load(std::memory_order_acquire) &&
                    !g_h2a_paused.load(std::memory_order_acquire) &&
                    g_h2a_app_focused.load(std::memory_order_acquire);
        for (int b = 0; b < H2A_NUM_BUFS; ++b) {
            if ((hdrs[b].dwFlags & WHDR_DONE) == 0) continue;
            int16_t* out = pcm_bufs[b];
            memset(out, 0, sizeof(pcm_bufs[b]));
            if (live) {
                for (int f = 0; f < H2A_BUF_FRAMES; ++f) {
                    float acc_l = 0.0f, acc_r = 0.0f;
                    for (int v = 0; v < H2A_MAX_VOICES; ++v) {
                        if (g_h2a_voices[v].active.load(std::memory_order_acquire) != 1u) continue;
                        const auto& clip = g_h2a_clips[g_h2a_voices[v].sfx_id];
                        if (!clip.samples || clip.sample_count == 0u) {
                            g_h2a_voices[v].active.store(0u, std::memory_order_release);
                            continue;
                        }
                        if (g_h2a_voices[v].pos >= clip.sample_count) {
                            if (g_h2a_voices[v].loop) g_h2a_voices[v].pos = 0u;
                            else { g_h2a_voices[v].active.store(0u, std::memory_order_release); continue; }
                        }
                        float s = static_cast<float>(clip.samples[g_h2a_voices[v].pos++]);
                        acc_l += s * g_h2a_voices[v].gain_l;
                        acc_r += s * g_h2a_voices[v].gain_r;
                    }
                    if (acc_l > 32767.0f) acc_l = 32767.0f;
                    if (acc_l < -32768.0f) acc_l = -32768.0f;
                    if (acc_r > 32767.0f) acc_r = 32767.0f;
                    if (acc_r < -32768.0f) acc_r = -32768.0f;
                    out[f * 2]     = static_cast<int16_t>(acc_l);
                    out[f * 2 + 1] = static_cast<int16_t>(acc_r);
                }
            }
            hdrs[b].dwFlags &= ~WHDR_DONE;
            g_h2a_mm.waveOutWrite(hwo, &hdrs[b], sizeof(WAVEHDR));
            any_queued = true;
        }
        Sleep(any_queued ? 8 : 16);
    }

    g_h2a_mm.waveOutReset(hwo);
    for (int b = 0; b < H2A_NUM_BUFS; ++b) {
        g_h2a_mm.waveOutUnprepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR));
    }
    g_h2a_mm.waveOutClose(hwo);
    return 0;
}

static void hd2d_audio_load_ini_and_init() {
    if (g_h2a_cfg_loaded) return;
    g_h2a_cfg_loaded = true;
    g_h2a_cfg = { true, 72, 28, true, true, true, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_HD2D_AUDIO", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_h2a_cfg.enabled = false;
        return;
    }

    wchar_t base_dir[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&hd2d_audio_load_ini_and_init), &hm) && hm) {
        DWORD n = GetModuleFileNameW(hm, base_dir, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 48) {
            wchar_t* slash = wcsrchr(base_dir, L'\\');
            if (slash) slash[1] = L'\0';
        }
    }

    char ini_a[MAX_PATH] = {};
    WideCharToMultiByte(CP_ACP, 0, base_dir, -1, ini_a, MAX_PATH - 24, nullptr, nullptr);
    strcat(ini_a, "fm2006_speedup.ini");
    g_h2a_cfg.enabled         = GetPrivateProfileIntA("HD2DAudio", "enabled", 1, ini_a) != 0;
    g_h2a_cfg.master_volume   = static_cast<int>(GetPrivateProfileIntA("HD2DAudio", "master_volume", 72, ini_a));
    g_h2a_cfg.ambience_volume = static_cast<int>(GetPrivateProfileIntA("HD2DAudio", "ambience_volume", 28, ini_a));
    g_h2a_cfg.kicks           = GetPrivateProfileIntA("HD2DAudio", "kicks", 1, ini_a) != 0;
    g_h2a_cfg.whistles        = GetPrivateProfileIntA("HD2DAudio", "whistles", 1, ini_a) != 0;
    g_h2a_cfg.woodwork        = GetPrivateProfileIntA("HD2DAudio", "woodwork", 1, ini_a) != 0;
    g_h2a_cfg.goals           = GetPrivateProfileIntA("HD2DAudio", "goals", 1, ini_a) != 0;
    g_h2a_cfg.var_chime       = GetPrivateProfileIntA("HD2DAudio", "var_chime", 1, ini_a) != 0;
    g_h2a_cfg.ambience        = GetPrivateProfileIntA("HD2DAudio", "ambience", 1, ini_a) != 0;
    if (g_h2a_cfg.master_volume < 0)   g_h2a_cfg.master_volume = 0;
    if (g_h2a_cfg.master_volume > 100) g_h2a_cfg.master_volume = 100;
    if (g_h2a_cfg.ambience_volume < 0) g_h2a_cfg.ambience_volume = 0;
    if (g_h2a_cfg.ambience_volume > 100) g_h2a_cfg.ambience_volume = 100;

    if (!g_h2a_cfg.enabled) {
        log_newgame_diag("HD 2D++ Audio (Module 41): disabled via [HD2DAudio] enabled=0 / FM2006_NO_HD2D_AUDIO=1");
        return;
    }

    // Load native match WAVs from data\sounds\ with procedural synth fallbacks
    static const wchar_t* kWavFiles[HD2D_SFX_COUNT] = {
        L"data\\sounds\\FM_kick1.wav",
        L"data\\sounds\\FM_kick3.wav",
        L"data\\sounds\\FM_post.wav",
        L"data\\sounds\\FM_ref.wav",
        L"data\\sounds\\FM_crowd_goal.wav",
        L"data\\sounds\\FM_crowd_ooh.wav",
        L"data\\sounds\\FM_crowd_yellowcard.wav",
        L"data\\sounds\\FM_sub.wav",
        nullptr, // VAR broadcast chime (synthesized!)
        L"data\\sounds\\FM_loop2.wav",
    };

    int loaded = 0;
    for (int i = 0; i < HD2D_SFX_COUNT; ++i) {
        if (kWavFiles[i]) {
            wchar_t full[MAX_PATH];
            _snwprintf(full, MAX_PATH - 1, L"%ls%ls", base_dir, kWavFiles[i]);
            if (h2a_load_wav_mono44k(full, &g_h2a_clips[i])) ++loaded;
        }
        if (!g_h2a_clips[i].samples) {
            h2a_synth_clip(static_cast<Hd2dSfxKind>(i), &g_h2a_clips[i]);
            if (g_h2a_clips[i].samples) ++loaded;
        }
    }

    g_h2a_mm.dll = LoadLibraryA("winmm.dll");
    if (g_h2a_mm.dll) {
        g_h2a_mm.waveOutOpen            = reinterpret_cast<FnWaveOutOpen_t>(GetProcAddress(g_h2a_mm.dll, "waveOutOpen"));
        g_h2a_mm.waveOutPrepareHeader   = reinterpret_cast<FnWaveOutPrepareHeader_t>(GetProcAddress(g_h2a_mm.dll, "waveOutPrepareHeader"));
        g_h2a_mm.waveOutWrite           = reinterpret_cast<FnWaveOutWrite_t>(GetProcAddress(g_h2a_mm.dll, "waveOutWrite"));
        g_h2a_mm.waveOutUnprepareHeader = reinterpret_cast<FnWaveOutUnprepare_t>(GetProcAddress(g_h2a_mm.dll, "waveOutUnprepareHeader"));
        g_h2a_mm.waveOutReset           = reinterpret_cast<FnWaveOutReset_t>(GetProcAddress(g_h2a_mm.dll, "waveOutReset"));
        g_h2a_mm.waveOutClose           = reinterpret_cast<FnWaveOutClose_t>(GetProcAddress(g_h2a_mm.dll, "waveOutClose"));
    }

    bool mm_ok = (g_h2a_mm.waveOutOpen && g_h2a_mm.waveOutPrepareHeader &&
                  g_h2a_mm.waveOutWrite && g_h2a_mm.waveOutUnprepareHeader &&
                  g_h2a_mm.waveOutReset && g_h2a_mm.waveOutClose);
    if (mm_ok) {
        g_h2a_running.store(true, std::memory_order_release);
        g_h2a_thread = CreateThread(nullptr, 0, &h2a_mixer_thread, nullptr, 0, nullptr);
        g_h2a_initialized.store(g_h2a_thread != nullptr, std::memory_order_release);
    }

    log_newgame_diag("HD 2D++ Audio (Module 41): installed (clips=%d/%d mixer=%d vol=%d%% amb=%d%%)",
                     loaded, static_cast<int>(HD2D_SFX_COUNT),
                     g_h2a_initialized.load() ? 1 : 0,
                     g_h2a_cfg.master_volume, g_h2a_cfg.ambience_volume);
}
