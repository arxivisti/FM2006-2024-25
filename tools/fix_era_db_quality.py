#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fix_era_db_quality.py -- Clean-Room Multi-Era DB Quality & Integrity Repair Tool (CC0)
======================================================================================
Idempotent post-build repair & audit tool for isolated retro profiles
(`1999_00`, `2005_06`, `2008_09`, `2013_14`) inside a game installation directory,
leaving `data/db` (`2024/25` baseline) and `2026_27` strictly READ-ONLY:

  1. UEFA 5-Year Coefficient Array Guard (`server_db.dat`):
     Ensures every UEFA nation (all 55 associations + Kazakhstan + dormant MNE/KOS/GIB)
     has `a3_len >= 6` floats so `EUR_SEEDING::update_coefficients` never triggers
     `Warning: array access out of bounds` on indices `0..4`.
  2. Real Player Height & Weight Restoration (`people_db.dat`, in-place 4B `<hh` patch):
     - Builds a playing-era priority UID reference table from `2005_06`, `2008_09`,
       `2024_25`, `2026_27` (preserving authentic giants like Jan Koller 202 cm,
       Peter Crouch 198/201 cm, Vanja Ivesa 206 cm, Tonny Broggaard 206 cm,
       Kristof van Hout 208 cm).
     - Eliminates bogus heights (`> 208 cm` or unverified `> 205 cm`, e.g. Fernando
       Torres `210 cm -> 183 cm`), zero/negative heights & weights (`2005_06`), and
       mass template placeholders (`180/75` in `2013_14`, `95%` `w==75` in `1999_00`,
       `60%` `w==75` in `2008_09`) using reference values or deterministic
       position-aware height & BMI-correlated weight distributions.
  3. Missing Pre-1999 Career History Restoration (`1999_00/pl_hist_*.dat`):
     - Restores missing `1960 <= year <= 1998` seasons for `1999_00` players (e.g.
       Peter Schmeichel `2003043` 1978-1998 Brondby + Man Utd + ~20k UIDs) from
       `2005_06`, `2008_09`, `2013_14`, `2024_25`, `2026_27` by exact UID.
     - Strictly enforces `year <= 1998`, `year >= dob_year + 13`, valid `1999_00`
       club UID (`-1` if absent -> 0 dangling FKs / 0 OOB), and no duplicate seasons.
"""

import argparse
import collections
import hashlib
import os
import struct
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import apply_1999_authenticity as a99
import populate_era_world_leagues as pwl
from build_db_1999_00 import FM20_TO_FM06_CLUB_REMAP

ALL_ERAS = [
    ("1999_00", 1999, os.path.join("data", "db_profiles", "1999_00"), True),
    ("2005_06", 2005, os.path.join("data", "db_profiles", "2005_06"), True),
    ("2008_09", 2008, os.path.join("data", "db_profiles", "2008_09"), True),
    ("2013_14", 2013, os.path.join("data", "db_profiles", "2013_14"), True),
    ("2024_25", 2024, os.path.join("data", "db"),                     False),
    ("2026_27", 2026, os.path.join("data", "db_profiles", "2026_27"), False),
]

UEFA_COEFF_NATION_UIDS = (
    set(a99.UEFA_NATION_1999_TOTALS.keys())
    | {120, 802, 68002127, 68002128, 68002129}
)


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def _det_tri(uid, salt):
    """Deterministic centered bell-like float in [-1.0, +1.0] (mean 0, std ~0.41)."""
    d = hashlib.blake2b(struct.pack("<qI", int(uid), int(salt)), digest_size=8).digest()
    a, b, c = struct.unpack("<HHI", d)
    u1 = a / 65535.0
    u2 = b / 65535.0
    u3 = (c & 0xFFFF) / 65535.0
    return ((u1 + u2 + u3) / 3.0 - 0.5) * 2.0


def _pos_bucket_from_pld80(b80):
    """Classify player's primary physical archetype from 80-byte PLAYING_DATA."""
    if not b80 or len(b80) < 15:
        return "mid"
    if b80[0] >= 15:
        return "gk"
    if max(b80[1], b80[3]) >= 15:
        return "dc"
    if b80[12] >= 15:
        return "st"
    if max(b80[5], b80[7]) >= 15:
        return "mc"
    if max(b80[2], b80[4], b80[13], b80[14]) >= 15:
        return "fb"
    if max(b80[6], b80[8], b80[9], b80[10], b80[11]) >= 15:
        return "am"
    # Fallback: pick argmax across 0..14
    best_i = max(range(15), key=lambda i: b80[i])
    if best_i == 0:
        return "gk"
    if best_i in (1, 3):
        return "dc"
    if best_i == 12:
        return "st"
    if best_i in (5, 7):
        return "mc"
    if best_i in (2, 4, 13, 14):
        return "fb"
    return "am"


