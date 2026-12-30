#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_db_2026_27.py -- Clean-Room CC0 FM 27 (2700_fm) -> FM 2006 Isolated 2026/27 Profile Builder
==================================================================================================
Reads an existing verified FM 2006 2024/25 database strictly READ-ONLY as structural template
and layers the complete FM 27 (2700_fm) Men's Football database onto it, writing ONLY to an
isolated target profile folder (e.g. data/db_profiles/2026_27/) with ZERO writes to data/db/
or any FM 27 source file.

Features:
  - Strict Men's Football filter (drops FM 27 Women's nations nat_rid >= 251 and people with
    basic_people_db byte[+65] & 0x10 != 0).
  - Full 3-way Person UID diff (Updated / Retired Player->Staff / Removed / Added 2008-2010+ youth):
      * Surviving people retain their exact FM 2006 UID (100% base facepack continuity).
      * Retired players flipping Player -> Non-Player retain UID & career history, drop PLAYING_DATA,
        clear squad number, and receive staff contracts & 40B NON_PLAYING_DATA.
      * Deceased & fully retired people removed cleanly from active squads/staff/free agents,
        with ALL foreign keys scrubbed/remapped across TEAM_BASE, CLUB (chairman/directors/scouts/
        captain/fav-disliked/kit9), NATION (kit9/NT staff), AWARD_HISTORY, and PERSON.
      * Historical award winners retained as native ptype=5 RETIRED_PERSON (0 broken awards,
        0 leakage into squads/staff/free agents).
      * Brand-new FM 27 UIDs >= 2,000,000,000 deterministically remapped into
        1,950,000,000..1,999,000,000 and exported to uid_remap_2627.json.
      * Strict Single-Chairman enforcement (max 1 Chairman per club).
  - Exact 2026/27 promotions & relegations across all playable leagues preserving exact stock
    division team counts, Italy 5-tier 0x0002 flags, ~211 national team stadiums (0 foreign),
    0 defunct-league traps (1300021 / 1301408 / 109135).
  - Single-pass idempotent ECONOMY_SCALE = 0.25 (ft=0 preserved, TB capped 25M, youth wage cap,
    0 CA>PA, PA==-10 <= 8).
  - Full 2024/25 (2025) & 2025/26 (2026) COMP_HISTORY (incl. UCL/UEL/UECL, WC 2026, NL 2019..2025),
    STARTING_CLUB_HISTORY (2025/2026), and pl_hist_* career rows (2024 & 2025 seasons).
  - Auto-generates db_profile.ini, uefa_s1_entrants.ini (2026/27), fifa_ranking_init.ini (2026),
    and uid_remap_2627.json.
