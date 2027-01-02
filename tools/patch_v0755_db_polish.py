#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
patch_v0755_db_polish.py -- Systemic Modern DB Polish for 2024_25 & 2026_27
===========================================================================
Applies 5 clean-room, idempotent, round-trip-verified fixes strictly to the
modern 2024_25 and 2026_27 databases (retro eras 1999_00..2013_14 untouched):

  1. Ukrainian Latinization (STRICTLY nation == Ukraine, nat_uid == 800):
     Modern official transliteration (Sheptytskyi, Samar, Siverskodonetsk,
     Drohobych, Polissya, Tavriya, Mynai, Avanhard, Metalurh, Hirnyk,
     Ukrainian Premier League, First League - Group B typo fix). Zero foreign
     clubs, cities, or stadiums touched.
  2. Native FM 2006 B-Team / U23 Parent Links (from bteams_links_data.h):
     Converts all safe Mod29 independent-CLUB B-teams (Italy 3, Belgium 4,
     Netherlands 4, Portugal 17, Spain, Germany, Ukraine + all other safe
     pairs without parent ttype collision) to native multi-team reserves
     (0 RID/UID drift, people_db.dat contracts remapped in-place).
  3. Global DoF / Non-Coaching Staff Role Fix (people_db.dat + server_db.dat):
     Remaps misclassified Directors of Football / Technical Directors /
     non-coaching Academy Heads (FM24 job24=239/4/240 & non-coaching job 100)
     out of cl_job=2 (Coach) -> cl_job=10 (DoF) / Director / Scout / Physio,
     preserving native FM24 CA/PA untouched, and moves them from TEAM.coaches[]
     into CLUB.directors[] / CLUB.scouts[] / TEAM.physios[].
  4. National Team Reputations (0-10000 FIFA-Calibrated Tail):
     Eliminates the 2024_25 800-floor compression (Afghanistan 2000, India 2500,
     Philippines 2400, microstates 800) and 2026_27 outliers (Malta 2800,
     Philippines 3000, Andorra 1950, Mongolia 1950).
  5. Club Status Normalization (srv25[0]: 1=Pro, 2=Semi-Pro, 3=Amateur):
     Fixes the converter Pro-template clone bug (15,785 -> realistic ~4,500 Pro)
     and ensures Serie C, 3. Liga, Challenger Pro League, etc. are 100% Pro
     while lower/amateur divisions are accurately Semi-Pro / Amateur.