def gen_realistic_height(uid, bucket, age):
    specs = {
        "gk":  (187.5, 9.5, 178, 198),
        "dc":  (184.5, 9.5, 176, 196),
        "st":  (181.5, 11.0, 170, 194),
        "mc":  (179.5, 10.0, 169, 190),
        "fb":  (177.5, 9.5, 167, 188),
        "am":  (176.5, 10.0, 166, 187),
        "mid": (180.0, 11.0, 168, 193),
    }
    mu, span, lo, hi = specs.get(bucket, specs["mid"])
    h = int(round(mu + _det_tri(uid, 0xA11CE5) * span))
    if 13 <= age <= 16:
        h -= 2
    return clamp(h, lo - 2, hi)


def gen_realistic_weight(uid, h_cm, bucket, age):
    bmi_mu = {
        "gk": 23.2, "dc": 23.4, "st": 22.9, "mc": 22.7,
        "fb": 22.3, "am": 22.1, "mid": 22.6,
    }.get(bucket, 22.6)
    bmi = bmi_mu + _det_tri(uid, 0x5EEDBEEF) * 2.1
    w = int(round(bmi * ((h_cm / 100.0) ** 2)))
    if 13 <= age <= 16:
        w -= 3
    return clamp(w, 53, 105)


# =============================================================================
# Phase A: UEFA Nation 6-Float Coefficient Array Padding (server_db.dat)
# =============================================================================
def audit_and_fix_nation_coeffs(db_dir, era_id, writable, dry_run):
    srv_path = os.path.join(db_dir, "server_db.dat")
    srv_raw = open(srv_path, "rb").read()
    rs = ing.Reader(srv_raw, 9)
    ing._skip_db_header(rs, True)

    nat_start = nat_end = -1
    nat_rows = None
    for nm, fn in pwl.SHARED_SPEC:
        p0 = rs.p
        rows = ing._read_table_raw(rs, fn, True)
        if nm == "nation":
            nat_start, nat_end = p0, rs.p
            nat_rows = rows
            break

    short_before = []
    new_nat_raws = []
    changed = 0
    for rid, uid, nraw in nat_rows:
        _, a3_off, n3, _ = a99.locate_nation_offsets(nraw)
        if uid in UEFA_COEFF_NATION_UIDS and n3 < 6:
            short_before.append((uid, n3))
            if writable:
                keep = max(0, n3)
                existing_f = nraw[a3_off : a3_off + keep * 4]
                pad_f = b"\x00\x00\x00\x00" * (6 - keep)
                patched = nraw[: a3_off - 1] + bytes([6]) + existing_f + pad_f + nraw[a3_off + keep * 4 :]
                # Immediate sanity parse of patched record!
                _, pa3, pn3, _ = a99.locate_nation_offsets(patched)
                assert pn3 == 6 and pa3 == a3_off, f"Patched nation {uid} verify failed: n3={pn3}"
                new_nat_raws.append(patched)
                changed += 1
            else:
                new_nat_raws.append(nraw)
        else:
            new_nat_raws.append(nraw)

    if writable and changed > 0 and not dry_run:
        out = (
            srv_raw[:nat_start]
            + struct.pack("<i", len(new_nat_raws))
            + b"".join(new_nat_raws)
            + srv_raw[nat_end:]
        )
        # Re-parse entire server_db.dat shared tables + teams to guarantee 100% binary validity
        rv = ing.Reader(out, 9)
        ing._skip_db_header(rv, True)
        for nm, fn in pwl.SHARED_SPEC:
            tbl = ing._read_table_raw(rv, fn, True)
            if nm == "nation":
                for _, nu, nr in tbl:
                    if nu in UEFA_COEFF_NATION_UIDS:
                        assert a99.locate_nation_offsets(nr)[2] >= 6, f"Post-verify failed for {nu}"
        ing._read_table_raw(rv, ing._skip_team_base, True, poly=True)
        open(srv_path, "wb").write(out)

    return short_before, changed


