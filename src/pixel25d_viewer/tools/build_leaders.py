"""build_leaders.py - who wears the captain's armband.

    python build_leaders.py --database 1999 DIR --database 2005 DIR --database 2008 DIR --database 2013 DIR --database 2024 DIR --out pixel25d_leaders.bin

The telemetry of a match does not say who is captain. The database of 2005 does, for 1800 clubs;
for all the others he is chosen as the coach of the mod chooses him: ten points for every point of
influence, two for every year of age, a quarter of his ability. The viewer looks for the highest
number among the eleven on the pitch, so the armband goes on when the captain goes off.

DIR holds people_db.dat and server_db.dat of Football Manager 2006, which are only read. The file
has a part for every database: ids in order, then a byte for each. No name gets into it.
CC0-1.0.
"""
import argparse, hashlib, os, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_player_traits import People, checksum

ENOUGH = 80   # ability from which on a man is worth a line
CAPTAIN = 45  # what the armband of his club counts for


class Clubs:
    """server_db.dat up to the clubs. A record has no length of its own: everything in it is stepped over in order."""

    def __init__(self, path):
        with open(path, "rb") as f: self.d = f.read()
        self.p, self.captains = 0, []
        self.read()

    def num(self, f):
        v = struct.unpack_from("<" + f, self.d, self.p)[0]
        self.p += struct.calcsize("<" + f)
        return v

    def skip(self, n): self.p += n  # a call, so that whatever n itself reads is read before
    def rows(self, f, size): self.skip(max(0, self.num(f)) * size)
    def text(self):
        n = self.num("i")
        if n: self.skip(n * 2 + 2)

    def kit(self, kind):
        if kind == 3:
            if self.num("B"): self.rows("b", 4)
            self.p += 4
        elif kind == 9:
            self.p += 12
            for _ in range(4): self.text()
        else: self.skip({0: 5, 13: 5, 14: 5, 1: 1, 8: 1, 11: 1, 4: 16, 5: 10, 6: 15, 7: 12, 12: 12, 10: 13}[kind])

    def read(self):
        self.p = 9 + 4 + 21
        for _ in range(max(0, self.num("b"))): self.skip(80 if self.num("B") else 0)
        for _ in range(self.num("i")): self.skip(86 if self.num("B") != 1 else 0)
        for _ in range(self.num("i")):
            if self.num("B") != 1: self.p += 18; self.text(); self.p += 16
        for _ in range(self.num("i")):
            if self.num("B") == 1: continue
            self.p += 4
            for _ in range(2): self.p += 1; self.text()
            self.p += 8
            captain = struct.unpack_from("<i", self.d, self.p + 20)[0]
            if captain >= 0: self.captains.append(captain)
            self.p += 25
            self.rows("b", 4); self.rows("b", 4)
            form = self.num("b")
            if form == 0: self.p += 13
            elif form == 1: self.p += 22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4; self.rows("b", 96); self.rows("b", 20); self.p += 17
            if self.num("i"): self.p += 13
            self.rows("h", 4)
            for _ in range(max(0, self.num("h"))): self.kit(self.num("B"))
            self.rows("b", 6); self.p += 18
            self.rows("h", 4); self.rows("b", 5); self.rows("b", 5)
            if self.num("B"): self.p += 10; self.rows("b", 4)
            self.p += 18 + 3; self.text(); self.text()
            self.rows("b", 7); self.rows("b", 4); self.rows("b", 8); self.rows("h", 12)
            self.p += 17; self.rows("b", 11); self.p += 8


def main():
    q = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    q.add_argument("--database", nargs=2, action="append", required=True, metavar=("YEAR", "DIR"), help="the year in which it begins and its folder, only read")
    q.add_argument("--out", required=True)
    o = q.parse_args()
    head, body = b"", b""
    for year, folder in sorted((int(y), f) for y, f in o.database):
        people, clubs = People(os.path.join(folder, "people_db.dat")), Clubs(os.path.join(folder, "server_db.dat"))
        captains, out = set(clubs.captains), {}
        for slot, (uid, row, ability, born) in people.rows.items():
            leads = people.influence(row)
            if uid <= 0 or not leads or (ability < ENOUGH and slot not in captains): continue
            age = min(max(year - born, 15), 40) if born > 1900 else 24
            out[uid] = min(255, (leads * 10 + age * 2 + ability // 4) // 2 + (CAPTAIN if slot in captains else 0))
        ids = sorted(out)
        head += struct.pack("<II", year, len(ids))
        body += struct.pack(f"<{len(ids)}I", *ids) + bytes(out[u] for u in ids) + bytes(-len(ids) % 4)
        print(year, len(people.rows), "players,", len(ids), "in the file,", len(captains & set(people.rows)), "captains of a club")
    data = head + body
    data = struct.pack("<4s3I", b"P25L", 1, len(o.database), checksum(data)) + data
    with open(o.out, "wb") as f: f.write(data)
    print(len(data), "bytes, SHA-256", hashlib.sha256(data).hexdigest())


if __name__ == "__main__":
    main()
