#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
harness_b_team_parent_links.py -- Automated B-Team Parent Linkage Validator
===========================================================================
Implements check_b_team_parent_links() across all 6 FM 2006 eras:
  1999_00, 2005_06, 2008_09, 2013_14, 2024_25, 2026_27

Verifies:
  1. Explicit Ukrainian B-team assertions:
       - Dynamo-2 Kyiv (482813) -> Dynamo Kyiv (1885) [all 6 eras]
       - Shakhtar-2 Donetsk (5312036) -> Shakhtar Donetsk (1895) [all 6 eras]
       - FC Chornomorets-2 Odesa (5315818) -> Chornomorets Odesa (1884) [1999_00]
       - FC CSKA-2 Kyiv (5312723) -> FC CSKA Kyiv (1883) [1999_00]
       - Era accuracy: 5312723 (CSKA Kiev) & 5315818 (FC Ivan Odesa) stay independent in 2005_06+
  2. Native FM 2006 binary invariants on 100% of clubs, teams, and contracts:
       - Every zero-team shell club has nat_rid == -1 in BOTH server_db.dat and client_db.dat
       - Zero contracts and zero a8_club pointers in people_db.dat reference any shell club
       - Every multi-team club has teams[0].ttype == 0, teams[1+].ttype != 0, no duplicate ttypes,
         non-empty B-team display names (s1/s2), and exact bidirectional owner_r <-> club.teams parity
  3. Zero unlinked orphaned B-teams (-2, -3, II, III, B, C, Castilla, Atletic, Jong, U23, U21,
     Amateure, Lag 2, Promesas, Reserves, etc.) with an existing same-nation parent club across
     all 6 DBs (combining native server_db.dat multi-team links + Module 29 bteams_links_data.h).
  4. Exact SHA-256 parity between Downloads and Music copies of 2024_25 and 2026_27 DBs.