# =============================================================================
# Phase B: Real Height & Weight Reference + In-Place Repair (people_db.dat)
# =============================================================================
def scan_people_hw_and_meta(db_dir):
    """Parse people_db.dat returning players list [(hw_off, uid, pt, dob_y, pld_r, h, w)] & pld80 list."""
    ppl = open(os.path.join(db_dir, "people_db.dat"), "rb").read()
    rp = ing.Reader(ppl, 9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    players = []
    all_uids_dob = {}
    for _ in range(c_p):
        rp.i32()
        pt = rp.u8()
        hw_off = -1
        pld_r = -1
        h = w = 0
        pb = None
        if pt == 1:
            rp.raw(22)
            pb = ing._parse_person_base(rp)
            rp.i16(); rp.i32(); uid = rp.i32()
        elif pt == 2:
            pl_start = rp.p
            pld_r = struct.unpack_from("<i", ppl, pl_start + 10)[0]
            hw_off = pl_start + 37
            w, h = struct.unpack_from("<hh", ppl, hw_off)
            ing._skip_player_part(rp)
            pb = ing._parse_person_base(rp)
            rp.i16(); rp.i32(); uid = rp.i32()
        elif pt == 3:
            pl_start = rp.p
            pld_r = struct.unpack_from("<i", ppl, pl_start + 10)[0]
            hw_off = pl_start + 37
            w, h = struct.unpack_from("<hh", ppl, hw_off)
            ing._skip_player_part(rp)
            rp.raw(22)
            pb = ing._parse_person_base(rp)
            rp.i16(); rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24)
            no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            pb = ing._parse_person_base(rp)
            rp.i16(); rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rp.i32(); uid = rp.i32()
        else:
            raise ValueError(f"Unknown person type {pt}")
        dob_y = pb["dob_y"] if pb else 0
        all_uids_dob[uid] = dob_y
        if pt in (2, 3):
            players.append((hw_off, uid, pt, dob_y, pld_r, h, w))

    assert rp.i32() == c_pd
    rp.raw(c_pd * 17)
    assert rp.i32() == c_pld
    pld_buckets = []
    for _ in range(c_pld):
        rp.u8()
        b80 = rp.raw(80)
        rp.raw(8)
        pld_buckets.append(_pos_bucket_from_pld80(b80))
    return ppl, players, pld_buckets, all_uids_dob


def build_hw_reference(era_scans):
    """Build playing-era prioritized real height/weight maps & verified tall player set."""
    ref_h = {}
    ref_w = {}
    ref_w75_real = {}
    verified_tall = set()

    # Priority for real height:
    #   - 2005_06, 2024_25, 2026_27 have authentic h==180 (~3-7% natural).
    #   - 2008_09 (60.1% h==180) and 1999_00 (85.8% h==180) used 180 as missing placeholder,
    #     so ONLY accept non-180 heights from 2008_09 / 1999_00!
    for eid in ("2005_06", "2008_09", "2024_25", "2026_27"):
        if eid not in era_scans:
            continue
        trust_180 = (eid != "2008_09")
        for _, uid, pt, _, _, h, w in era_scans[eid]:
            if 155 <= h <= 208 and (h != 180 or trust_180):
                if uid not in ref_h:
                    ref_h[uid] = h
                if 201 <= h <= 208:
                    verified_tall.add(uid)

    # Priority for real weight (playing-era first so retired-staff generic weights in 2024_25
    # like Jan Koller 178/68 NEVER override authentic 1999_00/2005_06/2008_09 weights!):
    for eid in ("2005_06", "2008_09", "1999_00", "2024_25", "2026_27"):
        if eid not in era_scans:
            continue
        for _, uid, pt, _, _, h, w in era_scans[eid]:
            if 50 <= w <= 115:
                if w != 75:
                    if uid not in ref_w:
                        ref_w[uid] = w
                elif eid == "2005_06" and 175 <= h <= 187:
                    ref_w75_real[uid] = 75

    # Include 1999_00 non-template heights (<= 205, != 180) as lowest-priority height fallback
    if "1999_00" in era_scans:
        for _, uid, pt, _, _, h, w in era_scans["1999_00"]:
            if 155 <= h <= 205 and h != 180 and uid not in ref_h:
                ref_h[uid] = h

    for uid, w in ref_w75_real.items():
        if uid not in ref_w:
            ref_w[uid] = w

    return ref_h, ref_w, verified_tall


