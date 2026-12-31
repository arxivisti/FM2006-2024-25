"""build_player_traits.py - looks and bodies of real players as a few small numbers each.

    python build_player_traits.py --people people_db.dat --faces FACEPACK_DIR --net face_net.npz --out pixel25d_player_traits.bin

and once more for the years up to 2012, from a pack of that time and the databases of 2005 and 2008:

    python build_player_traits.py --people 2005_06/people_db.dat 2008_09/people_db.dat --bodies people_db.dat --faces RETRO_DIR
           --net face_net_retro.npz --labels face_labels_retro.csv --out pixel25d_player_traits_retro.bin

Reads, and never writes, two things that belong to the owner of the game:
  - people_db.dat of Football Manager 2006: who is a player, his nation, height and weight;
  - a face pack, a folder of folders with pictures and a config.xml each. It may be left out.
For every picture of a player it writes down skin tone, haircut, hair colour, beard and beard
colour, as numbers of a palette; 8 bytes a man with his id, height and weight. No picture,
no name and no path gets into the file. The format is explained in src/appearance.h.

With several databases a man's height and weight come from the first that knows them: half of
the players of 2005 have none there, but one database or another of later years does.

The years before 2005 have a pack and a table of their own once more, with rules of their own:

    python build_player_traits.py --people 1999_00/people_db.dat --bodies ... --faces 1999_DIR --net face_net_retro.npz --labels face_labels_1999.csv
           --old-school --borrow pixel25d_player_traits_retro.bin 2005_06/people_db.dat look --borrow pixel25d_player_traits.bin people_db.dat skin
           --out pixel25d_player_traits_1999.bin

--old-school: no cut and no beard of later years is dealt to anybody whose picture is not there. --borrow: a man
without a picture in this pack gets his look out of the table of other years, or only his skin, but never by his
number alone: born in the same year and in the same country, he has to be the same man in both databases.

Whoever has no picture gets nothing invented here: the viewer deals him one of the looks of
his countrymen by his id. For that every nation with enough pictures has a deck of 64 cards.
CC0-1.0.
"""
import os
for _k in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_k, "1")  # many processes with one thread each
import argparse, collections, csv, hashlib, json, re, struct, sys, time
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
CARDS, ENOUGH = 64, 40  # cards in a deck; a nation with fewer faces than that gets none

# The numbers of src/palette.h.
HAIR = {"y": 0, "t": 1, "n": 2, "k": 3, "o": 4, "g": 5, "d": 6, "p": 7, "w": 8, "x": 6}
CUT = {"b": 0, "s": 1, "m": 2, "l": 3, "a": 4, "h": 5, "z": 6, "r": 7, "q": 8, "c": 9, "u": 10, "d": 11, "k": 12, "p": 13, "g": 14, "t": 15}
CUTS = ["bald", "short", "medium", "long", "afro", "headband", "buzz cut", "receding", "quiff", "curly", "bun", "dreads", "mohawk", "spiky", "long curls", "curtains"]
HAIRS = ["blond", "light brown", "brown", "black", "red", "grey", "dark brown", "platinum", "white"]
BEARDS = ["none", "stubble", "moustache", "goatee", "full", "long"]


def pack(skin, color, style, beard, beard_color, cm, kg, face, band=False):
    h = min(max(cm - 149, 1), 63) if cm else 0
    w = min(max(kg - 45, 1), 63) if kg else 0
    return skin | color << 3 | style << 7 | beard << 11 | beard_color << 14 | h << 18 | w << 24 | (1 << 30 if face else 0) | (1 << 31 if band else 0)


def unpack(v):
    h, w = v >> 18 & 63, v >> 24 & 63
    return {"skin": v & 7, "hair": HAIRS[v >> 3 & 15], "haircut": CUTS[v >> 7 & 15], "beard": BEARDS[v >> 11 & 7], "beard colour": HAIRS[v >> 14 & 15],
            "cm": 149 + h if h else 0, "kg": 45 + w if w else 0, "face": bool(v >> 30 & 1), "headband": bool(v >> 31)}


