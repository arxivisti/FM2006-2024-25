#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fm06_dat_io.py -- Standalone Pure-Python FM 2006 Binary DB Reader/Writer Helpers.
Zero external dependencies (stdlib struct only). CC0 1.0 Universal.
"""

import struct

class Reader:
    __slots__ = ("b", "p", "n")

    def __init__(self, buf, pos=0):
        self.b = buf
        self.p = pos
        self.n = len(buf)

    def raw(self, k):
        p = self.p
        self.p = p + k
        return self.b[p:p + k]

    def u8(self):
        v = self.b[self.p]
        self.p += 1
        return v

    def i8(self):
        v = struct.unpack_from("<b", self.b, self.p)[0]
        self.p += 1
        return v

    def u16(self):
        v = struct.unpack_from("<H", self.b, self.p)[0]
        self.p += 2
        return v

    def i16(self):
        v = struct.unpack_from("<h", self.b, self.p)[0]
        self.p += 2
        return v

    def i32(self):
        v = struct.unpack_from("<i", self.b, self.p)[0]
        self.p += 4
        return v

    def u32(self):
        v = struct.unpack_from("<I", self.b, self.p)[0]
        self.p += 4
        return v

    def date(self):
        d, y = struct.unpack_from("<hh", self.b, self.p)
        self.p += 4
        return d, y

    def string(self):
        ln = self.i32()
        if ln == 0:
            return "", None
        assert 0 < ln < 50000, f"bad utf16 len {ln} @ 0x{self.p - 4:x}"
        b = self.raw(ln * 2)
        fl = self.i16()
        return b.decode("utf-16-le", errors="replace"), fl


def _skip_kit(r, ktype):
    if ktype in (0, 13, 14):
        r.raw(5)
    elif ktype in (1, 8, 11):
        r.raw(1)
    elif ktype == 3:
        if r.u8():
            cnt = r.i8()
            if cnt > 0:
                r.raw(cnt * 4)
        r.raw(4)
    elif ktype == 4:
        r.raw(16)
    elif ktype == 5:
        r.raw(10)
    elif ktype == 6:
        r.raw(15)
    elif ktype in (7, 12):
        r.raw(12)
    elif ktype == 9:
        r.raw(12)
        for _ in range(4):
            r.string()
    elif ktype == 10:
        r.raw(13)
    else:
        raise ValueError(f"Unknown FM06 kit type {ktype} at 0x{r.p:x}")


def _skip_team_ref(r):
    t = r.u8()
    if t == 2:
        r.i32()
    else:
        v = r.i32()
        if v != -1 and t == 1:
            r.i32()


def _skip_a8d800(r):
    r.raw(4); r.i32(); r.u8(); _skip_team_ref(r); r.raw(2)


def _skip_db_header(r, is_server):
    r.i32()
    if is_server:
        r.raw(21)
        n = r.i8()
        for _ in range(max(0, n)):
            if r.u8():
                r.raw(80)


def _skip_team_container(r, srv):
    r.raw(3)
    r.string(); r.string()
    n_col = r.i8()
    if n_col > 0:
        r.raw(n_col * 7)
    if srv:
        n_64 = r.i8()
        if n_64 > 0:
            r.raw(n_64 * 4)
        n_70 = r.i8()
        if n_70 > 0:
            r.raw(n_70 * 8)
        n_8c = r.i16()
        if n_8c > 0:
            r.raw(n_8c * 12)
        r.raw(17)
        n_7c = r.i8()
        if n_7c > 0:
            r.raw(n_7c * 11)
    return r.i32(), r.i32()


def _skip_award(r, srv):
    r.raw(78)
    return r.i32(), r.i32()


def _skip_city(r, srv):
    r.raw(18); r.string(); r.raw(8)
    return r.i32(), r.i32()


def _skip_club(r, srv):
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    if srv:
        r.raw(25)
        n100 = r.i8()
        if n100 > 0:
            r.raw(n100 * 4)
        n10c = r.i8()
        if n10c > 0:
            r.raw(n10c * 4)
        ft = r.i8()
        if ft == 0:
            r.raw(13)
        elif ft == 1:
            r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
            n244 = r.i8()
            if n244 > 0:
                r.raw(n244 * 96)
            n254 = r.i8()
            if n254 > 0:
                r.raw(n254 * 20)
            r.raw(17)
        if r.i32() != 0:
            r.raw(13)
        n160 = r.i16()
        if n160 > 0:
            r.raw(n160 * 4)
        n124 = r.i16()
        for _ in range(max(0, n124)):
            _skip_kit(r, r.u8())
        n130 = r.i8()
        if n130 > 0:
            r.raw(n130 * 6)
        r.raw(18)
        n150 = r.i16()
        if n150 > 0:
            r.raw(n150 * 4)
        n170 = r.i8()
        if n170 > 0:
            r.raw(n170 * 5)
        n184 = r.i8()
        if n184 > 0:
            r.raw(n184 * 5)
        if r.u8():
            r.raw(10)
            n190 = r.i8()
            if n190 > 0:
                r.raw(n190 * 4)
        r.raw(18)
    return _skip_team_container(r, srv)


def _skip_comp(r, srv):
    r.raw(14)
    b73 = r.u8(); r.u8()
    if b73 == 4:
        r.string(); r.string()
    r.raw(12)
    if srv:
        r.raw(9)
    r.raw(6)
    return r.i32(), r.i32()


def _skip_continent(r, srv):
    r.raw(8)
    return r.i32(), r.i32()


def _skip_currency(r, srv):
    for _ in range(4):
        r.string()
    r.raw(12)
    return r.i32(), r.i32()


def _skip_injury(r, srv):
    r.string(); r.raw(2); r.string(); r.u8()
    if srv:
        r.raw(19)
    return r.i32(), r.i32()


def _skip_media(r, srv):
    r.string(); r.u8(); r.string(); r.raw(2)
    n = r.i8()
    if n > 0:
        r.raw(n * 4)
    r.string()
    if srv:
        r.raw(6)
    return r.i32(), r.i32()


def _skip_lang(r, srv):
    r.string(); r.raw(17)
    return r.i32(), r.i32()


def _skip_nation(r, srv):
    if srv:
        r.raw(65)
        for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
            n = fn()
            if n > 0:
                r.raw(n * sz)
        for _ in range(12):
            r.i16()
            nc = r.i8()
            if nc > 0:
                r.raw(nc * 4)
        n13c = r.i16()
        for _ in range(max(0, n13c)):
            _skip_kit(r, r.u8())
        n17c = r.i16()
        if n17c > 0:
            r.raw(n17c * 4)
        for _ in range(2):
            nb = r.i16()
            for _ in range(max(0, nb)):
                r.string(); r.string(); r.string(); r.raw(8)
        n2b0 = r.i16()
        if n2b0 > 0:
            r.raw(n2b0 * 12)
    r.raw(22)
    nd4 = r.i8()
    if nd4 > 0:
        r.raw(nd4 * 5)
    return _skip_team_container(r, srv)


def _skip_pname(r, srv):
    r.string(); r.i16(); r.i32()
    return r.i32(), r.i32()


def _skip_region(r, srv):
    return r.i32(), r.i32()


def _skip_sponsor(r, srv):
    r.string(); r.u8(); r.string(); r.raw(2)
    return r.i32(), r.i32()


def _skip_stadium(r, srv):
    if srv:
        r.raw(31)
    r.raw(9)
    return r.i32(), r.i32()


def _skip_stad_change(r, srv):
    if srv:
        r.raw(29)
    return r.i32(), r.i32()


def _skip_stage_name(r, srv):
    r.string(); r.u8(); r.string(); r.u8(); r.string(); r.u8()
    return r.i32(), r.i32()


def _skip_team_body(r):
    r.raw(61)
    for fn, sz in [(r.i8, 4), (r.i16, 4), (r.i8, 4), (r.i8, 4), (r.i16, 12)]:
        n = fn()
        if n > 0:
            r.raw(n * sz)
    _skip_a8d800(r); _skip_a8d800(r)


def _skip_team_base(r, tag, srv):
    if tag == 10:
        _skip_team_body(r)
    elif tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
        _skip_team_body(r)
    elif tag != 0:
        raise ValueError(f"Unknown TEAM_BASE tag {tag}")
    r.raw(7); r.string(); r.u8(); r.string(); r.u8()
    return r.i32(), r.i32()


def _read_table_raw(r, skip_fn, srv, poly=False):
    cnt = r.i32()
    rows = []
    for i in range(cnt):
        p0 = r.p
        tag = r.u8()
        rid, uid = skip_fn(r, tag, srv) if poly else skip_fn(r, srv)
        assert rid == i, f"Table rid mismatch {rid} != {i}"
        rows.append((rid, uid, r.b[p0:r.p]))
    return rows


def _extract_team_owner_club(raw):
    r = Reader(raw)
    tag = r.u8()
    if tag != 10:
        return -1
    _skip_team_body(r)
    r.raw(3)
    return r.i32()

SHARED_SPEC = [
    ("award", _skip_award), ("city", _skip_city), ("club", _skip_club),
    ("comp", _skip_comp), ("continent", _skip_continent), ("currency", _skip_currency),
    ("injury", _skip_injury), ("media", _skip_media), ("language", _skip_lang),
    ("nation", _skip_nation), ("first_name", _skip_pname), ("second_name", _skip_pname),
    ("common_name", _skip_pname), ("region", _skip_region), ("sponsor", _skip_sponsor),
    ("stadium", _skip_stadium), ("stad_change", _skip_stad_change), ("stage_name", _skip_stage_name),
]


def extract_fm06_team_fields(raw_bytes):
    r = Reader(raw_bytes)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    b0 = r.p
    rep, _, div_r, ldiv_r, _, stad_r, mgr_r = struct.unpack_from("<hhiiiii", raw_bytes, b0 + 2)
    _skip_team_body(r)
    r.raw(3)
    owner_r = r.i32()
    return tag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r


def extract_fm06_team_type(raw_bytes):
    """Return FM 2006 TEAM_BASE team_type byte (0 = Senior First Team, >0 = B/Reserve/Youth team)."""
    r = Reader(raw_bytes)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    _skip_team_body(r)
    return r.raw(3)[0]


def w_fm06_str(out, s, fl=0):
    if not s:
        out.extend(struct.pack("<i", 0))
        return
    out.extend(struct.pack("<i", len(s)))
    out.extend(s.encode("utf-16-le"))
    out.extend(struct.pack("<h", 0 if fl is None else int(fl)))


def w_fm06_str_tup(out, tup):
    w_fm06_str(out, tup[0], tup[1])


def parse_fm06_weather(r, is_server):
    r.string(); r.raw(79); return r.i32(), r.i32()


def parse_fm06_player_type(r, is_server):
    r.u8(); return r.i32(), r.i32()


def parse_fm06_award_hist(r):
    aw = r.i32(); yr = r.i16()
    p1 = r.i32(); p2 = r.i32(); p3 = r.i32()
    b1 = r.u8(); b2 = r.u8(); b3 = r.u8()
    s1 = r.string(); s2 = r.string(); s3 = r.string()
    rid = r.i32(); uid = r.i32()
    return [aw, yr, p1, p2, p3, b1, b2, b3, s1, s2, s3, rid, uid]


def parse_fm06_comp_hist(r):
    c = r.i32(); yr = r.i16(); vs = [r.i32() for _ in range(6)]; rid = r.i32(); uid = r.i32()
    return [c, yr, vs, rid, uid]


def pack_fm06_comp_hist(rec):
    c, yr, vs, rid, uid = rec
    return struct.pack("<Bih6iii", 0, c, yr, vs[0], vs[1], vs[2], vs[3], vs[4], vs[5], rid, uid)


def parse_fm06_lang_block(buf, start_pos):
    r = Reader(buf, start_pos)
    blk = {}
    c = r.i32(); blk["city"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8()] for _ in range(c)]
    c = r.i32(); blk["club"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8(), r.string(), r.u8(), r.string(), r.u8(), r.string()] for _ in range(c)]
    c = r.i32(); lst = []
    for _ in range(c):
        uid = r.i32(); s1 = r.string(); u1 = r.u8(); s2 = r.string(); s3 = r.string()
        s4 = r.string(); u2 = r.u8(); s5 = r.string(); u3 = r.u8()
        nc = r.u8(); extra = [r.string() for _ in range(nc)]
        lst.append([uid, s1, u1, s2, s3, s4, u2, s5, u3, extra])
    blk["continent"] = lst
    c = r.i32(); blk["injury"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8()] for _ in range(c)]
    c = r.i32(); lst = []
    for _ in range(c):
        uid = r.i32(); s1 = r.string(); u1 = r.u8(); s2 = r.string(); u2 = r.u8()
        s3 = r.string(); s4 = r.string(); nc = r.u8(); extra = [r.string() for _ in range(nc)]
        lst.append([uid, s1, u1, s2, u2, s3, s4, extra])
    blk["nation"] = lst
    c = r.i32(); blk["award"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8()] for _ in range(c)]
    c = r.i32(); blk["stadium"] = [[r.i32(), r.string(), r.u8()] for _ in range(c)]
    c = r.i32(); blk["stage_name"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8(), r.string(), r.u8()] for _ in range(c)]
    c = r.i32(); blk["comp"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8(), r.string()] for _ in range(c)]
    c = r.i32(); lst = []
    for _ in range(c):
        uid = r.i32(); s1 = r.string(); nc = r.u8(); extra = [r.string() for _ in range(nc)]
        lst.append([uid, s1, extra])
    blk["region"] = lst
    c = r.i32(); lst = []
    for _ in range(c):
        uid = r.i32(); u1 = r.u8(); nc = r.u8(); extra = [r.string() for _ in range(nc)]
        lst.append([uid, u1, extra])
    blk["player_type"] = lst
    c = r.i32(); blk["media_source"] = [[r.i32(), r.string(), r.u8(), r.string(), r.u8()] for _ in range(c)]
    return blk, r.p


def write_fm06_lang_block(blk):
    out = bytearray()
    def wi(v): out.extend(struct.pack("<i", v))
    def wb(v): out.append(v)
    wi(len(blk["city"]))
    for uid, s1, u1, s2, u2 in blk["city"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
    wi(len(blk["club"]))
    for uid, s1, u1, s2, u2, s3, u3, s4, u4, s5 in blk["club"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        w_fm06_str_tup(out, s3); wb(u3); w_fm06_str_tup(out, s4); wb(u4); w_fm06_str_tup(out, s5)
    wi(len(blk["continent"]))
    for uid, s1, u1, s2, s3, s4, u2, s5, u3, extra in blk["continent"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); w_fm06_str_tup(out, s3)
        w_fm06_str_tup(out, s4); wb(u2); w_fm06_str_tup(out, s5); wb(u3); wb(len(extra))
        for es in extra: w_fm06_str_tup(out, es)
    wi(len(blk["injury"]))
    for uid, s1, u1, s2, u2 in blk["injury"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
    wi(len(blk["nation"]))
    for uid, s1, u1, s2, u2, s3, s4, extra in blk["nation"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        w_fm06_str_tup(out, s3); w_fm06_str_tup(out, s4); wb(len(extra))
        for es in extra: w_fm06_str_tup(out, es)
    wi(len(blk["award"]))
    for uid, s1, u1, s2, u2 in blk["award"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
    wi(len(blk["stadium"]))
    for uid, s1, u1 in blk["stadium"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1)
    wi(len(blk["stage_name"]))
    for uid, s1, u1, s2, u2, s3, u3 in blk["stage_name"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2); w_fm06_str_tup(out, s3); wb(u3)
    wi(len(blk["comp"]))
    for uid, s1, u1, s2, u2, s3 in blk["comp"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2); w_fm06_str_tup(out, s3)
    wi(len(blk["region"]))
    for uid, s1, extra in blk["region"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(len(extra))
        for es in extra: w_fm06_str_tup(out, es)
    wi(len(blk["player_type"]))
    for uid, u1, extra in blk["player_type"]:
        wi(uid); wb(u1); wb(len(extra))
        for es in extra: w_fm06_str_tup(out, es)
    wi(len(blk["media_source"]))
    for uid, s1, u1, s2, u2 in blk["media_source"]:
        wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
    return bytes(out)
