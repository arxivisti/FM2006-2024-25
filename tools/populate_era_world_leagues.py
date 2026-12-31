#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
populate_era_world_leagues.py -- Clean-Room CC0 Open World League Populator (Multi-Era)
=======================================================================================
Unlocks maximum playable leagues across classic isolated profiles (2005_06, 2008_09,
2013_14) to match 2024/25 & 2026/27 Open World coverage wherever a nation historically
existed and has >= 6 valid clubs in the era DB:
  - Clones missing world_leagues_data.h competitions (D1/D2/D3/Cup) cleanly from a
    READ-ONLY reference 2024/25 DB (remapping cont_rid, nat_rid, rid, uid; preserving
    100% sorted-UID invariant and 1:1 server_db == client_db parity; 0 Cyrillic names).
  - Historical gating ONLY for genuinely non-existent leagues at start_year:
      * 2005_06: skip MNE (68002127), GIB (68002129), KOS (68002128), GER 3. Liga (<2008)
      * 2008_09: unlock MNE + GER 3. Liga (20) + 5 Regionalligas (18 each) + clean SRB/MNE split;
                 skip GIB (<2013) & KOS (<2016)
      * 2013_14: unlock MNE + GIB (10 clubs) + GER 3. Liga (20, incl. RB Leipzig) + 5 RLs + SRB/MNE split;
                 skip KOS (<2016)
  - NEVER touches 2024/25 data/db/ or 2026/27 (already 154/154 non-stock = 206 total!).
  - NEVER steals clubs from any stock playable nation's divisions.
  - Guarantees valid stadium_rid >= 0 for every club placed into an Open World league.
