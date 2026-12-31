"""Makes the video that shows what is new: pixel25d_showcase_v23.mp4, and one picture of every scene.

    python -B tools/make_showcase.py [--out FOLDER] [--size 1920x1080 | 1280x720] [--lang en | ru] [--name NAME]

The viewer draws the film picture by picture (--film -) and hands it to ffmpeg, which has to be in the
PATH. No game is needed and nothing is recorded from the screen: sixty pictures for every second,
H.264 with yuv420p, so that every player and every page takes it. What there is to hear is made here
as well, out of noise and sine waves: a crowd, rain, boots on a ball. --silent leaves it out.
"""
import argparse
import os
import subprocess
import sys
import wave

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VIEWER = os.path.join(ROOT, "fm2006_pixel25d_viewer.exe")
LASTS = [8.0, 8.0, 8.4, 6.0]  # seconds, as in src/showcase.h
RATE = 48000


def sound(path):
    """The ground from the stand: made of nothing but noise, envelopes and a few sine waves."""
    r = np.random.default_rng(2006)
    total = int(sum(LASTS) * RATE)
    t = np.arange(total) / RATE
    start = np.cumsum([0.0] + LASTS)

    def slow(q, per_second):  # an envelope that wanders, so many turns a second
        n = int(total / RATE * per_second) + 3
        return np.interp(t, np.arange(n) / per_second, q.uniform(0.0, 1.0, n))

    def voices(groups, low, high, rhythm, seed):  # noise in narrow bands where voices are, each band with a rhythm and a place of its own
        q, both = np.random.default_rng(seed), np.zeros((total, 2))
        f = np.fft.rfftfreq(total, 1.0 / RATE)
        for _ in range(groups):
            at = np.exp(q.uniform(np.log(low), np.log(high)))
            band = np.exp(-0.5 * (np.log2(np.maximum(f, 1.0) / at) / 0.30) ** 2)
            x = np.fft.irfft((q.standard_normal(len(f)) + 1j * q.standard_normal(len(f))) * band, total)
            x *= (0.25 + slow(q, rhythm * q.uniform(0.7, 1.4))) / np.std(x) * (500.0 / at) ** 0.35
            side = q.uniform(0.15, 0.85)
            both[:, 0] += x * np.sqrt(1.0 - side); both[:, 1] += x * np.sqrt(side)
        return both / np.std(both)

    out = np.zeros((total, 2))
    def swell(at, up, hold, down, top):
        return top * np.clip(np.minimum((t - at) / up, (at + up + hold + down - t) / down), 0.0, 1.0)

    out += voices(26, 240, 1300, 4.5, 1) * 0.050          # thousands who talk
    roar = voices(22, 480, 2300, 1.6, 2)                  # and those who shout
    out += roar * (swell(5.6, 1.1, 0.4, 1.0, 0.055)       # the shot in the first scene
                   + swell(start[2] + 1.2, 1.1, 0.2, 0.6, 0.050)      # the free kick is on its way
                   + swell(start[2] + 2.50, 0.18, 2.6, 4.2, 0.210)    # and in
                   + swell(start[3] + 1.5, 0.9, 0.3, 1.2, 0.050))[:, None]  # the header

    def hit(at, pitch, loud, pan=0.0):  # a boot against a ball: a short low thump with a click
        n = int(0.16 * RATE); i = int(at * RATE); u = np.arange(n) / RATE
        x = np.sin(2 * np.pi * pitch * u * (1.0 - 1.1 * u)) * np.exp(-u * 38) + 0.35 * r.standard_normal(n) * np.exp(-u * 260)
        m = min(n, total - i)
        out[i:i + m, 0] += loud * x[:m] * (1.0 - 0.4 * max(pan, 0)); out[i:i + m, 1] += loud * x[:m] * (1.0 + 0.4 * min(pan, 0))

    for at, loud in ((0.45, 0.10), (1.1, 0.10), (2.2, 0.34), (4.8, 0.14), (5.7, 0.10), (6.95, 0.34), (7.4, 0.22),
                     (start[1] + 0.7, 0.10), (start[1] + 2.0, 0.26), (start[1] + 2.85, 0.12), (start[1] + 4.4, 0.26), (start[1] + 6.5, 0.32),
                     (start[2] + 1.3, 0.42), (start[3] + 1.1, 0.30), (start[3] + 2.15, 0.20), (start[3] + 2.6, 0.22)):
        hit(at, 96, loud)

    def whistle(at, long, loud):  # a pea whistle: two tones that beat, and the pea
        n = int(long * RATE); i = int(at * RATE); u = np.arange(n) / RATE
        x = (np.sin(2 * np.pi * 2350 * u) + np.sin(2 * np.pi * 2480 * u)) * (0.62 + 0.38 * np.sin(2 * np.pi * 31 * u)) * np.minimum(1.0, np.minimum(u / 0.012, (long - u) / 0.03))
        out[i:i + n] += loud * x[:, None]

    whistle(start[1] + 4.85, 0.26, 0.030)
    whistle(start[2] + 0.35, 0.34, 0.034)
    # Rain in the second scene, wind in the last.
    hiss = np.diff(r.standard_normal((total + 1, 2)), axis=0)
    wet = np.clip(np.minimum((t - start[1]) / 0.5, (start[2] - t) / 0.5), 0.0, 1.0)
    out += hiss * (0.030 * wet)[:, None]
    out += voices(5, 90, 240, 0.7, 9) * (np.clip(np.minimum((t - start[3]) / 0.6, (start[4] - t) / 0.6), 0.0, 1.0) * 0.040)[:, None]
    for k in range(4):  # the picture fades between the scenes, and so does everything one hears
        a, b = start[k], start[k + 1]
        inside = (t >= a) & (t < b)
        out[inside] *= np.clip(np.minimum((t[inside] - a) / 0.30, (b - t[inside]) / 0.35), 0.0, 1.0)[:, None]
    out = np.tanh(out * 1.6) * 0.72
    with wave.open(path, "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes((np.clip(out, -1, 1) * 32000).astype("<i2").tobytes())


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--out", default=os.path.join(ROOT, "showcase"))
    p.add_argument("--size", default="1920x1080")
    p.add_argument("--lang", default="en", choices=("en", "ru"))
    p.add_argument("--name", default="pixel25d_showcase_v23.mp4")
    p.add_argument("--silent", action="store_true")
    a = p.parse_args()
    w, h = (int(x) for x in a.size.split("x"))
    os.makedirs(a.out, exist_ok=True)
    target, track = os.path.join(a.out, a.name), os.path.join(ROOT, "build", "tmp", "showcase.wav")
    os.makedirs(os.path.dirname(track), exist_ok=True)
    command = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{w}x{h}", "-r", "60", "-i", "-"]
    if not a.silent:
        sound(track)
        command += ["-i", track, "-c:a", "aac", "-b:a", "160k", "-shortest"]
    command += ["-c:v", "libx264", "-preset", "medium", "-crf", "17", "-pix_fmt", "yuv420p", "-profile:v", "high", "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709",
                "-vf", "scale=out_color_matrix=bt709:out_range=tv", "-movflags", "+faststart", target]
    film = [VIEWER, "--film", "-", "--shots", a.out, "--size", str(w), str(h), "--lang", a.lang]
    draw = subprocess.Popen(film, stdout=subprocess.PIPE)
    code = subprocess.run(command, stdin=draw.stdout).returncode
    draw.stdout.close()
    if draw.wait() or code:
        sys.exit(f"failed: viewer {draw.returncode}, ffmpeg {code}")
    print(f"{target}  {os.path.getsize(target):,} bytes")


if __name__ == "__main__":
    main()
