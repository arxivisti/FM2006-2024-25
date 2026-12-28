"""train_face_net.py - teaches the net of face_net.py to read portraits. Needs torch; the pictures are only read.

    python train_face_net.py --faces DIR --labels face_labels.csv --first player_appearance.bin --work TEMPDIR --out face_net.npz

  1. the rough older table of looks (any table with "player id, skin, hair, haircut") teaches it to see at all;
  2. the labels teach it the classes that matter; a quarter of them is kept back;
  3. what it now believes about a hundred thousand faces teaches a second net, rare looks more often than common ones;
  4. the labels once more. The quarter kept back says how good that is; then it learns from that quarter too.

It learns what is visible on a picture (hair, beard, skin tone) and nothing else about the person.
With --again only step 4 is done, for labels that were added later: three minutes instead of half an hour.
TEMPDIR holds thumbnails of the faces: delete it afterwards. CC0-1.0.
"""
import argparse, csv, os, pickle, struct, time
from concurrent.futures import ProcessPoolExecutor
import numpy as np
import torch, torch.nn as nn, torch.nn.functional as Fn
from face_net import BEARD, COLOUR, HEADS, RARE, SIZE, SKIN, STYLE, thumbnail


class Block(nn.Module):
    def __init__(s, a, b, stride):
        super().__init__()
        s.c1, s.b1 = nn.Conv2d(a, b, 3, stride, 1, bias=False), nn.BatchNorm2d(b)
        s.c2, s.b2 = nn.Conv2d(b, b, 3, 1, 1, bias=False), nn.BatchNorm2d(b)
        s.sk = nn.Identity() if a == b and stride == 1 else nn.Sequential(nn.Conv2d(a, b, 1, stride, 0, bias=False), nn.BatchNorm2d(b))

    def forward(s, x):
        return Fn.relu(s.b2(s.c2(Fn.relu(s.b1(s.c1(x))))) + s.sk(x))


class Net(nn.Module):  # where something is matters, so the last 4x4 map is kept
    def __init__(s, heads, w=(24, 48, 96, 128), d=256):
        super().__init__()
        s.c0, s.b0 = nn.Conv2d(4, w[0], 5, 2, 2, bias=False), nn.BatchNorm2d(w[0])
        s.body = nn.Sequential(Block(w[0], w[0], 1), Block(w[0], w[1], 2), Block(w[1], w[1], 1), Block(w[1], w[2], 2), Block(w[2], w[2], 1), Block(w[2], w[3], 2))
        s.sq, s.fc = nn.Conv2d(w[3], 48, 1), nn.Linear(48 * 16, d)
        s.heads = nn.ModuleDict({k: nn.Linear(d, n) for k, n in heads.items()})

    def forward(s, x, p=0.0):
        x = Fn.relu(s.sq(s.body(Fn.relu(s.b0(s.c0(x)))))).flatten(1)
        e = Fn.dropout(Fn.relu(s.fc(Fn.dropout(x, p, s.training))), p, s.training)
        return {k: h(e) for k, h in s.heads.items()}


def tensor(b):
    x = b.permute(0, 3, 1, 2).float() / 255
    a = x[:, 3:]
    return torch.cat([(x[:, :3] * a + 0.5 * (1 - a) - 0.45) / 0.25, (a - 0.6) / 0.45], 1)


def centre(b):
    return tensor(b[:, 4:68, 4:68])


def augment(b, g, k=0.18):  # shifted, mirrored, in another light
    n, o = len(b), torch.randint(0, SIZE - 63, (2,), generator=g)
    b = b[:, int(o[0]):int(o[0]) + 64, int(o[1]):int(o[1]) + 64]
    b = torch.where((torch.rand(n, generator=g) < .5)[:, None, None, None], b.flip(2), b)
    r = lambda *s: torch.rand(*s, generator=g) - .5
    t = tensor(b).clone()
    t[:, :3] = t[:, :3] * (1 + r(n, 1, 1, 1) * 2 * k) * (1 + r(n, 3, 1, 1) * k * .7) + r(n, 1, 1, 1) * k * 2
    return t


