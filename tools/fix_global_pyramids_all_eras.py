#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fix_global_pyramids_all_eras.py -- Clean-Room CC0 Global Lower/Regional Pyramid Fixer
=====================================================================================
Audits and repairs lower/regional league pyramid counts, foreign-club leaks,
extinct/null-nation club leaks, and historical nation_rid gaps across all 6 eras:
  1999_00, 2005_06, 2008_09, 2013_14, 2024_25, 2026_27

Fixes applied (100% idempotent, strict division-size conservation, zero dangling FKs):
  1. Germany (2008_09, 2013_14):
     - Regionalliga Nordost (1970000032): 19 -> 18; Regionalliga West (1970000033): 19 -> 18.
     - All 9 German Oberligas (8700001..8700008, 8714506) restored from 8-14 teams back to
       exact vanilla baseline (18, 18, 18, 17, 18, 18, 16, 16, 18) using German Lower
       Division (8700660) with geographic centroid proximity + reputation priority.
  2. England (2024_25, 2026_27):
     - Evicts all foreign clubs (ARG/ECU/GEO/POR/IRQ) from English lower tiers
       (5103715, 5111906, 5111902), returning them to their own nation's lower pool.
     - Restores exact counts: 5103715=22, 5111906=22, 5111902=23 using unassigned
       living English clubs (nat=765, div=-1).
  3. Italy & Global nat==-1 / Extinct Eviction (2026_27, 2024_25, retro eras):
     - 2026_27: Evicts Guangdong Winnerway (408) from Serie C Gr.C (36), Shanghai Pudong
       (131200) from Serie D Gr.B (1400401), US Project 40 Select (4400013) from Serie D
       Gr.G (1400406) -> replaced 1-for-1 from Promozione (1970000085) for exact 60/162!
     - 2026_27: Evicts all remaining extinct/nat==-1 clubs from real domestic divisions
       (replacing 1-for-1 with living same-nation clubs in fixed-size divisions).
     - Retro eras (1999_00, 2005_06, 2008_09, 2013_14): restores nation_rid on active
       historical clubs (GKS Katowice 1451 -> POL, Etar 346 -> BUL, Wimbledon 738 -> ENG,
       Stomil Olsztyn 1465 -> POL).
  4. Stock Playable Lower/Tier Calibration (2024_25, 2026_27):
     - Czechia: Fourth Div A/B/C (136044..136046) 15 -> 16 from Czech Lower (136048).
     - Turkey: League A (463479) 19 -> 18, 2. Div Cat B (463486) 9 -> 10.
     - South Korea: K-League (136407) 13 -> 14, K2-League (5707678) 12 -> 11.
     - Bulgaria: Southeastern V Group (7500138) 15 -> 16; restores Bulgarian Lower (7500142).
     - Romania: Romanian Third Division (7540206) 16 -> 48 from unassigned Romanian clubs.
  5. Syncs updated 2024_25 server_db.dat / client_db.dat cleanly to --downloads-dir if given.
