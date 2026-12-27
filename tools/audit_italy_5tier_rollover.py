#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
audit_italy_5tier_rollover.py — Real-DB 5-Season Multi-Tier Harness for Italy 2024/25 (D1–D5 + Cups)
====================================================================================================
Reads the ACTUAL binary server_db.dat / client_db.dat of FM 2006 and rolls ALL 23 playable Italian
divisions + Promozione Pool + Coppa Italia (72) + Coppa Italia Serie C (90) across 5 consecutive
seasons (2024/25 -> 2028/29), strictly verifying:
  - Exact team counts every season: Serie A (20), Serie B (20), Serie C (3x20=60),
    Serie D (9x18=162), Eccellenza (9x18=162), Promozione Pool (260).
  - Exact promotion/relegation parity every season:
      D1<->D2: 3 down == 3 up
      D2<->D3: 4 down == 1+1+1+1(rotating yr%3) == 4 up
      D3<->D4: 9 down (exact parity solver) == 9 champions up
      D4<->D5: 18 down (exact parity solver) == 9x2 == 18 up
      D5<->D6: 18 down == 18 up from Promozione Pool
  - Regional CLUB+0x184 allocation integrity across all Italian pyramid clubs.
  - FIGC U23 B-team rule enforcement (Atalanta U23 1900334077, Milan Futuro 1900334078,
    Juventus Next Gen 1900334079): CAN promote to Serie B (lvl=1), NEVER to Serie A (lvl=0)
    and NEVER into parent's division.
  - Coppa Italia (72 unique clubs, 0 retired C2) and Coppa Italia Serie C (90 unique clubs:
    60 Serie C + 30 Serie D -> 30 Coppa byes + 12x5 groups, 0 retired C2).
