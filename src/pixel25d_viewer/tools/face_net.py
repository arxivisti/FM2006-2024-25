"""face_net.py - what can be seen on a portrait: haircut, hair colour, beard, skin tone.

A small convolutional net (0.9 million weights) looks at a 64x64 thumbnail. Here is
everything that using it takes: the loading of a picture and a numpy version of the net.
With torch installed it runs five times as fast, without it the numbers are the same.
Training needs torch and lives in train_face_net.py. The weights are learned from the
owner's own face pack and stay with him; neither a picture nor a weight is part of the viewer.
CC0-1.0.
"""
import numpy as np
import cv2
try:
    import torch
except ImportError:
    torch = None

# One letter per class, as the hand-made labels are written: haircut, hair colour, beard, skin.
STYLE = "bzsqmcald"    # bald, buzz cut, short, quiff, medium, curly, afro, long, dreads
COLOUR = "kdntyopgwx"  # black, dark brown, brown, light brown, blond, red, platinum, grey, white, none to be seen
BEARD = "012345"       # none, stubble, moustache, goatee, full, long
SKIN = "01234567"      # from the lightest to the darkest
HEADS = {"sty": len(STYLE), "col": len(COLOUR), "bea": len(BEARD), "ski": len(SKIN)}
RARE = {"r": "z", "u": "d", "k": "q", "h": "m"}  # receding, bun, mohawk, headband: too few to be learned as classes of their own

SIZE = 72  # of a thumbnail; the net sees 64x64 of it

# How far apart two classes are on a sprite of thirty pixels: 0 the same, 1 nothing in common, which is what pairs count that are not listed.
APART = {
    "sty": {"ps": .3, "pq": .2, "pm": .45, "pz": .6, "pc": .5, "gl": .3, "gc": .35, "ga": .45, "gm": .5, "gd": .5, "gt": .55, "tm": .2, "tl": .4, "tq": .5, "ts": .55, "bz": .45, "zs": .35, "sq": .25, "qm": .4, "mc": .4, "ca": .4, "sc": .5, "qc": .45, "sm": .5, "dl": .5, "dc": .6, "da": .6, "lm": .4, "dz": .7, "lc": .6, "am": .7},
    "bea": {"01": .45, "14": .45, "13": .35, "34": .45, "03": .7, "23": .35, "12": .4, "02": .55, "24": .6, "45": .35, "15": .8, "35": .7, "05": 1.2, "25": .9},
    "col": {"kd": .25, "dn": .3, "kn": .5, "nt": .35, "dt": .6, "ty": .35, "ny": .7, "yp": .4, "tp": .7, "pg": .4, "gw": .35, "pw": .35, "on": .5, "ot": .45, "oy": .5, "od": .7, "gn": .8, "gk": .8, "gd": .8, "gt": .6}}
# The net likes some answers too much. Fitted on 639 labelled faces it had not been told about.
FAIR = {"sty": [1.39, 0.96, 0.9, 1.75, 0.91, 0.54, 0.9, 0.9, 1.21],
        "bea": [2.34, 0.78, 0.89, 0.78, 0.89, 0.89],
        "col": [0.91, 0.91, 1.41, 1.22, 1.77, 1.15, 0.68, 0.54, 0.91, 1.04]}


def distances(kind, names=None):
    names = names or {"sty": STYLE, "bea": BEARD, "col": COLOUR}[kind]
    d = 1 - np.eye(len(names))
    for pair, x in APART[kind].items():
        if pair[0] not in names or pair[1] not in names: continue  # a haircut only a later net knows
        a, b = names.index(pair[0]), names.index(pair[1])
        d[a, b] = d[b, a] = x
    return d


def choose(p, names=None, fair=None):
    """Not the likeliest class but the one that will look least wrong: whoever may be shaven or bearded gets stubble."""
    names, fair = names or {"sty": STYLE, "bea": BEARD, "col": COLOUR}, fair or FAIR
    out, bald = {}, names["sty"].index("b")
    for kind in FAIR:
        q = p[kind] * np.array(fair[kind])
        q = q / q.sum(1, keepdims=True)
        out[kind] = (q @ distances(kind, names[kind])).argmin(1)
    out["sty"] = np.where(p["sty"][:, bald] > .35, bald, out["sty"])  # nothing lies between a bald head and hair
    x = COLOUR.index("x")  # no hair to be seen is an answer for bald men only
    q = p["col"] * np.array(fair["col"])
    q[:, x] = 0
    out["col"] = np.where(out["sty"] == bald, x, (q @ distances("col")[:, :x]).argmin(1))
    out["ski"] = np.rint((p["ski"] * np.arange(len(SKIN))).sum(1)).astype(int)  # the tones are a scale: its middle, not its peak
    return out


