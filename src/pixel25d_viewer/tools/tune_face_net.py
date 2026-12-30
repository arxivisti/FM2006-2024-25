"""tune_face_net.py - teaches a trained net the pictures of another face pack. Needs torch; the pictures are only read.

    python tune_face_net.py --net face_net.npz --faces DIR --labels face_labels_retro.csv --out face_net_retro.npz

A pack of 2005 is not a pack of 2024: other cameras, other light, other barbers. A thousand labels
made by looking at its pictures are enough for a net that has already learned to see. It gets three
haircuts more: spiky, long curls, curtains. How good it is, is measured four times on a quarter of
the labels that the net of that round has not been told about; then it learns from all of them.

A label is "player id, ABCD": haircut, hair colour, beard, skin tone in the letters of face_net.py;
a question mark says that nobody looked at that, a plus at the end that he wears a headband.
CC0-1.0.
"""
import os
for _k in ("OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_k, "4")
import argparse, csv, sys, time
from concurrent.futures import ProcessPoolExecutor
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import face_net as fn

STYLE = fn.STYLE + "pgt"  # spiky, long curls, curtains
RARE = {"r": "z", "u": "l", "k": "p", "h": "m"}
LIKE = {"p": "q", "g": "c", "t": "m"}  # a new class begins as the old one that looks most like it
NAMES = {"sty": STYLE, "col": fn.COLOUR, "bea": fn.BEARD, "ski": fn.SKIN}
WEIGHT = {"sty": 1.2, "bea": 1.0, "col": .8, "ski": .7}
STRIDE = fn.FaceNet.STRIDE


def read_labels(path):
    return {int(r[0]): r[1] for r in csv.reader(open(path, encoding="ascii")) if r and r[0].isdigit()}


def one(p):
    return fn.thumbnail(p)


def setup(net, X, Y, steps, threads):
    global W0, XT, YT, STEPS, TH
    import torch
    torch.set_num_threads(threads)
    W0, STEPS, TH = dict(np.load(net)), steps, threads
    XT, YT = torch.from_numpy(X), {k: torch.from_numpy(v) for k, v in Y.items()}


def learn(job):
    """(numbers to learn from, numbers to be asked about, seed) -> (weights, what it believes about those asked)."""
    import torch, torch.nn.functional as F
    known, asked, seed = job
    torch.manual_seed(seed)
    g = torch.Generator().manual_seed(seed)
    w = {k: torch.from_numpy(v.astype(np.float32)) for k, v in W0.items()}
    a, b = w["sty.w"], w["sty.b"]
    more = [fn.STYLE.index(LIKE[c]) for c in "pgt"]
    w["sty.w"], w["sty.b"] = torch.cat([a, a[more] + torch.randn(3, a.shape[1]) * .01]), torch.cat([b, b[more] - .7])
    w = {k: v.clone().requires_grad_(True) for k, v in w.items()}
    head = [v for k, v in w.items() if k[:3] in NAMES]
    body = [v for k, v in w.items() if k[:3] not in NAMES]

    def forward(x, drop=0.0):
        x = F.relu(F.conv2d(x, w["c0.w"], w["c0.b"], 2, 2))
        for i, s in enumerate(STRIDE):
            y = F.conv2d(F.relu(F.conv2d(x, w[f"{i}.1.w"], w[f"{i}.1.b"], s, 1)), w[f"{i}.2.w"], w[f"{i}.2.b"], 1, 1)
            x = F.relu(y + (F.conv2d(x, w[f"{i}.s.w"], w[f"{i}.s.b"], s, 0) if f"{i}.s.w" in w else x))
        x = F.relu(F.conv2d(x, w["sq.w"], w["sq.b"])).flatten(1)
        x = F.dropout(x, drop, drop > 0)
        x = F.dropout(F.relu(x @ w["fc.w"].T + w["fc.b"]), drop, drop > 0)
        return {k: x @ w[k + ".w"].T + w[k + ".b"] for k in NAMES}

    def tensor(b):
        x = b.permute(0, 3, 1, 2).float() / 255
        a = x[:, 3:]
        return torch.cat([(x[:, :3] * a + 0.5 * (1 - a) - 0.45) / 0.25, (a - 0.6) / 0.45], 1)

    def augment(b, k=0.16):  # shifted, larger or smaller, mirrored, in another light
        n = len(b)
        r = lambda *s: torch.rand(*s, generator=g) - .5
        z, m = 1 + r(n) * .16, torch.where(torch.rand(n, generator=g) < .5, -1.0, 1.0)
        th = torch.zeros(n, 2, 3)
        th[:, 0, 0], th[:, 1, 1], th[:, 0, 2], th[:, 1, 2] = z * m * 64 / 72, z * 64 / 72, r(n) * .16, r(n) * .16
        x = F.grid_sample(b.permute(0, 3, 1, 2).float(), F.affine_grid(th, (n, 4, 64, 64), align_corners=False), align_corners=False)
        t = tensor(x.permute(0, 2, 3, 1))
        t[:, :3] = t[:, :3] * (1 + r(n, 1, 1, 1) * 2 * k) * (1 + r(n, 3, 1, 1) * k * .7) + r(n, 1, 1, 1) * k * 2
        return t

    known = torch.as_tensor(known)
    S = {}
    for k, names in NAMES.items():  # neighbours that nobody would swear to
        n, y = len(names), YT[k]
        if k == "ski": t = torch.softmax(-((y[:, None] - torch.arange(n)[None]).float() ** 2) / 0.9, 1)
        else:
            near = torch.from_numpy(np.exp(-((fn.distances(k, names) / .30) ** 2))).float()
            t = near[y.clamp(min=0)] * .5
            t = t / t.sum(1, keepdim=True) * .30 + F.one_hot(y.clamp(min=0), n).float() * .64 + .06 / n
        S[k] = torch.where((y < 0)[:, None], torch.zeros_like(t), t)
    often = 0  # the rarer a look, the more often it is seen
    for k in ("sty", "bea", "col"):
        y = YT[k][known]
        f = 1 / torch.bincount(y.clamp(min=0), minlength=len(NAMES[k])).float().clamp(min=6) ** .4
        v = torch.where(y < 0, torch.zeros(len(y)), f[y.clamp(min=0)])
        often = often + v / v[v > 0].mean()
    opt = torch.optim.AdamW([{"params": body, "lr": 2.5e-4}, {"params": head, "lr": 1.5e-3}], weight_decay=.05)
    sch = torch.optim.lr_scheduler.OneCycleLR(opt, [2.5e-4, 1.5e-3], total_steps=STEPS, pct_start=.15)
    for _ in range(STEPS):
        b = known[torch.multinomial(often, 96, replacement=True, generator=g)]
        out = forward(augment(XT[b]), .25)
        loss = sum(WEIGHT[k] * -(S[k][b] * F.log_softmax(out[k], 1)).sum(1).mean() for k in NAMES)
        opt.zero_grad(); loss.backward(); opt.step(); sch.step()
    with torch.no_grad():
        c = XT[torch.as_tensor(asked)][:, 4:68, 4:68]
        p, q = forward(tensor(c)), forward(tensor(c.flip(2)))
        believed = {k: ((p[k].softmax(1) + q[k].softmax(1)) / 2).numpy() for k in NAMES}
    return {k: v.detach().numpy() for k, v in w.items()}, believed


def fit_fair(p, y, kind, names):
    """Weights of the classes with which the answers look least wrong: found by trying, on pictures the net was not told about."""
    d, fair = fn.distances(kind, names), np.ones(len(names))
    ok = y >= 0
    p, y = p[ok], y[ok]
    want = np.bincount(y, minlength=len(names)) / len(y)
    def cost(f):
        q = p * f
        z = ((q / q.sum(1, keepdims=True)) @ d).argmin(1)
        return d[y, z].mean() + .25 * np.abs(np.bincount(z, minlength=len(names)) / len(z) - want).sum()  # neither wrong nor lopsided
    best = cost(fair)
    for _ in range(3):
        for i in range(len(names)):
            for s in (.6, .75, .87, 1.15, 1.33, 1.7):
                f = fair.copy(); f[i] *= s
                c = cost(f)
                if c < best - 1e-5: best, fair = c, f
    return fair


def main():
    q = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    q.add_argument("--net", required=True); q.add_argument("--faces", required=True); q.add_argument("--labels", required=True); q.add_argument("--out", required=True)
    q.add_argument("--steps", type=int, default=420); q.add_argument("--processes", type=int, default=5)
    o = q.parse_args()
    t0 = time.time()
    say = lambda *a: print("%5.0f s " % (time.time() - t0), *a, flush=True)
    from build_player_traits import read_config
    lab, where = read_labels(o.labels), read_config(o.faces)
    U = sorted(u for u in lab if u in where)
    with ProcessPoolExecutor(8) as ex: T = list(ex.map(one, [os.path.join(o.faces, where[u]) for u in U], chunksize=40))
    U, X = [u for u, t in zip(U, T) if t is not None], np.stack([t for t in T if t is not None])
    index = lambda names, c: -1 if c == "?" else names.index(c)
    Y = {"sty": np.array([index(STYLE, RARE.get(lab[u][0], lab[u][0])) for u in U]), "col": np.array([index(fn.COLOUR, lab[u][1]) for u in U]),
         "bea": np.array([index(fn.BEARD, lab[u][2]) for u in U]), "ski": np.array([index(fn.SKIN, lab[u][3]) for u in U])}
    say(len(U), "labelled pictures")
    perm = np.random.default_rng(4).permutation(len(U))
    jobs = [(np.concatenate([perm[j::4] for j in range(4) if j != i]), perm[i::4], i) for i in range(4)] + [(np.arange(len(U)), perm[:1], 9)]
    P = {k: np.zeros((len(U), len(n))) for k, n in NAMES.items()}
    with ProcessPoolExecutor(o.processes, initializer=setup, initargs=(o.net, X, Y, o.steps, max(1, (os.cpu_count() or 8) // o.processes))) as ex:
        for (_, asked, _), (w, b) in zip(jobs, ex.map(learn, jobs)):
            if len(asked) > 1:
                for k in P: P[k][asked] = b[k]
    say("learned")
    fair = {k: fit_fair(P[k], Y[k], k, NAMES[k]) for k in ("sty", "bea", "col")}
    c = fn.choose(P, NAMES, fair)
    for k, names in NAMES.items():
        ok = Y[k] >= 0
        y, z = Y[k][ok], c[k][ok]
        d = fn.distances(k, names) if k != "ski" else np.minimum(np.abs(np.subtract.outer(np.arange(8), np.arange(8))) / 3, 1)
        line = " ".join(f"{names[i]}:{(z[y == i] == i).mean():.2f}/{(y == i).sum()}>{(z == i).sum()}" for i in range(len(names)) if (y == i).any() or (z == i).any())
        say(k, "the same %.3f, hardly to be told apart on a sprite %.3f, mean distance %.3f  " % ((y == z).mean(), (d[y, z] <= (.45 if k != "ski" else .34)).mean(), d[y, z].mean()), line)
    out = {k: v.astype(np.float16) for k, v in w.items()}
    for k, names in NAMES.items(): out["names." + k] = np.frombuffer(names.encode(), np.uint8)
    for k, f in fair.items(): out["fair." + k] = f.astype(np.float32)
    np.savez_compressed(o.out, **out)
    say("written,", os.path.getsize(o.out), "bytes")


if __name__ == "__main__":
    main()
