# FM 2006 (2024/25) — Modern Conversion Mod (`v0.3.0-beta.3` Modern Formats & `Beta 0.1.33` Stable)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt modern world database, a patched Large-Address-Aware executable (`fm2006_2024.exe`), a high-performance C++ runtime hook & speedup library (`fm2006_speedup.dll`), **full modern 2024/25+ tournament formats** (`v0.3.0-beta.3`), **Living World** inactive league & cup simulation with Club Honours, **VAR v2** broadcast checks, a hardware-accelerated **HD 2D++ (`F9`)** renderer with **30 iconic real stadiums + 50 regional stadium variations**, and a modern widescreen skin (`fm2006_modern_wide`).

---

## Choose Your Track: `v0.3.0-beta.3` (Experimental) vs `Beta 0.1.33` (Stable)

| Release Track | Status | Format | Best For |
|---|---|---|---|
| **[`v0.3.0-beta.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.3.0-beta.3)** *(Plug-and-Play All-in-One ZIP — **HD 2D++ Only**)* | **Pre-release (Experimental)** | **Modern 2024/25+ Formats + Living World:** UCL-36, UEL-36, UECL-36 (4/4/4 qual + drop-down cascade, zero-deadlock Swiss), WC-48, Euro-24, Multi-Host, Living World (`[InactiveLeagueSim]`), VAR v2, Global B-Teams, Clickable NT Staff, HD 2D++ Yard×10 geometry | Players who want full modern European League Phases & qualifying, Living World inactive leagues/trophies, WC-48, Euro-24, VAR v2, and **HD 2D++ (`F9`)** out of the box (**`64/64`** x86 tests PASS, **`0` CRITICAL** over 15-season multi-seed audit, **`0 UID drift`**) |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Update + Core Base)* | **Stable (`Latest`)** | **Classic FM 2006 Formats:** traditional UCL/UEL group stages, 32-team WC, 16-team Euro | Players who prefer classic 2006 tournament structures with the 2024/25 database, modern economy, HD 2D++ & speedups |

---

## What's New in `v0.3.0-beta.3` (Experimental / Pre-release — HD 2D++ Only)

All modern tournament formats run directly on FM 2006 `6.0.2f72973`'s native stage/competition engine — **zero new C++ engine classes and zero `.exe`/`.dat` format breaks**:

- **HD 2D++ Only (`F9`, 3D Viewer Compiled Out):**
  - 3D Match Viewer is intentionally **compiled out (`FM2006_NO_3D_BUILD=1`)** and excluded from `v0.3.0-beta.3` for maximum stability, smaller download size, and zero background process/SHM overhead.
  - **HD 2D++ Geometry Fixes (0% Match Engine changes):** exact binary-verified FM 2006 Imperial Yard×10 penalty box (`180×220`, `0.0000 px` projection error across all stadium sizes — GK handling line 100% synced!), corner takers always visible on all 4 corners, and goal-in-net ball containment with free flight for wide & over-crossbar shots.
- **Living World (`[InactiveLeagueSim]`, Module 32):**
  - Calibrated simulation of unplayable **Top Divisions**, **Main National Cups**, **Active League Cups**, and **Active Super Cups** before Eurocup draws (`< 10 ms/season`), updating native Competition Past Winners **AND Club Honours (Trophies)** with full `.fm` save/load persistence.
  - Proper **Spring–Autumn** calendar recording (`12/12` UEFA nations, June 15 → `yr-1`), calibrated upsets (`4%` reference league / `22.9%` live cups / `29%` League Cup), European Hangover, Consolidation, and 30-season anti-inflation (`±2%`). Never touches active playable leagues or abolished cups.
- **2024/25 UEFA Champions League / Europa League / Conference League (`36` teams each):**
  - Full **4/4/4 qualifying ladders** (`Q1→Q2→Q3→PO`) on exact weekdays (**Tue/Wed UCL**, **Thu UEL/UECL**, `0` Mondays/Sundays/September qual), live **drop-down cascade** (`UCL→UEL→UECL`; strictly only `12` UEL PO losers drop to UECL LP), guaranteed 36-club **UCL League Phase (`vt[69]`)**, and strict Thursday `MD1–MD8` (UEL) & `MD1–MD6` (UECL) calendars (`>=7d` gap across 2024..2099).
  - `4×9` pots (UCL/UEL) & `6×6` pots (UECL) with upgraded **zero-deadlock Swiss solver** (**`0 / 5,000`** dense stress failures, worst-case `38.28 ms`), `SuspendRussianClubsUEFA=1` (`54` active associations; set `0` to restore), strict Liechtenstein rule (`0 UCL / 0 UEL / 1 UECL`), and all **6 UEFA geopolitical exclusions** (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`).
