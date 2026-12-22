# Engineering & Verification Report — FM 2006 (2024/25) Beta 0.1.33 (DLL v60 → v62)

Target binary: Football Manager 2006 `v6.0.2f72973` (`ImageBase 0x00400000`).
This report summarizes the verified binary patches, database integrity checks, economic simulations, and SHA-256 checksums for stable release **Beta 0.1.33 (DLL v62)**.

---

## 1. Russia Start Date, Eurocups & Season 2+ Rollover (DLL v60–v61)

### Root Cause
- `RUS_TR_setup_windows (0x00BAB0F0)` still configured legacy spring–autumn close-season dates (`Dec 17 2000 -> Mar 17 2001` at `0x00BAB23E`).
- `RG::init (0x00AD08D5)` derived `[rus_rg+0x40] = Mar 18 (month=2 <= 5)` and `[rus_rg+0x48] = Dec 16`, causing `START_NEW_GAME_calc_date (0x0082E98F: cmp al, 5)` to expose `Russia (February 2024)` / `February 2025`.
- Starting in February 2024 halted 4 months prior to `EUR_SEEDING::init (0x00B64F60, Jun 15, 2024)` → `UEFA=0` (missing UCL/UEL/Intertoto/Super Cup) and `RPL/FNL rds=0 fix=0`. Starting in February 2025 triggered `[rus_rgs+0x0C] = 2025`, skipping the 2024/25 season.