def hw_stats(players):
    n = len(players)
    if n == 0:
        return {}
    h_le0 = sum(1 for r in players if r[5] <= 0)
    h_lt150 = sum(1 for r in players if 0 < r[5] < 150)
    h_gt205 = sum(1 for r in players if r[5] > 205)
    h_gt208 = sum(1 for r in players if r[5] > 208)
    h_180 = sum(1 for r in players if r[5] == 180)
    w_le0 = sum(1 for r in players if r[6] <= 0)
    w_75 = sum(1 for r in players if r[6] == 75)
    spot = {}
    for _, uid, _, _, _, h, w in players:
        if uid in (821112, 8967, 5108390, 735216, 2003043, 5100188, 653054, 7458272):
            spot[uid] = (h, w)
    return {
        "n": n, "h_le0": h_le0, "h_lt150": h_lt150, "h_gt205": h_gt205, "h_gt208": h_gt208,
        "h_180_pct": round(100.0 * h_180 / n, 1),
        "w_le0": w_le0, "w_75_pct": round(100.0 * w_75 / n, 1),
        "spot": spot,
    }


def _bmi_sane(h_cm, w_kg):
    if h_cm < 150 or w_kg < 48:
        return False
    bmi = w_kg / ((h_cm / 100.0) ** 2)
    return 18.5 <= bmi <= 28.5


def repair_people_hw(db_dir, era_id, start_year, ppl_bytes, players, pld_buckets, ref_h, ref_w, verified_tall, dry_run):
    buf = bytearray(ppl_bytes)
    h_fixed_ref = h_fixed_gen = w_fixed_ref = w_fixed_gen = 0
    updated_players = []
    n_pld = len(pld_buckets)

    for hw_off, uid, pt, dob_y, pld_r, h, w in players:
        bucket = pld_buckets[pld_r] if (0 <= pld_r < n_pld) else "mid"
        age = (start_year - dob_y) if (1920 <= dob_y <= start_year) else 24
        nh, nw = h, w

        if era_id == "2013_14":
            # 100% template (180, 75) in 2013_14 build -> restore all from real UID refs or realistic distribution
            if uid in ref_h:
                nh = ref_h[uid]; h_fixed_ref += 1
            else:
                nh = gen_realistic_height(uid, bucket, age); h_fixed_gen += 1
            rw = ref_w.get(uid, 0)
            if rw and _bmi_sane(nh, rw):
                nw = rw; w_fixed_ref += 1
            else:
                nw = gen_realistic_weight(uid, nh, bucket, age); w_fixed_gen += 1
        elif era_id == "2005_06":
            # Preserve ALL valid stock FM 2006 heights/weights; only repair missing/zero/corrupt!
            if h <= 0 or h < 150 or h > 208:
                if uid in ref_h:
                    nh = ref_h[uid]; h_fixed_ref += 1
                else:
                    nh = gen_realistic_height(uid, bucket, age); h_fixed_gen += 1
            if w <= 0 or w < 48 or w > 118:
                rw = ref_w.get(uid, 0)
                if rw and _bmi_sane(nh, rw):
                    nw = rw; w_fixed_ref += 1
                else:
                    nw = gen_realistic_weight(uid, nh, bucket, age); w_fixed_gen += 1
        elif era_id in ("1999_00", "2008_09"):
            bad_h = (h <= 0 or h < 150 or h > 208 or (h > 205 and uid not in verified_tall) or h == 180)
            if bad_h:
                if uid in ref_h:
                    nh = ref_h[uid]; h_fixed_ref += 1
                else:
                    nh = gen_realistic_height(uid, bucket, age); h_fixed_gen += 1

            bad_w = (w <= 0 or w < 48 or w > 118 or w == 75)
            if bad_w:
                rw = ref_w.get(uid, 0)
                if rw and _bmi_sane(nh, rw):
                    nw = rw; w_fixed_ref += 1
                else:
                    nw = gen_realistic_weight(uid, nh, bucket, age); w_fixed_gen += 1

        # Final hard safety clamp: never write out-of-bounds values
        nh = clamp(nh, 152, 208)
        nw = clamp(nw, 50, 115)
        if nh != h or nw != w:
            struct.pack_into("<hh", buf, hw_off, nw, nh)
        updated_players.append((hw_off, uid, pt, dob_y, pld_r, nh, nw))

    if not dry_run and (h_fixed_ref + h_fixed_gen + w_fixed_ref + w_fixed_gen) > 0:
        open(os.path.join(db_dir, "people_db.dat"), "wb").write(buf)

    return updated_players, (h_fixed_ref, h_fixed_gen, w_fixed_ref, w_fixed_gen)