# ---- the database --------------------------------------------------------------------------
class People:
    """people_db.dat: a list of records of varying length. Everything but the wanted fields is stepped over."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self.d = f.read()
        self.players = []  # (id, cm or 0, kg or 0, ability, year of birth, nation record)
        self.rows = {}     # number of a record -> (id, number of his abilities, ability, year of birth), players only
        self.read()

    def i4(self, p): return struct.unpack_from("<i", self.d, p)[0]
    def i2(self, p): return struct.unpack_from("<h", self.d, p)[0]
    def i1(self, p): return struct.unpack_from("<b", self.d, p)[0]

    def string(self, p):
        n = self.i4(p)
        return p + 4 if n == 0 else p + 6 + n * 2

    def player(self, p):
        d, i1 = self.d, self.i1
        p += 59; n = i1(p); p += 1 + max(n, 0) * 6 + 39
        p += 17 if d[p] else 1
        f = d[p]; p += 1
        if f:
            n = i1(p); p += 1
            for _ in range(max(0, n)): p = self.string(p + 4) + 16
            n = i1(p); p += 1
            for _ in range(max(0, n)):
                p += 20
                if d[p - 1]: p += 39
            p += 1
            if d[p - 1]: p += 26
        n = i1(p); p += 1
        for _ in range(max(0, n)):
            t = d[p]; p += 1
            if t != 0xFF: p += {0: 3, 1: 5, 2: 5, 3: 8, 4: 4}[t]
        f = d[p]; p += 1
        if f:
            n = i1(p); p += 1
            for _ in range(max(0, n)):
                p += 5
                for _ in range(max(0, i1(p - 1))):
                    p += 14
                    if d[p - 1]: p += 30
            p += 1
            if d[p - 1]:
                n = i1(p); p += 1
                for _ in range(max(0, n)):
                    p += 0x2F + 10
                    if d[p - 1]: p += 14
        return p + 8

    def contract(self, p, t):
        if t in (0, 5): return p + 28 + max(self.i1(p + 27), 0) * 5 + 41
        return p + {1: 45, 2: 38, 3: 0, 4: 0}[t]

    def base(self, p):
        d, i1 = self.d, self.i1
        p = self.string(p + 12)
        year, nation = struct.unpack_from("<H", d, p + 2)[0], self.i4(p + 5)
        p += 4 + 31 + 9
        p += 1 + 4 * d[p] + 8
        n = i1(p); p += 1
        for _ in range(max(0, n)): p = self.contract(p + 1, d[p])
        n = i1(p); p += 1
        for _ in range(max(0, n)):
            p = self.contract(p + 11, d[p]) + 25
            if d[p - 1]: p += 18 + max(self.i2(p + 16), 0) * 8
        p += 1
        if d[p - 1]:
            p += 1 + max(i1(p), 0) * 8
            p += 4 + max(self.i4(p), 0) * 8 + 1
        p += 2 + max(self.i2(p), 0) * 4
        n = i1(p); p += 1
        for _ in range(max(0, n)): p = self.string(p) + 4
        return p + 9, year, nation

    def read(self):
        d, pos = self.d, 9
        count = self.i4(pos); pos += 16
        for _ in range(count):
            slot, t = self.i4(pos), d[pos + 4]
            pos += 5
            man, year, nation = None, 0, -1
            if t == 1: pos += 22
            elif t in (2, 3): man, pos = pos, self.player(pos) + (22 if t == 3 else 0)
            elif t == 4: pos += 25 + max(self.i1(pos + 24), 0) * 23
            elif t == 5: pos = self.string(self.string(pos)) + 1
            if t in (1, 2, 3, 4): pos, year, nation = self.base(pos)
            row, uid = struct.unpack_from("<ii", d, pos + 2)
            if row != slot: raise ValueError(f"record {slot} of the database is not where it should be")
            pos += 12 if t == 3 else 10
            if man is not None:
                kg, cm = struct.unpack_from("<hh", d, man + 37)
                body = (cm, kg if kg >= 45 else 0) if cm >= 150 and (cm, kg) != (180, 75) else (0, 0)  # 180 cm and 75 kg is what an empty field looks like
                ability = struct.unpack_from("<H", d, man + 6)[0]
                self.players.append((uid, *body, ability, year, nation))
                self.rows[slot] = (uid, self.i4(man + 10), ability, year)
        pos += 4 + self.i4(pos) * 17  # what kind of people they are; behind it 89 bytes of abilities each
        self.abilities, self.known = pos + 4, self.i4(pos)

    def influence(self, row):
        """How much the others listen to him, 1 to 20; 0 when nobody knows."""
        return self.d[self.abilities + row * 89 + 1 + 0x41] if 0 <= row < self.known else 0


def merge(first, others):
    """Players of several databases as one list. Nation and name of the first that has him, height and weight of the first that knows them."""
    if len(first) == 1 and not others: return first[0].players
    out, bodies = {}, collections.defaultdict(list)
    for i, base in enumerate(first + others):
        for uid, cm, kg, ability, year, nation in base.players:
            if uid <= 0: continue
            if cm:
                # 75 kg is also what is written when only the height is known: at 1.90 nine times out of ten.
                bodies[uid].append((cm, 0 if kg == 75 and not 175 <= cm < 185 else kg))
            if i < len(first): out[uid] = (ability, year, nation) if uid not in out else (max(ability, out[uid][0]), *out[uid][1:])
    def body(uid):
        b = bodies.get(uid)
        return (0, 0) if not b else (b[0][0], next((kg for cm, kg in b if kg and abs(cm - b[0][0]) <= 5), 0))
    return [(uid, *body(uid), *v) for uid, v in out.items()]


# ---- the face pack -------------------------------------------------------------------------
RECORD = re.compile(r'from="([^"]+)"\s+to="graphics/pictures/person/(\d+)/portrait"')
PICTURES = (".png", ".jpg", ".jpeg", ".bmp", ".tga")


def read_folder(folder):
    names, below, text = {}, [], ""
    with os.scandir(folder) as it:
        for e in it:
            if e.is_dir(): below.append(e.path); continue
            stem, ext = os.path.splitext(e.name)
            if ext.lower() in PICTURES: names[stem.lower()] = e.name
            elif e.name.lower() == "config.xml":
                with open(e.path, encoding="utf-8", errors="ignore") as f: text = f.read()
    return folder, names, below, RECORD.findall(text)


def read_config(faces, threads=16):
    """{player id: path of his picture below the folder}. config.xml decides; without a record a number as a name does."""
    where, bare, files, todo = {}, {}, 0, [faces]
    with ThreadPoolExecutor(threads) as ex:
        while todo:
            level, todo = todo, []
            for folder, names, below, records in ex.map(read_folder, level):
                todo += below
                files += len(names)
                rel, used = os.path.relpath(folder, faces), set()
                for a, uid in records:
                    a = a.lower()
                    if a in names: where[int(uid)] = os.path.join(rel, names[a]); used.add(a)
                for a, name in names.items():
                    if a not in used and a.isdigit(): bare.setdefault(int(a), os.path.join(rel, name))
    read_config.files = files
    for uid, p in bare.items(): where.setdefault(uid, p)
    return where


# ---- what is on the pictures -----------------------------------------------------------------
_net = None


def start(net):
    global _net
    sys.path.insert(0, HERE)
    import cv2
    cv2.setNumThreads(1)
    import face_net
    if face_net.torch: face_net.torch.set_num_threads(1)
    _net = face_net.FaceNet(net)


def beard_shade(im, skin):
    """The colour of a beard whose owner has no hair, or not hair of its own colour."""
    import cv2
    lab, there = cv2.cvtColor(im[..., :3], cv2.COLOR_BGR2LAB).astype(np.float32), im[..., 3] > 200
    def middle(*boxes):
        z, n = np.zeros(there.shape, bool), len(there)
        for a, b, c, e in boxes: z[int(a * n):int(b * n), int(c * n):int(e * n)] = True
        p = lab[z & there]
        return np.median(p, 0) if len(p) > 6 else np.array([150, 140, 140], np.float32)
    d = middle((.80, .89, .41, .59)) - middle((.52, .64, .29, .39), (.52, .64, .61, .71), (.30, .38, .40, .60))
    if skin >= 4: return HAIR["g"] if d[0] > -10 and d[2] < -4 else HAIR["k"]
    if d[1] > 2 and d[2] > 2 and d[0] > -40: return HAIR["o"]
    if d[0] > -20 and d[2] < -1: return HAIR["g"]
    if d[0] < -32: return HAIR["k"] if skin == 3 else HAIR["d"]
    return HAIR["n"]


def look(paths):
    """[(skin, hair colour, haircut, beard, beard colour) or None] for a few hundred pictures."""
    from face_net import COLOUR, choose, thumbnail
    out, thumbs, at = [None] * len(paths), [], []
    for i, p in enumerate(paths):
        t = thumbnail(p)
        if t is not None and (t[..., 3] > 128).mean() > 0.15: thumbs.append(t); at.append(i)
    for k in range(0, len(thumbs), 64):
        part = np.stack(thumbs[k:k + 64])
        c = choose(_net.look(part), _net.names, _net.fair)
        for j in range(len(part)):
            sty, hair, tone = _net.names["sty"][c["sty"][j]], COLOUR[c["col"][j]], int(c["ski"][j])
            own = hair in "kdntyo"  # hair of its own colour: the beard has it too, blond ones a little darker
            shade = (HAIR["t"] if hair == "y" else HAIR[hair]) if own else beard_shade(part[j], tone)
            out[at[k + j]] = (tone, HAIR[hair], CUT[sty], int(c["bea"][j]), shade)
    return out


# ---- the years before 2005 ------------------------------------------------------------------------
MODERN = {CUT["q"], CUT["u"], CUT["k"]}  # cuts that came later


def old_school(g):
    """What the net takes for a cut of today was something else then."""
    skin, hair, cut, beard, shade = g
    if cut == CUT["q"]: cut = CUT["s"]
    if cut == CUT["d"] and skin <= 3: cut = CUT["m"]
    return skin, hair, cut, beard, shade


def of_the_pool(g):
    """May this look be dealt to a man whose picture nobody has?"""
    return g[2] not in MODERN and g[3] <= 1  # clean-shaven or a stubble


def read_table(path):
    with open(path, "rb") as f: b = f.read()
    n = struct.unpack_from("<4s7I", b)[2]
    return dict(struct.iter_unpack("<II", b[32:32 + 8 * n]))


def borrow(people, looks, tables):
    """Looks for those who have none, out of other years: [(table, database, "look" or "skin")]."""
    pool, got = collections.defaultdict(list), collections.Counter()
    for uid, cm, kg, ability, year, nation in people:
        if uid in looks and of_the_pool(looks[uid]): pool[nation, looks[uid][0]].append(looks[uid]); pool[None, looks[uid][0]].append(looks[uid])
    for table, base, what in tables:
        his, born = read_table(table), {r[0]: (r[4], r[5]) for r in People(base).players}
        for uid, cm, kg, ability, year, nation in people:
            v = his.get(uid, 0)
            if uid in looks or not v >> 30 & 1 or not year or born.get(uid) != (year, nation): continue
            g = old_school((v & 7, v >> 3 & 15, v >> 7 & 15, v >> 11 & 7, v >> 14 & 7))
            if what == "skin" or not of_the_pool(g):
                cards = pool.get((nation, g[0])) or pool.get((None, g[0]))
                if not cards: continue
                g = cards[int(hashlib.md5(str(uid).encode()).hexdigest()[:8], 16) % len(cards)]
            looks[uid] = g; got[what] += 1
    return got


# ---- the file ----------------------------------------------------------------------------------
def checksum(b):
    h = 2166136261
    for x in b: h = ((h ^ x) * 16777619) & 0xFFFFFFFF
    return h


def write(path, players, decks):
    nations = sorted(decks)
    body = b"".join(struct.pack("<II", u, players[u]) for u in sorted(players)) + struct.pack(f"<{len(nations)}I", *nations) + b"".join(struct.pack(f"<{CARDS}I", *decks[n]) for n in nations)
    data = struct.pack("<4s7I", b"P25T", 1, len(players), len(nations), CARDS, checksum(body), 0, 0) + body
    with open(path, "wb") as f: f.write(data)
    return data


def main():
    q = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    q.add_argument("--people", required=True, nargs="+", help="people_db.dat of the game, only read; of several the first that has a man decides")
    q.add_argument("--bodies", nargs="*", default=[], help="further databases, asked only for heights and weights nobody knew")
    q.add_argument("--faces", help="folder of the face pack, only read; without it only heights and weights are written")
    q.add_argument("--net", default=os.path.join(HERE, "face_net.npz"), help="weights made by train_face_net.py")
    q.add_argument("--nations", default=os.path.join(HERE, "nations.csv"), help="number of a nation in the database -> its id")
    q.add_argument("--labels", help="labels made by looking at the pictures: they win over the net")
    q.add_argument("--old-school", action="store_true", help="a pack of the years before 2005")
    q.add_argument("--borrow", nargs=3, action="append", default=[], metavar=("TABLE", "PEOPLE", "look|skin"), help="where to look for men without a picture")
    q.add_argument("--seen", help="a .npz with what was seen on the pictures: read when it is there, written when it is not")
    q.add_argument("--out", required=True)
    q.add_argument("--report", help="statistics as .json")
    q.add_argument("--tell", type=int, nargs="*", default=[], help="ids of players: what the finished file says about them")
    q.add_argument("--processes", type=int, default=max(1, (os.cpu_count() or 4) - 2))
    o = q.parse_args()
    t0 = time.time()
    say = lambda *a: print("%6.1f s " % (time.time() - t0), *a, flush=True)

    people = merge([People(p) for p in o.people], [People(p) for p in o.bodies])
    say(len(people), "players in the database")
    nation_of = {int(a): int(b) for a, b in (r[:2] for r in csv.reader(open(o.nations, encoding="ascii")) if r and r[0].isdigit())}
    looks, seen = {}, []
    if o.seen and os.path.isfile(o.seen):
        for u, *g in np.load(o.seen)["looks"].tolist(): looks[u] = tuple(g)
        say(len(looks), "faces were looked at before")
    elif o.faces:
        where = read_config(o.faces)
        say(read_config.files, "pictures,", len(where), "of them with an id")
        seen = [r[0] for r in people if r[0] in where]
    if seen:
        parts = [seen[i:i + 256] for i in range(0, len(seen), 256)]
        with ProcessPoolExecutor(o.processes, initializer=start, initargs=(o.net,)) as ex:
            for part, got in zip(parts, ex.map(look, [[os.path.join(o.faces, where[u]) for u in p] for p in parts])):
                for u, g in zip(part, got):
                    if g: looks[u] = g
                if len(looks) // 20000 != (len(looks) - len(part)) // 20000: say(len(looks), "faces so far")
        if o.seen: np.savez_compressed(o.seen, looks=np.array([(u, *g) for u, g in looks.items()], np.int64))
        say(len(looks), "faces looked at,", len(seen) - len(looks), "pictures cannot be read")
    if o.old_school: looks = {u: old_school(g) for u, g in looks.items()}
    bands = set()
    if o.labels:
        by_hand = 0
        for r in csv.reader(open(o.labels, encoding="ascii")):
            if not r or not r[0].isdigit() or int(r[0]) not in looks: continue
            u, (a, c, b, s), was = int(r[0]), r[1][:4], looks[int(r[0])]  # a question mark: nobody looked, what the net saw stays
            shade = was[4] if a == "b" or c not in "kdntyo" else HAIR["t"] if c == "y" else HAIR[c]
            looks[u] = (was[0] if s == "?" else int(s), was[1] if c == "?" else HAIR[c], was[2] if a == "?" else CUT[a], was[3] if b == "?" else int(b), shade); by_hand += 1
            if r[1].endswith("+"): bands.add(u)
        say(by_hand, "of them labelled by hand,", len(bands), "with a headband")

    own = len(looks)
    if o.borrow: say(dict(borrow(people, looks, o.borrow)), "looks borrowed from other years, after", own, "of their own")
    table, decks, by_nation = {}, {}, collections.defaultdict(list)
    for uid, cm, kg, ability, year, nation in people:
        g = looks.get(uid)
        if uid <= 0 or (not g and not cm): continue  # nothing is known: the viewer has its own way with him
        table[uid] = pack(*(g or (0, 0, 0, 0, 0)), cm, kg, bool(g), uid in bands)
        if g and nation in nation_of and (not o.old_school or of_the_pool(g)): by_nation[nation_of[nation]].append(pack(*g, 0, 0, True))
    for n, cards in by_nation.items():
        if len(cards) < ENOUGH: continue
        order = np.random.default_rng(n).permutation(len(cards))  # the same deck every time
        decks[n] = [cards[order[i % len(cards)]] for i in range(CARDS)]
    data = write(o.out, table, decks)
    say(len(table), "records,", len(decks), "decks,", len(data), "bytes, SHA-256", hashlib.sha256(data).hexdigest())

    count = lambda values, names: {names[k] if names else str(k): n for k, n in sorted(collections.Counter(values).items())}
    known = [r for r in people if r[1]]
    stats = {"players": len(people), "with a face": len(looks), "without a face": len(people) - len(looks), "height and weight known": len(known), "neither": sum(1 for r in people if r[0] not in looks and not r[1]),
             "weight unknown, height known": sum(1 for r in people if r[1] and not r[2]), "headbands": len(bands), "pictures in the pack": getattr(read_config, "files", 0), "records": len(table), "decks": len(decks), "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
             "skin": count((g[0] for g in looks.values()), None), "haircut": count((g[2] for g in looks.values()), CUTS), "hair": count((g[1] for g in looks.values()), HAIRS), "beard": count((g[3] for g in looks.values()), BEARDS),
             "height": count((min(max(r[1] // 5 * 5, 155), 200) for r in known), None), "weight": count((min(max(r[2] // 5 * 5, 50), 100) for r in known), None),
             "172 cm or less": sum(r[1] <= 172 for r in known), "190 cm or more": sum(r[1] >= 190 for r in known),
             "by ability": {f"{a}+": {"players": len(g), "with a face": sum(r[0] in looks for r in g), "body known": sum(r[1] > 0 for r in g)} for a in (0, 60, 80, 100, 120, 140, 160) for g in ([r for r in people if r[3] >= a],)},
             "seconds": round(time.time() - t0, 1)}
    if o.report:
        with open(o.report, "w", encoding="utf-8", newline="\n") as f: json.dump(stats, f, indent=1, ensure_ascii=False)
    for k, v in stats.items(): print("  ", k, v)
    for u in o.tell: print("  ", u, unpack(table[u]) if u in table else "is not in it")


if __name__ == "__main__":
    main()
