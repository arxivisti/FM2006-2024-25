# FM 2006 (2024/25) — Modern Conversion Mod (`v0.4.1.5` HD 2D++ & `Beta 0.1.33` Stable)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) · Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt & polished modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves), a Large-Address-Aware executable (`fm2006_2024.exe`), a fully open-source **CC0 1.0** C++ runtime hook & speedup library (`fm2006_speedup.dll`), **Direct2D MatchAnalytics** (live xG, Shot Map, GPU Heatmaps, Pass Network, PPDA, `1600×960` PNG reports), **Turbo Instant Result** with smart native auto-subs, **live 5-in-3 substitution slots & UEFA Homegrown registration**, **HiDPI scaling up to 4K/8K & Save Fortress**, **modern 2024/25+ tournament formats** (UCL/UEL/UECL-36, WC-48 with Sunday Finals & neutral host stadiums, Euro-24+), **Living World** inactive leagues/trophies, **4× faster sprite-cached HD 2D++ (`F9`, `~1.0 ms` goal replays)**, and **`fm2006_modern_wide v3.2`** (3 themes + WCAG header contrast).

---

## Choose Your Track: `v0.4.1.5` (Latest Modern Suite) vs `Beta 0.1.33` (Classic Formats)

| Release Track | Status | Format | Best For |
|---|---|---|---|
| **[`v0.4.1.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.5)** *(Plug-and-Play All-in-One ZIP — **HD 2D++ Only**)* | **Latest** | **Full Modern Suite + Batch 2 & 3 Community Fixes:** Fixed 5-in-3 sub slot counter, WC-48/Euro-24 neutral host stadiums on ALL stages & Sunday Finals (2026–2042+), **4× faster GPU HD 2D++ goal replays (`0.997 ms` p50)**, `people_db.dat` DOB `-1d` (459k) + 22,383 unemployed staff/manager roles + 3,560 aging free agents calibrated, UEFA bottom-table `#51–#55` slots, Holland selectable, UECL History, MatchAnalytics, Turbo Instant Result + Auto-Subs, HiDPI + Save Fortress, Skin v3.2, Full CC0 `src/speedup/` | Players who want the complete, fastest and most accurate modern FM 2006 experience (**`127/127`** x86 tests PASS, **`4/4`** live harness PASS in `6.88s`, **`31/31`** DB audit PASS, **`0`** GDI/User/Handle leaks, **`0 UID drift`**) |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Update + Core Base)* | **Stable (Classic)** | **Classic FM 2006 Formats:** traditional UCL/UEL group stages, 32-team WC, 16-team Euro | Players who prefer classic 2006 tournament structures with the 2024/25 database, modern economy, HD 2D++ & speedups |

---

## What's New in `v0.4.1.5` (Community Bugfix Patch + HD 2D++ Goal Replay Optimization — Thanks to `BoldFatCat`!)

- **Live 5-in-3 Substitution Slots Fixed:** Fixed the slot counter sticking at `1/3` during *Only Commentary* / *Key Highlights* when `cur_slice` paused between minutes — now accurately tracks `36' (1/3) -> 45' HT (1/3 free) -> 72' (2/3) -> 85' (3/3)` and strictly blocks a 4th in-play window (`89'`).
- **World Cup 2026/2030+ & Euro 2024+ Neutral Host Stadiums on ALL Stages:** Hooked `FIXTURE_SCHEDULER::assign_stadium` (`0x00B4E730`, live `asgn=1`) and forced `neutral=1` + host-nation stadiums across every round (`Group Stage, R32, R16, QF, SF, 3rd Place Play-off, Final`) — `0` foreign home venues across `363` audited fixtures (`2026/2030/2034 + Euro 2028`).
- **WC-48 Sunday Finals & `>= 3d` Post-Group Gap (`2026..2042+`):** Fixed FM 2006's template-year anchor drift so every World Cup cycle guarantees `>= 3` days between Group Stage MD3 and R32, a **Saturday 3rd-Place Play-off**, and a **Sunday Final** (`2026: Sun Jul 19`, `2030: Sun Jul 21`, `2034: Sun Jul 16`, `2038: Sun Jul 18`, `2042: Sun Jul 20`).
- **4× Faster HD 2D++ Goal Replays (Sprite-Cached GPU Pipeline):** Latched `bench_side` (eliminating `144–172 ms` background rebuild spikes), added clean rewind/timecode-jump reset, and pre-baked tokens, shadows, surnames, rim pointers, 11-bucket stamina arcs, static goal canopies, scrolling weather tiles, and the Analytics Sidebar onto GPU bitmaps — dropping goal-replay frame time from **`4.176 ms p50 / 6.095 ms p95`** to **`0.997 ms p50 / 1.275 ms p95`** (`max 1.643 ms`, `0` rebuilds, `+0` GDI/USER leaks).
- **Database Polish (`people_db.dat`, `0 B` delta / `0 UID drift`) & UEFA Bottom Table:**
  - Shifted **`459,211`** FM24-imported birth dates by `-1 day` (exact DOBs for Messi, Mbappé, Haaland, Bellingham, Yamal, Rodri, Salah, Kane, Zidane, Mourinho, Conte, Flick, Lopetegui, etc.).
  - Restored **`22,383`** unemployed staff roles from FM24 (`8,234` Managers incl. Zidane/Mourinho/Conte/Flick, `7,792` Coaches, `3,346` Asst. Managers, `1,055` DoFs, `819` Scouts, `649` Physios).
  - Calibrated **`3,560`** aging unemployed free agents (`age 32+`, incl. `473` retired FM06 legends `38+` & Gareth Bale) so clubs stop chasing retired ghosts.
  - Restored UEFA Coefficients bottom-table (`#51–#55` & San Marino) qualifying slot display (`1 UCL Q1 + 2 UECL Q1` instead of `0`).
- **Full Verification:** **`127/127`** x86 DLL tests PASS, **`4/4`** live v0.4.1.5 harness PASS in `6.88s`, **`31/31`** DB audit PASS, **`0`** GDI/User/Handle leaks, **`62`** clean-room CC0 1.0 files in [`src/speedup/`](src/speedup/).

---

## Core Foundation (Included in `v0.4.1.5`, `v0.4.1.4`, `v0.4.1.3`, `v0.3.0-beta.3` & `Beta 0.1.33`)

- **Modern 2024/25 World Database:** Germany down to **D6 Verbandsliga** (`D1..D4` + `D5` Oberliga ×14 + `D6` Verbandsliga ×35 + native 2-leg playoffs), **Ukraine Druha Liha A/B** (`10 + 10` + amateur promotion lottery + FC Druzhba Myrivka), **Russia June 2024** autumn–spring start + Eurocups + Season 2+ rollover (`21` binary patches), Serbia rebuilt (`Prva liga Srbija 5776050`), 205 playable nations, **323** European clubs with official UEFA 5-year coefficients across 55/55 nations, bidirectional **Dynamic League Reputation** (`[DynamicLeagueRep]`).
- **Modern Economy, `FinanceSync` & Universal `×2.80` Currency Scaling (`[CurrencyScale]`):** scales all **53** selectable UI currencies identically (GBP, EUR, USD, RUB, PLN, JPY, etc.) with exact rounded reverse input (`0x00C6C750`) and native internal cross-currency invariance (`Haaland ~€118M / ~£81M`, top wages `€270k–€320k/wk`, `0` insolvencies across 15-season multi-seed verification).
- **HD 2D++ Broadcast Renderer (`F9`):** Direct2D hardware-accelerated 60–144 FPS pitch with **30 iconic real stadiums** + **50 regional stadium variations across 12 geographic regions** (`~1.0 ms/frame` p50 / `~1.3 ms` p95 sprite-cached pipeline, `0` steady rebuilds, `0` GDI/USER/COM leaks).
- **Massive Engine Speedups (DLL v51 → v58+):**
  - **Game Launch (`689k`-file graphics pack):** `~171.3 s → 3.18–3.21 s` (**`53.8×` faster**) via O(1) `ShadowHashIndex + fmix32` on `STRING_POOL` and `SYM_MAP` + `FindFirstFileExW`.
  - **New Game Creation (Large DB, 206 leagues):** `698.88 s → 190.85 s` (**`3.66×` faster**; core DB + `lang_db.dat ×4` loads in **`~6.5 s`** via `256 MB` read-only `MapViewOfFile`).
  - **Weekly Simulation (33 active nations, Large DB):** **`2.5×–3.5×` faster** (`-110..170 MB` RAM) via L3-resident flat AI transfer & staff bucket indexes, coherent `.cmt` RAM-disk, SIMD `zlib-ng` level-1 saving (~1 s), and SSE2 2D alpha blitters.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

---

## Download

| Package | Contents | Download |
|---|---|---|
| **`v0.4.1.5` (Latest — Plug-and-Play All-in-One, HD 2D++ Only)** | **Everything in 1 archive:** `fm2006_2024.exe`, NO-3D `fm2006_speedup.dll` (`127/127` PASS, `4/4` live harness PASS), clean `fm2006_speedup.ini` (`Mode=manager` default), fixed `people_db.dat` (459k DOBs, 22.3k staff roles, 3.5k aging agents, 29,022 PPMs) + `server_db.dat` (Holland selectable), 4× faster HD 2D++ goal replays (`~1.0 ms`), MatchAnalytics & `fm2006_modern_wide v3.2` *(no 3D viewer)* | [`FM2006_2024-25_v0.4.1.5_HD2D.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.5) in [v0.4.1.5 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.5) |
| **`v0.4.1.4` (Previous — Plug-and-Play All-in-One, HD 2D++ Only)** | **Everything in 1 archive:** `fm2006_2024.exe`, NO-3D `fm2006_speedup.dll` (`110/110` PASS, L6 `8/8` PASS), clean `fm2006_speedup.ini` (`Mode=manager` default), fixed DB `.dat` (Holland selectable, UECL history, 29,022 PPMs), HD 2D++ MatchAnalytics & `fm2006_modern_wide v3.2` *(no 3D viewer)* | [`FM2006_2024-25_v0.4.1.4_HD2D.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.4) in [v0.4.1.4 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.4) |
| **`v0.4.1.3` (Previous Pre-release — Plug-and-Play All-in-One, HD 2D++ Only)** | **Everything in 1 archive:** `fm2006_2024.exe`, NO-3D `fm2006_speedup.dll` (`89/89` PASS), clean `fm2006_speedup.ini`, full DB `.dat` (incl. 29,022 PPMs), HD 2D++ MatchAnalytics & `fm2006_modern_wide v3.2` (3 themes) *(no 3D viewer)* | [`FM2006_2024-25_v0.4.1.3_HD2D.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.3) in [v0.4.1.3 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.3) |
| **`v0.3.0-beta.3` (Experimental — Plug-and-Play All-in-One, HD 2D++ Only)** | **Everything in 1 archive:** `fm2006_2024.exe`, NO-3D `fm2006_speedup.dll` (`64/64` PASS), pre-configured `fm2006_speedup.ini`, full polished DB `.dat`/`.lnc`, HD 2D++ assets & `fm2006_modern_wide` skin *(no 3D viewer)* | [`FM2006_2024_25_v0.3.0-beta.3.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.3.0-beta.3) in [v0.3.0-beta.3 pre-release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.3.0-beta.3) |
| **`Beta 0.1.33` (Stable `Latest`, Classic Formats)** | Complete Beta 0.1.33 database (`data/db/*.dat` + `lnc/all/*.lnc`), `fm2006_speedup.dll` v62, `fm2006_speedup.ini`, 2D broadcast nets & Druzhba crests (`127.09 MB` zip) — install over Base Core | [`FM2006_2024_25_Beta_0.1.33.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) in [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) |
| **Base Core** *(only needed for first-time `Beta 0.1.33` install)* | Patched `fm2006_2024.exe`, `fm2006_modern_wide` skin, match events & German D1–D6 logos (`139.55 MB` zip) — *already bundled inside `v0.3.0-beta.3`!* | [`FM2006_2024_Beta0.1.31_Core.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) in [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Graphics Pack (optional)** | Faces, club/competition logos, kits, stadiums, city & trophy pictures (~17.9 GB, multi-part zip) | [FEX.NET folder](https://fex.net/uk/s/dde1cs5); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation guide: [INSTALL_EN.md](INSTALL_EN.md). Full changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md). Engineering audit: [DEV_REPORT.md](DEV_REPORT.md).

---

## Match Controls & Hotkeys (`v0.4.1.5`)

| Key / Control | Action |
|---|---|
| **`F9`** | Toggle **HD 2D++** (Direct2D 60–144 FPS sprite-cached renderer, `~1.0 ms` goal replays, 30 iconic + 50 regional stadiums, exact Yard×10 pitch) ↔ native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off → Shot Map → xG Timeline → GPU Heatmap → Pass Network) / switch Heatmap or Pass Network team & mode |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap (`Alt+LMB` on empty pitch resets to User Team) |
| **`F7`** / **`F8`** | Toggle Tactical Shape & Compactness lines (`F7`) / Live "As It Stands" Competition Table (`F8`) |
| **`Ctrl+Shift+S`** or **`[SAVE PNG]`** | Export `1600×960` Dark Broadcast PNG + JSON Post-Match Report to `screenshots\match_reports\` |
| **`Ctrl+Shift+I`** / **`[Instant Result]`** / **`[Skip to FT]`** | Open native Turbo **Instant Result** (`Play for Win` / `Defend` / `Rotate` + smart native auto-subs); press **`ESC`** to abort with 100% rollback |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (set `sharp_filter=0` in `[Display]` for maximum speed at 1440p/4K) |
| **`Enter`** or **LMB on VAR banner** | Skip active **VAR v2** check (`Space` stays dedicated to FM match pause) |

### v0.4.1.5 Key Checksums (SHA-256)

| File | SHA-256 |
|---|---|
| `fm2006_speedup.dll` | `84514AA308D0D151B6CDE6B26EA22FE603DD56E511B2EB0CEC6739699D439678` |
| `fm2006_speedup.ini` | `BB8DCDD53E04632644500BA1CFFDC1D0461E166F90FC972748F8E429E8AE66D4` |
| `fm2006_2024.exe` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |
| `data/db/server_db.dat` | `CF4B98F23B01B2D9304682C6BAFEA3E939212007686BB2060A8DB60E02F55547` |
| `data/db/people_db.dat` | `64881DE8BAB8DEFF2EB5DC269524501884C495B39CD8534CA5545D824B893AD3` |

### Highlights in `v0.4.1.x` — MatchAnalytics, Live UEFA Homegrown & White-Club Contrast

<p align="center">
<img src="docs/screenshots/v0413/v0413_01_header_instant_result.png" alt="WCAG White-Club Header Contrast, MatchAnalytics Sidebar & Turbo Instant Result" width="49%">
<img src="docs/screenshots/v0413/v0413_02_pass_network.png" alt="Direct2D MatchAnalytics Pass Network (11 Labeled Nodes)" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v0413/v0413_04_ucl_homegrown.png" alt="Live UEFA Champions League Registration — 9/4 Club-Trained & 11/8 Nation-Trained HG Counters" width="49%">
<img src="docs/screenshots/v0413/v0413_05_postmatch_report.png" alt="1600x960 Broadcast Post-Match Analytics PNG Export" width="49%">
</p>

Every runtime module (`[MatchAnalytics]`, `[InstantResult]`, `[MatchRules]`, `[Display]`, `[SaveArmor]`, `[Skin]`, `[MatchUI]`, `[MatchEngine]`, `[InactiveLeagueSim]`, `[ModernFormats]`, `[VAR]`, `[EuroPrizes]`, `[FifaRanking]`, `[BTeams]`, `[CurrencyScale]`, `[FinanceSync]`, `[HD2D]`, `[Speedup]`, `[CompAudit]`, `[DynamicLeagueRep]`, `[BalanceHooks]`) can be tuned or individually disabled in `fm2006_speedup.ini`. Full C++ source for `fm2006_speedup.dll` is open-source under **CC0 1.0** in [`src/speedup/`](src/speedup/).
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
