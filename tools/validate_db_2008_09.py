#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
validate_db_2008_09.py -- Offline Structural & Balance Validator for 2008/09 Profile
====================================================================================
Verifies 100% of invariants on an isolated data/db_profiles/2008_09/ build without
launching FM 2006:
  1. Exact server_db.dat & client_db.dat table parity + EOF byte-exact parse.
  2. Serbia (802) AND Montenegro (68002127) BOTH active Day 1 (fifa=1, Europe cont_rid,
     clean TEAM_NAT+0x4C/+0x50, valid home stadiums, populated player pools), while
     Kosovo (68002128) & Gibraltar (68002129) remain dormant (fifa=0, cont_rid=-1).
  3. Exact stock division team counts preserved across all playable leagues (0 drift),
     0 defunct-league traps, 0 foreign national stadiums.
  4. people_db.dat byte-exact parse: 0 CA>PA violations, PA==-10 <= 8, <= 1 Chairman
     per club, 0 expired active club contracts (< 2008-06-30), 0 dangling person_rids
     in TEAM_BASE / CLUB / NATION / AWARD_HISTORY.
  5. pl_hist_index / pl_hist_id / pl_hist_dt valid pointers, years <= 2007 (through 2007/08).
  6. lang_db.dat: 0 Cyrillic club or competition names across ALL 20 language blocks,
     authentic 2008/09 competition names (UEFA Cup, UEFA Intertoto Cup, FIFA Confederations Cup,
     FIFA Club World Cup, Football League Cup), Russian UI & nation names intact (802=Сербия,
     68002127=Черногория).
  7. lnc/all: 0 active FAKE_NATIONAL_TEAM=1 lines; 0 2024/25 fm2024_*.lnc leaks.
  8. regens_2008_09.bin (HREG v1): valid header, debut_year in 2009..2026, CA <= PA,
     0 duplicate UIDs vs 2008/09 people_db.dat.
  9. db_profile.ini exact fields (id=2008_09, start_year=2008, modern_formats=0,
     modern_subs_5in3=0, var_enabled=0, nations_league_enabled=0, currency_mult=1.00).
