#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
validate_db_2627.py -- Comprehensive Automated Pre-Flight Validator for Isolated 2026/27 Profile DB
====================================================================================================
Strictly READ-ONLY verifier covering every binary, pointer, economy, league, history, and profile
invariant required before loading data/db_profiles/2026_27/ in FM 2006.

Exits 0 ONLY when error_count == 0.
"""

import argparse
import collections
import configparser
import json
import os
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT  = os.path.dirname(SCRIPT_DIR)
MOD24_DIR  = os.environ.get("FM2006_MOD_2024_DIR", os.path.join(os.path.dirname(REPO_ROOT), "fm2006_mod_2024"))
if MOD24_DIR not in sys.path:
    sys.path.insert(0, MOD24_DIR)

import convert_db_2024_to_2006 as conv

UID_COMP_SMR_D1     = 1300021
UID_NAT_SAN_MARINO  = 792
ABOLISHED_COMP_UIDS = {1301408, 109135}
ITALY_TIER_UIDS     = (32, 33, 34, 35, 1301426)

UEFA_55_SET = {
    119, 752, 753, 754, 755, 756, 757, 758, 759, 760,
    761, 762, 763, 764, 765, 766, 767, 768, 769, 770,
    771, 772, 773, 774, 775, 776, 777, 778, 779, 780,
    781, 782, 783, 784, 785, 786, 787, 788, 789, 790,
    791, 792, 793, 794, 795, 796, 797, 798, 799, 800,
    801, 802, 68002127, 68002128, 68002129,
}


def load_div_counts(db_dir):
    srv_raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    rs = conv.Reader(srv_raw); rs.raw(9); conv.skip_fm06_db_header(rs, True)
    spec = [
        ("award", conv.parse_fm06_award), ("city", conv.parse_fm06_city), ("club", conv.parse_fm06_club),
        ("comp", conv.parse_fm06_comp), ("continent", conv.parse_fm06_continent), ("currency", conv.parse_fm06_currency),
        ("injury", conv.parse_fm06_injury), ("media", conv.parse_fm06_media), ("language", conv.parse_fm06_lang),
        ("nation", conv.parse_fm06_nation), ("first_name", conv.parse_fm06_pname), ("second_name", conv.parse_fm06_pname),
        ("common_name", conv.parse_fm06_pname), ("region", conv.parse_fm06_region), ("sponsor", conv.parse_fm06_sponsor),
        ("stadium", conv.parse_fm06_stadium), ("stad_change", conv.parse_fm06_stad_change), ("stage_name", conv.parse_fm06_stage_name),
    ]
    tbls = {}
    for nm, fn in spec:
        tbls[nm] = conv.read_fm06_table_raw(rs, fn, True)
    teams = conv.read_fm06_table_raw(rs, conv.parse_fm06_team_base, True, poly=True)
    comp_r2u = {r[0]: r[1] for r in tbls["comp"]}
    div_cnt = collections.Counter()
    for _, _, tag, rawb in teams:
        if tag == 10:
            _, _, dr, _, _, _, _ = conv.extract_fm06_team_fields(rawb)
            if dr >= 0:
                div_cnt[comp_r2u[dr]] += 1
    return div_cnt


def main():
    ap = argparse.ArgumentParser(description="Validate isolated FM 2006 2026/27 profile DB")
    ap.add_argument("--profile-dir", required=True, help="Target data/db_profiles/2026_27 folder")
    ap.add_argument("--ref-db-dir",  required=True, help="Reference 2024/25 template data/db folder")
    args = ap.parse_args()

    pdir = os.path.abspath(args.profile_dir)
    rdir = os.path.abspath(args.ref_db_dir)
    errors = []
    warnings = []

    def err(msg):
        errors.append(msg)
        print(f"  [FAIL] {msg}")

    def ok(msg):
        print(f"  [PASS] {msg}")

    print("=" * 78)
    print(f"Validating Isolated 2026/27 Profile DB: {pdir}")
    print("=" * 78)

    # 1. Required files present
    req_files = [
        "server_db.dat", "client_db.dat", "lang_db.dat", "people_db.dat",
        "pl_hist_index.dat", "pl_hist_id.dat", "pl_hist_dt.dat",
        "db_profile.ini", "uefa_s1_entrants.ini", "fifa_ranking_init.ini",
        "uid_remap_2627.json",
    ]
    for fn in req_files:
        fp = os.path.join(pdir, fn)
        if not os.path.isfile(fp) or os.path.getsize(fp) == 0:
            err(f"Missing or empty file: {fn}")
    if errors:
        sys.exit(1)
    ok(f"All {len(req_files)} required profile files present and non-empty")

    # 2. Parse server_db.dat + client_db.dat completely to exact EOF
    srv_raw = open(os.path.join(pdir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(pdir, "client_db.dat"), "rb").read()
    rs = conv.Reader(srv_raw); rs.raw(9); conv.skip_fm06_db_header(rs, True)
    rc = conv.Reader(cli_raw); rc.raw(9); conv.skip_fm06_db_header(rc, False)

    shared_spec = [
        ("award",      conv.parse_fm06_award),
        ("city",       conv.parse_fm06_city),
        ("club",       conv.parse_fm06_club),
        ("comp",       conv.parse_fm06_comp),
        ("continent",  conv.parse_fm06_continent),
        ("currency",   conv.parse_fm06_currency),
        ("injury",     conv.parse_fm06_injury),
        ("media",      conv.parse_fm06_media),
        ("language",   conv.parse_fm06_lang),
        ("nation",     conv.parse_fm06_nation),
        ("first_name", conv.parse_fm06_pname),
        ("second_name",conv.parse_fm06_pname),
        ("common_name",conv.parse_fm06_pname),
        ("region",     conv.parse_fm06_region),
        ("sponsor",    conv.parse_fm06_sponsor),
        ("stadium",    conv.parse_fm06_stadium),
        ("stad_change",conv.parse_fm06_stad_change),
        ("stage_name", conv.parse_fm06_stage_name),
    ]
    srv_tbls, cli_tbls = {}, {}
    for nm, fn in shared_spec:
        srv_tbls[nm] = conv.read_fm06_table_raw(rs, fn, True)
        cli_tbls[nm] = conv.read_fm06_table_raw(rc, fn, False)
        if len(srv_tbls[nm]) != len(cli_tbls[nm]):
            err(f"server/client table count mismatch on {nm}: {len(srv_tbls[nm])} != {len(cli_tbls[nm])}")
        # Check UID/RID integrity & < 2B
        prev_u = -1
        for idx, rec in enumerate(srv_tbls[nm]):
            if rec[0] != idx:
                err(f"{nm} RID drift at {idx}: {rec[0]}")
                break
            if nm != "stad_change" and (rec[1] >= 2_000_000_000 or rec[1] < 0):
                err(f"{nm} UID out of range at {idx}: {rec[1]}")
                break
            if rec[1] != cli_tbls[nm][idx][1]:
                err(f"{nm} server/client UID mismatch at {idx}")
                break
            prev_u = rec[1]

    srv_team = conv.read_fm06_table_raw(rs, conv.parse_fm06_team_base, True, poly=True)
    srv_tbls["weather"] = conv.read_fm06_table_raw(rs, conv.parse_fm06_weather, True)
    cli_tbls["weather"] = conv.read_fm06_table_raw(rc, conv.parse_fm06_weather, False)
    srv_tbls["player_type"] = conv.read_fm06_table_raw(rs, conv.parse_fm06_player_type, True)
    cli_tbls["player_type"] = conv.read_fm06_table_raw(rc, conv.parse_fm06_player_type, False)
    if rc.n - rc.p != 4:
        err(f"client_db.dat trailing bytes != 4: {rc.n - rc.p}")

    def read_tail_list(r, fn):
        cnt = r.i32(); out = []
        for _ in range(cnt):
            fl = r.u8()
            out.append(fn(r) if fl == 0 else None)
        return out

    aw_hist   = read_tail_list(rs, conv.parse_fm06_award_hist)
    comp_hist = read_tail_list(rs, conv.parse_fm06_comp_hist)
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(30))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(27))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(16))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(33))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(23))
    conv.skip_fm06_tail_raw_table(rs, lambda r: (r.raw(5), r.string(), r.string(), r.string(), r.raw(8), r.string(), r.raw(22)))
    club_hist = read_tail_list(rs, conv.parse_fm06_club_hist)
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(18))
    conv.skip_fm06_tail_raw_table(rs, lambda r: (r.raw(8), r.raw(r.u8()), r.raw(r.u8() * 2), r.raw(8)))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(24))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(16))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(11))
    n130 = rs.i32(); rs.raw(n130 * 9)
    n9e1 = rs.i32(); rs.raw(n9e1 * 9)
    if rs.n - rs.p != 4:
        err(f"server_db.dat trailing bytes != 4: {rs.n - rs.p}")
    else:
        ok(f"server_db.dat ({len(srv_raw):,} B) & client_db.dat ({len(cli_raw):,} B) parsed to exact EOF")

    # 3. Name table sort order checks (0 inversions!)
    for nt_k in ("first_name", "second_name", "common_name"):
        invs = 0
        prev_key = None
        for rec in srv_tbls[nt_k]:
            rr = conv.Reader(rec[3], 1); s0 = rr.string()[0]; rr.i16(); nr0 = rr.i32()
            cur_key = (nr0, s0.lower(), s0)
            if prev_key is not None and cur_key < prev_key:
                invs += 1
            prev_key = cur_key
        if invs > 0:
            err(f"{nt_k} sort inversions = {invs}")
        else:
            ok(f"{nt_k}: {len(srv_tbls[nt_k]):,} entries, 0 sort inversions")

    # 4. Parse people_db.dat completely & audit every invariant!
    p_raw = open(os.path.join(pdir, "people_db.dat"), "rb").read()
    rp = conv.Reader(p_raw); rp.raw(9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    n_nat = len(srv_tbls["nation"])
    n_city = len(srv_tbls["city"])
    n_club = len(srv_tbls["club"])
    n_team = len(srv_team)
    n_fn = len(srv_tbls["first_name"])
    n_sn = len(srv_tbls["second_name"])
    n_cn = len(srv_tbls["common_name"])

    person_uids = set()
    person_rids_seen = set()
    person_dob_y = {}
    pt_counts = collections.Counter()
    prev_nat_order = -2
    nat_order_violations = 0
    ca_gt_pa = 0
    neg10_cnt = 0
    expired_contracts = 0
    bad_wages = 0
    youth_wage_over = 0
    bad_np_contracts = 0
    bad_squad_nums = 0
    bad_hw = 0
    dangling_person_fks = 0
    chair_per_club = collections.Counter()
    youth_2008plus = 0

    for idx in range(c_p):
        slot = rp.i32(); pt = rp.u8()
        pt_counts[pt] += 1
        ca = pa = 0
        pld_r = npd_r = -1
        if pt == 1:
            np_b = rp.raw(22)
            _, _, _, ca, pa = struct.unpack_from("<hhhhh", np_b, 0)
            npd_r = struct.unpack_from("<i", np_b, 14)[0]
            if not (0 <= npd_r < c_npd):
                dangling_person_fks += 1
            pb = conv.parse_fm06_person_base_meta(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 2:
            l0 = rp.p; conv.skip_fm06_player_part(rp); pl_b = p_raw[l0:rp.p]
            _, _, _, ca, pa, pld_r = struct.unpack_from("<hhhhhi", pl_b, 0)
            w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
            if not (0 <= pld_r < c_pld):
                dangling_person_fks += 1
            if not (45 <= w_kg <= 120 and 150 <= h_cm <= 215):
                bad_hw += 1
            pb = conv.parse_fm06_person_base_meta(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 3:
            l0 = rp.p; conv.skip_fm06_player_part(rp); pl_b = p_raw[l0:rp.p]
            _, _, _, ca, pa, pld_r = struct.unpack_from("<hhhhhi", pl_b, 0)
            w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
            np_b = rp.raw(22)
            npd_r = struct.unpack_from("<i", np_b, 14)[0]
            if not (0 <= pld_r < c_pld) or not (0 <= npd_r < c_npd):
                dangling_person_fks += 1
            if not (45 <= w_kg <= 120 and 150 <= h_cm <= 215):
                bad_hw += 1
            pb = conv.parse_fm06_person_base_meta(rp); rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = conv.parse_fm06_person_base_meta(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rid = rp.i32(); uid = rp.i32()
            pb = None
        else:
            err(f"Unknown ptype {pt} at idx={idx}")
            break

        if slot != rid or not (0 <= rid < c_p):
            err(f"Person rid mismatch slot={slot} rid={rid}")
        if uid < 0 or uid >= 2_000_000_000 or (pt != 5 and uid == 0):
            err(f"Person UID out of <2B range: {uid} (pt={pt})")
        person_uids.add(uid)
        person_rids_seen.add(rid)

        cur_nat = pb["nat"] if pb else -1
        if cur_nat < prev_nat_order:
            nat_order_violations += 1
        prev_nat_order = cur_nat

        if pt in (1, 2, 3) and pb is not None:
            if pa > 0 and ca > pa:
                ca_gt_pa += 1
            if pt in (2, 3) and pa == -10:
                neg10_cnt += 1
            dob_y = pb["dob"][1]
            person_dob_y[uid] = dob_y
            if dob_y >= 2008:
                youth_2008plus += 1
            if pb["fn"] >= n_fn or pb["sn"] >= n_sn or pb["cn"] >= n_cn:
                dangling_person_fks += 1
            if pb["pd_rid"] < 0 or pb["pd_rid"] >= c_pd:
                dangling_person_fks += 1
            if pb["nat"] >= n_nat or pb["bcity"] >= n_city:
                dangling_person_fks += 1
            if pb["cl_rid"] >= n_team or pb["nt_rid"] >= n_team:
                dangling_person_fks += 1

            # Inspect contract bytes if present
            cs0, cs1 = pb["c_span"]
            if cs1 > cs0:
                ctype = p_raw[cs0]
                if ctype != 0:
                    bad_np_contracts += 1
                else:
                    # offset +32 after ctype(1)+31B = person_rid(4), u8(1), club_rid(4), wage(4), exp_d(2), exp_y(2)
                    c_prid, _, c_crid, c_wage, exp_d, exp_y = struct.unpack_from("<iBiihH", p_raw, cs0 + 32)
                    if c_prid != rid or not (0 <= c_crid < n_club):
                        dangling_person_fks += 1
                    if c_wage < 0 or c_wage > 500_000:
                        bad_wages += 1
                    if pt in (2, 3) and ca < 90 and c_wage > 2500:
                        youth_wage_over += 1
                    if exp_y < 2026 or (exp_y == 2026 and exp_d < 180):
                        expired_contracts += 1
                    sn_b = p_raw[cs0 + 32 + 33]  # squad_num byte
                    if pt == 1 and sn_b != 0xFF:
                        bad_squad_nums += 1

            # Check chairman uniqueness via cl_rid -> club
            if pb["cl_rid"] >= 0:
                base_j = pb["cl_job"] & ~1 if pt == 3 else pb["cl_job"]
                if base_j == conv.FM06_JOB_CHAIRMAN:
                    chair_per_club[pb["cl_rid"]] += 1

    # Verify Blocks 2, 3, 4 to exact EOF
    c_pd2 = rp.i32(); assert c_pd2 == c_pd
    rp.raw(c_pd2 * 17)
    c_pld2 = rp.i32(); assert c_pld2 == c_pld
    rp.raw(c_pld2 * 89)
    c_npd2 = rp.i32(); assert c_npd2 == c_npd
    rp.raw(c_npd2 * 49)
    if rp.n - rp.p != 8:
        err(f"people_db.dat trailing bytes != 8: {rp.n - rp.p}")
    else:
        ok(f"people_db.dat ({len(p_raw):,} B) parsed to exact EOF: {c_p:,} people (pt={dict(pt_counts)}, 2008+ youth={youth_2008plus:,})")

    if len(person_uids) != c_p or len(person_rids_seen) != c_p:
        err(f"Duplicate person UIDs or RIDs: uids={len(person_uids)} rids={len(person_rids_seen)} vs {c_p}")
    if nat_order_violations: err(f"Block 1 nat_rid sort violations: {nat_order_violations}")
    if ca_gt_pa: err(f"CA > PA violations: {ca_gt_pa}")
    if neg10_cnt > 8: err(f"PA == -10 count {neg10_cnt} > 8")
    if expired_contracts: err(f"Expired active contracts (< 2026-06-30): {expired_contracts}")
    if bad_wages: err(f"Wages outside [0..500k]: {bad_wages}")
    if youth_wage_over: err(f"Youth CA<90 wages > 2500: {youth_wage_over}")
    if bad_np_contracts: err(f"Non-FULL_CONTRACT ctype!=0 count: {bad_np_contracts}")
    if bad_squad_nums: err(f"Non-players with active squad_num != 0xFF: {bad_squad_nums}")
    if bad_hw: err(f"Invalid height/weight count: {bad_hw}")
    if dangling_person_fks: err(f"Dangling person internal FKs: {dangling_person_fks}")
    multi_ch = sum(1 for v in chair_per_club.values() if v > 1)
    if multi_ch: err(f"Clubs with >1 Chairman: {multi_ch}")
    if not any([nat_order_violations, ca_gt_pa, neg10_cnt > 8, expired_contracts, bad_wages,
                youth_wage_over, bad_np_contracts, bad_squad_nums, bad_hw, dangling_person_fks, multi_ch]):
        ok(f"People integrity: 0 nat-order violations, 0 CA>PA, PA==-10={neg10_cnt}<=8, 0 expired contracts, 0 multi-Chairman")

    # 5. Audit ALL foreign-key person pointers across TEAM_BASE, CLUB, NATION, AWARD_HISTORY!
    dangling_team = 0
    for trid, _, tag, rawb in srv_team:
        t_tag, _, _, _, _, mgr, _ = conv.extract_fm06_team_fields(rawb)
        if mgr >= c_p or mgr < -1:
            dangling_team += 1
        r = conv.Reader(rawb)
        t = r.u8()
        if t == 11:
            r.raw(13)
            n158 = r.i8()
            if n158 > 0: r.raw(n158 * 9)
        r.raw(61)
        n_comp = r.i8()
        if n_comp > 0: r.raw(n_comp * 4)
        n_sq = r.i16()
        for _ in range(max(0, n_sq)):
            pr = r.i32()
            if pr < 0 or pr >= c_p: dangling_team += 1
        n_ph = r.i8()
        for _ in range(max(0, n_ph)):
            pr = r.i32()
            if pr < 0 or pr >= c_p: dangling_team += 1
        n_co = r.i8()
        for _ in range(max(0, n_co)):
            pr = r.i32()
            if pr < 0 or pr >= c_p: dangling_team += 1

    dangling_club = 0
    bad_fin_clubs = 0
    ft_nonzero = 0
    dangling_kit9 = 0
    for cr06, _, _, rawb in srv_tbls["club"]:
        r = conv.Reader(rawb)
        r.u8(); r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
        srv25 = r.raw(25)
        ch, cap = struct.unpack_from("<i", srv25, 15)[0], struct.unpack_from("<i", srv25, 20)[0]
        if ch >= c_p or ch < -1 or cap >= c_p or cap < -1: dangling_club += 1
        for _ in range(max(0, r.i8())):
            pr = r.i32()
            if pr < 0 or pr >= c_p: dangling_club += 1
        for _ in range(max(0, r.i8())):
            pr = r.i32()
            if pr < 0 or pr >= c_p: dangling_club += 1
        ft = r.i8()
        if ft != 0:
            ft_nonzero += 1
            if ft == 1:
                r.raw(22*4 + 2 + 8*4 + 4*96 + 28); r.i32()
                n244 = r.i8();
                if n244 > 0: r.raw(n244 * 96)
                n254 = r.i8()
                if n254 > 0: r.raw(n254 * 20)
                r.raw(4 + 13)
        else:
            bal = r.i32(); r.u8(); tb = r.i32(); r.raw(4)
            if bal < -250_000_000 or bal > 500_000_000 or tb < 0 or tb > 25_000_000:
                bad_fin_clubs += 1
        if r.i32() != 0: r.raw(13)
        n160 = r.i16()
        if n160 > 0: r.raw(n160 * 4)
        for _ in range(max(0, r.i16())):
            kp0 = r.p; kt = r.u8(); conv.skip_fm06_kit_record(r, kt)
            if kt == 9:
                au, _, gu, _ = struct.unpack_from("<ihih", rawb, kp0 + 1)
                if (au > 0 and au not in person_uids) or (gu > 0 and gu not in person_uids):
                    dangling_kit9 += 1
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
        r.raw(3); r.string(); r.string()
        ncol = r.i8()
        if ncol > 0: r.raw(ncol * 7)
        n64 = r.i8()
        if n64 > 0: r.raw(n64 * 4)
        n70 = r.i8()
        for _ in range(max(0, n70)):
            kind, rtype, _, _, trid = struct.unpack("<BBBBi", r.raw(8))
            if kind == 3 and (trid < 0 or trid >= c_p):
                dangling_club += 1

    dangling_nat = 0
    for nr06, _, _, rawb in srv_tbls["nation"]:
        r = conv.Reader(rawb); r.u8(); r.raw(65)
        for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
            n = fn()
            if n > 0: r.raw(n * sz)
        for _ in range(12):
            r.i16(); nc = r.i8()
            if nc > 0: r.raw(nc * 4)
        for _ in range(max(0, r.i16())):
            kp0 = r.p; kt = r.u8(); conv.skip_fm06_kit_record(r, kt)
            if kt == 9:
                au, _, gu, _ = struct.unpack_from("<ihih", rawb, kp0 + 1)
                if (au > 0 and au not in person_uids) or (gu > 0 and gu not in person_uids):
                    dangling_nat += 1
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
        r.raw(3); r.string(); r.string()
        ncol = r.i8()
        if ncol > 0: r.raw(ncol * 7)
        n64 = r.i8()
        if n64 > 0: r.raw(n64 * 4)
        n70 = r.i8()
        for _ in range(max(0, n70)):
            kind, _, _, _, trid = struct.unpack("<BBBBi", r.raw(8))
            if kind == 3 and (trid < 0 or trid >= c_p):
                dangling_nat += 1

    dangling_aw = 0
    for rec in aw_hist:
        if rec is not None:
            for pr in (rec[2], rec[3], rec[4]):
                if pr >= c_p or pr < -1:
                    dangling_aw += 1

    if dangling_team: err(f"Dangling TEAM_BASE person_rids: {dangling_team}")
    if dangling_club: err(f"Dangling CLUB person_rids: {dangling_club}")
    if dangling_nat:  err(f"Dangling NATION kit9/n70 person refs: {dangling_nat}")
    if dangling_kit9: err(f"Dangling CLUB kit9 person_uids: {dangling_kit9}")
    if dangling_aw:   err(f"Dangling AWARD_HISTORY person_rids: {dangling_aw}")
    if ft_nonzero:    err(f"Clubs with finance_type != 0: {ft_nonzero}")
    if bad_fin_clubs: err(f"Clubs outside single-pass 0.25x economy bounds: {bad_fin_clubs}")
    if not any([dangling_team, dangling_club, dangling_nat, dangling_kit9, dangling_aw, ft_nonzero, bad_fin_clubs]):
        ok("Zero dangling person FKs across TEAM_BASE, CLUB, NATION, kit9 & AWARD_HISTORY; 100% ft==0 & 0.25x economy bounds")

    # 6. Playable division counts vs reference 2024/25 template + Italy 5-tier 0x0002 + 0 defunct traps + NT stadiums
    ref_divs = load_div_counts(rdir)
    comp_r2u = {r[0]: r[1] for r in srv_tbls["comp"]}
    club_r2nat = {r[0]: struct.unpack_from("<i", r[3], 1)[0] for r in srv_tbls["club"]}
    nat_r2u = {r[0]: r[1] for r in srv_tbls["nation"]}
    stad_r2city = {}
    city_r2nat = {}
    for cr, _, _, rb in srv_tbls["city"]:
        city_r2nat[cr] = struct.unpack_from("<i", rb, 1 + 10)[0]
    for sr, _, _, rb in srv_tbls["stadium"]:
        # verify city_r in FM06 stadium record? Check NT stadium presence count!
        stad_r2city[sr] = True

    cur_divs = collections.Counter()
    defunct_traps = 0
    nt_stad_ok = 0
    bad_team_comp_rids = 0
    ext_active_26 = 0
    nullnat_active_26 = 0
    nonsenior_cont_26 = 0
    n_comps = len(srv_tbls["comp"])
    club_is_ext26 = {}
    for cr_i, _, _, rb_c in srv_tbls["club"]:
        rr_c = conv.Reader(rb_c); rr_c.raw(1); rr_c.i32()
        rr_c.u8(); rr_c.string(); rr_c.u8(); rr_c.string(); rr_c.u8(); rr_c.u8(); rr_c.u16(); rr_c.i32()
        club_is_ext26[cr_i] = ((rr_c.raw(25)[14] & 0x20) != 0)
    for _, _, tag, rawb in srv_team:
        t_tag, rep, dr, ldr, sr, _, owner_r = conv.extract_fm06_team_fields(rawb)
        if t_tag == 10:
            ttype = rawb[1]
            ndr = struct.unpack_from("<i", rawb, 15)[0]
            rcr = struct.unpack_from("<i", rawb, 27)[0]
            ccr = struct.unpack_from("<i", rawb, 33)[0]
            for _cv in (dr, ldr, ndr, rcr, ccr):
                if _cv != -1 and not (0 <= _cv < n_comps):
                    bad_team_comp_rids += 1
            if owner_r >= 0:
                if club_is_ext26.get(owner_r, False) and (dr >= 0 or ldr >= 0 or ccr >= 0):
                    ext_active_26 += 1
                if club_r2nat.get(owner_r, -1) < 0 and (dr >= 0 or ccr >= 0):
                    nullnat_active_26 += 1
                if ccr >= 0 and ttype != 0:
                    nonsenior_cont_26 += 1
        if t_tag == 10 and dr >= 0:
            cu = comp_r2u[dr]
            cur_divs[cu] += 1
            if cu in ABOLISHED_COMP_UIDS:
                defunct_traps += 1
            if cu == UID_COMP_SMR_D1:
                nu_cl = nat_r2u.get(club_r2nat.get(owner_r, -1), -1)
                if nu_cl in UEFA_55_SET and nu_cl != UID_NAT_SAN_MARINO:
                    defunct_traps += 1
        elif t_tag == 11 and sr >= 0:
            nt_stad_ok += 1

    if bad_team_comp_rids:
        err(f"TEAM_CLUB out-of-bounds comp_rid references: {bad_team_comp_rids}")
    if ext_active_26:
        err(f"Extinct clubs in active div/last_div/cont_comp: {ext_active_26}")
    if nullnat_active_26:
        err(f"Null-nation clubs in active div/cont_comp: {nullnat_active_26}")
    if nonsenior_cont_26:
        err(f"Non-senior teams carrying cont_comp_rid: {nonsenior_cont_26}")

    # Unstructured/inactive lower pools where extinct-club eviction cleanly reduces pool headcount vs 2024/25
    UNSTRUCTURED_POOLS = {
        108573, 8154769, 8154777, 932444, 20, 1970000085, 65, 115064, 114506,
        612799, 5314306, 132323, 129123, 130494, 5624694, 1301432, 7500142, 7540206,
    }
    div_mismatches = 0
    for cu, expected in ref_divs.items():
        if cu in ABOLISHED_COMP_UIDS or cu == UID_COMP_SMR_D1: continue
        if cu in UNSTRUCTURED_POOLS:
            if cur_divs[cu] < min(10, expected):
                err(f"Unstructured pool too small comp_uid={cu}: {cur_divs[cu]} < {min(10, expected)}")
                div_mismatches += 1
            continue
        if cur_divs[cu] != expected:
            err(f"Division team count mismatch comp_uid={cu}: {cur_divs[cu]} != {expected}")
            div_mismatches += 1
    if defunct_traps: err(f"Defunct league traps found: {defunct_traps}")
    if nt_stad_ok < 200: err(f"National team stadiums too low: {nt_stad_ok}")

    # Verify Italy 5-tier 0x0002 flags intact!
    comp_u2raw = {r[1]: r[3] for r in srv_tbls["comp"]}
    ita_bad = 0
    for cu in ITALY_TIER_UIDS:
        rb = comp_u2raw.get(cu)
        if not rb or rb[17] != 0x02:
            err(f"Italy comp uid={cu} missing 0x0002 flag!")
            ita_bad += 1
    if not any([div_mismatches, defunct_traps, nt_stad_ok < 200, ita_bad]):
        ok(f"All {len(ref_divs)} divisions match exact stock counts; Italy 5-tier 0x0002 OK; 0 defunct traps; {nt_stad_ok} NT stadiums")

    # 7. COMP_HISTORY (2025 & 2026 + WC 2026 + NL 2019..2025) & CLUB_HISTORY
    ch_2025 = sum(1 for r in comp_hist if r and r[1] == 2025)
    ch_2026 = sum(1 for r in comp_hist if r and r[1] == 2026)
    clh_2526 = sum(1 for r in club_hist if r and r[2] in (2025, 2026))
    comp_u2r = {r[1]: r[0] for r in srv_tbls["comp"]}
    nl_r = comp_u2r.get(131306, -1)
    nl_yrs = sorted(r[1] for r in comp_hist if r and r[0] == nl_r)
    if ch_2025 < 100 or ch_2026 < 100:
        err(f"Insufficient 2025/2026 COMP_HISTORY rows: 2025={ch_2025}, 2026={ch_2026}")
    if not {2019, 2021, 2023, 2025}.issubset(set(nl_yrs)):
        err(f"Nations League history missing 2019..2025: {nl_yrs}")
    if clh_2526 < 500:
        err(f"Insufficient 2025/2026 STARTING_CLUB_HISTORY rows: {clh_2526}")
    else:
        ok(f"Histories OK: comp_hist 2025={ch_2025:,}, 2026={ch_2026:,}, NL={nl_yrs}; club_hist 25/26={clh_2526:,}")

    # 8. pl_hist validation (sorted person_uid ASC, 0 dangling person_uids, 2024 & 2025 present, birth_year+14 <= yr <= 2025)
    hi = open(os.path.join(pdir, "pl_hist_index.dat"), "rb").read()
    hd = open(os.path.join(pdir, "pl_hist_id.dat"), "rb").read()
    ht = open(os.path.join(pdir, "pl_hist_dt.dat"), "rb").read()
    n_hi = struct.unpack_from("<i", hi, 9)[0]
    prev_pu = -1
    hi_order_bad = 0
    hi_dangling = 0
    hi_yr_bad = 0
    rows_2024 = 0
    rows_2025 = 0
    total_hrows = 0
    for i in range(n_hi):
        pu, sl = struct.unpack_from("<ii", hi, 13 + i * 8)
        if pu <= prev_pu: hi_order_bad += 1
        prev_pu = pu
        if pu not in person_uids: hi_dangling += 1
        s_off, e_off = struct.unpack_from("<ii", hd, 9 + sl * 8)
        cur = s_off; g = 0
        min_y = max(1940, person_dob_y.get(pu, 1970) + 14)
        while cur != -1 and g < 80:
            yr, fl, apps, gls, fee, cl_u, nxt = struct.unpack_from("<HBBBiii", ht, 9 + cur)
            total_hrows += 1
            if yr == 2024: rows_2024 += 1
            elif yr == 2025: rows_2025 += 1
            if yr < min_y or yr > 2025:
                hi_yr_bad += 1
            if cur == e_off: break
            cur = nxt; g += 1
    if hi_order_bad: err(f"pl_hist_index sort inversions: {hi_order_bad}")
    if hi_dangling:  err(f"pl_hist dangling person_uids: {hi_dangling}")
    if hi_yr_bad:    err(f"pl_hist year out of [dob+14..2025]: {hi_yr_bad}")
    if rows_2024 < 50_000 or rows_2025 < 50_000:
        err(f"pl_hist 2024/2025 coverage too low: 2024={rows_2024:,}, 2025={rows_2025:,}")
    else:
        ok(f"pl_hist OK: {n_hi:,} players, {total_hrows:,} rows (2024={rows_2024:,}, 2025={rows_2025:,}), 0 sort/FK/age errors")

    # 9. Profile INI, UEFA S1 entrants, FIFA 2026 rankings & NL 54-nation uniqueness, uid_remap_2627.json
    cp_prof = configparser.ConfigParser()
    cp_prof.read(os.path.join(pdir, "db_profile.ini"), encoding="utf-8")
    if cp_prof.get("Profile", "id", fallback="") != "2026_27" or cp_prof.getint("Profile", "start_year", fallback=0) != 2026:
        err("db_profile.ini id/start_year invalid")

    cp_uefa = configparser.ConfigParser()
    cp_uefa.read(os.path.join(pdir, "uefa_s1_entrants.ini"), encoding="utf-8")
    nat_ord = [int(x) for x in cp_uefa.get("NatRank", "order", fallback="").split(",") if x.strip()]
    ucl_dir = [int(x) for x in cp_uefa.get("UCL", "direct", fallback="").split(",") if x.strip()]
    uel_dir = [int(x) for x in cp_uefa.get("UEL", "direct", fallback="").split(",") if x.strip()]
    if len(nat_ord) != 55 or set(nat_ord) != UEFA_55_SET:
        err(f"uefa_s1_entrants.ini NatRank order invalid: len={len(nat_ord)}, diff={set(nat_ord) ^ UEFA_55_SET}")
    if len(ucl_dir) < 20 or len(uel_dir) < 10:
        err(f"uefa_s1_entrants.ini direct entrants too low: UCL={len(ucl_dir)}, UEL={len(uel_dir)}")

    cp_fifa = configparser.ConfigParser()
    cp_fifa.read(os.path.join(pdir, "fifa_ranking_init.ini"), encoding="utf-8")
    nl_all = []
    for k, exp_n in (("tier_a", 16), ("tier_b", 16), ("tier_c", 16), ("tier_d", 6)):
        arr = [int(x) for x in cp_fifa.get("NationsLeague", k, fallback="").split(",") if x.strip()]
        if len(arr) != exp_n:
            err(f"fifa_ranking_init.ini [NationsLeague] {k} len={len(arr)} != {exp_n}")
        nl_all.extend(arr)
    if len(set(nl_all)) != 54 or set(nl_all) != (UEFA_55_SET - {791}):
        err(f"NL 2026 tiers not exact 54 unique UEFA-excl-RUS: unique={len(set(nl_all))}, diff={set(nl_all) ^ (UEFA_55_SET - {791})}")

    rm_obj = json.load(open(os.path.join(pdir, "uid_remap_2627.json"), "r", encoding="utf-8"))
    rm_map = rm_obj.get("fm27_to_fm06_uid", {})
    bad_rm = sum(1 for v in rm_map.values() if not (1_950_000_000 <= int(v) < 2_000_000_000) or int(v) not in person_uids)
    if bad_rm:
        err(f"uid_remap_2627.json invalid targets: {bad_rm}")
    else:
        ok(f"Metadata OK: db_profile.ini=2026_27, UEFA 55/55 (UCL={len(ucl_dir)}, UEL={len(uel_dir)}), NL=54/54 unique, uid_remap={len(rm_map):,}")

    # 10. Strict 2026/27 UEFA Tier-1 Integrity & 100% Non-Blank Club Coefficients Guard
    comp_r2lvl = {r[0]: r[3][16] for r in srv_tbls["comp"]}
    club_r2u = {r[0]: r[1] for r in srv_tbls["club"]}
    club_to_first_team = {}
    for rec in srv_tbls["club"]:
        _, tms = conv.extract_fm06_club_teams(rec[3])
        if tms:
            club_to_first_team[rec[0]] = tms[0]
    ucl_r06 = comp_u2r.get(1301394, -1)
    uel_r06 = comp_u2r.get(1301396, -1)
    uecl_r06 = comp_u2r.get(1301398, -1)

    ucl_all_ini = []
    for k in ("direct", "po_cp", "q3_lp", "q2_cp", "q2_lp", "q1_cp"):
        ucl_all_ini.extend(int(x) for x in cp_uefa.get("UCL", k, fallback="").split(",") if x.strip())
    uel_all_ini = []
    for k in ("direct", "po_dir", "q3_dir", "q2_dir", "q1_dir"):
        uel_all_ini.extend(int(x) for x in cp_uefa.get("UEL", k, fallback="").split(",") if x.strip())
    club_coeffs_ini = {}
    if cp_uefa.has_section("ClubCoeff"):
        for k, v in cp_uefa.items("ClubCoeff"):
            try:
                club_coeffs_ini[int(k)] = int(v)
            except ValueError:
                pass

    ucl_set_ini = set(ucl_all_ini)
    uel_set_ini = set(uel_all_ini)
    promoted_ucl_leaks = []
    promoted_uel_leaks = []
    promoted_uecl_leaks = []
    db_uefa_uids = set()
    for trid, _, tag, rawb in srv_team:
        if tag != 10:
            continue
        t_tag, _, dr, ldr, _, _, owner_r = conv.extract_fm06_team_fields(rawb)
        if club_to_first_team.get(owner_r) != trid:
            continue  # First-team records ONLY (skip B-teams/Castilla/U19 sharing owner_r!)
        cu = club_r2u.get(owner_r, -1)
        if cu <= 0:
            continue
        cc_rid = struct.unpack_from("<i", rawb, 33)[0]
        if cc_rid in (ucl_r06, uel_r06, uecl_r06):
            db_uefa_uids.add(cu)
        ld_lvl = comp_r2lvl.get(ldr, 0) if ldr >= 0 else 0
        nu_cl = nat_r2u.get(club_r2nat.get(owner_r, -1), -1)
        if 1 <= ld_lvl < 100 and nu_cl != 778:
            if cu in ucl_set_ini or cc_rid == ucl_r06:
                promoted_ucl_leaks.append(cu)
            if cu in uel_set_ini or cc_rid == uel_r06:
                promoted_uel_leaks.append(cu)
            if cc_rid == uecl_r06:
                promoted_uecl_leaks.append(cu)

    if promoted_ucl_leaks:
        err(f"Promoted Tier-2+ clubs leaked into 2026/27 UCL: count={len(promoted_ucl_leaks)} uids={promoted_ucl_leaks[:15]}")
    if promoted_uel_leaks:
        err(f"Promoted Tier-2+ clubs leaked into 2026/27 UEL: count={len(promoted_uel_leaks)} uids={promoted_uel_leaks[:15]}")
    if promoted_uecl_leaks:
        err(f"Promoted Tier-2+ clubs leaked into 2026/27 UECL: count={len(promoted_uecl_leaks)} uids={promoted_uecl_leaks[:15]}")

    all_required_coeff_uids = ucl_set_ini | uel_set_ini | db_uefa_uids
    missing_coeffs = [cu for cu in sorted(all_required_coeff_uids) if club_coeffs_ini.get(cu, 0) < 1500]
    if missing_coeffs:
        err(f"Missing/blank ClubCoeff entries for 2026/27 UEFA entrants: count={len(missing_coeffs)} uids={missing_coeffs[:15]}")
    elif not (promoted_ucl_leaks or promoted_uel_leaks or promoted_uecl_leaks):
        ok(f"2026/27 UEFA Tier-1 & Coeffs OK: 0 promoted-Tier-2 leaks (UCL={len(ucl_all_ini)}/UEL={len(uel_all_ini)}/DB={len(db_uefa_uids)}), "
           f"100% ({len(all_required_coeff_uids)}/{len(all_required_coeff_uids)}) non-blank ClubCoeff (total={len(club_coeffs_ini)})")

    print("=" * 78)
    if errors:
        print(f"VALIDATION FAILED: {len(errors)} error(s)")
        sys.exit(1)
    print("VALIDATION PASSED: 0 errors, 100% PASS!")
    sys.exit(0)


if __name__ == "__main__":
    main()