### Verified Fixes (`src/speedup/russia_pyramid.h` — 21 Patches)
- **Patches `#19–#21` (`0x00BAB23E`, `0x00BAB10A`, `0x00BAB131`):** updated Russian close-season to `Jun 20 -> Jul 7` (matching Ukraine's autumn–spring structure) and modern transfer windows (`Jan 25 -> Feb 22`, `Jun 25 -> Sep 12`). Result: `[rus_rg+0x40] = Jul 8 (m=6 > 5)`, `[rus_rg+0x48] = Jun 19`, New Game offers **`Russia (June 2024)`** (starts `Jun 27, 2024 >= Jun 15`).
- **Season 2+ Rollover (`#1–#18`):** `May 24 Sat -> May 31 Sun` season-end boundary in RPL/FNL, disabled legacy June 5 `RUS_CUP` reset (`0x00BAABEB`), replaced empty zone `130493` with active `8055759` (Ural/Volga), added `rus_refresh_flags()` on Save Load (`RGM_load`), and synced `d2_cnt = 18`.
- **Global DB Cleanup:** foreign `Regional Divisions` (`n184`): **`11,336 -> 0`**; **139** Russian clubs assigned accurate Second Division zones; leaked template nicknames cleared on 12,253 clubs; global players with `max(pos15) < 10`: **`18,441 -> 0`** (in-place, `0 UID drift`).

---

## 2. UEFA 5-Year Club Coefficients — Variant A (DLL v61)

- Cleared all **380** obsolete 2000–2005 `+0x190` blocks in `server_db.dat` (`211` removed, `169` cleanly replaced).
- Embedded official **2019/20–2023/24** 5-year UEFA coefficients for **323 European clubs across all 55/55 UEFA nations** directly into `server_db.dat` (`CLUB + 0x190`, `vals[0..4]` oldest→newest with native `0.33 × nation_a3` floor; size delta `-1,567 B`, **`0 UID/RID drift`**, full `fm data editor.exe` compatibility).
- Sample verified entries: Man City `148.000`, Bayern `144.000`, Real Madrid `136.000`, PSG `116.000`, Liverpool `114.000`, Chelsea `101.734`, AS Roma `101.000`, Inter `101.000`, Dortmund `97.000`, RB Leipzig `97.000`, Shakhtar `63.000`, Aston Villa `45.686`, Zenit `30.666`, Dynamo Kyiv `26.500`.
- `src/speedup/uefa_club_coeffs_2024.h` (`323` sorted entries) provides a safe `was_null == true` fallback on `0x00A28B90` so Load Game and Season 2+ native recalculation (`0x00B63AA0` / `0x00A96270` / `0x00A96390`) never lose progress.

---

## 3. Economy, `FinanceSync` & Universal `×2.80` Currency Scaling (DLL v61–v62)

### Universal Currency Scaling (`src/speedup/currency_scale_mod.h`, Module 23)
- Scales all **53** UI currencies uniformly by **`×2.80`** (`GBP 1.00 -> 2.80`, `EUR 1.45 -> 4.06`, `USD 1.93 -> 5.404`) by hooking `CASH::set_currency (0x00C6BA10)` and `CURRENCY_RECORD::sync_to_cash (0x00AAEAB0)` (scales active `0x014EF798` / `0x014EF7A0` without mutating `g_currencies[53]`; leaves `unit_step 0x014EF7A8` unscaled).
- Hook on `CASH::set_from_display_amount (0x00C6C750)` applies nearest-integer rounding (`llround`) + `INT32_MIN..INT32_MAX` saturation for exact reverse input on transfer offers, contract wages, and budget sliders.
- All 229 internal `CASH::convert_between_currencies (0x00C6CA00)` calls (UEFA CHF prize money, MLS USD cap) preserve `M / M = 1.000` invariance within `<= 2` internal GBP.

### Before → After Economy Metrics (In-Place `0 B` Delta, `0 UID Drift`)
- `bal == 1` FM24 sentinels: **`1,490 -> 0`** | `bal == 0` waged clubs: **`48 -> 0`**
- `ann_wage / bal > 2×`: **`326 -> 0`** | `> 3×`: **`261 -> 0`** | `> 10×`: **`96 -> 0`**
- Extreme overdraft `< -£15M`: **`2 -> 0`** | `max_bal`: `£337.5M -> £120.0M` int (`€487M` disp)
- Recalibrated contracts: **53,405** players + **14,760** staff (`0.56×` internal + smooth compression above `£95k` int); **12,714** club balances/budgets recalibrated.
- **On-screen benchmarks (EUR `×4.06` / GBP `×2.80`):**
  - **Haaland value:** `~€42M -> ~€118M` (`~£81M` / `~$157M`)
  - **Superstar wages:** Haaland `€271k/wk`, Real Madrid `€318k/wk`, Bayern `€288k/wk`, Mbappé `€508k/wk`, Saudi top-3 `€565k/wk`
  - **Mid-table EPL medians:** Aston Villa `€80k/wk`, Crystal Palace `€48k/wk`, Brighton `€44k/wk`, Nottingham Forest `€40k/wk`
  - **Balances / Transfer Budgets (EUR):** Man City `€395.8M / €152.0M`, Chelsea `€149.2M / €56.7M`, Aston Villa `€110.4M / €40.0M`, Shakhtar `€60.9M / €23.4M`, Schalke `-€3.1M / €0`
- **4-Season Cashflow Stress Test (24 benchmark clubs, zero UCL/sales worst case):** **`0 / 24` insolvencies** with v62 `[FinanceSync]` (`£75M -> £175M` internal saturation damper = `€305M -> €710M` displayed).

---

## 4. HD 2D++ (50 Stadium Variations across 12 Regions) & FC Druzhba Myrivka

- **50/50** deterministic stadium variations reachable across all **31,500** DB stadiums (`12` geographic regions driven by real `STADIUM -> CITY` GPS/altitude/nation + `4` reputation tiers), 100% baked into `static_bg_bmp` (`~1.34 ms/frame`, `0` steady rebuilds, `0` COM leaks).
- **FC Druzhba Myrivka (`UID 1900020514`):** founding year `1961`, cleaned template nicknames, authentic `200×200` and `20×20` crests; Ukraine Druha Liha Group A/B (`10 + 10`) verified intact.

---

## 5. Automated Verification & Release SHA-256

- **`%P[0-9]` inline-asm audit:** `0` hits
- **`run_x86_tests.exe`:** **`39 / 39 PASS`** (including `fm2006_test_v61_rusfeb_uefa_fin` & `fm2006_test_v62_currency_scale_and_econ`)
- **`fm2006_diag.py`:** **`30 / 30 ALL PASS`**, **`[UID DRIFT] ZERO`**
- **Release ZIP hygiene:** `0` logs/dumps/backups, `0` local machine path leaks

| Artifact | Size | SHA-256 |
|---|---:|---|
| `FM2006_2024_25_Beta_0.1.33.zip` | `133,265,101 B` (127.09 MB) | `9401B7BA06095100FFAF309F6C03903E52F726D9C951D3FF0B6A5049AAC30FEC` |
| `fm2006_speedup.dll` (v62) | `1,223,680 B` | `DF94C5D4B82A925D2187EC273030BC8426157327CEC7AD3A2586E230136E9559` |
| `fm2006_speedup.ini` | `4,748 B` | `F808B6004135FD03E6D66CEBD58B06C3373022D34DDEC24A347D25B405FCB81D` |
| `data/db/server_db.dat` | `45,265,196 B` | `DB44087A973B94F0DF381CB1C0ACBDF5D7ED733FFA45FCC655E95451A3C2579A` |
| `data/db/people_db.dat` | `200,489,771 B` | `F5633C3B6E40CF99DCCDD4676660A96AE827427FE801004B39FA2EE9976DBF0E` |
| `data/db/client_db.dat` (UNTOUCHED) | `25,319,238 B` | `0DCE3622320E11DAA6A8FE0666392A78405D928ED4155C36BF2FCAD7E34D57FB` |
| `fm2006_3d_viewer.exe` (UNTOUCHED) | `1,179,136 B` | `46E7ED765591B946EB609A815541C1E20E2E57C7E1EB10AF85586326C9E9D9CD` |