"""

import argparse
import collections
import os
import re
import struct
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import build_db_2005_06 as b05
import build_db_2008_09 as b08

UID_SRB       = 802
UID_MNE       = 68002127
UID_KOS       = 68002128
UID_GIB       = 68002129
UID_RB_LEIPZIG = 91013388

GER_BL        = 22
GER_2BL       = 23
GER_3LIGA     = 1970000031
GER_RL_NORD   = 26
GER_RL_SW     = 27
GER_RL_NO     = 1970000032
GER_RL_W      = 1970000033
GER_RL_BY     = 1970000034

SRB_SUPER     = 132321
SRB_PRVA      = 5776050
SRB_LOWER     = 132323
SRB_MNE2      = 5745020
SRB_MNE3      = 5754888
SRB_D3_GROUPS = (5770142, 5770143, 5754884, 5754885)

# Verified canonical Montenegrin club UIDs in stock FM 2006 DB (mirrors era_timeline_rules.h!)
CANONICAL_MNE_CLUBS = {
    132444, 132445, 132447, 132450, 132451, 132452, 132453, 132456, 132461,
    132463, 132465, 132469, 132476, 132480, 132482, 132484, 132490, 132492,
    5741008, 5741010, 5741012, 5741013, 5741014, 5741015, 5741016, 5741017,
    5741018, 5741019, 5741020, 5741021, 5741022, 5741023, 5741024, 5741025,
    5741026, 5741027, 5741028, 5741029, 5741030, 5741031, 5741032, 5741033,
    5741034, 5741035, 5741036, 5741037, 5741038, 5741039, 5741040, 5741041,
    5741042, 5741043, 5741044, 5741045, 5741046, 5741047, 5741048, 5741049,
    5741050, 5741051, 5741052, 5741053, 5741054, 5741055, 5741056, 5741057,
}

SHARED_SPEC = [
    ("award", ing._skip_award), ("city", ing._skip_city), ("club", ing._skip_club),
    ("comp", ing._skip_comp), ("continent", ing._skip_continent), ("currency", ing._skip_currency),
    ("injury", ing._skip_injury), ("media", ing._skip_media), ("language", ing._skip_lang),
    ("nation", ing._skip_nation), ("first_name", ing._skip_pname), ("second_name", ing._skip_pname),
    ("common_name", ing._skip_pname), ("region", ing._skip_region), ("sponsor", ing._skip_sponsor),
    ("stadium", ing._skip_stadium), ("stad_change", ing._skip_stad_change), ("stage_name", ing._skip_stage_name),
]


def parse_world_leagues_h(wl_path):
    txt = open(wl_path, "r", encoding="utf-8").read()
    pat = re.compile(
        r"\{\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,"
        r"\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u,\s*(\d+)u.*?\},\s*//\s*(.*)"
    )
    entries = []
    for m in pat.finditer(txt):
        g = m.groups()
        entries.append({
            "nat_uid":  int(g[0]),
            "d1_uid":   int(g[1]),
            "d2_uid":   int(g[2]),
            "d3_uid":   int(g[3]),
            "cup_uid":  int(g[4]),
            "cont_rid": int(g[5]),
            "d1_cnt":   int(g[6]),
            "d2_cnt":   int(g[7]),
            "d3_cnt":   int(g[8]),
            "cup_size": int(g[9]),
            "is_stock": int(g[15]),
            "name":     g[16].strip(),
        })
    assert len(entries) >= 200, f"Parsed only {len(entries)} entries from world_leagues_data.h"
    return entries


def load_ref_comps(ref_db_dir):
    """Load READ-ONLY reference COMP records & English comp names from 2024/25 DB."""
    srv_raw = open(os.path.join(ref_db_dir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(ref_db_dir, "client_db.dat"), "rb").read()
    lng_raw = open(os.path.join(ref_db_dir, "lang_db.dat"),   "rb").read()

    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True)
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False)
    st, ct = {}, {}
    for nm, fn in SHARED_SPEC[:10]:  # up through nation
        st[nm] = ing._read_table_raw(rs, fn, True)
        ct[nm] = ing._read_table_raw(rc, fn, False)

    cont_r2u = {r: u for r, u, _ in st["continent"]}
    nat_r2u  = {r: u for r, u, _ in st["nation"]}
    srv_c = {u: raw for _, u, raw in st["comp"]}
    cli_c = {u: raw for _, u, raw in ct["comp"]}

    # Parse English comp names from ref lang_db.dat
    n_langs = lng_raw[9]
    first_off = struct.unpack_from("<ii", lng_raw, 10)[1]
    rel_base = 9 if (first_off + 13 <= len(lng_raw) and 1000 < struct.unpack_from("<i", lng_raw, first_off + 9)[0] < 200000) else 0
    en_off = next(struct.unpack_from("<ii", lng_raw, 10 + i * 8)[1]
                  for i in range(n_langs) if struct.unpack_from("<ii", lng_raw, 10 + i * 8)[0] == 8)
    rb = ing.Reader(lng_raw, rel_base + en_off)
    for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
    for _ in range(rb.i32()):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string()
    for _ in range(rb.i32()):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.string(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.u8()): rb.string()
    for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
    for _ in range(rb.i32()):
        rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.string()
        for _ in range(rb.u8()): rb.string()
    for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
    for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8()
    for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8()
    comp_names = {}
    for _ in range(rb.i32()):
        uid = rb.i32()
        s1 = rb.string(); u1 = rb.u8()
        s2 = rb.string(); u2 = rb.u8()
        s3 = rb.string()
        comp_names[uid] = (b08.to_fm06_latin1(s1[0]), u1, b08.to_fm06_latin1(s2[0]), u2, b08.to_fm06_latin1(s3[0]))
    return srv_c, cli_c, cont_r2u, nat_r2u, comp_names


def clone_comp_rec(ref_raw, is_server, new_rid, new_uid, ref_cont_r2u, ref_nat_r2u, dst_cont_u2r, dst_nat_u2r):
    """Clone a reference COMP record cleanly remapping cont_rid, nat_rid, rid, uid (p1/s1/s2 = -1)."""
    ba = bytearray(ref_raw)
    r = ing.Reader(ref_raw, 1)
    r.raw(14)
    b73 = r.u8(); _lvl = r.u8()
    if b73 == 4:
        r.string(); r.string()
    p_refs = r.p
    orig_cont, orig_nat, _orig_p1 = struct.unpack_from("<iii", ref_raw, p_refs)
    cu = ref_cont_r2u.get(orig_cont, -1)
    nu = ref_nat_r2u.get(orig_nat, -1)
    new_cont = dst_cont_u2r.get(cu, -1) if cu >= 0 else -1
    new_nat  = dst_nat_u2r.get(nu, -1)  if nu >= 0 else -1
    struct.pack_into("<iii", ba, p_refs, new_cont, new_nat, -1)
    if is_server:
        struct.pack_into("<ii", ba, p_refs + 12, -1, -1)
    struct.pack_into("<ii", ba, len(ba) - 8, new_rid, new_uid)
    return bytes(ba)


def patch_club_nation_rid(raw_bytes, is_server, new_nat_rid):
    """Update CLUB primary nation_rid (+1) and based_nation_rid while preserving every other byte."""
    r = ing.Reader(raw_bytes)
    r.u8()  # tag
    r.i32() # orig_nat @ +1
    r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16()
    p_based = r.p
    ba = bytearray(raw_bytes)
    struct.pack_into("<i", ba, 1, new_nat_rid)
    struct.pack_into("<i", ba, p_based, new_nat_rid)
    return bytes(ba)


def append_comps_to_lang_db(lang_path, add_comp_rows):
    """Append newly added English/Latin competition rows to ALL language blocks of lang_db.dat."""
    if not add_comp_rows:
        return
    buf = open(lang_path, "rb").read()
    r = ing.Reader(buf, 0)
    hdr9 = r.raw(9)
    n_langs = r.u8()
    entries = [(r.i32(), r.i32()) for _ in range(n_langs)]
    first_off = entries[0][1]
    rel_base = 9 if (first_off + 13 <= len(buf) and 1000 < struct.unpack_from("<i", buf, first_off + 9)[0] < 200000) else 0

    new_blocks = []
    for lid, off in entries:
        rb = ing.Reader(buf, rel_base + off)
        p_blk_start = rb.p
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string()
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.string(); rb.string(); rb.u8(); rb.string(); rb.u8()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.string()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8()
        p_comp_cnt = rb.p
        cnt_c = rb.i32()
        exist_c = set()
        for _ in range(cnt_c):
            uid = rb.i32(); exist_c.add(uid)
            rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string()
        p_comp_end = rb.p
        # Advance to end of block (region, player_type, media_source)
        for _ in range(rb.i32()):
            rb.i32(); rb.string()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()):
            rb.i32(); rb.u8()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        p_blk_end = rb.p

        to_add = [row for row in add_comp_rows if row[0] not in exist_c]
        add_blob = bytearray()
        for uid, s1, u1, s2, u2, s3 in to_add:
            add_blob.extend(struct.pack("<i", uid))
            b05.w_fm06_str(add_blob, s1, 0); add_blob.append(u1 & 0xFF)
            b05.w_fm06_str(add_blob, s2, 0); add_blob.append(u2 & 0xFF)
            b05.w_fm06_str(add_blob, s3, 0)

        blk_out = bytearray(buf[p_blk_start:p_comp_cnt])
        blk_out.extend(struct.pack("<i", cnt_c + len(to_add)))
        blk_out.extend(buf[p_comp_cnt + 4 : p_comp_end])
        blk_out.extend(add_blob)
        blk_out.extend(buf[p_comp_end:p_blk_end])
        new_blocks.append((lid, bytes(blk_out)))

    dir_size = 1 + len(new_blocks) * 8
    cur_off = dir_size if rel_base == 9 else (9 + dir_size)
    out_hdr = bytearray(hdr9)
    out_hdr.append(len(new_blocks))
    payload = bytearray()
    for lid, bdata in new_blocks:
        out_hdr.extend(struct.pack("<ii", lid, cur_off))
        payload.extend(bdata)
        cur_off += len(bdata)
    tmp_p = lang_path + ".tmp"
    with open(tmp_p, "wb") as f:
        f.write(out_hdr)
        f.write(payload)
    os.replace(tmp_p, lang_path)


def populate_one_era(era_id, start_year, db_dir, wl_entries, ref_srv_c, ref_cli_c, ref_cont_r2u, ref_nat_r2u, ref_comp_names):
    t0 = time.time()
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    lng_path = os.path.join(db_dir, "lang_db.dat")

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()
    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); srv_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); cli_hdr = cli_raw[:rc.p]

    srv_tbls, cli_tbls = {}, {}
    for nm, fn in SHARED_SPEC:
        srv_tbls[nm] = [list(x) for x in ing._read_table_raw(rs, fn, True)]
        cli_tbls[nm] = [list(x) for x in ing._read_table_raw(rc, fn, False)]
    srv_team = [list(x) for x in ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)]
    srv_tail = srv_raw[rs.p:]
    cli_tail = cli_raw[rc.p:]

    cont_u2r = {u: r for r, u, _ in srv_tbls["continent"]}
    nat_u2r  = {u: r for r, u, _ in srv_tbls["nation"]}
    nat_r2u  = {r: u for r, u, _ in srv_tbls["nation"]}
    club_u2r = {u: r for r, u, _ in srv_tbls["club"]}
    club_r2u = {r: u for r, u, _ in srv_tbls["club"]}
    comp_u2r = {u: r for r, u, _ in srv_tbls["comp"]}
    comp_r2u = {r: u for r, u, _ in srv_tbls["comp"]}

    # Determine historically dormant nations at start_year
    dormant_nats = set()
    if start_year <= 2005: dormant_nats.add(UID_MNE)
    if start_year <= 2012: dormant_nats.add(UID_GIB)
    if start_year <= 2015: dormant_nats.add(UID_KOS)

    want_ger_3liga = (start_year >= 2008)
    want_srb_split = (start_year >= 2006)

    # Extract club nation & team metadata
    club_r2nat = {rid: struct.unpack_from("<i", raw, 1)[0] for rid, _, raw in srv_tbls["club"]}
    nat_default_stad = {}
    team_meta = {}
    team_types = {}
    club_to_senior = {}
    for trid, tuid, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        team_meta[trid]  = [ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r]
        team_types[trid] = ttype
        if ttag == 10 and owner_r >= 0 and ttype == 0 and owner_r not in club_to_senior:
            club_to_senior[owner_r] = trid
        elif ttag == 11 and owner_r >= 0 and ttype == 0 and stad_r >= 0:
            nat_default_stad[owner_r] = stad_r

    # Fallback valid stadium per nation (highest-rep club stadium in that nation)
    for cr, tr in club_to_senior.items():
        nr = club_r2nat.get(cr, -1)
        st_r = team_meta[tr][4]
        if nr >= 0 and st_r >= 0 and nr not in nat_default_stad:
            nat_default_stad[nr] = st_r

    # STEP A (start_year >= 2006: 2008_09 & 2013_14): Separate Montenegro clubs from SCG/SRB!
    mne_clubs_moved = 0
    srb_div_changes = 0
    if want_srb_split and UID_MNE in nat_u2r and UID_SRB in nat_u2r:
        mne_nr = nat_u2r[UID_MNE]
        srb_nr = nat_u2r[UID_SRB]
        mne2_cr = comp_u2r.get(SRB_MNE2, -1)
        mne3_cr = comp_u2r.get(SRB_MNE3, -1)
        # Reassign every canonical Montenegrin club (or club in 5745020/5754888) to nation MNE (68002127)!
        for cr, (_, cu, sraw) in enumerate(srv_tbls["club"]):
            tr = club_to_senior.get(cr, -1)
            cur_dr = team_meta[tr][2] if tr >= 0 else -1
            if club_r2nat.get(cr, -1) == srb_nr and (cu in CANONICAL_MNE_CLUBS or cur_dr in (mne2_cr, mne3_cr)):
                srv_tbls["club"][cr][2] = patch_club_nation_rid(sraw, True, mne_nr)
                cli_tbls["club"][cr][2] = patch_club_nation_rid(cli_tbls["club"][cr][2], False, mne_nr)
                club_r2nat[cr] = mne_nr
                if tr >= 0:
                    team_meta[tr][2] = -1  # clear old SCG div -> populated into 1970000029/62002147 below!
                mne_clubs_moved += 1

        # Rebuild clean independent Serbian pyramid matching serbia_pyramid.h EXACTLY:
        #   SuperLiga (132321)=16, Prva Liga (5776050)=16, 4x Srpska Liga=16 each, Lower (132323)=rest (>=80),
        #   5745020=0, 5754888=0 (triggers srb_detect() automatically!)
        srb_all_trs = [tr for cr, tr in club_to_senior.items() if club_r2nat.get(cr, -1) == srb_nr]
        srb_all_trs.sort(key=lambda tr: (-team_meta[tr][1], tr))
        srb_super_r = comp_u2r[SRB_SUPER]
        srb_prva_r  = comp_u2r[SRB_PRVA]
        srb_low_r   = comp_u2r[SRB_LOWER]
        srb_d3_rs   = [comp_u2r[u] for u in SRB_D3_GROUPS]
        srb_pyramid_set = {srb_super_r, srb_prva_r, srb_low_r, mne2_cr, mne3_cr} | set(srb_d3_rs)

        # Keep existing SuperLiga Serbian clubs first (up to 16), then fill from Prva/highest rep
        cur_sup = [tr for tr in srb_all_trs if team_meta[tr][2] == srb_super_r]
        cur_prv = [tr for tr in srb_all_trs if team_meta[tr][2] == srb_prva_r]
        cur_d3  = {dr: [tr for tr in srb_all_trs if team_meta[tr][2] == dr] for dr in srb_d3_rs}

        placed_srb = set()
        sup_16 = (cur_sup + [t for t in cur_prv if t not in cur_sup] + srb_all_trs)
        sup_16 = list(dict.fromkeys(sup_16))[:16]
        placed_srb.update(sup_16)

        prv_16 = [t for t in cur_prv if t not in placed_srb]
        for t in srb_all_trs:
            if len(prv_16) >= 16: break
            if t not in placed_srb: prv_16.append(t)
        prv_16 = prv_16[:16]
        placed_srb.update(prv_16)

        d3_assign = {}
        for dr in srb_d3_rs:
            grp = [t for t in cur_d3[dr] if t not in placed_srb][:16]
            placed_srb.update(grp)
            d3_assign[dr] = grp
        for dr in srb_d3_rs:
            for t in srb_all_trs:
                if len(d3_assign[dr]) >= 16: break
                if t not in placed_srb:
                    d3_assign[dr].append(t)
                    placed_srb.add(t)

        # Clear ANY stray clubs left in SuperLiga/Prva/Srpska/MNE2/MNE3 outside placed_srb
        # (prevents non-SRB/Montenegrin/reserve teams from pushing 5754885 to 17 and deactivating Serbia 802!)
        srb_active_divs = {srb_super_r, srb_prva_r, mne2_cr, mne3_cr} | set(srb_d3_rs)
        for tr, meta in team_meta.items():
            if meta[0] == 10 and meta[2] in srb_active_divs and tr not in placed_srb:
                own_c = meta[6]
                meta[2] = srb_low_r if club_r2nat.get(own_c, -1) == srb_nr else -1

        def _set_srb_div(trs, dst_dr):
            nonlocal srb_div_changes
            for t in trs:
                if team_meta[t][2] != dst_dr:
                    team_meta[t][2] = dst_dr
                    srb_div_changes += 1

        _set_srb_div(sup_16, srb_super_r)
        _set_srb_div(prv_16, srb_prva_r)
        for dr, grp in d3_assign.items():
            _set_srb_div(grp, dr)
        rest_srb = [t for t in srb_all_trs if t not in placed_srb and (team_meta[t][2] < 0 or team_meta[t][2] in srb_pyramid_set)]
        _set_srb_div(rest_srb, srb_low_r)

    # Identify all currently active stock-nation division rids (NEVER steal clubs from stock nations!)
    stock_nats = {e["nat_uid"] for e in wl_entries if e["is_stock"] == 1}
    stock_div_rids = set()
    for crid, cuid, raw in srv_tbls["comp"]:
        r_c = ing.Reader(raw, 1); r_c.raw(14)
        b73 = r_c.u8(); _lvl = r_c.u8()
        if b73 == 4: r_c.string(); r_c.string()
        _cont = r_c.i32(); nr_c = r_c.i32()
        if nat_r2u.get(nr_c, -1) in stock_nats:
            stock_div_rids.add(crid)

    # STEP B: Determine which competitions to clone & append (strictly sorted UID > max existing!)
    needed_comp_uids = set()
    if want_ger_3liga:
        for u in (GER_3LIGA, GER_RL_NO, GER_RL_W, GER_RL_BY):
            if u not in comp_u2r and u in ref_srv_c:
                needed_comp_uids.add(u)

    # Pre-scan non-stock nations to see which ones have >= 6 valid clubs
    nonstock_club_pools = {}
    for e in wl_entries:
        if e["is_stock"] != 0 or e["d1_uid"] == 0:
            continue
        nu = e["nat_uid"]
        if nu in dormant_nats or nu not in nat_u2r:
            continue
        nr = nat_u2r[nu]
        pool = []
        for cr, tr in club_to_senior.items():
            if club_r2nat.get(cr, -1) != nr:
                continue
            cur_dr = team_meta[tr][2]
            if cur_dr in stock_div_rids:
                continue
            pool.append(tr)
        pool.sort(key=lambda tr: (-team_meta[tr][1], tr))
        if len(pool) >= 6:
            nonstock_club_pools[nu] = pool
            for u in (e["d1_uid"], e["d2_uid"], e["d3_uid"], e["cup_uid"]):
                if u > 0 and u not in comp_u2r and u in ref_srv_c:
                    needed_comp_uids.add(u)

    # Append needed competitions strictly sorted ascending by UID (0 rid shift, 100% sorted=True!)
    max_existing_cu = srv_tbls["comp"][-1][1]
    added_lang_comps = []
    for cu in sorted(needed_comp_uids):
        assert cu > max_existing_cu, f"Cannot append unsorted comp UID {cu} <= {max_existing_cu}"
        new_cr = len(srv_tbls["comp"])
        s_rec = clone_comp_rec(ref_srv_c[cu], True,  new_cr, cu, ref_cont_r2u, ref_nat_r2u, cont_u2r, nat_u2r)
        c_rec = clone_comp_rec(ref_cli_c[cu], False, new_cr, cu, ref_cont_r2u, ref_nat_r2u, cont_u2r, nat_u2r)
        srv_tbls["comp"].append([new_cr, cu, s_rec])
        cli_tbls["comp"].append([new_cr, cu, c_rec])
        comp_u2r[cu] = new_cr
        comp_r2u[new_cr] = cu
        max_existing_cu = cu
        nm_t = ref_comp_names.get(cu, (f"Competition {cu}", 0, f"Comp {cu}", 0, "CMP"))
        added_lang_comps.append((cu, nm_t[0], nm_t[1], nm_t[2], nm_t[3], nm_t[4]))

    # STEP C (start_year >= 2008: 2008_09 & 2013_14): Populate German 3. Liga (20) + 5 Regionalligas (18 each)!
    ger_3l_populated = False
    if want_ger_3liga and all(u in comp_u2r for u in (GER_BL, GER_2BL, GER_3LIGA, GER_RL_NORD, GER_RL_SW, GER_RL_NO, GER_RL_W, GER_RL_BY)):
        # Bump stock RL Nord (26) and RL Sued (27) level byte (+16) from 2 -> 3 in BOTH server & client!
        for rl_u in (GER_RL_NORD, GER_RL_SW):
            rl_r = comp_u2r[rl_u]
            ba_s = bytearray(srv_tbls["comp"][rl_r][2]); ba_s[16] = 3; srv_tbls["comp"][rl_r][2] = bytes(ba_s)
            ba_c = bytearray(cli_tbls["comp"][rl_r][2]); ba_c[16] = 3; cli_tbls["comp"][rl_r][2] = bytes(ba_c)

        ger_nr  = nat_u2r[771]
        bl_r    = comp_u2r[GER_BL]
        bl2_r   = comp_u2r[GER_2BL]
        l3_r    = comp_u2r[GER_3LIGA]
        rl_rids = [comp_u2r[u] for u in (GER_RL_NORD, GER_RL_NO, GER_RL_W, GER_RL_SW, GER_RL_BY)]
        # Gather all German Senior + II teams NOT in BL (22) or 2.BL (23)
        ger_pool = []
        rbl_tr = club_to_senior.get(club_u2r.get(UID_RB_LEIPZIG, -1), -1)
        for tr, meta in team_meta.items():
            if meta[0] != 10: continue
            tt = team_types.get(tr, 0)
            if tt not in (0, 1): continue
            own_cr = meta[6]
            if club_r2nat.get(own_cr, -1) != ger_nr: continue
            if meta[2] in (bl_r, bl2_r): continue
            # Prioritize existing RL/3.Liga teams first, then rep!
            in_rl = 1 if meta[2] in (l3_r, rl_rids[0], rl_rids[3]) else 0
            is_rbl = 1 if tr == rbl_tr else 0
            ger_pool.append((is_rbl, in_rl, meta[1], -tt, -tr, tr))
        ger_pool.sort(reverse=True)
        chosen_ger = [x[5] for x in ger_pool]
        assert len(chosen_ger) >= 110, f"Too few German clubs for 3.Liga+5RL: {len(chosen_ger)}"

        # Top 20 -> 3. Liga (1970000031), next 90 -> 5 Regionalligas (18 each!)
        for tr in chosen_ger[:20]:
            team_meta[tr][2] = l3_r
        for idx_g, tr in enumerate(chosen_ger[20:110]):
            team_meta[tr][2] = rl_rids[idx_g % 5]
        # Clear any leftover team still pointing at old RL Nord/SW beyond the 110
        kept_ger = set(chosen_ger[:110])
        for tr, meta in team_meta.items():
            if meta[0] == 10 and meta[2] in (l3_r, rl_rids[0], rl_rids[3]) and tr not in kept_ger:
                meta[2] = -1
        ger_3l_populated = True

    # STEP D: Populate ALL unlocked non-stock Open World nations (D1 + D2 + D3 where clubs permit!)
    d1_unlocked = d2_unlocked = d3_unlocked = clubs_assigned = stad_fixed = 0
    unlocked_by_cont = collections.Counter()

    for e in wl_entries:
        if e["is_stock"] != 0 or e["d1_uid"] == 0:
            continue
        nu = e["nat_uid"]
        if nu not in nonstock_club_pools:
            continue
        d1_r = comp_u2r.get(e["d1_uid"], -1)
        if d1_r < 0:
            continue
        d2_r = comp_u2r.get(e["d2_uid"], -1) if e["d2_uid"] > 0 else -1
        d3_r = comp_u2r.get(e["d3_uid"], -1) if e["d3_uid"] > 0 else -1

        pool = nonstock_club_pools[nu]
        n_tot = len(pool)
        # Keep clubs already in d1_r at front of pool, then highest rep
        pool.sort(key=lambda tr: (0 if team_meta[tr][2] == d1_r else (1 if team_meta[tr][2] == d2_r else 2), -team_meta[tr][1], tr))

        # Size D1 / D2 / D3 cleanly (min 6 per active tier, never leaving empty tiers!)
        t1 = min(e["d1_cnt"], n_tot)
        if t1 < 6: t1 = min(6, n_tot)
        rem1 = n_tot - t1
        t2 = min(e["d2_cnt"], rem1) if (d2_r >= 0 and e["d2_cnt"] >= 6 and rem1 >= 6) else 0
        rem2 = rem1 - t2
        t3 = min(e["d3_cnt"], rem2) if (t2 >= 6 and d3_r >= 0 and e["d3_cnt"] >= 6 and rem2 >= 6) else 0

        # Clear any stray clubs currently pointing to d1_r/d2_r/d3_r before exact assignment
        tier_set = {x for x in (d1_r, d2_r, d3_r) if x >= 0}
        for tr in pool:
            if team_meta[tr][2] in tier_set:
                team_meta[tr][2] = -1

        nr = nat_u2r[nu]
        fb_stad = nat_default_stad.get(nr, 0)

        def _assign_tier(sub_trs, dr_v):
            nonlocal clubs_assigned, stad_fixed
            for tr in sub_trs:
                team_meta[tr][2] = dr_v
                if team_meta[tr][4] < 0 and fb_stad >= 0:
                    team_meta[tr][4] = fb_stad
                    stad_fixed += 1
                clubs_assigned += 1

        _assign_tier(pool[:t1], d1_r)
        d1_unlocked += 1
        unlocked_by_cont[e["cont_rid"]] += 1
        if t2 >= 6:
            _assign_tier(pool[t1 : t1 + t2], d2_r)
            d2_unlocked += 1
        if t3 >= 6:
            _assign_tier(pool[t1 + t2 : t1 + t2 + t3], d3_r)
            d3_unlocked += 1

    # Rewrite updated TEAM_BASE records cleanly
    for i, rec in enumerate(srv_team):
        trid, tuid, rawb = rec
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = team_meta[trid]
        if ttag == 10:
            orig_meta = b08.extract_fm06_team_fields(rawb)
            if div_r != orig_meta[2] or stad_r != orig_meta[4]:
                srv_team[i][2] = b08.rewrite_fm06_team_base(
                    rawb, div_rid=div_r, last_div_rid=div_r if div_r >= 0 else orig_meta[3],
                    stadium_rid=stad_r
                )

    # Verify strict sorted UID invariant & srv==cli parity BEFORE writing!
    assert len(srv_tbls["comp"]) == len(cli_tbls["comp"])
    comp_uids = [x[1] for x in srv_tbls["comp"]]
    assert all(comp_uids[i] < comp_uids[i + 1] for i in range(len(comp_uids) - 1)), "comp table not strictly sorted!"

    srv_out = bytearray(srv_hdr)
    for nm, _ in SHARED_SPEC:
        tbl = srv_tbls[nm]
        srv_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(srv_team)))
    for _, _, raw in srv_team:
        srv_out.extend(raw)
    srv_out.extend(srv_tail)

    cli_out = bytearray(cli_hdr)
    for nm, _ in SHARED_SPEC:
        tbl = cli_tbls[nm]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            cli_out.extend(raw)
    cli_out.extend(cli_tail)

    tmp_s = srv_path + ".tmp"
    tmp_c = cli_path + ".tmp"
    open(tmp_s, "wb").write(srv_out)
    open(tmp_c, "wb").write(cli_out)
    os.replace(tmp_s, srv_path)
    os.replace(tmp_c, cli_path)
    append_comps_to_lang_db(lng_path, added_lang_comps)

    cont_names = {0: "AF", 1: "AS", 2: "EU", 3: "NA", 4: "OC", 5: "SA"}
    cont_str = " ".join(f"{cont_names[k]}={unlocked_by_cont[k]}" for k in sorted(cont_names))
    print(f"[{era_id}] Open World populated in {time.time()-t0:.1f}s: "
          f"+{len(added_lang_comps)} comps (total={len(srv_tbls['comp'])}) | "
          f"non-stock unlocked: D1={d1_unlocked} D2={d2_unlocked} D3={d3_unlocked} ({cont_str}) | "
          f"total playable nations={52 + d1_unlocked} | GER_3LIGA={ger_3l_populated} | "
          f"MNE_split={mne_clubs_moved} | clubs_placed={clubs_assigned} stad_fixed={stad_fixed}")


def main():
    ap = argparse.ArgumentParser(description="Unlock Open World playable leagues across classic multi-era profiles")
    ap.add_argument("--music-dir", required=True, help="Path to Music FM2006sg folder")
    ap.add_argument("--wl-header", required=True, help="Path to world_leagues_data.h")
    ap.add_argument("--eras", default="2005_06,2008_09,2013_14", help="Comma-separated classic eras to populate")
    args = ap.parse_args()

    era_years = {"2005_06": 2005, "2008_09": 2008, "2013_14": 2013}
    ref_db = os.path.join(args.music_dir, "data", "db")  # STRICTLY READ-ONLY 2024/25 reference!
    wl_entries = parse_world_leagues_h(args.wl_header)
    ref_srv_c, ref_cli_c, ref_cont_r2u, ref_nat_r2u, ref_comp_names = load_ref_comps(ref_db)

    for era in [e.strip() for e in args.eras.split(",") if e.strip()]:
        if era not in era_years:
            raise ValueError(f"Unsupported classic era {era!r} (2024_25/2026_27 are already full 206-nation Open World)")
        db_dir = os.path.join(args.music_dir, "data", "db_profiles", era)
        populate_one_era(era, era_years[era], db_dir, wl_entries, ref_srv_c, ref_cli_c, ref_cont_r2u, ref_nat_r2u, ref_comp_names)


if __name__ == "__main__":
    main()