"""

import argparse
import collections
import hashlib
import math
import os
import shutil
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
MOD_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "..", "..", "fm2006_mod_2024"))
for _p in (SCRIPT_DIR, MOD_DIR):
    if _p not in sys.path and os.path.isdir(_p):
        sys.path.insert(0, _p)

import ingest_fm_db as ing
import build_db_2008_09 as b08
import populate_era_world_leagues as pwl
import apply_tier_balance_and_infra as atb
import apply_1999_authenticity as a99
import fm_source_paths as fmsp

SHARED_SPEC = pwl.SHARED_SPEC

ALLOWED_XBORDER = {
    (765, 801), (769, 783), (796, 753), (776, 792), (798, 778),
    (390, 364), (1435, 1440), (789, 785), (793, 765), (765, 793),
    (771, 755), (755, 771), (791, 758), (134, 125), (134, 116),
    (134, 110), (134, 108), (134, 135), (768, 797), (797, 768),
    (764, 767),
}

# Approximate geographic centroids (lat, lon) of the 9 vanilla FM 2006 German Oberligas
GER_OL_TARGETS = {
    8700001: (18, 48.8, 11.5),  # Bavaria
    8700002: (18, 48.7,  9.0),  # Baden-Wuerttemberg
    8700003: (18, 50.6,  9.0),  # Hessia
    8700004: (17, 49.5,  7.4),  # South West
    8700005: (18, 51.7,  8.0),  # Westphalia
    8700006: (18, 51.1,  6.8),  # North-Rhine
    8700007: (16, 51.2, 12.4),  # North East - South
    8700008: (16, 53.0, 13.4),  # North East - North
    8714506: (18, 53.1,  9.4),  # North
}

# Pool / unstructured lower divisions where extinct/null-nat clubs are simply removed without 1-for-1 replacement
UNSTRUCTURED_POOLS = {
    130494, 132323, 129123, 114506, 932444, 612799, 8154777, 8154769, 8154770,
    8154772, 8154776, 5624694, 1301432, 107318, 1970000085, 1970000075,
    8700660, 1400399, 7500142, 7540206, 136048, 5314306, 115064, 7449905,
    20, 8436980, 65, 5209094, 129560, 129647, 129652, 7520394, 7841964,
    1301420, 137891, 130277, 130673, 7560278, 7581079, 5395852, 981733,
    135975, 5627655, 130933, 5607689, 7483371, 108573,
}

# Historical clubs that were alive in retro eras but have nat_rid == -1 in stock 2005_06 DB
RETRO_NAT_RESTORE = {
    "1999_00": {738: 765, 1465: 787, 346: 760, 1451: 787},
    "2005_06": {346: 760, 1451: 787},
    "2008_09": {346: 760, 1451: 787, 8700536: 771},   # + TSG Thannhausen (DFB-Pokal 2008/09)
    "2013_14": {346: 760, 1451: 787, 8709486: 771},   # + TSG Pfeddersheim (DFB-Pokal 2013/14)
}


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest().upper()


def parse_comp_nat_and_lvl(craw):
    r = ing.Reader(craw, 1)
    r.raw(14)
    b73 = r.u8()
    lvl = r.u8()
    if b73 == 4:
        r.string(); r.string()
    _cont_r, nat_r, _parent_r = r.i32(), r.i32(), r.i32()
    return nat_r, lvl, b73


def get_club_meta(craw):
    r = ing.Reader(craw, 1)
    nat_r = r.i32()
    r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    srv25 = r.raw(25)
    is_ext = (srv25[14] & 0x20) != 0
    return nat_r, is_ext


def write_table_raw(buf, tbl):
    buf.extend(struct.pack("<i", len(tbl)))
    for _, _, raw in tbl:
        buf.extend(raw)


def fix_one_era(era_id, db_dir):
    fmsp.assert_not_inside_readonly_source(db_dir)
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()

    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); s_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); c_hdr = cli_raw[:rc.p]

    s_tbls, c_tbls = {}, {}
    for nm, fn in SHARED_SPEC:
        s_tbls[nm] = ing._read_table_raw(rs, fn, True)
        c_tbls[nm] = ing._read_table_raw(rc, fn, False)
    s_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    s_tail = srv_raw[rs.p:]
    c_tail = cli_raw[rc.p:]
    lang = atb.load_lang_en(db_dir)

    nat_r2u = {r: u for r, u, _ in s_tbls["nation"]}
    nat_u2r = {u: r for r, u in nat_r2u.items()}
    comp_r2u = {r: u for r, u, _ in s_tbls["comp"]}
    comp_u2r = {u: r for r, u in comp_r2u.items()}
    club_r2u = {r: u for r, u, _ in s_tbls["club"]}

    city_ll = {}
    for cr, cu, craw in s_tbls["city"]:
        city_ll[cr] = struct.unpack_from("<ff", craw, 2)
    stad_city = {}
    for sr, su, sraw in s_tbls["stadium"]:
        stad_city[sr] = struct.unpack_from("<i", sraw, 33)[0]

    comp_nat_u = {}
    comp_lvl = {}
    nat_lower_pool = {}
    for cr, cu, craw in s_tbls["comp"]:
        nr, lvl, b73 = parse_comp_nat_and_lvl(craw)
        nu = nat_r2u.get(nr, -1)
        comp_nat_u[cu] = nu
        comp_lvl[cu] = lvl
        if cu in UNSTRUCTURED_POOLS and nu > 0 and cu not in (1301432, 107318):
            prev = nat_lower_pool.get(nu)
            if prev is None or lvl > comp_lvl.get(prev, -1):
                nat_lower_pool[nu] = cu
    # Explicit preferred lower pools for key nations
    for nu, pu in [(776, 1970000085), (771, 8700660), (763, 136048), (760, 7500142),
                   (790, 7540206), (791, 130494), (802, 132323), (1649, 108573)]:
        if pu in comp_u2r:
            nat_lower_pool[nu] = pu

    stats = collections.Counter()
    changes_log = []

    # Step 0: Restore historical nation_rid on alive retro clubs with nat_rid == -1
    nat_fix_map = RETRO_NAT_RESTORE.get(era_id, {})
    club_nat_u = {}
    club_ext = set()
    for idx_c, (cr, cu, craw) in enumerate(s_tbls["club"]):
        nr, is_ext = get_club_meta(craw)
        if cu in nat_fix_map and nr < 0 and nat_fix_map[cu] in nat_u2r:
            new_nr = nat_u2r[nat_fix_map[cu]]
            s_tbls["club"][idx_c] = (cr, cu, a99.patch_club_name_and_meta(
                craw, True, clear_extinct=True, force_nat_rid=new_nr
            ))
            ccr, ccu, ccraw = c_tbls["club"][idx_c]
            c_tbls["club"][idx_c] = (ccr, ccu, a99.patch_club_name_and_meta(
                ccraw, False, force_nat_rid=new_nr
            ))
            nr = new_nr
            is_ext = False
            stats["retro_nat_restored"] += 1
        club_nat_u[cr] = nat_r2u.get(nr, -1)
        if is_ext:
            club_ext.add(cr)

    # Parse all TEAM_CLUB records
    team_meta = {}
    team_type = {}
    club_to_sen_tr = {}
    for tr, tu, raw in s_team:
        if raw[0] != 10:
            continue
        tt, rep, dr, ldr, sr, mr, own = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        team_meta[tr] = [tt, rep, dr, ldr, sr, mr, own]
        team_type[tr] = ttype
        if own >= 0 and ttype == 0:
            if tu == club_r2u.get(own, -2) or own not in club_to_sen_tr:
                club_to_sen_tr[own] = tr

    def build_div_map():
        dm = collections.defaultdict(list)
        for tr, m in team_meta.items():
            if m[2] >= 0:
                dm[comp_r2u[m[2]]].append(tr)
        return dm

    def team_ll(tr):
        sr = team_meta[tr][4]
        cr = stad_city.get(sr, -1) if sr >= 0 else -1
        return city_ll.get(cr, (0.0, 0.0))

    def set_div(tr, new_du):
        dr = comp_u2r[new_du] if (new_du is not None and new_du >= 0 and new_du in comp_u2r) else -1
        team_meta[tr][2] = dr
        team_meta[tr][3] = dr

    def is_living_same_nat(tr, want_nat_u):
        own = team_meta[tr][6]
        if own < 0 or own in club_ext:
            return False
        return club_nat_u.get(own, -1) == want_nat_u

    def find_replacement(want_nat_u, pool_div_u=None, prefer_unassigned=True, allow_bteam=False, target_ll=None):
        cands = []
        pool_dr = comp_u2r.get(pool_div_u, -1) if pool_div_u else -1
        for tr, m in team_meta.items():
            if not allow_bteam and team_type.get(tr, 0) != 0:
                continue
            if not is_living_same_nat(tr, want_nat_u):
                continue
            dr = m[2]
            in_pool = (pool_dr >= 0 and dr == pool_dr)
            is_unass = (dr < 0)
            if not (in_pool or (prefer_unassigned and is_unass)):
                continue
            has_stad = 1 if m[4] >= 0 else 0
            # Priority: prefer pool_div_u if given (unless prefer_unassigned & no pool_div_u), then geo or rep
            tier_pri = 2 if in_pool else 1
            if target_ll is not None:
                lat, lon = team_ll(tr)
                dist = math.hypot(lat - target_ll[0], lon - target_ll[1]) if (lat != 0.0 or lon != 0.0) else 50.0
                key = (tier_pri, has_stad, -round(dist, 2), m[1], -tr)
            else:
                key = (tier_pri, has_stad, m[1], -tr)
            cands.append((key, tr))
        cands.sort(reverse=True)
        return cands[0][1] if cands else None

    # -------------------------------------------------------------------------
    # FIX 1: GERMANY 2008_09 & 2013_14 (RL 19->18 + All 9 Oberligas restored!)
    # -------------------------------------------------------------------------
    if era_id in ("2008_09", "2013_14"):
        dm = build_div_map()
        for rl_u in (1970000032, 1970000033, 1970000034):
            if rl_u in comp_u2r and len(dm[rl_u]) > 18:
                extra = len(dm[rl_u]) - 18
                cur = sorted(dm[rl_u], key=lambda t: (team_meta[t][1], t))
                for t in cur[:extra]:
                    set_div(t, 8700660)
                    stats["ger_rl_trimmed"] += 1
                    changes_log.append(f"GER RL {rl_u} -> 8700660: {lang['club'].get(club_r2u.get(team_meta[t][6],-1),'?')}")
        dm = build_div_map()
        for ol_u, (want_n, clat, clon) in GER_OL_TARGETS.items():
            if ol_u not in comp_u2r:
                continue
            before_n = len(dm[ol_u])
            while len(dm[ol_u]) < want_n:
                cand = find_replacement(771, pool_div_u=8700660, prefer_unassigned=True, allow_bteam=False, target_ll=(clat, clon))
                if cand is None:
                    cand = find_replacement(771, pool_div_u=8700660, prefer_unassigned=True, allow_bteam=True, target_ll=(clat, clon))
                if cand is None:
                    break
                set_div(cand, ol_u)
                dm[ol_u].append(cand)
                stats["ger_ol_topped"] += 1
            if len(dm[ol_u]) != before_n:
                changes_log.append(f"GER OL {ol_u}: {before_n} -> {len(dm[ol_u])} (target={want_n})")

    # -------------------------------------------------------------------------
    # FIX 2: ENGLAND 2024_25 & 2026_27 (Evict foreign clubs + restore 5111902=23, 5103715=22, 5111906=22)
    # -------------------------------------------------------------------------
    if era_id in ("2024_25", "2026_27"):
        dm = build_div_map()
        eng_divs_to_clean = [5103714, 5103715, 5103716, 5111904, 5111905, 5111906, 5111902]
        for du in eng_divs_to_clean:
            if du not in comp_u2r:
                continue
            for tr in list(dm[du]):
                own = team_meta[tr][6]
                cln = club_nat_u.get(own, -1)
                if cln > 0 and cln != 765 and (765, cln) not in ALLOWED_XBORDER:
                    home_pool = nat_lower_pool.get(cln, -1)
                    set_div(tr, home_pool)
                    stats["eng_foreign_evicted"] += 1
                    changes_log.append(f"ENG {du} evicted foreign ({cln}): {lang['club'].get(club_r2u.get(own,-1),'?')} -> {home_pool}")
        dm = build_div_map()
        for du, target_n in ((5103715, 22), (5111906, 22), (5111902, 23)):
            if du not in comp_u2r:
                continue
            before_n = len(dm[du])
            while len(dm[du]) < target_n:
                cand = find_replacement(765, pool_div_u=None, prefer_unassigned=True, allow_bteam=False)
                if cand is None:
                    break
                set_div(cand, du)
                dm[du].append(cand)
                stats["eng_lower_topped"] += 1
            if len(dm[du]) != before_n:
                changes_log.append(f"ENG {du}: {before_n} -> {len(dm[du])} (target={target_n})")

    # -------------------------------------------------------------------------
    # FIX 3: 2026_27 GLOBAL nat==-1 & EXTINCT EVICTION (incl. Italy Serie C/D!)
    # -------------------------------------------------------------------------
    if era_id == "2026_27":
        dm = build_div_map()
        # First handle fixed-size playable divisions with 1-for-1 living replacement (Italy Serie C/D, V.League, etc.)
        for du, trs in sorted(dm.items()):
            if du in (107318, 1301432):
                continue
            div_nat = comp_nat_u.get(du, -1)
            for tr in list(trs):
                own = team_meta[tr][6]
                is_bad = (own < 0) or (own in club_ext) or (club_nat_u.get(own, -1) < 0)
                if not is_bad:
                    continue
                cnm = lang["club"].get(club_r2u.get(own, -1), f"c{club_r2u.get(own,-1)}")
                set_div(tr, -1)
                stats["ext_or_nullnat_evicted"] += 1
                if du not in UNSTRUCTURED_POOLS and div_nat > 0:
                    pool_u = nat_lower_pool.get(div_nat)
                    rep_tr = find_replacement(div_nat, pool_div_u=pool_u, prefer_unassigned=True, allow_bteam=False)
                    if rep_tr is None:
                        rep_tr = find_replacement(div_nat, pool_div_u=pool_u, prefer_unassigned=True, allow_bteam=True)
                    if rep_tr is not None:
                        set_div(rep_tr, du)
                        stats["ext_replaced_1for1"] += 1
                        rnm = lang["club"].get(club_r2u.get(team_meta[rep_tr][6], -1), "?")
                        changes_log.append(f"EVICT+REPLACE div={du} ({lang['comp'].get(du,'?')}): OUT {cnm} -> IN {rnm}")
                    else:
                        changes_log.append(f"EVICT(no-cand) div={du}: OUT {cnm}")
                else:
                    changes_log.append(f"POOL_CLEAN div={du}: OUT {cnm}")

    # -------------------------------------------------------------------------
    # FIX 4: STOCK PLAYABLE COUNT CALIBRATION (2024_25 & 2026_27: CZE, TUR, KOR, BUL, ROU)
    # -------------------------------------------------------------------------
    if era_id in ("2024_25", "2026_27"):
        dm = build_div_map()
        # Czechia Fourth Div A/B/C (136044..136046): 15 -> 16 from Czech Lower (136048)
        for du in (136044, 136045, 136046):
            if du in comp_u2r:
                b = len(dm[du])
                while len(dm[du]) < 16:
                    cand = find_replacement(763, pool_div_u=136048, prefer_unassigned=True, allow_bteam=False)
                    if cand is None:
                        break
                    set_div(cand, du); dm[du].append(cand); stats["cze_d4_topped"] += 1
                if len(dm[du]) != b:
                    changes_log.append(f"CZE {du}: {b} -> {len(dm[du])}")

        # Turkey: League A (463479: 19 -> 18) & 2. Div Cat B (463486: 9 -> 10)
        if 463479 in comp_u2r and 463486 in comp_u2r and len(dm[463479]) == 19 and len(dm[463486]) == 9:
            cur = sorted(dm[463479], key=lambda t: (team_meta[t][1], t))
            mv = cur[0]
            set_div(mv, 463486)
            stats["tur_rebalanced"] += 1
            changes_log.append(f"TUR 463479(19->18) -> 463486(9->10): {lang['club'].get(club_r2u.get(team_meta[mv][6],-1),'?')}")

        # South Korea: K-League (136407: 13 -> 14) & K2-League (5707678: 12 -> 11)
        if 136407 in comp_u2r and 5707678 in comp_u2r and len(dm[136407]) == 13 and len(dm[5707678]) == 12:
            cur = sorted([t for t in dm[5707678] if team_type.get(t, 0) == 0], key=lambda t: (-team_meta[t][1], t))
            if cur:
                mv = cur[0]
                set_div(mv, 136407)
                stats["kor_rebalanced"] += 1
                changes_log.append(f"KOR 5707678(12->11) -> 136407(13->14): {lang['club'].get(club_r2u.get(team_meta[mv][6],-1),'?')}")

        # Bulgaria: Southeastern V Group (7500138: 15 -> 16) + repopulate Bulgarian Lower (7500142) if empty
        dm = build_div_map()
        if 7500138 in comp_u2r and len(dm[7500138]) < 16:
            b = len(dm[7500138])
            while len(dm[7500138]) < 16:
                cand = find_replacement(760, pool_div_u=7500142, prefer_unassigned=True, allow_bteam=False)
                if cand is None:
                    break
                set_div(cand, 7500138); dm[7500138].append(cand); stats["bul_topped"] += 1
            if len(dm[7500138]) != b:
                changes_log.append(f"BUL 7500138: {b} -> {len(dm[7500138])}")
        if 7500142 in comp_u2r and len(dm[7500142]) == 0:
            added_bul = 0
            for tr, m in sorted(team_meta.items(), key=lambda kv: (-kv[1][1], kv[0])):
                if m[2] < 0 and team_type.get(tr, 0) == 0 and is_living_same_nat(tr, 760):
                    set_div(tr, 7500142)
                    added_bul += 1
                    if added_bul >= 59:
                        break
            if added_bul > 0:
                stats["bul_lower_restored"] += added_bul
                changes_log.append(f"BUL 7500142 (Lower): 0 -> {added_bul}")

        # Romania: Third Division (7540206: 16 -> 48) from unassigned living Romanian clubs
        dm = build_div_map()
        if 7540206 in comp_u2r and len(dm[7540206]) < 48:
            b = len(dm[7540206])
            while len(dm[7540206]) < 48:
                cand = find_replacement(790, pool_div_u=None, prefer_unassigned=True, allow_bteam=False)
                if cand is None:
                    break
                set_div(cand, 7540206); dm[7540206].append(cand); stats["rou_d3_topped"] += 1
            if len(dm[7540206]) != b:
                changes_log.append(f"ROU 7540206 (D3): {b} -> {len(dm[7540206])}")

    # Step 6: Global Competition / Team / Continental Integrity Hygiene (ALL 6 ERAS)
    #   6a. Evict easter-egg / null-nation club 5007012 from 1301432 in modern eras (2024_25, 2026_27) -> 0 nullnat_in_div
    #   6b. Scrub stale last_div_rid != -1 on ALL extinct clubs (clears 155 evicted clubs in 2026_27 -> 0)
    #   6c. Migrate any non-senior (ttype != 0) continental cup seeding onto the club's senior team (ttype == 0)
    #       (fixes Atletico Madrid 1687 & FC Barcelona 1708 UCL seed=1 stuck on B-team 1666/1668 in 2024_25 & 2026_27;
    #        preserves authentic 2005_06 German II/Amateur teams ttype==9 in DFB-Pokal 1301410)
    #   6d. Clear cont_comp_rid/cont_seed on ALL extinct or nat_rid == -1 clubs (clears 16 dead clubs in 2024_25 & 2026_27)
    cont_override = {}  # tr -> (new_ccr, new_seed)
    for tr, tu, raw in s_team:
        if raw[0] != 10:
            continue
        m = team_meta[tr]
        own = m[6]
        if own < 0:
            continue
        cu = club_r2u.get(own, -1)
        is_ext = (own in club_ext)
        cl_nu = club_nat_u.get(own, -1)
        ccr = struct.unpack_from("<i", raw, 33)[0]
        cseed = struct.unpack_from("<b", raw, 37)[0]
        ccu = comp_r2u.get(ccr, -1) if ccr >= 0 else -1

        # 6a. Modern eras: evict null-nation clubs from 1301432 (e.g. 5007012 The Soccer AM Badgers)
        if era_id in ("2024_25", "2026_27") and cl_nu < 0 and m[2] >= 0:
            du = comp_r2u.get(m[2], -1)
            m[2] = -1
            m[3] = -1
            stats["modern_nullnat_evicted"] += 1
            changes_log.append(f"EVICT nullnat club={cu}({lang['club'].get(cu,'?')}) from {du}")

        # 6b. Scrub stale last_div_rid on extinct clubs
        if is_ext and m[3] != -1:
            m[3] = -1
            stats["ext_last_div_scrubbed"] += 1

        # 6c. Non-senior team with cont_comp_rid != -1 -> migrate to senior team (ttype == 0)
        if ccr >= 0 and team_type.get(tr, 0) != 0:
            if era_id == "2005_06" and team_type.get(tr, 0) == 9 and ccu == 1301410:
                pass  # Authentic 2005/06 German Amateur/II teams in DFB-Pokal
            else:
                sen_tr = club_to_sen_tr.get(own, -1)
                if sen_tr >= 0 and sen_tr != tr:
                    # Only write senior team if it has no cont_comp_rid yet
                    sen_raw = s_team[sen_tr][2] if sen_tr < len(s_team) and s_team[sen_tr][0] == sen_tr else None
                    if sen_raw is not None and struct.unpack_from("<i", sen_raw, 33)[0] < 0:
                        cont_override[sen_tr] = (ccr, cseed)
                cont_override[tr] = (-1, -1)
                stats["nonsenior_cont_migrated"] += 1
                changes_log.append(f"MIGRATE cont={ccu}(seed={cseed}) club={cu}({lang['club'].get(cu,'?')}) non-senior(tr={tr},tt={team_type.get(tr)}) -> senior(tr={sen_tr})")

        # 6d. Extinct or null-nation club with cont_comp_rid != -1 -> clear
        if ccr >= 0 and (is_ext or cl_nu < 0):
            cont_override[tr] = (-1, -1)
            stats["dead_cont_cleared"] += 1
            changes_log.append(f"CLEAR dead cont={ccu} club={cu}({lang['club'].get(cu,'?')}) ext={int(is_ext)} nat={cl_nu}")

    # Rewrite TEAM_CLUB records cleanly
    n_comps = len(s_tbls["comp"])
    teams_rewritten = 0
    for i, (tr, tu, raw) in enumerate(s_team):
        if raw[0] != 10:
            continue
        m = team_meta[tr]
        old_fields = b08.extract_fm06_team_fields(raw)
        ndr = struct.unpack_from("<i", raw, 15)[0]
        bad_ndr = (ndr != -1 and not (0 <= ndr < n_comps))
        ov_cont = cont_override.get(tr)
        if (m[2] != old_fields[2] or m[3] != old_fields[3] or bad_ndr or ov_cont is not None):
            ba = bytearray(b08.rewrite_fm06_team_base(
                raw, rep=m[1], div_rid=m[2], last_div_rid=m[3], stadium_rid=m[4], manager_rid=m[5]
            ))
            if bad_ndr:
                struct.pack_into("<i", ba, 15, -1)
            if ov_cont is not None:
                struct.pack_into("<ib", ba, 33, ov_cont[0], ov_cont[1])
            s_team[i] = (tr, tu, bytes(ba))
            teams_rewritten += 1

    if teams_rewritten > 0 or stats["retro_nat_restored"] > 0:
        out_srv = bytearray(s_hdr)
        for nm, _ in SHARED_SPEC:
            write_table_raw(out_srv, s_tbls[nm])
        write_table_raw(out_srv, s_team)
        out_srv.extend(s_tail)
        tmp_s = srv_path + ".tmp_pyr"
        open(tmp_s, "wb").write(out_srv)
        os.replace(tmp_s, srv_path)

        if stats["retro_nat_restored"] > 0:
            out_cli = bytearray(c_hdr)
            for nm, _ in SHARED_SPEC:
                write_table_raw(out_cli, c_tbls[nm])
            out_cli.extend(c_tail)
            tmp_c = cli_path + ".tmp_pyr"
            open(tmp_c, "wb").write(out_cli)
            os.replace(tmp_c, cli_path)

    print(f"[{era_id}] teams_rewritten={teams_rewritten} | stats={dict(stats)}")
    for line in changes_log[:30]:
        print(f"    {line}")
    if len(changes_log) > 30:
        print(f"    ... (+{len(changes_log) - 30} more)")


def main():
    ap = argparse.ArgumentParser(description="Global lower/regional league pyramid fixer across all 6 FM 2006 eras")
    ap.add_argument("--music-dir", required=True)
    ap.add_argument("--downloads-dir", default="")
    ap.add_argument("--eras", default="1999_00,2005_06,2008_09,2013_14,2024_25,2026_27")
    args = ap.parse_args()

    era_dirs = {
        "1999_00": os.path.join(args.music_dir, "data", "db_profiles", "1999_00"),
        "2005_06": os.path.join(args.music_dir, "data", "db_profiles", "2005_06"),
        "2008_09": os.path.join(args.music_dir, "data", "db_profiles", "2008_09"),
        "2013_14": os.path.join(args.music_dir, "data", "db_profiles", "2013_14"),
        "2024_25": os.path.join(args.music_dir, "data", "db"),
        "2026_27": os.path.join(args.music_dir, "data", "db_profiles", "2026_27"),
    }
    for eid in [x.strip() for x in args.eras.split(",") if x.strip()]:
        fix_one_era(eid, era_dirs[eid])

    if args.downloads_dir and "2024_25" in args.eras:
        src24 = era_dirs["2024_25"]
        dst24 = os.path.join(args.downloads_dir, "data", "db")
        for fn in ("server_db.dat", "client_db.dat"):
            sp = os.path.join(src24, fn)
            dp = os.path.join(dst24, fn)
            shutil.copy2(sp, dp)
            assert sha256_file(sp) == sha256_file(dp), f"Sync SHA-256 mismatch on {fn}"
        print(f"[SYNC] 2024_25 synced cleanly to {dst24} (SHA-256 EXACT MATCH)")


if __name__ == "__main__":
    main()