- **FIFA World Cup (48 teams), UEFA Euro (24 teams) & Clickable NT Staff:**
  - Live WCQ standings (`100100..100105`), 4-pot confederation-balanced `12×4` draw (`UEFA<=2`, others `<=1`, `0` violations), exact WC-48 & Euro-24 calendars (`495/495` R32 & `15/15` R16 rematch-free brackets), fixed Euro Qualifying `Pl` badge, and **Clickable National Team Staff (`keep_nt_staff=1`)** preserving active coaches/scouts/physios across all ~230 nations.
- **Database & League Pyramid Polish (`0 UID drift`, `25/25` `fm2006_diag.py` PASS):**
  - Fixed `"Double Marseille"` (`865 Olympique Lyonnais`, `866 Olympique de Marseille`) & `0` duplicate club names worldwide, updated Season 1 2023/24 standings across **359 clubs in Top-23 European leagues**, restored **Netherlands D2** (`Jong Ajax`, `Jong PSV`, `Jong AZ`, `Jong FC Utrecht` + `AGOVV` extinct), and fixed **Serbia D2** (`5776050 Prva liga Srbija`).
- **Verification:** **`64/64` x86 unit tests PASS**, **`5,000/5,000` dense Swiss stress PASS**, **15-season multi-seed Reference CMD Harness (`0` CRITICAL, `7/7` negative detectors, byte-identical determinism)**, **`25/25` DB integrity checks PASS (`0 UID drift`)**.

---

## Core Foundation (Included in Both `Beta 0.1.33` & `v0.3.0-beta.3`)

- **Modern 2024/25 World Database:** Germany down to **D6 Verbandsliga** (`D1..D4` + `D5` Oberliga ×14 + `D6` Verbandsliga ×35 + native 2-leg playoffs), **Ukraine Druha Liha A/B** (`10 + 10` + amateur promotion lottery + FC Druzhba Myrivka), **Russia June 2024** autumn–spring start + Eurocups + Season 2+ rollover (`21` binary patches), Serbia rebuilt (`Prva liga Srbija 5776050`), 205 playable nations, **323** European clubs with official UEFA 5-year coefficients across 55/55 nations, bidirectional **Dynamic League Reputation** (`[DynamicLeagueRep]`).
- **Modern Economy, `FinanceSync` & Universal `×2.80` Currency Scaling (`[CurrencyScale]`):** scales all **53** selectable UI currencies identically (GBP, EUR, USD, RUB, PLN, JPY, etc.) with exact rounded reverse input (`0x00C6C750`) and native internal cross-currency invariance (`Haaland ~€118M / ~£81M`, top wages `€270k–€320k/wk`, `0` insolvencies across 15-season multi-seed verification).
- **HD 2D++ Broadcast Renderer (`F9`):** Direct2D hardware-accelerated 60–144 FPS pitch with **30 iconic real stadiums** + **50 regional stadium variations across 12 geographic regions** (`~1.4–2.2 ms/frame`, `0` steady rebuilds, `0` COM leaks).
- **Massive Engine Speedups (DLL v51 → v58+):**
  - **Game Launch (`689k`-file graphics pack):** `~171.3 s → 3.18–3.21 s` (**`53.8×` faster**) via O(1) `ShadowHashIndex + fmix32` on `STRING_POOL` and `SYM_MAP` + `FindFirstFileExW`.
  - **New Game Creation (Large DB, 206 leagues):** `698.88 s → 190.85 s` (**`3.66×` faster**; core DB + `lang_db.dat ×4` loads in **`~6.5 s`** via `256 MB` read-only `MapViewOfFile`).
  - **Weekly Simulation (33 active nations, Large DB):** **`2.5×–3.5×` faster** (`-110..170 MB` RAM) via L3-resident flat AI transfer & staff bucket indexes, coherent `.cmt` RAM-disk, SIMD `zlib-ng` level-1 saving (~1 s), and SSE2 2D alpha blitters.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

