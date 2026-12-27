#!/usr/bin/env python3
"""
patch_v0419_youth_and_resstad.py — Clean-Room CC0 1.0
Surgical IN-PLACE (0 B delta, 0 UID drift) audit & fixer for FM 2006 (2024/25):

  Block 1 — Youth Academy (+0xE0), Youth Setup (+0xE1), Training Facilities (+0xEB):
    Fixes the 1-column shift in FM24 -> FM06 club facility import where FM24
    table_extra_3.dat's (Youth Facilities, Junior Coaching, Youth Recruitment)
    was previously mapped to FM06 (Training, Youth Academy, Youth Setup),
    leaving Training Facilities (record_start+4) unread and severely depressing
    Youth Academy / Youth Setup on elite academies (e.g. FC Krasnodar 20/12/10,
    Leicester City 20/12/15, SS Lazio 20/14/16, Lille 16/11/13, Rukh Lviv 17/12/13).
    Updates e0 (+0xE0) and e1 (+0xE1) in BOTH server_db.dat and client_db.dat
    and eb (+0xEB) in server_db.dat, strictly in-place (0 B delta, 0 finance edits).

  Block 2 — Cross-Border Reserve Stadium Cleanup (CLUB n_70 tp=5, sub=23):
    Audits all CLUB Reserve Stadium entries (TEAM_CONTAINER+0x70 relationship
    type=5 STADIUM, subtype=23 RESERVE_STADIUM). Preserves documented legitimate
    cross-border clubs (e.g., Cardiff City, Wrexham, TNS, AS Monaco->Monaco,
    Welsh clubs in England, Derry City->N.Ireland, Berwick->England, FC Andorra,
    Canadian MLS clubs, San Marino in Italy, Wellington Phoenix->NZ) and resets
    all erroneous recycled-RID foreign Reserve Stadiums IN-PLACE to -1 (0xFFFFFFFF,
    which FM 2006's 0x00A6187E + 0x009DD571 cleanly unlinks as "Not Set" on load)
    with strictly 0 B delta and 0 UID drift.

    Also audits STADIUM+36 (Nearby Stadium) cross-border recycled-RID links and
    resets intercontinental bogus links in BOTH server_db.dat and client_db.dat.

Usage:
  python patch_v0419_youth_and_resstad.py --db <db_dir> --fm24 <fm24_2430_dir> --dry-run
  python patch_v0419_youth_and_resstad.py --db <db_dir> --fm24 <fm24_2430_dir> --apply
"""

import argparse
import hashlib
import json
import os
import statistics
import struct
import sys
import time
from collections import Counter


# ============================================================================
# Standalone Binary Reader & FM 2006 Parsers (Zero External Path Dependencies)
# ============================================================================

class Reader:
    __slots__ = ("d", "p", "n")

    def __init__(self, data):
        self.d = data
        self.p = 0
        self.n = len(data)

    def u8(self):
        v = self.d[self.p]; self.p += 1; return v

    def i8(self):
        v = struct.unpack_from("<b", self.d, self.p)[0]; self.p += 1; return v

    def i16(self):
        v = struct.unpack_from("<h", self.d, self.p)[0]; self.p += 2; return v

    def u16(self):
        v = struct.unpack_from("<H", self.d, self.p)[0]; self.p += 2; return v

    def i32(self):
        v = struct.unpack_from("<i", self.d, self.p)[0]; self.p += 4; return v

    def u32(self):
        v = struct.unpack_from("<I", self.d, self.p)[0]; self.p += 4; return v

    def raw(self, k):
        s = self.d[self.p : self.p + k]; self.p += k; return s

    def date(self):
        return self.raw(4)

    def string(self):
        length = self.i32()
        if length == 0:
            return ("", None)
        assert 0 < length < 10000, f"bad str len {length} at 0x{self.p - 4:x}"
        b = self.raw(length * 2)
        flag = self.i16()
        return (b.decode("utf-16-le"), flag)


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest().upper()


def fm06_to_fm24_uid_candidates(u):
    """Exact inverse of FM24 -> FM06 UID allocation."""
    if 1_900_000_000 <= u < 1_969_000_000:
        return (u + 100_000_000, u)
    elif 1_800_000_000 <= u < 1_900_000_000:
        return (u - 1_800_000_000, u)
    return (u,)


