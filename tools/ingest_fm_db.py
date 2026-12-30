#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ingest_fm_db.py -- Clean-Room CC0 Incremental Multi-Era Football Manager DB Ingester
====================================================================================
Non-destructively upserts people (players & staff), clubs, and nations from any read-only
FM 2006-format database (e.g. FM 06 2005/06, FM 24-converted 2024/25, FM 27-converted
2026/27, or future FM 07+ conversions) OR native FM 27 (2700_fm Men's Football) archive
into a single incremental SQLite database (`historical_master.sqlite`, kept OUTSIDE git).

Features:
  - Strict READ-ONLY access to source database directories.
  - Non-destructive incremental UPSERT keyed by FM `Unique ID` (`uid`).
  - Re-ingesting the same `source_era` updates only that era's snapshots and recomputes
    cross-era aggregates (`sustained_peak_ca`, `sustained_peak_staff_ca`, `first_seen_year`,
    `debut_club_uid`, `era_count`) without destroying any other ingested era.
  - Anti-outlier sustained multi-era `peak_ca` calculation:
      * 1 era  : exact observed CA
      * 2 eras : 0.75 * top1 + 0.25 * top2 (if both > 0)
      * 3+ eras: 0.55 * top1 + 0.35 * top2 + 0.10 * top3
  - One-command future ingestion for FM 07, FM 08, FM 09, ...:
      python tools/ingest_fm_db.py --sqlite historical_master.sqlite \
             --db-path <path_to_db> --source-era 2006_07 --year 2006 --format fm06
"""

import argparse
import datetime
import json
import os
import sqlite3
import struct
import sys
import time
import zlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm_source_paths as fmsp

# ---------------------------------------------------------------------------
# Minimal self-contained FM 2006 binary readers (100% CC0, zero external deps)
# ---------------------------------------------------------------------------

POS15_NAMES = [
    "GK", "SW", "DL", "DC", "DR", "DM", "ML",
    "MC", "MR", "AML", "AMC", "AMR", "ST", "WBL", "WBR"
]

# Verified FM 2006 80-byte PLAYING_DATA exact position byte offsets (b[0]=GK, b[1]=SW, b[12..24]=DL..WBR)
FM06_POS15_OFFSETS = [0, 1, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24]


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


def _skip_contract(r, ctype):
    if ctype in (0, 5):
        r.raw(27)
        n_cl = r.i8()
        if n_cl > 0:
            r.raw(n_cl * 5)
        r.raw(41)
    elif ctype == 1:
        r.raw(45)
    elif ctype == 2:
        r.raw(38)
    elif ctype in (3, 4):
        pass
    else:
        raise ValueError(f"Unknown contract type {ctype}")


def _skip_rel_loan(r):
    ct = r.u8(); r.raw(10); _skip_contract(r, ct)
    r.raw(24)
    if r.u8():
        r.raw(16)
        n = r.i16()
        if n > 0:
            r.raw(n * 8)


def _skip_player_part(r):
    r.raw(59)
    n64 = r.i8()
    if n64 > 0:
        r.raw(n64 * 6)
    r.raw(39)
    if r.u8():
        r.raw(16)
    if r.u8():
        n1 = r.i8()
        for _ in range(max(0, n1)):
            r.i32(); r.string(); r.raw(16)
        n2 = r.i8()
        for _ in range(max(0, n2)):
            r.raw(19)
            if r.u8():
                r.raw(39)
        if r.u8():
            r.raw(26)
    n_aa = r.i8()
    for _ in range(max(0, n_aa)):
        t = r.u8()
        if t == 0xFF:
            continue
        elif t == 0:
            r.raw(3)
        elif t in (1, 2):
            r.raw(5)
        elif t == 3:
            r.raw(8)
        elif t == 4:
            r.raw(4)
        else:
            raise ValueError(f"Unknown aafb type {t}")
    if r.u8():
        n1 = r.i8()
        for _ in range(max(0, n1)):
            r.i32()
            n2 = r.i8()
            for _ in range(max(0, n2)):
                r.raw(13)
                if r.u8():
                    r.raw(30)
        if r.u8():
            n3 = r.i8()
            for _ in range(max(0, n3)):
                r.raw(0x2F + 9)
                if r.u8():
                    r.raw(14)
    r.raw(8)


def _parse_person_base(r):
    fn = r.i32(); sn = r.i32(); cn = r.i32()
    full_s, _ = r.string()
    dob_d, dob_y = r.date()
    r.u8()
    nat = r.i32()
    a8_club = r.i32()
    intl4 = r.raw(4)
    nt_rid_pos = r.p
    nt_rid = r.i32(); nt_job = r.u8(); r.date()
    cl_rid = r.i32(); cl_job = r.u8(); r.date()
    r.u8()
    pd_rid = r.i32()
    bcity = r.i32()
    n_on = r.i8()
    other_nats = [r.i32() for _ in range(max(0, n_on))]
    r.i32(); r.i32()
    nc = r.i8()
    for _ in range(max(0, nc)):
        _skip_contract(r, r.u8())
    nl = r.i8()
    for _ in range(max(0, nl)):
        _skip_rel_loan(r)
    if r.u8():
        n1 = r.i8()
        if n1 > 0:
            r.raw(n1 * 8)
        n2 = r.i32()
        if n2 > 0:
            r.raw(n2 * 8)
        r.u8()
    n4c = r.i16()
    if n4c > 0:
        r.raw(n4c * 4)
    nsp = r.i8()
    for _ in range(max(0, nsp)):
        r.string(); r.i32()
    r.date(); r.u8(); r.date()
    return {
        "fn": fn, "sn": sn, "cn": cn, "full": full_s,
        "dob_d": dob_d, "dob_y": dob_y, "nat": nat, "a8_club": a8_club,
        "caps": intl4[0], "goals": intl4[1], "u21_caps": intl4[2], "u21_goals": intl4[3],
        "cl_rid": cl_rid, "cl_job": cl_job, "nt_rid": nt_rid, "nt_job": nt_job, "nt_rid_pos": nt_rid_pos,
        "pd_rid": pd_rid, "bcity": bcity, "other_nats": other_nats,
    }


def _parse_lang_db_english_names(lang_path):
    """Extract English club & nation names from FM 2006 lang_db.dat (lang_id == 8 = English)."""
    clubs_en = {}
    nations_en = {}
    if not os.path.isfile(lang_path):
        return clubs_en, nations_en
    buf = open(lang_path, "rb").read()
    r = Reader(buf, 9)
    n_langs = r.u8()
    en_off = -1
    for _ in range(n_langs):
        lid = r.i32()
        off = r.i32()
        if lid == 8:
            en_off = off
            break
        if en_off < 0:
            en_off = off
    if en_off < 0 or en_off >= len(buf):
        return clubs_en, nations_en
    # FM 2006 lang_db.dat offsets are relative to the 9-byte file header (or absolute in some variants)
    start_pos = en_off + 9 if (en_off + 13 <= len(buf) and 1000 < struct.unpack_from("<i", buf, en_off + 9)[0] < 200000) else en_off
    rb = Reader(buf, start_pos)
    # 1. city
    c = rb.i32()
    for _ in range(c):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
    # 2. club
    c = rb.i32()
    for _ in range(c):
        uid = rb.i32()
        s_long, _  = rb.string(); rb.u8()
        s_short, _ = rb.string(); rb.u8()
        rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string()
        clubs_en[uid] = s_short or s_long
    # 3. continent
    c = rb.i32()
    for _ in range(c):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.string()
        rb.string(); rb.u8(); rb.string(); rb.u8()
        nc = rb.u8()
        for _ in range(nc):
            rb.string()
    # 4. injury
    c = rb.i32()
    for _ in range(c):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
    # 5. nation
    c = rb.i32()
    for _ in range(c):
        uid = rb.i32()
        s_long, _  = rb.string(); rb.u8()
        s_short, _ = rb.string(); rb.u8()
        rb.string(); rb.string()
        nc = rb.u8()
        for _ in range(nc):
            rb.string()
        nations_en[uid] = s_short or s_long
    return clubs_en, nations_en


def primary_pos_from_pld80(b80):
    if not b80 or len(b80) < 80:
        return "", [0] * 15
    pos15 = [b80[off] for off in FM06_POS15_OFFSETS]
    best_i = 0
    best_v = -1
    for i, v in enumerate(pos15):
        if v > best_v:
            best_v = v
            best_i = i
    # Ignore uninitialized/random youth position profiles where max rating < 12 (avoids false GK!)
    return (POS15_NAMES[best_i] if best_v >= 12 else ""), pos15


def fm06_to_canonical_uid(u):
    """Map FM06-remapped 1.9B/1.95B UIDs back to canonical SI UID when needed, keeping stock UIDs intact."""
    if 1_900_000_000 <= u < 1_950_000_000:
        return 2_000_000_000 + (u - 1_900_000_000)
    if 1_950_000_000 <= u < 1_999_000_000:
        return 2_000_000_000 + (u - 1_950_000_000)
    return u


# ---------------------------------------------------------------------------
# SQLite Schema & Incremental Upsert Engine
# ---------------------------------------------------------------------------

SCHEMA_SQL = """
CREATE TABLE IF NOT EXISTS ingest_sources (
    source_era     TEXT PRIMARY KEY,
    start_year     INTEGER NOT NULL,
    db_format      TEXT NOT NULL,
    people_count   INTEGER NOT NULL,
    players_count  INTEGER NOT NULL,
    staff_count    INTEGER NOT NULL,
    ingested_at    TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS nations (
    uid            INTEGER PRIMARY KEY,
    name           TEXT NOT NULL,
    last_seen_era  TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS clubs (
    uid            INTEGER PRIMARY KEY,
    name           TEXT NOT NULL,
    nation_uid     INTEGER NOT NULL DEFAULT -1,
    last_seen_era  TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS person_snapshots (
    uid            INTEGER NOT NULL,
    source_era     TEXT NOT NULL,
    start_year     INTEGER NOT NULL,
    ptype          INTEGER NOT NULL,
    first_name     TEXT NOT NULL,
    second_name    TEXT NOT NULL,
    common_name    TEXT NOT NULL,
    dob_year       INTEGER NOT NULL,
    dob_doy        INTEGER NOT NULL,
    nation_uid     INTEGER NOT NULL,
    second_nat_uid INTEGER NOT NULL DEFAULT -1,
    birth_city_uid INTEGER NOT NULL DEFAULT -1,
    club_uid       INTEGER NOT NULL DEFAULT -1,
    club_name      TEXT NOT NULL DEFAULT '',
    ca             INTEGER NOT NULL DEFAULT 0,
    pa             INTEGER NOT NULL DEFAULT 0,
    staff_ca       INTEGER NOT NULL DEFAULT 0,
    staff_pa       INTEGER NOT NULL DEFAULT 0,
    home_rep       INTEGER NOT NULL DEFAULT 0,
    cur_rep        INTEGER NOT NULL DEFAULT 0,
    world_rep      INTEGER NOT NULL DEFAULT 0,
    job_role       INTEGER NOT NULL DEFAULT 0,
    height_cm      INTEGER NOT NULL DEFAULT 0,
    weight_kg      INTEGER NOT NULL DEFAULT 0,
    pos_primary    TEXT NOT NULL DEFAULT '',
    pos15_json     TEXT NOT NULL DEFAULT '',
    PRIMARY KEY (uid, source_era)
);

CREATE TABLE IF NOT EXISTS persons (
    uid                    INTEGER PRIMARY KEY,
    first_name             TEXT NOT NULL,
    second_name            TEXT NOT NULL,
    common_name            TEXT NOT NULL,
    full_name              TEXT NOT NULL,
    dob_year               INTEGER NOT NULL,
    dob_doy                INTEGER NOT NULL,
    nation_uid             INTEGER NOT NULL,
    second_nat_uid         INTEGER NOT NULL DEFAULT -1,
    birth_city_uid         INTEGER NOT NULL DEFAULT -1,
    height_cm              INTEGER NOT NULL DEFAULT 0,
    weight_kg              INTEGER NOT NULL DEFAULT 0,
    first_seen_era         TEXT NOT NULL,
    first_seen_year        INTEGER NOT NULL,
    last_seen_era          TEXT NOT NULL,
    last_seen_year         INTEGER NOT NULL,
    debut_club_uid         INTEGER NOT NULL DEFAULT -1,
    debut_club_name        TEXT NOT NULL DEFAULT '',
    pos_primary            TEXT NOT NULL DEFAULT '',
    pos15_json             TEXT NOT NULL DEFAULT '',
    peak_ca                INTEGER NOT NULL DEFAULT 0,
    sustained_peak_ca      INTEGER NOT NULL DEFAULT 0,
    peak_pa                INTEGER NOT NULL DEFAULT 0,
    peak_staff_ca          INTEGER NOT NULL DEFAULT 0,
    sustained_peak_staff_ca INTEGER NOT NULL DEFAULT 0,
    peak_rep               INTEGER NOT NULL DEFAULT 0,
    era_count              INTEGER NOT NULL DEFAULT 1
);

CREATE INDEX IF NOT EXISTS idx_snap_era ON person_snapshots(source_era);
CREATE INDEX IF NOT EXISTS idx_persons_first_yr ON persons(first_seen_year, sustained_peak_ca DESC);
CREATE INDEX IF NOT EXISTS idx_persons_nat ON persons(nation_uid, sustained_peak_ca DESC);
"""


def compute_sustained_peak(values):
    """Anti-outlier sustained multi-era peak CA: 1 era -> exact; 2 eras -> 0.75/0.25; 3+ -> 0.55/0.35/0.10."""
    pos = sorted((v for v in values if v > 0), reverse=True)
    if not pos:
        return 0
    if len(pos) == 1:
        return pos[0]
    if len(pos) == 2:
        return int(round(0.75 * pos[0] + 0.25 * pos[1]))
    return int(round(0.55 * pos[0] + 0.35 * pos[1] + 0.10 * pos[2]))


def effective_pa_value(pa):
    """Convert FM negative PA bands (-10..-1) to comparable upper-mid numeric scale for peak tracking."""
    if pa > 0:
        return pa
    neg_map = {-10: 190, -9: 170, -8: 150, -7: 130, -6: 110, -5: 90, -4: 70, -3: 50, -2: 30, -1: 15}
    return neg_map.get(pa, 0)


def ingest_fm06_dir(conn, db_path, source_era, start_year):
    t0 = time.time()
    srv_path = os.path.join(db_path, "server_db.dat")
    lng_path = os.path.join(db_path, "lang_db.dat")
    ppl_path = os.path.join(db_path, "people_db.dat")
    for req in (srv_path, ppl_path):
        if not os.path.isfile(req):
            raise FileNotFoundError(f"Required FM06 file missing: {req}")

    print(f"[{source_era}] Reading FM06 server_db.dat, lang_db.dat, people_db.dat (READ-ONLY)...")
    srv_raw = open(srv_path, "rb").read()
    ppl_raw = open(ppl_path, "rb").read()
    clubs_en, nations_en = _parse_lang_db_english_names(lng_path)

    rs = Reader(srv_raw, 9)
    _skip_db_header(rs, True)
    shared_spec = [
        ("award", _skip_award), ("city", _skip_city), ("club", _skip_club),
        ("comp", _skip_comp), ("continent", _skip_continent), ("currency", _skip_currency),
        ("injury", _skip_injury), ("media", _skip_media), ("language", _skip_lang),
        ("nation", _skip_nation), ("first_name", _skip_pname), ("second_name", _skip_pname),
        ("common_name", _skip_pname), ("region", _skip_region), ("sponsor", _skip_sponsor),
        ("stadium", _skip_stadium), ("stad_change", _skip_stad_change), ("stage_name", _skip_stage_name),
    ]
    tbls = {nm: _read_table_raw(rs, fn, True) for nm, fn in shared_spec}
    srv_team = _read_table_raw(rs, _skip_team_base, True, poly=True)

    nat_r2u  = {rid: uid for rid, uid, _ in tbls["nation"]}
    city_r2u = {rid: uid for rid, uid, _ in tbls["city"]}
    club_r2u = {rid: uid for rid, uid, _ in tbls["club"]}
    club_r2nat_u = {}
    for rid, uid, raw in tbls["club"]:
        nr = struct.unpack_from("<i", raw, 1)[0]
        club_r2nat_u[rid] = nat_r2u.get(nr, -1)

    # Team rid -> club rid (for tag==10 club teams)
    team_r2club_r = {}
    for rid, uid, raw in srv_team:
        if raw[0] == 10:
            cl_r = _extract_team_owner_club(raw)
            if cl_r >= 0:
                team_r2club_r[rid] = cl_r

    fn_map = {rid: Reader(raw, 1).string()[0] for rid, _, raw in tbls["first_name"]}
    sn_map = {rid: Reader(raw, 1).string()[0] for rid, _, raw in tbls["second_name"]}
    cn_map = {rid: Reader(raw, 1).string()[0] for rid, _, raw in tbls["common_name"]}

    # Upsert nations & clubs
    nat_rows = [(uid, nations_en.get(uid, f"Nation_{uid}"), source_era) for _, uid, _ in tbls["nation"]]
    club_rows = [(uid, clubs_en.get(uid, f"Club_{uid}"), club_r2nat_u.get(rid, -1), source_era)
                 for rid, uid, _ in tbls["club"]]

    # Parse people_db.dat (all 4 blocks)
    rp = Reader(ppl_raw, 9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    staged = []
    for _ in range(c_p):
        rp.i32()  # slot
        pt = rp.u8()
        pl_b = np_b = None
        if pt == 1:
            np_b = rp.raw(22)
            pb = _parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 2:
            l0 = rp.p; _skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            pb = _parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 3:
            l0 = rp.p; _skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            np_b = rp.raw(22)
            pb = _parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24)
            no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            pb = _parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
            continue  # Officials skipped for player/staff master
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rp.i32(); rp.i32()
            continue  # Historical retired icons skipped
        else:
            raise ValueError(f"Unknown FM06 person type {pt}")

        ca = pa = hrep = crep = wrep = 0
        pld_r = -1
        h_cm = w_kg = 0
        if pl_b is not None:
            hrep, crep, wrep, ca, pa, pld_r = struct.unpack_from("<hhhhhi", pl_b, 0)
            if len(pl_b) >= 41:
                w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
        st_ca = st_pa = 0
        if np_b is not None:
            nh, nc, nw, st_ca, st_pa = struct.unpack_from("<hhhhh", np_b, 0)
            if pl_b is None:
                hrep, crep, wrep = nh, nc, nw

        cl_r = team_r2club_r.get(pb["cl_rid"], pb["a8_club"])
        cl_u = club_r2u.get(cl_r, -1) if cl_r >= 0 else -1
        cl_nm = clubs_en.get(cl_u, "") if cl_u > 0 else ""
        nat_u = nat_r2u.get(pb["nat"], -1)
        nat2_u = nat_r2u.get(pb["other_nats"][0], -1) if pb["other_nats"] else -1
        bcity_u = city_r2u.get(pb["bcity"], -1) if pb["bcity"] >= 0 else -1

        staged.append((
            uid, pt, fn_map.get(pb["fn"], ""), sn_map.get(pb["sn"], ""), cn_map.get(pb["cn"], ""),
            pb["dob_y"], pb["dob_d"], nat_u, nat2_u, bcity_u, cl_u, cl_nm,
            ca, pa, st_ca, st_pa, hrep, crep, wrep, pb["cl_job"], h_cm, w_kg, pld_r
        ))

    # Skip Block 2 (PERSON_DATA)
    assert rp.i32() == c_pd
    rp.raw(c_pd * 17)
    # Read Block 3 (PLAYING_DATA 80B) for exact positions
    assert rp.i32() == c_pld
    pldata = [None] * c_pld
    for _ in range(c_pld):
        rp.u8()
        b80 = rp.raw(80)
        rr = rp.i32()
        rp.i32()
        if 0 <= rr < c_pld:
            pldata[rr] = b80

    # Prepare snapshot rows
    snap_rows = []
    n_players = 0
    n_staff = 0
    for row in staged:
        (uid, pt, fn, sn, cn, dob_y, dob_d, nat_u, nat2_u, bcity_u, cl_u, cl_nm,
         ca, pa, st_ca, st_pa, hrep, crep, wrep, job, h_cm, w_kg, pld_r) = row
        pos_primary = ""
        pos15_json = ""
        if pt in (2, 3):
            n_players += 1
            if 0 <= pld_r < c_pld and pldata[pld_r] is not None:
                pos_primary, pos15 = primary_pos_from_pld80(pldata[pld_r])
                pos15_json = json.dumps(pos15, separators=(",", ":"))
        if pt in (1, 3):
            n_staff += 1
        snap_rows.append((
            uid, source_era, start_year, pt, fn, sn, cn, dob_y, dob_d,
            nat_u, nat2_u, bcity_u, cl_u, cl_nm, ca, pa, st_ca, st_pa,
            hrep, crep, wrep, job, h_cm, w_kg, pos_primary, pos15_json
        ))

    cur = conn.cursor()
    cur.execute("BEGIN")
    cur.executemany(
        "INSERT INTO nations(uid, name, last_seen_era) VALUES(?,?,?) "
        "ON CONFLICT(uid) DO UPDATE SET name=excluded.name, last_seen_era=excluded.last_seen_era",
        nat_rows
    )
    cur.executemany(
        "INSERT INTO clubs(uid, name, nation_uid, last_seen_era) VALUES(?,?,?,?) "
        "ON CONFLICT(uid) DO UPDATE SET name=excluded.name, nation_uid=excluded.nation_uid, last_seen_era=excluded.last_seen_era",
        club_rows
    )
    cur.execute("DELETE FROM person_snapshots WHERE source_era = ?", (source_era,))
    cur.executemany(
        "INSERT OR REPLACE INTO person_snapshots VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
        snap_rows
    )
    cur.execute(
        "INSERT OR REPLACE INTO ingest_sources VALUES (?,?,?,?,?,?,?)",
        (source_era, start_year, "fm06", len(snap_rows), n_players, n_staff,
         datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"))
    )
    conn.commit()
    print(f"[{source_era}] Upserted {len(snap_rows):,} snapshots (players={n_players:,}, staff={n_staff:,}, "
          f"clubs={len(club_rows):,}, nations={len(nat_rows):,}) in {time.time() - t0:.1f}s")
    return len(snap_rows), n_players, n_staff


# Canonical FM06 Montenegro nation UID (FM 2009 uses 62002127; FM 2006 2005/06 & 2024/25 use 68002127)
FM09_NAT_UID_REMAP = {
    62002127: 68002127,
}


def _fm09_decompress(path):
    raw = open(path, "rb").read()
    if len(raw) > 11 and raw[9] == 0x78 and raw[10] in (0x01, 0x5E, 0x9C, 0xDA):
        return zlib.decompress(raw[9:])
    return raw[9:]


def parse_fm09_lang_english(lang_path):
    """Parse FM 2009 compressed lang_db.dat English (lang_id == 8) block."""
    lg = open(lang_path, "rb").read()
    n_langs = lg[9]
    en_off = None
    for i in range(n_langs):
        lid, off = struct.unpack_from("<II", lg, 10 + i * 8)
        if lid == 8:
            en_off = off
            break
    if en_off is None:
        _, en_off = struct.unpack_from("<II", lg, 10)
    enb = zlib.decompress(lg[9 + en_off:])
    re = Reader(enb, 0)

    def _r_str():
        return re.string()[0]

    cities_en = {}
    for _ in range(re.i32()):
        u = re.i32(); s1 = _r_str(); re.u8(); s2 = _r_str(); re.u8()
        cities_en[u] = s1 or s2

    clubs_en = {}
    for _ in range(re.i32()):
        u = re.i32()
        s1 = _r_str(); re.u8()
        s2 = _r_str(); re.u8()
        s3 = _r_str(); re.u8()
        _r_str(); re.u8(); _r_str()
        clubs_en[u] = (s1, s2 or s1, s3)

    for _ in range(re.i32()):  # continent
        re.i32(); _r_str(); re.u8(); _r_str(); _r_str(); _r_str(); re.u8(); _r_str(); re.u8()
        for _ in range(re.u8()):
            _r_str()
    for _ in range(re.i32()):  # injury
        re.i32(); _r_str(); re.u8(); _r_str(); re.u8()

    nations_en = {}
    for _ in range(re.i32()):
        u = re.i32()
        s1 = _r_str(); re.u8()
        s2 = _r_str(); re.u8()
        s3 = _r_str(); _r_str()
        for _ in range(re.u8()):
            _r_str()
        u_can = FM09_NAT_UID_REMAP.get(u, u)
        nations_en[u_can] = (s1, s2 or s1, s3)

    for _ in range(re.i32()):  # award
        re.i32(); _r_str(); re.u8(); _r_str(); re.u8()

    stads_en = {}
    for _ in range(re.i32()):
        u = re.i32(); s1 = _r_str(); re.u8()
        stads_en[u] = s1

    for _ in range(re.i32()):  # stage_name
        re.i32(); _r_str(); re.u8(); _r_str(); re.u8(); _r_str(); re.u8()

    comps_en = {}
    for _ in range(re.i32()):
        u = re.i32()
        s1 = _r_str(); re.u8()
        s2 = _r_str(); re.u8()
        s3 = _r_str()
        comps_en[u] = (s1, s2 or s1, s3)

    return {
        "cities": cities_en,
        "clubs": clubs_en,
        "nations": nations_en,
        "stadiums": stads_en,
        "comps": comps_en,
    }


def parse_fm09_client_tables(cli_path):
    """Parse FM 2009 client_db.dat tables (exact rid==i verified to EOF)."""
    cli = _fm09_decompress(cli_path)
    rc = Reader(cli, 4)

    def _tc_cli(r):
        r.raw(3); r.string(); r.string()
        nc = r.i8()
        if nc > 0:
            r.raw(nc * 11)
        return r.i32(), r.i32()

    def _rd(fn):
        cnt = rc.i32()
        out = []
        for i in range(cnt):
            res = fn(rc)
            assert res[0] == i, f"FM09 client_db rid mismatch {res[0]} != {i}"
            out.append(res)
        return out

    _rd(lambda r: (r.raw(60), r.i32(), r.i32())[1:])  # award
    cities = _rd(lambda r: (r.raw(19), r.string(), r.raw(12), r.i32(), r.i32())[3:])

    def _c_club(r):
        r.u8()
        nat_r = r.i32(); r.u8(); nick1 = r.string()[0]; r.u8(); nick2 = r.string()[0]
        train = r.u8(); youth = r.u8(); yr = r.u16(); based_nat_r = r.i32()
        rid, uid = _tc_cli(r)
        return rid, uid, nat_r, train, youth, yr, based_nat_r, nick1, nick2

    clubs = _rd(_c_club)
    comps = _rd(lambda r: (r.raw(46), r.i32(), r.i32())[1:])
    _rd(lambda r: (r.raw(9), r.i32(), r.i32())[1:])  # continent
    _rd(lambda r: (r.u8(), r.string(), r.string(), r.string(), r.string(), r.raw(12), r.i32(), r.i32())[6:])
    _rd(lambda r: (r.raw(2), r.i32(), r.i32())[1:])  # injury

    def _c_med(r):
        r.u8(); r.string(); r.raw(2); r.string()
        n = r.i8()
        if n > 0:
            r.raw(n * 4)
        r.raw(24)
        return r.i32(), r.i32()

    _rd(_c_med)
    _rd(lambda r: (r.u8(), r.string(), r.raw(17), r.i32(), r.i32())[3:])  # language

    def _c_nat(r):
        r.u8(); r.raw(39)
        n1 = r.i8()
        if n1 > 0:
            r.raw(n1 * 5)
        n2 = r.i8()
        if n2 > 0:
            r.raw(n2 * 6)
        rid, uid = _tc_cli(r)
        return rid, FM09_NAT_UID_REMAP.get(uid, uid)

    nations = _rd(_c_nat)

    def _c_nm(r):
        r.u8(); s = r.string()[0]; r.raw(3); r.i32()
        rid, uid = r.i32(), r.i32()
        return rid, uid, s

    first_names  = _rd(_c_nm)
    second_names = _rd(_c_nm)
    common_names = _rd(_c_nm)
    _rd(lambda r: (r.raw(33), r.i32(), r.i32())[1:])  # region
    _rd(lambda r: (r.raw(23), r.i32(), r.i32())[1:])  # derby
    _rd(lambda r: (r.i32(), r.i32()))                 # t16 (empty)
    stadiums = _rd(lambda r: (r.raw(17), r.i32(), r.i32())[1:])

    return {
        "city_r2u":  {x[0]: x[1] for x in cities},
        "club_rows": clubs,
        "club_r2u":  {x[0]: x[1] for x in clubs},
        "comp_r2u":  {x[0]: x[1] for x in comps},
        "nat_r2u":   {x[0]: x[1] for x in nations},
        "stad_r2u":  {x[0]: x[1] for x in stadiums},
        "fn_map":    {x[0]: x[2] for x in first_names},
        "sn_map":    {x[0]: x[2] for x in second_names},
        "cn_map":    {x[0]: x[2] for x in common_names},
    }


def _fm09_find_team_table_offset(srv):
    """Locate TEAM table in decompressed FM 2009 server_db.dat deterministically."""
    p_tm = 0x1764D69
    if p_tm + 5 < len(srv) and 20000 < struct.unpack_from("<i", srv, p_tm)[0] < 40000 and srv[p_tm + 4] == 11:
        return p_tm
    pat192 = struct.pack("<i", 192)
    pos = 0
    while True:
        idx = srv.find(pat192, pos)
        if idx < 0:
            break
        cand = idx + 4 + 192 * 10
        if cand + 5 < len(srv) and 20000 < struct.unpack_from("<i", srv, cand)[0] < 40000 and srv[cand + 4] == 11:
            return cand
        pos = idx + 1
    raise RuntimeError("Could not locate FM 2009 server_db.dat TEAM table")


def parse_fm09_teams(srv_path, comp_r2u, club_r2u):
    """Parse all 25,549 TEAM records from FM 2009 server_db.dat (strictly Senior First Team tail[19]==0)."""
    srv = _fm09_decompress(srv_path)
    p_tm = _fm09_find_team_table_offset(srv)

    rt = Reader(srv, p_tm)
    tm_cnt = rt.i32()
    club_teams = {}  # club_uid -> dict(rep, div_uid, prev_div_uid, last_pos, cc_uid, cc_seed, stadium_rid, tm_rid, team_type)
    for i in range(tm_cnt):
        tag = rt.u8()
        if tag == 11:
            rt.raw(34)
        body = rt.raw(58)
        for fn, sz in ((rt.i8, 4), (rt.i16, 4), (rt.i8, 4), (rt.i8, 4), (rt.i16, 12)):
            n = fn()
            if n > 0:
                rt.raw(n * sz)
        tail = rt.raw(27)
        rt.string(); rt.u8(); rt.string(); rt.u8()
        rid, uid = rt.i32(), rt.i32()
        assert rid == i, f"FM09 TEAM rid mismatch {rid} != {i}"
        if tag == 10:
            last_pos     = body[1]
            rep          = struct.unpack_from("<h", body, 2)[0]
            div_rid      = struct.unpack_from("<i", body, 6)[0]
            prev_div_rid = struct.unpack_from("<i", body, 10)[0]
            stad_rid     = struct.unpack_from("<i", body, 18)[0]
            cc_rid       = struct.unpack_from("<i", body, 32)[0]
            cc_seed      = body[36]
            ttype        = tail[19]
            c_rid        = struct.unpack_from("<i", tail, 23)[0]
            c_uid        = club_r2u.get(c_rid, uid)
            if c_uid > 0:
                # Strictly prefer Senior First Team (team_type == 0) over any B/reserve/youth team!
                prev = club_teams.get(c_uid)
                if prev is None or (prev["team_type"] != 0 and ttype == 0):
                    club_teams[c_uid] = {
                        "tm_rid": rid,
                        "club_rid": c_rid,
                        "team_type": ttype,
                        "rep": rep,
                        "div_uid": comp_r2u.get(div_rid, -1) if div_rid >= 0 else -1,
                        "prev_div_uid": comp_r2u.get(prev_div_rid, -1) if prev_div_rid >= 0 else -1,
                        "last_pos": last_pos,
                        "cc_uid": comp_r2u.get(cc_rid, -1) if cc_rid >= 0 else -1,
                        "cc_seed": cc_seed,
                        "stad_rid": stad_rid,
                    }
    return club_teams


def parse_fm09_comp_history(srv_path, cli_info):
    """
    Parse 100% of FM 2009 server_db.dat COMP_HISTORY rows, resolving every team_rid and stadium_rid
    strictly to canonical UIDs (never passing raw FM09 RIDs across database boundaries).
    Returns list of dicts:
      {comp_uid, year, slots: [(is_nat, owner_uid, team_type) or None x3], stad_uid}
    """
    srv = _fm09_decompress(srv_path)
    p_tm = _fm09_find_team_table_offset(srv)
    comp_r2u = cli_info["comp_r2u"]
    club_r2u = cli_info["club_r2u"]
    nat_r2u  = cli_info["nat_r2u"]
    stad_r2u = cli_info["stad_r2u"]

    rt = Reader(srv, p_tm)
    tm_cnt = rt.i32()
    tm_map = {}  # fm09_tm_rid -> (is_nat, owner_uid, team_type)
    for i in range(tm_cnt):
        tag = rt.u8()
        if tag == 11:
            rt.raw(34)
        rt.raw(58)
        for fn, sz in ((rt.i8, 4), (rt.i16, 4), (rt.i8, 4), (rt.i8, 4), (rt.i16, 12)):
            n = fn()
            if n > 0:
                rt.raw(n * sz)
        tail = rt.raw(27)
        rt.string(); rt.u8(); rt.string(); rt.u8()
        rid, uid = rt.i32(), rt.i32()
        assert rid == i, f"FM09 TEAM rid mismatch {rid} != {i}"
        own_r = struct.unpack_from("<i", tail, 23)[0]
        if tag == 10:
            tm_map[rid] = (False, club_r2u.get(own_r, uid), tail[19])
        elif tag == 11:
            tm_map[rid] = (True, nat_r2u.get(own_r, uid), tail[19])

    # Skip WEATHER (79B + rid + uid), PLAYER_TYPE (3B + rid + uid), AWARD_HISTORY (24B + 3 str + 12B + rid + uid)
    r = Reader(srv, rt.p)
    for wi in range(r.i32()):
        r.u8(); r.string(); r.raw(79)
        assert r.i32() == wi
        r.i32()
    for pi in range(r.i32()):
        r.raw(3)
        assert r.i32() == pi
        r.i32()
    for ai in range(r.i32()):
        if r.u8() == 0:
            r.raw(24); r.string(); r.string(); r.string(); r.raw(12)
            assert r.i32() == ai
            r.i32()

    ch_cnt = r.i32()
    rows = []
    for ci in range(ch_cnt):
        if r.u8() != 0:
            continue
        cr = r.i32()
        yr = r.i16()
        vs = [r.i32() for _ in range(6)]
        rid_c, uid_c = r.i32(), r.i32()
        assert rid_c == ci, f"FM09 COMP_HISTORY rid mismatch {rid_c} != {ci}"
        cu = comp_r2u.get(cr, -1)
        if cu <= 0:
            continue
        slots = [tm_map.get(vs[k]) if vs[k] >= 0 else None for k in range(3)]
        stad_u = stad_r2u.get(vs[5], -1) if vs[5] >= 0 else -1
        rows.append({
            "comp_uid": cu,
            "year": yr,
            "slots": slots,
            "stad_uid": stad_u,
        })
    return rows


def parse_fm09_people_full(ppl_path, cli_info, lang_info, return_blobs=False):
    """
    Parse ALL 4 blocks of FM 2009 people_db.dat to byte-exact EOF:
      Block 1: Person records (tag 1=NonPlayer, 2=Player, 3=PlayerNonPlayer, 4=Official, 5=Retired)
      Block 2: PERSON_ATTRS (17B each — 100% FM06-compatible!)
      Block 3: PLAYING_DATA (89B each -> 80B FM06-compatible PLAYING_DATA!)
      Block 4: NON_PLAYER_DATA (50B each -> first 40B maps cleanly to FM06 NON_PLAYING_DATA!)
    """
    ppl = _fm09_decompress(ppl_path)
    n_tot, n_pd, n_pld, n_npd = struct.unpack_from("<4i", ppl, 0)
    rp = Reader(ppl, 16)

    club_r2u = cli_info["club_r2u"]
    nat_r2u  = cli_info["nat_r2u"]
    city_r2u = cli_info["city_r2u"]
    fn_map   = cli_info["fn_map"]
    sn_map   = cli_info["sn_map"]
    cn_map   = cli_info["cn_map"]
    clubs_en = lang_info["clubs"]

    def _parse_contract_09(r):
        ct = r.u8()
        job = r.u8()
        r.raw(22)
        n_cl = r.i8()
        if n_cl > 0:
            r.raw(n_cl * 5)
        b64 = r.u8()
        assert b64 == 0x64, f"FM09 contract marker 0x{b64:x} != 0x64 @ 0x{r.p - 1:x}"
        r.i32()  # person_rid
        sub_ct = r.u8()
        c_rid = r.i32()
        wage  = r.i32()
        exp_d, exp_y = struct.unpack("<hh", r.raw(4))
        r.raw(11)
        st_d, st_y = struct.unpack("<hh", r.raw(4))
        r.raw(6)
        n_cl2 = r.i8()
        if n_cl2 > 0:
            r.raw(n_cl2 * 6)
        return {
            "ct": ct, "job": job, "sub_ct": sub_ct,
            "club_rid": c_rid, "club_uid": club_r2u.get(c_rid, -1) if c_rid >= 0 else -1,
            "wage": wage, "start_d": st_d, "start_y": st_y, "exp_d": exp_d, "exp_y": exp_y,
        }

    people = []
    for _ in range(n_tot):
        rid0 = rp.i32()
        tag  = rp.u8()
        if tag == 5:
            rp.raw(4); rp.string(); rp.raw(4)
            rid1, uid = rp.i32(), rp.i32()
            assert rid1 == rid0
            continue
        if tag == 4:
            rp.raw(21)
            na = rp.u8()
            if na > 0:
                rp.raw(na * 4)
            nb = rp.u8()
            if nb > 0:
                rp.raw(nb * 4)
            rp.raw(4)
            rp.i32(); rp.i32(); rp.i32(); rp.string()
            rp.raw(4); rp.raw(3); rp.i32(); rp.i32(); rp.i32()
            hrl = rp.u8()
            if hrl == 1:
                nr1 = rp.u8()
                if nr1 > 0:
                    rp.raw(nr1 * 8)
                nr2 = rp.i32()
                if nr2 > 0:
                    rp.raw(nr2 * 8)
                rp.raw(13)
            else:
                rp.raw(10)
            rid1, uid = rp.i32(), rp.i32()
            assert rid1 == rid0
            continue

        hr, cr, wr, ca, pa = rp.i16(), rp.i16(), rp.i16(), rp.i16(), rp.i16()
        np_ca = np_pa = 0
        pl_rid = np_rid = -1
        pref_form = sec_form = att_form = def_form = 0
        wt = ht = 0
        intl_caps = intl_goals = u21_caps = u21_goals = 0
        nt_tr = -1; nt_job = 0
        cl_tr = -1; cl_job = 0
        if tag == 1:
            np_ca, np_pa = ca, pa
            ca = pa = 0
            f4 = rp.raw(4)
            pref_form, sec_form, att_form, def_form = f4[0], f4[1], f4[2], f4[3]
            np_rid = rp.i32()
            t_tail = rp.raw(36)
            intl_caps, intl_goals, u21_caps, u21_goals = t_tail[14], t_tail[15], t_tail[16], t_tail[17]
            nt_tr, nt_job = struct.unpack_from("<iB", t_tail, 18)
            cl_tr, cl_job = struct.unpack_from("<iB", t_tail, 27)
        elif tag in (2, 3):
            pl_rid = rp.i32()
            b102 = rp.raw(102)
            wt, ht = struct.unpack_from("<hh", b102, 0x2C - 19)
            hs = rp.u8()
            if hs == 1:
                rp.raw(18)  # Club career apps/goals stats block (NOT international caps/goals)
            h_arr = rp.u8()
            if h_arr == 1:
                rp.raw(3)
                na = rp.u8()
                if na > 0:
                    rp.raw(na * 8)
                rp.raw(2)
            h_inj = rp.u8()
            if h_inj == 1:
                rp.raw(24)
            he = rp.u8()
            if he == 1:
                rp.raw(57)
            else:
                rp.raw(2)
            if tag == 3:
                rp.raw(4)
                _nhr, _ncr, _nwr, np_ca, np_pa = rp.i16(), rp.i16(), rp.i16(), rp.i16(), rp.i16()
                f4 = rp.raw(4)
                pref_form, sec_form, att_form, def_form = f4[0], f4[1], f4[2], f4[3]
                np_rid = rp.i32()
                rp.raw(10)
                t_tail = rp.raw(26)
                intl_caps, intl_goals, u21_caps, u21_goals = t_tail[4], t_tail[5], t_tail[6], t_tail[7]
                nt_tr, nt_job = struct.unpack_from("<iB", t_tail, 8)
                cl_tr, cl_job = struct.unpack_from("<iB", t_tail, 17)
            else:
                t_tail = rp.raw(32)
                intl_caps, intl_goals, u21_caps, u21_goals = t_tail[10], t_tail[11], t_tail[12], t_tail[13]
                nt_tr, nt_job = struct.unpack_from("<iB", t_tail, 14)
                cl_tr, cl_job = struct.unpack_from("<iB", t_tail, 23)
        else:
            raise ValueError(f"Unknown FM09 person tag {tag} @ 0x{rp.p - 1:x}")

        if intl_caps == 0:
            intl_goals = 0
        if u21_caps == 0:
            u21_goals = 0

        rp.raw(10)
        nc = rp.u8()
        contracts = [_parse_contract_09(rp) for _ in range(nc)]
        nl = rp.u8()
        assert nl == 0, f"Unexpected FM09 nl={nl} @ 0x{rp.p - 1:x}"
        n_on = rp.u8()
        other_nats = []
        if n_on > 0:
            for _ in range(n_on):
                on_raw = rp.raw(7)
                on_r = struct.unpack_from("<i", on_raw, 0)[0]
                if on_r in nat_r2u:
                    other_nats.append(nat_r2u[on_r])
        rp.raw(17)

        fn_r = rp.i32(); sn_r = rp.i32(); cn_r = rp.i32()
        full_nm = rp.string()[0]
        dob_d, dob_y = struct.unpack("<hh", rp.raw(4))
        rp.raw(3)
        nat_rid = rp.i32(); attr_rid = rp.i32(); city_rid = rp.i32()
        hrl = rp.u8()
        if hrl == 1:
            nr1 = rp.u8()
            if nr1 > 0:
                rp.raw(nr1 * 8)
            nr2 = rp.i32()
            if nr2 > 0:
                rp.raw(nr2 * 8)
            rp.raw(13)
        else:
            rp.raw(10)
        rid1, uid = rp.i32(), rp.i32()
        assert rid1 == rid0, f"FM09 person rid mismatch {rid1} != {rid0}"
        if tag == 3:
            rp.raw(2)

        # Pick primary club contract (prefer standard club contract over third-party agent)
        primary_c = None
        for c in contracts:
            if c["club_uid"] > 0 and c["club_uid"] != 156847:
                primary_c = c
                break
        if primary_c is None and contracts:
            primary_c = contracts[0]

        cl_u   = primary_c["club_uid"] if primary_c else -1
        cl_nm  = clubs_en.get(cl_u, ("", "", ""))[0] if cl_u > 0 else ""
        job    = primary_c["job"] if primary_c else 0
        nat_u  = nat_r2u.get(nat_rid, -1)
        nat2_u = other_nats[0] if other_nats else -1
        bcity_u = city_r2u.get(city_rid, -1) if city_rid >= 0 else -1

        people.append({
            "rid": rid0, "uid": uid, "ptype": tag,
            "fn": fn_map.get(fn_r, ""), "sn": sn_map.get(sn_r, ""), "cn": cn_map.get(cn_r, ""),
            "full_nm": full_nm, "dob_y": dob_y, "dob_d": dob_d,
            "nat_u": nat_u, "nat2_u": nat2_u, "bcity_u": bcity_u,
            "club_u": cl_u, "club_nm": cl_nm,
            "ca": ca, "pa": pa, "staff_ca": np_ca, "staff_pa": np_pa,
            "hrep": hr, "crep": cr, "wrep": wr, "job": cl_job,
            "cl_tr": cl_tr, "cl_job": cl_job, "nt_tr": nt_tr, "nt_job": nt_job,
            "ht": ht if 145 <= ht <= 220 else 0,
            "wt": wt if 45 <= wt <= 125 else 0,
            "pl_rid": pl_rid, "np_rid": np_rid, "attr_rid": attr_rid,
            "contracts": contracts,
            "intl_caps": intl_caps, "intl_goals": intl_goals,
            "u21_caps": u21_caps, "u21_goals": u21_goals,
            "pref_form": pref_form, "sec_form": sec_form,
            "att_form": att_form, "def_form": def_form,
        })

    # Block 2: PERSON_ATTRS (17B each)
    c_b2 = rp.i32()
    assert c_b2 == n_pd, f"FM09 Block 2 count mismatch {c_b2} != {n_pd}"
    pd_blobs = None
    if return_blobs:
        pd_blobs = [None] * c_b2
        for _ in range(c_b2):
            raw17 = rp.raw(17)
            rr = struct.unpack_from("<i", raw17, 9)[0]
            if 0 <= rr < c_b2:
                pd_blobs[rr] = raw17
    else:
        rp.raw(c_b2 * 17)

    # Block 3: PLAYING_DATA (89B each: u8 + 80B FM06-compatible + rid + uid)
    c_b3 = rp.i32()
    assert c_b3 == n_pld, f"FM09 Block 3 count mismatch {c_b3} != {n_pld}"
    pldata = [None] * c_b3
    for _ in range(c_b3):
        rp.u8()
        b80 = rp.raw(80)
        rr = rp.i32()
        rp.i32()
        if 0 <= rr < c_b3:
            pldata[rr] = b80

    # Block 4: NON_PLAYER_DATA (50B each: u8 + 41B + rid + uid; keep full 41B for exact FM06 remap)
    c_b4 = rp.i32()
    assert c_b4 == n_npd, f"FM09 Block 4 count mismatch {c_b4} != {n_npd}"
    npdata = None
    if return_blobs:
        npdata = [None] * c_b4
        for _ in range(c_b4):
            rp.u8()
            b41 = rp.raw(41)
            rr = rp.i32()
            rp.i32()
            if 0 <= rr < c_b4:
                npdata[rr] = b41
    else:
        rp.raw(c_b4 * 50)

    return people, pldata, pd_blobs, npdata


def ingest_fm09_dir(conn, db_path, source_era, start_year):
    """Ingest native FM 2009 (9.x) database strictly READ-ONLY into historical_master.sqlite."""
    t0 = time.time()
    cli_path = os.path.join(db_path, "client_db.dat")
    lng_path = os.path.join(db_path, "lang_db.dat")
    ppl_path = os.path.join(db_path, "people_db.dat")
    for req in (cli_path, lng_path, ppl_path):
        if not os.path.isfile(req):
            raise FileNotFoundError(f"Required FM09 file missing: {req}")

    print(f"[{source_era}] Reading FM09 lang_db.dat, client_db.dat, people_db.dat (READ-ONLY)...")
    lang_info = parse_fm09_lang_english(lng_path)
    cli_info  = parse_fm09_client_tables(cli_path)
    people, pldata, _, _ = parse_fm09_people_full(ppl_path, cli_info, lang_info, return_blobs=False)

    # Build 1.8B cross-era UID alias lookup from already-ingested modern snapshots (2024_25 / 2026_27)
    # so post-2006 stars (Kroos 156772 <-> 1800156772, Muller, Hummels, Di Maria, De Gea, De Bruyne)
    # merge cleanly onto ONE canonical person row instead of creating duplicate entries!
    cur = conn.cursor()
    existing_2005 = {u for (u,) in cur.execute(
        "SELECT uid FROM person_snapshots WHERE source_era = '2005_06'"
    )}
    alias_18b = {}
    for u, dy in cur.execute(
        "SELECT uid, dob_year FROM person_snapshots WHERE uid >= 1800000000 AND uid < 1900000000"
    ):
        si_u = u - 1_800_000_000
        if si_u not in alias_18b:
            alias_18b[si_u] = (u, dy)

    nat_rows = [(uid, vals[1] or vals[0], source_era) for uid, vals in lang_info["nations"].items()]
    nat_r2u = cli_info["nat_r2u"]
    club_rows = [
        (uid, lang_info["clubs"].get(uid, (f"Club_{uid}", f"Club_{uid}", ""))[1], nat_r2u.get(nat_r, -1), source_era)
        for _rid, uid, nat_r, *_ in cli_info["club_rows"]
    ]

    snap_rows = []
    n_players = 0
    n_staff   = 0
    n_aliased = 0
    for p in people:
        uid = p["uid"]
        if uid not in existing_2005 and uid in alias_18b:
            cand_u, cand_dy = alias_18b[uid]
            if p["dob_y"] <= 1900 or cand_dy <= 1900 or abs(p["dob_y"] - cand_dy) <= 1:
                uid = cand_u
                n_aliased += 1

        pt = p["ptype"]
        pos_primary = ""
        pos15_json  = ""
        if pt in (2, 3):
            n_players += 1
            pl_r = p["pl_rid"]
            if 0 <= pl_r < len(pldata) and pldata[pl_r] is not None:
                pos_primary, pos15 = primary_pos_from_pld80(pldata[pl_r])
                pos15_json = json.dumps(pos15, separators=(",", ":"))
        if pt in (1, 3):
            n_staff += 1

        snap_rows.append((
            uid, source_era, start_year, pt, p["fn"], p["sn"], p["cn"], p["dob_y"], p["dob_d"],
            p["nat_u"], p["nat2_u"], p["bcity_u"], p["club_u"], p["club_nm"],
            p["ca"], p["pa"], p["staff_ca"], p["staff_pa"],
            p["hrep"], p["crep"], p["wrep"], p["job"], p["ht"], p["wt"],
            pos_primary, pos15_json
        ))

    cur.execute("BEGIN")
    cur.executemany(
        "INSERT INTO nations(uid, name, last_seen_era) VALUES(?,?,?) "
        "ON CONFLICT(uid) DO UPDATE SET name=excluded.name, last_seen_era=excluded.last_seen_era",
        nat_rows
    )
    cur.executemany(
        "INSERT INTO clubs(uid, name, nation_uid, last_seen_era) VALUES(?,?,?,?) "
        "ON CONFLICT(uid) DO UPDATE SET name=excluded.name, nation_uid=excluded.nation_uid, last_seen_era=excluded.last_seen_era",
        club_rows
    )
    cur.execute("DELETE FROM person_snapshots WHERE source_era = ?", (source_era,))
    cur.executemany(
        "INSERT OR REPLACE INTO person_snapshots VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
        snap_rows
    )
    cur.execute(
        "INSERT OR REPLACE INTO ingest_sources VALUES (?,?,?,?,?,?,?)",
        (source_era, start_year, "fm09", len(snap_rows), n_players, n_staff,
         datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"))
    )
    conn.commit()
    print(f"[{source_era}] Upserted {len(snap_rows):,} FM09 snapshots (players={n_players:,}, staff={n_staff:,}, "
          f"1.8B_merged={n_aliased:,}, clubs={len(club_rows):,}, nations={len(nat_rows):,}) in {time.time() - t0:.1f}s")
    return len(snap_rows), n_players, n_staff


def rebuild_persons_master(conn):
    """Recompute consolidated `persons` table across ALL ingested eras (non-destructive, deterministic)."""
    t0 = time.time()
    cur = conn.cursor()
    print("[master] Recomputing cross-era sustained_peak_ca / debut clubs across all snapshots...")
    cur.execute(
        "SELECT uid, source_era, start_year, ptype, first_name, second_name, common_name, "
        "dob_year, dob_doy, nation_uid, second_nat_uid, birth_city_uid, club_uid, club_name, "
        "ca, pa, staff_ca, staff_pa, home_rep, cur_rep, world_rep, height_cm, weight_kg, "
        "pos_primary, pos15_json FROM person_snapshots ORDER BY uid ASC, start_year ASC"
    )
    out_rows = []
    cur_uid = None
    grp = []

    def _flush(uid, rows):
        first = rows[0]
        last  = rows[-1]
        # Prefer richest non-empty name & metadata (latest era usually has cleanest UTF-8 spelling & height/weight)
        fn = next((r[4] for r in reversed(rows) if r[4]), "")
        sn = next((r[5] for r in reversed(rows) if r[5]), "")
        cn = next((r[6] for r in reversed(rows) if r[6]), "")
        full_name = cn if cn else (f"{fn} {sn}".strip() or f"Person_{uid}")
        dob_y = next((r[7] for r in rows if 1900 < r[7] < 2020), first[7])
        dob_d = next((r[8] for r in rows if 1900 < r[7] < 2020), first[8])
        nat_u = next((r[9] for r in rows if r[9] > 0), first[9])
        nat2_u = next((r[10] for r in reversed(rows) if r[10] > 0), -1)
        bcity_u = next((r[11] for r in reversed(rows) if r[11] > 0), -1)
        h_cm = next((r[21] for r in reversed(rows) if 145 <= r[21] <= 220), 0)
        w_kg = next((r[22] for r in reversed(rows) if 45 <= r[22] <= 125), 0)
        debut_club_u = next((r[12] for r in rows if r[12] > 0), -1)
        debut_club_nm = next((r[13] for r in rows if r[12] > 0 and r[13]), "")
        def _valid_pos_row(row):
            if not row[23]:
                return False
            if row[24]:
                try:
                    arr = json.loads(row[24])
                    if isinstance(arr, list) and arr and max(arr) < 12:
                        return False
                except Exception:
                    pass
            return True

        pos_primary = next((r[23] for r in rows if _valid_pos_row(r)), next((r[23] for r in rows if r[23]), ""))
        pos15_json  = next((r[24] for r in rows if _valid_pos_row(r)), next((r[24] for r in rows if r[24]), ""))

        # Exclude over-38 veteran/exhibition snapshots from dragging down prime sustained_peak_ca
        pl_cas_prime = [r[14] for r in rows if r[3] in (2, 3) and r[14] > 0 and (dob_y <= 1900 or (r[2] - dob_y) <= 38)]
        pl_cas_all   = [r[14] for r in rows if r[3] in (2, 3) and r[14] > 0]
        pl_cas       = pl_cas_prime if pl_cas_prime else pl_cas_all
        pl_pas = [effective_pa_value(r[15]) for r in rows if r[3] in (2, 3) and r[15] != 0]
        st_cas = [r[16] for r in rows if r[3] in (1, 3) and r[16] > 0]
        peak_ca = max(pl_cas_all) if pl_cas_all else 0
        sust_ca = compute_sustained_peak(pl_cas)
        peak_pa = max(pl_pas) if pl_pas else 0
        peak_st = max(st_cas) if st_cas else 0
        sust_st = compute_sustained_peak(st_cas)
        peak_rep = max((max(r[18], r[19], r[20]) for r in rows), default=0)

        out_rows.append((
            uid, fn, sn, cn, full_name, dob_y, dob_d, nat_u, nat2_u, bcity_u, h_cm, w_kg,
            first[1], first[2], last[1], last[2], debut_club_u, debut_club_nm,
            pos_primary, pos15_json, peak_ca, sust_ca, peak_pa, peak_st, sust_st,
            peak_rep, len(rows)
        ))

    for row in cur:
        uid = row[0]
        if cur_uid is not None and uid != cur_uid:
            _flush(cur_uid, grp)
            grp = []
        cur_uid = uid
        grp.append(row)
    if cur_uid is not None and grp:
        _flush(cur_uid, grp)

    cur.execute("BEGIN")
    cur.execute("DELETE FROM persons")
    cur.executemany(
        "INSERT INTO persons VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
        out_rows
    )
    conn.commit()
    print(f"[master] Rebuilt persons master: {len(out_rows):,} unique UIDs in {time.time() - t0:.1f}s")
    return len(out_rows)


def main():
    ap = argparse.ArgumentParser(description="Incremental CC0 FM DB -> historical_master.sqlite ingester")
    ap.add_argument("--sqlite", required=True, help="Output SQLite path (keep outside git repo and ~/Documents/fm)")
    ap.add_argument(
        "--db-path",
        default="",
        help="Read-only FM database directory (optional if --fm-edition is set; auto-resolves ~/Documents/fm/<edition>)",
    )
    ap.add_argument(
        "--fm-edition",
        default="",
        help="Optional FM edition year under ~/Documents/fm/<year> (e.g. 2008, 2009, 2024, 2027) for auto-resolution",
    )
    ap.add_argument("--source-era", required=True, help="Era key, e.g. 2005_06, 2007_08, 2008_09, 2024_25, 2026_27")
    ap.add_argument("--year", type=int, required=True, help="Season start year, e.g. 2005, 2007, 2008, 2024, 2026")
    ap.add_argument("--format", choices=["fm06", "fm09"], default="fm06", help="Source DB binary format")
    ap.add_argument("--skip-rebuild", action="store_true", help="Skip master consolidation (use when batching)")
    args = ap.parse_args()

    edition_hint = args.fm_edition.strip() or None
    db_path = fmsp.resolve_fm_source_db(edition_year=edition_hint, explicit_path=args.db_path)
    sqlite_path = os.path.abspath(os.path.expanduser(os.path.expandvars(args.sqlite)))
    fmsp.assert_not_inside_readonly_source(sqlite_path, db_path)

    out_dir = os.path.dirname(sqlite_path)
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    conn = sqlite3.connect(sqlite_path)
    conn.execute("PRAGMA journal_mode=WAL")
    conn.execute("PRAGMA synchronous=NORMAL")
    conn.executescript(SCHEMA_SQL)

    if args.format == "fm06":
        ingest_fm06_dir(conn, db_path, args.source_era, args.year)
    elif args.format == "fm09":
        ingest_fm09_dir(conn, db_path, args.source_era, args.year)

    if not args.skip_rebuild:
        rebuild_persons_master(conn)

    # Print summary
    cur = conn.cursor()
    sources = cur.execute("SELECT source_era, start_year, people_count, players_count, staff_count FROM ingest_sources ORDER BY start_year").fetchall()
    total_u = cur.execute("SELECT COUNT(*) FROM persons").fetchone()[0]
    multi_u = cur.execute("SELECT COUNT(*) FROM persons WHERE era_count >= 2").fetchone()[0]
    print("\n=== historical_master.sqlite Summary ===")
    for s in sources:
        print(f"  era={s[0]:10s} year={s[1]} people={s[2]:7,} (players={s[3]:7,}, staff={s[4]:6,})")
    print(f"  Total unique UIDs: {total_u:,} (multi-era matched UIDs: {multi_u:,})")
    conn.close()


if __name__ == "__main__":
    main()