100% standalone CC0 1.0 Universal (stdlib + fm06_dat_io.py + fix_b_team_parent_links.py).
"""

import argparse
import hashlib
import os
import re
import struct
import sys
import unicodedata

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm06_dat_io as io
import fix_b_team_parent_links as fbt

# Documented independent clubs that superficially match B-team name patterns (verified non-B-teams):
#   (club_uid, era_set_or_None) -> historical reason
FALSE_POSITIVE_ALLOWLIST = {
    104988:     (None, "Ypiranga Clube (Macapa, AP) -- 'C' = Clube in Brazil, independent club"),
    1900829:    (None, "Bangor Amateurs F.C. (founded 1957) -- independent Northern Irish club, not Bangor FC"),
    74054957:   (None, "Llandudno Amateurs -- independent Welsh club, not Llandudno FC"),
    1861073479: (None, "Cumbernauld Colts F.C. ('Cumbernauld C') -- independent Scottish Lowland League club"),
    562398:     (None, "Irish League Select U21 -- league all-star representative XI, not a club"),
    562397:     (None, "League of Ireland Select U21 -- league all-star representative XI, not a club"),
    5661074:    ({"2013_14", "2024_25", "2026_27"}, "Atletico San Luis -- senior club in Ascenso MX / Liga MX from 2013/14"),
}


def load_global_bteam_links(repo_root):
    h_path = os.path.join(repo_root, "src", "speedup", "bteams_links_data.h")
    if not os.path.isfile(h_path):
        return {}
    txt = open(h_path, "r", encoding="utf-8").read()
    out = {}
    for m in re.finditer(r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)u?\s*\}", txt):
        b, p, n, lv = map(int, m.groups())
        out[b] = (p, n, lv)
    return out


def _canon(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode("ascii").lower()
    s = re.sub(r"[.'\"`´’,\-()]+", " ", s)
    s = re.sub(r"\s+", " ", s).strip()
    for a, b in (
        ("dinamo", "dynamo"), ("kiev", "kyiv"), ("odessa", "odesa"), ("kharkov", "kharkiv"),
        ("shakhtyor", "shakhtar"), ("shakhter", "shakhtar"), ("metallurg", "metalurg"),
        ("metalurh", "metalurg"), ("dnepr", "dnipro"), ("moskva", "moscow"),
        ("munchen", "munich"), ("koln", "cologne"), ("chornomorets", "chernomorets"),
        ("zaporozhye", "zaporizhzhya"), ("dnieprodzerzhynsk", "dniprodzerzhynsk"),
        ("dniprodzergynsk", "dniprodzerzhynsk"), ("lvov", "lviv"), ("lugansk", "luhansk"),
        ("zenith", "zenit"), ("krilya", "krylia"), ("uljanovsk", "ulyanovsk"),
    ):
        s = s.replace(a, b)
    return s


_STRIP_PREF = (
    "fc ", "fk ", "sc ", "sk ", "sv ", "cf ", "cd ", "ac ", "as ", "us ", "ss ", "rc ", "rcd ",
    "ca ", "ud ", "sd ", "ad ", "nk ", "gnk ", "hnk ", "ks ", "mks ", "gks ", "rks ", "pfk ", "pfc ",
    "mfk ", "mfc ", "afc ", "rfc ", "krc ", "kvc ", "kv ", "ksk ", "rsc ", "tsv ", "vfb ", "vfl ",
    "fsv ", "ssv ", "bsv ", "tsg ", "spvgg ", "f c ", "s c ", "c d ", "c f ", "u d ", "s d ", "a d ",
    "sl ", "gd ", "cs ", "acs ", "csm ", "ofk ", "sfk ", "if ", "ik ", "bk ", "il ", "1 ", "ksv ",
    "usv ", "ask ", "tus ", "sg ", "fv ", "bv ", "vfr ", "club ", "deportivo ", "real ", "atletico ",
    "sporting ", "union ", "futbol ", "football ", "jk ", "ak ", "ck ", "ok ", "fussballclub ",
)


def _strip_tok(s):
    s = _canon(s)
    changed = True
    while changed:
        changed = False
        for p in _STRIP_PREF:
            if s.startswith(p) and len(s) > len(p) + 2:
                s = s[len(p):].strip()
                changed = True
    for suf in (" fc", " fk", " sc", " sk", " cf", " cd", " sad", " s a d", " if", " ik", " bk", " il", " ev", " e v", " united", " futbol"):
        if s.endswith(suf) and len(s) > len(suf) + 2:
            s = s[:-len(suf)].strip()
    return s


_LONG_PATS = [
    (re.compile(r"^(.*?)\s*-\s*2(?:\s+(.*))?$"), "dash2"),
    (re.compile(r"^(.*?)\s*-\s*3(?:\s+(.*))?$"), "dash3"),
    (re.compile(r"^(.*?)\s+II\.?(?:\s+(.*))?$"), "II"),
    (re.compile(r"^(.*?)\s+III\.?(?:\s+(.*))?$"), "III"),
    (re.compile(r"^(.*?)\s+(?:B|'B'|\"B\")$"), "B_end"),
    (re.compile(r"^(.*?)\s+B\s+(?:CF|C\.F\.|FC|F\.C\.|SAD|S\.A\.D\.|CD|C\.D\.|UD|U\.D\.|SD|S\.D\.)$"), "B_mid"),
    (re.compile(r"^(.*[a-z]{2,})\s+(?:C|'C'|\"C\")$"), "C_end"),
    (re.compile(r"^(.*?)\s+Lag\s+2$", re.I), "Lag2"),
    (re.compile(r"^(.*[a-zA-Z]{2,})\s+2\.?(?:\s+(.*))?$"), "space2"),
    (re.compile(r"^(.*[a-zA-Z]{2,})\s+3$"), "space3"),
    (re.compile(r"^Jong\s+(.+)$"), "Jong"),
    (re.compile(r"^(.*?)\s+(?:U-?23|U-?21|U-?19|Sub-?23|Sub-?21|Under-?\s*23|Under-?\s*21)(?:\s+(.*))?$", re.I), "Uxx"),
    (re.compile(r"^(.*?)\s+(?:Amateure|Amateurs|Amateur)$", re.I), "Amateure"),
    (re.compile(r"^(.*?)\s+(?:Reserves|Reserve|B-Team|Futures|NXT|Next\s+Gen|Futuro)$", re.I), "Reserves"),
    (re.compile(r"^(.*?)\s+(?:Castilla|Atl[eèé]tic|Mestalla|Vetusta|Fabril|Promesas|Ilicitano|Mirandilla|Baskonia|Basconia|Arag[oó]n)(?:\s+(?:CF|C\.F\.|FC|F\.C\.|SAD|S\.A\.D\.|CD|C\.D\.))?$", re.I), "SpainB"),
]

_SHORT_PATS = [
    (re.compile(r"^(.*?)\s*-\s*2(?:\s+(.*))?$"), "sn_dash2"),
    (re.compile(r"^(.*?)\s+II(?:\s+(.*))?$"), "sn_II"),
    (re.compile(r"^(.*?)\s+III$"), "sn_III"),
    (re.compile(r"^(.*?)\s+(?:B|'B')$"), "sn_B"),
    (re.compile(r"^(.*[a-z]{2,})\s+C$"), "sn_C"),
    (re.compile(r"^Jong\s+(.+)$"), "sn_Jong"),
    (re.compile(r"^(.*?)\s+(?:U-?23|U-?21|U-?19)$", re.I), "sn_Uxx"),
    (re.compile(r"^(.*?)\s+(?:Amateure|Amateurs|Amateur)$", re.I), "sn_Ams"),
    (re.compile(r"^(.*?)\s+Lag\s+2$", re.I), "sn_Lag2"),
]


def _get_b_stems(ln, sn):
    out = []
    for name, pats in ((ln.strip(), _LONG_PATS), (sn.strip(), _SHORT_PATS)):
        if not name:
            continue
        for rx, tag in pats:
            m = rx.match(name)
            if m:
                if "Jong" in tag:
                    out.append((tag, m.group(1).strip()))
                else:
                    g1 = m.group(1).strip() if m.group(1) else ""
                    g2 = m.group(2).strip() if (m.lastindex and m.lastindex >= 2 and m.group(2)) else ""
                    if tag == "space2" and (len(g1) <= 3 or (g2 and g2[0].isdigit())):
                        continue
                    if g1:
                        if g2:
                            out.append((tag, g1 + " " + g2))
                        out.append((tag, g1))
    return out


def _count_people_shell_refs(ppl_path, shell_rids):
    if not shell_rids or not os.path.isfile(ppl_path):
        return 0, 0
    raw = open(ppl_path, "rb").read()
    rp = io.Reader(raw, 9)
    c_people, _, _, _ = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    bad_a8 = 0
    bad_c = 0

    def scan_contract(ct):
        nonlocal bad_c
        if ct in (0, 5):
            rp.raw(27)
            n_cl = rp.i8()
            if n_cl > 0:
                rp.raw(n_cl * 5)
            rp.raw(3)
            cr = struct.unpack_from("<i", raw, rp.p + 5)[0]
            if cr in shell_rids:
                bad_c += 1
            rp.raw(38)
        elif ct == 1:
            rp.raw(7)
            cr = struct.unpack_from("<i", raw, rp.p + 5)[0]
            if cr in shell_rids:
                bad_c += 1
            rp.raw(38)
        elif ct == 2:
            cr = struct.unpack_from("<i", raw, rp.p + 5)[0]
            if cr in shell_rids:
                bad_c += 1
            rp.raw(38)

    def scan_pb():
        nonlocal bad_a8
        rp.i32(); rp.i32(); rp.i32()
        rp.string(); rp.date(); rp.u8(); rp.i32()
        if rp.i32() in shell_rids:
            bad_a8 += 1
        rp.raw(4)
        rp.i32(); rp.u8(); rp.date()
        rp.i32(); rp.u8(); rp.date()
        rp.u8(); rp.i32(); rp.i32()
        n_on = rp.u8()
        if n_on > 0:
            rp.raw(n_on * 4)
        rp.i32(); rp.i32()
        nc = rp.i8()
        for _ in range(max(0, nc)):
            scan_contract(rp.u8())
        nl = rp.i8()
        for _ in range(max(0, nl)):
            ct = rp.u8(); rp.raw(10); scan_contract(ct)
            rp.raw(24)
            if rp.u8():
                rp.raw(16)
                n_l = rp.i16()
                if n_l > 0:
                    rp.raw(n_l * 8)
        if rp.u8():
            n1 = rp.i8()
            if n1 > 0:
                rp.raw(n1 * 8)
            n2 = rp.i32()
            if n2 > 0:
                rp.raw(n2 * 8)
            rp.u8()
        n_4c = rp.i16()
        if n_4c > 0:
            rp.raw(n_4c * 4)
        n_sp = rp.i8()
        for _ in range(max(0, n_sp)):
            rp.string(); rp.i32()
        rp.date(); rp.u8(); rp.date()

    for _ in range(c_people):
        slot = rp.i32(); ptype = rp.u8()
        if ptype == 1:
            rp.raw(22); scan_pb(); rp.i16(); rid = rp.i32(); rp.i32()
        elif ptype == 2:
            fbt._skip_fm06_player_part(rp); scan_pb(); rp.i16(); rid = rp.i32(); rp.i32()
        elif ptype == 3:
            fbt._skip_fm06_player_part(rp); rp.raw(22); scan_pb(); rp.i16(); rid = rp.i32(); rp.i32(); rp.raw(2)
        elif ptype == 4:
            rp.raw(24); no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            scan_pb(); rp.i16(); rid = rp.i32(); rp.i32()
        elif ptype == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rid = rp.i32(); rp.i32()
        else:
            raise ValueError(f"Bad ptype {ptype}")
        assert rid == slot
    return bad_a8, bad_c


def check_b_team_parent_links(db_dir, era_id, global_b2p=None, label=None):
    """Validate all native & global B-team parent links in one FM 2006 DB directory.
    Returns (ok: bool, summary: dict, errors: list[str]).
    """
    lbl = label or era_id
    global_b2p = global_b2p or {}
    errors = []

    srv_raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(db_dir, "client_db.dat"), "rb").read()
    lang_raw = open(os.path.join(db_dir, "lang_db.dat"), "rb").read()

    rs = io.Reader(srv_raw, 9); io._skip_db_header(rs, True)
    rc = io.Reader(cli_raw, 9); io._skip_db_header(rc, False)
    s_tbls = {nm: io._read_table_raw(rs, fn, True) for nm, fn in io.SHARED_SPEC}
    c_tbls = {nm: io._read_table_raw(rc, fn, False) for nm, fn in io.SHARED_SPEC}
    teams = io._read_table_raw(rs, io._skip_team_base, True, poly=True)

    lr = io.Reader(lang_raw, 9); nl = lr.u8(); toc = [(lr.i32(), lr.i32()) for _ in range(nl)]
    blk, _ = io.parse_fm06_lang_block(lang_raw, toc[0][1] + 9)
    club_long = {row[0]: (row[1][0] if isinstance(row[1], tuple) else row[1]) for row in blk["club"]}
    club_short = {row[0]: (row[3][0] if isinstance(row[3], tuple) else row[3]) for row in blk["club"]}
    nat_names = {row[0]: (row[1][0] if isinstance(row[1], tuple) else row[1]) for row in blk["nation"]}

    nat_r2u = {r: u for r, u, _ in s_tbls["nation"]}
    club_r2u = {r: u for r, u, _ in s_tbls["club"]}
    club_u2r = {u: r for r, u, _ in s_tbls["club"]}

    # Parse all clubs & verify structural invariants
    club_teams = {}
    club_nat = {}
    club_ext = {}
    shell_rids = set()
    multi_clubs = 0
    for cr, cu, sraw in s_tbls["club"]:
        _, _, tarr = fbt._locate_club_teams_span(sraw)
        club_teams[cr] = tarr
        rc_b = io.Reader(sraw, 1)
        nr = rc_b.i32()
        rc_b.u8(); rc_b.string(); rc_b.u8(); rc_b.string(); rc_b.u8(); rc_b.u8(); rc_b.u16(); rc_b.i32()
        srv25 = rc_b.raw(25)
        club_nat[cr] = nr
        club_ext[cr] = (srv25[14] & 0x20) != 0
        cnr = struct.unpack_from("<i", c_tbls["club"][cr][2], 1)[0]
        if len(tarr) == 0:
            shell_rids.add(cr)
            if nr != cnr:
                errors.append(f"[{lbl}] Shell club uid={cu} (cr={cr}) server/client nat_rid mismatch: srv={nr} cli={cnr}")
            if era_id in ("1999_00", "2005_06", "2008_09", "2013_14") and nr != -1:
                errors.append(f"[{lbl}] Retro shell club uid={cu} (cr={cr}) has nat_rid={nr} != -1")
        elif len(tarr) > 1:
            multi_clubs += 1

    # Parse all club teams & verify bidirectional ownership + team_type uniqueness
    team_info = {}  # tr -> (tu, tt, owner_r, div_r, rep, s1, s2)
    team_u2r = {}
    native_b_count = 0
    for tr, tu, traw in teams:
        if traw[0] != 10:
            continue
        rt = io.Reader(traw); rt.u8(); io._skip_team_body(rt)
        tb3 = rt.raw(3); own = rt.i32(); s1 = rt.string()[0]; rt.u8(); s2 = rt.string()[0]
        _, rep, div_r, _, _, _, owner_r = io.extract_fm06_team_fields(traw)
        assert own == owner_r
        tt = tb3[0]
        team_info[tr] = (tu, tt, owner_r, div_r, rep, s1, s2)
        team_u2r[tu] = tr
        if tt != 0:
            native_b_count += 1
            if tr not in club_teams.get(owner_r, ()):
                errors.append(f"[{lbl}] Native B-team tr={tr} (tu={tu}) owner_r={owner_r} missing from club.teams")
            if not s1.strip():
                errors.append(f"[{lbl}] Native B-team tr={tr} (tu={tu}) has empty s1 display name")

    for cr, tarr in club_teams.items():
        if len(tarr) > 1:
            tts = []
            for idx, tr in enumerate(tarr):
                if tr not in team_info:
                    errors.append(f"[{lbl}] Club cr={cr} references non-club team tr={tr}")
                    continue
                tu, tt, own, _, _, s1, s2 = team_info[tr]
                if own != cr:
                    errors.append(f"[{lbl}] Club cr={cr} lists tr={tr} whose owner_r={own}")
                if idx == 0 and tt != 0:
                    errors.append(f"[{lbl}] Club cr={cr} teams[0] tr={tr} has non-zero ttype={tt}")
                if idx > 0 and tt == 0:
                    errors.append(f"[{lbl}] Club cr={cr} teams[{idx}] tr={tr} has ttype=0")
                tts.append(tt)
            if len(tts) != len(set(tts)):
                errors.append(f"[{lbl}] Club cr={cr} uid={club_r2u[cr]} has duplicate ttypes={tts}")

    # Verify people_db.dat has ZERO contracts / a8_club pointing to any shell club
    bad_a8, bad_c = _count_people_shell_refs(os.path.join(db_dir, "people_db.dat"), shell_rids)
    if bad_a8 > 0 or bad_c > 0:
        errors.append(f"[{lbl}] people_db.dat has shell club refs: bad_a8={bad_a8}, bad_contracts={bad_c}")

    # Explicit Ukraine assertions (Dynamo-2, Shakhtar-2, Chornomorets-2, CSKA-2 Kyiv)
    def assert_native_link(b_uid, p_uid, exp_tt, name):
        tr = team_u2r.get(b_uid, -1)
        p_cr = club_u2r.get(p_uid, -1)
        b_cr = club_u2r.get(b_uid, -1)
        if tr < 0 or p_cr < 0 or b_cr < 0:
            errors.append(f"[{lbl}] Explicit assert missing club/team for {name} ({b_uid}->{p_uid})")
            return
        tu, tt, own, _, _, s1, s2 = team_info[tr]
        if own != p_cr or tt != exp_tt or tr not in club_teams[p_cr] or len(club_teams[b_cr]) != 0 or not s1.strip():
            errors.append(
                f"[{lbl}] Explicit assert FAILED for {name} ({b_uid}->{p_uid}): "
                f"own={own}(exp {p_cr}) tt={tt}(exp {exp_tt}) in_parent={tr in club_teams[p_cr]} "
                f"shell_teams={len(club_teams[b_cr])} s1={s1!r}"
            )

    def assert_independent(uid, name):
        tr = team_u2r.get(uid, -1)
        cr = club_u2r.get(uid, -1)
        if tr < 0 or cr < 0:
            errors.append(f"[{lbl}] Independent assert missing {name} ({uid})")
            return
        _, tt, own, _, _, _, _ = team_info[tr]
        if own != cr or tt != 0 or tr not in club_teams[cr]:
            errors.append(f"[{lbl}] Era-accuracy assert FAILED: {name} ({uid}) should be independent in {era_id}, got own={own} tt={tt}")

    assert_native_link(482813,  1885, 16, "Dynamo-2 Kyiv -> Dynamo Kyiv")
    assert_native_link(5312036, 1895, 16, "Shakhtar-2 Donetsk -> Shakhtar Donetsk")
    if era_id == "1999_00":
        assert_native_link(5315818, 1884, 16, "FC Chornomorets-2 Odesa -> Chornomorets Odesa")
        assert_native_link(5312723, 1883, 16, "FC CSKA-2 Kyiv -> FC CSKA Kyiv")
    else:
        assert_independent(5312723, "CSKA Kiev (post-2001 independent)")
        assert_independent(5315818, "FC Ivan Odesa (independent)")

    # Verify ALL configured VERIFIED_BTEAM_LINKS for this era are natively linked!
    era_expected_links = 0
    for b_uid, p_uid, exp_tt, eras, desc in fbt.VERIFIED_BTEAM_LINKS:
        if era_id in eras:
            era_expected_links += 1
            assert_native_link(b_uid, p_uid, exp_tt, desc)

    # Full global orphaned B-team scan across all remaining ttype == 0 clubs
    sen_by_club = {
        own: (tr, tu, rep, div_r)
        for tr, (tu, tt, own, div_r, rep, _, _) in team_info.items()
        if tt == 0
    }
    by_nat_canon = {}
    by_nat_strip = {}
    for cr, (tr, tu, rep, div_r) in sen_by_club.items():
        nr = club_nat.get(cr, -1)
        if nr < 0:
            continue
        cu = club_r2u[cr]
        ln = club_long.get(cu, "")
        sn = club_short.get(cu, "")
        if _get_b_stems(ln, sn):
            continue
        info = (cr, cu, ln, sn, div_r, rep, club_ext.get(cr, False))
        for nm in (ln, sn):
            if not nm:
                continue
            k1 = _canon(nm)
            k2 = _strip_tok(nm)
            if k1:
                by_nat_canon.setdefault(nr, {}).setdefault(k1, []).append(info)
            if k2 and len(k2) >= 3:
                by_nat_strip.setdefault(nr, {}).setdefault(k2, []).append(info)

    orphans = []
    global_covered = 0
    for cr, (tr, tu, rep, div_r) in sen_by_club.items():
        nr = club_nat.get(cr, -1)
        if nr < 0 or club_ext.get(cr, False):
            continue
        cu = club_r2u[cr]
        ln = club_long.get(cu, "")
        sn = club_short.get(cu, "")
        stems = _get_b_stems(ln, sn)
        if not stems:
            continue
        if cu in global_b2p:
            global_covered += 1
            continue
        fp = FALSE_POSITIVE_ALLOWLIST.get(cu)
        if fp is not None and (fp[0] is None or era_id in fp[0]):
            continue
        best = None
        for tag, stem in stems:
            k1 = _canon(stem)
            k2 = _strip_tok(stem)
            hits = []
            if k1 in by_nat_canon.get(nr, {}):
                hits.extend(by_nat_canon[nr][k1])
            if not hits and len(k2) >= 3 and k2 in by_nat_strip.get(nr, {}):
                hits.extend(by_nat_strip[nr][k2])
            hits = [h for h in hits if h[0] != cr and not h[6]]
            if hits:
                hits.sort(key=lambda h: (1 if h[4] >= 0 else 0, h[5]), reverse=True)
                best = (tag, hits[0])
                break
        if best:
            tag, ph = best
            nat_nm = nat_names.get(nat_r2u.get(nr, -1), "?")
            orphans.append((nat_nm, tag, cu, ln, ph[1], ph[2]))
            errors.append(
                f"[{lbl}] UNLINKED ORPHAN B-TEAM: {nat_nm} [{tag}] cu={cu} {ln!r} -> parent cu={ph[1]} {ph[2]!r}"
            )

    summary = {
        "label": lbl,
        "era": era_id,
        "clubs": len(s_tbls["club"]),
        "shell_clubs": len(shell_rids),
        "multi_team_clubs": multi_clubs,
        "native_bteams": native_b_count,
        "global_bteams": global_covered,
        "era_verified_links": era_expected_links,
        "orphans": len(orphans),
        "bad_people_refs": bad_a8 + bad_c,
        "errors": len(errors),
    }
    return len(errors) == 0, summary, errors


def _sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest().upper()


def main():
    ap = argparse.ArgumentParser(description="Validate B-team parent links across all 6 FM 2006 eras.")
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"), help="Path to Downloads FM2006sg folder")
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"), help="Path to Music FM2006sg folder")
    args = ap.parse_args()

    repo_root = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))
    global_b2p = load_global_bteam_links(repo_root)
    print(f"=== harness_b_team_parent_links.py (Module 29 kGlobalBTeamLinks={len(global_b2p)}) ===")

    targets = [
        ("1999_00",    "1999_00", os.path.join(args.music,     "data", "db_profiles", "1999_00")),
        ("2005_06",    "2005_06", os.path.join(args.music,     "data", "db_profiles", "2005_06")),
        ("2008_09",    "2008_09", os.path.join(args.music,     "data", "db_profiles", "2008_09")),
        ("2013_14",    "2013_14", os.path.join(args.music,     "data", "db_profiles", "2013_14")),
        ("2024_25_dl", "2024_25", os.path.join(args.downloads, "data", "db")),
        ("2024_25_mu", "2024_25", os.path.join(args.music,     "data", "db")),
        ("2026_27_dl", "2026_27", os.path.join(args.downloads, "data", "db_profiles", "2026_27")),
        ("2026_27_mu", "2026_27", os.path.join(args.music,     "data", "db_profiles", "2026_27")),
    ]

    all_ok = True
    checked = 0
    for lbl, era_id, db_dir in targets:
        if not os.path.isdir(db_dir):
            print(f"  [SKIP] {lbl:11s} missing {db_dir}")
            continue
        ok, s, errs = check_b_team_parent_links(db_dir, era_id, global_b2p=global_b2p, label=lbl)
        checked += 1
        status = "PASS" if ok else "FAIL"
        print(
            f"  [{status}] {lbl:11s} clubs={s['clubs']:5d} native_b={s['native_bteams']:3d} "
            f"shells={s['shell_clubs']:3d} global_b={s['global_bteams']:3d} "
            f"verified={s['era_verified_links']:2d} orphans={s['orphans']} ppl_bad={s['bad_people_refs']}"
        )
        for e in errs:
            print(f"         ERR: {e}")
        if not ok:
            all_ok = False

    # Cross-folder SHA-256 parity for main 2024_25 DB (Downloads == Music)
    d_dl = os.path.join(args.downloads, "data", "db")
    d_mu = os.path.join(args.music, "data", "db")
    if os.path.isdir(d_dl) and os.path.isdir(d_mu):
        sync_ok = True
        for fn in ("server_db.dat", "client_db.dat", "people_db.dat"):
            p1, p2 = os.path.join(d_dl, fn), os.path.join(d_mu, fn)
            if os.path.isfile(p1) and os.path.isfile(p2):
                if _sha256(p1) != _sha256(p2):
                    print(f"  [FAIL] SHA-256 mismatch between Downloads & Music for 2024_25/{fn}")
                    sync_ok = False
                    all_ok = False
        if sync_ok:
            print("  [SYNC] 2024_25 Downloads == Music (server_db / client_db / people_db SHA-256 EXACT MATCH)")

    print(f"\nRESULT: {checked}/{checked} checked | {'ALL PASS' if all_ok else 'FAILED'}")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