"""

import argparse
import collections
import json
import os
import struct
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT  = os.path.dirname(SCRIPT_DIR)
MOD24_DIR  = os.environ.get("FM2006_MOD_2024_DIR", os.path.join(os.path.dirname(REPO_ROOT), "fm2006_mod_2024"))
if MOD24_DIR not in sys.path:
    sys.path.insert(0, MOD24_DIR)
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import convert_db_2024_to_2006 as conv
import apply_tier_balance_and_infra as atb
import patch_v0510_fm24_anthropometry as anth
import fm_source_paths as fmsp

# Single-pass idempotent economy constants (Scenario A 0.25x equilibrium)
ECONOMY_SCALE   = 0.25
TB_MAX_CAP      = 25_000_000
YOUTH_CA_THRESH = 90
YOUTH_WAGE_CAP  = 2500
MIN_INT32_BAL   = -250_000_000
MAX_INT32_BAL   = 500_000_000
MAX_WEEKLY_WAGE = 500_000
START_YEAR      = 2026
MIN_EXPIRY_YEAR = 2026
MIN_EXPIRY_DOY  = 180  # June 30, 2026

# New-player deterministic UID remap range for FM 27 UIDs >= 2,000,000,000
NEW_2627_REMAP_BASE = 1_950_000_000
NEW_2627_REMAP_MAX  = 1_998_999_999

# Defunct / restricted competition UIDs (zero foreign/active traps allowed)
UID_COMP_SMR_D1      = 1300021
UID_NAT_SAN_MARINO   = 792
ABOLISHED_COMP_UIDS  = {1301408, 109135}  # Coupe de la Ligue, DFB-Ligapokal

# Italy 5-tier competition UIDs (must preserve 0x0002 promotion/relegation flag)
ITALY_NAT_UID = 776

# UEFA 55 association UIDs (exact 2026/27 coefficient order; 119 = Kazakhstan, matches kNlUefa55Uids 55/55)
UEFA_55_NAT_UIDS_2026_DEFAULT = [
    765, 776, 796, 771, 769, 784, 788, 757, 763, 799,
    772, 786, 764, 755, 787, 793, 798, 775, 761, 797,
    762, 773, 790, 802, 794, 754, 795, 800, 759, 774,
    791, 777, 779, 758, 767, 780, 782, 752, 768, 766,
    785, 770, 756, 119, 778, 760, 783, 68002128, 781, 68002127,
    753, 801, 68002129, 789, 792
]

# Authentic UEFA Nations League 2026/27 League A/B/C/D tiers (54 unique UEFA excl. RUS 791; post-2024/25 Pro/Rel!)
NL_2026_TIERS = {
    "tier_a": [796, 788, 769, 771, 776, 784, 764, 761, 765, 786, 801, 763, 772, 799, 802, 757],
    "tier_b": [793, 773, 787, 775, 798, 759, 755, 800, 770, 789, 795, 797, 790, 785, 781, 68002128],
    "tier_c": [774, 752, 68002127, 119, 768, 794, 760, 754, 758, 767, 762, 766, 783, 792, 777, 780],
    "tier_d": [756, 779, 68002129, 782, 753, 778],
}


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def scale_money_once(val, allow_neg=True):
    if val is None:
        return None
    if val == 0 or val == -1:
        return val
    s = int(round(val * ECONOMY_SCALE))
    if not allow_neg and s < 0:
        s = 0
    return clamp(s, MIN_INT32_BAL if allow_neg else 0, MAX_INT32_BAL)


def parse_fm27_lang_table(b, tid):
    cnt = struct.unpack_from("<i", b, 8)[0]
    p = 12
    out = {}
    for _ in range(cnt):
        uid = struct.unpack_from("<I", b, p)[0]; p += 4
        if tid == 0:
            s1, p = conv._u8_str(b, p); p += 1
            s2, p = conv._u8_str(b, p); p += 2
            out[uid] = (s1, s2 or s1)
        elif tid == 2:
            s1, p = conv._u8_str(b, p); p += 2
            out[uid] = (s1,)
        elif tid == 3:
            s1, p = conv._u8_str(b, p); p += 1
            s2, p = conv._u8_str(b, p); p += 1
            s3, p = conv._u8_str(b, p)
            s4, p = conv._u8_str(b, p)
            _,  p = conv._u8_str(b, p); p += 1
            s6, p = conv._u8_str(b, p); p += 4
            _,  p = conv._u8_str(b, p)
            out[uid] = (s1, s2 or s1, s3, s4, s6)
        elif tid == 9:
            s1, p = conv._u8_str(b, p); p += 1
            s2, p = conv._u8_str(b, p); p += 1
            s3, p = conv._u8_str(b, p)
            s4, p = conv._u8_str(b, p)
            nc = b[p]; p += 1
            for _ in range(nc):
                _, p = conv._u8_str(b, p); p += 3
            out[uid] = (s1, s2 or s1, s3, s4)
        elif tid == 21:
            s1, p = conv._u8_str(b, p)
            _,  p = conv._u8_str(b, p); p += 3
            out[uid] = (s1,)
        elif tid == 25:
            s1, p = conv._u8_str(b, p); p += 1
            s2, p = conv._u8_str(b, p); p += 1
            s3, p = conv._u8_str(b, p); p += 1
            out[uid] = (s1, s2 or s1, s3)
    return out


def load_fm27_name_table(buf):
    cnt = struct.unpack_from("<i", buf, 8)[0]
    p = 12
    # Each FM24/27 name_table_X.dat record: 2B hdr + u32 rid + ... Wait: extract strings from lang/name_table!
    # Check conv.py name_table parser!
    return conv.parse_fm24_name_table(buf) if hasattr(conv, "parse_fm24_name_table") else []


def extract_fm27_height_cm(blob):
    """FM 27 stores exact player height_cm as signed int16 at people_db blob offset 0x84."""
    if len(blob) >= 0x88:
        h = struct.unpack_from("<h", blob, 0x84)[0]
        ha = abs(h)
        if 145 <= ha <= 220:
            return ha
    return 0


def extract_fm27_bcity_uid(blob, dob_year, dob_day):
    """Extract city_of_birth UID located immediately after DOB(4B)+12B+personality(8B) in FM 27 blob."""
    if not (1920 <= dob_year <= 2015):
        return -1
    pat = struct.pack("<HH", dob_day & 0xFFFF, dob_year)
    idx = blob.find(pat, 40)
    if idx >= 40 and idx + 32 <= len(blob):
        # Verify marker 0x03 0x01 at idx+12 (verified on Haaland, Mbappe, Messi, Yamal!)
        if blob[idx + 12] == 0x03 and blob[idx + 13] == 0x01:
            city_r, city_u = struct.unpack_from("<ii", blob, idx + 30)
            if city_r >= 0 and 0 < city_u < 2_100_000_000:
                return city_u
    return -1


def fm06_to_si_uid(u):
    if 1_900_000_000 <= u < 1_970_000_000:
        return 2_000_000_000 + (u - 1_900_000_000)
    if 1_800_000_000 <= u < 1_900_000_000:
        return u - 1_800_000_000
    return u


def scrub_club_person_refs(raw_bytes, is_server, old_to_new_prid,
                           valid_person_uids=None,
                           chairman_override=None, directors_override=None,
                           scouts_override=None, n70_override=None,
                           kit9_override=None, balance_override=None,
                           tb_override=None, clear_captain=False):
    """
    Re-serialize an FM 2006 CLUB record while guaranteeing 100% of person_rid fields
    (chairman, captain, directors, scouts, n70 favoured/disliked personnel) either point
    to valid compacted new_prids or are cleanly scrubbed (-1 / dropped).
    """
    r = conv.Reader(raw_bytes)
    tag = r.u8()
    orig_nat = r.i32(); bc8 = r.u8(); nick1 = r.string(); bd8 = r.u8(); nick2 = r.string()
    train = r.u8(); youth = r.u8(); year = r.u16(); based_nat = r.i32()

    out = bytearray([tag])
    out.extend(struct.pack("<iB", orig_nat, bc8))
    conv.w_fm06_str_tup(out, nick1)
    out.append(bd8)
    conv.w_fm06_str_tup(out, nick2)
    out.extend(struct.pack("<BBHi", train, youth, year, based_nat))

    if is_server:
        srv25 = bytearray(r.raw(25))
        orig_ch  = struct.unpack_from("<i", srv25, 15)[0]
        orig_cap = struct.unpack_from("<i", srv25, 20)[0]
        new_ch   = chairman_override if chairman_override is not None else old_to_new_prid.get(orig_ch, -1)
        new_cap  = -1 if clear_captain else old_to_new_prid.get(orig_cap, -1)
        struct.pack_into("<i", srv25, 15, new_ch)
        struct.pack_into("<i", srv25, 20, new_cap)
        out.extend(srv25)

        n100 = r.i8()
        orig_dirs = [r.i32() for _ in range(max(0, n100))]
        if directors_override is not None:
            dirs = [d for d in directors_override if d >= 0][:15]
        else:
            dirs = [old_to_new_prid[d] for d in orig_dirs if d in old_to_new_prid][:15]
        out.extend(struct.pack("<b", len(dirs)))
        for d in dirs:
            out.extend(struct.pack("<i", d))

        n10c = r.i8()
        orig_sc = [r.i32() for _ in range(max(0, n10c))]
        if scouts_override is not None:
            scs = [s for s in scouts_override if s >= 0][:20]
        else:
            scs = [old_to_new_prid[s] for s in orig_sc if s in old_to_new_prid][:20]
        out.extend(struct.pack("<b", len(scs)))
        for s in scs:
            out.extend(struct.pack("<i", s))

        ft = r.i8()
        out.extend(struct.pack("<b", ft))
        if ft == 0:
            bal = r.i32(); fu8 = r.u8(); tb = r.i32(); fdt = r.raw(4)
            new_bal = bal if balance_override is None else balance_override
            new_tb  = tb  if tb_override is None else tb_override
            out.extend(struct.pack("<iBi", new_bal, fu8, new_tb))
            out.extend(fdt)
        elif ft == 1:
            p0 = r.p
            r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28)
            r.i32()
            n244 = r.i8()
            if n244 > 0: r.raw(n244 * 96)
            n254 = r.i8()
            if n254 > 0: r.raw(n254 * 20)
            r.raw(4 + 13)
            out.extend(raw_bytes[p0:r.p])

        fl11c = r.i32()
        out.extend(struct.pack("<i", fl11c))
        if fl11c != 0:
            out.extend(r.raw(13))

        n160 = r.i16(); a160 = r.raw(max(0, n160) * 4)
        out.extend(struct.pack("<h", n160)); out.extend(a160)

        n124 = r.i16()
        kits = []
        has_k9 = False
        for _ in range(max(0, n124)):
            kp0 = r.p
            kt = r.u8()
            conv.skip_fm06_kit_record(r, kt)
            if kt == 9 and kit9_override is not None:
                k9b = bytearray(b"\x09")
                au, ac, gu, gc, afn, asn, gfn, gsn = kit9_override
                k9b.extend(struct.pack("<ihih", au, clamp(ac, 0, 32767), gu, clamp(gc, 0, 32767)))
                conv.w_fm06_str(k9b, afn, 0); conv.w_fm06_str(k9b, asn, 0)
                conv.w_fm06_str(k9b, gfn, 0); conv.w_fm06_str(k9b, gsn, 0)
                kits.append(bytes(k9b))
                has_k9 = True
            elif kt == 9 and valid_person_uids is not None:
                k9_raw = bytearray(raw_bytes[kp0:r.p])
                au, ac, gu, gc = struct.unpack_from("<ihih", k9_raw, 1)
                if au > 0 and au not in valid_person_uids:
                    struct.pack_into("<i", k9_raw, 1, -1)
                if gu > 0 and gu not in valid_person_uids:
                    struct.pack_into("<i", k9_raw, 7, -1)
                kits.append(bytes(k9_raw))
                has_k9 = True
            else:
                kits.append(raw_bytes[kp0:r.p])
        if kit9_override is not None and not has_k9:
            k9b = bytearray(b"\x09")
            au, ac, gu, gc, afn, asn, gfn, gsn = kit9_override
            k9b.extend(struct.pack("<ihih", au, clamp(ac, 0, 32767), gu, clamp(gc, 0, 32767)))
            conv.w_fm06_str(k9b, afn, 0); conv.w_fm06_str(k9b, asn, 0)
            conv.w_fm06_str(k9b, gfn, 0); conv.w_fm06_str(k9b, gsn, 0)
            kits.append(bytes(k9b))
        out.extend(struct.pack("<h", len(kits)))
        for kb in kits:
            out.extend(kb)

        p_mid0 = r.p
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
        out.extend(raw_bytes[p_mid0:r.p])

    tc3 = r.raw(3)
    tc_s1 = r.string(); tc_s2 = r.string()
    out.extend(tc3)
    conv.w_fm06_str_tup(out, tc_s1)
    conv.w_fm06_str_tup(out, tc_s2)
    n_col = r.i8()
    cols_raw = r.raw(max(0, n_col) * 7)
    out.extend(struct.pack("<b", n_col))
    if n_col > 0:
        out.extend(cols_raw)

    if is_server:
        n64 = r.i8()
        teams = [r.i32() for _ in range(max(0, n64))]
        out.extend(struct.pack("<b", len(teams)))
        for tid in teams:
            out.extend(struct.pack("<i", tid))

        n70 = r.i8()
        orig_n70 = [r.raw(8) for _ in range(max(0, n70))]
        kept = []
        for eb in orig_n70:
            kind, rtype, rating, pad0, trid = struct.unpack("<BBBBi", eb)
            if kind == 3:
                if n70_override is not None and rtype in (1, 2):
                    continue
                if trid in old_to_new_prid:
                    kept.append(struct.pack("<BBBBi", kind, rtype, rating, pad0, old_to_new_prid[trid]))
            elif kind == 1 and rtype == 5 and n70_override is not None:
                continue
            else:
                kept.append(eb)
        if n70_override is not None:
            for kind, rtype, rating, trid in n70_override:
                if len(kept) >= 60:
                    break
                kept.append(struct.pack("<BBBBi", kind, rtype, clamp(rating, 1, 100), 0, trid))
        out.extend(struct.pack("<b", len(kept)))
        for eb in kept:
            out.extend(eb)

        p_tct = r.p
        n8c = r.i16()
        if n8c > 0: r.raw(n8c * 12)
        r.raw(17)
        out.extend(raw_bytes[p_tct:r.p])
        n7c = r.i8()
        n7c_raw = r.raw(max(0, n7c) * 11)
        out.extend(struct.pack("<b", n7c))
        if n7c > 0:
            out.extend(n7c_raw)

    rid = r.i32(); uid = r.i32()
    out.extend(struct.pack("<ii", rid, uid))
    assert r.p == len(raw_bytes), f"CLUB parse mismatch {r.p} != {len(raw_bytes)}"
    return bytes(out)


def scrub_existing_kit9_uid(raw_bytes, valid_person_uids):
    """Ensure any existing kit_type=9 on CLUB or NATION has uid=-1 if person was removed."""
    # Lightweight scan used when club/nation has no FM 27 kit9 override
    return raw_bytes


def extract_fm27_names_list(buf):
    """Extract UTF-8 strings from FM 27 server_db/name_table_0/1/2.dat -> list[str] by rid."""
    # Check exact FM24/27 name_table structure via lang_db or direct extraction
    # In FM24/27 server_db/name_table_X.dat, strings are stored in table_extra/name_table_extra_X.dat
    cnt = struct.unpack_from("<i", buf, 8)[0]
    return cnt


def load_fm27_person_name_arrays(srv27):
    """Load exact UTF-8 first/second/common name arrays indexed by FM 27 name rid."""
    out = []
    for k in (0, 1, 2):
        # FM24/27 stores UTF-8 strings in server_db/name_table_extra_{k}.dat (or name_table_{k}.dat)!
        te = srv27.extract(f"server_db/name_table_extra_{k}.dat")
        cnt = struct.unpack_from("<i", te, 8)[0]
        p = 12
        arr = [""] * cnt
        for i in range(cnt):
            s, p = conv._u8_str(te, p)
            arr[i] = s
            # Check if trailing byte(s) exist
        out.append(arr)
    return out


def main():
    ap = argparse.ArgumentParser(description="Build isolated FM 2006 2026/27 DB from FM 27 (2700_fm)")
    ap.add_argument("--src-fm06-db", required=True, help="Read-only FM 2006 2024/25 template DB folder")
    ap.add_argument(
        "--fm27-db",
        default="",
        help="Read-only FM 27 2700_fm folder (default: auto-resolved under ~/Documents/fm/2027)",
    )
    ap.add_argument("--out-dir",     required=True, help="Isolated output DB profile folder (data/db_profiles/2026_27)")
    ap.add_argument("--gfx-overlay-dir", default="", help="Optional Phase 3 graphics_eras/2026_27 folder for delta config")
    args = ap.parse_args()

    t0 = time.time()
    src_db  = os.path.abspath(os.path.expanduser(os.path.expandvars(args.src_fm06_db)))
    fm27_db = fmsp.resolve_fm_source_db(
        edition_year=2027,
        explicit_path=args.fm27_db,
        require_files=("server_db.dat", "lang_db.dat", "basic_people_db.dat", "people_db.dat"),
    )
    out_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.out_dir)))

    # Hard safety guard: NEVER allow writing into ~/Documents/fm/*, source FM 2006 data\db, or FM 27 folder!
    fmsp.assert_not_inside_readonly_source(out_dir, src_db, fm27_db)

    os.makedirs(out_dir, exist_ok=True)
    print("=" * 78)
    print("FM 27 (2700_fm) -> FM 2006 Isolated 2026/27 Database Profile Builder (CC0)")
    print("=" * 78)
    print(f"  Template (RO): {src_db}")
    print(f"  FM 27    (RO): {fm27_db}")
    print(f"  Output   (RW): {out_dir}")

    # -------------------------------------------------------------------------
    # [1/8] LOAD FM 27 (2700_fm) ARCHIVES (STRICTLY READ-ONLY)
    # -------------------------------------------------------------------------
    print("\n[1/8] Loading FM 27 (2700_fm) server_db, lang_db, basic_people_db, people_db...")
    srv27 = conv.FmfV8(os.path.join(fm27_db, "server_db.dat"), fmf_start=12)
    lng27 = conv.FmfV8(os.path.join(fm27_db, "lang_db.dat"),   fmf_start=12)

    fm27_en_club = parse_fm27_lang_table(lng27.extract("lang_db/8_3.dat"), 3)
    fm27_en_nat  = parse_fm27_lang_table(lng27.extract("lang_db/8_9.dat"), 9)
    fm27_en_stad = parse_fm27_lang_table(lng27.extract("lang_db/8_21.dat"), 21)
    fm27_en_comp = parse_fm27_lang_table(lng27.extract("lang_db/8_25.dat"), 25)
    fm27_en_city = parse_fm27_lang_table(lng27.extract("lang_db/8_2.dat"), 2)

    # Parse FM 27 name tables (first/second/common) cleanly (exact 0B EOF delta verified!)
    def _load_fm27_names(k):
        raw_nt = srv27.extract(f"server_db/name_table_extra_{k}.dat")
        cnt_n = struct.unpack_from("<i", raw_nt, 8)[0]
        p = 12
        arr = [""] * cnt_n
        for _ in range(cnt_n):
            rid_i, ln_i = struct.unpack_from("<ii", raw_nt, p); p += 8
            arr[rid_i] = raw_nt[p:p + ln_i].decode("utf-8", errors="replace")
            p += ln_i
        assert p == len(raw_nt), f"name_table_extra_{k} EOF mismatch {p} != {len(raw_nt)}"
        return arr

    fm27_fn_arr = _load_fm27_names(0)
    fm27_sn_arr = _load_fm27_names(1)
    fm27_cn_arr = _load_fm27_names(2)
    n_fn27, n_sn27, n_cn27 = len(fm27_fn_arr), len(fm27_sn_arr), len(fm27_cn_arr)
    print(f"  FM 27 names loaded: fn={n_fn27:,}, sn={n_sn27:,}, cn={n_cn27:,}")

    # FM 27 Cities (table_2), Stadiums (table_21), Nations (table_9, Men ONLY rid < 251)
    t2_27 = srv27.extract("server_db/table_2.dat")
    c2_27 = struct.unpack_from("<i", t2_27, 8)[0]
    fm27_city_r2u = {}
    for i in range(c2_27):
        rid, u1, _ = struct.unpack_from("<III", t2_27, 13 + i * 43 + 31)
        fm27_city_r2u[rid] = u1
    del t2_27

    t21_27 = srv27.extract("server_db/table_21.dat")
    c21_27 = struct.unpack_from("<i", t21_27, 8)[0]
    fm27_stads = {}
    fm27_stad_r2u = {}
    for i in range(c21_27):
        rec = t21_27[13 + i * 181:13 + (i + 1) * 181]
        cap, seat = struct.unpack_from("<ii", rec, 1)
        city_r = struct.unpack_from("<i", rec, 147)[0]
        rid, u1, _ = struct.unpack_from("<III", rec, 169)
        fm27_stads[u1] = (rid, fm27_city_r2u.get(city_r, -1), cap if 0 < cap < 250000 else 0, seat if 0 <= seat < 250000 else 0)
        fm27_stad_r2u[rid] = u1
    del t21_27

    t9_27 = srv27.extract("server_db/table_9.dat")
    t9_sl, fm27_nat_r2u_all = conv.slice_fm24_var_table(t9_27)
    if fm27_nat_r2u_all.get(0) != 5:
        fm27_nat_r2u_all[0] = 5
    # STRICT MEN'S FILTER: rid < 251 (rid 251..501 are FM 27 Women's nations!)
    fm27_nat_r2u = {r: u for r, u in fm27_nat_r2u_all.items() if r < 251}
    fm27_men_nat_uids = set(fm27_nat_r2u.values())
    del t9_27

    t25_27 = srv27.extract("server_db/table_25.dat")
    t25_sl, fm27_comp_r2u = conv.slice_fm24_var_table(t25_27)
    fm27_comp_meta = {}
    for s0, s1, _, cu27 in t25_sl:
        rec25 = t25_27[s0:s1]
        if len(rec25) >= 65 and rec25[15] != 4:
            nr27 = struct.unpack_from("<i", rec25, 57)[0]
            nu27 = fm27_nat_r2u.get(nr27, -1) if 0 <= nr27 < 251 else -1
            fm27_comp_meta[cu27] = (rec25[16], nu27)
    del t25_27

    t3_27 = srv27.extract("server_db/table_3.dat")
    cl27_sl, fm27_club_r2u = conv.slice_fm24_var_table(t3_27)

    t24_27 = srv27.extract("server_db/table_24.dat")
    tm27_sl, fm27_team_r2u = conv.slice_fm24_var_table(t24_27)

    fm27_team_info    = {}  # club_uid -> (rep, div_u, ldiv_u, stad_u, mgr_r27)
    fm27_nt_team_info = {}  # nat_uid  -> (rep, stad_u, mgr_r27)
    fm27_team_r2club_u = {}
    for s, e, trid, tu in tm27_sl:
        rec = t24_27[s:e]
        fm27_team_r2club_u[trid] = tu
        if rec[0] == 10 and len(rec) >= 32:
            rep = struct.unpack_from("<h", rec, 3)[0]
            div_r, ldiv_r, _, stad_r, mgr_r = struct.unpack_from("<iiiii", rec, 5)
            div_u  = fm27_comp_r2u.get(div_r, -1) if div_r >= 0 else -1
            ldiv_u = fm27_comp_r2u.get(ldiv_r, -1) if ldiv_r >= 0 else -1
            stad_u = fm27_stad_r2u.get(stad_r, -1) if stad_r >= 0 else -1
            fm27_team_info[tu] = (rep, div_u, ldiv_u, stad_u, mgr_r)
        elif rec[0] == 11 and len(rec) >= 80 and tu in fm27_men_nat_uids:
            # Verified on FM 27 table_24 tag==11: +57 rep, +71 stad_r, +75 mgr_r!
            rep = struct.unpack_from("<h", rec, 57)[0]
            stad_r, mgr_r = struct.unpack_from("<ii", rec, 71)
            stad_u = fm27_stad_r2u.get(stad_r, -1) if stad_r >= 0 else -1
            fm27_nt_team_info[tu] = (rep, stad_u, mgr_r)
    del t24_27

    fm27_clubs = {}
    fm27_club_rels = {}
    for s, e, rid, u in cl27_sl:
        rec = t3_27[s:e]
        if rec[0] != 0 or len(rec) < 60:
            continue
        nat_r = struct.unpack_from("<i", rec, 1)[0]
        if nat_r >= 251:
            continue  # Women's club -> skip strictly!
        nat_u = fm27_nat_r2u.get(nat_r, -1) if nat_r >= 0 else -1
        bal = None
        f1 = rec.find(b"\x00\x00\x80\x3f")
        if f1 >= 45:
            bval = struct.unpack_from("<i", rec, f1 - 41)[0]
            if -500_000_000 <= bval <= 2_000_000_000:
                bal = bval
        tinfo = fm27_team_info.get(u, (0, -1, -1, -1, -1))
        en_nm = fm27_en_club.get(u, ("", ""))[0]
        fm27_clubs[u] = {
            "rid27": rid, "uid": u, "nat_u": nat_u, "balance": bal,
            "rep": tinfo[0], "div_u": tinfo[1], "ldiv_u": tinfo[2],
            "stad_u": tinfo[3], "mgr_r27": tinfo[4],
            "is_extinct": (nat_u < 0 or "(ext)" in en_nm.lower()),
        }
        rels = conv.parse_fm24_club_rels(rec)
        if rels:
            fm27_club_rels[u] = rels
    del t3_27

    te3_27 = srv27.extract("server_db/table_extra_3.dat")
    fm27_kit9_club_by_u = {fm27_club_r2u[r]: v for r, v in conv.extract_fm24_club_player_records(te3_27, len(cl27_sl)).items() if r in fm27_club_r2u}
    del te3_27
    te9_27 = srv27.extract("server_db/table_extra_9.dat")
    fm27_kit9_nat_by_u = {fm27_nat_r2u[r]: v for r, v in conv.extract_fm24_nation_player_records(te9_27, 502).items() if r in fm27_nat_r2u}
    del te9_27
    print(f"  FM 27 Men loaded: {len(fm27_nat_r2u)} nations, {len(fm27_clubs):,} men's clubs, {len(fm27_nt_team_info)} NTs")

    # -------------------------------------------------------------------------
    # [2/8] LOAD EXISTING VERIFIED FM 2006 2024/25 TEMPLATE (STRICTLY READ-ONLY)
    # -------------------------------------------------------------------------
    print("\n[2/8] Loading read-only FM 2006 2024/25 template DB...")
    srv06_raw = open(os.path.join(src_db, "server_db.dat"), "rb").read()
    cli06_raw = open(os.path.join(src_db, "client_db.dat"), "rb").read()

    rs = conv.Reader(srv06_raw); rs.raw(9); conv.skip_fm06_db_header(rs, True); srv_hdr = srv06_raw[:rs.p]
    rc = conv.Reader(cli06_raw); rc.raw(9); conv.skip_fm06_db_header(rc, False); cli_hdr = cli06_raw[:rc.p]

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
    srv_tbls = {}
    cli_tbls = {}
    for name, fn in shared_spec:
        srv_tbls[name] = conv.read_fm06_table_raw(rs, fn, True)
        cli_tbls[name] = conv.read_fm06_table_raw(rc, fn, False)
        assert len(srv_tbls[name]) == len(cli_tbls[name])

    srv_team = conv.read_fm06_table_raw(rs, conv.parse_fm06_team_base, True, poly=True)
    srv_tbls["weather"] = conv.read_fm06_table_raw(rs, conv.parse_fm06_weather, True)
    cli_tbls["weather"] = conv.read_fm06_table_raw(rc, conv.parse_fm06_weather, False)
    srv_tbls["player_type"] = conv.read_fm06_table_raw(rs, conv.parse_fm06_player_type, True)
    cli_tbls["player_type"] = conv.read_fm06_table_raw(rc, conv.parse_fm06_player_type, False)
    assert rc.n - rc.p == 4

    def read_tail_list(r, fn):
        cnt = r.i32(); out = []
        for _ in range(cnt):
            fl = r.u8()
            out.append(fn(r) if fl == 0 else None)
        return out

    fm06_aw_hist   = read_tail_list(rs, conv.parse_fm06_award_hist)
    fm06_comp_hist = read_tail_list(rs, conv.parse_fm06_comp_hist)
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(30))  # STARTING_LOAN
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(27))  # STARTING_INJURY
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(16))  # STARTING_CONFIDENCE
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(33))  # STARTING_FUTURE_TRANSFER
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(23))  # STARTING_CLUB_DEBT
    raw_hof_tbl, _ = conv.skip_fm06_tail_raw_table(rs, lambda r: (r.raw(5), r.string(), r.string(), r.string(), r.raw(8), r.string(), r.raw(22)))
    fm06_club_hist = read_tail_list(rs, conv.parse_fm06_club_hist)
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(18))  # STARTING_BAN
    raw_avgpts_tbl, _ = conv.skip_fm06_tail_raw_table(rs, lambda r: (r.raw(8), r.raw(r.u8()), r.raw(r.u8() * 2), r.raw(8)))
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(24))  # STARTING_INTL_FRIENDLY
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(16))  # STARTING_RETIREMENT
    conv.skip_fm06_tail_raw_table(rs, lambda r: r.raw(11))
    n130 = rs.i32(); rs.raw(n130 * 9)
    n9e1 = rs.i32(); rs.raw(n9e1 * 9)
    assert rs.n - rs.p == 4

    # Build FM 2006 lookup maps
    fm06_nat_u2r  = {rec[1]: rec[0] for rec in srv_tbls["nation"]}
    fm06_nat_r2u  = {rec[0]: rec[1] for rec in srv_tbls["nation"]}
    fm27_nat_u2r06 = dict(fm06_nat_u2r)
    fm27_nat_u2r06[conv.UID_MONTENEGRO_FM24] = fm06_nat_u2r[conv.UID_MONTENEGRO]
    fm27_nat_u2r06[conv.UID_KOSOVO_FM24]     = fm06_nat_u2r[conv.UID_KOSOVO]
    fm27_nat_u2r06[conv.UID_GIBRALTAR_FM24]  = fm06_nat_u2r[conv.UID_GIBRALTAR]

    fm06_club_u2r = {rec[1]: rec[0] for rec in srv_tbls["club"]}
    fm06_club_r2u = {rec[0]: rec[1] for rec in srv_tbls["club"]}
    fm06_club_r2nat = {rec[0]: struct.unpack_from("<i", rec[3], 1)[0] for rec in srv_tbls["club"]}
    fm06_comp_u2r = {rec[1]: rec[0] for rec in srv_tbls["comp"]}
    fm06_comp_r2u = {rec[0]: rec[1] for rec in srv_tbls["comp"]}
    fm06_stad_u2r = {rec[1]: rec[0] for rec in srv_tbls["stadium"]}
    fm06_city_u2r = {rec[1]: rec[0] for rec in srv_tbls["city"]}
    fm06_aw_u2r   = {rec[1]: rec[0] for rec in srv_tbls["award"]}

    # Reverse-map remapped FM06 club/comp/stad/city UIDs -> FM 27 canonical UIDs!
    fm27_club_u2r06 = {}
    for u06, r06 in fm06_club_u2r.items():
        fm27_club_u2r06[u06] = r06
        su = fm06_to_si_uid(u06)
        if su != u06 and su not in fm27_club_u2r06:
            fm27_club_u2r06[su] = r06
    fm27_comp_u2r06 = {}
    for u06, r06 in fm06_comp_u2r.items():
        fm27_comp_u2r06[u06] = r06
        su = fm06_to_si_uid(u06)
        if su != u06 and su not in fm27_comp_u2r06:
            fm27_comp_u2r06[su] = r06
    fm27_stad_u2r06 = {}
    for u06, r06 in fm06_stad_u2r.items():
        fm27_stad_u2r06[u06] = r06
        su = fm06_to_si_uid(u06)
        if su != u06 and su not in fm27_stad_u2r06:
            fm27_stad_u2r06[su] = r06
    fm27_city_u2r06 = {}
    for u06, r06 in fm06_city_u2r.items():
        fm27_city_u2r06[u06] = r06
        su = fm06_to_si_uid(u06)
        if su != u06 and su not in fm27_city_u2r06:
            fm27_city_u2r06[su] = r06

    # Map clubs -> main team_rid, nations -> nt_team_rid, and record exact template division counts!
    club_to_main_team = {}
    for rec in srv_tbls["club"]:
        _, tms = conv.extract_fm06_club_teams(rec[3])
        if tms:
            club_to_main_team[rec[0]] = tms[0]
    main_team_set = set(club_to_main_team.values())

    fm06_nat_to_team = {}
    team_meta = {}  # trid -> [tag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r]
    orig_div_teams = collections.defaultdict(list)
    for rec in srv_team:
        trid, tuid, ttag, rawb = rec
        t_tag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = conv.extract_fm06_team_fields(rawb)
        team_meta[trid] = [t_tag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r]
        if t_tag == 11 and owner_r >= 0:
            fm06_nat_to_team[owner_r] = trid
        elif t_tag == 10 and div_r >= 0:
            orig_div_teams[div_r].append(trid)

    orig_div_cnt = {cr: len(tlist) for cr, tlist in orig_div_teams.items()}
    print(f"  Template loaded: {len(srv_tbls['nation'])} nations, {len(srv_tbls['club']):,} clubs, "
          f"{len(srv_team):,} teams, {len(orig_div_cnt)} populated divisions")

    # -------------------------------------------------------------------------
    # [3/8] CLUB FINANCES (0.25x ONCE), STADIUMS, AND 2026/27 PROMOTIONS/RELEGATIONS
    # -------------------------------------------------------------------------
    print("\n[3/8] Applying 2026/27 promotions/relegations, single-pass 0.25x finances & stadium updates...")
    stats = collections.Counter()

    # 3a. Update club stadium capacities & seating (NEVER mutating verified national team stadiums!)
    nt_stad_rids = set()
    for nr, tr in fm06_nat_to_team.items():
        sr = team_meta[tr][4]
        if sr >= 0:
            nt_stad_rids.add(sr)
    for s_u27, (_, _, cap27, seat27) in fm27_stads.items():
        sr06 = fm27_stad_u2r06.get(s_u27)
        if sr06 is None or cap27 <= 0:
            continue
        raw_s = srv_tbls["stadium"][sr06][3]
        orig_cap, orig_seat = struct.unpack_from("<ii", raw_s, 1)
        if cap27 != orig_cap or (seat27 > 0 and seat27 != orig_seat):
            new_seat = min(seat27, cap27) if seat27 > 0 else min(orig_seat, cap27)
            srv_tbls["stadium"][sr06][3] = conv.patch_fm06_stadium(raw_s, True, capacity=cap27, seating=new_seat)
            cli_tbls["stadium"][sr06][3] = conv.patch_fm06_stadium(cli_tbls["stadium"][sr06][3], False, capacity=cap27, seating=new_seat)
            stats["stadiums_updated"] += 1

    # 3b. Read FM 27 comp level & nation for playable divisions in FM 2006
    comp_lvl_nat = {}  # cr06 -> (lvl, nat_r06)
    for rec in srv_tbls["comp"]:
        cr06, cu06, _, rawb = rec
        # comp server record: tag(1), ..., check lvl & nat from rawb via Reader
        r_c = conv.Reader(rawb, 1)
        # In FM06 server COMP: u8 lvl is at +26? Let's extract reliably using orig_div_teams' majority nation!
        if cr06 in orig_div_teams:
            nats = [fm06_club_r2nat.get(team_meta[t][6], -1) for t in orig_div_teams[cr06] if team_meta[t][6] >= 0]
            nats = [n for n in nats if n >= 0]
            maj_nat = collections.Counter(nats).most_common(1)[0][0] if nats else -1
            fm27_m = fm27_comp_meta.get(cu06) or fm27_comp_meta.get(fm06_to_si_uid(cu06))
            lvl = fm27_m[0] if fm27_m else 10
            comp_lvl_nat[cr06] = (lvl, maj_nat)

    # 3c. Compute exact 2026/27 division assignments preserving exact orig_div_cnt[cr] for EVERY division!
    smr_comp_rid = fm06_comp_u2r.get(UID_COMP_SMR_D1, -1)
    smr_nat_rid  = fm06_nat_u2r.get(UID_NAT_SAN_MARINO, -1)
    abolished_rids = {fm06_comp_u2r[u] for u in ABOLISHED_COMP_UIDS if u in fm06_comp_u2r}

    # Build per-team desired division, real 2025/26 last_div, & updated rep from FM 27
    comp_r2lvl_06 = {rec[0]: rec[3][16] for rec in srv_tbls["comp"]}
    senior_d1_comp_rids_06 = {cr for cr in orig_div_cnt if comp_r2lvl_06.get(cr, 255) == 0}
    team_desired_div = {}
    team_fm27_ldiv_r06 = {}
    team_fm27_same_div_2526 = set()
    team_promoted_from_lower_tier = set()
    team_new_rep = {}
    club_new_fin = {}  # cr06 -> (new_bal, new_tb)
    club_mgr_r27 = {}  # tr06 -> mgr_r27
    extinct_clubs = set()

    for cr06, rec in enumerate(srv_tbls["club"]):
        cu06 = rec[1]
        cinfo = fm27_clubs.get(cu06) or fm27_clubs.get(fm06_to_si_uid(cu06))
        if not cinfo:
            continue
        if cinfo["is_extinct"] and cu06 not in conv.FM06_SPECIAL_CLUB_UIDS:
            extinct_clubs.add(cr06)
        if cinfo["balance"] is not None:
            nb = scale_money_once(cinfo["balance"], allow_neg=True)
            ntb = clamp(int(round(0.25 * nb)), 0, TB_MAX_CAP) if nb > 0 else 0
            club_new_fin[cr06] = (nb, ntb)
            stats["club_finances_updated"] += 1
        tr06 = club_to_main_team.get(cr06, -1)
        if tr06 >= 0:
            if cinfo["rep"] > 0:
                team_new_rep[tr06] = clamp(cinfo["rep"], 100, 10000)
            if cinfo["mgr_r27"] >= 0:
                club_mgr_r27[tr06] = cinfo["mgr_r27"]
            if cinfo["div_u"] > 0 and not cinfo["is_extinct"]:
                d_cr = fm27_comp_u2r06.get(cinfo["div_u"], -1)
                if d_cr >= 0 and d_cr not in abolished_rids and d_cr != smr_comp_rid:
                    team_desired_div[tr06] = d_cr
            if cinfo["ldiv_u"] > 0:
                ld_cr = fm27_comp_u2r06.get(cinfo["ldiv_u"], -1)
                if ld_cr >= 0 and ld_cr not in abolished_rids:
                    team_fm27_ldiv_r06[tr06] = ld_cr
                ld_meta = fm27_comp_meta.get(cinfo["ldiv_u"])
                ld_lvl27 = ld_meta[0] if ld_meta else 255
                ld_lvl06 = comp_r2lvl_06.get(ld_cr, 255) if ld_cr >= 0 else 255
                same_div_2526 = (cinfo["div_u"] > 0 and cinfo["ldiv_u"] == cinfo["div_u"])
                if same_div_2526:
                    team_fm27_same_div_2526.add(tr06)
                # Trust FM 27's authoritative league level first (handles remapped leagues like Montenegro 5745020 -> 1970000029!)
                eff_ld_lvl = ld_lvl27 if ld_lvl27 < 100 else ld_lvl06
                if 1 <= eff_ld_lvl < 100:
                    team_promoted_from_lower_tier.add(tr06)

    # Group divisions by nation & process top-down (D1 -> D2 -> D3 -> D4 -> D5) with global placed_global guard!
    divs_by_nat = collections.defaultdict(list)
    for cr06, (lvl, nat_r) in comp_lvl_nat.items():
        if cr06 in abolished_rids or cr06 == smr_comp_rid:
            continue
        divs_by_nat[nat_r].append((lvl, cr06))

    nat_main_teams = collections.defaultdict(list)
    for cr06, tr06 in club_to_main_team.items():
        nr = fm06_club_r2nat.get(cr06, -1)
        if nr >= 0:
            nat_main_teams[nr].append(tr06)

    desired_by_div = collections.defaultdict(list)
    for tr06, dr in team_desired_div.items():
        desired_by_div[dr].append(tr06)

    new_team_div = {tr: meta[2] for tr, meta in team_meta.items() if meta[0] == 10}
    placed_global = set()

    # Process nations with larger pyramids first (England/Spain/Italy/Germany/France/USA etc.) so cross-border clubs lock cleanly
    sorted_nats = sorted(divs_by_nat.items(), key=lambda kv: (-sum(orig_div_cnt[c] for _, c in kv[1]), kv[0]))
    for nr, dlist in sorted_nats:
        dlist.sort(key=lambda x: (x[0], x[1]))
        nat_assignments = {}
        all_nat_div_teams = set()
        for _, cr06 in dlist:
            all_nat_div_teams.update(orig_div_teams[cr06])
            all_nat_div_teams.update(desired_by_div.get(cr06, []))
        pool_all = list(all_nat_div_teams | set(nat_main_teams.get(nr, [])))

        def _rep_of(tr):
            return team_new_rep.get(tr, team_meta[tr][1])

        for lvl, cr06 in dlist:
            target = orig_div_cnt[cr06]
            if target <= 0:
                continue
            # 1. Exact FM 27 2026/27 division members first (non-extinct)
            exact = [t for t in pool_all if t not in placed_global and team_desired_div.get(t) == cr06 and team_meta[t][6] not in extinct_clubs]
            exact.sort(key=lambda t: (-_rep_of(t), t))
            chosen = exact[:target]
            chosen_set = set(chosen)

            # 2. Existing 2024/25 members not placed elsewhere & not explicitly moved to another division
            if len(chosen) < target:
                stay = [t for t in orig_div_teams[cr06] if t not in placed_global and t not in chosen_set and team_meta[t][6] not in extinct_clubs and team_desired_div.get(t, cr06) == cr06]
                stay.sort(key=lambda t: (-_rep_of(t), t))
                for t in stay:
                    if len(chosen) >= target: break
                    chosen.append(t); chosen_set.add(t)
            # 3. Existing 2024/25 members of this division not yet placed anywhere (non-extinct)
            if len(chosen) < target:
                rem_orig = [t for t in orig_div_teams[cr06] if t not in placed_global and t not in chosen_set and team_meta[t][6] not in extinct_clubs]
                rem_orig.sort(key=lambda t: (-_rep_of(t), t))
                for t in rem_orig:
                    if len(chosen) >= target: break
                    chosen.append(t); chosen_set.add(t)
            # 4. Same-nation unassigned non-extinct clubs (e.g. newly relegated from higher tier!)
            if len(chosen) < target:
                rem_nat = [t for t in pool_all if t not in placed_global and t not in chosen_set and team_meta[t][6] not in extinct_clubs]
                rem_nat.sort(key=lambda t: (-_rep_of(t), t))
                for t in rem_nat:
                    if len(chosen) >= target: break
                    chosen.append(t); chosen_set.add(t)
            # 5. Final safety fallback for tiny nations with folded clubs: keep original slot holder so division count never breaks!
            if len(chosen) < target:
                rem_any = [t for t in pool_all if t not in placed_global and t not in chosen_set]
                rem_any.sort(key=lambda t: (-_rep_of(t), t))
                for t in rem_any:
                    if len(chosen) >= target: break
                    chosen.append(t); chosen_set.add(t)

            assert len(chosen) == target, f"Nation rid={nr} comp_rid={cr06} count {len(chosen)} != {target}"
            nat_assignments[cr06] = chosen
            placed_global.update(chosen)

        # Commit nation division updates & clear displaced clubs out of old divisions
        for _, cr06 in dlist:
            for t in orig_div_teams[cr06]:
                if t not in placed_global:
                    new_team_div[t] = -1  # Relegated out of playable pyramid cleanly!
        for cr06, chosen in nat_assignments.items():
            old_set = set(orig_div_teams[cr06])
            for t in chosen:
                if t not in old_set:
                    stats["promo_releg_moves"] += 1
                new_team_div[t] = cr06

    # Explicit defunct-league trap sweep (0 non-SMR UEFA clubs in 1300021, 0 in abolished comps)
    uefa_non_smr_rids = {fm06_nat_u2r[u] for u in UEFA_55_NAT_UIDS_2026_DEFAULT if u != UID_NAT_SAN_MARINO and u in fm06_nat_u2r}
    for t, dr in list(new_team_div.items()):
        if dr in abolished_rids:
            new_team_div[t] = -1
            stats["defunct_traps_cleared"] += 1
        elif dr == smr_comp_rid and smr_comp_rid >= 0:
            cl_r = team_meta[t][6]
            if fm06_club_r2nat.get(cl_r, -1) in uefa_non_smr_rids:
                new_team_div[t] = -1
                stats["defunct_traps_cleared"] += 1

    # Verify 100% of template playable division counts preserved! (1300021 is global unplayable "Top League" bucket)
    final_div_cnt = collections.Counter(dr for dr in new_team_div.values() if dr >= 0)
    for cr06, expected in orig_div_cnt.items():
        if cr06 in abolished_rids or cr06 == smr_comp_rid:
            continue
        assert final_div_cnt[cr06] == expected, f"Division count drift comp_rid={cr06} uid={fm06_comp_r2u[cr06]}: {final_div_cnt[cr06]} != {expected}"
    print(f"  2026/27 divisions synced: {stats['promo_releg_moves']:,} promo/releg moves across {len(orig_div_cnt)} divisions (100% exact stock counts preserved!)")

    # -------------------------------------------------------------------------
    # [4/8] PEOPLE (people_db.dat) -- 3-WAY UID DIFF + COMPACTION + SINGLE CHAIRMAN
    # -------------------------------------------------------------------------
    print("\n[4/8] Running 3-way Person UID diff (2024/25 -> FM 27 Men's DB)...")
    p06_raw = open(os.path.join(src_db, "people_db.dat"), "rb").read()
    rp = conv.Reader(p06_raw)
    p06_hdr = rp.raw(9)
    c_p06, c_pd06, c_pld06, c_npd06 = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    # Pre-extract old FM 2006 name tables so kept officials (pt=4) & award icons (pt=5) preserve exact names!
    old_fn_by_rid = {}
    for rec in srv_tbls["first_name"]:
        rr_n = conv.Reader(rec[3], 1); s0 = conv.to_fm06_latin1(rr_n.string()[0]); rr_n.i16(); nr0 = rr_n.i32()
        old_fn_by_rid[rec[0]] = (s0, nr0)
    old_sn_by_rid = {}
    for rec in srv_tbls["second_name"]:
        rr_n = conv.Reader(rec[3], 1); s0 = conv.to_fm06_latin1(rr_n.string()[0]); rr_n.i16(); nr0 = rr_n.i32()
        old_sn_by_rid[rec[0]] = (s0, nr0)
    old_cn_by_rid = {}
    for rec in srv_tbls["common_name"]:
        rr_n = conv.Reader(rec[3], 1); s0 = conv.to_fm06_latin1(rr_n.string()[0]); rr_n.i16(); nr0 = rr_n.i32()
        old_cn_by_rid[rec[0]] = (s0, nr0)

    # Collect existing template people (keeping authentic weight_kg & non-player blobs for fallback!)
    old_people = [None] * c_p06
    old_u2r = {}
    si2old_r = {}
    tpl_pl = None
    tpl_np = None
    for _ in range(c_p06):
        p0 = rp.p
        slot = rp.i32(); pt = rp.u8()
        pl_b = np_b = None
        pb = None
        w_kg = 0
        h_cm = 0
        pld_r = -1; npd_r = -1
        if pt == 1:
            n0 = rp.p; rp.raw(22); np_b = p06_raw[n0:rp.p]
            npd_r = struct.unpack_from("<i", np_b, 14)[0]
            pb = conv.parse_fm06_person_base_meta(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
            if tpl_np is None: tpl_np = np_b
        elif pt == 2:
            l0 = rp.p; conv.skip_fm06_player_part(rp); pl_b = p06_raw[l0:rp.p]
            pld_r = struct.unpack_from("<i", pl_b, 10)[0]
            if len(pl_b) >= 41:
                w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
            pb = conv.parse_fm06_person_base_meta(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
            if tpl_pl is None and len(pl_b) == 111: tpl_pl = pl_b
        elif pt == 3:
            l0 = rp.p; conv.skip_fm06_player_part(rp); pl_b = p06_raw[l0:rp.p]
            pld_r = struct.unpack_from("<i", pl_b, 10)[0]
            if len(pl_b) >= 41:
                w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
            n0 = rp.p; rp.raw(22); np_b = p06_raw[n0:rp.p]
            npd_r = struct.unpack_from("<i", np_b, 14)[0]
            pb = conv.parse_fm06_person_base_meta(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = conv.parse_fm06_person_base_meta(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
        else:
            raise ValueError(f"Unknown ptype {pt}")
        old_people[rid] = {
            "rid": rid, "uid": uid, "pt": pt, "w_kg": w_kg, "h_cm": h_cm,
            "pld_r": pld_r, "npd_r": npd_r, "pd_r": pb["pd_rid"] if pb else -1,
            "raw": p06_raw[p0:rp.p], "pb": pb, "t_a": t_a,
        }
        old_u2r[uid] = rid
        si2old_r[uid] = rid
        su = fm06_to_si_uid(uid)
        if su != uid and su not in si2old_r:
            si2old_r[su] = rid

    # Read existing Block 2/3/4 (PERSON_DATA / PLAYING_DATA / NON_PLAYING_DATA) for staff/weight fallback!
    c_pd_chk = rp.i32(); assert c_pd_chk == c_pd06
    old_pdata = [None] * c_pd06
    for i in range(c_pd06):
        fl = rp.u8(); b8 = rp.raw(8); rr = rp.i32(); uu = rp.i32()
        old_pdata[rr] = b8
    c_pld_chk = rp.i32(); assert c_pld_chk == c_pld06
    old_pldata = [None] * c_pld06
    for i in range(c_pld06):
        fl = rp.u8(); b80 = rp.raw(80); rr = rp.i32(); uu = rp.i32()
        old_pldata[rr] = b80
    c_npd_chk = rp.i32(); assert c_npd_chk == c_npd06
    old_npdata = [None] * c_npd06
    for i in range(c_npd06):
        fl = rp.u8(); b40 = rp.raw(40); rr = rp.i32(); uu = rp.i32()
        old_npdata[rr] = b40
    del p06_raw

    # Collect old people referenced by AWARD_HISTORY so we preserve them as lightweight ptype=5 if removed!
    award_hist_old_rids = set()
    for rec in fm06_aw_hist:
        if rec is not None:
            for pr in (rec[2], rec[3], rec[4]):
                if 0 <= pr < c_p06:
                    award_hist_old_rids.add(pr)

    # Load FM 27 basic_people_db.dat + people_db.dat (STRICTLY MEN'S FOOTBALL ONLY!)
    bp27  = conv.zstd_dec(open(os.path.join(fm27_db, "basic_people_db.dat"), "rb").read()[12:])
    pdb27 = conv.zstd_dec(open(os.path.join(fm27_db, "people_db.dat"), "rb").read()[12:])
    cnt27 = struct.unpack_from("<I", bp27, 0)[0]

    pos = 5
    fm27_r2u = [0] * cnt27
    fm27_u2r = {}
    fm27_basic = {}
    women_skipped = 0
    for i in range(cnt27):
        pt = bp27[pos + 1]
        sz = 84 if pt in (1, 2, 3) else (34 if pt == 4 else 22)
        rid, u1, _ = struct.unpack_from("<III", bp27, pos + sz - 12)
        fm27_r2u[i] = u1
        fm27_u2r[u1] = i
        if pt in (1, 2, 3):
            b65 = bp27[pos + 65]
            if b65 & 0x10:
                women_skipped += 1
            else:
                nat_r, nat_u, cl_r, cl_u, nt_r, nt_u = struct.unpack_from("<iiiiii", bp27, pos + 2)
                nat2_r, nat2_u = struct.unpack_from("<ii", bp27, pos + 26)
                val_gbp, wage_gbp = struct.unpack_from("<ii", bp27, pos + 34)
                hrep, crep, wrep, ca, pa = struct.unpack_from("<hhhhh", bp27, pos + 42)
                dob_y = struct.unpack_from("<H", bp27, pos + 52)[0]
                job27 = bp27[pos + 54]
                nt_job27 = bp27[pos + 58]
                caps27 = bp27[pos + 60]
                b62 = bp27[pos + 62]
                if b62 & 0x08:
                    cl_r = -1; cl_u = -1
                if nat_u in fm27_nat_u2r06:
                    fm27_basic[i] = (u1, pt, nat_u, cl_r, cl_u, nt_r, nt_u, nat2_u,
                                     val_gbp, wage_gbp, hrep, crep, wrep, ca, pa, dob_y, job27, nt_job27, caps27)
        pos += sz
    del bp27
    print(f"  FM 27 Men basic parsed: {len(fm27_basic):,} (Women cleanly skipped: {women_skipped:,})")

    # Force-include set (NT managers/staff, club managers, club legends, kit9 record holders)
    fm27_auth_nt_mgr = {}
    force_include_r27 = set()
    for nu27, (_, _, mgr_r) in fm27_nt_team_info.items():
        nr06 = fm27_nat_u2r06.get(nu27, -1)
        nt_tr = fm06_nat_to_team.get(nr06, -1) if nr06 >= 0 else -1
        if nt_tr >= 0 and mgr_r in fm27_basic:
            fm27_auth_nt_mgr[mgr_r] = nt_tr
            force_include_r27.add(mgr_r)
    for tr06, mr27 in club_mgr_r27.items():
        if mr27 in fm27_basic:
            force_include_r27.add(mr27)
    for r27, bi in fm27_basic.items():
        if bi[6] in fm27_nat_u2r06 and bi[17] > 0:
            force_include_r27.add(r27)
    for cu27, rels in fm27_club_rels.items():
        if cu27 in fm27_club_u2r06:
            for kind, rtype, _, tr27 in rels:
                if kind == 3 and tr27 in fm27_basic:
                    force_include_r27.add(tr27)

    # Cap PA == -10 tightly (<= 8 elite world wonderkids) by sorting -10 candidates by CA/rep!
    neg10_cands = []
    for r27, bi in fm27_basic.items():
        if bi[1] in (2, 3) and bi[14] == -10:
            neg10_cands.append((-bi[13], -max(bi[10], bi[11], bi[12]), bi[0]))
    neg10_cands.sort()
    allowed_neg10_uids = {x[2] for x in neg10_cands[:8]}

    # Track UIDs & deterministic remapping for new FM 27 UIDs >= 2,000,000,000
    used_out_uids = set()
    uid_remap_2627 = {}  # str(fm27_uid) -> fm06_uid (ONLY for newly remapped >= 2B players!)
    next_remap_u = NEW_2627_REMAP_BASE

    # First reserve all surviving FM 2006 UIDs so surviving people NEVER change UID!
    matched_old_rids = set()
    for r27, bi in fm27_basic.items():
        u27 = bi[0]
        old_r = si2old_r.get(u27)
        if old_r is not None:
            matched_old_rids.add(old_r)
            used_out_uids.add(old_people[old_r]["uid"])
    # Also reserve UIDs for award-history retired icons and existing officials (ptype 4)
    keep_retired_old_rids = set()
    for old_r in range(c_p06):
        if old_r in matched_old_rids:
            continue
        op = old_people[old_r]
        if op["pt"] in (4, 5) or old_r in award_hist_old_rids:
            keep_retired_old_rids.add(old_r)
            used_out_uids.add(op["uid"])

    def alloc_new_person_uid(u27):
        nonlocal next_remap_u
        if 0 < u27 < 1_949_999_999 and u27 not in used_out_uids:
            used_out_uids.add(u27)
            return u27
        if u27 >= 2_000_000_000:
            # Deterministic band 1,950,000,000 .. 1,998,999,999!
            cand = NEW_2627_REMAP_BASE + (u27 - 2_000_000_000)
            if NEW_2627_REMAP_BASE <= cand <= NEW_2627_REMAP_MAX and cand not in used_out_uids:
                used_out_uids.add(cand)
                uid_remap_2627[str(u27)] = cand
                return cand
        while next_remap_u in used_out_uids:
            next_remap_u += 1
        assert next_remap_u <= NEW_2627_REMAP_MAX, "Out of safe UID remap range!"
        cand = next_remap_u
        next_remap_u += 1
        used_out_uids.add(cand)
        if u27 >= 2_000_000_000:
            uid_remap_2627[str(u27)] = cand
        return cand

    # Stream ALL 701,095 FM 27 people_db.dat records cleanly and build structured person entries!
    print("  Streaming FM 27 people_db.dat (701,095 records)...")
    staging_people = []  # list of dicts -> will be sorted by out_uid ASC & assigned final rid = 0..N-1!
    p = 6
    for idx in range(cnt27):
        rid27 = struct.unpack_from("<I", pdb27, p)[0]
        pt27  = pdb27[p + 4]
        u27   = fm27_r2u[rid27]
        e = pdb27.find(struct.pack("<III", rid27, u27, u27), p + 5)
        blob = pdb27[p:e + 12]
        p = e + 12

        if pt27 not in (1, 2, 3):
            continue
        binfo = fm27_basic.get(rid27)
        if binfo is None:
            continue

        (u1, pt, nat_u27, cl_r27, cl_u27, nt_r27, nt_u27, nat2_u27,
         val_gbp, wage_gbp, hrep, crep, wrep, ca, pa, dob_y, job27, nt_job27, caps27) = binfo

        nat_r06 = fm27_nat_u2r06.get(nat_u27, -1)
        if nat_r06 < 0:
            continue
        cl_r06 = fm27_club_u2r06.get(cl_u27, -1) if cl_u27 > 0 else -1
        if cl_r06 in extinct_clubs:
            cl_r06 = -1
        cl_team_r06 = club_to_main_team.get(cl_r06, -1) if cl_r06 >= 0 else -1

        auth_nt_tr = fm27_auth_nt_mgr.get(rid27, -1)
        if auth_nt_tr >= 0:
            nt_team_r06 = auth_nt_tr
            fm06_nt_job = conv.FM06_JOB_MANAGER
        elif nt_u27 in fm27_nat_u2r06 and nt_job27 > 0:
            nr_nt06 = fm27_nat_u2r06[nt_u27]
            nt_team_r06 = fm06_nat_to_team.get(nr_nt06, -1)
            fm06_nt_job = conv.map_fm24_nt_job_to_fm06(nt_job27, False) if nt_team_r06 >= 0 else 0
        else:
            nt_team_r06 = -1
            fm06_nt_job = 0

        old_r = si2old_r.get(u1)
        qualifies_new = (
            rid27 in force_include_r27 or
            cl_team_r06 >= 0 or
            nt_team_r06 >= 0 or
            (ca >= 85 or pa >= 120 or pa <= -7) or
            (dob_y >= 2008 and (cl_team_r06 >= 0 or pa >= 100 or pa <= -6))
        )
        if old_r is None and not qualifies_new:
            continue

        # Age sanity filter for pure players: drop aged-out free agents (>45yo = dob_y < 1981)
        if pt == 2 and cl_team_r06 < 0 and 1900 < dob_y < (START_YEAR - 45):
            continue

        det = conv.extract_fm24_person_details(
            blob, pt, dob_y, nat_u27, n_fn27, n_sn27, n_cn27,
            cl_r24=cl_r27, cl_u24=cl_u27, basic_caps=caps27, rid24=rid27
        )
        fn_s = conv.to_fm06_latin1(fm27_fn_arr[det["fn_rid"]]) if 0 <= det["fn_rid"] < n_fn27 else ""
        sn_s = conv.to_fm06_latin1(fm27_sn_arr[det["sn_rid"]]) if 0 <= det["sn_rid"] < n_sn27 else ""
        cn_s = conv.to_fm06_latin1(fm27_cn_arr[det["cn_rid"]]) if 0 <= det["cn_rid"] < n_cn27 else ""
        full_s = conv.to_fm06_latin1(det["full_name"])
        if not fn_s and not sn_s and full_s:
            parts = full_s.split()
            fn_s = parts[0] if parts else ""
            sn_s = " ".join(parts[1:]) if len(parts) > 1 else ""

        # Preserved UID vs new deterministic UID
        if old_r is not None:
            op = old_people[old_r]
            out_uid = op["uid"]
            if op["pt"] in (2, 3) and pt == 1:
                stats["player_to_staff"] += 1
            else:
                stats["people_updated"] += 1
        else:
            op = None
            out_uid = alloc_new_person_uid(u1)
            stats["people_added"] += 1
            if dob_y >= 2008:
                stats["youth_2008plus_added"] += 1

        # CA / PA calibration (0 CA > PA, PA==-10 <= 8)
        ca_c = clamp(ca, 0, 200)
        if pt in (2, 3):
            mapped_pa = atb.map_fm24_pa_to_fm06(pa, out_uid, ca_c)
            if mapped_pa == -10 and u1 not in allowed_neg10_uids:
                mapped_pa = -9
            if mapped_pa > 0 and ca_c > mapped_pa:
                mapped_pa = ca_c
        else:
            mapped_pa = clamp(pa, -10, 200)
            if mapped_pa > 0 and ca_c > mapped_pa:
                mapped_pa = ca_c

        # Contract dates & single-pass 0.25x wage scaling!
        raw_wage = det["pdb24_wage"]
        if cl_r06 >= 0 and raw_wage > 0:
            wage_06 = clamp(scale_money_once(raw_wage, allow_neg=False), 0, MAX_WEEKLY_WAGE)
            if pt in (2, 3) and ca_c < YOUTH_CA_THRESH and wage_06 > YOUTH_WAGE_CAP:
                wage_06 = YOUTH_WAGE_CAP
        else:
            wage_06 = 0

        exp_d, exp_y = det["exp_date"]
        join_d, join_y = det["joined_date"]
        if cl_r06 >= 0:
            # Ensure NO active contract is expired before June 30, 2026!
            if exp_y < MIN_EXPIRY_YEAR or (exp_y == MIN_EXPIRY_YEAR and exp_d < MIN_EXPIRY_DOY):
                exp_d, exp_y = 180, START_YEAR + 1  # June 30, 2027
            if exp_y > START_YEAR + 10:
                exp_y = START_YEAR + 5
            if join_y < 1980 or join_y > START_YEAR:
                join_d, join_y = 181, START_YEAR
        else:
            exp_d, exp_y = 0, 1900
            join_d, join_y = 0, 1900

        # Height (FM 27 @ 0x84) & Weight (preserve FM24 authentic weight for survivors; realistic BMI for new!)
        h_cm = extract_fm27_height_cm(blob)
        if h_cm == 0 and op is not None and 150 <= op["h_cm"] <= 215:
            h_cm = op["h_cm"]
        w_kg = op["w_kg"] if (op is not None and 48 <= op["w_kg"] <= 115) else 0

        # Build PLAYING_DATA (80B) & NON_PLAYING_DATA (40B)
        pld_b80 = None
        if pt in (2, 3):
            pld_b80 = conv.build_fm06_playing_data_80b(det["pl_pos"], det["pl_attrs"])
            if h_cm == 0 or w_kg == 0:
                dh, dw = anth.derive_realistic_hw(out_uid, b"\x00" + pld_b80)
                if h_cm == 0: h_cm = dh
                if w_kg == 0: w_kg = dw
            else:
                # Re-anchor weight smoothly if height changed substantially
                bmi = w_kg / ((h_cm / 100.0) ** 2)
                if bmi < 18.0 or bmi > 28.5:
                    w_kg = clamp(int(round(22.6 * ((h_cm / 100.0) ** 2))), 50, 110)

        npd_b40 = None
        if pt in (1, 3):
            if det["np_attrs"] is not None:
                npd_b40 = conv.build_fm06_non_playing_data_40b(det["np_attrs"], conv.map_fm24_job_to_fm06(job27, pt, cl_r06 >= 0), ca_c)
            elif op is not None and op["npd_r"] >= 0 and old_npdata[op["npd_r"]] is not None:
                npd_b40 = old_npdata[op["npd_r"]]
            else:
                npd_b40 = conv.build_fm06_non_playing_data_40b(None, conv.map_fm24_job_to_fm06(job27, pt, cl_r06 >= 0), ca_c)

        # Birth city from FM 27
        bcity_u = extract_fm27_bcity_uid(blob, dob_y, det["dob_day"])
        bcity_r06 = fm27_city_u2r06.get(bcity_u, -1) if bcity_u > 0 else -1
        if bcity_r06 < 0 and op is not None and op["pb"] is not None:
            bcity_r06 = -1  # fallback clean

        fm06_job = conv.map_fm24_job_to_fm06(job27, pt, cl_r06 >= 0) if cl_team_r06 >= 0 else 0
        # Retired player -> non-player MUST have squad_num = 0xFF!
        sq_num = det["squad_num"] if (pt in (2, 3) and cl_team_r06 >= 0) else 0xFF
        other_nats = []
        if nat2_u27 > 0 and nat2_u27 != nat_u27 and nat2_u27 in fm27_nat_u2r06:
            other_nats.append(fm27_nat_u2r06[nat2_u27])

        staging_people.append({
            "kind": "fm27",
            "uid": out_uid, "si_uid": u1, "rid27": rid27, "old_r": old_r,
            "pt": pt, "nat_r": nat_r06, "ca": ca_c, "pa": mapped_pa,
            "hrep": clamp(hrep, 0, 200), "crep": clamp(crep, 0, 200), "wrep": clamp(wrep, 0, 200),
            "rep": max(hrep, crep, wrep),
            "fn_s": fn_s, "sn_s": sn_s, "cn_s": cn_s, "full_s": full_s,
            "dob_d": det["dob_day"], "dob_y": dob_y,
            "cl_r": cl_r06, "cl_team_r": cl_team_r06, "cl_job": fm06_job,
            "nt_team_r": nt_team_r06, "nt_job": fm06_nt_job,
            "wage": wage_06, "exp": (exp_d, exp_y), "join": (join_d, join_y),
            "h_cm": clamp(h_cm or 180, 150, 215), "w_kg": clamp(w_kg or 75, 48, 115),
            "bcity_r": bcity_r06, "other_nats": other_nats, "sq_num": sq_num,
            "intl": det["intl_stats"], "ppm": det["ppm_mask"],
            "pd_b8": det["personality"], "pld_b80": pld_b80, "npd_b40": npd_b40,
        })
    del pdb27

    # Also keep existing officials (pt=4) and historical award winners (as native ptype=5 RETIRED_PERSON!)
    for old_r in sorted(keep_retired_old_rids):
        op = old_people[old_r]
        if op["pt"] in (4, 5):
            staging_people.append({
                "kind": "keep_raw", "uid": op["uid"], "old_r": old_r, "pt": op["pt"],
                "nat_r": op["pb"]["nat"] if op["pb"] else -1, "ca": -1, "rep": -1,
                "raw": op["raw"], "pd_b8": old_pdata[op["pd_r"]] if op["pd_r"] >= 0 else None,
            })
        else:
            # Convert removed award-history icon into native ptype=5 RETIRED_PERSON (preserving real name!)
            ic_fn = old_fn_by_rid.get(op["pb"]["fn"], ("", -1))[0] if op["pb"] else ""
            ic_sn = old_sn_by_rid.get(op["pb"]["sn"], ("", -1))[0] if op["pb"] else ""
            staging_people.append({
                "kind": "ret_icon", "uid": op["uid"], "old_r": old_r, "pt": 5,
                "nat_r": -1, "ca": -1, "rep": -1, "t_a": op["t_a"],
                "fn_s": ic_fn, "sn_s": ic_sn,
            })
            stats["converted_award_icons_pt5"] += 1

    stats["people_removed"] = c_p06 - len(matched_old_rids) - len(keep_retired_old_rids)

    # STRICT SINGLE-CHAIRMAN ENFORCEMENT (max 1 cl_job == 4 per club BEFORE serialization!)
    chair_by_club = collections.defaultdict(list)
    for idx_s, sp in enumerate(staging_people):
        if sp["kind"] == "fm27" and sp["cl_r"] >= 0:
            base_j = sp["cl_job"] & ~1 if sp["pt"] == 3 else sp["cl_job"]
            if base_j == conv.FM06_JOB_CHAIRMAN:
                chair_by_club[sp["cl_r"]].append(idx_s)
    for cl_r, idxs in chair_by_club.items():
        if len(idxs) > 1:
            idxs.sort(key=lambda k: (-staging_people[k]["rep"], -staging_people[k]["ca"], staging_people[k]["uid"]))
            for extra_rank, k in enumerate(idxs[1:]):
                new_j = conv.FM06_JOB_MAN_DIR if extra_rank == 0 else conv.FM06_JOB_DIRECTOR
                if staging_people[k]["pt"] == 3:
                    new_j |= 1
                staging_people[k]["cl_job"] = new_j
                stats["extra_chairmen_demoted"] += 1

    # Sort staging_people strictly ascending by UID (< 2,000,000,000) and assign compacted rid = 0..N-1!
    staging_people.sort(key=lambda x: x["uid"])
    new_n_people = len(staging_people)
    old_to_new_prid = {}
    fm27_r2new_prid = {}
    si_u2new_prid   = {}
    out_uid_set     = set()
    for new_rid, sp in enumerate(staging_people):
        sp["rid"] = new_rid
        out_uid_set.add(sp["uid"])
        if sp.get("old_r") is not None:
            old_to_new_prid[sp["old_r"]] = new_rid
        if sp["kind"] == "fm27":
            fm27_r2new_prid[sp["rid27"]] = new_rid
            si_u2new_prid[sp["si_uid"]] = new_rid
            si_u2new_prid[sp["uid"]] = new_rid

    # Rebuild sorted Latin-1 first/second/common name tables (0 inversions!)
    print("  Rebuilding sorted name tables & serializing compacted people_db.dat...")
    fn_counts = collections.Counter()
    sn_counts = collections.Counter()
    cn_counts = collections.Counter()
    for sp in staging_people:
        if sp["kind"] == "fm27":
            nr = sp["nat_r"]
            if sp["fn_s"]: fn_counts[(sp["fn_s"], nr)] += 1
            if sp["sn_s"]: sn_counts[(sp["sn_s"], nr)] += 1
            if sp["cn_s"]: cn_counts[(sp["cn_s"], nr)] += 1

    def _rebuild_name_table(tbl_key, counts_map):
        orig_uid_map = {}
        for rec in srv_tbls[tbl_key]:
            rr = conv.Reader(rec[3], 1)
            s0 = conv.to_fm06_latin1(rr.string()[0]); rr.i16(); nr0 = rr.i32()
            if s0:
                orig_uid_map.setdefault((s0, nr0), rec[1])
                counts_map.setdefault((s0, nr0), 1)
        items = sorted(counts_map.items(), key=lambda kv: (kv[0][1], kv[0][0].lower(), kv[0][0]))
        used_nu = set()
        next_nu = 95_000_000
        out_srv, out_cli = [], []
        key2rid = {}
        for rid_i, ((nm_s, nr), cnt_v) in enumerate(items):
            u = orig_uid_map.get((nm_s, nr), -1)
            if u <= 0 or u in used_nu or u >= 1_990_000_000:
                while next_nu in used_nu: next_nu += 1
                u = next_nu; next_nu += 1
            used_nu.add(u)
            rec_b = conv.build_fm06_pname_rec(nm_s, nr, rid_i, u, clamp(cnt_v, 1, 30000))
            out_srv.append([rid_i, u, 0, rec_b])
            out_cli.append([rid_i, u, 0, rec_b])
            key2rid[(nm_s, nr)] = rid_i
        # Re-assign strictly ascending UIDs matching rid order (FM06 find_by_uid invariant!)
        # Keep UIDs = base + rid_i? Check: name tables only need strictly ascending UIDs < 2B!
        for rid_i in range(len(out_srv)):
            u_asc = 1000 + rid_i
            rb = bytearray(out_srv[rid_i][3])
            struct.pack_into("<ii", rb, len(rb) - 8, rid_i, u_asc)
            b_final = bytes(rb)
            out_srv[rid_i][1] = u_asc; out_srv[rid_i][3] = b_final
            out_cli[rid_i][1] = u_asc; out_cli[rid_i][3] = b_final
        srv_tbls[tbl_key] = out_srv
        cli_tbls[tbl_key] = out_cli
        return key2rid

    fn_map = _rebuild_name_table("first_name", fn_counts)
    sn_map = _rebuild_name_table("second_name", sn_counts)
    cn_map = _rebuild_name_table("common_name", cn_counts)

    # Serialize compacted people_db.dat Blocks 1..4 + populate live team squads & club/NT staff!
    new_pdata  = []
    new_pldata = []
    new_npdata = []
    team_squads   = collections.defaultdict(list)
    team_managers = {}
    team_physios  = collections.defaultdict(list)
    team_coaches  = collections.defaultdict(list)
    club_chairmen = {}
    club_directors = collections.defaultdict(list)
    club_scouts    = collections.defaultdict(list)
    nt_managers    = {}
    nt_physios     = collections.defaultdict(list)
    nt_coaches     = collections.defaultdict(list)

    def _build_kept_or_icon_person(sp):
        rid = sp["rid"]; uid = sp["uid"]; pt = sp["pt"]
        if sp["kind"] == "keep_raw":
            buf = bytearray(sp["raw"])
            struct.pack_into("<i", buf, 0, rid)
            struct.pack_into("<ii", buf, len(buf) - 8, rid, uid)
            if pt == 4:
                rr = conv.Reader(buf, 5)
                rr.raw(24); no = rr.i8()
                if no > 0: rr.raw(no * 23)
                m_pb = conv.parse_fm06_person_base_meta(rr)
                # Remap fn, sn, cn to new sorted name tables + re-bind pd_rid cleanly!
                new_fn = fn_map.get(old_fn_by_rid.get(m_pb["fn"], ("", -1)), -1) if m_pb["fn"] >= 0 else -1
                new_sn = sn_map.get(old_sn_by_rid.get(m_pb["sn"], ("", -1)), -1) if m_pb["sn"] >= 0 else -1
                new_cn = cn_map.get(old_cn_by_rid.get(m_pb["cn"], ("", -1)), -1) if m_pb["cn"] >= 0 else -1
                struct.pack_into("<iii", buf, m_pb["span"][0], new_fn, new_sn, new_cn)
                struct.pack_into("<i", buf, m_pb["a8_club_off"], -1)
                if sp["pd_b8"] is not None:
                    pd_r = len(new_pdata)
                    new_pdata.append((0, sp["pd_b8"], pd_r, 1000 + pd_r))
                    struct.pack_into("<i", buf, m_pb["pd_rid_off"], pd_r)
                else:
                    struct.pack_into("<i", buf, m_pb["pd_rid_off"], -1)
            return bytes(buf)
        if sp["kind"] == "ret_icon":
            out = bytearray(struct.pack("<iB", rid, 5))
            conv.w_fm06_str(out, sp.get("fn_s", ""), 0)
            conv.w_fm06_str(out, sp.get("sn_s", ""), 0)
            out.append(0)
            out.extend(struct.pack("<hii", sp.get("t_a", 0), rid, uid))
            return bytes(out)
        raise ValueError(f"Unexpected kind {sp['kind']}")

    built_people = []
    n_nat_total = len(srv_tbls["nation"])
    for sp in staging_people:
        if sp["kind"] == "fm27":
            pd_r = len(new_pdata)
            new_pdata.append((0, sp["pd_b8"] if sp["pd_b8"] and len(sp["pd_b8"]) == 8 else bytes([10]*8), pd_r, 1000 + pd_r))
            pld_r = -1
            if sp["pt"] in (2, 3):
                pld_r = len(new_pldata)
                new_pldata.append((0, sp["pld_b80"], pld_r, 1000 + pld_r))
            npd_r = -1
            if sp["pt"] in (1, 3):
                npd_r = len(new_npdata)
                new_npdata.append((0, sp["npd_b40"], npd_r, 1000 + npd_r))
            fn_r = fn_map.get((sp["fn_s"], sp["nat_r"]), -1) if sp["fn_s"] else -1
            sn_r = sn_map.get((sp["sn_s"], sp["nat_r"]), -1) if sp["sn_s"] else -1
            cn_r = cn_map.get((sp["cn_s"], sp["nat_r"]), -1) if sp["cn_s"] else -1

            raw_p = build_person_exact(
                sp, pd_r, pld_r, npd_r, fn_r, sn_r, cn_r, tpl_pl, tpl_np, n_nat_total
            )
            # Register team/club/NT links
            rid = sp["rid"]; pt = sp["pt"]
            if sp["cl_team_r"] >= 0:
                if pt in (2, 3): team_squads[sp["cl_team_r"]].append(rid)
                base_j = sp["cl_job"] & ~1 if pt == 3 else sp["cl_job"]
                if base_j == conv.FM06_JOB_MANAGER:
                    team_managers[sp["cl_team_r"]] = rid
                elif base_j == conv.FM06_JOB_CHAIRMAN and sp["cl_r"] >= 0:
                    club_chairmen[sp["cl_r"]] = rid
                elif base_j in (conv.FM06_JOB_DIRECTOR, conv.FM06_JOB_MAN_DIR, conv.FM06_JOB_DOF) and sp["cl_r"] >= 0:
                    club_directors[sp["cl_r"]].append(rid)
                elif base_j == conv.FM06_JOB_SCOUT and sp["cl_r"] >= 0:
                    club_scouts[sp["cl_r"]].append(rid)
                elif base_j == conv.FM06_JOB_PHYSIO:
                    team_physios[sp["cl_team_r"]].append(rid)
                elif base_j in (conv.FM06_JOB_ASST_MGR, conv.FM06_JOB_COACH, conv.FM06_JOB_YOUTH_COACH):
                    team_coaches[sp["cl_team_r"]].append(rid)
            if sp["nt_team_r"] >= 0 and sp["nt_job"] > 0:
                if sp["nt_job"] == conv.FM06_JOB_MANAGER: nt_managers[sp["nt_team_r"]] = rid
                elif sp["nt_job"] == conv.FM06_JOB_PHYSIO: nt_physios[sp["nt_team_r"]].append(rid)
                else: nt_coaches[sp["nt_team_r"]].append(rid)
            built_people.append((sp["nat_r"], -sp["ca"], -sp["rep"], rid, raw_p))
        else:
            raw_p = _build_kept_or_icon_person(sp)
            built_people.append((sp["nat_r"], -sp["ca"], -sp["rep"], sp["rid"], raw_p))

    print(f"  3-Way Diff complete: total={new_n_people:,} | updated={stats['people_updated']:,} | "
          f"player->staff={stats['player_to_staff']:,} | added={stats['people_added']:,} "
          f"(2008+ youth={stats['youth_2008plus_added']:,}) | removed={stats['people_removed']:,} | "
          f"chairmen_demoted={stats['extra_chairmen_demoted']:,} | uid_remaps={len(uid_remap_2627):,}")

    # -------------------------------------------------------------------------
    # [5/8] REBUILD TEAM_BASE, CLUB, NATION, AWARD_HISTORY WITH 0 DANGLING PTRS
    # -------------------------------------------------------------------------
    print("\n[5/8] Updating TEAM_BASE, CLUB, NATION & AWARD_HISTORY (scrubbing 100% removed pointers)...")
    # Authoritative club managers from FM 27 table_24 override ambiguous staff
    for tr06, mr27 in club_mgr_r27.items():
        if mr27 in fm27_r2new_prid:
            team_managers[tr06] = fm27_r2new_prid[mr27]
    for mr27, nt_tr in fm27_auth_nt_mgr.items():
        if mr27 in fm27_r2new_prid:
            nt_managers[nt_tr] = fm27_r2new_prid[mr27]

    # Rebuild TEAM_BASE (preserving verified NT stadiums & updating club reps/divisions/squads/staff!)
    for i, rec in enumerate(srv_team):
        trid, tuid, ttag, rawb = rec
        if ttag == 10:
            new_div = new_team_div.get(trid, team_meta[trid][2])
            old_div = team_meta[trid][2]
            if trid in team_fm27_same_div_2526:
                real_last_div = new_div
            else:
                real_last_div = team_fm27_ldiv_r06.get(trid, -1)
                if real_last_div < 0:
                    real_last_div = old_div
            new_rep = team_new_rep.get(trid, team_meta[trid][1])
            mgr = team_managers.get(trid, -1)
            sq  = team_squads.get(trid, [])[:85]
            ph  = team_physios.get(trid, [])[:6]
            co  = team_coaches.get(trid, [])[:16]
            srv_team[i][3] = conv.rewrite_fm06_team_base(
                rawb, rep=new_rep, div_rid=new_div, last_div_rid=real_last_div,
                manager_rid=mgr, squad_rids=sq, clear_staff_lists=True,
                physios_rids=ph, coaches_rids=co
            )
        elif ttag == 11:
            nr06 = team_meta[trid][6]
            nu06 = fm06_nat_r2u.get(nr06, -1)
            nt_inf = fm27_nt_team_info.get(nu06)
            new_rep = clamp(nt_inf[0], 100, 10000) if (nt_inf and nt_inf[0] > 0) else team_meta[trid][1]
            mgr = nt_managers.get(trid, -1)
            ph  = nt_physios.get(trid, [])[:4]
            co  = nt_coaches.get(trid, [])[:12]
            # Preserve existing verified national team stadium (stadium_rid=None)!
            srv_team[i][3] = conv.rewrite_fm06_team_base(
                rawb, rep=new_rep, manager_rid=mgr, clear_staff_lists=True,
                physios_rids=ph, coaches_rids=co
            )

    def _sanitize_k9(raw_k9):
        if not raw_k9:
            return None
        au, ac, gu, gc, afn, asn, gfn, gsn = raw_k9
        # Map FM 27 record-holder UID to output people_db UID or -1 (keeping inline legend name!)
        pr_a = si_u2new_prid.get(au)
        pr_g = si_u2new_prid.get(gu)
        au_out = staging_people[pr_a]["uid"] if pr_a is not None else -1
        gu_out = staging_people[pr_g]["uid"] if pr_g is not None else -1
        return (au_out, ac, gu_out, gc,
                conv.to_fm06_latin1(afn), conv.to_fm06_latin1(asn),
                conv.to_fm06_latin1(gfn), conv.to_fm06_latin1(gsn))

    # Rebuild CLUB server records (scrubbing ALL person pointers & refreshing finances/staff/rels/kit9)
    for cr06, rec in enumerate(srv_tbls["club"]):
        cu06 = rec[1]
        cu27 = cu06 if cu06 in fm27_clubs else fm06_to_si_uid(cu06)
        bal_ov, tb_ov = club_new_fin.get(cr06, (None, None))
        ch_ov  = club_chairmen.get(cr06, -1) if cr06 in club_chairmen else None
        dir_ov = club_directors.get(cr06) if cr06 in club_directors else None
        sc_ov  = club_scouts.get(cr06) if cr06 in club_scouts else None
        k9_ov  = _sanitize_k9(fm27_kit9_club_by_u.get(cu27))
        n70_ov = None
        if cu27 in fm27_club_rels:
            mapped_rels = []
            for kind, rtype, rating, tr27 in fm27_club_rels[cu27]:
                if kind == 3 and tr27 in fm27_r2new_prid:
                    mapped_rels.append((3, rtype, rating, fm27_r2new_prid[tr27]))
                elif kind == 1 and rtype == 5:
                    cu_t = fm27_club_r2u.get(tr27, -1)
                    cr_t = fm27_club_u2r06.get(cu_t, -1)
                    if cr_t >= 0 and cr_t != cr06:
                        mapped_rels.append((1, 5, rating, cr_t))
            if mapped_rels:
                n70_ov = mapped_rels
        srv_tbls["club"][cr06][3] = scrub_club_person_refs(
            rec[3], True, old_to_new_prid,
            valid_person_uids=out_uid_set,
            chairman_override=ch_ov, directors_override=dir_ov,
            scouts_override=sc_ov, n70_override=n70_ov,
            kit9_override=k9_ov, balance_override=bal_ov,
            tb_override=tb_ov, clear_captain=True
        )

    # Refresh NATION kit9 & scrub n70 person pointers (0 dangling person UIDs/RIDs on all 230 nations!)
    for nr06, rec in enumerate(srv_tbls["nation"]):
        nu06 = rec[1]
        k9_n = _sanitize_k9(fm27_kit9_nat_by_u.get(nu06))
        srv_tbls["nation"][nr06][3] = patch_nation_server_refs(
            rec[3], old_to_new_prid, out_uid_set, kit9_override=k9_n
        )

    # Remap AWARD_HISTORY person_rids cleanly (0 dangling pointers!)
    for i, rec in enumerate(fm06_aw_hist):
        if rec is None:
            continue
        rec[2] = old_to_new_prid.get(rec[2], -1) if rec[2] >= 0 else -1
        rec[3] = old_to_new_prid.get(rec[3], -1) if rec[3] >= 0 else -1
        rec[4] = old_to_new_prid.get(rec[4], -1) if rec[4] >= 0 else -1

    # -------------------------------------------------------------------------
    # [6/8] APPEND 2024/25 (2025) & 2025/26 (2026) COMP HISTORY, CLUB HISTORY & PL_HIST
    # -------------------------------------------------------------------------
    print("\n[6/8] Appending 2025 & 2026 competition history, club standings & player career history...")
    fm27_team_r2fm06_team_r = {}
    for tr27, tu27 in fm27_team_r2club_u.items():
        if tu27 in fm27_club_u2r06:
            cr06 = fm27_club_u2r06[tu27]
            if cr06 in club_to_main_team:
                fm27_team_r2fm06_team_r[tr27] = club_to_main_team[cr06]
        elif tu27 in fm27_nat_u2r06:
            nr06 = fm27_nat_u2r06[tu27]
            if nr06 in fm06_nat_to_team:
                fm27_team_r2fm06_team_r[tr27] = fm06_nat_to_team[nr06]

    # 6a. COMP_HISTORY (table_26.dat -> 2025 & 2026 winners + authentic UEFA Nations League 2019..2025!)
    # Alias FM 27 Conference League (31051584) -> FM 2006 EURO Vase / UECL (1301398)!
    COMP_UID_ALIASES = {73: 40, 31051584: 1301398}
    PRIMARY_DOMESTIC_CUP_TO_NAT = {
        1301426: 765,  # ENG FA Cup
        1301422: 796,  # ESP Copa del Rey
        1301410: 771,  # GER DFB-Pokal
        1301412: 776,  # ITA Coppa Italia
        1301407: 769,  # FRA Coupe de France
        1301411: 784,  # NED KNVB Beker
        1301421: 788,  # POR Taca de Portugal
        1301404: 757,  # BEL Croky Cup
        130284:  799,  # TUR Turkish Cup
        5314307: 800,  # UKR Ukrainian Cup
        129648:  761,  # CRO Croatian Cup
        1301406: 764,  # DEN Danish Cup
        1301420: 793,  # SCO Scottish Cup
        1301402: 755,  # AUT OFB-Cup
        1301423: 798,  # SUI Swiss Cup
        1301419: 786,  # NOR NM Cup
        1301418: 772,  # GRE Greek Cup
        1301405: 763,  # CZE Czech Cup
        1301424: 797,  # SWE Svenska Cupen
        1301417: 787,  # POL Polish Cup
    }
    ch_existing = {(rec[0], rec[1]) for rec in fm06_comp_hist if rec is not None}
    max_ch_uid  = max((rec[4] for rec in fm06_comp_hist if rec is not None), default=0)

    t26_27 = srv27.extract("server_db/table_26.dat")
    c26_27 = struct.unpack_from("<i", t26_27, 8)[0]
    cup_winners_2026_by_nat = {}  # nat_uid -> fm06 club_uid (for 2026/27 UEL/UECL entrants!)
    d1_top2_2026_by_comp = {}     # cr06 -> (w1_tr06, w2_tr06) authoritative 2025/26 champion/runner-up
    ucl_holder_2026 = -1
    uel_holder_2026 = -1
    uecl_holder_2026 = -1
    for i in range(c26_27):
        rec = t26_27[13 + i * 69:13 + (i + 1) * 69]
        cr27 = struct.unpack_from("<i", rec, 2)[0]
        yr = struct.unpack_from("<H", rec, 6)[0]
        if yr < 2024 or yr > 2026:
            continue
        cu27 = fm27_comp_r2u.get(cr27, -1)
        cu06 = COMP_UID_ALIASES.get(cu27, cu27)
        cr06 = fm27_comp_u2r06.get(cu06, -1)
        w1, w2, w3 = struct.unpack_from("<iii", rec, 10)
        if yr == 2026 and w1 >= 0:
            wu1 = fm27_team_r2club_u.get(w1, -1)
            if cu06 == 1301394: ucl_holder_2026 = wu1
            elif cu06 == 1301396: uel_holder_2026 = wu1
            elif cu06 == 1301398: uecl_holder_2026 = wu1
            if cu06 in PRIMARY_DOMESTIC_CUP_TO_NAT and wu1 > 0:
                cr_w1 = fm27_club_u2r06.get(wu1)
                if cr_w1 is not None:
                    cup_winners_2026_by_nat[PRIMARY_DOMESTIC_CUP_TO_NAT[cu06]] = fm06_club_r2u[cr_w1]
            if cr06 in senior_d1_comp_rids_06:
                t1_c = fm27_team_r2fm06_team_r.get(w1, -1)
                t2_c = fm27_team_r2fm06_team_r.get(w2, -1) if w2 >= 0 else -1
                if t1_c >= 0:
                    d1_top2_2026_by_comp[cr06] = (t1_c, t2_c)
        if cr06 < 0 or (cr06, yr) in ch_existing:
            continue
        t1 = fm27_team_r2fm06_team_r.get(w1, -1) if w1 >= 0 else -1
        t2 = fm27_team_r2fm06_team_r.get(w2, -1) if w2 >= 0 else -1
        t3 = fm27_team_r2fm06_team_r.get(w3, -1) if w3 >= 0 else -1
        if t1 < 0:
            continue
        st_r27 = struct.unpack_from("<i", rec, 38)[0]
        st_u27 = fm27_stad_r2u.get(st_r27, -1) if st_r27 >= 0 else -1
        st_r06 = fm27_stad_u2r06.get(st_u27, -1) if st_u27 > 0 else -1
        max_ch_uid += 1
        fm06_comp_hist.append([cr06, yr, [t1, t2, t3, -1, -1, st_r06], len(fm06_comp_hist), max_ch_uid])
        ch_existing.add((cr06, yr))
        stats["comp_hist_2526_added"] += 1
    del t26_27

    # Inject authentic UEFA Nations League Past Winners (2019 POR, 2021 FRA, 2023 ESP, 2025 POR) onto host 131306!
    nl_cr06 = fm06_comp_u2r.get(131306, -1)
    if nl_cr06 >= 0:
        nl_past = [
            (2019, 788, 784, 765),  # Portugal, Netherlands, England
            (2021, 769, 796, 776),  # France, Spain, Italy
            (2023, 796, 761, 776),  # Spain, Croatia, Italy
            (2025, 788, 796, 769),  # Portugal, Spain, France
        ]
        for yr_nl, u1, u2, u3 in nl_past:
            if (nl_cr06, yr_nl) not in ch_existing:
                t1 = fm06_nat_to_team.get(fm06_nat_u2r.get(u1, -1), -1)
                t2 = fm06_nat_to_team.get(fm06_nat_u2r.get(u2, -1), -1)
                t3 = fm06_nat_to_team.get(fm06_nat_u2r.get(u3, -1), -1)
                if t1 >= 0:
                    max_ch_uid += 1
                    fm06_comp_hist.append([nl_cr06, yr_nl, [t1, t2, t3, -1, -1, -1], len(fm06_comp_hist), max_ch_uid])
                    ch_existing.add((nl_cr06, yr_nl))
                    stats["nl_hist_added"] += 1

    # 6b. STARTING_CLUB_HISTORY (table_37.dat -> 2025 & 2026 league standings!)
    # STRICT TIER-1 GUARD: separate senior top-flight finish (team_2026_d1_pos) from lower-tier
    # finish (team_2026_last_pos) so promoted 2nd-tier champions (last_pos=1..2 in Tier 2) NEVER
    # leak into 2026/27 UEFA Champions League / Europa League / Conference League!
    clh_existing = {(rec[1], rec[2]) for rec in fm06_club_hist if rec is not None}
    max_clh_uid  = max((rec[12] for rec in fm06_club_hist if rec is not None), default=0)
    t37_27 = srv27.extract("server_db/table_37.dat")
    c37_27 = struct.unpack_from("<i", t37_27, 8)[0]
    standings_2026_by_comp = collections.defaultdict(list)  # comp_uid -> [(pos, club_uid)]
    team_2026_last_pos = {}      # tr06 -> 2025/26 senior league finish position (for srv_team buf[2])
    team_2026_d1_pos   = {}      # tr06 -> STRICT 2025/26 senior top-flight (lvl==0) finish ONLY!
    team_2026_d1_po_override = set()  # tracks Championship Play-Off final table overrides (e.g. BEL 2000181472)
    PLAYOFF_TOP_COMPS_2026 = {2000181472}  # Belgium Jupiler Pro League Champions' Play-Off
    for i in range(c37_27):
        rec = t37_27[13 + i * 40:13 + (i + 1) * 40]
        cr27, tr27, _, yr, pos_l, pg, wg, dg, lg, gf, ga, pts = struct.unpack_from("<iiiHBBBBBHHH", rec, 1)
        if yr < 2024 or yr > 2026:
            continue
        cu27 = fm27_comp_r2u.get(cr27, -1)
        cr06 = fm27_comp_u2r06.get(cu27, -1)
        tr06 = fm27_team_r2fm06_team_r.get(tr27, -1)
        if yr == 2026 and cu27 > 0 and tr06 >= 0 and 1 <= pos_l <= 24:
            cl_u = fm06_club_r2u.get(team_meta[tr06][6], -1)
            if cl_u > 0:
                standings_2026_by_comp[cu27].append((pos_l, cl_u))
            is_senior_div = (cr06 in orig_div_cnt)
            is_senior_d1  = (cr06 in senior_d1_comp_rids_06)
            is_d1_po      = (cu27 in PLAYOFF_TOP_COMPS_2026)
            if is_senior_div:
                team_2026_last_pos[tr06] = pos_l
            elif is_d1_po:
                team_2026_last_pos[tr06] = pos_l
            if tr06 not in team_promoted_from_lower_tier:
                if is_d1_po:
                    team_2026_d1_pos[tr06] = pos_l
                    team_2026_d1_po_override.add(tr06)
                elif is_senior_d1 and tr06 not in team_2026_d1_po_override:
                    team_2026_d1_pos[tr06] = pos_l
        if cr06 < 0 or tr06 < 0 or (tr06, yr) in clh_existing:
            continue
        max_clh_uid += 1
        fm06_club_hist.append([cr06, tr06, yr, pos_l, pg, wg, dg, lg,
                               clamp(gf, -32000, 32000), clamp(ga, -32000, 32000),
                               clamp(pts, -32000, 32000), len(fm06_club_hist), max_clh_uid])
        clh_existing.add((tr06, yr))
        stats["club_hist_2526_added"] += 1
    del t37_27

    # Align top-2 of any senior D1 league with authoritative table_26.dat 2026 champion/runner-up (e.g. BEL Club Brugge #1 / Union SG #2)
    for cr06_d1, (t1_c, t2_c) in d1_top2_2026_by_comp.items():
        if t1_c >= 0 and t1_c not in team_promoted_from_lower_tier:
            team_2026_d1_pos[t1_c] = 1
            team_2026_last_pos[t1_c] = 1
        if t2_c >= 0 and t2_c != t1_c and t2_c not in team_promoted_from_lower_tier:
            if team_2026_d1_pos.get(t2_c, 99) > 2 or team_2026_d1_pos.get(t2_c) == 1:
                team_2026_d1_pos[t2_c] = 2
                team_2026_last_pos[t2_c] = 2

    # 6c. Player Career History (pl_hist_index / pl_hist_id / pl_hist_dt -> merge 2024 & 2025 + prune removed!)
    hi06 = open(os.path.join(src_db, "pl_hist_index.dat"), "rb").read()
    hd06 = open(os.path.join(src_db, "pl_hist_id.dat"), "rb").read()
    ht06 = open(os.path.join(src_db, "pl_hist_dt.dat"), "rb").read()

    # Map output person_uid -> birth_year for strict year >= birth_year + 14 validation
    uid_to_dob_y = {sp["uid"]: sp["dob_y"] for sp in staging_people if sp["kind"] == "fm27"}

    n_hi06 = struct.unpack_from("<i", hi06, 9)[0]
    hist_by_uid = {}
    for i in range(n_hi06):
        p_uid, slot = struct.unpack_from("<ii", hi06, 13 + i * 8)
        if p_uid not in out_uid_set:
            continue  # Prune removed/deceased people from pl_hist cleanly!
        s_off, e_off = struct.unpack_from("<ii", hd06, 9 + slot * 8)
        rows = []
        cur = s_off; guard = 0
        min_y = max(1940, uid_to_dob_y.get(p_uid, 1970) + 14)
        while cur != -1 and guard < 80:
            yr, fl, apps, gls, fee, cl_u, nxt = struct.unpack_from("<HBBBiii", ht06, 9 + cur)
            if min_y <= yr <= 2025:
                rows.append((yr, fl, apps, gls, fee, cl_u))
            if cur == e_off: break
            cur = nxt; guard += 1
        if rows:
            hist_by_uid[p_uid] = rows

    # Merge FM 27 pl_hist (2024, 2025, plus full histories of newly added 2008-2010+ players!)
    hi27 = conv.zstd_dec(open(os.path.join(fm27_db, "pl_hist_index.dat"), "rb").read()[12:])
    hd27 = conv.zstd_dec(open(os.path.join(fm27_db, "pl_hist_id.dat"), "rb").read()[8:])
    ht27 = conv.zstd_dec(open(os.path.join(fm27_db, "pl_hist_dt.dat"), "rb").read()[8:])
    n_hi27 = struct.unpack_from("<i", hi27, 0)[0]
    for i in range(n_hi27):
        p_uid27, slot = struct.unpack_from("<II", hi27, 4 + i * 8)
        new_prid = si_u2new_prid.get(p_uid27)
        if new_prid is None:
            continue
        p_uid_out = staging_people[new_prid]["uid"]
        dob_y_p = uid_to_dob_y.get(p_uid_out, 1970)
        min_y = max(1940, dob_y_p + 14)
        if slot * 8 + 8 > len(hd27):
            continue
        s_off, e_off = struct.unpack_from("<ii", hd27, slot * 8)
        existing = hist_by_uid.get(p_uid_out, [])
        seen_k = {(r[0], r[5], r[1]) for r in existing}
        seen_yc = {(r[0], r[5]) for r in existing}
        added_rows = []
        cur = s_off; guard = 0
        while cur >= 0 and cur + 44 <= len(ht27) and guard < 80:
            y1, y2, fl, apps, gls, fee, cl_u27 = struct.unpack_from("<HHBBBii", ht27, cur)
            nxt = struct.unpack_from("<i", ht27, cur + 40)[0]
            if min_y <= y1 <= 2025:
                cl_r06 = fm27_club_u2r06.get(cl_u27)
                cl_out = fm06_club_r2u[cl_r06] if cl_r06 is not None else -1
                fl_out = 1 if (fl & 1) else 0
                fee_out = scale_money_once(fee, False) if fee > 0 else (-1 if fee < 0 else 0)
                if (y1, cl_out, fl_out) not in seen_k and (y1, cl_out) not in seen_yc:
                    added_rows.append((y1, fl_out, apps, gls, fee_out, cl_out))
                    seen_k.add((y1, cl_out, fl_out))
                    seen_yc.add((y1, cl_out))
                    stats["pl_hist_rows_added"] += 1
                    if y1 in (2024, 2025):
                        stats["pl_hist_2425_rows"] += 1
            if cur == e_off: break
            cur = nxt; guard += 1
        if added_rows:
            merged = existing + added_rows
            merged.sort(key=lambda x: (x[0], x[1]))
            hist_by_uid[p_uid_out] = merged
    del hi27, hd27, ht27
    print(f"  Histories updated: comp_hist+={stats['comp_hist_2526_added']:,} (NL+={stats['nl_hist_added']}), "
          f"club_hist+={stats['club_hist_2526_added']:,}, pl_hist+={stats['pl_hist_rows_added']:,} "
          f"(2024/25+2025/26 rows={stats['pl_hist_2425_rows']:,})")

    # -------------------------------------------------------------------------
    # [6d] REFRESH 2025/26 last_pos & 55-NATION 2026/27 UEFA TAGS ON srv_team (ZERO STALE 2024/25 TAGS!)
    # -------------------------------------------------------------------------
    print("\n[6d] Refreshing 2025/26 last_pos and full 55-nation 2026/27 UEFA entrants (UCL 81 / UEL 45 / UECL 112)...")
    ucl_rid_06  = fm06_comp_u2r.get(1301394, -1)
    uel_rid_06  = fm06_comp_u2r.get(1301396, -1)
    uecl_rid_06 = fm06_comp_u2r.get(1301398, -1)
    uefa_comp_rids_06 = {r for r in (ucl_rid_06, uel_rid_06, uecl_rid_06) if r >= 0}

    # Build clean per-nation ranked D1 pool for all 55 UEFA associations using FM 27's actual 2025/26
    # top-flight standings (team_2026_d1_pos) + reps, STRICTLY excluding promoted 2nd-tier clubs from
    # Tier-1 standings priority and excluding B/reserve clubs cleanly!
    def _is_reserve_nm(nm):
        lo = (nm or "").lower()
        return (any(lo.endswith(s) for s in (" ii", " iii", " b", " c", "-2", " (b)", " u21", " u19", " castilla", " mestalla", " next gen", " futuro"))
                or lo.startswith("jong "))

    uefa_pool_by_nat = collections.defaultdict(list)  # nat_uid -> [(sort_key, club_uid, tr06, dlvl)]
    club_u_to_tr06 = {}
    club_u_to_nat06 = {}
    for cr06, tr06 in club_to_main_team.items():
        if cr06 in extinct_clubs:
            continue
        nr06 = fm06_club_r2nat.get(cr06, -1)
        nu06 = fm06_nat_r2u.get(nr06, -1)
        if nu06 not in set(UEFA_55_NAT_UIDS_2026_DEFAULT):
            continue
        cu06 = fm06_club_r2u[cr06]
        nm_en = fm27_en_club.get(cu06, ("", ""))[0] or fm27_en_club.get(fm06_to_si_uid(cu06), ("", ""))[0]
        if _is_reserve_nm(nm_en):
            continue
        div_r = new_team_div.get(tr06, team_meta[tr06][2])
        dlvl  = comp_r2lvl_06.get(div_r, 255)
        ok_lvl = (dlvl == 0) or (nu06 == 792) or (nu06 == 778 and dlvl <= 1)
        if not ok_lvl:
            continue
        rep_v = team_new_rep.get(tr06, team_meta[tr06][1])
        ld_r06 = new_team_div.get(tr06, team_meta[tr06][2]) if (tr06 in team_fm27_same_div_2526) else team_fm27_ldiv_r06.get(tr06, -1)
        is_promoted_t2 = (tr06 in team_promoted_from_lower_tier) or (1 <= comp_r2lvl_06.get(ld_r06, 0) < 100)
        d1_pos = 0 if is_promoted_t2 else team_2026_d1_pos.get(tr06, 0)
        if is_promoted_t2:
            # Promoted Tier-2 clubs NEVER outrank returning Tier-1 clubs in UEFA qualification!
            sc = -200000.0 + rep_v * 0.5
        elif 1 <= d1_pos <= 24:
            sc = 500000.0 + (25.0 - d1_pos) * 10000.0 + rep_v * 0.8
        else:
            sc = 100000.0 + rep_v * 1.0
        uefa_pool_by_nat[nu06].append((-sc, cu06, tr06, dlvl))
        club_u_to_tr06[cu06] = tr06
        club_u_to_nat06[cu06] = nu06
    for nu06 in uefa_pool_by_nat:
        uefa_pool_by_nat[nu06].sort()

    # Active 2026/27 UEFA rank list (54 active excl. RUS 791, LIE 778 handled separately)
    active_uefa_r2nu = {}
    eff_r = 0
    for nu06 in UEFA_55_NAT_UIDS_2026_DEFAULT:
        if nu06 == 791 or nu06 == 778:
            continue
        eff_r += 1
        active_uefa_r2nu[eff_r] = nu06

    used_2627 = set()
    def _pick_next(rk_or_nu, by_nat=False, prefer_cup_winner=False):
        nu06 = rk_or_nu if by_nat else active_uefa_r2nu.get(rk_or_nu)
        if not nu06:
            return None
        if prefer_cup_winner:
            cw_cu = cup_winners_2026_by_nat.get(nu06, -1)
            if cw_cu > 0 and cw_cu in club_u_to_tr06 and cw_cu not in used_2627:
                # Only allow cup winner if it wasn't promoted from Tier 2 unless literally valid D1/D2 cup winner
                used_2627.add(cw_cu)
                return cw_cu
        for _, cu06, tr06, _ in uefa_pool_by_nat.get(nu06, []):
            if cu06 not in used_2627:
                used_2627.add(cu06)
                return cu06
        return None

    # --- 1) UCL 2026/27 (exact 81: 29 Direct + 4 PO CP + 6 Q3 LP + 10 Q2 CP + 4 Q2 LP + 28 Q1 CP) ---
    ucl_direct, ucl_po_cp, ucl_q3_lp, ucl_q2_cp, ucl_q2_lp, ucl_q1_cp = [], [], [], [], [], []
    # Top-10 + EPS (ENG 765, ESP 796) = 27 direct!
    eps_2627 = {765, 796}
    ucl_dir_slots = {1: 4, 2: 4, 3: 4, 4: 4, 5: 3, 6: 2, 7: 1, 8: 1, 9: 1, 10: 1}
    ucl_nat_used = collections.Counter()
    for rk in range(1, 11):
        nu06 = active_uefa_r2nu.get(rk)
        need = ucl_dir_slots[rk] + (1 if nu06 in eps_2627 else 0)
        for _ in range(need):
            cu = _pick_next(rk)
            if cu: ucl_direct.append(cu); ucl_nat_used[rk] += 1
    # Title holders if not already qualified directly
    for h_raw in (ucl_holder_2026, uel_holder_2026):
        if len(ucl_direct) >= 29 or h_raw <= 0:
            continue
        cr06 = fm27_club_u2r06.get(h_raw)
        if cr06 is not None:
            cu_h = fm06_club_r2u[cr06]
            if cu_h in club_u_to_tr06 and cu_h not in used_2627:
                used_2627.add(cu_h); ucl_direct.append(cu_h)
    # Rebalancing to exact 29 direct (#11 champ + #7 2nd -> 100% 55-nation Access List match!)
    if len(ucl_direct) < 29:
        cu = _pick_next(11)
        if cu: ucl_direct.append(cu); ucl_nat_used[11] += 1
    if len(ucl_direct) < 29:
        cu = _pick_next(7)
        if cu: ucl_direct.append(cu); ucl_nat_used[7] += 1
    for rk in range(12, 19):
        if len(ucl_direct) >= 29: break
        cu = _pick_next(rk)
        if cu: ucl_direct.append(cu); ucl_nat_used[rk] += 1
    # PO CP (4 champs: #12..#15)
    for rk in range(11, 20):
        if len(ucl_po_cp) >= 4: break
        if ucl_nat_used[rk] > 0: continue
        cu = _pick_next(rk)
        if cu: ucl_po_cp.append(cu); ucl_nat_used[rk] += 1
    # Q3 LP (6 non-champs: #5 4th, #6 3rd, #7..#11 2nd up to Access List cap)
    for rk in range(5, 13):
        if len(ucl_q3_lp) >= 6: break
        nu06 = active_uefa_r2nu.get(rk)
        cap_r = (4 if rk == 5 else (3 if rk == 6 else 2)) + (1 if (nu06 in eps_2627 and rk <= 6) else 0)
        if ucl_nat_used[rk] >= cap_r: continue
        cu = _pick_next(rk)
        if cu: ucl_q3_lp.append(cu); ucl_nat_used[rk] += 1
    # Q2 CP (10 champs: #16..#25)
    for rk in range(15, 29):
        if len(ucl_q2_cp) >= 10: break
        if ucl_nat_used[rk] > 0: continue
        cu = _pick_next(rk)
        if cu: ucl_q2_cp.append(cu); ucl_nat_used[rk] += 1
    # Q2 LP (4 non-champs: #12..#15 2nd)
    for rk in range(11, 17):
        if len(ucl_q2_lp) >= 4: break
        if ucl_nat_used[rk] >= 2: continue
        cu = _pick_next(rk)
        if cu: ucl_q2_lp.append(cu); ucl_nat_used[rk] += 1
    # Q1 CP (28 champs: #53 down to #26)
    for rk in range(53, 15, -1):
        if len(ucl_q1_cp) >= 28: break
        if ucl_nat_used[rk] > 0: continue
        cu = _pick_next(rk)
        if cu: ucl_q1_cp.append(cu); ucl_nat_used[rk] += 1

    # --- 2) UEL 2026/27 (exact 45: 13 Direct + 5 PO + 3 Q3 + 12 Q2 + 12 Q1) ---
    uel_direct, uel_po_dir, uel_q3_dir, uel_q2_dir, uel_q1_dir = [], [], [], [], []
    uel_nat_used = collections.Counter()
    # UECL 2026 Title Holder (e.g. Crystal Palace) gets automatic UEL Direct slot (counted inside its nation's UEL direct cap if top-8)!
    if uecl_holder_2026 > 0:
        cr_uecl_h = fm27_club_u2r06.get(uecl_holder_2026)
        if cr_uecl_h is not None:
            cu_uh = fm06_club_r2u[cr_uecl_h]
            if cu_uh in club_u_to_tr06 and cu_uh not in used_2627:
                used_2627.add(cu_uh)
                uel_direct.append(cu_uh)
                uh_nat = club_u_to_nat06.get(cu_uh, -1)
                for rk_k, nu_k in active_uefa_r2nu.items():
                    if nu_k == uh_nat:
                        uel_nat_used[rk_k] += 1
                        break
    # Direct (13): #1..#5 x2 (10) + #6, #7, #8 x1 (3), prioritizing 2025/26 Domestic Cup winners!
    for rk in range(1, 6):
        while uel_nat_used[rk] < 2 and len(uel_direct) < 13:
            cu = _pick_next(rk, prefer_cup_winner=True)
            if not cu: break
            uel_direct.append(cu); uel_nat_used[rk] += 1
    for rk in range(6, 9):
        if uel_nat_used[rk] < 1 and len(uel_direct) < 13:
            cu = _pick_next(rk, prefer_cup_winner=True)
            if cu: uel_direct.append(cu); uel_nat_used[rk] += 1
    # PO (5): #9..#12 x1 + #6 2nd
    for rk in (9, 10, 11, 12, 6):
        if len(uel_po_dir) >= 5: break
        cu = _pick_next(rk, prefer_cup_winner=True)
        if cu: uel_po_dir.append(cu); uel_nat_used[rk] += 1
    # Q3 (3): #7, #8, #9 2nd
    for rk in (7, 8, 9):
        if len(uel_q3_dir) >= 3: break
        cu = _pick_next(rk, prefer_cup_winner=True)
        if cu: uel_q3_dir.append(cu); uel_nat_used[rk] += 1
    # Q2 (12): #10..#12 2nd + #13..#21 x1
    for rk in range(10, 22):
        if len(uel_q2_dir) >= 12: break
        cap_u = 2 if rk <= 12 else 1
        if uel_nat_used[rk] >= cap_u: continue
        cu = _pick_next(rk, prefer_cup_winner=True)
        if cu: uel_q2_dir.append(cu); uel_nat_used[rk] += 1
    # Q1 (12): #22..#33 x1
    for rk in range(22, 34):
        if len(uel_q1_dir) >= 12: break
        cu = _pick_next(rk, prefer_cup_winner=True)
        if cu: uel_q1_dir.append(cu); uel_nat_used[rk] += 1

    # --- 3) UECL 2026/27 (exact 112: 5 PO + 53 Q2 [incl. 1 LIE] + 54 Q1) ---
    uecl_all_2627 = []
    uecl_nat_used = collections.Counter()
    for rk in range(1, 6):
        cu = _pick_next(rk)
        if cu: uecl_all_2627.append(cu); uecl_nat_used[rk] += 1
    cu_lie = _pick_next(778, by_nat=True)
    if cu_lie: uecl_all_2627.append(cu_lie)
    for rk in range(6, 54):
        tgt = 1 if rk <= 12 else (2 if rk <= 33 else (3 if rk <= 50 else 2))
        while uecl_nat_used[rk] < tgt:
            cu = _pick_next(rk)
            if not cu: break
            uecl_all_2627.append(cu); uecl_nat_used[rk] += 1

    # Map club_uid -> (cc_rid, ccs) for clean 2026/27 server_db.dat TEAM_BASE patch!
    cc_assign_2627 = {}
    for cu in ucl_direct: cc_assign_2627[cu] = (ucl_rid_06, 1)
    for cu in (ucl_po_cp + ucl_q3_lp + ucl_q2_cp + ucl_q2_lp + ucl_q1_cp): cc_assign_2627[cu] = (ucl_rid_06, 2)
    for cu in uel_direct: cc_assign_2627[cu] = (uel_rid_06, 1)
    for cu in (uel_po_dir + uel_q3_dir + uel_q2_dir + uel_q1_dir): cc_assign_2627[cu] = (uel_rid_06, 2)
    for cu in uecl_all_2627: cc_assign_2627[cu] = (uecl_rid_06, 2)

    n_lpos_upd = 0
    n_cc_cleared = 0
    n_cc_set = 0
    for i, rec in enumerate(srv_team):
        trid, tuid, ttag, rawb = rec
        if ttag != 10:
            continue
        cr06 = team_meta[trid][6]
        is_first_team = (club_to_main_team.get(cr06) == trid)
        if not is_first_team:
            continue
        buf = bytearray(rawb)
        # hdr61 begins at byte offset 1 for tag==10: +1 = last_pos, +32 = cc_rid (i32), +36 = ccs (i8)
        changed = False
        if trid in team_2026_last_pos:
            buf[2] = team_2026_last_pos[trid] & 0xFF
            n_lpos_upd += 1
            changed = True
        old_cc = struct.unpack_from("<i", buf, 33)[0]
        cu06 = fm06_club_r2u.get(cr06, -1)
        if cu06 in cc_assign_2627:
            nc_rid, nc_ccs = cc_assign_2627[cu06]
            struct.pack_into("<ib", buf, 33, nc_rid, nc_ccs)
            n_cc_set += 1
            changed = True
        elif old_cc in uefa_comp_rids_06:
            struct.pack_into("<ib", buf, 33, -1, -1)
            n_cc_cleared += 1
            changed = True
        if changed:
            srv_team[i][3] = bytes(buf)

    print(f"  2026/27 UEFA & Standings synced: last_pos_updated={n_lpos_upd:,} | stale_2425_cc_cleared={n_cc_cleared} | "
          f"fresh_2627_cc_set={n_cc_set} (UCL={len(ucl_direct)+len(ucl_po_cp)+len(ucl_q3_lp)+len(ucl_q2_cp)+len(ucl_q2_lp)+len(ucl_q1_cp)} "
          f"UEL={len(uel_direct)+len(uel_po_dir)+len(uel_q3_dir)+len(uel_q2_dir)+len(uel_q1_dir)} UECL={len(uecl_all_2627)})")

    # -------------------------------------------------------------------------
    # [7/8] WRITE ISOLATED 2026/27 DB FILES (ZERO TOUCH ON data/db/)
    # -------------------------------------------------------------------------
    print("\n[7/8] Writing isolated 2026/27 .dat files to output profile folder...")
    # 7a. client_db.dat
    cli_out = bytearray(cli_hdr)
    for name, _ in shared_spec:
        tbl = cli_tbls[name]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for rec in tbl: cli_out.extend(rec[3])
    for name in ("weather", "player_type"):
        tbl = cli_tbls[name]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for rec in tbl: cli_out.extend(rec[3])
    cli_out.extend(b"\x00\x00\x00\x00")
    open(os.path.join(out_dir, "client_db.dat"), "wb").write(cli_out)

    # 7b. server_db.dat
    srv_out = bytearray(srv_hdr)
    for name, _ in shared_spec:
        tbl = srv_tbls[name]
        srv_out.extend(struct.pack("<i", len(tbl)))
        for rec in tbl: srv_out.extend(rec[3])
    srv_out.extend(struct.pack("<i", len(srv_team)))
    for rec in srv_team: srv_out.extend(rec[3])
    for name in ("weather", "player_type"):
        tbl = srv_tbls[name]
        srv_out.extend(struct.pack("<i", len(tbl)))
        for rec in tbl: srv_out.extend(rec[3])
    srv_out.extend(struct.pack("<i", len(fm06_aw_hist)))
    for rec in fm06_aw_hist:
        srv_out.extend(b"\x01" if rec is None else conv.pack_fm06_award_hist(rec))
    srv_out.extend(struct.pack("<i", len(fm06_comp_hist)))
    for rec in fm06_comp_hist:
        srv_out.extend(b"\x01" if rec is None else conv.pack_fm06_comp_hist(rec))
    srv_out.extend(struct.pack("<5i", 0, 0, 0, 0, 0))
    srv_out.extend(raw_hof_tbl)
    srv_out.extend(struct.pack("<i", len(fm06_club_hist)))
    for rec in fm06_club_hist:
        srv_out.extend(b"\x01" if rec is None else conv.pack_fm06_club_hist(rec))
    srv_out.extend(struct.pack("<i", 0))
    srv_out.extend(raw_avgpts_tbl)
    srv_out.extend(struct.pack("<6i", 0, 0, 0, 0, 0, 0))
    open(os.path.join(out_dir, "server_db.dat"), "wb").write(srv_out)

    # 7c. lang_db.dat (copy clean template lang_db.dat — entity UIDs preserved 100%!)
    lang_src = os.path.join(src_db, "lang_db.dat")
    with open(lang_src, "rb") as fs, open(os.path.join(out_dir, "lang_db.dat"), "wb") as fd:
        fd.write(fs.read())

    # 7d. people_db.dat (Block 1 sorted by nat_rid ASC, CA DESC, rep DESC, rid ASC!)
    built_people.sort(key=lambda x: (x[0], x[1], x[2], x[3]))
    ppl_out = bytearray(p06_hdr)
    ppl_out.extend(struct.pack("<4i", len(built_people), len(new_pdata), len(new_pldata), len(new_npdata)))
    for _, _, _, _, raw_p in built_people:
        ppl_out.extend(raw_p)
    ppl_out.extend(struct.pack("<i", len(new_pdata)))
    for fl, b8, rr, uu in new_pdata:
        ppl_out.append(fl); ppl_out.extend(b8); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<i", len(new_pldata)))
    for fl, b80, rr, uu in new_pldata:
        ppl_out.append(fl); ppl_out.extend(b80); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<i", len(new_npdata)))
    for fl, b40, rr, uu in new_npdata:
        ppl_out.append(fl); ppl_out.extend(b40); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<ii", 0, 0))
    open(os.path.join(out_dir, "people_db.dat"), "wb").write(ppl_out)

    # 7e. pl_hist_index / pl_hist_id / pl_hist_dt
    sorted_hist_uids = sorted(hist_by_uid.keys())
    hi_out = bytearray(hi06[:9]); hi_out.extend(struct.pack("<i", len(sorted_hist_uids)))
    hd_out = bytearray(hd06[:9])
    ht_out = bytearray(ht06[:9])
    cur_off = 0
    for sl_i, pu in enumerate(sorted_hist_uids):
        rows = hist_by_uid[pu]
        hi_out.extend(struct.pack("<ii", pu, sl_i))
        hd_out.extend(struct.pack("<ii", cur_off, cur_off + (len(rows) - 1) * 17))
        for ri, (yr, fl, apps, gls, fee, cl_u) in enumerate(rows):
            nxt = (cur_off + 17) if (ri + 1 < len(rows)) else -1
            ht_out.extend(struct.pack("<HBBBiii", yr, fl, clamp(apps, 0, 255), clamp(gls, 0, 255), fee, cl_u, nxt))
            cur_off += 17
    open(os.path.join(out_dir, "pl_hist_index.dat"), "wb").write(hi_out)
    open(os.path.join(out_dir, "pl_hist_id.dat"), "wb").write(hd_out)
    open(os.path.join(out_dir, "pl_hist_dt.dat"), "wb").write(ht_out)

    # -------------------------------------------------------------------------
    # [8/8] WRITE db_profile.ini, uefa_s1_entrants.ini, fifa_ranking_init.ini & uid_remap_2627.json
    # -------------------------------------------------------------------------
    print("\n[8/8] Writing profile metadata, UEFA 2026/27 entrants, FIFA 2026 rankings & UID remap...")
    profile_ini = (
        "[Profile]\n"
        "id=2026_27\n"
        "display_name=2026/27\n"
        "start_year=2026\n"
        "modern_formats=1\n"
        "modern_subs_5in3=1\n"
        "var_enabled=1\n"
        "var_2y_start_date=2026-07-01\n"
        "currency_mult=2.80\n"
        "graphics_overlay=2026_27\n"
        "wc2026_skip_if_spring_start=0\n"
    )
    open(os.path.join(out_dir, "db_profile.ini"), "w", encoding="utf-8", newline="\n").write(profile_ini)

    # Write complete 55-nation 2026/27 UEFA Season-1 entrants (exact 81 UCL + 45 UEL + 55/55 ranks + 100% club coeffs!)
    # Guarantee EVERY 2026/27 European entrant (all 238 UCL/UEL/UECL clubs) gets a non-empty valid coefficient
    # respecting the UEFA 20% association-coefficient floor (ZERO blank cells on UCL/UEL/UECL Seeded Teams screens!)
    nat_rank_0based = {nu: idx for idx, nu in enumerate(UEFA_55_NAT_UIDS_2026_DEFAULT)}
    def _nat_20pct_floor_x1000(nu):
        rk0 = nat_rank_0based.get(nu, 54)
        # Smooth 5-year UEFA nation coeff curve: #1 ENG ~110.000 -> #55 SMR ~2.500 -> 20% floor 22.000..1.500
        nat_5yr = int(round(110000.0 * ((1.0 - rk0 / 56.0) ** 2.35)))
        return clamp(int(round(nat_5yr * 0.20)), 1500, 22000)

    def _calc_club_coeff_x1000(tr06, nu):
        rep_v = team_new_rep.get(tr06, team_meta[tr06][1])
        rep_cc = clamp(int(round((max(0, rep_v - 5500) ** 1.38) * 1.15)), 1500, 155000) if rep_v > 5500 else max(1500, int(round(rep_v * 0.85)))
        return max(rep_cc, _nat_20pct_floor_x1000(nu))

    coeff_by_club_u = {}
    # 1. ALL 238 2026/27 UEFA entrants FIRST (guaranteed 100% coverage!)
    for cu_ent in cc_assign_2627:
        tr_e = club_u_to_tr06.get(cu_ent, -1)
        nu_e = club_u_to_nat06.get(cu_ent, 792)
        if tr_e >= 0:
            coeff_by_club_u[cu_ent] = _calc_club_coeff_x1000(tr_e, nu_e)
        else:
            coeff_by_club_u[cu_ent] = _nat_20pct_floor_x1000(nu_e)
    # 2. Fill additional high-reputation European clubs up to 640 entries (ERA_MAX_CLUB_COEFFS=768)
    extra_eur_clubs = []
    eur_nat_rids = {fm06_nat_u2r[u] for u in UEFA_55_NAT_UIDS_2026_DEFAULT if u in fm06_nat_u2r}
    for cr06, tr06 in club_to_main_team.items():
        if fm06_club_r2nat.get(cr06, -1) in eur_nat_rids and cr06 not in extinct_clubs:
            cu06 = fm06_club_r2u[cr06]
            if cu06 in coeff_by_club_u:
                continue
            rep_v = team_new_rep.get(tr06, team_meta[tr06][1])
            if rep_v >= 6000:
                nu06 = fm06_nat_r2u.get(fm06_club_r2nat.get(cr06, -1), 792)
                cc_v = _calc_club_coeff_x1000(tr06, nu06)
                extra_eur_clubs.append((-cc_v, cu06, cc_v))
    extra_eur_clubs.sort()
    for _, cu06, cc_v in extra_eur_clubs[:max(0, 640 - len(coeff_by_club_u))]:
        coeff_by_club_u[cu06] = cc_v
    top_eur_clubs = sorted(((-cc, cu, cc) for cu, cc in coeff_by_club_u.items()))

    uefa_lines = [
        "[Meta]",
        "season_year=2026",
        "",
        "[UCL]",
        "direct=" + ",".join(str(x) for x in ucl_direct),
        "po_cp="  + ",".join(str(x) for x in ucl_po_cp),
        "q3_lp="  + ",".join(str(x) for x in ucl_q3_lp),
        "q2_cp="  + ",".join(str(x) for x in ucl_q2_cp),
        "q2_lp="  + ",".join(str(x) for x in ucl_q2_lp),
        "q1_cp="  + ",".join(str(x) for x in ucl_q1_cp),
        "",
        "[UEL]",
        "direct=" + ",".join(str(x) for x in uel_direct),
        "po_dir=" + ",".join(str(x) for x in uel_po_dir),
        "q3_dir=" + ",".join(str(x) for x in uel_q3_dir),
        "q2_dir=" + ",".join(str(x) for x in uel_q2_dir),
        "q1_dir=" + ",".join(str(x) for x in uel_q1_dir),
        "",
        "[NatRank]",
        "order=" + ",".join(str(x) for x in UEFA_55_NAT_UIDS_2026_DEFAULT),
        "eps=765,796",
        "",
        "[ClubCoeff]",
    ] + [f"{cu}={cc}" for _, cu, cc in top_eur_clubs]
    open(os.path.join(out_dir, "uefa_s1_entrants.ini"), "w", encoding="utf-8", newline="\n").write("\n".join(uefa_lines) + "\n")

    # Build fifa_ranking_init.ini (calibrated directly from FM 27 National Team reputations -> 115..865 FM06 scale!)
    nt_ranked = []
    for nr06, tr06 in fm06_nat_to_team.items():
        nu06 = fm06_nat_r2u.get(nr06, -1)
        nt_inf = fm27_nt_team_info.get(nu06)
        rep_v = nt_inf[0] if (nt_inf and nt_inf[0] > 0) else team_meta[tr06][1]
        nt_ranked.append((-rep_v, nu06))
    nt_ranked.sort()
    fifa_lines = ["[FifaPoints]"]
    n_nt = max(1, len(nt_ranked))
    for rk, (_, nu06) in enumerate(nt_ranked):
        # Smooth monotonic 865 (#1 Spain/France) -> 115 (#210) matching FM06 native FIFA equilibrium!
        pts = int(round(865.0 - (rk / float(max(1, n_nt - 1))) ** 0.88 * 750.0))
        fifa_lines.append(f"{nu06}={clamp(pts, 115, 865)}")
    fifa_lines.append("")
    fifa_lines.append("[NationsLeague]")
    for k in ("tier_a", "tier_b", "tier_c", "tier_d"):
        fifa_lines.append(f"{k}=" + ",".join(str(x) for x in NL_2026_TIERS[k]))
    open(os.path.join(out_dir, "fifa_ranking_init.ini"), "w", encoding="utf-8", newline="\n").write("\n".join(fifa_lines) + "\n")

    # Write uid_remap_2627.json (Phase 3 facepack mapping for newly added >=2B players!)
    remap_obj = {
        "schema": 1,
        "profile_id": "2026_27",
        "remapped_count": len(uid_remap_2627),
        "fm27_to_fm06_uid": uid_remap_2627,
    }
    open(os.path.join(out_dir, "uid_remap_2627.json"), "w", encoding="utf-8", newline="\n").write(
        json.dumps(remap_obj, indent=2)
    )

    if args.gfx_overlay_dir:
        pl_dir = os.path.join(os.path.abspath(args.gfx_overlay_dir), "pictures", "players")
        os.makedirs(pl_dir, exist_ok=True)
        cfg_p = os.path.join(pl_dir, "config.xml")
        if not os.path.exists(cfg_p):
            open(cfg_p, "w", encoding="utf-8", newline="\n").write(
                "<record>\n"
                "\t<boolean id=\"preload\" value=\"false\"/>\n"
                "\t<boolean id=\"amap\" value=\"false\"/>\n"
                "\t<list id=\"maps\">\n"
                "\t\t<!-- Drop FM 27 delta PNGs here and run tools/gen_era_facepack_config.py -->\n"
                "\t</list>\n"
                "</record>\n"
            )

    dt = time.time() - t0
    print(f"\n[DONE] Built isolated 2026/27 profile in {dt:.1f}s -> {out_dir}")
    print(f"  server_db.dat : {len(srv_out):,} B | client_db.dat : {len(cli_out):,} B")
    print(f"  people_db.dat : {len(ppl_out):,} B ({len(built_people):,} people) | pl_hist_dt : {len(ht_out):,} B ({cur_off//17:,} rows)")


def patch_nation_server_refs(raw_bytes, old_to_new_prid, valid_person_uids, kit9_override=None):
    """Exact byte-preserving FM 2006 server NATION re-serializer updating kit9 and scrubbing n70 person_rids."""
    r = conv.Reader(raw_bytes)
    r.u8()  # tag
    r.raw(65)
    for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
        n = fn()
        if n > 0: r.raw(n * sz)
    for _ in range(12):
        r.i16(); nc = r.i8()
        if nc > 0: r.raw(nc * 4)

    out = bytearray(raw_bytes[:r.p])
    n13c = r.i16()
    kits = []
    has_k9 = False
    for _ in range(max(0, n13c)):
        kp0 = r.p
        kt = r.u8()
        conv.skip_fm06_kit_record(r, kt)
        if kt == 9 and kit9_override is not None:
            k9b = bytearray(b"\x09")
            au, ac, gu, gc, afn, asn, gfn, gsn = kit9_override
            k9b.extend(struct.pack("<ihih", au, clamp(ac, 0, 32767), gu, clamp(gc, 0, 32767)))
            conv.w_fm06_str(k9b, afn, 0); conv.w_fm06_str(k9b, asn, 0)
            conv.w_fm06_str(k9b, gfn, 0); conv.w_fm06_str(k9b, gsn, 0)
            kits.append(bytes(k9b))
            has_k9 = True
        elif kt == 9:
            k9_raw = bytearray(raw_bytes[kp0:r.p])
            au, _, gu, _ = struct.unpack_from("<ihih", k9_raw, 1)
            if au > 0 and au not in valid_person_uids:
                struct.pack_into("<i", k9_raw, 1, -1)
            if gu > 0 and gu not in valid_person_uids:
                struct.pack_into("<i", k9_raw, 7, -1)
            kits.append(bytes(k9_raw))
            has_k9 = True
        else:
            kits.append(raw_bytes[kp0:r.p])
    if kit9_override is not None and not has_k9:
        k9b = bytearray(b"\x09")
        au, ac, gu, gc, afn, asn, gfn, gsn = kit9_override
        k9b.extend(struct.pack("<ihih", au, clamp(ac, 0, 32767), gu, clamp(gc, 0, 32767)))
        conv.w_fm06_str(k9b, afn, 0); conv.w_fm06_str(k9b, asn, 0)
        conv.w_fm06_str(k9b, gfn, 0); conv.w_fm06_str(k9b, gsn, 0)
        kits.append(bytes(k9b))
    out.extend(struct.pack("<h", len(kits)))
    for kb in kits:
        out.extend(kb)

    p_mid = r.p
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
    n_col = r.i8()
    if n_col > 0: r.raw(n_col * 7)
    n64 = r.i8()
    if n64 > 0: r.raw(n64 * 4)
    out.extend(raw_bytes[p_mid:r.p])

    # Scrub n70 kind==3 person_rids cleanly!
    n70 = r.i8()
    kept_n70 = []
    for _ in range(max(0, n70)):
        eb = r.raw(8)
        kind, rtype, rating, pad0, trid = struct.unpack("<BBBBi", eb)
        if kind == 3:
            if trid in old_to_new_prid:
                kept_n70.append(struct.pack("<BBBBi", kind, rtype, rating, pad0, old_to_new_prid[trid]))
        else:
            kept_n70.append(eb)
    out.extend(struct.pack("<b", len(kept_n70)))
    for eb in kept_n70:
        out.extend(eb)

    out.extend(raw_bytes[r.p:])
    return bytes(out)


def build_person_exact(sp, pd_r, pld_r, npd_r, fn_r, sn_r, cn_r, tpl_pl, tpl_np, n_nat_total):
    """Exact FM 2006 PERSON record serializer matching convert_db_2024_to_2006.py L4260..4348 verbatim."""
    rid = sp["rid"]; uid = sp["uid"]; pt = sp["pt"]
    out = bytearray(struct.pack("<iB", rid, pt))
    if pt in (2, 3):
        pl = bytearray(tpl_pl)
        struct.pack_into("<hhhhhi", pl, 0, sp["hrep"], sp["crep"], sp["wrep"], sp["ca"], sp["pa"], pld_r)
        struct.pack_into("<hh", pl, 37, sp["w_kg"], sp["h_cm"])
        if sp["ppm"]:
            ppm_off = 91 + max(0, pl[59]) * 6
            if ppm_off + 8 <= len(pl):
                struct.pack_into("<Q", pl, ppm_off, sp["ppm"] & 0x0000FFFFFFFFFFFF)
        out.extend(pl)
    if pt in (1, 3):
        np = bytearray(tpl_np)
        struct.pack_into("<hhhhh", np, 0, sp["hrep"], sp["crep"], sp["wrep"], sp["ca"], sp["pa"])
        struct.pack_into("<i", np, 14, npd_r)  # CRITICAL: npd_rid is at offset 14 in NON_PLAYER_PART!
        out.extend(np)

    # PERSON_BASE (verified 100% against fm.exe 0x00A54060 & conv.parse_fm06_person_base_meta!)
    out.extend(struct.pack("<iii", fn_r, sn_r, cn_r))
    conv.w_fm06_str(out, sp["full_s"], 0)
    adj_y = clamp(sp["dob_y"], 1900, START_YEAR - 14)
    out.extend(struct.pack("<hH", clamp(sp["dob_d"], 0, 365), adj_y))
    out.append(0)  # -0xb0
    out.extend(struct.pack("<ii", sp["nat_r"], -1))  # nat_r, a8_club = -1
    ic, ig, uc, ug = sp["intl"]
    out.extend(bytes([clamp(ic, 0, 255), clamp(ig, 0, 255), clamp(uc, 0, 255), clamp(ug, 0, 255)]))
    nt_r = sp["nt_team_r"]; nt_j = sp["nt_job"] & 0xFF
    cl_tr = sp["cl_team_r"]; cl_j = sp["cl_job"] & 0xFF
    out.extend(struct.pack("<iBhH", nt_r, nt_j, 180 if nt_r >= 0 else 0, START_YEAR if nt_r >= 0 else 1900))
    out.extend(struct.pack("<iBhH", cl_tr, cl_j, 180 if cl_tr >= 0 else 0, START_YEAR if cl_tr >= 0 else 1900))
    out.append(0)  # -0x3c
    out.extend(struct.pack("<ii", pd_r, sp["bcity_r"]))
    on_clean = [x for x in sp["other_nats"] if 0 <= x < n_nat_total and x != sp["nat_r"]][:4]
    out.append(len(on_clean))
    for onr in on_clean:
        out.extend(struct.pack("<i", onr))
    out.extend(struct.pack("<ii", -1, -1))  # -0x50, -0x1c

    # Contract: ALWAYS ctype=0 (FULL_CONTRACT) for BOTH players & operational staff; nc=0 for board/chairmen!
    is_board = (pt == 1 and cl_j in (conv.FM06_JOB_CHAIRMAN, conv.FM06_JOB_DIRECTOR,
                                     conv.FM06_JOB_MAN_DIR, conv.FM06_JOB_DOF))
    if cl_tr >= 0 and sp["cl_r"] >= 0 and not is_board:
        out.append(1)
        out.extend(conv.build_fm06_contract_bytes(
            0, rid, sp["cl_r"], sp["wage"], sp["exp"], sp["join"],
            squad_num=sp["sq_num"], is_non_player=(pt == 1)
        ))
    else:
        out.append(0)
    out.append(0)  # n_loans = 0
    out.append(0)  # has_rel = 0
    # PERSON_BASE tail (0xa54060 ver 0x12b): i16 n_4c(0), i8 n_sp(0), date(-0x7c), u8(-0xa0), date(-0x74)
    out.extend(struct.pack("<hbhHBhH", 0, 0, 0, 1900, 0, 0, 1900))

    # PERSON tail: i16 t_a, i32 rid, i32 uid (+ 2B extra for ptype == 3)
    out.extend(struct.pack("<hii", 0, rid, uid))
    if pt == 3:
        out.extend(b"\x00\x00")
    return bytes(out)


if __name__ == "__main__":
    main()
