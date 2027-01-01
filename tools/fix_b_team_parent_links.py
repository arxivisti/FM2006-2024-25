#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fix_b_team_parent_links.py -- Clean-Room Native FM 2006 B-Team Parent Linker
============================================================================
Converts verified orphaned independent-CLUB B-teams across all 6 eras
(1999_00, 2005_06, 2008_09, 2013_14, 2024_25, 2026_27) into native FM 2006
multi-team reserve/B-teams matching the exact stock Dynamo-2 / Shakhtar-2 /
Real Madrid Castilla / Bayern II binary layout:

  1. server_db.dat (CLUB):
     - Appends b_team_rid to parent_club.teams (TEAM_CONTAINER.a_64).
     - Clears shell_club.teams to [] and sets shell_club.nat_rid = -1
       (matching 516/516 stock FM 2006 native B-team shell clubs).
  2. client_db.dat (CLUB):
     - Sets shell_club.nat_rid = -1 (0-byte delta, matching 516/516 stock).
  3. server_db.dat (TEAM_BASE):
     - Sets b_team.owner_r = parent_club_rid, b_team.ttype = native_ttype
       (3=B/Promesas/Reserves, 9=II, 11=U23/U21, 13=C/III, 14=Amateure,
       16=-2/Lag 2), and b_team.s1/s2 = B-team long/short names from lang_db.dat.
     - Preserves 100% of CLUB and TEAM RIDs/UIDs (zero RID/UID drift).
  4. people_db.dat (PERSON_BASE):
     - Remaps any contract.club_rid (in contracts and rel_loans) and a8_club
       referencing shell_club_rid -> parent_club_rid (in-place 4-byte patch,
       0-byte delta; preserves pb.cl_rid = b_team_rid, matching 4,790/4,790
       stock FM 2006 native B-team contracts).