# =============================================================================
# Phase C: Pre-1999 Career History Restoration (1999_00/pl_hist_*.dat)
# =============================================================================
def read_pl_hist_map(db_dir, filter_uids=None, max_year=9999):
    idx_b = open(os.path.join(db_dir, "pl_hist_index.dat"), "rb").read()
    id_b  = open(os.path.join(db_dir, "pl_hist_id.dat"), "rb").read()
    dt_b  = open(os.path.join(db_dir, "pl_hist_dt.dat"), "rb").read()
    cnt = struct.unpack_from("<i", idx_b, 9)[0]
    out = {}
    for i in range(cnt):
        pu, sl = struct.unpack_from("<ii", idx_b, 13 + i * 8)
        if filter_uids is not None and pu not in filter_uids:
            continue
        first_off, _ = struct.unpack_from("<ii", id_b, 9 + sl * 8)
        rows = []
        off = first_off
        guard = 0
        while off >= 0 and guard < 64 and (9 + off + 17) <= len(dt_b):
            yr, fl, apps, gls, fee, cl_u, nxt = struct.unpack_from("<HBBBiii", dt_b, 9 + off)
            if 1960 <= yr <= max_year:
                rows.append((yr, fl, apps, gls, fee, cl_u))
            off = nxt
            guard += 1
        if rows:
            out[pu] = rows
    return out, (idx_b[:9], id_b[:9], dt_b[:9])


