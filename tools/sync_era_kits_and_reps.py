#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
sync_era_kits_and_reps.py -- Clean-Room CC0 Multi-Era Kit/Colour & Club Reputation Syncer
=========================================================================================
Audits and synchronizes:
  1. Club & Nation kits/colours (Home/Away/Third outfield in BOTH server_db.dat & client_db.dat
     + GK kits in server_db.dat) strictly from each era's native READ-ONLY source database:
       - 2005/06 <- stock FM 2006 DB
       - 2008/09 <- FM 2009 (900)
       - 2024/25 <- FM 2024 (2430_fm)
       - 2026/27 <- FM 2027 (2700_fm)
     Enforces FM 2006 valid style enum (0..33), header contrast rgb555_dist(fg, bg) >= 40.0,
     and 100% server_db.dat == client_db.dat parity (automatically feeding UI, 2D, HD 2D++,
     and Pixel 2.5D via live TEAM_CONTAINER palettes).
  2. Senior club reputations across ALL ~230 nations (including small/inactive countries and
     remapped 1800M/1900M UID bands) strictly from native source DBs, preserving dissolved
     no-nation clubs (nation == -1) and leaving matching/native-zero values untouched.

100% CC0 -- zero hardcoded local user paths (resolved via CLI args / fm_source_paths.py).
"""

import argparse
import collections
import json
import os
import shutil
import struct
import sys
import zlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT  = os.path.dirname(SCRIPT_DIR)
MOD24_DIR  = os.environ.get("FM2006_MOD_2024_DIR", os.path.join(os.path.dirname(REPO_ROOT), "fm2006_mod_2024"))
for _p in (MOD24_DIR, SCRIPT_DIR):
    if _p not in sys.path:
        sys.path.insert(0, _p)

import convert_db_2024_to_2006 as conv
import ingest_fm_db as ing
import fm_source_paths as fmsp

PLAIN_STYLES = {0, 1, 10}
FM24_STYLE_OVER33 = {37: 11, 48: 3, 49: 4}
TOP10_NATS = {765, 796, 771, 776, 769, 784, 788, 757, 1651, 1649}

STYLE_NAMES = {
    0: "Plain", 1: "Plain", 2: "Sleeves", 3: "Stripes", 4: "Hoops",
    5: "Halves", 6: "Quarters", 7: "CenterStripe", 8: "SashL", 9: "SashR",
    10: "PlainAlt", 11: "WideStripes", 12: "ThinStripes", 13: "Collar",
    14: "Shoulder", 15: "Pinstripes", 16: "SidePanel", 17: "ChestBand",
    18: "Chevron", 19: "Cross", 20: "T-Band",
}

SHARED_SPEC = [
    ("award", conv.parse_fm06_award),
    ("city", conv.parse_fm06_city),
    ("club", conv.parse_fm06_club),
    ("comp", conv.parse_fm06_comp),
    ("continent", conv.parse_fm06_continent),
    ("currency", conv.parse_fm06_currency),
    ("injury", conv.parse_fm06_injury),
    ("media", conv.parse_fm06_media),
    ("language", conv.parse_fm06_lang),
    ("nation", conv.parse_fm06_nation),
    ("first_name", conv.parse_fm06_pname),
    ("second_name", conv.parse_fm06_pname),
    ("common_name", conv.parse_fm06_pname),
    ("region", conv.parse_fm06_region),
    ("sponsor", conv.parse_fm06_sponsor),
    ("stadium", conv.parse_fm06_stadium),
    ("stad_change", conv.parse_fm06_stad_change),
    ("stage_name", conv.parse_fm06_stage_name),
]


def rgb555_hex(v):
    r = ((v >> 10) & 31) * 255 // 31
    g = ((v >> 5) & 31) * 255 // 31
    b = (v & 31) * 255 // 31
    return f"#{r:02X}{g:02X}{b:02X}"


def fmt_kit(k):
    fg, bg, ol, st = k
    sn = STYLE_NAMES.get(st, f"Style{st}")
    return f"fg={rgb555_hex(fg)}/bg={rgb555_hex(bg)} ({sn})"


def ensure_kit_contrast(kit_tuple, alt_fg=None):
    fg, bg, ol, sty = kit_tuple
    sty = sty if 0 <= sty <= 33 else FM24_STYLE_OVER33.get(sty, 1)
    fg &= 0x7FFF
    bg &= 0x7FFF
    ol &= 0x7FFF
    if conv.rgb555_dist(fg, bg) < 40.0:
        if alt_fg is not None and conv.rgb555_dist(alt_fg & 0x7FFF, bg) >= 40.0:
            fg = alt_fg & 0x7FFF
        else:
            fg = 0x7FFF if conv.rgb555_luma(bg) < 130.0 else 0x0000
    return (fg, bg, ol, sty)


def locate_tc_kit_spans(rawb, is_server, is_club):
    """Return exact byte spans in a raw FM06 club/nation record:
       (outf_pos, outf_end, outf_list, gk_pos, gk_end, gk_list)
       where outf_pos points to i8 n_col and gk_pos points to i8 n_7c (or None on client)."""
    r = conv.Reader(rawb, 1)  # byte 0 is active flag
    if is_club:
        r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
        if is_server:
            r.raw(25)
            n100 = r.i8()
            if n100 > 0: r.raw(n100 * 4)
            n10c = r.i8()
            if n10c > 0: r.raw(n10c * 4)
            ft = r.i8()
            if ft == 0:
                r.raw(13)
            elif ft == 1:
                r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28); r.i32()
                n244 = r.i8()
                if n244 > 0: r.raw(n244 * 96)
                n254 = r.i8()
                if n254 > 0: r.raw(n254 * 20)
                r.raw(4 + 13)
            if r.i32() != 0: r.raw(13)
            n160 = r.i16()
            if n160 > 0: r.raw(n160 * 4)
            n124 = r.i16()
            for _ in range(max(0, n124)): conv.skip_fm06_kit_record(r, r.u8())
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
    else:
        if is_server:
            r.raw(65)
            for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
                n = fn()
                if n > 0: r.raw(n * sz)
            for _ in range(12):
                r.i16(); nc = r.i8()
                if nc > 0: r.raw(nc * 4)
            n13c = r.i16()
            for _ in range(max(0, n13c)): conv.skip_fm06_kit_record(r, r.u8())
            n17c = r.i16()
            if n17c > 0: r.raw(n17c * 4)
            for _ in range(2):
                nb = r.i16()
                for _ in range(max(0, nb)):
                    r.string(); r.string(); r.string(); r.raw(8)
            n2b0 = r.i16()
            if n2b0 > 0: r.raw(n2b0 * 12)
        r.raw(22)
        nd4 = r.i8()
        if nd4 > 0: r.raw(nd4 * 5)

    # TEAM_CONTAINER
    r.raw(3); r.string(); r.string()
    outf_pos = r.p
    n_col = r.i8()
    outf = [struct.unpack("<HHHB", r.raw(7)) for _ in range(max(0, n_col))]
    outf_end = r.p

    gk_pos = gk_end = None
    gk = []
    if is_server:
        n64 = r.i8()
        if n64 > 0: r.raw(n64 * 4)
        n70 = r.i8()
        if n70 > 0: r.raw(n70 * 8)
        n8c = r.i16()
        if n8c > 0: r.raw(n8c * 12)
        r.raw(17)
        gk_pos = r.p
        n7c = r.i8()
        gk = [struct.unpack("<HHHBBHB", r.raw(11)) for _ in range(max(0, n7c))]
        gk_end = r.p
    return outf_pos, outf_end, outf, gk_pos, gk_end, gk


def patch_tc_raw(rawb, is_server, is_club, new_outf=None, new_gk=None):
    outf_pos, outf_end, old_outf, gk_pos, gk_end, old_gk = locate_tc_kit_spans(rawb, is_server, is_club)
    use_outf = old_outf if new_outf is None else new_outf
    use_gk   = old_gk   if (not is_server or new_gk is None) else new_gk
    if use_outf == old_outf and (not is_server or use_gk == old_gk):
        return rawb, False

    outf_blob = struct.pack("<b", len(use_outf)) + b"".join(struct.pack("<HHHB", *k) for k in use_outf)
    if not is_server:
        return rawb[:outf_pos] + outf_blob + rawb[outf_end:], True
    gk_blob = struct.pack("<b", len(use_gk)) + b"".join(struct.pack("<HHHBBHB", *k) for k in use_gk)
    return rawb[:outf_pos] + outf_blob + rawb[outf_end:gk_pos] + gk_blob + rawb[gk_end:], True


def extract_fm24_27_nation_colours(cte9_buf, nat_r2u):
    """Exact byte-verified extractor for FM24/FM27 client_db/table_extra_9.dat (Men's nations rid < 251)."""
    cnt = struct.unpack_from("<i", cte9_buf, 8)[0]
    p = 12
    out = {}
    for _ in range(cnt):
        rid = struct.unpack_from("<i", cte9_buf, p)[0]
        slen = struct.unpack_from("<i", cte9_buf, p + 4)[0]
        p += 8 + slen + 6
        nk = cte9_buf[p]
        ks = p + 1
        tail8 = cte9_buf[ks + nk * 27 : ks + nk * 27 + 8]
        p = ks + nk * 27 + 8
        if rid >= 251:
            continue  # Skip FM27 Women's nations!
        u = nat_r2u.get(rid)
        if u is None:
            continue

        slots = {}
        for i in range(nk):
            off = ks + i * 27
            if struct.unpack_from("<i", cte9_buf, off + 13)[0] != -1:
                continue
            part = cte9_buf[off + 24] & 0x0F
            if part not in (1, 2, 3):
                continue
            slot_i = cte9_buf[off + 23]
            outf = cte9_buf[off + 26]
            if slot_i not in (0, 1, 2) or outf not in (0, 1):
                continue
            c1, c2, c3, c4, c5 = struct.unpack_from("<HHHHH", cte9_buf, off + 2)
            sty24 = cte9_buf[off + 12]
            key = (outf, slot_i, part)
            if key not in slots:
                slots[key] = (c1, c2, c3, c4, c5, sty24)

        def build_entry(outf, slot_i):
            sh = slots.get((outf, slot_i, 1))
            ic = slots.get((outf, slot_i, 2))
            tx = slots.get((outf, slot_i, 3))
            if sh is None and ic is None and tx is None:
                return None
            sty_raw = sh[5] if sh is not None else 1
            sty06 = sty_raw if 0 <= sty_raw <= 33 else FM24_STYLE_OVER33.get(sty_raw, 1)
            is_pat = (sh is not None) and (sty06 not in PLAIN_STYLES) and (conv.rgb555_dist(sh[0], sh[1]) >= 65.0)
            if is_pat:
                fg, bg, ol = sh[0], sh[1], sh[2]
            elif tx is not None and conv.rgb555_dist(tx[0], tx[1]) >= 45.0:
                fg, bg, ol = tx[0], tx[1], tx[2]
                if ol == bg and ic is not None and conv.rgb555_dist(ic[2], bg) >= 40.0:
                    ol = ic[2]
                elif ol == bg and sh is not None and conv.rgb555_dist(sh[2], bg) >= 40.0:
                    ol = sh[2]
            elif ic is not None and conv.rgb555_dist(ic[0], ic[1]) >= 45.0:
                fg, bg, ol = ic[0], ic[1], ic[2]
            elif sh is not None:
                bg = sh[1]
                if conv.rgb555_dist(sh[3], bg) >= 45.0:
                    fg = sh[3]
                elif conv.rgb555_dist(sh[0], bg) >= 45.0:
                    fg = sh[0]
                else:
                    fg = 0x7FFF if conv.rgb555_luma(bg) < 130.0 else 0x0000
                ol = sh[2]
            else:
                src = tx or ic
                fg, bg, ol = src[0], src[1], src[2]
            return ensure_kit_contrast((fg, bg, ol, sty06))

        outf_cols = [e for e in (build_entry(1, sl) for sl in (0, 1, 2)) if e is not None]
        if not outf_cols and (tail8[0] != 0 or tail8[4] != 0):
            bg555 = conv.rgb24_to_555(tail8[1], tail8[2], tail8[3])
            fg555 = conv.rgb24_to_555(tail8[5], tail8[6], tail8[7])
            outf_cols = [
                ensure_kit_contrast((fg555, bg555, fg555, 1)),
                ensure_kit_contrast((bg555, fg555, bg555, 1)),
            ]
        gk_cols = []
        for sl in (0, 1, 2):
            e = build_entry(0, sl)
            if e is not None:
                gk_cols.append((e[0], e[1], e[2], e[3], sl, 0, 0))
        if outf_cols or gk_cols:
            out[u] = (outf_cols, gk_cols)
    assert p == len(cte9_buf), f"table_extra_9 EOF mismatch {p} != {len(cte9_buf)}"
    return out


def load_source_fm06(src_dir):
    srv_raw = open(os.path.join(src_dir, "server_db.dat"), "rb").read()
    rs = conv.Reader(srv_raw); rs.raw(9); conv.skip_fm06_db_header(rs, True)
    tbls = {}
    for nm, fn in SHARED_SPEC:
        tbls[nm] = conv.read_fm06_table_raw(rs, fn, True)
    teams = conv.read_fm06_table_raw(rs, conv.parse_fm06_team_base, True, poly=True)
    club_r2u = {r[0]: r[1] for r in tbls["club"]}
    cfirst = {}
    cl_kits = {}
    for rid, uid, _, rawb in tbls["club"]:
        _, tms = conv.extract_fm06_club_teams(rawb)
        if tms: cfirst[rid] = tms[0]
        _, _, outf, _, _, gk = locate_tc_kit_spans(rawb, True, True)
        cl_kits[uid] = ([ensure_kit_contrast(k) for k in outf], gk)
    nat_kits = {}
    for rid, uid, _, rawb in tbls["nation"]:
        _, _, outf, _, _, gk = locate_tc_kit_spans(rawb, True, False)
        nat_kits[uid] = ([ensure_kit_contrast(k) for k in outf], gk)
    cl_rep = {}
    for trid, _, tag, rawb in teams:
        if tag == 10:
            _, rep, _, _, _, _, own = conv.extract_fm06_team_fields(rawb)
            if cfirst.get(own) == trid:
                cl_rep[club_r2u[own]] = rep
    return cl_kits, nat_kits, cl_rep


def load_source_fm09(dir09):
    cli = zlib.decompress(open(os.path.join(dir09, "client_db.dat"), "rb").read()[9:])
    rc = conv.Reader(cli, 4)
    def rd(fn): return [fn(rc) for _ in range(rc.i32())]
    def tc_cli(r):
        r.raw(3); r.string(); r.string()
        nc = r.i8()
        kits = [r.raw(11) for _ in range(max(0, nc))]
        return kits, r.i32(), r.i32()
    rd(lambda r: (r.raw(60), r.i32(), r.i32()))
    rd(lambda r: (r.raw(19), r.string(), r.raw(12), r.i32(), r.i32()))
    def c_cl(r):
        r.u8(); nr = r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
        kits, rid, uid = tc_cli(r)
        return rid, uid, nr, kits
    clubs = rd(c_cl)
    comps = rd(lambda r: (r.raw(46), r.i32(), r.i32())[1:])
    rd(lambda r: (r.raw(9), r.i32(), r.i32()))
    rd(lambda r: (r.u8(), r.string(), r.string(), r.string(), r.string(), r.raw(12), r.i32(), r.i32()))
    rd(lambda r: (r.raw(2), r.i32(), r.i32()))
    def c_med(r):
        r.u8(); r.string(); r.raw(2); r.string()
        n = r.i8()
        if n > 0: r.raw(n * 4)
        r.raw(24); return r.i32(), r.i32()
    rd(c_med)
    rd(lambda r: (r.u8(), r.string(), r.raw(17), r.i32(), r.i32()))
    def c_nat(r):
        r.u8(); r.raw(39)
        n1 = r.i8()
        if n1 > 0: r.raw(n1 * 5)
        n2 = r.i8()
        if n2 > 0: r.raw(n2 * 6)
        kits, rid, uid = tc_cli(r)
        if uid == 62002127: uid = 68002127
        return rid, uid, kits
    nations = rd(c_nat)

    def conv09(klist):
        out = []
        for kb in klist[:3]:
            fg, bg, ol, alt, _ = struct.unpack_from("<HHHHH", kb, 0)
            sty = kb[10]
            out.append(ensure_kit_contrast((fg, bg, ol, sty), alt_fg=alt))
        return out

    cl_kits  = {uid: (conv09(kits), None) for _, uid, _, kits in clubs if kits}
    nat_kits = {uid: (conv09(kits), None) for _, uid, kits in nations if kits}
    club_r2u = {rid: uid for rid, uid, _, _ in clubs}
    teams09  = ing.parse_fm09_teams(os.path.join(dir09, "server_db.dat"), {r: u for r, u in comps}, club_r2u)
    cl_rep   = {cu: info["rep"] for cu, info in teams09.items()}
    return cl_kits, nat_kits, cl_rep


def load_source_fm14(dir14):
    """Exact EOF-verified FM 2014 (1400/fm FMFv4) club/nation kit colours & club reputations extractor."""
    fmf_cli = ing.FmfV4(os.path.join(dir14, "client_db.dat"))
    srv14   = ing.parse_fm14_server_tables(os.path.join(dir14, "server_db.dat"))
    cl_r2u  = srv14["club_r2u"]
    nat_r2u = srv14["nat_r2u"]

    def _parse_fm14_kits(buf, r2u, has_yr_and_str2):
        cnt = struct.unpack_from("<i", buf, 9)[0]
        p = 13
        out = {}
        for _ in range(cnt):
            rid = struct.unpack_from("<i", buf, p)[0]; p += 4
            if has_yr_and_str2:
                p += 3  # yr(2) + flag(1)
            sl1 = struct.unpack_from("<i", buf, p)[0]; p += 4
            if sl1 > 0: p += sl1 * 2 + 2
            if has_yr_and_str2:
                sl2 = struct.unpack_from("<i", buf, p)[0]; p += 4
                if sl2 > 0: p += sl2 * 2 + 2
            p += 2  # trailing flags
            nk = buf[p]; ks = p + 1
            p = ks + nk * 25
            u = r2u.get(rid)
            if u is None:
                continue
            slots = {}
            for i in range(nk):
                off = ks + i * 25
                if struct.unpack_from("<i", buf, off + 16)[0] != 0 or buf[off + 24] != 0:
                    continue  # Skip competition-specific alternate kits (e.g. UCL 1301394)
                part = buf[off + 15]
                if part not in (1, 2, 3):
                    continue
                slot_i = buf[off + 11]
                outf   = buf[off + 12]
                if slot_i not in (0, 1, 2) or outf not in (0, 1):
                    continue
                c1, c2, c3, c4, c5 = struct.unpack_from("<HHHHH", buf, off)
                sty14 = buf[off + 10]
                key = (outf, slot_i, part)
                if key not in slots:
                    slots[key] = (c1, c2, c3, c4, c5, sty14)

            def _build_entry(outf, slot_i):
                sh = slots.get((outf, slot_i, 1))
                ic = slots.get((outf, slot_i, 2))
                tx = slots.get((outf, slot_i, 3))
                if sh is None and ic is None and tx is None:
                    return None
                sty_raw = sh[5] if sh is not None else 1
                sty06 = sty_raw if 0 <= sty_raw <= 33 else FM24_STYLE_OVER33.get(sty_raw, 1)
                is_pat = (sh is not None) and (sty06 not in PLAIN_STYLES) and (conv.rgb555_dist(sh[0], sh[1]) >= 65.0)
                if is_pat:
                    fg, bg, ol = sh[0], sh[1], sh[2]
                elif tx is not None and conv.rgb555_dist(tx[0], tx[1]) >= 45.0:
                    fg, bg, ol = tx[0], tx[1], tx[2]
                elif ic is not None and conv.rgb555_dist(ic[0], ic[1]) >= 45.0:
                    fg, bg, ol = ic[0], ic[1], ic[2]
                elif sh is not None:
                    bg = sh[1]
                    if conv.rgb555_dist(sh[3], bg) >= 45.0:
                        fg = sh[3]
                    elif conv.rgb555_dist(sh[0], bg) >= 45.0:
                        fg = sh[0]
                    else:
                        fg = 0x7FFF if conv.rgb555_luma(bg) < 130.0 else 0x0000
                    ol = sh[2]
                else:
                    src = tx or ic
                    fg, bg, ol = src[0], src[1], src[2]
                return ensure_kit_contrast((fg, bg, ol, sty06))

            outf_cols = [e for e in (_build_entry(1, sl) for sl in (0, 1, 2)) if e is not None]
            gk_cols = []
            for sl in (0, 1, 2):
                e = _build_entry(0, sl)
                if e is not None:
                    gk_cols.append((e[0], e[1], e[2], e[3], sl, 0, 0))
            if outf_cols or gk_cols:
                out[u] = (outf_cols, gk_cols)
        assert p == len(buf), f"FM14 table_extra EOF mismatch {p} != {len(buf)}"
        return out

    cl_kits  = _parse_fm14_kits(fmf_cli.extract("client_db/table_extra_3.dat"), cl_r2u, True)
    nat_kits = _parse_fm14_kits(fmf_cli.extract("client_db/table_extra_9.dat"), nat_r2u, False)
    cl_rep   = {cu: info["rep"] for cu, info in srv14["teams_by_club"].items() if info["rep"] > 0}
    return cl_kits, nat_kits, cl_rep


def load_source_fm24_27(src_dir, fmf_start):
    fmf_cli = conv.FmfV8(os.path.join(src_dir, "client_db.dat"), fmf_start=fmf_start)
    fmf_srv = conv.FmfV8(os.path.join(src_dir, "server_db.dat"), fmf_start=fmf_start)
    _, cl_r2u  = conv.slice_fm24_var_table(fmf_srv.extract("server_db/table_3.dat"))
    _, nat_r2u = conv.slice_fm24_var_table(fmf_srv.extract("server_db/table_9.dat"))
    t24 = fmf_srv.extract("server_db/table_24.dat")
    tm_sl, _ = conv.slice_fm24_var_table(t24)

    cl_kits  = conv.extract_fm24_club_colours(fmf_cli.extract("client_db/table_extra_3.dat"), cl_r2u)
    nat_kits = extract_fm24_27_nation_colours(fmf_cli.extract("client_db/table_extra_9.dat"), nat_r2u)
    cl_rep = {}
    for s, e, _, tu in tm_sl:
        rec = t24[s:e]
        if rec[0] == 10 and len(rec) >= 32 and tu not in cl_rep:
            cl_rep[tu] = struct.unpack_from("<h", rec, 3)[0]
    return cl_kits, nat_kits, cl_rep


def resolve_native_club_uid(uid, remap_2627_rev=None):
    """Map FM06 club UID (including 1800M / 1900M / 1950M bands) back to native FM24/FM27 UID."""
    if remap_2627_rev and uid in remap_2627_rev:
        return remap_2627_rev[uid]
    if 1_800_000_000 <= uid < 1_900_000_000:
        return uid - 1_800_000_000
    if 1_900_000_000 <= uid < 1_950_000_000:
        return uid + 100_000_000
    return uid


def sync_one_db(era_label, db_dir, src_cl_kits, src_nat_kits, src_cl_rep,
                apply_writes=False, mirror_dir=None, use_remap=False):
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    lng_path = os.path.join(db_dir, "lang_db.dat")

    remap_rev = {}
    if use_remap:
        rj = os.path.join(db_dir, "uid_remap_2627.json")
        if os.path.exists(rj):
            raw_rm = json.load(open(rj, encoding="utf-8"))
            if isinstance(raw_rm, dict):
                # Support {orig: remapped} or {"club": {...}}
                sub = raw_rm.get("club", raw_rm)
                if isinstance(sub, dict):
                    for k, v in sub.items():
                        try:
                            remap_rev[int(v)] = int(k)
                        except (ValueError, TypeError):
                            pass

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()
    rs = conv.Reader(srv_raw); rs.raw(9); conv.skip_fm06_db_header(rs, True)
    srv_hdr = srv_raw[:rs.p]
    rc = conv.Reader(cli_raw); rc.raw(9); conv.skip_fm06_db_header(rc, False)
    cli_hdr = cli_raw[:rc.p]

    srv_tbls = {}
    cli_tbls = {}
    for nm, fn in SHARED_SPEC:
        srv_tbls[nm] = conv.read_fm06_table_raw(rs, fn, True)
        cli_tbls[nm] = conv.read_fm06_table_raw(rc, fn, False)
    srv_teams = conv.read_fm06_table_raw(rs, conv.parse_fm06_team_base, True, poly=True)
    srv_tail = srv_raw[rs.p:]
    cli_tail = cli_raw[rc.p:]

    # Load English names for reporting
    lng_raw = open(lng_path, "rb").read()
    en_off = next(struct.unpack_from("<ii", lng_raw, 10 + i * 8)[1] + 9
                  for i in range(lng_raw[9]) if struct.unpack_from("<ii", lng_raw, 10 + i * 8)[0] == 8)
    en_blk, _ = conv.parse_fm06_lang_block(lng_raw, en_off)
    club_nm = {r[0]: r[1][0] for r in en_blk["club"]}
    nat_nm  = {r[0]: r[1][0] for r in en_blk["nation"]}
    comp_nm = {r[0]: r[1][0] for r in en_blk["comp"]}

    nat_r2u  = {r[0]: r[1] for r in srv_tbls["nation"]}
    club_r2u = {r[0]: r[1] for r in srv_tbls["club"]}
    comp_r2u = {r[0]: r[1] for r in srv_tbls["comp"]}

    # Track club nation & senior team rid
    club_nat_u = {}
    club_first_tr = {}
    for rid, uid, _, rawb in srv_tbls["club"]:
        nr, tms = conv.extract_fm06_club_teams(rawb)
        club_nat_u[uid] = nat_r2u.get(nr, -1)
        if tms:
            club_first_tr[rid] = tms[0]

    # 1. Sync Club Kits (Outfield in BOTH server & client, GK in server)
    stats = {
        "era": era_label,
        "clubs_total": len(srv_tbls["club"]),
        "clubs_matched_kits": 0,
        "clubs_outf_updated": 0,
        "clubs_gk_updated": 0,
        "clubs_contrast_fixed": 0,
        "nations_total": len(srv_tbls["nation"]),
        "nations_matched_kits": 0,
        "nations_outf_updated": 0,
        "nations_gk_updated": 0,
        "reps_active_checked": 0,
        "reps_active_matched": 0,
        "reps_updated_total": 0,
        "reps_updated_top10": 0,
        "reps_updated_small": 0,
        "reps_updated_d500_small": 0,
        "kit_examples": [],
        "rep_examples_small": [],
        "rep_by_nat": collections.Counter(),
    }

    # Famous showcase UIDs so examples are super readable
    showcase_uids = {602, 630, 676, 680, 679, 728, 1708, 1736, 1114, 1135, 868, 915, 1653, 1946, 1951, 1482, 1300}
    kit_ex_famous = []
    kit_ex_other  = []

    new_srv_clubs = []
    new_cli_clubs = []
    for idx, (srec, crec) in enumerate(zip(srv_tbls["club"], cli_tbls["club"])):
        rid, uid, flg, sraw = srec
        _, _, _, craw = crec
        suid = resolve_native_club_uid(uid, remap_rev) if use_remap else uid
        _, _, cur_o, _, _, cur_g = locate_tc_kit_spans(sraw, True, True)

        target_o = None
        target_g = None
        if suid in src_cl_kits:
            stats["clubs_matched_kits"] += 1
            so, sg = src_cl_kits[suid]
            if so:
                target_o = [ensure_kit_contrast(k) for k in so[:3]]
            if sg is not None and len(sg) > 0:
                target_g = [(k[0] & 0x7FFF, k[1] & 0x7FFF, k[2] & 0x7FFF,
                             k[3] if 0 <= k[3] <= 33 else FM24_STYLE_OVER33.get(k[3], 1),
                             k[4], k[5], k[6]) for k in sg[:3]]
        elif cur_o and conv.rgb555_dist(cur_o[0][0], cur_o[0][1]) < 40.0:
            # Fix contrast even on unmatched clubs!
            target_o = [ensure_kit_contrast(cur_o[0])] + list(cur_o[1:])
            stats["clubs_contrast_fixed"] += 1

        if target_o is not None and target_o != cur_o:
            stats["clubs_outf_updated"] += 1
            if cur_o and conv.rgb555_dist(cur_o[0][0], cur_o[0][1]) < 40.0:
                stats["clubs_contrast_fixed"] += 1
            # Pick the first slot (Home=0, Away=1, Third=2) that visibly changed for clear Before->After reporting
            slot_lbls = ("Home", "Away", "Third")
            ch_slot = 0
            for si in range(min(len(cur_o), len(target_o))):
                if cur_o[si] != target_o[si]:
                    ch_slot = si
                    break
            else:
                if len(cur_o) != len(target_o):
                    ch_slot = min(len(cur_o), len(target_o))
            ex = {
                "uid": uid, "name": club_nm.get(uid, f"club_{uid}"),
                "nation": nat_nm.get(club_nat_u.get(uid, -1), "?"),
                "slot": slot_lbls[ch_slot] if ch_slot < 3 else f"Kit{ch_slot}",
                "before": fmt_kit(cur_o[ch_slot]) if ch_slot < len(cur_o) else "(none)",
                "after": fmt_kit(target_o[ch_slot]) if ch_slot < len(target_o) else "(none)",
                "n_before": len(cur_o), "n_after": len(target_o),
            }
            if uid in showcase_uids and len(kit_ex_famous) < 16:
                kit_ex_famous.append(ex)
            elif len(kit_ex_other) < 16 and cur_o:
                kit_ex_other.append(ex)

        if target_g is not None and target_g != cur_g:
            stats["clubs_gk_updated"] += 1

        sraw2, _ = patch_tc_raw(sraw, True, True, target_o, target_g)
        craw2, _ = patch_tc_raw(craw, False, True, target_o, None)
        new_srv_clubs.append((rid, uid, flg, sraw2))
        new_cli_clubs.append((crec[0], crec[1], crec[2], craw2))

    srv_tbls["club"] = new_srv_clubs
    cli_tbls["club"] = new_cli_clubs
    stats["kit_examples"] = (kit_ex_famous + kit_ex_other)[:12]

    # 2. Sync Nation Kits (Outfield in BOTH server & client, GK in server)
    new_srv_nats = []
    new_cli_nats = []
    for srec, crec in zip(srv_tbls["nation"], cli_tbls["nation"]):
        rid, uid, flg, sraw = srec
        _, _, _, craw = crec
        _, _, cur_o, _, _, cur_g = locate_tc_kit_spans(sraw, True, False)
        target_o = None
        target_g = None
        if uid in src_nat_kits:
            stats["nations_matched_kits"] += 1
            so, sg = src_nat_kits[uid]
            if so:
                target_o = [ensure_kit_contrast(k) for k in so[:3]]
            if sg is not None and len(sg) > 0:
                target_g = [(k[0] & 0x7FFF, k[1] & 0x7FFF, k[2] & 0x7FFF,
                             k[3] if 0 <= k[3] <= 33 else FM24_STYLE_OVER33.get(k[3], 1),
                             k[4], k[5], k[6]) for k in sg[:3]]
        elif cur_o and conv.rgb555_dist(cur_o[0][0], cur_o[0][1]) < 40.0:
            target_o = [ensure_kit_contrast(cur_o[0])] + list(cur_o[1:])
        if target_o is not None and target_o != cur_o:
            stats["nations_outf_updated"] += 1
        if target_g is not None and target_g != cur_g:
            stats["nations_gk_updated"] += 1
        sraw2, _ = patch_tc_raw(sraw, True, False, target_o, target_g)
        craw2, _ = patch_tc_raw(craw, False, False, target_o, None)
        new_srv_nats.append((rid, uid, flg, sraw2))
        new_cli_nats.append((crec[0], crec[1], crec[2], craw2))
    srv_tbls["nation"] = new_srv_nats
    cli_tbls["nation"] = new_cli_nats

    # 3. Sync Senior Club Reputations across ALL 230 nations (active clubs: nation != -1!)
    rep_small_rows = []
    new_srv_teams = []
    for trec in srv_teams:
        trid, tuid, tag, rawb = trec
        if tag == 10:
            _, rep, dr, _, _, _, own = conv.extract_fm06_team_fields(rawb)
            if club_first_tr.get(own) == trid:
                cu = club_r2u[own]
                nu = club_nat_u.get(cu, -1)
                if nu != -1:
                    stats["reps_active_checked"] += 1
                    suid = resolve_native_club_uid(cu, remap_rev) if use_remap else cu
                    if suid in src_cl_rep:
                        stats["reps_active_matched"] += 1
                        sr = src_cl_rep[suid]
                        if sr > 0:
                            sr_clamped = max(1, min(10000, sr))
                            if rep != sr_clamped:
                                ba = bytearray(rawb)
                                struct.pack_into("<h", ba, 3, sr_clamped)
                                rawb = bytes(ba)
                                stats["reps_updated_total"] += 1
                                delta = abs(sr_clamped - rep)
                                if nu in TOP10_NATS:
                                    stats["reps_updated_top10"] += 1
                                else:
                                    stats["reps_updated_small"] += 1
                                    if delta >= 500:
                                        stats["reps_updated_d500_small"] += 1
                                    rep_small_rows.append((
                                        delta, cu, club_nm.get(cu, f"club_{cu}"),
                                        nat_nm.get(nu, f"nat_{nu}"),
                                        comp_nm.get(comp_r2u.get(dr, -1), "none"),
                                        rep, sr_clamped,
                                    ))
                                stats["rep_by_nat"][nat_nm.get(nu, f"nat_{nu}")] += 1
        new_srv_teams.append((trid, tuid, tag, rawb))
    srv_teams = new_srv_teams
    rep_small_rows.sort(reverse=True)
    stats["rep_examples_small"] = [
        {"uid": x[1], "name": x[2], "nation": x[3], "div": x[4], "before": x[5], "after": x[6]}
        for x in rep_small_rows[:20]
    ]
    stats["rep_top_nations"] = stats["rep_by_nat"].most_common(15)
    del stats["rep_by_nat"]

    # Post-patch sanity audit (in memory before writing!)
    srv_cli_mis = bad_sty = bad_gk = low_ctr_h = 0
    for srec, crec in zip(srv_tbls["club"], cli_tbls["club"]):
        _, _, so, _, _, sg = locate_tc_kit_spans(srec[3], True, True)
        _, _, co, _, _, _  = locate_tc_kit_spans(crec[3], False, True)
        if so != co: srv_cli_mis += 1
        if any(k[3] > 33 for k in so): bad_sty += 1
        if any(k[3] > 33 for k in sg): bad_gk += 1
        if so and conv.rgb555_dist(so[0][0], so[0][1]) < 40.0: low_ctr_h += 1
    for srec, crec in zip(srv_tbls["nation"], cli_tbls["nation"]):
        _, _, so, _, _, sg = locate_tc_kit_spans(srec[3], True, False)
        _, _, co, _, _, _  = locate_tc_kit_spans(crec[3], False, False)
        if so != co: srv_cli_mis += 1
        if any(k[3] > 33 for k in so): bad_sty += 1
        if any(k[3] > 33 for k in sg): bad_gk += 1
        if so and conv.rgb555_dist(so[0][0], so[0][1]) < 40.0: low_ctr_h += 1
    stats["post_check"] = {
        "srv_cli_mismatch": srv_cli_mis,
        "bad_sty": bad_sty,
        "bad_gk": bad_gk,
        "low_ctr_home": low_ctr_h,
    }
    assert srv_cli_mis == 0 and bad_sty == 0 and bad_gk == 0 and low_ctr_h == 0, f"Post-check failed: {stats['post_check']}"

    if apply_writes:
        # Serialize client_db.dat & server_db.dat atomically
        cli_out = bytearray(cli_hdr)
        for nm, _ in SHARED_SPEC:
            tbl = cli_tbls[nm]
            cli_out.extend(struct.pack("<i", len(tbl)))
            for rec in tbl:
                cli_out.extend(rec[3])
        cli_out.extend(cli_tail)

        srv_out = bytearray(srv_hdr)
        for nm, _ in SHARED_SPEC:
            tbl = srv_tbls[nm]
            srv_out.extend(struct.pack("<i", len(tbl)))
            for rec in tbl:
                srv_out.extend(rec[3])
        srv_out.extend(struct.pack("<i", len(srv_teams)))
        for rec in srv_teams:
            srv_out.extend(rec[3])
        srv_out.extend(srv_tail)

        for dst_dir in ([db_dir] + ([mirror_dir] if mirror_dir else [])):
            tmp_c = os.path.join(dst_dir, "client_db.dat.tmp")
            tmp_s = os.path.join(dst_dir, "server_db.dat.tmp")
            open(tmp_c, "wb").write(cli_out)
            open(tmp_s, "wb").write(srv_out)
            os.replace(tmp_c, os.path.join(dst_dir, "client_db.dat"))
            os.replace(tmp_s, os.path.join(dst_dir, "server_db.dat"))
        stats["written"] = True
        stats["srv_bytes"] = len(srv_out)
        stats["cli_bytes"] = len(cli_out)
    else:
        stats["written"] = False
    return stats


def main():
    ap = argparse.ArgumentParser(description="Clean-room multi-era kit/colour & club reputation syncer")
    ap.add_argument("--apply", action="store_true", help="Write updated server_db.dat and client_db.dat")
    ap.add_argument("--music-dir", required=True, help="Path to Music FM2006sg game folder")
    ap.add_argument("--downloads-dir", default="", help="Path to Downloads FM2006sg game folder (mirrors 2024/25 & 2026/27)")
    ap.add_argument("--fm06-orig", default="", help="Path to read-only stock FM 2006 DB (defaults to <music-dir>/data/db_orig_2006)")
    ap.add_argument("--fm09-dir", default="", help="Path to read-only FM 2009 db/900 directory")
    ap.add_argument("--fm14-dir", default="", help="Path to read-only FM 2014 1400/fm directory")
    ap.add_argument("--fm24-dir", default="", help="Path to read-only FM 2024 2430_fm directory")
    ap.add_argument("--fm27-dir", default="", help="Path to read-only FM 2027 2700_fm directory")
    ap.add_argument("--only-era", default="", help="Optional comma-separated era filter (e.g. '2013_14')")
    ap.add_argument("--report-json", default="", help="Optional path to save full JSON audit report")
    args = ap.parse_args()

    only_set = {x.strip() for x in args.only_era.split(",") if x.strip()} if args.only_era else set()
    need_era = lambda e: (not only_set) or (e in only_set)

    fm06_orig = args.fm06_orig or os.path.join(args.music_dir, "data", "db_orig_2006")
    print(f"=== ERA KIT & CLUB REPUTATION SYNC ({'APPLY' if args.apply else 'DRY-RUN'}) ===")
    dl = args.downloads_dir
    jobs = []
    if need_era("2005_06"):
        ck06, nk06, rep06 = load_source_fm06(fm06_orig)
        print(f"  FM06: cl_kits={len(ck06):,} nat_kits={len(nk06)} cl_rep={len(rep06):,}")
        jobs.append(("2005_06", os.path.join(args.music_dir, "data", "db_profiles", "2005_06"), ck06, nk06, rep06, None, False))
    if need_era("2008_09"):
        fm09_dir = fmsp.resolve_fm_source_db(2009, explicit_path=args.fm09_dir, require_files=("server_db.dat", "client_db.dat"))
        ck09, nk09, rep09 = load_source_fm09(fm09_dir)
        print(f"  FM09: cl_kits={len(ck09):,} nat_kits={len(nk09)} cl_rep={len(rep09):,}")
        jobs.append(("2008_09", os.path.join(args.music_dir, "data", "db_profiles", "2008_09"), ck09, nk09, rep09, None, False))
    if need_era("2013_14"):
        fm14_dir = fmsp.resolve_fm_source_db(2014, explicit_path=args.fm14_dir, require_files=("server_db.dat", "client_db.dat"))
        ck14, nk14, rep14 = load_source_fm14(fm14_dir)
        print(f"  FM14: cl_kits={len(ck14):,} nat_kits={len(nk14)} cl_rep={len(rep14):,}")
        jobs.append(("2013_14", os.path.join(args.music_dir, "data", "db_profiles", "2013_14"), ck14, nk14, rep14, None, True))
    if need_era("2024_25"):
        fm24_dir = fmsp.resolve_fm_source_db(2024, explicit_path=args.fm24_dir, require_files=("server_db.dat", "client_db.dat"))
        ck24, nk24, rep24 = load_source_fm24_27(fm24_dir, fmf_start=8)
        print(f"  FM24: cl_kits={len(ck24):,} nat_kits={len(nk24)} cl_rep={len(rep24):,}")
        jobs.append(("2024_25", os.path.join(args.music_dir, "data", "db"), ck24, nk24, rep24,
                     os.path.join(dl, "data", "db") if dl else None, True))
    if need_era("2026_27"):
        fm27_dir = fmsp.resolve_fm_source_db(2027, explicit_path=args.fm27_dir, require_files=("server_db.dat", "client_db.dat"))
        ck27, nk27, rep27 = load_source_fm24_27(fm27_dir, fmf_start=12)
        print(f"  FM27: cl_kits={len(ck27):,} nat_kits={len(nk27)} cl_rep={len(rep27):,}")
        jobs.append(("2026_27", os.path.join(args.music_dir, "data", "db_profiles", "2026_27"), ck27, nk27, rep27,
                     os.path.join(dl, "data", "db_profiles", "2026_27") if dl else None, True))

    reports = []
    for era, db_dir, sck, snk, srep, mdir, use_rm in jobs:
        st = sync_one_db(era, db_dir, sck, snk, srep, apply_writes=args.apply, mirror_dir=mdir, use_remap=use_rm)
        reports.append(st)
        print(f"\n[{era}] KITS: clubs_matched={st['clubs_matched_kits']:,}/{st['clubs_total']:,} "
              f"outf_upd={st['clubs_outf_updated']:,} gk_upd={st['clubs_gk_updated']:,} "
              f"ctr_fix={st['clubs_contrast_fixed']} | "
              f"nations_matched={st['nations_matched_kits']}/{st['nations_total']} "
              f"nat_outf_upd={st['nations_outf_updated']} nat_gk_upd={st['nations_gk_updated']} | "
              f"post={st['post_check']}")
        print(f"[{era}] REPS: active_matched={st['reps_active_matched']:,}/{st['reps_active_checked']:,} "
              f"upd_total={st['reps_updated_total']:,} (top10={st['reps_updated_top10']:,}, "
              f"small={st['reps_updated_small']:,}, d>=500_small={st['reps_updated_d500_small']:,})")
        for ex in st["kit_examples"][:8]:
            print(f"    KIT [{ex.get('slot','Home'):5s}] uid={ex['uid']:7d} {ex['name']:28s} ({ex['nation']:14s}): {ex['before']} -> {ex['after']}")
        for ex in st["rep_examples_small"][:6]:
            print(f"    REP uid={ex['uid']:7d} {ex['name']:28s} ({ex['nation']:14s}): {ex['before']} -> {ex['after']} ({ex['after']-ex['before']:+d})")

    if args.report_json:
        open(args.report_json, "w", encoding="utf-8").write(json.dumps(reports, ensure_ascii=False, indent=2))
        print(f"\nSaved full JSON report to {args.report_json}")


if __name__ == "__main__":
    main()