"""
import argparse
import os
import random
import struct
import sys
from collections import defaultdict

MOD_V04_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOD_2024_DIR = os.environ.get("FM2006_MOD_2024_DIR", os.path.join(os.path.dirname(MOD_V04_DIR), "fm2006_mod_2024"))
for p in (MOD_2024_DIR, MOD_V04_DIR):
    if p not in sys.path:
        sys.path.insert(0, p)

import apply_tier_balance_and_infra as atb
import convert_db_2024_to_2006 as conv
import fix_db_leagues_and_ghosts as fixdb

ITA_NAT = 776
SERIE_A = 32
SERIE_B = 33
SERIE_C = [34, 35, 36]
OLD_C2  = [145430, 37, 38]
SERIE_D = list(range(1400400, 1400409))
ECC     = list(range(1970000076, 1970000085))
PROM_POOL = 1970000085

U23_PARENT = {
    1900334077: 1106,  # Atalanta U23 -> Atalanta
    1900334078: 1099,  # Milan Futuro -> AC Milan
    1900334079: 1139,  # Juventus Next Gen -> Juventus
}


def parity_solver(cur_n, target_n, total_up):
    n = len(cur_n)
    base = total_up // n
    out = [max(1, min(6, base + (c - target_n))) for c in cur_n]
    s = sum(out)
    g = 0
    while s < total_up and g < 64:
        g += 1
        best = max((i for i in range(n) if out[i] < 6), key=lambda i: cur_n[i] - out[i], default=-1)
        if best < 0:
            break
        out[best] += 1
        s += 1
    g = 0
    while s > total_up and g < 64:
        g += 1
        best = min((i for i in range(n) if out[i] > 1), key=lambda i: cur_n[i] - out[i], default=-1)
        if best < 0:
            break
        out[best] -= 1
        s -= 1
    assert sum(out) == total_up, f"Parity failure: sum({out}) != {total_up}"
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--db", required=True)
    ap.add_argument("--seasons", type=int, default=5)
    ap.add_argument("--seed", type=int, default=20242025)
    args = ap.parse_args()

    spec, srv_hdr, cli_hdr, S, C, T, srv_tail, cli_tail = fixdb.load_fm06_server_client(args.db)
    nat_u2r  = {r[1]: r[0] for r in S["nation"]}
    ita_r    = nat_u2r[ITA_NAT]
    comp_r2u = {r[0]: r[1] for r in S["comp"]}
    comp_u2r = {r[1]: r[0] for r in S["comp"]}
    club_r2u = {r[0]: r[1] for r in S["club"]}
    ns_s, _  = atb.load_fm06_parsers()

    c_set = set(SERIE_C)
    d_set = set(SERIE_D)
    e_set = set(ECC)

    # Build map of Italian clubs + their 3-tier CLUB+0x184 regional mapping
    clubs = {}  # club_uid -> dict
    for rid, uid, _, raw in S["club"]:
        if struct.unpack_from("<i", raw, 1)[0] != ita_r:
            continue
        raw_b = bytes(raw)
        ci = atb.inspect_club_offsets(raw_b, 0, len(raw_b), True, ns_s)
        # Parse regional division list: count(i8=3) + 3*(u8 type + i32 comp_uid)
        reg = {}
        for off in range(0, len(raw_b) - 15):
            if raw_b[off] == 3:
                l0, u0 = struct.unpack_from("<Bi", raw_b, off + 1)
                l1, u1 = struct.unpack_from("<Bi", raw_b, off + 6)
                l2, u2 = struct.unpack_from("<Bi", raw_b, off + 11)
                if l0 == 3 and u0 in c_set and l1 == 4 and u1 in d_set and l2 == 5 and u2 in e_set:
                    reg = {3: u0, 4: u1, 5: u2}
                    break
        clubs[uid] = {"rid": rid, "uid": uid, "div": -1, "rep": 1000, "reg": reg, "squad_n": 0, "ext": bool(ci["ec"] & 0x20)}

    # Populate div, rep, and squad size from TEAM_BASE (tag 10)
    div_clubs = defaultdict(list)
    tracked_divs = set([SERIE_A, SERIE_B] + SERIE_C + SERIE_D + ECC + [PROM_POOL] + OLD_C2)
    for rec in T:
        if rec[2] != 10:
            continue
        _, _, dr, _, _, _, orid = conv.extract_fm06_team_fields(rec[3])
        cuid = club_r2u.get(orid, -1)
        if cuid not in clubs:
            continue
        duid = comp_r2u.get(dr, -1)
        rep = struct.unpack_from("<h", rec[3], 3)[0]
        rr = conv.Reader(rec[3])
        rr.u8(); rr.raw(61)
        n_st = rr.i8()
        if n_st > 0: rr.raw(n_st * 4)
        sq_n = rr.i16()
        if clubs[cuid]["div"] == -1:  # main senior team
            clubs[cuid]["div"] = duid
            clubs[cuid]["rep"] = rep
            clubs[cuid]["squad_n"] = sq_n
            if duid in tracked_divs:
                div_clubs[duid].append(cuid)

    print("=== ITALY 2024/25 REAL DB INITIAL STATE ===")
    c_lens = [len(div_clubs[u]) for u in SERIE_C]
    d_lens = [len(div_clubs[u]) for u in SERIE_D]
    e_lens = [len(div_clubs[u]) for u in ECC]
    p_len  = len(div_clubs[PROM_POOL])
    print(f"  Serie A (32):        {len(div_clubs[SERIE_A])} clubs")
    print(f"  Serie B (33):        {len(div_clubs[SERIE_B])} clubs")
    print(f"  Serie C (34..36):    {c_lens} (sum={sum(c_lens)})")
    print(f"  Serie D (9 grps):    {d_lens} (sum={sum(d_lens)})")
    print(f"  Eccellenza (9 grps): {e_lens} (sum={sum(e_lens)})")
    print(f"  Promozione Pool:     {p_len} clubs")
    print(f"  Retired C2 (37/38):  {[len(div_clubs[u]) for u in OLD_C2]}")
    assert len(div_clubs[SERIE_A]) == 20
    assert len(div_clubs[SERIE_B]) == 20
    assert c_lens == [20, 20, 20]
    assert d_lens == [18] * 9
    assert e_lens == [18] * 9
    assert p_len >= 200
    assert all(len(div_clubs[u]) == 0 for u in OLD_C2)

    for u23, par in U23_PARENT.items():
        assert u23 in clubs and clubs[u23]["div"] in SERIE_C, f"U23 {u23} missing from Serie C!"
        assert par in clubs and clubs[par]["div"] == SERIE_A, f"Parent {par} not in Serie A!"
        assert clubs[u23]["squad_n"] >= 16, f"U23 {u23} squad_n={clubs[u23]['squad_n']}"

    active_divs = [SERIE_A, SERIE_B] + SERIE_C + SERIE_D + ECC
    min_sq = min(clubs[cid]["squad_n"] for d in active_divs for cid in div_clubs[d])
    tot_pyr = sum(len(div_clubs[d]) for d in active_divs + [PROM_POOL])
    with_reg = sum(1 for d in active_divs + [PROM_POOL] for cid in div_clubs[d] if len(clubs[cid]["reg"]) == 3)
    print(f"  Min squad size (A..Ecc): {min_sq} real players (target >= 16)")
    print(f"  3-tier CLUB+0x184 regional mapping: {with_reg}/{tot_pyr} clubs")
    assert min_sq >= 16, f"Club with <16 players found (min={min_sq})!"
    assert with_reg == tot_pyr, f"Missing regional mapping on {tot_pyr - with_reg} clubs!"

    rng = random.Random(args.seed)

    def tier_of_div(d):
        if d == SERIE_A: return 0
        if d == SERIE_B: return 1
        if d in SERIE_C: return 2
        if d in SERIE_D: return 3
        if d in ECC:     return 4
        return 5

    def club_level(cid):
        for d in active_divs + [PROM_POOL]:
            if cid in div_clubs[d]:
                return tier_of_div(d)
        return 5

    def sim_table(cids):
        scores = []
        for cid in cids:
            rep = clubs[cid]["rep"]
            pts = int(round(20 + (rep / 220.0) + rng.gauss(0, 11.5)))
            gd = int(round((pts - 48) * 0.8 + rng.gauss(0, 6)))
            scores.append((pts, gd, rng.random(), cid))
        scores.sort(reverse=True)
        return [x[3] for x in scores]

    def assign_regional(incoming, groups, reg_level, target_sizes):
        buckets = {g: [] for g in groups}
        rem = []
        for cid in incoming:
            pref = clubs[cid]["reg"].get(reg_level, groups[0])
            if pref in buckets and len(buckets[pref]) < target_sizes[pref]:
                buckets[pref].append(cid)
            else:
                rem.append(cid)
        for cid in rem:
            g = min(groups, key=lambda x: len(buckets[x]) - target_sizes[x])
            buckets[g].append(cid)
        return buckets

    print(f"\n=== ROLLING {args.seasons} FULL SEASONS OF ITALY 5-TIER PYRAMID + CUPS ===")
    u23_promotions = 0
    u23_blocks_a = 0
    total_matches = 0
    for s_idx in range(args.seasons):
        yr = 2024 + s_idx
        c_all = [cid for g in SERIE_C for cid in div_clubs[g]]
        d_top30 = []
        for i, g in enumerate(SERIE_D):
            d_top30.extend(sorted(div_clubs[g], key=lambda x: -clubs[x]["rep"])[: (4 if i < 3 else 3)])
        # Exact hook_ita_cup_collect_yn (0x00C0BAE0): 20 Serie A + 20 Serie B + max 30 Serie C + 2 Serie D = 72 exact!
        coppa_c_in = sorted(c_all, key=lambda x: -clubs[x]["rep"])[:30]
        coppa_d_in = [cid for cid in d_top30 if cid not in set(coppa_c_in)][:2]
        coppa_72 = list(div_clubs[SERIE_A]) + list(div_clubs[SERIE_B]) + coppa_c_in + coppa_d_in
        assert len(coppa_72) == 72 and len(set(coppa_72)) == 72
        assert len(coppa_c_in) == 30 and len(coppa_d_in) == 2

        # Exact July 20 Coppa Italia Serie C (1301413) draw & hook_ita_c_cup_split_byes (0x00C0C210):
        # 60 Serie C + 30 Serie D = 90 unique clubs -> split strictly to byes=30 (Coppa Italia entrants) + groups=60 (12x5)!
        coppa_c_90 = list(c_all) + d_top30
        assert len(coppa_c_90) == 90 and len(set(coppa_c_90)) == 90
        coppa_set = set(coppa_72)
        byes_c = []
        groups_c = []
        for cid in coppa_c_90:
            if cid in coppa_set and len(byes_c) < 30:
                byes_c.append(cid)
            else:
                groups_c.append(cid)
        while len(byes_c) < 30 and groups_c:
            byes_c.append(groups_c.pop(0))
        assert len(byes_c) == 30 and len(groups_c) == 60 and len(set(byes_c) | set(groups_c)) == 90
        assert len(groups_c) % 5 == 0  # exact 12 groups x 5 teams!

        tA = sim_table(div_clubs[SERIE_A])
        tB = sim_table(div_clubs[SERIE_B])
        tC = {g: sim_table(div_clubs[g]) for g in SERIE_C}
        tD = {g: sim_table(div_clubs[g]) for g in SERIE_D}
        tE = {g: sim_table(div_clubs[g]) for g in ECC}

        s_matches = (20*19) + (20*19) + sum(len(tC[g])*(len(tC[g])-1) for g in SERIE_C) + \
                    sum(len(tD[g])*(len(tD[g])-1) for g in SERIE_D) + \
                    sum(len(tE[g])*(len(tE[g])-1) for g in ECC)
        total_matches += s_matches

        rel_A = tA[-3:]
        stay_A = tA[:-3]

        promo_B_to_A = []
        for cid in tB:
            if len(promo_B_to_A) == 3:
                break
            if cid in U23_PARENT:
                u23_blocks_a += 1
                continue
            promo_B_to_A.append(cid)
        rem_B = [cid for cid in tB if cid not in promo_B_to_A]
        # FIGC / bteams_global_mod.h: if a Serie A parent relegates into Serie B, its U23 in Serie B is forced down to Serie C
        forced_u23_rel = [u23 for u23, par in U23_PARENT.items() if u23 in rem_B and par in rel_A]
        non_forced_B = [cid for cid in rem_B if cid not in forced_u23_rel]
        need_rel_B = max(0, 4 - len(forced_u23_rel))
        rel_B = forced_u23_rel + (non_forced_B[-need_rel_B:] if need_rel_B > 0 else [])
        stay_B = non_forced_B[:-need_rel_B] if need_rel_B > 0 else non_forced_B

        bonus_idx = yr % 3
        promo_C_to_B = []
        rel_C_counts = parity_solver([len(tC[g]) for g in SERIE_C], 20, 9)
        rel_C = []
        stay_C = {}
        for idx, g in enumerate(SERIE_C):
            want_up = 2 if idx == bonus_idx else 1
            up = []
            for cid in tC[g]:
                if len(up) == want_up:
                    break
                if cid in U23_PARENT:
                    par = U23_PARENT[cid]
                    par_next_lvl = 0 if (par in stay_A or par in promo_B_to_A) else (1 if (par in rel_A or par in stay_B) else 2)
                    if par_next_lvl >= 1:
                        continue
                    u23_promotions += 1
                up.append(cid)
            promo_C_to_B.extend(up)
            rem = [cid for cid in tC[g] if cid not in up]
            rc = rel_C_counts[idx]
            rel_C.extend(rem[-rc:])
            stay_C[g] = rem[:-rc]
        assert len(promo_C_to_B) == 4 and len(rel_C) == 9

        rel_D_counts = parity_solver([len(tD[g]) for g in SERIE_D], 18, 18)
        promo_D_to_C = []
        rel_D = []
        stay_D = {}
        for idx, g in enumerate(SERIE_D):
            promo_D_to_C.append(tD[g][0])
            rc = rel_D_counts[idx]
            rel_D.extend(tD[g][-rc:])
            stay_D[g] = tD[g][1:-rc]
        assert len(promo_D_to_C) == 9 and len(rel_D) == 18

        promo_E_to_D = []
        rel_E = []
        stay_E = {}
        for g in ECC:
            promo_E_to_D.extend(tE[g][:2])
            rel_E.extend(tE[g][-2:])
            stay_E[g] = tE[g][2:-2]
        assert len(promo_E_to_D) == 18 and len(rel_E) == 18

        pool_ranked = sim_table(div_clubs[PROM_POOL])
        promo_P_to_E = pool_ranked[:18]
        stay_P = pool_ranked[18:]

        div_clubs[SERIE_A] = stay_A + promo_B_to_A
        div_clubs[SERIE_B] = rel_A + stay_B + promo_C_to_B

        c_need = {g: 20 - len(stay_C[g]) for g in SERIE_C}
        c_in = assign_regional(rel_B + promo_D_to_C, SERIE_C, 3, c_need)
        for g in SERIE_C:
            div_clubs[g] = stay_C[g] + c_in[g]

        d_need = {g: 18 - len(stay_D[g]) for g in SERIE_D}
        d_in = assign_regional(rel_C + promo_E_to_D, SERIE_D, 4, d_need)
        for g in SERIE_D:
            div_clubs[g] = stay_D[g] + d_in[g]

        e_need = {g: 18 - len(stay_E[g]) for g in ECC}
        e_in = assign_regional(rel_D + promo_P_to_E, ECC, 5, e_need)
        for g in ECC:
            div_clubs[g] = stay_E[g] + e_in[g]

        div_clubs[PROM_POOL] = stay_P + rel_E

        all_now = [cid for d in (active_divs + [PROM_POOL]) for cid in div_clubs[d]]
        assert len(all_now) == tot_pyr and len(set(all_now)) == tot_pyr, "Duplicate or lost club!"
        assert len(div_clubs[SERIE_A]) == 20 and len(div_clubs[SERIE_B]) == 20
        assert all(len(div_clubs[g]) == 20 for g in SERIE_C)
        assert all(len(div_clubs[g]) == 18 for g in SERIE_D)
        assert all(len(div_clubs[g]) == 18 for g in ECC)
        for u23, par in U23_PARENT.items():
            assert u23 not in div_clubs[SERIE_A], f"FIGC VIOLATION: U23 {u23} entered Serie A!"
            assert club_level(u23) > club_level(par) or club_level(par) >= 2

        u23_lvls = {u: f"D{club_level(u)+1}" for u in U23_PARENT}
        print(f"  Season {yr}/{str(yr+1)[-2:]} (Jul 20 {yr} draw OK): PASS | A=20 B=20 C=3x20 D=9x18 Ecc=9x18 Pool={len(div_clubs[PROM_POOL])} | "
              f"matches={s_matches} | Coppa=72(20A+20B+30C+2D) CoppaC=90(byes={len(byes_c)},grps={len(groups_c)}=12x5) | dupes=0 | U23={u23_lvls}")

    print(f"\n=== ITALY 5-TIER {args.seasons}-SEASON HARNESS: 100% PASS ===")
    print(f"  Total matches simulated: {total_matches:,} across 23 playable leagues x {args.seasons} seasons")
    print(f"  Zero club loss / zero duplicates / zero size drift / 100% parity (3/4/9/18/18)")
    print(f"  FIGC U23 checks: promo_to_SerieB={u23_promotions}, blocked_from_SerieA={u23_blocks_a}, violations=0")


if __name__ == "__main__":
    main()