def restore_1999_pl_hist(music_dir, ppl_1999_dob, dry_run):
    d99 = os.path.join(music_dir, "data", "db_profiles", "1999_00")

    # Valid club UIDs in 1999_00 server_db.dat
    srv99 = open(os.path.join(d99, "server_db.dat"), "rb").read()
    rs = ing.Reader(srv99, 9)
    ing._skip_db_header(rs, True)
    valid_clubs_99 = set()
    for nm, fn in pwl.SHARED_SPEC:
        tbl = ing._read_table_raw(rs, fn, True)
        if nm == "club":
            valid_clubs_99 = {u for _, u, _ in tbl}
            break

    def sanitize_rows(uid, rows):
        dob_y = ppl_1999_dob.get(uid, 0)
        min_yr = (dob_y + 13) if (1920 <= dob_y <= 1985) else 1960
        out = []
        for yr, fl, apps, gls, fee, cl_u in rows:
            if yr < min_yr or yr > 1998:
                continue
            if cl_u >= 0:
                if cl_u not in valid_clubs_99:
                    rem = FM20_TO_FM06_CLUB_REMAP.get(cl_u, -1)
                    cl_u = rem if rem in valid_clubs_99 else -1
            else:
                cl_u = -1
            out.append((yr, fl, clamp(apps, 0, 255), clamp(gls, 0, 255), fee, cl_u))
        return out

    uids_99 = set(ppl_1999_dob.keys())
    cur_hist_raw, hdrs = read_pl_hist_map(d99, filter_uids=uids_99, max_year=1998)
    before_players = len(cur_hist_raw)
    before_rows = sum(len(v) for v in cur_hist_raw.values())

    # Gather pre-1999 candidate histories from newer eras
    src_maps = []
    for eid, _, rel, _ in ALL_ERAS:
        if eid == "1999_00":
            continue
        p = os.path.join(music_dir, rel)
        if os.path.isfile(os.path.join(p, "pl_hist_dt.dat")):
            m, _ = read_pl_hist_map(p, filter_uids=uids_99, max_year=1998)
            src_maps.append((eid, m))

    merged = {}
    restored_new_players = 0
    enriched_existing_players = 0
    remapped_unknown_clubs = 0

    for uid in uids_99:
        base_rows = sanitize_rows(uid, cur_hist_raw.get(uid, []))
        # Pick richest single reference source for this UID (preferring earliest era on tie)
        best_src_rows = []
        for _eid, sm in src_maps:
            cand = sm.get(uid)
            if not cand:
                continue
            s_cand = sanitize_rows(uid, cand)
            if len(s_cand) > len(best_src_rows):
                best_src_rows = s_cand

        if not base_rows and not best_src_rows:
            continue

        if not base_rows:
            combined = best_src_rows
            restored_new_players += 1
        elif best_src_rows:
            # Merge missing seasons from richest reference without duplicating existing (yr, cl_u) or yr
            existing_yrs = {r[0] for r in base_rows}
            added = [r for r in best_src_rows if r[0] not in existing_yrs]
            if added:
                combined = base_rows + added
                enriched_existing_players += 1
            else:
                combined = base_rows
        else:
            combined = base_rows

        # Deduplicate (yr, fl, cl_u) keeping higher apps, sort ascending, cap 30 rows
        dedup = {}
        for r in combined:
            k = (r[0], r[1], r[5])
            if k not in dedup or r[2] > dedup[k][2]:
                dedup[k] = r
        final_rows = sorted(dedup.values(), key=lambda x: (x[0], x[1]))[:30]
        if final_rows:
            merged[uid] = final_rows
            remapped_unknown_clubs += sum(1 for r in final_rows if r[5] == -1)

    after_players = len(merged)
    after_rows = sum(len(v) for v in merged.values())

    if not dry_run:
        hi_hdr, hd_hdr, ht_hdr = hdrs
        sorted_uids = sorted(merged.keys())
        hi_out = bytearray(hi_hdr)
        hi_out.extend(struct.pack("<i", len(sorted_uids)))
        hd_out = bytearray(hd_hdr)
        ht_out = bytearray(ht_hdr)
        cur_off = 0
        for sl_i, pu in enumerate(sorted_uids):
            rows = merged[pu]
            hi_out.extend(struct.pack("<ii", pu, sl_i))
            hd_out.extend(struct.pack("<ii", cur_off, cur_off + (len(rows) - 1) * 17))
            for ri, (yr, fl, apps, gls, fee, cl_u) in enumerate(rows):
                nxt = (cur_off + 17) if (ri + 1 < len(rows)) else -1
                ht_out.extend(struct.pack("<HBBBiii", yr, fl, apps, gls, fee, cl_u, nxt))
                cur_off += 17
        open(os.path.join(d99, "pl_hist_index.dat"), "wb").write(hi_out)
        open(os.path.join(d99, "pl_hist_id.dat"), "wb").write(hd_out)
        open(os.path.join(d99, "pl_hist_dt.dat"), "wb").write(ht_out)

    return {
        "before_players": before_players,
        "before_rows": before_rows,
        "after_players": after_players,
        "after_rows": after_rows,
        "restored_new_players": restored_new_players,
        "enriched_existing_players": enriched_existing_players,
        "null_club_rows": remapped_unknown_clubs,
        "schmeichel_rows": merged.get(2003043, []),
    }