def thumbnail(path, n=SIZE):
    """A picture as n x n x 4 bytes (blue, green, red, opacity), or None when it cannot be read. Only ever opens it for reading."""
    try:
        a = cv2.imdecode(np.fromfile(path, np.uint8), cv2.IMREAD_UNCHANGED)
    except (OSError, cv2.error):
        return None
    if a is None:
        return None
    if a.dtype != np.uint8:
        a = (a / 257).astype(np.uint8)
    if a.ndim == 2:
        a = cv2.cvtColor(a, cv2.COLOR_GRAY2BGRA)
    if a.shape[2] == 3:
        a = np.dstack([a, np.full(a.shape[:2], 255, np.uint8)])
    f = a.astype(np.float32)
    f[..., :3] *= f[..., 3:] / 255
    f = cv2.resize(f, (n, n), interpolation=cv2.INTER_AREA)
    al = f[..., 3:]
    rgb = np.where(al > 8, f[..., :3] * 255 / np.maximum(al, 1), 0)
    return np.dstack([rgb, al]).clip(0, 255).astype(np.uint8)


def tensor(b):
    """n x 64 x 64 x 4 bytes -> n x 4 x 64 x 64 numbers; what is transparent becomes grey."""
    x = b.transpose(0, 3, 1, 2).astype(np.float32) / 255
    a = x[:, 3:]
    return np.concatenate([(x[:, :3] * a + 0.5 * (1 - a) - 0.45) / 0.25, (a - 0.6) / 0.45], 1)


def conv(x, w, b, stride, pad):
    n, c, h, wd = x.shape
    k = w.shape[2]
    if k == 1:
        y = x[:, :, ::stride, ::stride]
        s = y.shape
        return (w.reshape(w.shape[0], -1) @ y.reshape(n, c, -1) + b[None, :, None]).reshape(n, w.shape[0], s[2], s[3])
    x = np.pad(x, ((0, 0), (0, 0), (pad, pad), (pad, pad)))
    v = np.lib.stride_tricks.sliding_window_view(x, (k, k), (2, 3))[:, :, ::stride, ::stride]  # n c H W k k
    H, W = v.shape[2:4]
    v = v.transpose(0, 2, 3, 1, 4, 5).reshape(n * H * W, c * k * k)
    return (v @ w.reshape(w.shape[0], -1).T + b).reshape(n, H, W, -1).transpose(0, 3, 1, 2)


def softmax(x):
    e = np.exp(x - x.max(1, keepdims=True))
    return e / e.sum(1, keepdims=True)


class FaceNet:
    """The trained net without torch. Weights: a .npz written by train_face_net.py."""

    STRIDE = (1, 2, 1, 2, 1, 2)

    def __init__(self, path, plain=False):
        z = np.load(path)
        # A net tuned to another pack brings its own classes and its own weights for them.
        self.names = {"sty": STYLE, "col": COLOUR, "bea": BEARD, "ski": SKIN} | {k[6:]: bytes(z[k]).decode() for k in z.files if k.startswith("names.")}
        self.fair = FAIR | {k[5:]: z[k].astype(np.float64) for k in z.files if k.startswith("fair.")}
        self.w = {k: z[k].astype(np.float32) for k in z.files if not k.startswith(("names.", "fair."))}
        self.fast = torch is not None and not plain
        if self.fast:
            self.w = {k: torch.from_numpy(v) for k, v in self.w.items()}

    def layer(self, x, name, stride, pad):
        if self.fast:
            return torch.nn.functional.conv2d(x, self.w[name + ".w"], self.w[name + ".b"], stride, pad)
        return conv(x, self.w[name + ".w"], self.w[name + ".b"], stride, pad)

    def forward(self, x):
        up = (lambda v: v.clamp(min=0)) if self.fast else (lambda v: np.maximum(v, 0))
        if self.fast:
            x = torch.from_numpy(np.ascontiguousarray(x))
        x = up(self.layer(x, "c0", 2, 2))
        for i, s in enumerate(self.STRIDE):
            y = self.layer(up(self.layer(x, f"{i}.1", s, 1)), f"{i}.2", 1, 1)
            x = up(y + (self.layer(x, f"{i}.s", s, 0) if f"{i}.s.w" in self.w else x))
        x = up(self.layer(x, "sq", 1, 0)).reshape(len(x), -1)
        x = up(x @ self.w["fc.w"].T + self.w["fc.b"])
        out = {k: x @ self.w[k + ".w"].T + self.w[k + ".b"] for k in HEADS}
        return {k: v.numpy() for k, v in out.items()} if self.fast else out

    def look(self, thumbs):
        """Probabilities for every class: a face and its mirror image, averaged."""
        x = tensor(thumbs[:, 4:68, 4:68])
        a, b = self.forward(x), self.forward(x[..., ::-1])
        return {k: (softmax(a[k]) + softmax(b[k])) / 2 for k in HEADS}