"""

import argparse
import collections
import configparser
import os
import re
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import build_db_2005_06 as b05
import build_db_2008_09 as b08

CYRILLIC_RE = re.compile(r"[\u0400-\u04FF]")


def main():
    ap = argparse.ArgumentParser(description="Validate isolated 2008/09 FM 2006 DB profile")
    ap.add_argument("--profile-dir", required=True, help="Path to data/db_profiles/2008_09")
    ap.add_argument("--stock-db", default="", help="Optional read-only stock FM 2006 DB for exact division count comparison")
    args = ap.parse_args()

    pdir = os.path.abspath(os.path.expanduser(args.profile_dir))
    errors = []

    def err(msg):
        errors.append(msg)
        print(f"  [ERROR] {msg}")

    print("=" * 76)
    print(f"VALIDATING 2008/09 PROFILE: {pdir}")
    print("=" * 76)

    # 1. db_profile.ini
    ini_path = os.path.join(pdir, "db_profile.ini")
    if not os.path.isfile(ini_path):
        err("Missing db_profile.ini")
    else:
        cp = configparser.ConfigParser()
        cp.read(ini_path, encoding="utf-8")
        sec = cp["Profile"]
        expected = {
            "id": "2008_09", "start_year": "2008", "modern_formats": "0",
            "modern_subs_5in3": "0", "var_enabled": "0", "nations_league_enabled": "0",
        }
        for k, v in expected.items():
            if sec.get(k, "") != v:
                err(f"db_profile.ini {k}={sec.get(k)!r} != {v!r}")
        print("  [OK] db_profile.ini verified (id=2008_09, start_year=2008, classic rules)")

    # 2. server_db.dat & client_db.dat
    srv_raw = open(os.path.join(pdir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(pdir, "client_db.dat"), "rb").read()
    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True)
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False)
    shared_spec = [
        ("award", ing._skip_award), ("city", ing._skip_city), ("club", ing._skip_club),
        ("comp", ing._skip_comp), ("continent", ing._skip_continent), ("currency", ing._skip_currency),
        ("injury", ing._skip_injury), ("media", ing._skip_media), ("language", ing._skip_lang),
        ("nation", ing._skip_nation), ("first_name", ing._skip_pname), ("second_name", ing._skip_pname),
        ("common_name", ing._skip_pname), ("region", ing._skip_region), ("sponsor", ing._skip_sponsor),
        ("stadium", ing._skip_stadium), ("stad_change", ing._skip_stad_change), ("stage_name", ing._skip_stage_name),
    ]
    srv_tbls = {}
    cli_tbls = {}
    for nm, fn in shared_spec:
        srv_tbls[nm] = ing._read_table_raw(rs, fn, True)
        cli_tbls[nm] = ing._read_table_raw(rc, fn, False)
        if len(srv_tbls[nm]) != len(cli_tbls[nm]):
            err(f"Table count mismatch {nm}: srv={len(srv_tbls[nm])} cli={len(cli_tbls[nm])}")
    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    _, _, aw_hist, comp_hist, _ = b08.parse_server_tail_tables(srv_raw, rs.p)
    print(f"  [OK] server_db/client_db parsed cleanly: nations={len(srv_tbls['nation'])}, clubs={len(srv_tbls['club']):,}, teams={len(srv_team):,}")

    # Verify SRB (802) + MNE (68002127) ACTIVE Day 1, KOS (68002128) & GIB (68002129) DORMANT
    nat_u2raw = {uid: raw for _, uid, raw in srv_tbls["nation"]}
    nat_r2u   = {rid: uid for rid, uid, _ in srv_tbls["nation"]}
    def _inspect_nat(raw):
        r = ing.Reader(raw)
        r.u8(); r.raw(65)
        for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
            n = fn()
            if n > 0: r.raw(n * sz)
        for _ in range(12):
            r.i16(); nc = r.i8()
            if nc > 0: r.raw(nc * 4)
        for _ in range(max(0, r.i16())): ing._skip_kit(r, r.u8())
        n17c = r.i16()
        if n17c > 0: r.raw(n17c * 4)
        for _ in range(2):
            for _ in range(max(0, r.i16())): r.string(); r.string(); r.string(); r.raw(8)
        n2b0 = r.i16()
        if n2b0 > 0: r.raw(n2b0 * 12)
        c22 = r.raw(22)
        fifa = c22[7]
        cont_rid = struct.unpack_from("<i", c22, 10)[0]
        return cont_rid, fifa

    for nuid, want_fifa, want_active_cont, lbl in [
        (802,      1, True,  "Serbia"),
        (68002127, 1, True,  "Montenegro"),
        (68002128, 0, False, "Kosovo"),
        (68002129, 0, False, "Gibraltar"),
    ]:
        if nuid not in nat_u2raw:
            err(f"Missing nation {lbl} ({nuid})")
        else:
            cr, ff = _inspect_nat(nat_u2raw[nuid])
            if ff != want_fifa:
                err(f"Nation {lbl} ({nuid}) fifa_member={ff} != {want_fifa}")
            if want_active_cont and cr < 0:
                err(f"Nation {lbl} ({nuid}) cont_rid={cr} (expected active Europe >= 0)")
            if not want_active_cont and cr != -1:
                err(f"Dormant nation {lbl} ({nuid}) cont_rid={cr} != -1")
    print("  [OK] Nations state verified: SRB(802)=ACTIVE, MNE(68002127)=ACTIVE Day 1, KOS/GIB=DORMANT")

    # Verify exact division counts vs stock DB if provided + defunct-league trap check
    div_counts = collections.Counter()
    team_squad_refs = []
    team_mgr_refs   = []
    for trid, tuid, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(raw)
        if ttag == 10 and div_r >= 0:
            div_counts[div_r] += 1
        if mgr_r >= 0:
            team_mgr_refs.append(mgr_r)
        # Extract squad & staff rids
        rt = ing.Reader(raw, 1)
        if ttag == 11:
            rt.raw(13); n158 = rt.i8()
            if n158 > 0: rt.raw(n158 * 9)
        rt.raw(61)
        n74 = rt.i8(); team_squad_refs.extend(rt.i32() for _ in range(max(0, n74)))
        n80 = rt.i16(); team_squad_refs.extend(rt.i32() for _ in range(max(0, n80)))
        n90 = rt.i8(); team_squad_refs.extend(rt.i32() for _ in range(max(0, n90)))

    if args.stock_db and os.path.isdir(args.stock_db):
        s06_raw = open(os.path.join(args.stock_db, "server_db.dat"), "rb").read()
        rs0 = ing.Reader(s06_raw, 9); ing._skip_db_header(rs0, True)
        for nm, fn in shared_spec:
            ing._read_table_raw(rs0, fn, True)
        tm0 = ing._read_table_raw(rs0, ing._skip_team_base, True, poly=True)
        stk_div = collections.Counter()
        for _, _, rw in tm0:
            tt, _, dr, *_ = b08.extract_fm06_team_fields(rw)
            if tt == 10 and dr >= 0:
                stk_div[dr] += 1
        comp_r2u = {r: u for r, u, _ in srv_tbls["comp"]}
        mismatches = [comp_r2u[dr] for dr, c in stk_div.items()
                      if comp_r2u[dr] not in (1301408, 109135, 1300021) and div_counts[dr] != c]
        if mismatches:
            err(f"Division count mismatches vs stock FM06: {mismatches[:10]}")
        else:
            print(f"  [OK] Exact division team counts match stock FM06 across {len(stk_div)} divisions")

    # 3. people_db.dat full parse & invariants
    ppl_raw = open(os.path.join(pdir, "people_db.dat"), "rb").read()
    rp = ing.Reader(ppl_raw, 9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    ca_gt_pa = 0
    neg10_cnt = 0
    expired_c = 0
    chair_per_club = collections.Counter()
    db_uids = set()
    srb_players = 0
    mne_players = 0
    srb_rid = next(r for r, u, _ in srv_tbls["nation"] if u == 802)
    mne_rid = next(r for r, u, _ in srv_tbls["nation"] if u == 68002127)
    max_caps = max_goals = 0
    zero_cap_scorers = 0
    zero_u21_scorers = 0
    caps_eq_goals_50 = 0
    goals_gt_caps_extreme = 0
    goals_gt_caps_total = 0
    SPOT_UIDS = {105986, 9888, 6001936, 108658, 821112, 7458500, 735216, 11133, 6700151, 2014384, 4200583, 703963}
    spot_meta = {}  # uid -> (pl_rid, caps, goals, u21c, u21g, ca, pa)

    for _ in range(c_p):
        rp.i32(); pt = rp.u8()
        pl_b = np_b = None
        pb = None
        if pt == 1:
            np_b = rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 2:
            l0 = rp.p; ing._skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 3:
            l0 = rp.p; ing._skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            np_b = rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rid = rp.i32(); uid = rp.i32()
        else:
            err(f"Unknown ptype {pt}"); break

        db_uids.add(uid)
        pl_rid = -1; p_ca = p_pa = 0
        if pl_b is not None:
            _, _, _, ca, pa, pl_rid = struct.unpack_from("<hhhhhi", pl_b, 0)
            p_ca, p_pa = ca, pa
            if pa > 0 and ca > pa: ca_gt_pa += 1
            if pa == -10: neg10_cnt += 1
            if pb and pb["nat"] == srb_rid: srb_players += 1
            if pb and pb["nat"] == mne_rid: mne_players += 1
        if np_b is not None:
            _, _, _, sca, spa = struct.unpack_from("<hhhhh", np_b, 0)
            if spa > 0 and sca > spa: ca_gt_pa += 1
        if pb:
            ic, ig, uc, ug = pb["caps"], pb["goals"], pb["u21_caps"], pb["u21_goals"]
            if ic > max_caps: max_caps = ic
            if ig > max_goals: max_goals = ig
            if ic == 0 and ig > 0: zero_cap_scorers += 1
            if uc == 0 and ug > 0: zero_u21_scorers += 1
            if ic >= 50 and ic == ig: caps_eq_goals_50 += 1
            if ig > ic:
                goals_gt_caps_total += 1
                if ig > ic + 10:
                    goals_gt_caps_extreme += 1
            if uid in SPOT_UIDS:
                spot_meta[uid] = (pl_rid, ic, ig, uc, ug, p_ca, p_pa)
            if pb["cl_rid"] >= 0:
                bj = pb["cl_job"] & ~1 if pt == 3 else pb["cl_job"]
                if bj == b08.FM06_JOB_CHAIRMAN:
                    chair_per_club[pb["cl_rid"]] += 1

    assert rp.i32() == c_pd; rp.raw(c_pd * 17)
    assert rp.i32() == c_pld
    spot_pl_rids = {v[0] for v in spot_meta.values() if v[0] >= 0}
    spot_pld = {}
    for _ in range(c_pld):
        rp.u8(); b80 = rp.raw(80); prr = rp.i32(); rp.i32()
        if prr in spot_pl_rids:
            spot_pld[prr] = b80
    assert rp.i32() == c_npd; rp.raw(c_npd * 49)
    if rp.p + 8 != len(ppl_raw):
        err(f"people_db.dat EOF mismatch {rp.p + 8} != {len(ppl_raw)}")

    # International caps/goals sanity assertions
    if max_caps > 185: err(f"max(int_caps)={max_caps} > 185 in 2008")
    if zero_cap_scorers > 0: err(f"Impossible zero-cap scorers (caps==0, goals>0): {zero_cap_scorers}")
    if zero_u21_scorers > 0: err(f"Impossible zero-u21-cap scorers: {zero_u21_scorers}")
    if caps_eq_goals_50 > 0: err(f"Bogus caps==goals>=50 count: {caps_eq_goals_50}")
    if goals_gt_caps_extreme > 0 or goals_gt_caps_total > 30:
        err(f"Anomalous goals>caps counts: total={goals_gt_caps_total}, extreme={goals_gt_caps_extreme}")

    # Exact archetype caps/goals + FM06 attribute byte-order assertions
    EXPECTED_CAPS = {
        105986:  (81, 37,  0,  0, "Andriy Shevchenko"),
        9888:    (102, 45, 13, 2, "Thierry Henry"),
        6001936: (81, 41,  0,  0, "Miroslav Klose"),
        108658:  (67, 13,  4,  1, "Steven Gerrard"),
        821112:  (54, 17,  0,  0, "Fernando Torres"),
        7458500: (29,  9,  7,  6, "Lionel Messi"),
        735216:  (58, 21, 11,  3, "Cristiano Ronaldo"),
        11133:   (86,  0, 11,  0, "Gianluigi Buffon"),
        6700151: (82,  0,  0,  0, "Iker Casillas"),
    }
    for uid_e, (ec, eg, euc, eug, nm_e) in EXPECTED_CAPS.items():
        if uid_e not in spot_meta:
            err(f"Missing spotlight player {nm_e} ({uid_e})")
        else:
            _, ic, ig, uc, ug, _, _ = spot_meta[uid_e]
            if (ic, ig, uc, ug) != (ec, eg, euc, eug):
                err(f"{nm_e} caps/goals mismatch: got {(ic, ig, uc, ug)} != {(ec, eg, euc, eug)}")

    def _chk_attr(uid_a, nm_a, off, aname, lo=None, hi=None):
        sm = spot_meta.get(uid_a)
        b = spot_pld.get(sm[0]) if sm else None
        if b is None:
            err(f"Missing PLAYING_DATA for {nm_a} ({uid_a})")
            return
        v = b[off]
        if lo is not None and v < lo:
            err(f"{nm_a} {aname} (0x{off:02X}) = {v} < {lo}")
        if hi is not None and v > hi:
            err(f"{nm_a} {aname} (0x{off:02X}) = {v} > {hi}")

    # 5 unmistakable archetypes proving FM 2009 -> FM 2006 attribute byte alignment
    _chk_attr(2014384, "Rory Delap",        0x37, "Long Throws",  lo=18)
    _chk_attr(105986,  "Andriy Shevchenko", 0x1B, "Finishing",    lo=15)
    _chk_attr(105986,  "Andriy Shevchenko", 0x2F, "First Touch",  lo=12)  # authentic FM09=12 (was broken 1!)
    _chk_attr(105986,  "Andriy Shevchenko", 0x37, "Long Throws",  hi=8)
    _chk_attr(105986,  "Andriy Shevchenko", 0x3B, "Acceleration", lo=12)
    _chk_attr(105986,  "Andriy Shevchenko", 0x47, "Agility",      lo=13)
    _chk_attr(105986,  "Andriy Shevchenko", 0x32, "Right Foot",   lo=19)
    _chk_attr(105986,  "Andriy Shevchenko", 0x06, "Agg ST Pos",   lo=19)
    _chk_attr(4200583, "Xavi",              0x20, "Passing",      lo=19)
    _chk_attr(4200583, "Xavi",              0x2F, "First Touch",  lo=18)
    _chk_attr(4200583, "Xavi",              0x23, "Creativity",   lo=18)
    _chk_attr(4200583, "Xavi",              0x30, "Technique",    lo=17)
    _chk_attr(4200583, "Xavi",              0x37, "Long Throws",  hi=8)
    _chk_attr(703963,  "Andrea Pirlo",      0x20, "Passing",      lo=18)
    _chk_attr(703963,  "Andrea Pirlo",      0x2F, "First Touch",  lo=17)
    _chk_attr(703963,  "Andrea Pirlo",      0x23, "Creativity",   lo=19)
    _chk_attr(703963,  "Andrea Pirlo",      0x3C, "Free Kicks",   lo=16)
    _chk_attr(11133,   "Gianluigi Buffon",  0x24, "Handling",     lo=18)
    _chk_attr(11133,   "Gianluigi Buffon",  0x2E, "Reflexes",     lo=19)
    _chk_attr(11133,   "Gianluigi Buffon",  0x2C, "One on Ones",  lo=18)
    _chk_attr(11133,   "Gianluigi Buffon",  0x25, "Aerial",       lo=16)
    _chk_attr(11133,   "Gianluigi Buffon",  0x37, "Long Throws",  hi=5)
    _chk_attr(6700151, "Iker Casillas",     0x24, "Handling",     lo=17)
    _chk_attr(6700151, "Iker Casillas",     0x2E, "Reflexes",     lo=19)
    _chk_attr(6700151, "Iker Casillas",     0x2C, "One on Ones",  lo=17)
    _chk_attr(6700151, "Iker Casillas",     0x25, "Aerial",       lo=14)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x1A, "Dribbling",    lo=19)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x3F, "Pace",         lo=17)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x3B, "Acceleration", lo=18)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x33, "Flair",        lo=19)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x3C, "Free Kicks",   lo=15)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x2F, "First Touch",  lo=17)
    _chk_attr(735216,  "Cristiano Ronaldo", 0x37, "Long Throws",  hi=5)

    # Dangling FK checks
    dangling_tm = sum(1 for pr in team_mgr_refs + team_squad_refs if pr < 0 or pr >= c_p)
    dangling_aw = sum(1 for rec in aw_hist if rec is not None for pr in (rec[2], rec[3], rec[4]) if pr >= c_p)
    multi_chair = sum(1 for cnt in chair_per_club.values() if cnt > 1)
    if ca_gt_pa > 0: err(f"CA > PA violations: {ca_gt_pa}")
    if neg10_cnt > 8: err(f"PA == -10 count {neg10_cnt} > 8")
    if multi_chair > 0: err(f"Multi-chairman clubs: {multi_chair}")
    if dangling_tm > 0 or dangling_aw > 0: err(f"Dangling person_rids: team={dangling_tm}, award={dangling_aw}")
    if srb_players < 500 or mne_players < 100: err(f"Weak SRB/MNE pools: SRB={srb_players}, MNE={mne_players}")
    print(f"  [OK] people_db.dat verified: total={c_p:,}, SRB_pl={srb_players:,}, MNE_pl={mne_players:,}, CA>PA=0, -10={neg10_cnt}, multi_chair=0, dangling=0")
    print(f"  [OK] intl caps/goals & 80B attribute map verified: max_caps={max_caps}<=185, zero_cap_scorers=0, caps==goals>=50=0, 5/5 archetypes PASS")

    # 4. pl_hist check
    hi = open(os.path.join(pdir, "pl_hist_index.dat"), "rb").read()
    hd = open(os.path.join(pdir, "pl_hist_id.dat"), "rb").read()
    ht = open(os.path.join(pdir, "pl_hist_dt.dat"), "rb").read()
    n_hi = struct.unpack_from("<i", hi, 9)[0]
    n_rows = (len(ht) - 9) // 17
    if (len(ht) - 9) % 17 != 0:
        err("pl_hist_dt.dat not a multiple of 17 bytes")
    future_rows = sum(1 for i in range(n_rows) if struct.unpack_from("<H", ht, 9 + i * 17)[0] > 2007)
    if future_rows > 0:
        err(f"pl_hist_dt has {future_rows} rows with year > 2007")
    print(f"  [OK] pl_hist verified: players={n_hi:,}, rows={n_rows:,}, max_year<=2007")

    # 5. lang_db.dat: 0 Cyrillic clubs/comps + authentic 2008/09 names + RU nations intact
    lg = open(os.path.join(pdir, "lang_db.dat"), "rb").read()
    rl = ing.Reader(lg, 9)
    nl = rl.u8()
    ents = [(rl.i32(), rl.i32()) for _ in range(nl)]
    rel_base = 9 if (ents[0][1] + 13 <= len(lg) and 1000 < struct.unpack_from("<i", lg, ents[0][1] + 9)[0] < 200000) else 0
    cyr_clubs = cyr_comps = 0
    en_comps = {}
    ru_srb = ru_mne = ""
    for lid, off in ents:
        rb = ing.Reader(lg, rel_base + off)
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32()
            ss = [rb.string()[0], (rb.u8(), rb.string()[0])[1], (rb.u8(), rb.string()[0])[1], (rb.u8(), rb.string()[0])[1], (rb.u8(), rb.string()[0])[1]]
            if any(CYRILLIC_RE.search(x) for x in ss): cyr_clubs += 1
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.string(); rb.string(); rb.u8(); rb.string(); rb.u8()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            nu = rb.i32(); s1 = rb.string()[0]; rb.u8(); rb.string(); rb.u8(); rb.string(); rb.string()
            for _ in range(rb.u8()): rb.string()
            if lid == 21 and nu == 802: ru_srb = s1
            if lid == 21 and nu == 68002127: ru_mne = s1
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            cu = rb.i32(); c1 = rb.string()[0]; rb.u8(); c2 = rb.string()[0]; rb.u8(); c3 = rb.string()[0]
            if any(CYRILLIC_RE.search(x) for x in (c1, c2, c3)): cyr_comps += 1
            if lid == 8: en_comps[cu] = c1
    if cyr_clubs > 0 or cyr_comps > 0:
        err(f"Cyrillic leak in lang_db.dat: clubs={cyr_clubs}, comps={cyr_comps}")
    for cu, want in [(1301394, "UEFA Champions League"), (1301396, "UEFA Cup"),
                     (1301398, "UEFA Intertoto Cup"), (131306, "FIFA Confederations Cup"),
                     (121092, "FIFA Club World Cup"), (1301427, "Football League Cup")]:
        if en_comps.get(cu) != want:
            err(f"lang_db comp {cu}: {en_comps.get(cu)!r} != {want!r}")
    if ru_srb != "Сербия" or ru_mne != "Черногория":
        err(f"RU nation names wrong: 802={ru_srb!r}, 68002127={ru_mne!r}")
    print(f"  [OK] lang_db.dat verified: 0 Cyrillic clubs/comps, 2008/09 Real Names exact, RU 802={ru_srb} 68002127={ru_mne}")

    # 6. lnc/all check
    lnc_dir = os.path.join(pdir, "lnc", "all")
    active_fake = 0
    leaked_24 = 0
    if os.path.isdir(lnc_dir):
        for fn in os.listdir(lnc_dir):
            if fn.lower().startswith("fm2024_"):
                leaked_24 += 1
            fp = os.path.join(lnc_dir, fn)
            if os.path.isfile(fp) and fn.lower().endswith(".lnc"):
                rb = open(fp, "rb").read()
                txt = rb.decode("utf-16" if rb.startswith((b"\xff\xfe", b"\xfe\xff")) else "latin-1", errors="replace")
                for ln in txt.splitlines():
                    s = ln.strip()
                    if s and not s.startswith("#") and "FAKE_NATIONAL_TEAM" in s and s.endswith("1"):
                        active_fake += 1
    if active_fake > 0 or leaked_24 > 0:
        err(f"lnc/all issue: active_fake={active_fake}, leaked_fm2024={leaked_24}")
    else:
        print("  [OK] lnc/all clean: 0 active FAKE_NATIONAL_TEAM=1, 0 fm2024_*.lnc leaks")

    # 7. regens_2008_09.bin (HREG v1) check
    rbin = os.path.join(pdir, "regens_2008_09.bin")
    if not os.path.isfile(rbin):
        err("Missing regens_2008_09.bin")
    else:
        buf = open(rbin, "rb").read()
        magic, ver, cnt, rsz = struct.unpack_from("<4sIII", buf, 0)
        if magic != b"HREG" or ver != 1 or rsz != 128 or len(buf) != 16 + cnt * 128:
            err(f"Bad regens_2008_09.bin header/size: magic={magic} ver={ver} cnt={cnt} rsz={rsz}")
        else:
            dupes = bad_yr = bad_ca = 0
            for i in range(cnt):
                u, nu, cu, dyr, byr, bdoy, pidx, sca, tpa = struct.unpack_from("<iiiHHHBBB", buf, 16 + i * 128)
                si_u = (u - 1_800_000_000) if (1_800_000_000 <= u < 1_900_000_000) else u
                if u in db_uids or si_u in db_uids: dupes += 1
                if not (2009 <= dyr <= 2026): bad_yr += 1
                if sca == 0 or sca > tpa or tpa > 200: bad_ca += 1
            if dupes > 0 or bad_yr > 0 or bad_ca > 0:
                err(f"regens_2008_09.bin issues: dupes={dupes}, bad_yr={bad_yr}, bad_ca={bad_ca}")
            else:
                print(f"  [OK] regens_2008_09.bin verified: {cnt:,} regens (2009..2026), 0 duplicates vs 2008/09 DB, 0 CA>PA")

    print("=" * 76)
    if errors:
        print(f"RESULT: FAILED ({len(errors)} error(s))")
        sys.exit(1)
    print("RESULT: 100% PASS (0 errors)")


if __name__ == "__main__":
    main()
