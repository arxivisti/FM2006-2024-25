"""Generate world_leagues_data.h from db_2024/world_leagues_manifest.json."""
import json
import os

SRC_DIR  = os.path.dirname(os.path.abspath(__file__))
WORK_DIR = os.path.dirname(SRC_DIR)
MANIFEST = os.path.join(WORK_DIR, "db_2024", "world_leagues_manifest.json")
OUT_H    = os.path.join(SRC_DIR, "world_leagues_data.h")

# Exact stock FM 2006 playable nation UIDs (handled natively by fm2006_2024.exe RGM)
# Wait: Japan (116) is included here because fm2006.exe registers JPN, or wait - let's check JPN!
# Actually in hook_has_prefix we check orig_has_prefix() FIRST, AND exclude true 51 stock playable countries:
STOCK_NATION_UIDS = {
    45,    # South Africa (RSA)
    110,   # China PR (CHN)
    111,   # Hong Kong (HKG)
    112,   # India (IND)
    113,   # Indonesia (IDN)
    116,   # Japan (JPN - wait: check at runtime too via orig_has_prefix)
    125,   # Malaysia (MAS)
    134,   # Singapore (SIN)
    135,   # South Korea (KOR)
    379,   # Mexico (MEX)
    390,   # United States (USA)
    755,   # Austria (AUT)
    757,   # Belgium (BEL)
    758,   # Belarus (BLR)
    760,   # Bulgaria (BUL)
    761,   # Croatia (CRO)
    763,   # Czechia (CZE)
    764,   # Denmark (DEN)
    765,   # England (ENG)
    768,   # Finland (FIN)
    769,   # France (FRA)
    771,   # Germany (GER)
    772,   # Greece (GRE)
    773,   # Hungary (HUN)
    774,   # Iceland (ISL)
    775,   # Israel (ISR)
    776,   # Italy (ITA)
    784,   # Netherlands (NED)
    785,   # Northern Ireland (NIR)
    786,   # Norway (NOR)
    787,   # Poland (POL)
    788,   # Portugal (POR)
    789,   # Ireland (IRL)
    790,   # Romania (ROM)
    791,   # Russia (RUS)
    793,   # Scotland (SCO)
    794,   # Slovakia (SVK)
    795,   # Slovenia (SVN)
    796,   # Spain (ESP)
    797,   # Sweden (SWE)
    798,   # Switzerland (SWI)
    799,   # Turkey (TUR)
    800,   # Ukraine (UKR)
    801,   # Wales (WAL)
    802,   # Serbia (SCG)
    1435,  # Australia (AUS)
    1649,  # Argentina (ARG)
    1651,  # Brazil (BRA)
    1652,  # Chile (CHI)
    1653,  # Colombia (COL)
    1656,  # Peru (PER)
    1657,  # Uruguay (URU)
}

def main():
    with open(MANIFEST, "r", encoding="utf-8") as f:
        manifest = json.load(f)

    # Sort deterministically: cont_rid ASC, then d1_cnt DESC, nat_uid ASC
    manifest_sorted = sorted(manifest, key=lambda x: (x["cont_rid"], -x["d1_cnt"], x["nat_uid"]))

    lines = [
        "#pragma once",
        "// Auto-generated from db_2024/world_leagues_manifest.json by gen_world_leagues_header.py",
        "#include <stdint.h>",
        "",
        "struct WorldLeagueEntry {",
        "    uint32_t nat_uid;",
        "    uint32_t d1_uid;",
        "    uint32_t d2_uid;",
        "    uint32_t cup_uid;",
        "    uint8_t  cont_rid;   // 0=AF, 1=AS, 2=EU, 3=NA, 4=OC, 5=SA",
        "    uint8_t  d1_cnt;     // Active D1 clubs",
        "    uint8_t  d2_cnt;     // Active D2 clubs (0 if no D2)",
        "    uint8_t  cup_size;   // 0, 4, 8, or 16",
        "    uint8_t  d1_meets;   // 2 or 4 round-robin meetings in D1",
        "    uint8_t  d2_meets;   // 2 or 4 round-robin meetings in D2",
        "    uint8_t  releg_cnt;  // 0 if no D2, else 1 or 2",
        "    uint8_t  is_stock;   // 1 if stock FM2006 country",
        "};",
        "",
        f"static constexpr uint32_t WORLD_LEAGUE_COUNT = {len(manifest_sorted)}u;",
        "",
        "static const WorldLeagueEntry g_world_leagues[WORLD_LEAGUE_COUNT] = {",
    ]

    stock_cnt = 0
    non_stock_cnt = 0
    with_d2 = 0
    with_cup = 0
    no_cup = []
    cup_sizes = {0: 0, 4: 0, 8: 0, 16: 0}

    for row in manifest_sorted:
        nat_uid  = int(row["nat_uid"])
        cont_rid = int(row["cont_rid"])
        d1_uid   = int(row["d1_uid"])
        d1_cnt   = int(row["d1_cnt"])
        d2_uid   = int(row["d2_uid"]) if row.get("d2_uid") else 0
        d2_cnt   = int(row["d2_cnt"]) if d2_uid else 0
        cup_uid  = int(row["cup_uid"]) if row.get("cup_uid") else 0
        if d2_cnt < 6:
            d2_uid = 0
            d2_cnt = 0

        total_clubs = d1_cnt + d2_cnt
        if cup_uid == 0:
            cup_size = 0
            no_cup.append((nat_uid, row["name"], d1_cnt, d2_cnt))
        elif total_clubs >= 16:
            cup_size = 16
        elif total_clubs >= 8:
            cup_size = 8
        else:
            cup_size = 4

        d1_meets = 2 if d1_cnt >= 10 else 4
        d2_meets = 2 if d2_cnt >= 10 else (4 if d2_cnt > 0 else 0)
        releg_cnt = (2 if (d1_cnt >= 10 and d2_cnt >= 10) else 1) if d2_uid else 0
        is_stock = 1 if nat_uid in STOCK_NATION_UIDS else 0
        # Liechtenstein (778) has no domestic league (d1_uid == 0); keep entry for info but never build RG
        if d1_uid == 0:
            is_stock = 1

        if is_stock:
            stock_cnt += 1
        else:
            non_stock_cnt += 1
            if d2_uid:
                with_d2 += 1
            if cup_uid:
                with_cup += 1
            cup_sizes[cup_size] += 1

        safe_name = row["name"].replace("*/", "")
        lines.append(
            f"    {{ {nat_uid:10d}u, {d1_uid:10d}u, {d2_uid:10d}u, {cup_uid:10d}u, "
            f"{cont_rid}u, {d1_cnt:2d}u, {d2_cnt:2d}u, {cup_size:2d}u, "
            f"{d1_meets}u, {d2_meets}u, {releg_cnt}u, {is_stock}u }}, // {safe_name}"
        )

    lines.append("};")
    lines.append("")

    with open(OUT_H, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    print(f"Wrote {OUT_H}")
    print(f"Total entries: {len(manifest_sorted)}, stock: {stock_cnt}, non-stock: {non_stock_cnt}")
    print(f"Non-stock with D2: {with_d2}, with Cup: {with_cup}, cup_sizes: {cup_sizes}")
    print(f"Entries without cup ({len(no_cup)}): {no_cup[:10]}")

if __name__ == "__main__":
    main()