def soft(y, n, near):  # neighbours that nobody would swear to
    t = Fn.one_hot(y, n).float() * 0.88 + 0.12 / n
    for a, b, w in near:
        q = y == a
        t[q] *= 1 - w
        t[q, b] += w
    return t / t.sum(1, keepdim=True)


NEAR = {"sty": [(1, 2, .12), (2, 1, .08), (2, 3, .10), (3, 2, .12), (4, 3, .10), (3, 4, .05), (5, 4, .08), (6, 5, .10)],
        "col": [(0, 1, .08), (1, 0, .15), (1, 2, .10), (2, 1, .10), (2, 3, .08), (3, 2, .10), (3, 4, .10), (4, 3, .10), (6, 4, .15), (5, 2, .12)],
        "bea": [(0, 1, .08), (1, 0, .15), (1, 4, .12), (4, 1, .10), (4, 5, .05), (5, 4, .12), (3, 4, .12), (2, 3, .12)]}
WEIGHT = {"sty": 1.0, "bea": 1.0, "col": .8, "ski": .7}


def one(p):
    return thumbnail(p)


def thumbnails(faces, first, labels, work, limit, threads):
    """The labelled players and as many others of the older table as asked for."""
    a, b = os.path.join(work, "thumbs.npy"), os.path.join(work, "thumbs.pkl")
    if os.path.exists(a) and os.path.exists(b):
        return np.load(a, mmap_mode="r"), pickle.load(open(b, "rb"))
    from build_player_traits import read_config
    where = read_config(faces, threads)
    rng = np.random.default_rng(5)
    rest = np.array(sorted(set(where) & set(first) - set(labels)), dtype=np.int64)
    uids = [u for u in labels if u in where] + rng.permutation(rest)[:limit].tolist()
    m = np.lib.format.open_memmap(a, "w+", np.uint8, (len(uids), SIZE, SIZE, 4))
    with ProcessPoolExecutor(threads) as ex:
        for i, t in enumerate(ex.map(one, [os.path.join(faces, where[u]) for u in uids], chunksize=200)):
            if t is not None:
                m[i] = t
    m.flush()
    pickle.dump(uids, open(b, "wb"))
    return np.load(a, mmap_mode="r"), uids


def optimiser(net, lr, steps, head=None):
    body = [p for n, p in net.named_parameters() if not n.startswith("heads")]
    o = torch.optim.AdamW([{"params": body}, {"params": net.heads.parameters()}], lr=lr, weight_decay=.05)
    return o, torch.optim.lr_scheduler.OneCycleLR(o, [lr, head or lr], total_steps=steps, pct_start=.15)