100% CC0 1.0 Universal. Zero hardcoded user paths.
"""

import argparse
import os
import re
import shutil
import struct
import sys
from collections import Counter

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm06_dat_io as io
import fix_b_team_parent_links as fbt


# =============================================================================
# 1. STRICT UKRAINE-ONLY (nat_uid == 800) MODERN OFFICIAL LATINIZATION
# =============================================================================
UKR_NAT_UID = 800

# Applied strictly to Latin strings belonging to Ukraine (nat_uid == 800) ONLY!
UKR_CLUB_RULES = [
    (re.compile(r"\bDrogobych\b"), "Drohobych"),
    (re.compile(r"\bSeverodonetsk\b"), "Siverskodonetsk"),
    (re.compile(r"\bChervonograd\b"), "Sheptytskyi"),
    (re.compile(r"\bChervonohrad\b"), "Sheptytskyi"),
    (re.compile(r"\bNovomoskovsk\b"), "Samar"),
    (re.compile(r"\bGnivan\b"), "Hnivan"),
    (re.compile(r"\bAvangard\b"), "Avanhard"),
    (re.compile(r"\bMarganets\b"), "Marhanets"),
    (re.compile(r"\bGonchari\b"), "Honchari"),
    (re.compile(r"\bBoguslav\b"), "Bohuslav"),
    (re.compile(r"\bMinaj\b"), "Mynai"),
    (re.compile(r"\bPavlograd\b"), "Pavlohrad"),
    (re.compile(r"\bBilogiria\b"), "Bilohiria"),
    (re.compile(r"\bPolissia\b"), "Polissya"),
    (re.compile(r"\bTavria\b"), "Tavriya"),
    (re.compile(r"\bMetalurg\b"), "Metalurh"),
    (re.compile(r"\bMetallurg\b"), "Metalurh"),
    (re.compile(r"\bGirnyk\b"), "Hirnyk"),
    (re.compile(r"\bGornyak\b"), "Hirnyk"),
    (re.compile(r"\bKiev\b"), "Kyiv"),
    (re.compile(r"\bKharkov\b"), "Kharkiv"),
    (re.compile(r"\bOdessa\b"), "Odesa"),
    (re.compile(r"\bLvov\b"), "Lviv"),
    (re.compile(r"\bLugansk\b"), "Luhansk"),
    (re.compile(r"\bZhitomir\b"), "Zhytomyr"),
    (re.compile(r"\bNikolaev\b"), "Mykolaiv"),
    (re.compile(r"\bChernigov\b"), "Chernihiv"),
    (re.compile(r"\bChernovtsy\b"), "Chernivtsi"),
    (re.compile(r"\bVinnitsa\b"), "Vinnytsia"),
    (re.compile(r"\bRovno\b"), "Rivne"),
    (re.compile(r"\bKrivoy Rog\b"), "Kryvyi Rih"),
    (re.compile(r"\bKrivoi Rog\b"), "Kryvyi Rih"),
    (re.compile(r"\bDnipropetrovsk\b"), "Dnipro"),
    (re.compile(r"\bDnepropetrovsk\b"), "Dnipro"),
    (re.compile(r"\bKirovograd\b"), "Kropyvnytskyi"),
    (re.compile(r"\bKirovohrad\b"), "Kropyvnytskyi"),
    (re.compile(r"\bDniprodzerzhynsk\b"), "Kamianske"),
    (re.compile(r"\bDneprodzerzhinsk\b"), "Kamianske"),
]

UKR_CITY_RULES = UKR_CLUB_RULES + [
    (re.compile(r"\bYenakieve\b"), "Yenakiieve"),
    (re.compile(r"\bYevpatoria\b"), "Yevpatoriia"),
    (re.compile(r"\bEvpatoria\b"), "Yevpatoriia"),
    (re.compile(r"\bSaki\b"), "Saky"),
    (re.compile(r"\bVolchansk\b"), "Vovchansk"),
    (re.compile(r"\bIzyum\b"), "Izium"),
    (re.compile(r"\bSvatovo\b"), "Svatove"),
    (re.compile(r"\(Lugansk region\)"), "(Luhansk region)"),
    (re.compile(r"\(Dnipropetrovsk region\)"), "(Dnipro region)"),
]

UKR_STAD_RULES = UKR_CITY_RULES + [
    (re.compile(r"\bGvardiyskyi\b"), "Hvardiiske"),
    (re.compile(r"\bVinogradov stadium\b"), "Vynohradiv Stadium"),
    (re.compile(r"\bVinogradov\b"), "Vynohradiv"),
]

UKR_COMP_OVERRIDES = {
    5314301: ("Ukrainian Premier League", "Premier League"),
    5321663: ("Ukrainian First League - Group B", "First League - Group B"),
}


def _apply_rules(text, rules):
    if not text:
        return text
    out = text
    for rx, rep in rules:
        out = rx.sub(rep, out)
    return out


def _has_cyrillic(text):
    return any("\u0400" <= ch <= "\u04FF" for ch in text)


def _w_fm06_str(out, s, fl=0):
    """Write FM 2006 UTF-16LE string matching Reader.string(): i32 len + utf16le + i16 fl."""
    if not s:
        out.extend(struct.pack("<i", 0))
        return
    raw_b = s.encode("utf-16-le")
    out.extend(struct.pack("<i", len(s)))
    out.extend(raw_b)
    out.extend(struct.pack("<h", 0 if fl is None else int(fl)))


def _rewrite_city_embedded_name(raw, new_name):
    r = io.Reader(raw)
    head = r.raw(19)  # 1B tag + 18B fixed city prefix
    old_s, old_enc = r.string()
    if old_s == new_name:
        return raw, False
    tail = raw[r.p:]
    out = bytearray(head)
    _w_fm06_str(out, new_name, old_enc)
    out.extend(tail)
    return bytes(out), True


def _rewrite_club_embedded_names(raw, is_server, new_ln, new_sn):
    """Update embedded TEAM_CONTAINER long/short name inside CLUB raw bytes."""
    r = io.Reader(raw)
    r.u8()
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    if is_server:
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
        n124 = r.i16()
        for _ in range(max(0, n124)):
            io._skip_kit(r, r.u8())
        n = r.i8()
        if n > 0:
            r.raw(n * 6)
        r.raw(18)
        n = r.i16()
        if n > 0:
            r.raw(n * 4)
        n = r.i8()
        if n > 0:
            r.raw(n * 5)
        n = r.i8()
        if n > 0:
            r.raw(n * 5)
        if r.u8():
            r.raw(10)
            n = r.i8()
            if n > 0:
                r.raw(n * 4)
        r.raw(18)
    r.raw(3)
    p_s0 = r.p
    old_ln, enc1 = r.string()
    old_sn, enc2 = r.string()
    p_s1 = r.p
    t_ln = new_ln if new_ln else old_ln
    t_sn = new_sn if new_sn else old_sn
    if old_ln == t_ln and old_sn == t_sn:
        return raw, False
    out = bytearray(raw[:p_s0])
    _w_fm06_str(out, t_ln, enc1)
    _w_fm06_str(out, t_sn, enc2)
    out.extend(raw[p_s1:])
    return bytes(out), True


# =============================================================================
# 2. NATIVE B-TEAM LINKING (FROM src/speedup/bteams_links_data.h)
# =============================================================================
def load_mod29_bteam_links():
    h_path = os.path.join(REPO_ROOT, "src", "speedup", "bteams_links_data.h")
    txt = open(h_path, "r", encoding="utf-8").read()
    links = []
    for m in re.finditer(r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)u?\s*\}", txt):
        b_u, p_u, nat_u, lvl = map(int, m.groups())
        links.append((b_u, p_u, nat_u, lvl))
    return links


def choose_native_ttype(b_name, nat_uid, existing_tts):
    """Choose an authentic competitive FM 2006 B-team ttype (0=senior, 11=U21 youth EXCLUDED)."""
    nl = (b_name or "").lower()
    if re.search(r"\b(iii|c)\b", nl) or nl.endswith(" c"):
        pref = [13, 3, 9, 16, 14]
    elif "amateur" in nl:
        pref = [14, 9, 3, 16, 13]
    elif "jong " in nl or nat_uid == 784:
        pref = [16, 3, 9, 13, 14]
    elif re.search(r"-\s*2\b", nl) or nat_uid in (800, 791):
        pref = [16, 3, 9, 13, 14]
    elif re.search(r"\bii\b", nl) or nat_uid in (771, 755):
        pref = [9, 3, 16, 13, 14]
    elif any(k in nl for k in ("u23", "u-23", "next gen", "futuro", "futures", "nxt", "next pro")) or nat_uid in (776, 757):
        pref = [3, 9, 16, 13, 14]
    else:
        pref = [3, 9, 16, 13, 14]
    for tt in pref:
        if tt not in existing_tts:
            return tt
    return None


# =============================================================================
# 3. GLOBAL DoF / NON-COACHING STAFF ROLE FIX (people_db.dat + server_db.dat)
# =============================================================================
FM06_JOB_COACH    = 2
FM06_JOB_CHAIRMAN = 4
FM06_JOB_DIRECTOR = 6
FM06_JOB_MAN_DIR  = 8
FM06_JOB_DOF      = 10
FM06_JOB_PHYSIO   = 12
FM06_JOB_SCOUT    = 14

FM24_NON_COACH_EXACT_MAP = {
    1:   FM06_JOB_DIRECTOR,   # Board/Owner seat without conflicting with club's existing Chairman
    2:   FM06_JOB_MAN_DIR,
    3:   FM06_JOB_SCOUT,
    4:   FM06_JOB_DOF,
    9:   FM06_JOB_SCOUT,
    10:  FM06_JOB_PHYSIO,
    34:  FM06_JOB_SCOUT,
    36:  FM06_JOB_PHYSIO,
    38:  FM06_JOB_DIRECTOR,
    112: FM06_JOB_PHYSIO,
    118: FM06_JOB_PHYSIO,
    124: FM06_JOB_PHYSIO,
    127: FM06_JOB_PHYSIO,
    157: FM06_JOB_DIRECTOR,   # Vice-Chairman / Board member -> Director seat
    172: FM06_JOB_PHYSIO,
    173: FM06_JOB_PHYSIO,
    178: FM06_JOB_PHYSIO,
    179: FM06_JOB_PHYSIO,
    184: FM06_JOB_PHYSIO,
    239: FM06_JOB_DOF,       # Sporting / Technical Director / CEO (Marotta, Oriali, Sartori, Maldini, Edu!)
    240: FM06_JOB_DOF,
    243: FM06_JOB_SCOUT,
    245: FM06_JOB_SCOUT,
    247: FM06_JOB_SCOUT,
    249: FM06_JOB_SCOUT,
    253: FM06_JOB_SCOUT,
}


def load_fm24_job_map(fm24_dir):
    bp_path = os.path.join(fm24_dir, "basic_people_db.dat")
    if not os.path.isfile(bp_path):
        print(f"  [WARN] FM24 basic_people_db.dat not found at {bp_path}; using attribute-only DoF detection")
        return {}
    import zstandard as zstd
    raw = open(bp_path, "rb").read()[8:]
    dctx = zstd.ZstdDecompressor()
    bp24 = dctx.stream_reader(raw).read()
    cnt = struct.unpack_from("<I", bp24, 0)[0]
    out = {}
    pos = 5
    for _ in range(cnt):
        pt = bp24[pos + 1]
        sz = 83 if pt in (1, 2, 3) else (34 if pt == 4 else 22)
        _, u1, _ = struct.unpack_from("<III", bp24, pos + sz - 12)
        if pt in (1, 3):
            out[u1] = bp24[pos + 54]
        pos += sz
    return out


def _skip_fm06_contract_ro(r):
    ct = r.u8()
    if ct in (0, 5):
        r.raw(27)
        n_cl = r.i8()
        if n_cl > 0:
            r.raw(n_cl * 5)
        r.raw(3 + 38)
    elif ct == 1:
        r.raw(7 + 38)
    elif ct == 2:
        r.raw(38)
    elif ct in (3, 4):
        pass
    else:
        raise ValueError(f"Unknown contract type {ct} @ 0x{r.p:x}")


def _skip_fm06_rel_loan_ro(r):
    r.i32(); r.i32(); r.date(); r.date(); r.u8(); r.i32(); r.i32(); r.i32(); r.u8()


def _parse_person_base_for_job(r):
    r.i32(); r.i32(); r.i32()
    r.string()
    r.date()
    r.u8()
    r.i32()  # nat
    r.i32()  # a8_club
    r.raw(4)
    r.i32(); r.u8(); r.date()  # nt_rid, nt_job, nt_dt
    cl_team_rid = r.i32()
    cl_job_off = r.p
    cl_job = r.u8()
    r.date()
    r.u8()
    r.i32()  # pd_rid
    r.i32()  # bcity
    n_on = r.u8()
    if n_on > 0:
        r.raw(n_on * 4)
    r.i32(); r.i32()
    nc = r.i8()
    for _ in range(max(0, nc)):
        _skip_fm06_contract_ro(r)
    nl = r.i8()
    for _ in range(max(0, nl)):
        _skip_fm06_rel_loan_ro(r)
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
    return cl_team_rid, cl_job_off, cl_job


def _skip_player_part_ro(r):
    r.raw(14)
    r.raw(22)
    r.raw(23)
    n64 = r.i8()
    if n64 > 0:
        r.raw(n64 * 6)
    r.raw(27)
    r.raw(8)
    naafb = r.i8()
    for _ in range(max(0, naafb)):
        t = r.u8()
        if t == 1:
            r.raw(4); r.i32(); r.raw(4)
        elif t == 2:
            r.raw(4)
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


def patch_people_staff_roles(ppl_path, fm24_job_map, extra_uid_job_map=None, dry_run=False):
    """
    In-place 1-byte cl_job patch in people_db.dat (0-byte delta, native CA/PA untouched!).
    Returns (patched_count, role_counts, moved_staff, moved_uid_map) where moved_staff is list of
    (person_rid, cl_team_rid, new_job).
    """
    raw = open(ppl_path, "rb").read()
    buf = bytearray(raw)
    rp = io.Reader(raw, 9)
    c_people, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    # Pass 1: collect ptype==1 cl_job==2 candidates & locate Block 4 (NON_PLAYER_DATA 40B)
    candidates = []  # (person_rid, uid, ca, npd_rid, cl_team_rid, cl_job_off)
    for _ in range(c_people):
        slot = rp.i32()
        pt = rp.u8()
        if pt == 1:
            np22 = rp.raw(22)
            ca = struct.unpack_from("<h", np22, 6)[0]
            npd_rid = struct.unpack_from("<i", np22, 14)[0]
            cl_team_rid, cl_job_off, cl_job = _parse_person_base_for_job(rp)
            rp.i16(); rid = rp.i32(); uid = rp.i32()
            assert rid == slot
            if cl_job == FM06_JOB_COACH:
                candidates.append((rid, uid, ca, npd_rid, cl_team_rid, cl_job_off))
        elif pt == 2:
            fbt._skip_fm06_player_part(rp)
            _parse_person_base_for_job(rp)
            rp.raw(10)
        elif pt == 3:
            fbt._skip_fm06_player_part(rp)
            rp.raw(22)
            _parse_person_base_for_job(rp)
            rp.raw(12)
        elif pt == 4:
            rp.raw(24)
            no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            _parse_person_base_for_job(rp)
            rp.raw(10)
        elif pt == 5:
            rp.string(); rp.string(); rp.u8()
            rp.raw(10)
        else:
            raise ValueError(f"Unknown person ptype={pt}")

    b2 = rp.i32(); assert b2 == c_pd
    rp.p += b2 * (1 + 8 + 8)
    b3 = rp.i32(); assert b3 == c_pld
    rp.p += b3 * (1 + 80 + 8)
    b4 = rp.i32(); assert b4 == c_npd
    npds = []
    for _ in range(b4):
        rp.u8()
        npds.append(raw[rp.p:rp.p + 40])
        rp.p += 48

    role_counts = Counter()
    moved_staff = []
    moved_uid_map = {}
    extra_map = extra_uid_job_map or {}
    for rid, uid, ca, npd_rid, cl_team_rid, cl_job_off in candidates:
        j24 = fm24_job_map.get(uid, -1)
        new_job = None
        if j24 in FM24_NON_COACH_EXACT_MAP:
            new_job = FM24_NON_COACH_EXACT_MAP[j24]
        elif uid in extra_map:
            new_job = extra_map[uid]
        elif j24 in (100, -1) and 0 <= npd_rid < len(npds):
            b = npds[npd_rid]
            c_max = max(b[0x1B], b[0x22], b[0x23], b[0x24], b[0x25], b[0x26], b[0x27])
            jpa, jpp = b[0x1C], b[0x1D]
            # Strictly non-coaching executives / Heads of Youth Dev with zero/minimal coaching skills
            # and elite judging ability/potential (e.g. Samaden, Costanzi, Rota, Blanco)
            if c_max <= 6 and (jpa >= 14 or jpp >= 14) and (j24 == 100 or ca >= 120):
                new_job = FM06_JOB_DOF
        if new_job is not None and new_job != FM06_JOB_COACH:
            buf[cl_job_off] = new_job
            role_counts[new_job] += 1
            moved_staff.append((rid, cl_team_rid, new_job))
            moved_uid_map[uid] = new_job

    if moved_staff and not dry_run:
        assert len(buf) == len(raw)
        tmp = ppl_path + ".tmp"
        with open(tmp, "wb") as f:
            f.write(buf)
        os.replace(tmp, ppl_path)

    return len(moved_staff), role_counts, moved_staff, moved_uid_map


def _update_team_staff_arrays(traw, remove_coaches, add_physios):
    """Remove person RIDs from TEAM_BASE.coaches[] (arr2) and append newly classified physios to TEAM_BASE.physios[] (arr0)."""
    if not remove_coaches and not add_physios:
        return traw, False
    r = io.Reader(traw)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    r.raw(61)
    # Verified empirical TEAM_BASE array order:
    #   arr0 (i8, 4)  = physios[]
    #   arr1 (i16, 4) = squad players[] (NEVER touch)
    #   arr2 (i8, 4)  = coaches[]
    #   arr3 (i8, 4)  = unused
    #   arr4 (i16,12) = tactics/history
    p_arrs = r.p
    changed = False
    out = bytearray(traw[:p_arrs])
    rem_set = remove_coaches or set()
    add_ph = add_physios or []
    for idx, (fn, sz) in enumerate([(r.i8, 4), (r.i16, 4), (r.i8, 4), (r.i8, 4), (r.i16, 12)]):
        n = fn()
        if idx == 0:
            vals = [r.i32() for _ in range(max(0, n))]
            new_vals = list(vals)
            vset = set(new_vals)
            for pid in add_ph:
                if pid not in vset and len(new_vals) < 15:
                    new_vals.append(pid)
                    vset.add(pid)
                    changed = True
            out.extend(struct.pack("<b", len(new_vals)))
            for v in new_vals:
                out.extend(struct.pack("<i", v))
        elif idx == 2:
            vals = [r.i32() for _ in range(max(0, n))]
            new_vals = [v for v in vals if v not in rem_set]
            if len(new_vals) != len(vals):
                changed = True
            out.extend(struct.pack("<b", len(new_vals)))
            for v in new_vals:
                out.extend(struct.pack("<i", v))
        else:
            raw_chunk = r.raw(max(0, n) * sz)
            out.extend(struct.pack("<h" if fn == r.i16 else "<b", n))
            out.extend(raw_chunk)
    if not changed:
        return traw, False
    out.extend(traw[r.p:])
    return bytes(out), True


def _update_club_board_and_status(craw, add_dirs=None, add_scouts=None, new_status=None):
    """Update srv25[0] (club_status) and optionally append to CLUB.directors[] (n100) / scouts[] (n10c)."""
    r = io.Reader(craw)
    r.u8()
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    p_srv25 = r.p
    srv25 = bytearray(r.raw(25))
    changed = False
    if new_status is not None and srv25[0] != new_status:
        srv25[0] = new_status
        changed = True

    p_n100 = r.p
    n100 = r.i8()
    dirs = [r.i32() for _ in range(max(0, n100))]
    n10c = r.i8()
    scouts = [r.i32() for _ in range(max(0, n10c))]
    p_after = r.p

    if add_dirs:
        dset = set(dirs)
        for pid in add_dirs:
            if pid not in dset and len(dirs) < 15:
                dirs.append(pid)
                dset.add(pid)
                changed = True
    if add_scouts:
        sset = set(scouts)
        for pid in add_scouts:
            if pid not in sset and len(scouts) < 20:
                scouts.append(pid)
                sset.add(pid)
                changed = True

    if not changed:
        return craw, False

    out = bytearray(craw[:p_srv25])
    out.extend(srv25)
    out.extend(struct.pack("<b", len(dirs)))
    for pid in dirs:
        out.extend(struct.pack("<i", pid))
    out.extend(struct.pack("<b", len(scouts)))
    for pid in scouts:
        out.extend(struct.pack("<i", pid))
    out.extend(craw[p_after:])
    return bytes(out), True


# =============================================================================
# 4. SYSTEMIC FIFA-CALIBRATED NATIONAL TEAM REPUTATIONS (0..10000)
# =============================================================================
# Authoritative FIFA-ranking-calibrated targets for lower-tier / outlier nations
# (eliminates 2024_25's 800-floor compression & 2026_27's Malta/Philippines/Andorra/Mongolia spikes).
# Top-125 competitive nations keep their era-authentic reputations; outliers & tail #130..#220
# are monotonically anchored to FIFA World Ranking tiers on the FM 2006 0..10000 scale.
FIFA_TAIL_REP_OVERRIDES = {
    # AFC / CONCACAF / UEFA / CAF / OFC lower-tier & microstate calibration
    112:      1650,  # India (was 2500 in 24/25)
    141:      1250,  # Philippines (was 2400 in 24/25, 3000 in 26/27!)
    782:      1150,  # Malta (was 1800 in 24/25, 2800 in 26/27!)
    106:      1150,  # Afghanistan (was 2000 in 24/25, 1350 in 26/27!)
    374:      1150,  # Guyana (was 2000 in 24/25, 2600 in 26/27)
    385:      1100,  # Saint Kitts and Nevis (was 2000 in 24/25)
    917496:   1100,  # French Guiana (was 2000 in 24/25)
    111:      1200,  # Hong Kong (was 1800 in 24/25)
    146:      1150,  # Yemen (was 1850 in 24/25)
    367:      1250,  # Cuba (was 1950 in 24/25)
    359:      1150,  # Antigua and Barbuda (was 1950 in 24/25)
    26:       1200,  # Lesotho (was 1950 in 24/25)
    383:      1150,  # Puerto Rico (was 1850 in 24/25, 2350 in 26/27)
    371:      1100,  # Grenada (was 1800 in 24/25)
    47:       1100,  # Eswatini (was 1800 in 24/25)
    384:      1050,  # Saint Lucia (was 1750 in 24/25)
    14:       1050,  # Chad (was 1700 in 24/25, 1950 in 26/27)
    134:      1200,  # Singapore (was 1700 in 24/25)
    1440:      900,  # Solomon Islands (was 2100 in 24/25)
    1437:      950,  # Fiji (was 1900 in 24/25)
    1441:      850,  # Tahiti (was 1800 in 24/25)
    126:       850,  # Maldives (was 1700 in 24/25)
    129532:    900,  # New Caledonia (was 1650 in 24/25)
    1443:      850,  # Vanuatu (was 1650 in 24/25)
    138:       850,  # Chinese Taipei (was 1600 in 24/25)
    386:       950,  # Saint Vincent and the Grenadines (was 1550)
    127:       950,  # Myanmar (was 1550 in 24/25)
    753:       850,  # Andorra (was 1500 in 24/25, 1950 in 26/27!)
    363:       950,  # Bermuda (was 1500 in 24/25)
    361:       900,  # Barbados (was 1500 in 24/25)
    1439:      750,  # Papua New Guinea (was 1500 in 24/25)
    33:        850,  # Mauritius (was 1400 in 24/25)
    362:       800,  # Belize (was 1400 in 24/25)
    40:        750,  # Sao Tome and Principe (was 1350)
    129520:    750,  # Montserrat (was 1350)
    129511:    700,  # Eritrea (was 1300)
    368:       700,  # Dominica (was 1300)
    128:       700,  # Nepal (was 1300 in 24/25)
    917508:    350,  # Saint Martin (non-FIFA, was 1300!)
    360:       650,  # Aruba (was 1250)
    778:       750,  # Liechtenstein (was 1200 in 24/25, 1350 in 26/27)
    68002129:  750,  # Gibraltar (was 1200)
    118:       750,  # Cambodia (was 1200 in 24/25)
    44:        550,  # Somalia (was 1150)
    15:        650,  # Djibouti (was 1150)
    131012:    600,  # Bhutan (was 1150)
    5626837:   550,  # East Timor (was 1100)
    108:       700,  # Bangladesh (was 1100)
    124:       550,  # Macau (was 1100)
    122:       600,  # Laos (was 1100)
    131:       600,  # Pakistan (was 1050)
    917506:    300,  # Sint Maarten (non-FIFA, was 1050)
    1444:      450,  # Samoa (was 1050)
    918740:    150,  # Mayotte (non-FIFA, was 1050)
    109:       550,  # Brunei (was 1000)
    1436:      450,  # Cook Islands (was 1000)
    388:       450,  # The Bahamas (was 1000)
    917510:    250,  # Reunion (non-FIFA, was 1000)
    129505:    550,  # Mongolia (was 950 in 24/25, 1950 in 26/27!)
    42:        450,  # Seychelles (was 950)
    8162661:   350,  # Monaco (non-FIFA, was 900)
    365:       450,  # Cayman Islands (was 900)
    136:       550,  # Sri Lanka (was 850 in 24/25, 1000 in 26/27)
    792:       500,  # San Marino (was 850 in 24/25, 650 in 26/27)
    918748:    150,  # Saint Pierre and Miquelon (non-FIFA, was 850)
    129508:    400,  # Guam (was 800 in 24/25, 900 in 26/27)
    129526:    350,  # Turks and Caicos (was 800 in 24/25, 850 in 26/27)
    129517:    350,  # British Virgin Islands (was 800)
    129504:    300,  # American Samoa (was 800)
    129523:    250,  # US Virgin Islands (was 800)
    1442:      300,  # Tonga (was 800)
    129514:    200,  # Anguilla (was 800)
    918745:    150,  # Wallis and Futuna (non-FIFA, was 800)
}


def _patch_team_rep_in_place(traw, new_rep):
    r = io.Reader(traw)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    b0 = r.p
    old_rep = struct.unpack_from("<h", traw, b0 + 2)[0]
    if old_rep == new_rep:
        return traw, False
    buf = bytearray(traw)
    struct.pack_into("<h", buf, b0 + 2, new_rep)
    return bytes(buf), True


def _locate_nation_rep_off(srec):
    """Locate offset of NATION.reputation (first int16 of shared 22B block) in server_db NATION record."""
    r = io.Reader(srec)
    r.u8()  # record tag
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
        io._skip_kit(r, r.u8())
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
    return r.p


# =============================================================================
# 5. SYSTEMIC CLUB STATUS NORMALIZATION (srv25[0]: 1=Pro, 2=Semi-Pro, 3=Amateur)
# =============================================================================
# Explicit fully-professional division depth (1-based tier: 1=D1, 2=D2, 3=D3, 4=D4)
# and Semi-Pro tier depth for major football pyramids.
NATION_PRO_TIERS = {
    765: (4, 6),  # England: D1-D4 100% Pro, D5-D6 Semi-Pro/Pro
    776: (3, 4),  # Italy: Serie A/B/C 100% Pro, Serie D Semi-Pro, Eccellenza+ Amateur
    771: (3, 4),  # Germany: BL/2.BL/3.Liga 100% Pro, RL Semi-Pro(or Pro if rep>=2800), OL+ Amateur/Semi
    796: (2, 4),  # Spain: D1-D2 100% Pro, D3-D4 Semi-Pro/Pro, D5+ Amateur
    769: (2, 4),  # France: Ligue 1/2 100% Pro, National/N2 Semi-Pro/Pro, D5+ Amateur
    757: (2, 3),  # Belgium: Pro League + Challenger Pro League 100% Pro, D3 Semi-Pro, D4+ Amateur
    784: (2, 3),  # Netherlands: Eredivisie + Eerste Divisie 100% Pro, Tweede Divisie Semi-Pro, D4+ Amateur
    788: (2, 4),  # Portugal: Liga Portugal + Liga 2 100% Pro, Liga 3/CdP Semi-Pro/Pro, D5+ Amateur
    800: (2, 3),  # Ukraine: UPL + Persha Liha 100% Pro, Druha Liha Pro/Semi, D4/Lower Amateur
    791: (2, 3),  # Russia: RPL + FNL 100% Pro, FNL2 Semi-Pro/Pro
    799: (2, 3),  # Turkey: Super Lig + 1. Lig 100% Pro
    793: (2, 4),  # Scotland: Prem + Champ 100% Pro, L1/L2 Semi-Pro/Pro
    755: (2, 3),  # Austria: BL + 2. Liga 100% Pro, RL Semi-Pro
    798: (2, 3),  # Switzerland: SL + CL 100% Pro
    787: (2, 3),  # Poland: Ekstraklasa + I Liga 100% Pro
    772: (2, 3),  # Greece: SL1 + SL2 100% Pro
    763: (2, 3),  # Czechia: D1-D2 Pro
    764: (2, 3),  # Denmark: D1-D2 Pro
    797: (2, 3),  # Sweden: Allsvenskan + Superettan Pro
    786: (2, 3),  # Norway: Eliteserien + OBOS Pro
    761: (1, 2),  # Croatia: HNL Pro, D2 Semi/Pro
    790: (2, 3),  # Romania: D1-D2 Pro
    773: (2, 3),  # Hungary: D1-D2 Pro
    802: (2, 3),  # Serbia: D1-D2 Pro
    1651: (3, 4), # Brazil: Serie A/B/C Pro
    1649: (2, 3), # Argentina: Primera + Nacional Pro
    379: (2, 3),  # Mexico: Liga MX + Expansion Pro
    390: (2, 3),  # USA: MLS + USL Champ Pro
    116: (3, 4),  # Japan: J1/J2/J3 Pro
    135: (2, 3),  # South Korea: K1/K2 Pro
    133: (2, 3),  # Saudi Arabia: SPL + Yelo Pro
    110: (2, 3),  # China: CSL + League One Pro
    1435: (1, 2), # Australia: A-League Pro
}


def compute_normalized_club_status(nat_uid, nat_rep, div_lvl_1based, club_rep, old_status, is_bteam_parent=False):
    """
    Compute realistic FM 2006 club status (1=Pro, 2=Semi-Pro, 3=Amateur) by nation tier & reputation.
    Eliminates the 12,246 Pro-template clones while guaranteeing top pro divisions stay 100% Pro.
    """
    if nat_uid in NATION_PRO_TIERS:
        pro_max, semi_max = NATION_PRO_TIERS[nat_uid]
        if 1 <= div_lvl_1based <= pro_max:
            return 1  # Strictly Professional
        if div_lvl_1based == pro_max + 1:
            # Transition tier (e.g., Serie D, Regionalliga, Primera Fed, National, Tweede Divisie, Druha Liha)
            if nat_uid == 776:  # Italy Serie D -> Semi-Pro (fallen giants rep>=3800 stay Pro)
                return 1 if club_rep >= 3800 else 2
            if nat_uid == 771:  # Germany Regionalliga -> Pro if rep>=2800, else Semi-Pro
                return 1 if club_rep >= 2800 else 2
            if nat_uid == 784:  # Netherlands Tweede Divisie -> Semi-Pro
                return 2
            if nat_uid == 757:  # Belgium National 1 -> Semi-Pro
                return 2
            if nat_uid == 800:  # Ukraine Druha Liha -> Pro if rep>=1800 else Semi-Pro
                return 1 if club_rep >= 1800 else 2
            if nat_uid == 765:  # England National League -> Pro if rep>=2200 else Semi-Pro
                return 1 if club_rep >= 2200 else 2
            return 1 if club_rep >= 2500 else 2
        if pro_max + 1 < div_lvl_1based <= semi_max:
            return 2 if club_rep >= 900 else 3
        # Deep regional tiers (D5+ Italy Eccellenza, D5+ Germany Oberliga/Verbandsliga, Ukraine D4/Lower, NoDiv)
        if nat_uid == 771 and div_lvl_1based == 5:  # Germany Oberliga
            return 2 if club_rep >= 1400 else 3
        if nat_uid == 776 and div_lvl_1based == 5:  # Italy Eccellenza
            return 2 if club_rep >= 1500 else 3
        if div_lvl_1based == 0:  # NoDiv / unattached regional / inactive clubs
            if club_rep >= 5000:
                return 1
            if club_rep >= 2200:
                return 2
            return 3
        return 2 if club_rep >= 1800 else 3

    # Generic worldwide nations (calibrated by nation_rep + division level + club_rep)
    if div_lvl_1based == 1:
        if nat_rep >= 3400 or club_rep >= 2400:
            return 1
        if nat_rep >= 1400 or club_rep >= 1000:
            return 2
        return 3
    if div_lvl_1based == 2:
        if nat_rep >= 5000 and club_rep >= 2200:
            return 1
        if club_rep >= 1000 or nat_rep >= 2500:
            return 2
        return 3
    if div_lvl_1based == 3:
        if club_rep >= 2800:
            return 1
        if club_rep >= 1100:
            return 2
        return 3
    if div_lvl_1based == 0:
        if club_rep >= 5000:
            return 1
        if club_rep >= 2200:
            return 2
        return 3
    # D4+ worldwide
    if club_rep >= 3400:
        return 1
    if club_rep >= 1600:
        return 2
    return 3


# =============================================================================
# MAIN PER-DB PIPELINE
# =============================================================================
def patch_one_modern_db(label, db_dir, mod29_links, fm24_job_map, extra_uid_job_map=None, dry_run=False):
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    lang_path = os.path.join(db_dir, "lang_db.dat")
    ppl_path = os.path.join(db_dir, "people_db.dat")

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()
    lang_raw = open(lang_path, "rb").read()

    rs = io.Reader(srv_raw, 9); io._skip_db_header(rs, True); s_hdr = srv_raw[:rs.p]
    rc = io.Reader(cli_raw, 9); io._skip_db_header(rc, False); c_hdr = cli_raw[:rc.p]
    s_tbls = {nm: list(io._read_table_raw(rs, fn, True)) for nm, fn in io.SHARED_SPEC}
    c_tbls = {nm: list(io._read_table_raw(rc, fn, False)) for nm, fn in io.SHARED_SPEC}
    s_team = list(io._read_table_raw(rs, io._skip_team_base, True, poly=True))
    s_tail = srv_raw[rs.p:]
    c_tail = cli_raw[rc.p:]

    nat_r2u = {r: u for r, u, _ in s_tbls["nation"]}
    nat_u2r = {u: r for r, u, _ in s_tbls["nation"]}
    club_u2r = {u: r for r, u, _ in s_tbls["club"]}
    # COMP raw[16] is 0-based (0=D1, 1=D2, 2=D3, ..., 100/255=Lower/NoDiv); convert to 1-based!
    comp_r2lvl = {r: (0 if raw[16] >= 100 else raw[16] + 1) for r, u, raw in s_tbls["comp"]}
    ukr_nat_rid = nat_u2r[UKR_NAT_UID]

    # Strict Ukraine-only UID sets
    ukr_city_rids = {r for r, u, raw in s_tbls["city"] if struct.unpack_from("<i", raw, 11)[0] == ukr_nat_rid}
    ukr_city_uids = {u for r, u, raw in s_tbls["city"] if r in ukr_city_rids}
    ukr_stad_uids = {u for r, u, raw in s_tbls["stadium"] if struct.unpack_from("<i", raw, 33)[0] in ukr_city_rids}
    ukr_club_uids = {u for r, u, raw in s_tbls["club"] if struct.unpack_from("<i", raw, 1)[0] == ukr_nat_rid}
    ukr_comp_uids = {u for r, u, raw in s_tbls["comp"] if struct.unpack_from("<i", raw, 21)[0] == ukr_nat_rid}

    # --- STEP 1: UKRAINE-ONLY LATINIZATION IN lang_db.dat + embedded city/club strings ---
    lr = io.Reader(lang_raw, 9)
    n_langs = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(n_langs)]
    blocks = []
    lang_changes = Counter()
    ukr_club_new_names = {}  # uid -> (ln, sn) from English block 0
    ukr_city_new_names = {}  # uid -> nm from English block 0

    for idx_l, (lid, rel_off) in enumerate(toc):
        blk, _ = io.parse_fm06_lang_block(lang_raw, rel_off + 9)
        for row in blk["club"]:
            uid = row[0]
            if uid not in ukr_club_uids:
                continue
            ol = row[1][0] if isinstance(row[1], tuple) else row[1]
            osn = row[3][0] if isinstance(row[3], tuple) else row[3]
            nl = ol if _has_cyrillic(ol) else _apply_rules(ol, UKR_CLUB_RULES)
            nsn = osn if _has_cyrillic(osn) else _apply_rules(osn, UKR_CLUB_RULES)
            if nl != ol or nsn != osn:
                row[1] = (nl, row[1][1]) if isinstance(row[1], tuple) else nl
                row[3] = (nsn, row[3][1]) if isinstance(row[3], tuple) else nsn
                lang_changes["club"] += 1
            if idx_l == 0 and (nl != ol or nsn != osn):
                ukr_club_new_names[uid] = (nl, nsn)

        for row in blk["city"]:
            uid = row[0]
            if uid not in ukr_city_uids:
                continue
            onm = row[1][0] if isinstance(row[1], tuple) else row[1]
            nnm = onm if _has_cyrillic(onm) else _apply_rules(onm, UKR_CITY_RULES)
            if nnm != onm:
                row[1] = (nnm, row[1][1]) if isinstance(row[1], tuple) else nnm
                lang_changes["city"] += 1
            if idx_l == 0 and nnm != onm:
                ukr_city_new_names[uid] = nnm

        for row in blk["stadium"]:
            uid = row[0]
            if uid not in ukr_stad_uids:
                continue
            onm = row[1][0] if isinstance(row[1], tuple) else row[1]
            nnm = onm if _has_cyrillic(onm) else _apply_rules(onm, UKR_STAD_RULES)
            if nnm != onm:
                row[1] = (nnm, row[1][1]) if isinstance(row[1], tuple) else nnm
                lang_changes["stadium"] += 1

        for row in blk["comp"]:
            uid = row[0]
            if uid not in ukr_comp_uids or uid not in UKR_COMP_OVERRIDES:
                continue
            ol = row[1][0] if isinstance(row[1], tuple) else row[1]
            osn = row[3][0] if isinstance(row[3], tuple) else row[3]
            if _has_cyrillic(ol):
                continue
            want_l, want_s = UKR_COMP_OVERRIDES[uid]
            if ol != want_l or osn != want_s:
                row[1] = (want_l, 0) if isinstance(row[1], tuple) else want_l
                row[3] = (want_s, 0) if isinstance(row[3], tuple) else want_s
                lang_changes["comp"] += 1

        blocks.append((lid, blk))

    # Extract English club display names (post-Ukrainian polish!) for Step 2 B-team linking
    blk0 = blocks[0][1]
    club_long_en = {r[0]: (r[1][0] if isinstance(r[1], tuple) else r[1]) for r in blk0["club"]}
    club_short_en = {r[0]: (r[3][0] if isinstance(r[3], tuple) else r[3]) for r in blk0["club"]}

    # Sync embedded city & club strings in server_db.dat & client_db.dat for modified Ukrainian entries
    emb_city_chg = 0
    for i, (rid, uid, raw) in enumerate(s_tbls["city"]):
        if uid in ukr_city_new_names:
            nr, ch = _rewrite_city_embedded_name(raw, ukr_city_new_names[uid])
            if ch:
                s_tbls["city"][i] = (rid, uid, nr)
                emb_city_chg += 1
            nrc, chc = _rewrite_city_embedded_name(c_tbls["city"][i][2], ukr_city_new_names[uid])
            if chc:
                c_tbls["city"][i] = (rid, uid, nrc)

    emb_club_chg = 0
    for i, (rid, uid, raw) in enumerate(s_tbls["club"]):
        if uid in ukr_club_new_names:
            nln, nsn = ukr_club_new_names[uid]
            nr, ch = _rewrite_club_embedded_names(raw, True, nln, nsn)
            if ch:
                s_tbls["club"][i] = (rid, uid, nr)
                emb_club_chg += 1
            nrc, chc = _rewrite_club_embedded_names(c_tbls["club"][i][2], False, nln, nsn)
            if chc:
                c_tbls["club"][i] = (rid, uid, nrc)

    # --- STEP 2: CONVERT ALL SAFE MOD29 B-TEAMS TO NATIVE MULTI-TEAM B-TEAMS ---
    s_clubs = s_tbls["club"]
    c_clubs = c_tbls["club"]
    bteam_linked = 0
    bteam_already = 0
    bteam_skipped = 0
    club_remap = {}

    for b_uid, p_uid, nat_uid, _min_lvl in mod29_links:
        b_cr = club_u2r.get(b_uid, -1)
        p_cr = club_u2r.get(p_uid, -1)
        if b_cr < 0 or p_cr < 0 or b_cr == p_cr:
            bteam_skipped += 1
            continue
        p_nat = struct.unpack_from("<i", s_clubs[p_cr][2], 1)[0]
        if p_nat < 0:
            bteam_skipped += 1
            continue
        _, _, b_teams = fbt._locate_club_teams_span(s_clubs[b_cr][2])
        _, _, p_teams = fbt._locate_club_teams_span(s_clubs[p_cr][2])
        if len(b_teams) == 0:
            if any(s_team[tr][1] == b_uid for tr in p_teams):
                club_remap[b_cr] = p_cr
                bteam_already += 1
            else:
                bteam_skipped += 1
            continue
        if len(b_teams) != 1 or len(p_teams) == 0 or len(p_teams) >= 5:
            bteam_skipped += 1
            continue
        b_tr = b_teams[0]
        if b_tr in p_teams:
            bteam_skipped += 1
            continue
        if io.extract_fm06_team_type(s_team[p_teams[0]][2]) != 0:
            bteam_skipped += 1
            continue
        existing_tts = {io.extract_fm06_team_type(s_team[t][2]) for t in p_teams}
        b_ln = club_long_en.get(b_uid, "").strip()
        b_sn = club_short_en.get(b_uid, "").strip() or b_ln
        if not b_ln:
            bteam_skipped += 1
            continue
        ttype = choose_native_ttype(b_ln, nat_uid, existing_tts)
        if ttype is None:
            bteam_skipped += 1
            continue

        # Apply native 0-RID/0-UID-drift link
        new_p_teams = list(p_teams) + [b_tr]
        s_clubs[p_cr] = (p_cr, p_uid, fbt._rewrite_club_record(s_clubs[p_cr][2], new_team_rids=new_p_teams))
        s_clubs[b_cr] = (b_cr, b_uid, fbt._rewrite_club_record(s_clubs[b_cr][2], new_nat_rid=-1, new_team_rids=[]))
        cb = bytearray(c_clubs[b_cr][2])
        struct.pack_into("<i", cb, 1, -1)
        c_clubs[b_cr] = (b_cr, b_uid, bytes(cb))
        s_team[b_tr] = (b_tr, s_team[b_tr][1], fbt._rewrite_team_as_bteam(s_team[b_tr][2], p_cr, ttype, b_ln, b_sn))
        club_remap[b_cr] = p_cr
        bteam_linked += 1

    # Patch people_db.dat contracts/a8_club for all newly & previously linked shell clubs
    a8_p, c_p = fbt.patch_people_db(ppl_path, club_remap, dry_run=dry_run)

    # --- STEP 3: GLOBAL DoF / NON-COACHING STAFF ROLE FIX ---
    staff_moved_cnt, role_counts, moved_staff, moved_uid_map = patch_people_staff_roles(
        ppl_path, fm24_job_map, extra_uid_job_map=extra_uid_job_map, dry_run=dry_run
    )
    # Sync server_db.dat TEAM.coaches[] removal, TEAM.physios[] addition & CLUB.directors[] / CLUB.scouts[] addition
    team_rem_coaches = {}
    team_add_physios = {}
    club_add_dirs = {}
    club_add_scouts = {}
    team_owner_cache = {}
    for tr, tu, raw in s_team:
        ttag, _, _, _, _, _, owner_r = io.extract_fm06_team_fields(raw)
        if ttag == 10:
            team_owner_cache[tr] = owner_r

    for prid, cl_tr, new_job in moved_staff:
        if 0 <= cl_tr < len(s_team):
            team_rem_coaches.setdefault(cl_tr, set()).add(prid)
            if new_job == FM06_JOB_PHYSIO:
                team_add_physios.setdefault(cl_tr, []).append(prid)
            cr = team_owner_cache.get(cl_tr, -1)
            if 0 <= cr < len(s_clubs):
                if new_job in (FM06_JOB_CHAIRMAN, FM06_JOB_DIRECTOR, FM06_JOB_MAN_DIR, FM06_JOB_DOF):
                    club_add_dirs.setdefault(cr, []).append(prid)
                elif new_job == FM06_JOB_SCOUT:
                    club_add_scouts.setdefault(cr, []).append(prid)

    team_coaches_cleaned = 0
    for tr in sorted(set(team_rem_coaches.keys()) | set(team_add_physios.keys())):
        nr, ch = _update_team_staff_arrays(s_team[tr][2], team_rem_coaches.get(tr), team_add_physios.get(tr))
        if ch:
            s_team[tr] = (s_team[tr][0], s_team[tr][1], nr)
            team_coaches_cleaned += 1

    # --- STEP 4: SYSTEMIC FIFA-CALIBRATED NATIONAL TEAM REPUTATIONS ---
    # Update TEAM_NAT.reputation AND keep NATION.reputation in BOTH server_db.dat & client_db.dat
    # 100% synchronized (FM 2006 Editor and NATION loader read NATION.reputation!).
    nt_reps_changed = 0
    nat_uid_to_rep = {}
    for tr, tu, raw in s_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = io.extract_fm06_team_fields(raw)
        ttype = io.extract_fm06_team_type(raw)
        if ttag == 11 and ttype == 0:
            nu = nat_r2u.get(owner_r, -1)
            if nu in FIFA_TAIL_REP_OVERRIDES:
                want_rep = FIFA_TAIL_REP_OVERRIDES[nu]
                nr, ch = _patch_team_rep_in_place(raw, want_rep)
                if ch:
                    s_team[tr] = (tr, tu, nr)
                    nt_reps_changed += 1
                nat_uid_to_rep[nu] = want_rep
            elif nu > 0:
                nat_uid_to_rep[nu] = rep

    nation_rep_synced = 0
    s_nats = s_tbls["nation"]
    c_nats = c_tbls["nation"]
    for i, (nrid, nuid, srec) in enumerate(s_nats):
        crec = c_nats[i][2]
        off = _locate_nation_rep_off(srec)
        assert srec[off:off + 22] == crec[1:23], (
            f"NATION shared 22B parity failed for rid={nrid} uid={nuid}"
        )
        target_rep = nat_uid_to_rep.get(nuid)
        if target_rep is None:
            continue
        cur_rep = struct.unpack_from("<h", srec, off)[0]
        if cur_rep != target_rep:
            sb = bytearray(srec)
            cb = bytearray(crec)
            struct.pack_into("<h", sb, off, target_rep)
            struct.pack_into("<h", cb, 1, target_rep)
            assert bytes(sb[off:off + 22]) == bytes(cb[1:23])
            s_nats[i] = (nrid, nuid, bytes(sb))
            c_nats[i] = (nrid, nuid, bytes(cb))
            nation_rep_synced += 1

    # --- STEP 5: SYSTEMIC CLUB STATUS NORMALIZATION (srv25[0]) ---
    # Map each club_rid -> first team (div_lvl_1based, club_rep)
    club_div_rep = {}
    for tr, tu, raw in s_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = io.extract_fm06_team_fields(raw)
        ttype = io.extract_fm06_team_type(raw)
        if ttag == 10 and ttype == 0 and 0 <= owner_r < len(s_clubs):
            lvl = comp_r2lvl.get(div_r, 0) if div_r >= 0 else 0
            club_div_rep[owner_r] = (lvl, rep)

    status_before = Counter()
    status_after = Counter()
    status_changed = 0
    board_synced = 0
    for i, (cr, cu, raw) in enumerate(s_clubs):
        nat_r = struct.unpack_from("<i", raw, 1)[0]
        r_tmp = io.Reader(raw)
        r_tmp.u8(); r_tmp.i32(); r_tmp.u8(); r_tmp.string(); r_tmp.u8(); r_tmp.string(); r_tmp.raw(8)
        srv25 = r_tmp.raw(25)
        old_st = srv25[0]
        is_ext = (srv25[14] & 0x20) != 0
        new_st = None
        if nat_r >= 0 and not is_ext:
            status_before[old_st] += 1
            nu = nat_r2u.get(nat_r, -1)
            nrep = nat_uid_to_rep.get(nu, 2000)
            lvl, crep = club_div_rep.get(cr, (0, 500))
            calc_st = compute_normalized_club_status(nu, nrep, lvl, crep, old_st)
            status_after[calc_st] += 1
            if calc_st != old_st:
                new_st = calc_st
                status_changed += 1
        ad = club_add_dirs.get(cr)
        asc = club_add_scouts.get(cr)
        if new_st is not None or ad or asc:
            nr, ch = _update_club_board_and_status(raw, add_dirs=ad, add_scouts=asc, new_status=new_st)
            if ch:
                s_clubs[i] = (cr, cu, nr)
                if ad or asc:
                    board_synced += 1

    # --- REASSEMBLE & FULL ROUND-TRIP VERIFY ---
    s_out = bytearray(s_hdr)
    for nm, _ in io.SHARED_SPEC:
        fbt._write_table_raw(s_out, s_tbls[nm])
    fbt._write_table_raw(s_out, s_team)
    s_out.extend(s_tail)

    c_out = bytearray(c_hdr)
    for nm, _ in io.SHARED_SPEC:
        fbt._write_table_raw(c_out, c_tbls[nm])
    c_out.extend(c_tail)

    # Full round-trip parse verify on server_db & client_db!
    rs2 = io.Reader(bytes(s_out), 9); io._skip_db_header(rs2, True)
    for nm, fn in io.SHARED_SPEC:
        t2 = io._read_table_raw(rs2, fn, True)
        assert len(t2) == len(s_tbls[nm]), f"server_db table {nm} len mismatch"
    tm2 = io._read_table_raw(rs2, io._skip_team_base, True, poly=True)
    assert len(tm2) == len(s_team), "server_db team len mismatch"
    assert bytes(s_out[rs2.p:]) == s_tail, "server_db tail drift"

    rc2 = io.Reader(bytes(c_out), 9); io._skip_db_header(rc2, False)
    for nm, fn in io.SHARED_SPEC:
        t2 = io._read_table_raw(rc2, fn, False)
        assert len(t2) == len(c_tbls[nm]), f"client_db table {nm} len mismatch"
    assert bytes(c_out[rc2.p:]) == c_tail, "client_db tail drift"

    # Rebuild lang_db.dat if modified
    lang_out = None
    if sum(lang_changes.values()) > 0:
        body_parts = []
        new_toc = []
        toc_size = 1 + 8 * n_langs
        cur_rel = toc_size
        for lid, blk in blocks:
            b = io.write_fm06_lang_block(blk)
            new_toc.append((lid, cur_rel))
            body_parts.append(b)
            cur_rel += len(b)
        l_buf = bytearray(lang_raw[:9])
        l_buf.append(n_langs)
        for lid, rel_off in new_toc:
            l_buf.extend(struct.pack("<ii", lid, rel_off))
        for b in body_parts:
            l_buf.extend(b)
        lang_out = bytes(l_buf)
        # Round-trip verify English block 0
        lr2 = io.Reader(lang_out, 9); assert lr2.u8() == n_langs
        t2_0 = (lr2.i32(), lr2.i32())
        b2_0, _ = io.parse_fm06_lang_block(lang_out, t2_0[1] + 9)
        assert len(b2_0["club"]) == len(blk0["club"])

    if not dry_run:
        for path, data in ((srv_path, s_out), (cli_path, c_out)):
            tmp = path + ".tmp"
            with open(tmp, "wb") as f:
                f.write(data)
            os.replace(tmp, path)
        if lang_out is not None:
            tmp = lang_path + ".tmp"
            with open(tmp, "wb") as f:
                f.write(lang_out)
            os.replace(tmp, lang_path)

    print(
        f"[{label}]\n"
        f"  Item 2 B-Teams  : linked={bteam_linked} already_ok={bteam_already} skipped={bteam_skipped} "
        f"| ppl_contracts={c_p} ppl_a8={a8_p}\n"
        f"  Item 3 UKR Latin: lang_db={dict(lang_changes)} emb_cities={emb_city_chg} emb_clubs={emb_club_chg}\n"
        f"  Item 4 DoF Roles: moved={staff_moved_cnt} roles={dict(role_counts)} "
        f"teams_cleaned={team_coaches_cleaned} clubs_board_synced={board_synced}\n"
        f"  Item 5 NT Reps  : team_updated={nt_reps_changed} nation_srv_cli_synced={nation_rep_synced} nations\n"
        f"  Item 6 Club Stat: changed={status_changed} | before={dict(sorted(status_before.items()))} "
        f"-> after={dict(sorted(status_after.items()))} (dry_run={dry_run})"
    )
    return moved_uid_map


def main():
    ap = argparse.ArgumentParser(description="Apply v0.7.5.5 systemic DB polish to 2024_25 and 2026_27 ONLY.")
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"))
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"))
    ap.add_argument("--fm24-dir", default=os.path.expanduser("~/Documents/fm/2024/db/2430/2430_fm"))
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    mod29_links = load_mod29_bteam_links()
    fm24_job_map = load_fm24_job_map(args.fm24_dir)
    print(f"Loaded {len(mod29_links)} Mod29 B-team links & {len(fm24_job_map):,} FM24 staff jobs (READ-ONLY).")

    dl_24 = os.path.join(args.downloads, "data", "db")
    dl_26 = os.path.join(args.downloads, "data", "db_profiles", "2026_27")
    mu_24 = os.path.join(args.music, "data", "db")
    mu_26 = os.path.join(args.music, "data", "db_profiles", "2026_27")

    moved_24 = patch_one_modern_db("2024_25_dl", dl_24, mod29_links, fm24_job_map, dry_run=args.dry_run)
    patch_one_modern_db("2026_27_dl", dl_26, mod29_links, fm24_job_map, extra_uid_job_map=moved_24, dry_run=args.dry_run)

    # Sync exact byte-identical copies of 2024_25 and 2026_27 into Music (retro eras untouched!)
    if not args.dry_run:
        for src_dir, dst_dir, tag in ((dl_24, mu_24, "2024_25"), (dl_26, mu_26, "2026_27")):
            if os.path.isdir(dst_dir):
                for fn in ("server_db.dat", "client_db.dat", "lang_db.dat", "people_db.dat"):
                    shutil.copy2(os.path.join(src_dir, fn), os.path.join(dst_dir, fn))
                print(f"  [SYNC] Copied byte-identical {tag} (.dat x4) Downloads -> Music")
    print("DONE.")


if __name__ == "__main__":
    main()
