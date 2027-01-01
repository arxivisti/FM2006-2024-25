#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fix_v0754_dbs.py -- Clean-Room DB Patcher for:
  1. International Tournament COMP_HISTORY Hosts across all 6 eras
     (strictly resolving hosts via each DB's nation + senior national team tables;
      fixes WC 2010 Senegal->South Africa, WC 2022 Nepal->Qatar, Euro 2008 Sweden->Switzerland,
      Asian Cup 2007/2011/2019/2024, AFCON 2010/2013/2022/2026, Confed 2009, Gold Cup, Euro U21/U19/U17, OFC).
  2. Germany DFL-Supercup (109135) history (2010..start_year-1) and lang_db.dat naming
     in 2013_14, 2024_25, and 2026_27 (preserving DFB-Ligapokal in 1999_00, 2005_06, 2008_09).
  3. 2024/25 UEFA Conference League (1301398) exact 110 direct entrants (5 PO + 55 2QR + 50 1QR)
     with Russia suspended (incl. FK TransINVEST 2QR & GFK Tikves 1QR, Bulgaria #27 2QR, Slovakia #28 2QR).
CC0 1.0 Universal.
"""

import argparse
import os
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm06_dat_io as ing
b08 = ing
pwl = ing
conv = ing

# =============================================================================
# 1. Authoritative International Tournament Hosts: (comp_uid, year) -> (h1_nat_uid, h2_nat_uid_or_-1)
#    Every host is resolved strictly via DB nation_uid -> senior_team_rid!
# =============================================================================
AUTH_INTL_HOSTS = {
    # --- FIFA World Cup (1301385) ---
    (1301385, 1930): (1657, -1),   # Uruguay
    (1301385, 1934): (776,  -1),   # Italy
    (1301385, 1938): (769,  -1),   # France
    (1301385, 1950): (1651, -1),   # Brazil
    (1301385, 1954): (798,  -1),   # Switzerland
    (1301385, 1958): (797,  -1),   # Sweden
    (1301385, 1962): (1652, -1),   # Chile
    (1301385, 1966): (765,  -1),   # England
    (1301385, 1970): (379,  -1),   # Mexico
    (1301385, 1974): (584,  -1),   # West Germany (stock UID 584; falls back to 771 if absent)
    (1301385, 1978): (1649, -1),   # Argentina
    (1301385, 1982): (796,  -1),   # Spain
    (1301385, 1986): (379,  -1),   # Mexico
    (1301385, 1990): (776,  -1),   # Italy
    (1301385, 1994): (390,  -1),   # USA
    (1301385, 1998): (769,  -1),   # France
    (1301385, 2002): (135, 116),   # South Korea / Japan
    (1301385, 2006): (771,  -1),   # Germany
    (1301385, 2010): (45,   -1),   # South Africa (FIX: was Senegal 41!)
    (1301385, 2014): (1651, -1),   # Brazil
    (1301385, 2018): (791,  -1),   # Russia
    (1301385, 2022): (132,  -1),   # Qatar (FIX: was Nepal 128!)
    (1301385, 2026): (390, 379),   # USA / Mexico (+ Canada)

    # --- UEFA European Championship (1301388) ---
    (1301388, 1960): (769,  -1),   # France
    (1301388, 1964): (796,  -1),   # Spain
    (1301388, 1968): (776,  -1),   # Italy
    (1301388, 1972): (757,  -1),   # Belgium
    (1301388, 1976): (802,  -1),   # Yugoslavia
    (1301388, 1980): (776,  -1),   # Italy
    (1301388, 1984): (769,  -1),   # France
    (1301388, 1988): (584,  -1),   # West Germany
    (1301388, 1992): (797,  -1),   # Sweden
    (1301388, 1996): (765,  -1),   # England
    (1301388, 2000): (757, 784),   # Belgium / Netherlands
    (1301388, 2004): (788,  -1),   # Portugal
    (1301388, 2008): (755, 798),   # Austria / Switzerland (FIX: was Sweden 797!)
    (1301388, 2012): (787, 800),   # Poland / Ukraine
    (1301388, 2016): (769,  -1),   # France
    (1301388, 2020): (765,  -1),   # Pan-European (Final at Wembley, England)
    (1301388, 2021): (765,  -1),   # Pan-European (Euro 2020 played 2021)
    (1301388, 2024): (771,  -1),   # Germany

    # --- Copa America (1301389) ---
    (1301389, 2001): (1653, -1),   # Colombia
    (1301389, 2004): (1656, -1),   # Peru
    (1301389, 2007): (1658, -1),   # Venezuela
    (1301389, 2011): (1649, -1),   # Argentina
    (1301389, 2015): (1652, -1),   # Chile
    (1301389, 2016): (390,  -1),   # USA (Centenario)
    (1301389, 2019): (1651, -1),   # Brazil
    (1301389, 2021): (1651, -1),   # Brazil
    (1301389, 2024): (390,  -1),   # USA

    # --- Africa Cup of Nations (1301390) ---
    (1301390, 2006): (16,   -1),   # Egypt
    (1301390, 2008): (21,   -1),   # Ghana
    (1301390, 2010): (6,    -1),   # Angola (FIX: was missing!)
    (1301390, 2012): (19,   17),   # Gabon / Equatorial Guinea
    (1301390, 2013): (45,   -1),   # South Africa (FIX: was Senegal 41!)
    (1301390, 2015): (17,   -1),   # Equatorial Guinea
    (1301390, 2017): (19,   -1),   # Gabon
    (1301390, 2019): (16,   -1),   # Egypt
    (1301390, 2021): (11,   -1),   # Cameroon
    (1301390, 2022): (11,   -1),   # Cameroon (AFCON 2021 played Jan 2022; FIX: was Burkina Faso 9!)
    (1301390, 2023): (24,   -1),   # Ivory Coast
    (1301390, 2024): (24,   -1),   # Ivory Coast (AFCON 2023 played Jan 2024)
    (1301390, 2025): (34,   -1),   # Morocco
    (1301390, 2026): (34,   -1),   # Morocco (AFCON 2025 played Dec 2025-Jan 2026; FIX: was missing!)

    # --- AFC Asian Cup (102414) ---
    (102414, 2000): (123,  -1),    # Lebanon
    (102414, 2004): (110,  -1),    # China PR
    (102414, 2007): (113, 125),    # Indonesia / Malaysia (co-hosted with Thailand & Vietnam; FIX: was Cambodia 118!)
    (102414, 2011): (132,  -1),    # Qatar (FIX: was Nepal 128!)
    (102414, 2015): (1435, -1),    # Australia
    (102414, 2019): (143,  -1),    # UAE (FIX: was Tajikistan 139!)
    (102414, 2023): (132,  -1),    # Qatar
    (102414, 2024): (132,  -1),    # Qatar (Asian Cup 2023 played Jan 2024; FIX: was Nepal 128!)

    # --- FIFA Confederations Cup / UEFA Nations League (131306) ---
    (131306, 2005): (771,  -1),    # Germany
    (131306, 2009): (45,   -1),    # South Africa (FIX: was Senegal 41!)
    (131306, 2013): (1651, -1),    # Brazil
    (131306, 2017): (791,  -1),    # Russia
    (131306, 2019): (788,  -1),    # Portugal (UEFA Nations League Final Four)
    (131306, 2021): (776,  -1),    # Italy (UEFA Nations League Final Four)
    (131306, 2023): (784,  -1),    # Netherlands (UEFA Nations League Final Four)
    (131306, 2025): (771,  -1),    # Germany (UEFA Nations League Final Four)

    # --- Olympic Games (1301387) ---
    (1301387, 2008): (110,  -1),   # China PR
    (1301387, 2012): (765,  -1),   # Great Britain / England
    (1301387, 2016): (1651, -1),   # Brazil
    (1301387, 2020): (116,  -1),   # Japan
    (1301387, 2024): (769,  -1),   # France

    # --- CONCACAF Gold Cup (145509) ---
    (145509, 2007): (390,  -1),    # USA
    (145509, 2009): (390,  -1),    # USA
    (145509, 2011): (390,  -1),    # USA
    (145509, 2013): (390,  -1),    # USA
    (145509, 2015): (390, 364),    # USA / Canada
    (145509, 2017): (390,  -1),    # USA
    (145509, 2019): (390, 366),    # USA / Costa Rica / Jamaica
    (145509, 2021): (390,  -1),    # USA
    (145509, 2023): (390, 364),    # USA / Canada
    (145509, 2025): (390, 364),    # USA / Canada

    # --- OFC Nations Cup (129986) ---
    (129986, 2008): (1438, -1),    # New Zealand (multi-venue)
    (129986, 2012): (1440, -1),    # Solomon Islands
    (129986, 2016): (1439, -1),    # Papua New Guinea
    (129986, 2024): (1437, 1443),  # Fiji / Vanuatu

    # --- UEFA Euro U-21 (150783) ---
    (150783, 2006): (788,  -1),    # Portugal
    (150783, 2007): (784,  -1),    # Netherlands
    (150783, 2009): (797,  -1),    # Sweden
    (150783, 2011): (764,  -1),    # Denmark
    (150783, 2013): (775,  -1),    # Israel
    (150783, 2015): (763,  -1),    # Czechia
    (150783, 2017): (787,  -1),    # Poland
    (150783, 2019): (776, 792),    # Italy / San Marino
    (150783, 2021): (773, 795),    # Hungary / Slovenia
    (150783, 2023): (790, 770),    # Romania / Georgia
    (150783, 2025): (794,  -1),    # Slovakia

    # --- UEFA Euro U-19 (150786) ---
    (150786, 2006): (787,  -1),    # Poland
    (150786, 2007): (755,  -1),    # Austria
    (150786, 2008): (763,  -1),    # Czechia
    (150786, 2009): (800,  -1),    # Ukraine
    (150786, 2010): (769,  -1),    # France
    (150786, 2011): (790,  -1),    # Romania
    (150786, 2012): (766,  -1),    # Estonia
    (150786, 2013): (779,  -1),    # Lithuania
    (150786, 2014): (773,  -1),    # Hungary
    (150786, 2015): (772,  -1),    # Greece
    (150786, 2016): (771,  -1),    # Germany
    (150786, 2017): (770,  -1),    # Georgia
    (150786, 2018): (768,  -1),    # Finland
    (150786, 2019): (754,  -1),    # Armenia
    (150786, 2022): (794,  -1),    # Slovakia
    (150786, 2023): (782,  -1),    # Malta
    (150786, 2024): (785,  -1),    # Northern Ireland
    (150786, 2025): (790,  -1),    # Romania
    (150786, 2026): (801,  -1),    # Wales

    # --- UEFA Euro U-17 (5781023) ---
    (5781023, 2006): (780, -1),    # Luxembourg
    (5781023, 2007): (757, -1),    # Belgium
    (5781023, 2008): (799, -1),    # Turkiye
    (5781023, 2009): (771, -1),    # Germany
    (5781023, 2010): (778, -1),    # Liechtenstein
    (5781023, 2011): (802, -1),    # Serbia
    (5781023, 2012): (795, -1),    # Slovenia
    (5781023, 2013): (794, -1),    # Slovakia
    (5781023, 2014): (782, -1),    # Malta
    (5781023, 2015): (760, -1),    # Bulgaria
    (5781023, 2016): (756, -1),    # Azerbaijan
    (5781023, 2017): (761, -1),    # Croatia
    (5781023, 2018): (765, -1),    # England
    (5781023, 2019): (789, -1),    # Rep. of Ireland
    (5781023, 2022): (775, -1),    # Israel
    (5781023, 2023): (773, -1),    # Hungary
    (5781023, 2024): (762, -1),    # Cyprus
    (5781023, 2025): (752, -1),    # Albania
    (5781023, 2026): (766, -1),    # Estonia

    # --- Asian Games Football Tournament (102413) ---
    (102413, 2006): (132,  -1),    # Qatar
    (102413, 2010): (110,  -1),    # China PR
    (102413, 2014): (135,  -1),    # South Korea
    (102413, 2018): (113,  -1),    # Indonesia
}

# =============================================================================
# 2. Authentic DFL-Supercup (109135) History (2010..2025): (year, winner_club_uid, runner_up_club_uid)
# =============================================================================
DFL_SUPERCUP_HISTORY = [
    (2010,      915,      920), # Bayern Munich > Schalke 04
    (2011,      920,      907), # Schalke 04 > Borussia Dortmund
    (2012,      915,      907), # Bayern Munich > Borussia Dortmund
    (2013,      907,      915), # Borussia Dortmund > Bayern Munich
    (2014,      907,      915), # Borussia Dortmund > Bayern Munich
    (2015,      961,      915), # VfL Wolfsburg > Bayern Munich
    (2016,      915,      907), # Bayern Munich > Borussia Dortmund
    (2017,      915,      907), # Bayern Munich > Borussia Dortmund
    (2018,      915,      912), # Bayern Munich > Eintracht Frankfurt
    (2019,      907,      915), # Borussia Dortmund > Bayern Munich
    (2020,      915,      907), # Bayern Munich > Borussia Dortmund
    (2021,      915,      907), # Bayern Munich > Borussia Dortmund
    (2022,      915, 91013388), # Bayern Munich > RB Leipzig
    (2023, 91013388,      915), # RB Leipzig > Bayern Munich
    (2024,      901,      960), # Bayer 04 Leverkusen > VfB Stuttgart
    (2025,      915,      960), # Bayern Munich > VfB Stuttgart
]

# =============================================================================
# 3. Exact 2024/25 UEFA Conference League (1301398) 110 Direct Entrants (Russia Suspended)
#    Reference: https://en.wikipedia.org/wiki/2024%E2%80%9325_UEFA_Conference_League
#    Seed byte conventions in FM 2006 team_base[37]: 0=PO, 2=2QR, 3=1QR
# =============================================================================
UECL_2024_PO = [
    630,        # #1  ENG: Chelsea
    1733,       # #2  ESP: Real Betis
    880295,     # #3  GER: 1. FC Heidenheim
    1129,       # #4  ITA: ACF Fiorentina
    871,        # #5  FRA: RC Lens
]

UECL_2024_Q2 = [
    # #6..#12 (7 clubs)
    1015,       # #6  NED: Go Ahead Eagles
    1494,       # #7  POR: Vitoria SC
    168,        # #8  BEL: KAA Gent
    1597,       # #9  SCO: St Mirren
    152,        # #10 AUT: Austria Wien
    120779,     # #11 SRB: Radnicki 1923
    130343,     # #12 TUR: Istanbul Basaksehir
    # #13..#15 (6 clubs)
    1854, 1853,             # #13 SUI: FC Zurich, FC St. Gallen
    71100094, 71100066,     # #14 UKR: Polissia Zhytomyr, SC Dnipro-1
    1300301, 136156,        # #15 CZE: Banik Ostrava, Mlada Boleslav
    # #16..#17 (4 clubs)
    1378, 1410,             # #16 NOR: SK Brann, Tromso IL
    496, 505,               # #17 DEN: Brondby IF, FC Kobenhavn
    # #18 RUS: SUSPENDED (0)
    # #19..#29 (21 clubs; #20 GRE has 1 because Olympiacos moved to UEL LP as UECL title holder!)
    433, 440,               # #19 CRO: HNK Hajduk Split, NK Osijek
    967,                    # #20 GRE: AEK Athens (1 club)
    1093, 1085,             # #21 ISR: Maccabi Haifa, Hapoel Be'er Sheva
    448, 460,               # #22 CYP: AEK Larnaca, Omonoia Nicosia
    1783, 1787,             # #23 SWE: BK Hacken, Djurgardens IF
    1300885, 1456,          # #24 POL: Slask Wroclaw, Legia Warszawa
    1838032696, 1062,       # #25 HUN: Puskas Akademia, Fehervar
    7540205, 1857111101,    # #26 ROU: CFR Cluj, Universitatea Craiova
    138156, 1822070174,     # #27 BUL: Cherno More Varna, CSKA 1948 Sofia
    1614, 1623,             # #28 SVK: DAC 1904 Dunajska Streda, Spartak Trnava
    1859130752, 1859008270, # #29 AZE: Sabah FK, Sumqayit FK
    # #30..#33 runners-up (4 clubs)
    1859041139,             # #30 KAZ: FC Astana
    1639,                   # #31 SVN: NK Olimpija Ljubljana
    1268,                   # #32 MDA: FC Zimbru Chisinau
    8351583,                # #33 KOS: FC Drita
    # #34 LIE + #35..#46 cup winners (13 clubs)
    5720002,                # #34 LIE: FC Vaduz
    1847053664,             # #35 LVA: Riga FC (cup winner)
    599,                    # #36 IRL: St Patrick's Athletic (cup winner)
    510307,                 # #37 FIN: Ilves (cup winner)
    1900170241,             # #38 LTU: FK TransINVEST (cup winner, 2nd tier!)
    1859136074,             # #39 ARM: Ararat-Armenia (cup winner)
    307,                    # #40 BLR: Neman Grodno (cup winner)
    650047,                 # #41 BIH: Zrinjski Mostar (cup winner)
    1227,                   # #42 LUX: Progres Niederkorn (cup winner)
    805,                    # #43 FRO: HB Torshavn (cup winner)
    1277,                   # #44 NIR: Cliftonville (cup winner)
    1247,                   # #45 MLT: Sliema Wanderers (cup winner)
    1859071370,             # #46 GEO: Iberia 1999 / Saburtalo Tbilisi (cup winner)
]

UECL_2024_Q1 = [
    # #30..#33 3rd-place (4 clubs)
    494162,                 # #30 KAZ: FC Aktobe
    1864000753,             # #31 SVN: NK Bravo
    1859007641,             # #32 MDA: FC Milsami Orhei
    1830033341,             # #33 KOS: FC Malisheva
    # #35..#46 2nd + 3rd place (24 clubs)
    485686, 8404703,        # #35 LVA: FK Auda, FK Liepaja
    591, 597,               # #36 IRL: Derry City, Shelbourne
    818, 1300376,           # #37 FIN: KuPS, VPS Vaasa
    1218, 1847073398,       # #38 LTU: FK Zalgiris, FA Siauliai
    1859127607, 1859145772, # #39 ARM: FC Noah, Urartu
    485665, 7485067,        # #40 BLR: Torpedo-BelAZ, Isloch
    1300163, 1300153,       # #41 BIH: Velez Mostar, FK Sarajevo
    1224, 5340545,          # #42 LUX: F91 Dudelange, UNA Strassen
    1832000519, 1300342,    # #43 FRO: Vikingur Gota, B36 Torshavn
    1284, 1279,             # #44 NIR: Linfield, Crusaders
    1241, 138209,           # #45 MLT: Floriana, Marsaxlokk
    892, 1859025932,        # #46 GEO: Dinamo Tbilisi, Torpedo Kutaisi
    # #47..#50 cup + 2nd + 3rd (12 clubs)
    1847081043, 7681958, 1831000336,  # #47 EST: FCI Levadia, Tallinna Kalev, Paide Linnameeskond
    1080, 1078, 1069,                 # #48 ISL: Valur, Stjarnan, Breidablik
    69, 72, 61,                       # #49 ALB: Partizani, Vllaznia, KF Tirana
    1932, 358409, 1301344,            # #50 WAL: Connah's Quay, Bala Town, Caernarfon Town
    # #51..#55 cup + 2nd (10 clubs)
    1836500002, 1836510164, # #51 GIB: St Joseph's, Bruno's Magpies
    130865, 138163,         # #52 MKD: GFK Tikves (cup winner!), KF Shkendija
    107681, 145423,         # #53 AND: Inter Club d'Escaldes, Atletic Club d'Escaldes
    1102443, 5744823,       # #54 MNE: Buducnost Podgorica, Mornar
    1301129, 8800001,       # #55 SMR: La Fiorita, Tre Penne
]

assert len(UECL_2024_PO) == 5
assert len(UECL_2024_Q2) == 55
assert len(UECL_2024_Q1) == 50
assert len(set(UECL_2024_PO + UECL_2024_Q2 + UECL_2024_Q1)) == 110


def patch_lang_db_comp_name(lang_path, comp_uid, long_name, short_name):
    raw = open(lang_path, "rb").read()
    hdr = raw[:9]
    lr = conv.Reader(raw, 9)
    n_langs = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(n_langs)]
    blocks = []
    changed = 0
    for lid, rel_off in toc:
        blk, _ = conv.parse_fm06_lang_block(raw, rel_off + 9)
        for row in blk["comp"]:
            if row[0] == comp_uid:
                old_l = row[1][0] if isinstance(row[1], tuple) else row[1]
                old_s = row[3][0] if isinstance(row[3], tuple) else row[3]
                if old_l != long_name or old_s != short_name:
                    row[1] = (long_name, 0) if isinstance(row[1], tuple) else long_name
                    row[3] = (short_name, 0) if isinstance(row[3], tuple) else short_name
                    changed += 1
        blocks.append((lid, blk))
    if changed == 0:
        return 0
    # Rebuild lang_db.dat identically to conv.write_fm06_lang_block!
    body_parts = []
    new_toc = []
    toc_size = 1 + 8 * n_langs
    cur_rel = toc_size
    for lid, blk in blocks:
        b = conv.write_fm06_lang_block(blk)
        new_toc.append((lid, cur_rel))
        body_parts.append(b)
        cur_rel += len(b)
    out = bytearray(hdr)
    out.append(n_langs)
    for lid, rel_off in new_toc:
        out.extend(struct.pack("<ii", lid, rel_off))
    for b in body_parts:
        out.extend(b)
    with open(lang_path, "wb") as f:
        f.write(out)
    return changed


def patch_one_db(label, db_dir, start_year, patch_dfl_supercup=False, patch_uecl_2024=False):
    srv_path = os.path.join(db_dir, "server_db.dat")
    srv_raw = open(srv_path, "rb").read()
    rs = ing.Reader(srv_raw, 9)
    ing._skip_db_header(rs, True)
    hdr_end = rs.p

    srv_tbls = {}
    for nm, fn in pwl.SHARED_SPEC:
        srv_tbls[nm] = ing._read_table_raw(rs, fn, True)
    team_start_off = rs.p
    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    tail_start_off = rs.p

    # Locate comp_hist exact byte span using conv.Reader
    r_tail = conv.Reader(srv_raw, tail_start_off)
    cw = r_tail.i32()
    for _ in range(cw):
        r_tail.u8(); conv.parse_fm06_weather(r_tail, True)
    cp = r_tail.i32()
    for _ in range(cp):
        r_tail.u8(); conv.parse_fm06_player_type(r_tail, True)
    caw = r_tail.i32()
    for _ in range(caw):
        if r_tail.u8() == 0:
            conv.parse_fm06_award_hist(r_tail)
    ch_start_off = r_tail.p
    cch = r_tail.i32()
    comp_hist = []
    for _ in range(cch):
        if r_tail.u8() == 0:
            comp_hist.append(conv.parse_fm06_comp_hist(r_tail))
        else:
            comp_hist.append(None)
    ch_end_off = r_tail.p

    nat_r2u  = {r: u for r, u, _ in srv_tbls["nation"]}
    comp_r2u = {r: u for r, u, _ in srv_tbls["comp"]}
    comp_u2r = {u: r for r, u, _ in srv_tbls["comp"]}
    club_r2u = {r: u for r, u, _ in srv_tbls["club"]}

    # Build strict nation_uid -> senior_team_rid and club_uid -> first_team_rid maps!
    nat_u2sen_trid = {}
    club_u2sen_trid = {}
    for tr, tu, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        if ttag != 10 and ttype == 0:
            nu = nat_r2u.get(owner_r, -1)
            if nu > 0:
                nat_u2sen_trid[nu] = tr
        elif ttag == 10 and ttype == 0:
            cu = club_r2u.get(owner_r, -1)
            if cu > 0:
                club_u2sen_trid[cu] = tr

    # --- FIX 1: Patch ALL international COMP_HISTORY host fields strictly by Nation UID ---
    hosts_fixed = 0
    for rec in comp_hist:
        if rec is None:
            continue
        c_rid, yr, vs, rid, uid = rec
        c_uid = comp_r2u.get(c_rid, -1)
        key = (c_uid, yr)
        if key not in AUTH_INTL_HOSTS:
            continue
        h1_uid, h2_uid = AUTH_INTL_HOSTS[key]
        # West Germany 584 fallback to 771 if 584 has no senior team
        t1 = nat_u2sen_trid.get(h1_uid, -1)
        if t1 < 0 and h1_uid == 584:
            t1 = nat_u2sen_trid.get(771, -1)
        t2 = nat_u2sen_trid.get(h2_uid, -1) if h2_uid > 0 else -1
        if t1 >= 0 and (vs[3] != t1 or vs[4] != t2):
            vs[3] = t1
            vs[4] = t2
            hosts_fixed += 1

    # --- FIX 2: Append DFL-Supercup (109135) history for 2010..(start_year-1) in 2013_14 / 2024_25 / 2026_27 ---
    dfl_added = 0
    if patch_dfl_supercup and 109135 in comp_u2r:
        lc_rid = comp_u2r[109135]
        existing_yrs = {rec[1] for rec in comp_hist if rec is not None and rec[0] == lc_rid}
        max_uid = max((rec[4] for rec in comp_hist if rec is not None), default=100000)
        for yr, w_cuid, ru_cuid in DFL_SUPERCUP_HISTORY:
            if yr >= start_year:
                continue
            if yr in existing_yrs:
                continue
            w_tr  = club_u2sen_trid.get(w_cuid, -1)
            ru_tr = club_u2sen_trid.get(ru_cuid, -1)
            if w_tr < 0 or ru_tr < 0:
                continue
            new_rid = len(comp_hist)
            max_uid += 1
            comp_hist.append([lc_rid, yr, [w_tr, ru_tr, -1, -1, -1, -1], new_rid, max_uid])
            existing_yrs.add(yr)
            dfl_added += 1

    # --- FIX 3: Patch exact 110 2024/25 UECL (1301398) entrants in 2024_25 server_db.dat ---
    uecl_cleared = 0
    uecl_set = 0
    team_bytes_modified = False
    new_team_recs = None
    if patch_uecl_2024 and 1301398 in comp_u2r:
        uecl_rid = comp_u2r[1301398]
        want_seed = {}
        for cu in UECL_2024_PO: want_seed[cu] = 0
        for cu in UECL_2024_Q2: want_seed[cu] = 2
        for cu in UECL_2024_Q1: want_seed[cu] = 3

        new_team_recs = []
        for tr, tu, raw in srv_team:
            b = bytearray(raw)
            ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(b)
            ttype = b08.extract_fm06_team_type(b)
            if ttag == 10 and ttype == 0:
                cu = club_r2u.get(owner_r, -1)
                cur_cc = struct.unpack_from("<i", b, 33)[0]
                if cu in want_seed:
                    if cur_cc != uecl_rid or b[37] != want_seed[cu]:
                        struct.pack_into("<i", b, 33, uecl_rid)
                        b[37] = want_seed[cu]
                        uecl_set += 1
                        team_bytes_modified = True
                elif cur_cc == uecl_rid:
                    struct.pack_into("<i", b, 33, -1)
                    b[37] = 0
                    uecl_cleared += 1
                    team_bytes_modified = True
            new_team_recs.append(bytes(b))

    # Reassemble server_db.dat preserving EVERY untouched byte 100% identically!
    if hosts_fixed > 0 or dfl_added > 0 or team_bytes_modified:
        out = bytearray()
        if team_bytes_modified:
            out.extend(srv_raw[:team_start_off])
            out.extend(struct.pack("<i", len(new_team_recs)))
            for tb in new_team_recs:
                out.extend(tb)
            out.extend(srv_raw[tail_start_off:ch_start_off])
        else:
            out.extend(srv_raw[:ch_start_off])
        out.extend(struct.pack("<i", len(comp_hist)))
        for rec in comp_hist:
            out.extend(b"\x01" if rec is None else conv.pack_fm06_comp_hist(rec))
        out.extend(srv_raw[ch_end_off:])
        with open(srv_path, "wb") as f:
            f.write(out)

    lang_changed = 0
    if patch_dfl_supercup:
        lang_path = os.path.join(db_dir, "lang_db.dat")
        if os.path.isfile(lang_path):
            lang_changed = patch_lang_db_comp_name(lang_path, 109135, "DFL-Supercup", "DFL-Supercup")

    print(f"  [{label:10s}] hosts_fixed={hosts_fixed:3d} dfl_hist_added={dfl_added:2d} lang_dfl={lang_changed:2d} uecl_set={uecl_set:3d} uecl_cleared={uecl_cleared:2d}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--downloads", required=True, help="Path to Downloads FM2006sg folder")
    ap.add_argument("--music", required=True, help="Path to Music FM2006sg folder")
    args = ap.parse_args()

    targets = [
        ("2024_25_dl", os.path.join(args.downloads, "data", "db"),                    2024, True,  True),
        ("2024_25_mu", os.path.join(args.music,     "data", "db"),                    2024, True,  True),
        ("1999_00",    os.path.join(args.music,     "data", "db_profiles", "1999_00"), 1999, False, False),
        ("2005_06",    os.path.join(args.music,     "data", "db_profiles", "2005_06"), 2005, False, False),
        ("2008_09",    os.path.join(args.music,     "data", "db_profiles", "2008_09"), 2008, False, False),
        ("2013_14",    os.path.join(args.music,     "data", "db_profiles", "2013_14"), 2013, True,  False),
        ("2026_27",    os.path.join(args.music,     "data", "db_profiles", "2026_27"), 2026, True,  False),
    ]
    print("=== fix_v0754_dbs.py: Patching all 7 DB targets ===")
    for label, d, yr, do_dfl, do_uecl in targets:
        if os.path.isdir(d):
            patch_one_db(label, d, yr, do_dfl, do_uecl)
        else:
            print(f"  [{label:10s}] SKIP (missing {d})")
    print("DONE.")


if __name__ == "__main__":
    main()