def main():
    ap = argparse.ArgumentParser(description="Multi-Era DB Quality Repair Tool (UEFA coeffs, H/W, 1999 pl_hist)")
    ap.add_argument("--music-dir", required=True, help="Target FM2006 game directory containing data/db_profiles/*")
    ap.add_argument("--dry-run", action="store_true", help="Audit only without writing any .dat files")
    args = ap.parse_args()

    t0 = time.time()
    print("=" * 88)
    print(f"MULTI-ERA DB QUALITY REPAIR ({'DRY-RUN' if args.dry_run else 'APPLY'}) : {args.music_dir}")
    print("=" * 88)

    # 1. Phase A: UEFA 5-yr coeff array audit & padding across all 6 DBs
    print("\n[Phase A] UEFA 5-Year Nation Coefficient Arrays (server_db.dat)")
    for eid, sy, rel, writable in ALL_ERAS:
        db_dir = os.path.join(args.music_dir, rel)
        short_before, changed = audit_and_fix_nation_coeffs(db_dir, eid, writable, args.dry_run)
        mode = "PATCHED" if (writable and changed > 0 and not args.dry_run) else ("WOULD_PATCH" if changed > 0 else "CLEAN")
        print(f"  {eid} ({'RW' if writable else 'RO'}): short_before={short_before} | changed={changed} [{mode}]")

    # 2. Phase B: Scan all 6 people_db.dat -> build golden playing-era H/W reference -> repair retro DBs
    print("\n[Phase B] Player Height & Weight Audit / Restoration (people_db.dat)")
    era_loaded = {}
    era_players_map = {}
    for eid, sy, rel, writable in ALL_ERAS:
        db_dir = os.path.join(args.music_dir, rel)
        ppl_b, players, pld_b, uids_dob = scan_people_hw_and_meta(db_dir)
        era_loaded[eid] = (db_dir, sy, writable, ppl_b, players, pld_b, uids_dob)
        era_players_map[eid] = players

    ref_h, ref_w, verified_tall = build_hw_reference(era_players_map)
    print(f"  Golden UID reference built: ref_h={len(ref_h):,}, ref_w={len(ref_w):,}, verified_tall(201..208)={len(verified_tall):,}")

    for eid, sy, rel, writable in ALL_ERAS:
        db_dir, _, _, ppl_b, players, pld_b, _ = era_loaded[eid]
        st_b = hw_stats(players)
        if writable:
            upd_pl, counts = repair_people_hw(db_dir, eid, sy, ppl_b, players, pld_b, ref_h, ref_w, verified_tall, args.dry_run)
            st_a = hw_stats(upd_pl)
            print(f"  {eid} BEFORE: n={st_b['n']:,} h<=0={st_b['h_le0']} h>205={st_b['h_gt205']} h>208={st_b['h_gt208']} h=180={st_b['h_180_pct']}% | w<=0={st_b['w_le0']} w=75={st_b['w_75_pct']}%")
            print(f"  {eid} AFTER : n={st_a['n']:,} h<=0={st_a['h_le0']} h>205={st_a['h_gt205']} h>208={st_a['h_gt208']} h=180={st_a['h_180_pct']}% | w<=0={st_a['w_le0']} w=75={st_a['w_75_pct']}% | fix(h_ref={counts[0]},h_gen={counts[1]},w_ref={counts[2]},w_gen={counts[3]})")
            print(f"  {eid} SPOT  : {st_a['spot']}")
        else:
            print(f"  {eid} (RO)  : n={st_b['n']:,} h<=0={st_b['h_le0']} h>205={st_b['h_gt205']} h>208={st_b['h_gt208']} h=180={st_b['h_180_pct']}% | w<=0={st_b['w_le0']} w=75={st_b['w_75_pct']}%")

    # 3. Phase C: Restore missing pre-1999 pl_hist in 1999_00
    print("\n[Phase C] Pre-1999 Career History Restoration (1999_00/pl_hist_*.dat)")
    ph = restore_1999_pl_hist(args.music_dir, era_loaded["1999_00"][6], args.dry_run)
    print(f"  1999_00 pl_hist BEFORE: {ph['before_players']:,} players / {ph['before_rows']:,} rows")
    print(f"  1999_00 pl_hist AFTER : {ph['after_players']:,} players / {ph['after_rows']:,} rows "
          f"(+{ph['restored_new_players']:,} new players, +{ph['enriched_existing_players']:,} enriched, null_club_rows={ph['null_club_rows']:,})")
    sch = ph["schmeichel_rows"]
    print(f"  Peter Schmeichel (2003043): {len(sch)} rows -> {sch[:4]} ... {sch[-4:] if sch else []}")

    print(f"\nDONE in {time.time() - t0:.1f}s.")


if __name__ == "__main__":
    main()