100% idempotent, zero external dependencies (stdlib + fm06_dat_io.py).
CC0 1.0 Universal.
"""

import argparse
import os
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm06_dat_io as io

# Verified genuine orphaned B-teams across the 6 eras:
#   (b_club_uid, parent_club_uid, native_ttype, allowed_eras, description)
# Note on era-specific historical accuracy:
#   - 5312723 was FC CSKA-2 Kyiv (B-team of FC CSKA Kyiv 1883) in 1999/00,
#     before becoming independent CSKA Kiev in Dec 2001 when 1883 became Arsenal Kyiv.
#   - 5315818 is FC Chornomorets-2 Odesa (Persha Liha) in 1999/00, and FC Ivan Odesa in 2005/06+.
#   - 5661074 was Club Atletico San Luis B (2nd Div) in 1999/00..2008/09,
#     before becoming senior Atletico San Luis (Ascenso/Liga MX) from 2013/14+.
VERIFIED_BTEAM_LINKS = [
    # --- Ukraine (800) ---
    (5312723,    1883,       16, ("1999_00",),                                           "FC CSKA-2 Kyiv -> FC CSKA Kyiv"),
    (5315818,    1884,       16, ("1999_00",),                                           "FC Chornomorets-2 Odesa -> Chornomorets Odesa"),
    (5316852,    5326486,    16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Arsenal-2 Kharkiv -> Arsenal Kharkiv"),
    (5324127,    5312711,    16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Stal-2 Dniprodzerzhynsk -> Stal Dniprodzerzhynsk"),
    (5326770,    1900,       16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Veres-2 Rivne -> Veres Rivne"),
    (5311137,    1901,       16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "FC Kovel-Volyn-2 -> SC Volyn Lutsk"),
    # --- Russia (791) ---
    (476302,     130501,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Arsenal-2 Tula -> Arsenal Tula"),
    (8075498,    1529,       16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Spartak-2 Moscow -> Spartak Moscow"),
    (8084233,    130517,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Dinamo-2 Vologda -> Dinamo Vologda"),
    (8074881,    477558,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Krasnoguardeets-2 Moscow -> Krasnoguardeets Moscow"),
    (8084227,    130558,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Luch-2 Vladivostok -> Luch Vladivostok"),
    (8073914,    130559,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Metallurg-Kuzbass-2 Novokuznetsk -> Metallurg-Kuzbass Novokuznetsk"),
    (8071666,    477455,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Spartak-2 Kostroma -> Spartak Kostroma"),
    (8084039,    130546,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Torpedo-2 Volzhskiy -> Torpedo Volzhskiy"),
    (1858007323, 130548,     16, ("2024_25", "2026_27"),                                 "Volga-2 Uljanovsk -> Volga Uljanovsk"),
    # --- Belarus / Latvia / Lithuania / Moldova ---
    (116347,     5410568,    16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "FC Gomel-SDyuShor-8 (Gomel-2) -> FC Gomel"),
    (8403821,    5410581,    16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "FK Venta-2 Kuldiga -> FK Venta Kuldiga"),
    (8403813,    483868,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "FK Ventspils-2 -> FK Ventspils"),
    (2300036,    145614,     16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "FK Vilnius-2 -> FK Vilnius"),
    (5326549,    1268,       16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Zimbru-2 Chisinau -> FC Zimbru Chisinau"),
    # --- Spain / Netherlands / Sweden / Ireland / N. Ireland / Poland / Austria ---
    (1503439,    4203003,     3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Cartagena Promesas C.F. -> F.C. Cartagena"),
    (862775,     992,        14, ("1999_00", "2005_06", "2008_09", "2013_14", "2024_25", "2026_27"), "Ajax Amateurs -> AFC Ajax"),
    (1837076687, 1002,       14, ("2024_25", "2026_27"),                                 "FC Eindhoven Amateurs -> FC Eindhoven"),
    (611637,     4300655,    16, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Friska Viljor FC Lag 2 -> Friska Viljor FC"),
    (564881,     551959,      3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Saint James's Gate 'B' -> Saint James's Gate"),
    (96069354,   1300881,     9, ("2024_25", "2026_27"),                                 "Wisla Krakow II -> Wisla Krakow"),
    (1900108196, 1900099876,  9, ("2024_25", "2026_27"),                                 "Fussballclub Almenland United II -> Fussballclub Almenland"),
    (1852033807, 414173,      3, ("2024_25", "2026_27"),                                 "Lurgan Celtic Reserves -> Lurgan Celtic FC"),
    # --- Mexico (379) ---
    (5666513,    102356,     13, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Atlante C -> Club de Futbol Atlante"),
    (5666522,    136010,      3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club San Luis Futbol (San Luis B) -> Club Real San Luis"),
    (5661074,    136010,     13, ("1999_00", "2005_06", "2008_09"),                      "Club Atletico San Luis B -> Club Real San Luis (pre-2013)"),
    (5666499,    5661087,     3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Delfines de Coatzacoalcos B -> Atletico Delfines de Coatzacoalcos"),
    (5666517,    136017,      3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Deportivo Irapuato B -> Club de Futbol Irapuato"),
    (5666500,    104388,     13, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Deportivo Jaguares de Villaflores (Jaguares C) -> Club Jaguares de Chiapas"),
    (5666519,    1258,        3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Deportivo Necaxa B -> Club Deportivo Necaxa"),
    (5666511,    136007,      3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Puebla B -> Club Puebla de la Franja"),
    (5666512,    102355,      3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Club Toluca Futbol (Toluca B) -> Deportivo Toluca"),
    (1851042090, 1851071410, 13, ("2024_25", "2026_27"),                                 "Club Canoneros de Marina III -> Club Canoneros de Marina"),
    (1851014241, 116204,     13, ("2024_25", "2026_27"),                                 "Pachuca CF III -> Club de Futbol Pachuca"),
    # --- USA (390) & Japan (116) ---
    (981756,     1903,        3, ("1999_00", "2005_06", "2008_09", "2013_14"),           "Boulder Rapids Reserve -> Colorado Rapids"),
    (72022086,   72000160,   11, ("2024_25", "2026_27"),                                 "New York Red Bulls U-23 -> New York Red Bulls"),
    (1845036766, 1195,       14, ("2024_25", "2026_27"),                                 "Urawa Red Diamonds Amateur -> Urawa Red Diamonds"),
]


def _locate_club_teams_span(craw):
    """Return (n64_offset, end_offset, team_rids) inside a server CLUB record."""
    r = io.Reader(craw)
    r.u8()  # tag
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    r.raw(25)
    for _ in range(2):
        n = r.i8()
        if n > 0:
            r.raw(n * 4)
    ft = r.i8()
    if ft == 0:
        r.raw(13)
    elif ft == 1:
        r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
        n = r.i8()
        if n > 0:
            r.raw(n * 96)
        n = r.i8()
        if n > 0:
            r.raw(n * 20)
        r.raw(17)
    if r.i32() != 0:
        r.raw(13)
    n = r.i16()
    if n > 0:
        r.raw(n * 4)
    n = r.i16()
    for _ in range(max(0, n)):
        io._skip_kit(r, r.u8())
    n = r.i8()
    if n > 0:
        r.raw(n * 6)
    r.raw(18)
    n = r.i16()
    if n > 0:
        r.raw(n * 4)
    for _ in range(2):
        n = r.i8()
        if n > 0:
            r.raw(n * 5)
    if r.u8():
        r.raw(10)
        n = r.i8()
        if n > 0:
            r.raw(n * 4)
    r.raw(18)
    # TEAM_CONTAINER
    r.raw(3)
    r.string(); r.string()
    n_col = r.i8()
    if n_col > 0:
        r.raw(n_col * 7)
    n64_off = r.p
    n64 = r.i8()
    tids = [r.i32() for _ in range(max(0, n64))]
    return n64_off, r.p, tids


def _rewrite_club_record(craw, new_nat_rid=None, new_team_rids=None):
    buf = bytearray(craw)
    if new_nat_rid is not None:
        struct.pack_into("<i", buf, 1, new_nat_rid)
    if new_team_rids is not None:
        n64_off, end_off, _ = _locate_club_teams_span(buf)
        assert len(new_team_rids) <= 127
        repl = bytearray([len(new_team_rids)])
        for tr in new_team_rids:
            repl.extend(struct.pack("<i", tr))
        buf[n64_off:end_off] = repl
    # Self-verify parse round-trip
    rv = io.Reader(bytes(buf))
    rv.u8()
    io._skip_club(rv, True)
    assert rv.p == len(buf), f"CLUB round-trip size mismatch {rv.p} != {len(buf)}"
    return bytes(buf)


def _w_fm06_str(out, s, fl=0):
    if not s:
        out.extend(struct.pack("<i", 0))
        return
    enc = s.encode("utf-16-le")
    out.extend(struct.pack("<i", len(s)))
    out.extend(enc)
    out.extend(struct.pack("<h", 0 if fl is None else fl))


def _rewrite_team_as_bteam(traw, parent_club_rid, ttype, long_name, short_name):
    r = io.Reader(traw)
    tag = r.u8()
    assert tag == 10, f"Expected club TEAM_BASE tag 10, got {tag}"
    io._skip_team_body(r)
    tail_off = r.p
    old_tb3 = r.raw(3)
    _old_own = r.i32()
    _s1 = r.string(); _u1 = r.u8()
    _s2 = r.string(); _u2 = r.u8()
    rid = r.i32()
    uid = r.i32()
    assert r.p == len(traw), f"TEAM_BASE parse did not reach EOF ({r.p} != {len(traw)})"

    out = bytearray(traw[:tail_off])
    out.extend(bytes([ttype & 0xFF, old_tb3[1], old_tb3[2]]))
    out.extend(struct.pack("<i", parent_club_rid))
    _w_fm06_str(out, long_name, 0)
    out.append(0)
    _w_fm06_str(out, short_name, 0)
    out.append(0)
    out.extend(struct.pack("<ii", rid, uid))

    # Self-verify parse round-trip
    rv = io.Reader(bytes(out))
    rt_tag = rv.u8()
    rrid, ruid = io._skip_team_base(rv, rt_tag, True)
    assert rv.p == len(out) and rrid == rid and ruid == uid
    return bytes(out)


def _skip_fm06_player_part(r):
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
            raise ValueError(f"Unknown aafb type {t} @ 0x{r.p:x}")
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


def _patch_contract_in_place(r, buf, club_remap):
    ct = r.u8()
    patched = 0
    if ct in (0, 5):
        r.raw(27)
        n_cl = r.i8()
        if n_cl > 0:
            r.raw(n_cl * 5)
        r.raw(3)
        # CONTRACT_BASE (38B): +0 person_rid(i32), +4 u8, +5 club_rid(i32)
        cbase = r.p
        cr = struct.unpack_from("<i", buf, cbase + 5)[0]
        if cr in club_remap:
            struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
            patched += 1
        r.raw(38)
    elif ct == 1:
        r.raw(7)
        cbase = r.p
        cr = struct.unpack_from("<i", buf, cbase + 5)[0]
        if cr in club_remap:
            struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
            patched += 1
        r.raw(38)
    elif ct == 2:
        cbase = r.p
        cr = struct.unpack_from("<i", buf, cbase + 5)[0]
        if cr in club_remap:
            struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
            patched += 1
        r.raw(38)
    elif ct in (3, 4):
        pass
    else:
        raise ValueError(f"Unknown contract type {ct} @ 0x{r.p:x}")
    return patched


def _patch_person_base_in_place(r, buf, club_remap):
    patched_a8 = 0
    patched_c = 0
    r.i32(); r.i32(); r.i32()
    r.string()
    r.date()
    r.u8()
    r.i32()  # nat
    a8_off = r.p
    a8_club = r.i32()
    if a8_club in club_remap:
        struct.pack_into("<i", buf, a8_off, club_remap[a8_club])
        patched_a8 += 1
    r.raw(4)
    r.i32(); r.u8(); r.date()  # nt_rid, nt_job, nt_dt
    r.i32(); r.u8(); r.date()  # cl_rid (TEAM_RID - intentionally preserved!), cl_job, cl_dt
    r.u8()
    r.i32()  # pd_rid
    r.i32()  # bcity
    n_on = r.u8()
    if n_on > 0:
        r.raw(n_on * 4)
    r.i32(); r.i32()
    nc = r.i8()
    for _ in range(max(0, nc)):
        patched_c += _patch_contract_in_place(r, buf, club_remap)
    nl = r.i8()
    for _ in range(max(0, nl)):
        ct = r.u8()
        r.raw(10)
        # Re-read contract inline (ct already consumed)
        if ct in (0, 5):
            r.raw(27)
            n_cl = r.i8()
            if n_cl > 0:
                r.raw(n_cl * 5)
            r.raw(3)
            cbase = r.p
            cr = struct.unpack_from("<i", buf, cbase + 5)[0]
            if cr in club_remap:
                struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
                patched_c += 1
            r.raw(38)
        elif ct == 1:
            r.raw(7)
            cbase = r.p
            cr = struct.unpack_from("<i", buf, cbase + 5)[0]
            if cr in club_remap:
                struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
                patched_c += 1
            r.raw(38)
        elif ct == 2:
            cbase = r.p
            cr = struct.unpack_from("<i", buf, cbase + 5)[0]
            if cr in club_remap:
                struct.pack_into("<i", buf, cbase + 5, club_remap[cr])
                patched_c += 1
            r.raw(38)
        r.raw(24)
        if r.u8():
            r.raw(16)
            n_l = r.i16()
            if n_l > 0:
                r.raw(n_l * 8)
    if r.u8():
        n1 = r.i8()
        if n1 > 0:
            r.raw(n1 * 8)
        n2 = r.i32()
        if n2 > 0:
            r.raw(n2 * 8)
        r.u8()
    n_4c = r.i16()
    if n_4c > 0:
        r.raw(n_4c * 4)
    n_sp = r.i8()
    for _ in range(max(0, n_sp)):
        r.string(); r.i32()
    r.date(); r.u8(); r.date()
    return patched_a8, patched_c


def patch_people_db(ppl_path, club_remap, dry_run=False):
    if not club_remap or not os.path.isfile(ppl_path):
        return 0, 0
    raw = open(ppl_path, "rb").read()
    buf = bytearray(raw)
    rp = io.Reader(raw, 9)
    c_people, _, _, _ = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    tot_a8 = 0
    tot_c = 0
    for _ in range(c_people):
        slot = rp.i32()
        ptype = rp.u8()
        if ptype == 1:
            rp.raw(22)
            a8, cc = _patch_person_base_in_place(rp, buf, club_remap)
            rp.i16(); rid = rp.i32(); _uid = rp.i32()
            tot_a8 += a8; tot_c += cc
        elif ptype == 2:
            _skip_fm06_player_part(rp)
            a8, cc = _patch_person_base_in_place(rp, buf, club_remap)
            rp.i16(); rid = rp.i32(); _uid = rp.i32()
            tot_a8 += a8; tot_c += cc
        elif ptype == 3:
            _skip_fm06_player_part(rp)
            rp.raw(22)
            a8, cc = _patch_person_base_in_place(rp, buf, club_remap)
            rp.i16(); rid = rp.i32(); _uid = rp.i32()
            rp.raw(2)
            tot_a8 += a8; tot_c += cc
        elif ptype == 4:
            rp.raw(24)
            no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            a8, cc = _patch_person_base_in_place(rp, buf, club_remap)
            rp.i16(); rid = rp.i32(); _uid = rp.i32()
            tot_a8 += a8; tot_c += cc
        elif ptype == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16()
            rid = rp.i32(); _uid = rp.i32()
        else:
            raise ValueError(f"Unexpected ptype {ptype} at slot {slot}")
        assert rid == slot, f"people_db rid mismatch {rid} != {slot}"

    assert len(buf) == len(raw)
    if (tot_a8 > 0 or tot_c > 0) and not dry_run:
        tmp = ppl_path + ".tmp"
        with open(tmp, "wb") as f:
            f.write(buf)
        os.replace(tmp, ppl_path)
    return tot_a8, tot_c


def _write_table_raw(out, rows):
    out.extend(struct.pack("<i", len(rows)))
    for _, _, raw in rows:
        out.extend(raw)


def patch_one_db(label, era_id, db_dir, dry_run=False):
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    lang_path = os.path.join(db_dir, "lang_db.dat")
    ppl_path = os.path.join(db_dir, "people_db.dat")

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()
    lang_raw = open(lang_path, "rb").read()

    rs = io.Reader(srv_raw, 9); io._skip_db_header(rs, True); s_hdr = srv_raw[:rs.p]
    rc = io.Reader(cli_raw, 9); io._skip_db_header(rc, False); c_hdr = cli_raw[:rc.p]

    s_tbls = {}
    c_tbls = {}
    for nm, fn in io.SHARED_SPEC:
        s_tbls[nm] = list(io._read_table_raw(rs, fn, True))
        c_tbls[nm] = list(io._read_table_raw(rc, fn, False))
    s_team = list(io._read_table_raw(rs, io._skip_team_base, True, poly=True))
    s_tail = srv_raw[rs.p:]
    c_tail = cli_raw[rc.p:]

    lr = io.Reader(lang_raw, 9)
    n_langs = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(n_langs)]
    blk, _ = io.parse_fm06_lang_block(lang_raw, toc[0][1] + 9)
    club_long = {row[0]: (row[1][0] if isinstance(row[1], tuple) else row[1]) for row in blk["club"]}
    club_short = {row[0]: (row[3][0] if isinstance(row[3], tuple) else row[3]) for row in blk["club"]}

    club_u2r = {u: r for r, u, _ in s_tbls["club"]}

    linked_count = 0
    already_ok = 0
    club_remap = {}  # shell_club_rid -> parent_club_rid (for people_db.dat)
    s_clubs = s_tbls["club"]
    c_clubs = c_tbls["club"]

    for b_uid, p_uid, ttype, eras, desc in VERIFIED_BTEAM_LINKS:
        if era_id not in eras:
            continue
        b_cr = club_u2r.get(b_uid, -1)
        p_cr = club_u2r.get(p_uid, -1)
        if b_cr < 0 or p_cr < 0:
            raise RuntimeError(f"[{label}] Missing club UID for link {b_uid}->{p_uid} ({desc})")

        _, _, b_teams = _locate_club_teams_span(s_clubs[b_cr][2])
        _, _, p_teams = _locate_club_teams_span(s_clubs[p_cr][2])

        # Find b_team_rid: either still in b_teams[0] or already moved to p_teams!
        if len(b_teams) == 0:
            # Check if already natively linked under parent_club
            found_tr = None
            for tr in p_teams:
                if s_team[tr][1] == b_uid:
                    found_tr = tr
                    break
            assert found_tr is not None, f"[{label}] Shell club {b_uid} has 0 teams and is NOT under parent {p_uid}!"
            assert io.extract_fm06_team_type(s_team[found_tr][2]) != 0
            club_remap[b_cr] = p_cr
            already_ok += 1
            continue

        assert len(b_teams) == 1, f"[{label}] Expected 1 team on orphan club {b_uid}, got {b_teams}"
        b_tr = b_teams[0]
        assert b_tr not in p_teams

        # Ensure zero duplicate ttypes on parent_club!
        existing_tts = {io.extract_fm06_team_type(s_team[t][2]) for t in p_teams}
        assert ttype not in existing_tts, (
            f"[{label}] Duplicate ttype={ttype} on parent {p_uid} (existing={existing_tts}) for {desc}"
        )

        # Resolve B-team display names from lang_db.dat
        b_ln = club_long.get(b_uid, "").strip()
        b_sn = club_short.get(b_uid, "").strip() or b_ln
        assert b_ln, f"[{label}] Empty long name in lang_db.dat for club UID {b_uid}"

        # 1. Update parent_club.teams in server_db.dat
        new_p_teams = list(p_teams) + [b_tr]
        s_clubs[p_cr] = (p_cr, p_uid, _rewrite_club_record(s_clubs[p_cr][2], new_team_rids=new_p_teams))

        # 2. Convert orphan club into native zero-team shell club (nat_rid = -1, teams = []) in server_db + client_db
        s_clubs[b_cr] = (b_cr, b_uid, _rewrite_club_record(s_clubs[b_cr][2], new_nat_rid=-1, new_team_rids=[]))
        c_buf = bytearray(c_clubs[b_cr][2])
        struct.pack_into("<i", c_buf, 1, -1)
        c_clubs[b_cr] = (b_cr, b_uid, bytes(c_buf))

        # 3. Rewrite TEAM_BASE: owner_r = parent_club_rid, ttype, s1/s2
        s_team[b_tr] = (b_tr, s_team[b_tr][1], _rewrite_team_as_bteam(s_team[b_tr][2], p_cr, ttype, b_ln, b_sn))

        club_remap[b_cr] = p_cr
        linked_count += 1

    # Always run people_db check/remap for all mapped shell_clubs (idempotent!)
    a8_patched, c_patched = patch_people_db(ppl_path, club_remap, dry_run=dry_run)

    if linked_count > 0:
        # Reassemble server_db.dat
        s_out = bytearray(s_hdr)
        for nm, _ in io.SHARED_SPEC:
            _write_table_raw(s_out, s_tbls[nm])
        _write_table_raw(s_out, s_team)
        s_out.extend(s_tail)

        # Reassemble client_db.dat (0-byte delta!)
        c_out = bytearray(c_hdr)
        for nm, _ in io.SHARED_SPEC:
            _write_table_raw(c_out, c_tbls[nm])
        c_out.extend(c_tail)
        assert len(c_out) == len(cli_raw), f"client_db.dat size drift {len(c_out)} != {len(cli_raw)}"

        # Full round-trip parse verification before atomic write!
        rs2 = io.Reader(bytes(s_out), 9); io._skip_db_header(rs2, True)
        for nm, fn in io.SHARED_SPEC:
            t2 = io._read_table_raw(rs2, fn, True)
            assert len(t2) == len(s_tbls[nm])
        tm2 = io._read_table_raw(rs2, io._skip_team_base, True, poly=True)
        assert len(tm2) == len(s_team)
        assert s_out[rs2.p:] == s_tail

        rc2 = io.Reader(bytes(c_out), 9); io._skip_db_header(rc2, False)
        for nm, fn in io.SHARED_SPEC:
            t2 = io._read_table_raw(rc2, fn, False)
            assert len(t2) == len(c_tbls[nm])
        assert c_out[rc2.p:] == c_tail

        if not dry_run:
            for path, data in ((srv_path, s_out), (cli_path, c_out)):
                tmp = path + ".tmp"
                with open(tmp, "wb") as f:
                    f.write(data)
                os.replace(tmp, path)

    print(
        f"  [{label:11s}] era={era_id} linked={linked_count:2d} already_ok={already_ok:2d} "
        f"ppl_contracts={c_patched:3d} ppl_a8={a8_patched:2d} (dry_run={dry_run})"
    )
    return linked_count, already_ok, c_patched, a8_patched


def main():
    ap = argparse.ArgumentParser(description="Fix orphaned B-team parent links across all 6 FM 2006 eras.")
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"), help="Path to Downloads FM2006sg folder")
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"), help="Path to Music FM2006sg folder")
    ap.add_argument("--dry-run", action="store_true", help="Verify without writing files")
    args = ap.parse_args()

    targets = [
        ("2024_25_dl", "2024_25", os.path.join(args.downloads, "data", "db")),
        ("2026_27_dl", "2026_27", os.path.join(args.downloads, "data", "db_profiles", "2026_27")),
        ("2024_25_mu", "2024_25", os.path.join(args.music,     "data", "db")),
        ("1999_00",    "1999_00", os.path.join(args.music,     "data", "db_profiles", "1999_00")),
        ("2005_06",    "2005_06", os.path.join(args.music,     "data", "db_profiles", "2005_06")),
        ("2008_09",    "2008_09", os.path.join(args.music,     "data", "db_profiles", "2008_09")),
        ("2013_14",    "2013_14", os.path.join(args.music,     "data", "db_profiles", "2013_14")),
        ("2026_27_mu", "2026_27", os.path.join(args.music,     "data", "db_profiles", "2026_27")),
    ]
    print("=== fix_b_team_parent_links.py: Patching all 6 eras (8 DB targets) ===")
    for label, era_id, db_dir in targets:
        if os.path.isdir(db_dir):
            patch_one_db(label, era_id, db_dir, dry_run=args.dry_run)
        else:
            print(f"  [{label:11s}] SKIP (missing {db_dir})")
    print("DONE.")


if __name__ == "__main__":
    main()