def main():
    q = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    q.add_argument("--faces", required=True); q.add_argument("--labels", required=True); q.add_argument("--first", required=True)
    q.add_argument("--work", required=True); q.add_argument("--out", required=True)
    q.add_argument("--threads", type=int, default=10); q.add_argument("--others", type=int, default=100000); q.add_argument("--steps", type=int, default=1200)
    q.add_argument("--again", action="store_true", help="only step 4, after more labels have been added; needs the TEMPDIR of the first run")
    o = q.parse_args()
    torch.set_num_threads(o.threads)
    t0 = time.time()
    say = lambda *a: print(*a, "%.0f s" % (time.time() - t0), flush=True)

    lab = {int(r[0]): r[1] for r in csv.reader(open(o.labels, encoding="ascii")) if r and r[0].isdigit()}
    raw = open(o.first, "rb").read()
    first = {u: (s, c, h) for u, s, c, h, _ in struct.iter_unpack("<IBBBB", raw[16:16 + 8 * struct.unpack_from("<I", raw, 8)[0]])}
    M, uids = thumbnails(o.faces, first, lab, o.work, o.others, o.threads)
    at = {u: i for i, u in enumerate(uids)}
    lu = [u for u in lab if u in at]
    X = torch.from_numpy(np.array(M[[at[u] for u in lu]]))
    Y = {"sty": torch.tensor([STYLE.index(RARE.get(lab[u][0], lab[u][0])) for u in lu]), "col": torch.tensor([COLOUR.index(lab[u][1]) for u in lu]),
         "bea": torch.tensor([BEARD.index(lab[u][2]) for u in lu]), "ski": torch.tensor([SKIN.index(lab[u][3]) for u in lu])}
    S = {k: soft(Y[k], HEADS[k], NEAR[k]) for k in NEAR}
    S["ski"] = torch.softmax(-((Y["ski"][:, None] - torch.arange(8)[None]).float() ** 2) / 0.9, 1)
    perm = torch.randperm(len(lu), generator=torch.Generator().manual_seed(4))
    held, known = perm[::4], torch.cat([perm[i::4] for i in range(1, 4)])
    say(len(uids), "thumbnails,", len(lu), "labelled,", len(held), "of them kept back;")
    take = lambda ix: torch.from_numpy(np.asarray(M[np.sort(ix)]))

    def rare(ix):  # the rarer a look, the more often it is seen
        w = 0
        for k in ("sty", "bea", "col"):
            f = 1 / torch.bincount(Y[k][ix], minlength=HEADS[k]).float().clamp(min=4) ** .5
            w = w + f[Y[k][ix]] / f[Y[k][ix]].mean()
        return w

    def loss_of(out, want, ix):
        return sum(WEIGHT[k] * Fn.cross_entropy(out[k], want[k][ix]) for k in HEADS)

    def learn(start, ix, seed, steps, lr=6e-4, head=4e-3):  # from the labels alone
        torch.manual_seed(seed)
        g, net = torch.Generator().manual_seed(seed), Net(HEADS)
        net.load_state_dict(start, strict=False)
        net = net.to(memory_format=torch.channels_last).train()
        opt, sch = optimiser(net, lr, steps, head)
        w = rare(ix)
        for _ in range(steps):
            b = ix[torch.multinomial(w, 128, replacement=True, generator=g)]
            loss = loss_of(net(augment(X[b], g).to(memory_format=torch.channels_last), .25), S, b)
            opt.zero_grad(); loss.backward(); opt.step(); sch.step()
        return net.eval()

    def believe(net, b):
        with torch.no_grad():
            p, r = net(centre(b)), net(centre(b.flip(2)))
        return {k: (p[k].softmax(1) + r[k].softmax(1)) / 2 for k in HEADS}

    def report(name, p, ix):
        say(name)
        for k, names in (("sty", STYLE), ("bea", BEARD), ("col", COLOUR), ("ski", SKIN)):
            y, z = Y[k][ix], p[k].argmax(1)
            line = " ".join(f"{names[c]}:{(z[y == c] == c).float().mean():.2f}/{int((y == c).sum())}" for c in range(HEADS[k]) if (y == c).any())
            print(f"   {k} {(z == y).float().mean():.3f}" + (f", within one step {((z - y).abs() <= 1).float().mean():.3f}" if k == "ski" else ""), line, flush=True)

    done = os.path.join(o.work, "pupil.pt")
    if o.again:
        pupil = torch.load(done)
    else:
        # 1. Eyes.
        keep = lambda net: {k: v for k, v in net.state_dict().items() if not k.startswith("heads")}
        p1 = os.path.join(o.work, "eyes.pt")
        if os.path.exists(p1):
            eyes = torch.load(p1)
        else:
            torch.manual_seed(1)
            g, net = torch.Generator().manual_seed(1), Net({"skin": 6, "hair": 7, "cut": 6}).to(memory_format=torch.channels_last).train()
            old = torch.tensor([first.get(u, (-1, -1, -1)) for u in uids])
            opt, sch = optimiser(net, 4e-3, o.steps)
            order = np.random.default_rng(1).permutation(len(uids))
            for s in range(o.steps):
                ix = np.sort(np.take(order, range(s * 256, s * 256 + 256), mode="wrap"))
                out = net(augment(take(ix), g).to(memory_format=torch.channels_last), .1)
                loss = sum(Fn.cross_entropy(out[k], old[ix, i], ignore_index=-1, label_smoothing=.05) for i, k in enumerate(("skin", "hair", "cut")))
                opt.zero_grad(); loss.backward(); opt.step(); sch.step()
                if s % 200 == 199: say("eyes", s + 1, "%.3f" % loss.item())
            eyes = keep(net)
            torch.save(eyes, p1)

        # 2. Two teachers, and what they believe.
        teachers = [learn(eyes, known, seed, 420) for seed in (1, 2)]
        both = [believe(t, X[held]) for t in teachers]
        report("teachers", {k: (both[0][k] + both[1][k]) / 2 for k in HEADS}, held)
        P = {k: [] for k in HEADS}
        for i in range(0, len(uids), 1000):
            a, b = (believe(t, torch.from_numpy(np.asarray(M[i:i + 1000]))) for t in teachers)
            for k in HEADS: P[k].append((a[k] + b[k]) / 2)
        P = {k: torch.cat(v) for k, v in P.items()}
        say("believed")

        # 3. The pupil: three quarters of what it sees are beliefs, a quarter are labels.
        w = 0
        for k in ("sty", "bea", "col"):
            f = 1 / P[k].sum(0).clamp(min=50) ** .5
            w = w + (P[k] * f).sum(1) / (P[k] * f).sum(1).mean()
        w[torch.tensor([at[lu[i]] for i in held.tolist()])] = 0
        torch.manual_seed(3)
        g, net = torch.Generator().manual_seed(3), Net(HEADS).to(memory_format=torch.channels_last)
        net.load_state_dict(eyes, strict=False)
        net.train()
        opt, sch = optimiser(net, 2.5e-3, o.steps, 4e-3)
        wk = rare(known)
        for s in range(o.steps):
            a = torch.sort(torch.multinomial(w, 192, replacement=True, generator=g))[0]
            b = known[torch.multinomial(wk, 64, replacement=True, generator=g)]
            out = net(augment(torch.cat([torch.from_numpy(np.asarray(M[a.numpy()])), X[b]]), g).to(memory_format=torch.channels_last), .15)
            loss = sum(WEIGHT[k] * Fn.cross_entropy(out[k], torch.cat([P[k][a], S[k][b]])) for k in HEADS)
            opt.zero_grad(); loss.backward(); opt.step(); sch.step()
            if s % 200 == 199: say("pupil", s + 1, "%.3f" % loss.item())
        pupil = net.eval().state_dict()
        torch.save(pupil, done)
        report("pupil", believe(net, X[held]), held)

    # 4. The labels once more, gently; what is reported has not seen the quarter kept back.
    if not o.again:
        report("pupil after the labels", believe(learn(pupil, known, 5, 160, 2e-4, 2e-4), X[held]), held)
    final = learn(pupil, torch.arange(len(lu)), 6, 400 if o.again else 200, 2e-4, 2e-4)

    # Batch norms are folded into the convolutions before them: half the layers, the same numbers.
    d, out = final.state_dict(), {}
    def fold(name, c, b):
        k = d[b + ".weight"] / torch.sqrt(d[b + ".running_var"] + 1e-5)
        out[name + ".w"], out[name + ".b"] = d[c + ".weight"] * k[:, None, None, None], d[b + ".bias"] - d[b + ".running_mean"] * k
    fold("c0", "c0", "b0")
    for i in range(6):
        fold(f"{i}.1", f"body.{i}.c1", f"body.{i}.b1"); fold(f"{i}.2", f"body.{i}.c2", f"body.{i}.b2")
        if f"body.{i}.sk.0.weight" in d: fold(f"{i}.s", f"body.{i}.sk.0", f"body.{i}.sk.1")
    for k in ("sq", "fc"): out[k + ".w"], out[k + ".b"] = d[k + ".weight"], d[k + ".bias"]
    for k in HEADS: out[k + ".w"], out[k + ".b"] = d[f"heads.{k}.weight"], d[f"heads.{k}.bias"]
    np.savez_compressed(o.out, **{k: v.numpy().astype(np.float16) for k, v in out.items()})
    from face_net import FaceNet
    a, b = FaceNet(o.out).look(X[:64].numpy()), believe(final, X[:64])
    say("written,", os.path.getsize(o.out), "bytes; without torch the same to", "%.4f" % max(float(np.abs(a[k] - b[k].numpy()).max()) for k in HEADS))


if __name__ == "__main__":
    main()