---

## Download

| Package | Contents | Download |
|---|---|---|
| **`v0.3.0-beta.3` (Experimental — Plug-and-Play All-in-One, HD 2D++ Only)** | **Everything in 1 archive:** `fm2006_2024.exe`, NO-3D `fm2006_speedup.dll` (`64/64` PASS), pre-configured `fm2006_speedup.ini`, full polished DB `.dat`/`.lnc`, HD 2D++ assets & `fm2006_modern_wide` skin *(no 3D viewer)* | [`FM2006_2024_25_v0.3.0-beta.3.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.3.0-beta.3) in [v0.3.0-beta.3 pre-release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.3.0-beta.3) |
| **`Beta 0.1.33` (Stable `Latest`, Classic Formats)** | Complete Beta 0.1.33 database (`data/db/*.dat` + `lnc/all/*.lnc`), `fm2006_speedup.dll` v62, `fm2006_speedup.ini`, 2D broadcast nets & Druzhba crests (`127.09 MB` zip) — install over Base Core | [`FM2006_2024_25_Beta_0.1.33.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) in [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) |
| **Base Core** *(only needed for first-time `Beta 0.1.33` install)* | Patched `fm2006_2024.exe`, `fm2006_modern_wide` skin, match events & German D1–D6 logos (`139.55 MB` zip) — *already bundled inside `v0.3.0-beta.3`!* | [`FM2006_2024_Beta0.1.31_Core.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) in [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Graphics Pack (optional)** | Faces, club/competition logos, kits, stadiums, city & trophy pictures (~17.9 GB, multi-part zip) | [FEX.NET folder](https://fex.net/uk/s/dde1cs5); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation guide: [INSTALL_EN.md](INSTALL_EN.md). Full changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md). Engineering audit: [DEV_REPORT.md](DEV_REPORT.md).

---

## Match Controls & Hotkeys (`v0.3.0-beta.3`)

| Key | Action |
|---|---|
| **`F9`** | Toggle **HD 2D++** (Direct2D 60–144 FPS, 30 iconic + 50 regional stadiums, exact Yard×10 pitch) ↔ native FM 2006 2D pitch |
| **`Enter`** or **Left-Click on VAR banner** | Skip active **VAR v2** check (`Space` stays dedicated to FM match pause) |

Every runtime module (`[InactiveLeagueSim]`, `[ModernFormats]`, `[VAR]`, `[EuroPrizes]`, `[FifaRanking]`, `[BTeams]`, `[CurrencyScale]`, `[FinanceSync]`, `[HD2D]`, `[Speedup]`, `[CompAudit]`, `[DynamicLeagueRep]`, `[BalanceHooks]`) can be tuned or individually disabled in `fm2006_speedup.ini`.

---

## Screenshots

### VAR v2 Broadcast System (Module 24)

Real Direct2D broadcast overlays rendered live over HD 2D++ (including Quick vs Extended checks, offside/foul verdicts, and IFAB 2026+ second-yellow VAR protocol — 0% impact on match engine calculation):

<p align="center">
<img src="docs/screenshots/var_v2/var_v2_extended_check.png" alt="VAR v2 Extended Check — Possible Foul in Build-Up (Click / Enter to skip)" width="49%">
<img src="docs/screenshots/var_v2/var_v2_verdict_goal_stands.png" alt="VAR v2 Verdict — Goal Stands" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/var_v2/var_v2_verdict_no_goal_offside.png" alt="VAR v2 Verdict — No Goal (Offside)" width="49%">
<img src="docs/screenshots/var_v2/var_v2_verdict_second_yellow.png" alt="VAR v2 Verdict — Red Card (2nd Yellow, IFAB 2026+ protocol)" width="49%">
</p>

### HD 2D++ Broadcast Renderer — 30 Iconic Real Stadiums & 50 Regional Variations across 12 Regions

Real offscreen Direct2D GPU captures directly from `fm2006_speedup.dll` (`~1.4 ms/frame`, `0` steady-state rebuilds, `0` COM leaks):

<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_0_galicia_village.png" alt="Variant #0 — Galicia / Carpathian Village Meadow" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_1_galicia_lviv.png" alt="Variant #28 — Galicia / Lviv Modern Pro Arena" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_2_british_cathedral.png" alt="Variant #42 — British Cathedral 4-Wall Super-Arena" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_3_mediterranean.png" alt="Variant #21 — Mediterranean Sunlit Limestone Horseshoe" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_4_dach_oberliga.png" alt="Variant #6 — DACH Alpine Oberliga Pine Ground" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_5_balkan_cauldron.png" alt="Variant #37 — Balkan Steep Derby Cauldron" width="49%">
</p>

### Interface, Database & Competitions

Taken with the graphics pack installed, 1920×1080, skin `fm2006_modern_wide`.

<p align="center">
<img src="screenshots/01_manager_home.png" alt="Manager home" width="100%">
</p>

**Clubs and players**
<p align="center">
<img src="screenshots/03_club_info_liverpool.png" alt="Club information with trophies, stadium, city and kits" width="49%">
<img src="screenshots/04_player_profile_haaland.png" alt="Player profile with face" width="49%">
</p>
<p align="center">
<img src="screenshots/05_player_history_haaland.png" alt="Player history" width="49%">
<img src="screenshots/06_squad_liverpool.png" alt="Squad screen" width="49%">
</p>

**Squad, tactics and league table**
<p align="center">
<img src="screenshots/08_tactics_man_city.png" alt="Tactics" width="49%">
<img src="screenshots/07_league_table_premier_league.png" alt="Premier League table" width="49%">
</p>
<p align="center">
<img src="screenshots/19_match_hd2d_v49.png" alt="HD 2D++ broadcast pitch overview" width="49%">
<img src="screenshots/15_game_info_version.png" alt="Game info and version" width="49%">
</p>

**Match day & competitions**
<p align="center">
<img src="screenshots/09_match_2d_ucl_final.png" alt="2D match engine" width="49%">
<img src="screenshots/10_match_result_ucl_final.png" alt="Match result" width="49%">
</p>
<p align="center">
<img src="screenshots/02_new_game_nations.png" alt="New game: nation list, start date June 2024" width="49%">
<img src="screenshots/11_champions_league_qualifying.png" alt="Champions League qualifying with Montenegro, Kosovo and Gibraltar" width="49%">
</p>
<p align="center">
<img src="screenshots/12_world_cup_qualifying_uefa.png" alt="World Cup qualifying (UEFA)" width="49%">
<img src="screenshots/13_montenegro_league.png" alt="Montenegrin First League" width="49%">
</p>
<p align="center">
<img src="screenshots/14_tonga_league.png" alt="Tonga league" width="49%">
</p>

---

## Repository Structure & Documentation

- **English:** [INSTALL_EN.md](INSTALL_EN.md) · [CHANGELOG_EN.md](CHANGELOG_EN.md) · [DEV_REPORT.md](DEV_REPORT.md) · [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) · [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt) · [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) · [LICENSE.md](LICENSE.md)
- **Русский:** [README_RU.md](README_RU.md) · [INSTALL_RU.md](INSTALL_RU.md) · [CHANGELOG_RU.md](CHANGELOG_RU.md) · [GRAPHICS_INSTALL_RU.md](GRAPHICS_INSTALL_RU.md)
- **Visual showcases:** `docs/screenshots/var_v2/` (VAR v2 overlays) · `docs/screenshots/hd2d_v60/` (HD 2D++ regional stadium renders) · `screenshots/` (HD 2D++ & UI captures)

## Requirements

- A clean install of Football Manager 2006 **`6.0.2f72973`**.
- **Windows 10 or 11** (32-bit or 64-bit; 64-bit recommended for Large-Address-Aware 4 GB RAM).
- About 500 MB of free disk space for the core files (plus ≈17.9 GB if you install the optional graphics pack).