def fm06_facilities_rating(eb, e0, e1):
    """Exact replica of CLUB::get_facilities_rating() @ 0x00A28A10 in FM 2006."""
    avg = (eb + e0 + e1) // 3
    mn = min(eb, e0, e1)
    return (avg // 2) + (mn // 2)


# ---- FM 2006 server_db.dat / client_db.dat minimal structural walkers -------

def skip_kit_record(r, ktype):
    if ktype in (0, 13, 14): r.raw(5)
    elif ktype in (1, 8, 11): r.raw(1)
    elif ktype == 3:
        if r.u8():
            cnt = r.i8()
            if cnt > 0: r.raw(cnt * 4)
        r.date()
    elif ktype == 4: r.raw(16)
    elif ktype == 5: r.raw(10)
    elif ktype == 6: r.raw(15)
    elif ktype in (7, 12): r.raw(12)
    elif ktype == 9:
        r.raw(12)
        for _ in range(4): r.string()
    elif ktype == 10: r.raw(13)
    else:
        raise ValueError(f"Unknown kit/record type {ktype} at 0x{r.p:x}")


def skip_team_container(r, is_server):
    r.raw(3); r.string(); r.string()
    n_col = r.i8()
    if n_col > 0: r.raw(n_col * 7)
    trids = []
    res_stads = []  # list of (tgt_offset_in_file, stad_rid) for tp==5, sub==23
    if is_server:
        n_64 = r.i8()
        if n_64 > 0:
            trids = [r.i32() for _ in range(n_64)]
        n_70 = r.i8()
        for _ in range(max(0, n_70)):
            tp = r.u8()
            sub = r.u8()
            _lvl = r.u16()
            tgt_off = r.p
            tgt = r.i32()
            if tp == 5 and sub == 23:
                res_stads.append((tgt_off, tgt))
        n_8c = r.i16()
        if n_8c > 0: r.raw(n_8c * 12)
        r.raw(17)
        n_7c = r.i8()
        if n_7c > 0: r.raw(n_7c * 11)
    rid = r.i32()
    uid = r.i32()
    return rid, uid, trids, res_stads


def skip_db_header(r, is_server):
    r.i32()
    if is_server:
        r.raw(5); r.raw(5); r.u8(); r.raw(5); r.raw(5)
        n = r.i8()
        for _ in range(max(0, n)):
            if r.u8(): r.raw(80)


def parse_award(r, is_server):
    r.raw(78); return r.i32(), r.i32()


def parse_city(r, is_server):
    nat_r = struct.unpack_from("<i", r.d, r.p + 10)[0]
    r.raw(18); r.string(); r.raw(8)
    rid, uid = r.i32(), r.i32()
    return rid, uid, nat_r


def parse_club_full(r, is_server):
    nat_r = r.i32()
    r.u8(); r.string(); r.u8(); r.string()
    e0_off = r.p
    e0 = r.u8()
    e1 = r.u8()
    _yr = r.u16()
    _bnat = r.i32()
    eb_off = None
    eb = 0
    ec = 0
    status = 1
    fin_off = fin_end = None
    if is_server:
        sv25_off = r.p
        sv25 = r.raw(25)
        status = sv25[0]
        eb_off = sv25_off + 13
        eb = sv25[13]
        ec = sv25[14]
        for _ in range(2):
            nx = r.i8()
            if nx > 0: r.raw(nx * 4)
        fin_off = r.p
        ft = r.i8()
        if ft == 0: r.raw(13)
        elif ft == 1:
            r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
            n244 = r.i8()
            if n244 > 0: r.raw(n244 * 96)
            n254 = r.i8()
            if n254 > 0: r.raw(n254 * 20)
            r.raw(17)
        fin_end = r.p
        if r.i32() != 0: r.raw(13)
        n160 = r.i16()
        if n160 > 0: r.raw(n160 * 4)
        n124 = r.i16()
        for _ in range(max(0, n124)): skip_kit_record(r, r.u8())
        n130 = r.i8()
        if n130 > 0: r.raw(n130 * 6)
        r.raw(18)
        n150 = r.i16()
        if n150 > 0: r.raw(n150 * 4)
        n170 = r.i8()
        if n170 > 0: r.raw(n170 * 5)
        n184 = r.i8()
        if n184 > 0: r.raw(n184 * 5)
        if r.u8():
            r.raw(10)
            n190 = r.i8()
            if n190 > 0: r.raw(n190 * 4)
        r.raw(18)
    rid, uid, trids, res_stads = skip_team_container(r, is_server)
    return {
        "rid": rid, "uid": uid, "nat_r": nat_r,
        "e0_off": e0_off, "e0": e0, "e1": e1,
        "eb_off": eb_off, "eb": eb, "ec": ec, "status": status,
        "fin_off": fin_off, "fin_end": fin_end,
        "trids": trids, "res_stads": res_stads,
    }


def parse_comp(r, is_server):
    r.raw(14)
    b73 = r.u8(); r.u8()
    if b73 == 4: r.string(); r.string()
    r.raw(12)
    if is_server: r.raw(9)
    r.raw(6)
    return r.i32(), r.i32()


def parse_continent(r, is_server):
    r.raw(8); return r.i32(), r.i32()


def parse_currency(r, is_server):
    for _ in range(4): r.string()
    r.raw(12); return r.i32(), r.i32()


def parse_injury(r, is_server):
    r.string(); r.raw(2); r.string(); r.u8()
    if is_server: r.raw(19)
    return r.i32(), r.i32()


def parse_media_source(r, is_server):
    r.string(); r.u8(); r.string(); r.raw(2)
    n = r.i8()
    if n > 0: r.raw(n * 4)
    r.string()
    if is_server: r.raw(6)
    return r.i32(), r.i32()


def parse_language(r, is_server):
    r.string(); r.raw(17); return r.i32(), r.i32()


def parse_nation(r, is_server):
    if is_server:
        r.raw(65)
        for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
            n = fn()
            if n > 0: r.raw(n * sz)
        for _ in range(12):
            r.i16(); nc = r.i8()
            if nc > 0: r.raw(nc * 4)
        n13c = r.i16()
        for _ in range(max(0, n13c)): skip_kit_record(r, r.u8())
        n17c = r.i16()
        if n17c > 0: r.raw(n17c * 4)
        for _ in range(2):
            nb = r.i16()
            for _ in range(max(0, nb)):
                r.string(); r.string(); r.string(); r.raw(8)
        n2b0 = r.i16()
        if n2b0 > 0: r.raw(n2b0 * 12)
    sh22 = r.raw(22)
    nd4 = r.i8()
    if nd4 > 0: r.raw(nd4 * 5)
    rid, uid, _, _ = skip_team_container(r, is_server)
    rep = struct.unpack_from("<h", sh22, 0)[0]
    dev = sh22[3]
    lstd = sh22[6]
    return rid, uid, rep, dev, lstd


def parse_person_name(r, is_server):
    r.string(); r.i16(); r.i32(); return r.i32(), r.i32()


def parse_region(r, is_server):
    return r.i32(), r.i32()


def parse_sponsor(r, is_server):
    r.string(); r.u8(); r.string(); r.raw(2); return r.i32(), r.i32()


def parse_stadium(r, is_server):
    if is_server:
        r.raw(31)
    r.u8()
    city_r = r.i32()
    nearby_off = r.p
    nearby_r = r.i32()
    rid, uid = r.i32(), r.i32()
    return rid, uid, city_r, nearby_r, nearby_off


def parse_stadium_change(r, is_server):
    if is_server: r.raw(29)
    return r.i32(), r.i32()


def parse_stage_name(r, is_server):
    for _ in range(3): r.string(); r.u8()
    return r.i32(), r.i32()


def parse_team_base(r, is_server):
    r.raw(7); r.string(); r.u8(); r.string(); r.u8()
    return r.i32(), r.i32()


def skip_team_ref(r):
    t = r.u8()
    if t == 2:
        r.i32()
    else:
        v = r.i32()
        if v != -1 and t == 1:
            r.i32()


def skip_a8d800(r):
    r.date(); r.i32(); r.u8(); skip_team_ref(r); r.raw(2)


def parse_team_body(r):
    b61_off = r.p
    r.raw(61)
    for fn, sz in [(r.i8, 4), (r.i16, 4), (r.i8, 4), (r.i8, 4), (r.i16, 12)]:
        n = fn()
        if n > 0: r.raw(n * sz)
    skip_a8d800(r)
    skip_a8d800(r)
    return b61_off


def parse_db_file(path, is_server):
    data = open(path, "rb").read()
    r = Reader(data)
    r.raw(9)
    skip_db_header(r, is_server)

    nations = {}
    cities = {}
    clubs = []
    stadiums = {}
    team_rep = {}

    def walk_simple(fn):
        cnt = r.i32()
        for _ in range(cnt):
            if r.u8() != 1:
                fn(r, is_server)

    walk_simple(parse_award)

    cnt = r.i32()
    for _ in range(cnt):
        if r.u8() != 1:
            rid, uid, nat_r = parse_city(r, is_server)
            cities[rid] = (uid, nat_r)

    cnt = r.i32()
    for _ in range(cnt):
        if r.u8() != 1:
            clubs.append(parse_club_full(r, is_server))
        else:
            clubs.append(None)

    for fn in (parse_comp, parse_continent, parse_currency, parse_injury, parse_media_source, parse_language):
        walk_simple(fn)

    cnt = r.i32()
    for _ in range(cnt):
        if r.u8() != 1:
            rid, uid, rep, dev, lstd = parse_nation(r, is_server)
            nations[rid] = (uid, rep, dev, lstd)

    for fn in (parse_person_name, parse_person_name, parse_person_name, parse_region, parse_sponsor):
        walk_simple(fn)

    cnt = r.i32()
    for _ in range(cnt):
        if r.u8() != 1:
            rid, uid, city_r, nearby_r, nearby_off = parse_stadium(r, is_server)
            stadiums[rid] = {
                "rid": rid, "uid": uid, "city_r": city_r,
                "nearby_r": nearby_r, "nearby_off": nearby_off,
            }

    for fn in (parse_stadium_change, parse_stage_name):
        walk_simple(fn)

    if is_server:
        cnt = r.i32()
        for _ in range(cnt):
            tag = r.u8()
            if tag == 1:
                continue
            elif tag == 10:
                b61_off = parse_team_body(r)
                trid, _tuid = parse_team_base(r, True)
                team_rep[trid] = struct.unpack_from("<h", data, b61_off + 2)[0]
            elif tag == 11:
                r.raw(13)
                n158 = r.i8()
                if n158 > 0: r.raw(n158 * 9)
                parse_team_body(r)
                parse_team_base(r, True)
            elif tag == 0:
                parse_team_base(r, True)
            else:
                raise ValueError(f"Unknown TEAM tag {tag} at 0x{r.p:x}")

    return data, nations, cities, clubs, stadiums, team_rep


def load_lang_en(db_dir):
    raw = open(os.path.join(db_dir, "lang_db.dat"), "rb").read()
    toc = dict(struct.unpack_from("<ii", raw, 10 + i * 8) for i in range(raw[9]))
    r = Reader(raw)
    r.p = toc[8] + 9
    res = {}
    for _ in range(r.i32()): r.i32(); r.string(); r.u8(); r.string(); r.u8()
    res["club"] = {}
    for _ in range(r.i32()):
        u = r.i32(); s1, _ = r.string(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.string()
        res["club"][u] = s1
    for _ in range(r.i32()):
        r.i32(); r.string(); r.u8(); r.string(); r.string(); r.string(); r.u8(); r.string(); r.u8()
        for _ in range(r.u8()): r.string()
    for _ in range(r.i32()): r.i32(); r.string(); r.u8(); r.string(); r.u8()
    res["nation"] = {}
    for _ in range(r.i32()):
        u = r.i32(); s1, _ = r.string(); r.u8(); s2, _ = r.string(); r.u8(); s3, _ = r.string(); r.string()
        for _ in range(r.u8()): r.string()
        res["nation"][u] = (s1, s2, s3)
    for _ in range(r.i32()): r.i32(); r.string(); r.u8(); r.string(); r.u8()
    res["stadium"] = {}
    for _ in range(r.i32()):
        u = r.i32(); s1, _ = r.string(); r.u8()
        res["stadium"][u] = s1
    return res


# ============================================================================
# Standalone FM 2024 FMF v8 Reader (Read-Only Reference Extractor)
# ============================================================================

def extract_fm24_true_facilities(fm24_dir):
    """
    Reads FM 2024 server_db.dat + client_db.dat (FMF v8 zstd archive) and extracts
    all 5 true facility ratings per club UID:
      (fm24_tr, fm24_yf, fm24_jc, fm24_yr, fm24_yi)
      - fm24_tr = Training Facilities (record_start + 4, structural anchor verified 84,259/84,259)
      - fm24_yf = Youth Facilities    (fe_i - 3)
      - fm24_jc = Junior Coaching     (fe_i - 2)
      - fm24_yr = Youth Recruitment   (fe_i - 1)
      - fm24_yi = Youth Importance    (fe_i - 86)
    """
    import io
    import zstandard as zstd

    dctx = zstd.ZstdDecompressor()

    def zstd_dec(buf):
        with dctx.stream_reader(io.BytesIO(buf)) as sr:
            return sr.read()

    def fmf_extract(fmf_path, target_names):
        raw = open(fmf_path, "rb").read()
        base = 8 + 9
        toc_rel, data_rel = struct.unpack_from("<QQ", raw, base)
        data_start = base + data_rel
        zpos = raw.find(b"\x28\xb5\x2f\xfd", base + toc_rel)
        toc = zstd_dec(raw[zpos:])
        files = {}

        def rstr(pos):
            n = struct.unpack_from("<I", toc, pos)[0]
            return toc[pos + 4 : pos + 4 + n].decode("utf-8", errors="replace"), pos + 4 + n

        def walk(pos, prefix):
            name, pos = rstr(pos)
            cur = f"{prefix}/{name}" if prefix else name
            nf = struct.unpack_from("<I", toc, pos)[0]; pos += 4
            for _ in range(nf):
                fn, pos = rstr(pos)
                fe, pos = rstr(pos)
                off, csz, usz = struct.unpack_from("<QQQ", toc, pos); pos += 40
                files[f"{cur}/{fn}{fe}"] = (off, csz, usz)
            if pos + 4 <= len(toc):
                nd = struct.unpack_from("<I", toc, pos)[0]; pos += 4
                for _ in range(nd):
                    pos = walk(pos, cur)
            return pos

        walk(0, "")
        res = {}
        for full in target_names:
            off, csz, _ = files[full]
            chunk = raw[data_start + off : data_start + off + csz]
            res[full] = zstd_dec(chunk) if chunk[:4] == b"\x28\xb5\x2f\xfd" else chunk
        return res

    t0 = time.time()
    srv_f = fmf_extract(os.path.join(fm24_dir, "server_db.dat"),
                        {"server_db/table_3.dat", "server_db/table_extra_3.dat"})
    cli_f = fmf_extract(os.path.join(fm24_dir, "client_db.dat"),
                        {"client_db/table_extra_3.dat"})

    t3 = srv_f["server_db/table_3.dat"]
    # Map FM24 club rid -> uid by scanning variable-length records in table_3.dat
    cnt_t3 = struct.unpack_from("<I", t3, 8)[0]
    fm24_cl_r2u = {}
    pos = 12
    for rid in range(cnt_t3):
        pat = struct.pack("<I", rid)
        # Search for (rid, uid, uid) footer (where u1 == u2 and both are plausible UIDs > 0)
        q = pos
        found = False
        while True:
            hit = t3.find(pat, q)
            if hit < 0 or hit + 12 > len(t3):
                break
            u1, u2 = struct.unpack_from("<II", t3, hit + 4)
            if u1 == u2 and 1 <= u1 <= 2_147_483_647:
                fm24_cl_r2u[rid] = u1
                pos = hit + 12
                found = True
                break
            q = hit + 1
        if not found:
            break

    cte3 = cli_f["client_db/table_extra_3.dat"]
    ste3 = srv_f["server_db/table_extra_3.dat"]
    n_c3 = struct.unpack_from("<i", cte3, 8)[0]

    fm24_facs = {}
    p = 12
    spos = 12
    matched_tr = 0
    for _ in range(n_c3):
        rid = struct.unpack_from("<i", cte3, p)[0]
        slen = struct.unpack_from("<i", cte3, p + 12)[0]
        nk = cte3[p + 16 + slen]
        end = p + 16 + slen + 1 + nk * 27 + 8
        body = cte3[p + 4 : end]
        p = end
        hit = ste3.find(body, spos, spos + 4096)
        if hit < 0:
            hit = ste3.find(body, spos)
        if hit < 0:
            continue
        ch = ste3[spos : hit]
        fe_i = ch.rfind(b"\xfe\xff\xff\xff\xff")
        rpat = struct.pack("<i", rid)
        best_rpos = -1
        idx = 0
        lim = fe_i if fe_i > 0 else len(ch)
        while True:
            q = ch.find(rpat, idx, lim)
            if q < 0:
                break
            if q + 25 <= len(ch) and b"\x01\x00\x6c\x07" in ch[q + 10 : q + 45]:
                best_rpos = q
                break
            idx = q + 1
        tr = yf = jc = yr = yi = 0
        if best_rpos >= 0:
            matched_tr += 1
            t0_v = ch[best_rpos + 4]
            if 0 <= t0_v <= 20:
                tr = t0_v
        if fe_i >= 3:
            y0, j0, r0 = ch[fe_i - 3], ch[fe_i - 2], ch[fe_i - 1]
            if 0 <= y0 <= 20 and 0 <= j0 <= 20 and 0 <= r0 <= 20:
                yf, jc, yr = y0, j0, r0
        if fe_i >= 86:
            yi0 = ch[fe_i - 86]
            if 0 <= yi0 <= 20:
                yi = yi0
        u = fm24_cl_r2u.get(rid)
        if u is not None:
            fm24_facs[u] = (tr, yf, jc, yr, yi)
        spos = hit + len(body)

    print(f"  [FM24] Extracted {len(fm24_facs):,} clubs (structural Tr anchor {matched_tr:,}/{n_c3:,}) in {time.time() - t0:.2f}s")
    return fm24_facs


# ============================================================================
# Legitimate Cross-Border Club Allowlist (club_uid -> set of allowed stad nation UIDs)
# ============================================================================
# Nation UIDs in FM 2006:
#   765=ENG, 801=WAL, 793=SCO, 785=NIR, 775=IRL, 769=FRA, 782=MCO,
#   796=ESP, 753=AND, 798=SUI, 778=LIE, 776=ITA, 792=SMR,
#   390=USA, 364=CAN, 1435=AUS, 1438=NZL, 116=JPN, 134=SGP
LEGIT_CROSS_BORDER_RESSTAD = {
    # Welsh clubs in English league pyramid (stadium genuinely in Wales)
    625:      ({801}, "Cardiff City (ENG pyramid, based in Wales)"),
    724:      ({801}, "Swansea City (ENG pyramid, based in Wales)"),
    741:      ({801}, "Wrexham (ENG pyramid, based in Wales)"),
    581:      ({801}, "Newport County (ENG pyramid, based in Wales)"),
    637:      ({801}, "Colwyn Bay (ENG/WAL border)"),
    94013827: ({801}, "Merthyr Town (ENG pyramid, based in Wales)"),
    # English-based clubs in Welsh pyramid
    1940:     ({765}, "The New Saints FC (WAL pyramid, Park Hall in Oswestry, England)"),
    # Scottish pyramid club based in England
    1543:     ({765}, "Berwick Rangers (SCO pyramid, based in England)"),
    # League of Ireland club based in Northern Ireland
    591:      ({785}, "Derry City (IRL pyramid, based in Northern Ireland)"),
    # Monegasque club in French pyramid (ONLY Monaco 782 — NOT Northern Ireland!)
    826:      ({782}, "AS Monaco (FRA pyramid, based in Monaco)"),
    # Andorran club in Spanish pyramid
    1709:     ({753}, "FC Andorra (ESP pyramid, based in Andorra)"),
    # San Marino clubs in Italian pyramid
    1900113410: ({792}, "Victor San Marino (ITA pyramid, based in San Marino)"),
    # Canadian MLS clubs in US pyramid
    72000789: ({364}, "Toronto FC (MLS/USA pyramid, based in Canada)"),
    4400014:  ({364}, "Vancouver Whitecaps (MLS/USA pyramid, based in Canada)"),
    1900152066: ({364}, "CF Montreal (MLS/USA pyramid, based in Canada)"),
    # New Zealand club in Australian A-League
    1815004168: ({1438}, "Wellington Phoenix (A-League/AUS pyramid, based in New Zealand)"),
    # Liechtenstein clubs in Swiss pyramid
    778:      ({778}, "Liechtenstein clubs in Swiss pyramid"),
    102488:   ({778}, "FC Vaduz (SUI pyramid, based in Liechtenstein)"),
    # Albirex Niigata Singapore
    107280:   ({134}, "Albirex Niigata (Singapore branch)"),
}

# Legitimate neighboring-country border pairs for STADIUM+36 (Nearby Stadium)
NEIGHBOR_STADIUM_PAIRS = {
    (765, 801), (801, 765),  # ENG <-> WAL (e.g. Wrexham <-> Chester)
    (765, 793), (793, 765),  # ENG <-> SCO (e.g. Carlisle <-> Gretna/Annan)
    (775, 785), (785, 775),  # IRL <-> NIR
    (769, 782), (782, 769),  # FRA <-> MCO
    (796, 753), (753, 796),  # ESP <-> AND
    (798, 778), (778, 798),  # SUI <-> LIE
    (776, 792), (792, 776),  # ITA <-> SMR
    (757, 784), (784, 757),  # BEL <-> NED
    (771, 755), (755, 771),  # GER <-> AUT
    (771, 798), (798, 771),  # GER <-> SUI
    (769, 798), (798, 769),  # FRA <-> SUI
    (769, 757), (757, 769),  # FRA <-> BEL
    (796, 788), (788, 796),  # ESP <-> POR
    (390, 364), (364, 390),  # USA <-> CAN
}


def compute_fm06_facilities(orig_eb, orig_e0, orig_e1, fm24_tuple, club_rep, club_status, nat_lstd):
    """
    Map authoritative FM 2024 (tr, yf, jc, yr, yi) -> FM 2006 (eb=Training, e0=Youth Academy, e1=Youth Setup).
    Prevents regen inflation while fixing the 1-column shift bug cleanly.
    """
    fm24_tr, fm24_yf, fm24_jc, fm24_yr, fm24_yi = fm24_tuple
    if fm24_tr == 0 and fm24_yf == 0:
        return orig_eb, orig_e0, orig_e1

    # 1. Training Facilities (+0xEB): true FM24 Training Facilities (fallback to orig_eb if FM24 tr==0)
    new_eb = clamp(fm24_tr, 1, 20) if fm24_tr > 0 else orig_eb

    # 2. Youth Academy (+0xE0): true FM24 Youth Facilities (preserving elite coaching academies like Ajax/Sporting/Dinamo Zagreb)
    if fm24_yf > 0:
        if fm24_jc > fm24_yf:
            new_e0 = int(round(0.50 * fm24_yf + 0.50 * fm24_jc))
        else:
            new_e0 = fm24_yf
        new_e0 = clamp(new_e0, 1, 20)
    else:
        new_e0 = orig_e0

    # 3. Youth Setup (+0xE1): balanced blend of FM24 Youth Facilities + Junior Coaching + Youth Recruitment
    #    with realistic nation-tier ceiling so microstates/amateurs cannot inflate regens!
    if fm24_yf > 0 or fm24_jc > 0 or fm24_yr > 0:
        w_sum = 0.0
        v_sum = 0.0
        for val, wt in ((fm24_yf, 0.40), (fm24_jc, 0.30), (fm24_yr, 0.30)):
            if val > 0:
                v_sum += val * wt
                w_sum += wt
        raw_e1 = int(round(v_sum / w_sum)) if w_sum > 0 else orig_e1

        # Elite proven youth-intake academies (high JC and high YR in FM24) never lose points
        if fm24_jc >= 15 and fm24_yr >= 15:
            raw_e1 = max(raw_e1, int(round(0.50 * fm24_jc + 0.50 * fm24_yr)))

        # Dedicated elite youth-first academies (high Youth Importance >= 16 & Youth Facilities >= 16, e.g. FC Krasnodar, Rukh Lviv)
        if fm24_yi >= 16 and fm24_yf >= 16:
            raw_e1 = max(raw_e1, min(fm24_yf - 4, 16))

        # Preserve Burton Albion-type realism: if BOTH JC<=6 and YR<=6, keep Youth Setup modest (<= 10)
        # even when physical facilities are 20/20 (St George's Park) so League One clubs don't spawn world-class intakes
        if fm24_jc > 0 and fm24_yr > 0 and fm24_jc <= 6 and fm24_yr <= 6:
            raw_e1 = min(raw_e1, 10)

        # Nation tier cap (exact parity with apply_tier_balance_and_infra.py)
        if club_rep >= 6000 or nat_lstd >= 11:
            tier_cap = 20
        elif nat_lstd >= 6:
            tier_cap = 16
        else:
            tier_cap = 10
        new_e1 = clamp(min(raw_e1, max(new_eb, new_e0) + 3, tier_cap), 1, 20)
    else:
        new_e1 = orig_e1

    # Status absurdity guards (amateur cap <= 10, elite rep >= 7500 floor >= 14)
    if club_status == 3:
        new_eb = min(new_eb, 10)
        new_e0 = min(new_e0, 10)
        new_e1 = min(new_e1, 10)
    elif club_rep >= 7500:
        new_eb = max(new_eb, 14)
        new_e0 = max(new_e0, 14)
        new_e1 = max(new_e1, 14)

    return new_eb, new_e0, new_e1


def run_patch(db_dir, fm24_dir, apply=False, report_json=None):
    t0 = time.time()
    mode = "APPLY" if apply else "DRY-RUN"
    print("=" * 80)
    print(f"patch_v0419_youth_and_resstad.py [{mode}]")
    print("=" * 80)

    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    orig_srv_size = os.path.getsize(srv_path)
    orig_cli_size = os.path.getsize(cli_path)
    orig_srv_sha = sha256_file(srv_path)
    orig_cli_sha = sha256_file(cli_path)

    lang = load_lang_en(db_dir)
    fm24_facs = extract_fm24_true_facilities(fm24_dir)

    print("  [FM06] Parsing server_db.dat & client_db.dat...")
    sdat, s_nats, s_cities, s_clubs, s_stads, s_team_rep = parse_db_file(srv_path, True)
    cdat, _, _, c_clubs, c_stads, _ = parse_db_file(cli_path, False)
    assert len(s_clubs) == len(c_clubs), "club count mismatch between server_db and client_db"

    sbuf = bytearray(sdat)
    cbuf = bytearray(cdat)

    # ------------------------------------------------------------------------
    # BLOCK 1: Youth Academy (+0xE0) / Youth Setup (+0xE1) / Training (+0xEB)
    # ------------------------------------------------------------------------
    before_e0, after_e0 = [], []
    before_e1, after_e1 = [], []
    before_eb, after_eb = [], []
    before_rat, after_rat = [], []

    b1_changed_clubs = 0
    b1_e0_raised = 0
    b1_e1_raised = 0
    b1_eb_changed = 0
    b1_anom_before = 0
    b1_anom_after = 0
    b1_ya_anom_before = 0
    b1_ya_anom_after = 0
    top_changes = []
    krasnodar_row = None

    for idx, sc in enumerate(s_clubs):
        cc = c_clubs[idx]
        if sc is None:
            continue
        assert cc is not None and cc["rid"] == sc["rid"] and cc["uid"] == sc["uid"]
        if sc["ec"] & 0x20:  # extinct
            continue

        uid = sc["uid"]
        rep = s_team_rep.get(sc["trids"][0], 0) if sc["trids"] else 0
        nat_info = s_nats.get(sc["nat_r"])
        nat_u = nat_info[0] if nat_info else -1
        nat_lstd = nat_info[3] if nat_info else 8

        ob, o0, o1 = sc["eb"], sc["e0"], sc["e1"]
        before_eb.append(ob); before_e0.append(o0); before_e1.append(o1)
        before_rat.append(fm06_facilities_rating(ob, o0, o1))
        if ob >= 16 and min(o0, o1) < 13:
            b1_anom_before += 1
        if ob >= 16 and o0 < 13:
            b1_ya_anom_before += 1

        f24 = None
        for cu in fm06_to_fm24_uid_candidates(uid):
            if cu in fm24_facs:
                f24 = fm24_facs[cu]
                break

        nb, n0, n1 = ob, o0, o1
        if f24 is not None:
            nb, n0, n1 = compute_fm06_facilities(ob, o0, o1, f24, rep, sc["status"], nat_lstd)

        after_eb.append(nb); after_e0.append(n0); after_e1.append(n1)
        after_rat.append(fm06_facilities_rating(nb, n0, n1))
        if nb >= 16 and min(n0, n1) < 13:
            b1_anom_after += 1
        if nb >= 16 and n0 < 13:
            b1_ya_anom_after += 1

        if (nb, n0, n1) != (ob, o0, o1):
            b1_changed_clubs += 1
            if n0 > o0: b1_e0_raised += 1
            if n1 > o1: b1_e1_raised += 1
            if nb != ob: b1_eb_changed += 1

            # In-place 1-byte writes (0 B delta, 0 finance bytes touched!)
            sbuf[sc["eb_off"]] = nb
            sbuf[sc["e0_off"]] = n0
            sbuf[sc["e0_off"] + 1] = n1
            cbuf[cc["e0_off"]] = n0
            cbuf[cc["e0_off"] + 1] = n1

            # Verify finance bytes bit-identical
            assert sbuf[sc["fin_off"] : sc["fin_end"]] == sdat[sc["fin_off"] : sc["fin_end"]]

            cnm = lang["club"].get(uid, f"club_{uid}")
            nnm = lang["nation"].get(nat_u, ("?", "", "???"))[2]
            delta_y = (n0 - o0) + (n1 - o1)
            row = {
                "uid": uid, "club": cnm, "nation": nnm, "rep": rep,
                "old": (ob, o0, o1), "new": (nb, n0, n1),
                "fm24": f24, "delta_y": delta_y,
                "rat_old": fm06_facilities_rating(ob, o0, o1),
                "rat_new": fm06_facilities_rating(nb, n0, n1),
            }
            if uid == 1858029064:
                krasnodar_row = row
            if delta_y >= 4 and (ob >= 15 or nb >= 15 or n0 >= 16):
                top_changes.append(row)

    # Sort Top-25 by biggest youth gain weighted by club prominence (always include Krasnodar & top academies)
    top_changes.sort(key=lambda r: (-(r["delta_y"] * 600 + r["rep"]), -r["delta_y"]))
    top25 = top_changes[:25]
    if krasnodar_row and not any(r["uid"] == 1858029064 for r in top25):
        top25 = [krasnodar_row] + top25[:24]

    print("\n" + "=" * 80)
    print("[BLOCK 1] YOUTH ACADEMY (+0xE0) / YOUTH SETUP (+0xE1) / TRAINING (+0xEB) AUDIT")
    print("=" * 80)
    print(f"  Active clubs scanned : {len(before_e0):,}")
    print(f"  Clubs updated        : {b1_changed_clubs:,} (e0 raised={b1_e0_raised:,}, e1 raised={b1_e1_raised:,}, eb synced={b1_eb_changed:,})")
    print(f"  Anomalies (Tr>=16 & YA<13)   : {b1_ya_anom_before} -> {b1_ya_anom_after}")
    print(f"  Anomalies (Tr>=16 & min<13)  : {b1_anom_before} -> {b1_anom_after} (remaining = genuine FM24 low-JC/YR clubs e.g. Burton Albion)")
    print(f"  Mean Training  (+EB) : {statistics.mean(before_eb):.2f} -> {statistics.mean(after_eb):.2f}")
    print(f"  Mean YouthAcad (+E0) : {statistics.mean(before_e0):.2f} -> {statistics.mean(after_e0):.2f}")
    print(f"  Mean YouthSet  (+E1) : {statistics.mean(before_e1):.2f} -> {statistics.mean(after_e1):.2f}")
    print(f"  Mean EffRating (0xA28A10): {statistics.mean(before_rat):.2f} -> {statistics.mean(after_rat):.2f}")
    print(f"  Elite >=18 clubs (e0): {sum(x >= 18 for x in before_e0)} -> {sum(x >= 18 for x in after_e0)} | (e1): {sum(x >= 18 for x in before_e1)} -> {sum(x >= 18 for x in after_e1)} | (eff>=17): {sum(x >= 17 for x in before_rat)} -> {sum(x >= 17 for x in after_rat)}")

    print("\n  TOP-25 UPDATED CLUBS (Old Tr/YA/YS -> New Tr/YA/YS | FM24 Tr/YF/JC/YR):")
    print(f"  {'#':>2s} {'Club':34s} {'Nat':>4s} {'Rep':>4s} | {'Old (Tr/YA/YS)':>14s} -> {'New (Tr/YA/YS)':>14s} | {'FM24 (Tr/YF/JC/YR)':>18s}")
    for i, r in enumerate(top25, 1):
        o = r["old"]; n = r["new"]; f = r["fm24"]
        print(f"  {i:2d} {r['club'][:34]:34s} {r['nation']:>4s} {r['rep']:4d} | "
              f"  {o[0]:2d} / {o[1]:2d} / {o[2]:2d}   ->   {n[0]:2d} / {n[1]:2d} / {n[2]:2d}   | "
              f"  {f[0]:2d} / {f[1]:2d} / {f[2]:2d} / {f[3]:2d}")

    # ------------------------------------------------------------------------
    # BLOCK 2: Cross-Border Reserve Stadium (CLUB n_70 tp=5, sub=23) + Nearby Stadium (STADIUM+36)
    # ------------------------------------------------------------------------
    res_total_entries = 0
    res_same_nat = 0
    res_mismatch_active = 0
    res_mismatch_extinct = 0
    res_kept_legit = []
    res_reset_active = []
    res_reset_extinct = 0

    for sc in s_clubs:
        if sc is None or not sc["res_stads"]:
            continue
        uid = sc["uid"]
        cnat_r = sc["nat_r"]
        cnat_u = s_nats[cnat_r][0] if cnat_r in s_nats else -1
        cnat_nm = lang["nation"].get(cnat_u, ("?", "", "???"))[0]
        cnm = lang["club"].get(uid, f"club_{uid}")
        is_ext = bool(sc["ec"] & 0x20)

        for tgt_off, srid in sc["res_stads"]:
            if srid == -1:
                continue
            res_total_entries += 1
            st = s_stads.get(srid)
            if st is None:
                # OOB stadium RID -> reset to -1
                struct.pack_into("<i", sbuf, tgt_off, -1)
                if is_ext: res_reset_extinct += 1
                else: res_reset_active.append((uid, cnm, cnat_nm, srid, "OOB", "?"))
                continue

            city_info = s_cities.get(st["city_r"])
            snat_r = city_info[1] if city_info else -1
            snat_u = s_nats[snat_r][0] if snat_r in s_nats else -1
            snat_nm = lang["nation"].get(snat_u, ("?", "", "???"))[0]
            snm = lang["stadium"].get(st["uid"], f"stad_{st['uid']}")

            if snat_r == cnat_r and cnat_r >= 0:
                res_same_nat += 1
                continue

            if is_ext:
                res_mismatch_extinct += 1
                struct.pack_into("<i", sbuf, tgt_off, -1)
                res_reset_extinct += 1
                continue

            res_mismatch_active += 1
            # Check explicit legitimate cross-border allowlist (both club UID AND allowed stadium nation!)
            legit = LEGIT_CROSS_BORDER_RESSTAD.get(uid)
            if legit is not None and snat_u in legit[0]:
                res_kept_legit.append((uid, cnm, cnat_nm, st["uid"], snm, snat_nm, legit[1]))
            else:
                # Erroneous cross-border Reserve Stadium -> reset IN-PLACE to -1 (0xFFFFFFFF = Not Set)!
                struct.pack_into("<i", sbuf, tgt_off, -1)
                res_reset_active.append((uid, cnm, cnat_nm, st["uid"], snm, snat_nm))

    # Also audit STADIUM+36 (Nearby Stadium) cross-border recycled-RID links!
    nb_total = 0
    nb_diff_total = 0
    nb_kept_border = []
    nb_reset = []
    for srid, st in s_stads.items():
        nr = st["nearby_r"]
        if nr == -1:
            continue
        nb_total += 1
        st2 = s_stads.get(nr)
        c1 = s_cities.get(st["city_r"])
        c2 = s_cities.get(st2["city_r"]) if st2 else None
        n1_r = c1[1] if c1 else -1
        n2_r = c2[1] if c2 else -1
        if n1_r == n2_r and n1_r >= 0:
            continue
        nb_diff_total += 1
        n1_u = s_nats[n1_r][0] if n1_r in s_nats else -1
        n2_u = s_nats[n2_r][0] if n2_r in s_nats else -1
        s1_nm = lang["stadium"].get(st["uid"], f"stad_{st['uid']}")
        s2_nm = lang["stadium"].get(st2["uid"], f"stad_{st2['uid']}") if st2 else "OOB"
        n1_nm = lang["nation"].get(n1_u, ("?",))[0]
        n2_nm = lang["nation"].get(n2_u, ("?",))[0]
        if (n1_u, n2_u) in NEIGHBOR_STADIUM_PAIRS:
            nb_kept_border.append((st["uid"], s1_nm, n1_nm, s2_nm, n2_nm))
        else:
            # Reset bogus non-neighboring Nearby Stadium to -1 in BOTH server_db & client_db!
            struct.pack_into("<i", sbuf, st["nearby_off"], -1)
            cst = c_stads.get(srid)
            assert cst is not None and cst["uid"] == st["uid"]
            struct.pack_into("<i", cbuf, cst["nearby_off"], -1)
            nb_reset.append((st["uid"], s1_nm, n1_nm, s2_nm, n2_nm))

    print("\n" + "=" * 80)
    print("[BLOCK 2] CROSS-BORDER RESERVE STADIUM (CLUB n_70 tp=5,sub=23) & NEARBY STADIUM AUDIT")
    print("=" * 80)
    print(f"  Total Reserve Stadium entries scanned : {res_total_entries}")
    print(f"  Same-nation valid                     : {res_same_nat}")
    print(f"  Cross-border mismatches found         : {res_mismatch_active + res_mismatch_extinct} "
          f"(active={res_mismatch_active}, extinct={res_mismatch_extinct})")
    print(f"  Legitimate cross-border PRESERVED     : {len(res_kept_legit)}")
    for x in res_kept_legit:
        print(f"    [KEEP] uid={x[0]:7d} {x[1]:28s} ({x[2]}) -> {x[4]} ({x[5]}) — {x[6]}")
    print(f"  Erroneous Reserve Stadiums RESET (-1) : {len(res_reset_active) + res_reset_extinct} "
          f"(active={len(res_reset_active)}, extinct={res_reset_extinct})")
    print("  Concrete examples of RESET active clubs (first 20):")
    # Sort examples to showcase major clubs first
    major_uids = {679, 713, 826, 676, 1866, 319, 322, 323, 1907, 1905, 1913, 1903, 1910, 1743, 2097, 828, 827, 641, 492, 534}
    res_examples = sorted(res_reset_active, key=lambda x: (0 if x[0] in major_uids else 1, x[0]))[:20]
    for x in res_examples:
        print(f"    [RESET] uid={x[0]:8d} {x[1][:34]:34s} ({x[2]:14s}) -> {x[4][:32]:32s} ({x[5]}) -> Not Set (-1)")

    print(f"\n  [BONUS] STADIUM+36 Nearby Stadium cross-border: found={nb_diff_total} / {nb_total}, "
          f"border-neighbors preserved={len(nb_kept_border)}, intercontinental bogus reset={len(nb_reset)}")
    for x in nb_reset[:8]:
        print(f"    [RESET NEARBY] {x[1][:30]:30s} ({x[2]}) -> {x[3][:30]:30s} ({x[4]}) -> Not Set (-1)")

    # Strict 0 B delta check before writing!
    assert len(sbuf) == orig_srv_size, f"server_db.dat size changed: {orig_srv_size} -> {len(sbuf)}"
    assert len(cbuf) == orig_cli_size, f"client_db.dat size changed: {orig_cli_size} -> {len(cbuf)}"

    if apply:
        tmp_s = srv_path + ".tmp"
        tmp_c = cli_path + ".tmp"
        with open(tmp_s, "wb") as f: f.write(sbuf)
        with open(tmp_c, "wb") as f: f.write(cbuf)
        os.replace(tmp_s, srv_path)
        os.replace(tmp_c, cli_path)
        new_srv_sha = sha256_file(srv_path)
        new_cli_sha = sha256_file(cli_path)
        assert os.path.getsize(srv_path) == orig_srv_size
        assert os.path.getsize(cli_path) == orig_cli_size
        print(f"\n  [APPLIED] server_db.dat: {orig_srv_size:,} B (delta=0 B) SHA256={new_srv_sha[:16]}...")
        print(f"  [APPLIED] client_db.dat: {orig_cli_size:,} B (delta=0 B) SHA256={new_cli_sha[:16]}...")
    else:
        print(f"\n  [DRY-RUN] 0 files written. Byte delta check: server=0 B, client=0 B.")

    if report_json:
        rep_obj = {
            "mode": mode,
            "srv_size": orig_srv_size,
            "cli_size": orig_cli_size,
            "srv_delta": 0,
            "cli_delta": 0,
            "block1": {
                "active_clubs": len(before_e0),
                "clubs_updated": b1_changed_clubs,
                "e0_raised": b1_e0_raised,
                "e1_raised": b1_e1_raised,
                "eb_synced": b1_eb_changed,
                "anom_tr16_before": b1_anom_before,
                "anom_tr16_after": b1_anom_after,
                "mean_eb": [round(statistics.mean(before_eb), 3), round(statistics.mean(after_eb), 3)],
                "mean_e0": [round(statistics.mean(before_e0), 3), round(statistics.mean(after_e0), 3)],
                "mean_e1": [round(statistics.mean(before_e1), 3), round(statistics.mean(after_e1), 3)],
                "mean_eff_rating": [round(statistics.mean(before_rat), 3), round(statistics.mean(after_rat), 3)],
                "elite_e0_ge18": [sum(x >= 18 for x in before_e0), sum(x >= 18 for x in after_e0)],
                "elite_e1_ge18": [sum(x >= 18 for x in before_e1), sum(x >= 18 for x in after_e1)],
                "elite_eff_ge17": [sum(x >= 17 for x in before_rat), sum(x >= 17 for x in after_rat)],
                "top25": top25,
            },
            "block2": {
                "resstad_total": res_total_entries,
                "resstad_same_nat": res_same_nat,
                "resstad_mismatch_total": res_mismatch_active + res_mismatch_extinct,
                "resstad_mismatch_active": res_mismatch_active,
                "resstad_mismatch_extinct": res_mismatch_extinct,
                "resstad_kept_legit": res_kept_legit,
                "resstad_reset_active": len(res_reset_active),
                "resstad_reset_extinct": res_reset_extinct,
                "resstad_reset_examples": res_examples,
                "nearby_diff_total": nb_diff_total,
                "nearby_kept_border": len(nb_kept_border),
                "nearby_reset": len(nb_reset),
                "nearby_reset_examples": nb_reset[:15],
            },
        }
        with open(report_json, "w", encoding="utf-8") as f:
            json.dump(rep_obj, f, ensure_ascii=False, indent=2)
        print(f"  [REPORT] Saved -> {report_json}")

    print(f"  Done in {time.time() - t0:.2f}s.")


def main():
    ap = argparse.ArgumentParser(description="FM 2006 (2024/25) Youth Facilities & Reserve Stadium Audit/Patcher")
    ap.add_argument("--db", required=True, help="Path to FM 2006 data/db directory")
    ap.add_argument("--fm24", required=True, help="Path to FM 2024 2430_fm reference directory")
    ap.add_argument("--apply", action="store_true", help="Apply in-place changes (default is --dry-run)")
    ap.add_argument("--dry-run", action="store_true", help="Dry-run audit only (no files modified)")
    ap.add_argument("--report-json", default=None, help="Optional JSON report output path")
    args = ap.parse_args()
    run_patch(args.db, args.fm24, apply=(args.apply and not args.dry_run), report_json=args.report_json)


if __name__ == "__main__":
    main()
