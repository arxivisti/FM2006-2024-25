# FM 2006 (2024/25) — Modern Conversion Mod (`v0.2.0-beta.2` Modern Formats & `Beta 0.1.33` Stable)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt modern world database, a patched Large-Address-Aware executable (`fm2006_2024.exe`), a high-performance C++ runtime hook & speedup library (`fm2006_speedup.dll`), **full modern 2024/25+ tournament formats** (`v0.2.0-beta.2`), **VAR v2** broadcast checks, a hardware-accelerated **HD 2D++** renderer with **30 iconic real stadiums + 50 regional stadium variations**, a standalone **64-bit DirectX 11 PBR 3D Match Viewer** (`fm2006_3d_viewer.exe`), and a modern widescreen skin (`fm2006_modern_wide`).

---

## Choose Your Track: `v0.2.0-beta.2` (Experimental) vs `Beta 0.1.33` (Stable)

| Release Track | Status | Format | Best For |
|---|---|---|---|
| **[`v0.2.0-beta.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.2)** *(Hotfix over [`v0.2.0-beta.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.1) — `700 KB` patch)* | **Pre-release (Experimental)** | **Modern 2024/25+ Formats:** UCL-36, UEL-36, UECL-36, WC-48, Euro-24, Multi-Host (2–3+), VAR v2, Global B-Teams, 2024/25 FIFA Rankings | Players who want full modern European League Phases, 48-team World Cup, 24-team Euro, and VAR v2 out of the box (holiday-tested to 2030, active-league Eurocups fixed, **`56/56`** x86 tests PASS) |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Update + Core Base)* | **Stable (`Latest`)** | **Classic FM 2006 Formats:** traditional UCL/UEL group stages, 32-team WC, 16-team Euro | Players who prefer classic 2006 tournament structures with the 2024/25 database, modern economy, HD 2D++ & speedups |

---

## What's New in `v0.2.0-beta.2` (Experimental / Pre-release)

All modern tournament formats run directly on FM 2006 `6.0.2f72973`'s native stage/competition engine — **zero new C++ engine classes and zero `.exe`/`.dat` format breaks**:

- **UEFA Champions League (36 teams, 8-match League Phase):** 6-pot Eulerian-oriented Swiss schedule (`4H + 4A`, `0` same-nation clashes, max `2` opponents per nation), Top 8 advance directly to Round of 16, places 9–24 play two-legged knockout play-offs → R16.
- **UEFA Europa League (36 teams, 8-match League Phase):** full qualifying rounds + 36-team 8-match League Phase + Top 8 direct / 9–24 play-offs → R16.
- **UEFA Conference League (36 teams, 6-match League Phase):** full 3rd-tier European competition on slot `1301398` (original English title preserved), qualifying rounds + 36-team 6-match League Phase (`3H + 3A`) + Top 8 direct / 9–24 play-offs → R16.
- **Modern 3-Tier European Linkage & Access List:** qualification-only drop-downs (`UCL → UEL → UECL`), **zero** League Phase drop-downs, 55-association UEFA coefficient quotas & seeding, 2 European Performance Spots (EPS), strict Liechtenstein rule (`0 UCL / 0 UEL / 1 UECL`), and calibrated 3-tier prize money & TV pool (`[EuroPrizes]`).
- **FIFA World Cup (48 teams):** 12 groups of 4 + 8 best 3rd-placed teams + Round of 32 knockout bracket (`495/495` rematch-free combinations).
- **UEFA Euro (24 teams):** 6 groups of 4 + 4 best 3rd-placed teams + Round of 16 knockout bracket (`15/15` official UEFA R16 combinations).
- **Multi-Host Support (2–3+ host nations):** automatic host qualification for co-hosts (WC 2026, Euro 2028, WC 2030), venue/match distribution across host stadiums, and clean rollover into future cycles.
- **VAR v2 (`[VAR]`, Module 24):** broadcast-style VAR checks & verdicts directly over HD 2D++ (including IFAB 2nd-yellow protocol from `2026-07-01`) with **0% impact on match calculation determinism**; skip via `Enter` or LMB on banner.
- **Global B-Teams Engine (`[BTeams]`), 30 Iconic Real Stadiums in HD 2D++ (`F9`), & 2024/25 FIFA World Rankings (`[FifaRanking]`).**
- **Stability & Verification:**
  - **Holiday-tested up to 2030** across multiple full UCL/UEL/UECL-36, UEFA Euro U-21 (16 teams + QF/SF/Final), Euro-24, and WC-48 cycles (`0` `VEH_GUARDED` faults, steady ~580–615 MB RAM).
  - Fixed **Euro U-21 (`150783`)** qualification/fill & knockout stages, **`.cmt` RAM-disk** calendar-rollover ABA aliasing (`fixtures_2025 → fixtures_2026`), and a **vanilla Sports Interactive 2006 crash** (`CLUB_FINANCE_BASE::calc_wage_budget` at `0x008ABFA2`, NULL-division dereference on July 1 transfers for clubs without a domestic league) via a clean 34-byte RAM guard.
  - **`v0.2.0-beta.2` Hotfix:** fixed active playable league clubs (England, Spain, Italy, Germany, France, Ukraine, etc.) vanishing from UCL-36 / UEL-36 / UECL-36 (`COMP_ACTIVE` stores 0-based level at `[+0xB8]` via `vtable[+0xF4]`, while `[+0x74]` stays `0xFF`) + fixed 4 sibling active-league readers (VAR v2, BTeams, DynamicLeagueRep, league audit).
  - Verified **`56/56` automated x86 tests PASS** & **`30/30` DB integrity diagnostics PASS (`0 UID drift`)**.
  - **3D Viewer note:** bundles the current **stable 64-bit DX11 3D Match Viewer (`F10`)**. A next-gen experimental Godot 3D Viewer is in separate development and will release later.

---

## Core Foundation (Included in Both `Beta 0.1.33` & `v0.2.0-beta.2`)

- **Modern 2024/25 World Database:** Germany down to **D6 Verbandsliga** (`D1..D4` + `D5` Oberliga ×14 + `D6` Verbandsliga ×35 + native 2-leg playoffs), **Ukraine Druha Liha A/B** (`10 + 10` + amateur promotion lottery + FC Druzhba Myrivka), **Russia June 2024** autumn–spring start + Eurocups + Season 2+ rollover (`21` binary patches), Serbia rebuilt, 205 playable nations, **323** European clubs with official 2019/20–2023/24 UEFA 5-year coefficients across 55/55 nations, bidirectional **Dynamic League Reputation** (`[DynamicLeagueRep]`).
- **Modern Economy, `FinanceSync` & Universal `×2.80` Currency Scaling (`[CurrencyScale]`):** scales all **53** selectable UI currencies identically (GBP, EUR, USD, RUB, PLN, JPY, etc.) with exact rounded reverse input (`0x00C6C750`) and native internal cross-currency invariance (`Haaland ~€118M / ~£81M`, top wages `€270k–€320k/wk`, `0/24` 4-season insolvencies).
- **HD 2D++ Broadcast Renderer (`F9`):** Direct2D hardware-accelerated 60–144 FPS pitch with **30 iconic real stadiums** (`v0.2`) + **50 regional stadium variations across 12 geographic regions** (`~1.34 ms/frame`, `0` steady rebuilds, `0` COM leaks).
- **Massive Engine Speedups (DLL v51 → v58):**
  - **Game Launch (`689k`-file graphics pack):** `~171.3 s → 3.18–3.21 s` (**`53.8×` faster**) via O(1) `ShadowHashIndex + fmix32` on `STRING_POOL` and `SYM_MAP` (`100.1M → 26` startup string comparisons) + `FindFirstFileExW`.
  - **New Game Creation (Large DB, 206 leagues):** `698.88 s → 190.85 s` (**`3.66×` faster**; core DB + `lang_db.dat ×4` loads in **`~6.5 s`**, **`32×–54×` faster** via `256 MB` read-only `MapViewOfFile`).
  - **Weekly Simulation (33 active nations, Large DB):** `420–449 s → 121–196 s` CPU (**`2.5×–3.5×` faster**, **`-110..170 MB` RAM**) via L3-resident flat AI transfer & staff bucket indexes (`87–92%` L3 skip), coherent `.cmt` R/W + `"rb"` RAM-disk (**`18,854×` R/W** / **`696.7×` `"rb"`**), SIMD `zlib-ng` level-1 saving (~1 s), and SSE2 2D alpha blitters.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

---

## Download

| Package | Contents | Download |
|---|---|---|
| **`v0.2.0-beta.2` Hotfix** *(Required small patch over `v0.2.0-beta.1`)* | **Drop-in DLL hotfix (`715 KB` zip):** updated `fm2006_speedup.dll` fixing clubs from active playable leagues disappearing from UCL/UEL/UECL-36 + VAR/BTeams active-comp fix (`56/56` PASS, SHA-256 `1C0CC07F3B717F55…`) | [`FM2006_2024_25_v0.2.0-beta.2_Hotfix.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.2) in [v0.2.0-beta.2 pre-release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.2) |
| **`v0.2.0-beta.1` (Experimental — Plug-and-Play All-in-One Base)** | **Everything in 1 archive:** `fm2006_2024.exe`, `fm2006_speedup.dll`, pre-configured `fm2006_speedup.ini`, stable DX11 `fm2006_3d_viewer.exe`, full DB `.dat`/`.lnc`, HD 2D++ assets, `fm2006_modern_wide` skin (`140.33 MB` zip) — *then apply `v0.2.0-beta.2` Hotfix above!* | [`FM2006_2024_25_v0.2.0-beta.1.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.1) in [v0.2.0-beta.1 pre-release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.1) |
| **`Beta 0.1.33` (Stable `Latest`, Classic Formats)** | Complete Beta 0.1.33 database (`data/db/*.dat` + `lnc/all/*.lnc`), `fm2006_speedup.dll` v62, `fm2006_speedup.ini`, DX11 `fm2006_3d_viewer.exe`, 2D broadcast nets & Druzhba crests (`127.09 MB` zip) — install over Base Core | [`FM2006_2024_25_Beta_0.1.33.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) in [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) |
| **Base Core** *(only needed for first-time `Beta 0.1.33` install)* | Patched `fm2006_2024.exe`, `fm2006_modern_wide` skin, `assets/player_appearance.bin`, match events & German D1–D6 logos (`139.55 MB` zip) — *already bundled inside `v0.2.0-beta.1`!* | [`FM2006_2024_Beta0.1.31_Core.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) in [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Graphics Pack (optional)** | Faces, club/competition logos, kits, stadiums, city & trophy pictures (~17.9 GB, multi-part zip) | [FEX.NET folder](https://fex.net/uk/s/dde1cs5); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation guide: [INSTALL_EN.md](INSTALL_EN.md). Full changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md). Engineering audit: [DEV_REPORT.md](DEV_REPORT.md).

---

## Match Controls & Hotkeys

All modern match features can be toggled live without restarting FM 2006:

| Key | Action |
|---|---|
| **`F9`** | Toggle **HD 2D++** (Direct2D 60–144 FPS, 30 iconic + 50 regional stadiums) ↔ native FM 2006 2D pitch |
| **`F10`** or **`Ctrl+F9`** | Toggle **64-bit DX11 3D Match Viewer** (`fm2006_3d_viewer.exe`) ↔ 2D pitch |
| **`C`** or **`F11`** | Cycle 3D camera angles (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*) |
| **`F12`** | Cycle 3D lighting mode (*Auto Real Time*, *Daylight*, *Golden Dusk*, *Night Floodlights*) |
| **`Enter`** or **Left-Click on VAR banner** | Skip active **VAR v2** check (`Space` stays dedicated to FM match pause) |

Every runtime module (`[ModernFormats]`, `[VAR]`, `[EuroPrizes]`, `[FifaRanking]`, `[BTeams]`, `[CurrencyScale]`, `[FinanceSync]`, `[Match3D]`, `[HD2D]`, `[Speedup]`, `[CompAudit]`, `[DynamicLeagueRep]`, `[BalanceHooks]`) can be tuned or individually disabled in `fm2006_speedup.ini`.

---

## Screenshots

### VAR v2 Broadcast System (`v0.2.0-beta.1`, Module 24)

Real Direct2D broadcast overlays rendered live over HD 2D++ (including Quick vs Extended checks, offside/foul verdicts, and IFAB 2026+ second-yellow VAR protocol — 0% impact on match engine calculation):

<p align="center">
<img src="docs/screenshots/var_v2/var_v2_extended_check.png" alt="VAR v2 Extended Check — Possible Foul in Build-Up (Click / Enter to skip)" width="49%">
<img src="docs/screenshots/var_v2/var_v2_verdict_goal_stands.png" alt="VAR v2 Verdict — Goal Stands" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/var_v2/var_v2_verdict_no_goal_offside.png" alt="VAR v2 Verdict — No Goal (Offside)" width="49%">
<img src="docs/screenshots/var_v2/var_v2_verdict_second_yellow.png" alt="VAR v2 Verdict — Red Card (2nd Yellow, IFAB 2026+ protocol)" width="49%">
</p>

### HD 2D++ Visual Upgrade — 30 Iconic Real Stadiums & 50 Regional Variations across 12 Regions

Real offscreen Direct2D GPU captures directly from `fm2006_speedup.dll` (`~1.34 ms/frame`, `0` steady-state rebuilds, `0` COM leaks):

<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_0_galicia_village.png" alt="Variant #0 — Galicia / Carpathian Village Meadow (1,800 cap, Austro-Galician brick stand, Carpathian spruce treeline)" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_1_galicia_lviv.png" alt="Variant #28 — Galicia / Lviv Modern Pro Arena (34,915 cap, Arena Lviv chamfered bowl, roof trusses)" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_2_british_cathedral.png" alt="Variant #42 — British Cathedral 4-Wall Super-Arena (61,276 cap, tight 2-tier red-brick fortress)" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_3_mediterranean.png" alt="Variant #21 — Mediterranean Sunlit Limestone Horseshoe (14,800 cap, warm travertine concrete, sunlit diagonal turf, cypress row)" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/hd2d_v60/v60_4_dach_oberliga.png" alt="Variant #6 — DACH Alpine Oberliga Pine Ground (2,300 cap, rural gravel apron, covered twin stands, Alpine pine treeline)" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_5_balkan_cauldron.png" alt="Variant #37 — Balkan Steep Derby Cauldron (32,710 cap, perimeter moat barrier, sandstone terraces, wall-to-wall ultras banners)" width="49%">
</p>

### 64-bit DirectX 11 PBR 3D Match Viewer (`F10`)

<p align="center">
<img src="screenshots/16_match_3d_daylight_modern.png" alt="3D Match Viewer: Daylight Modern Bowl Arena, 2048x2048 PBR turf, 32-bone players" width="49%">
<img src="screenshots/17_match_3d_evening_provincial.png" alt="3D Match Viewer: 19:30 Twilight Provincial Ground with organic trees and glowing cottages" width="49%">
</p>
<p align="center">
<img src="screenshots/18_match_3d_night_rain_behind_goal.png" alt="3D Match Viewer: Night floodlights, heavy rain, wet turf reflections and Behind-Goal camera" width="49%">
<img src="screenshots/19_match_hd2d_v49.png" alt="HD 2D++ broadcast pitch overview" width="49%">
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

- **English:** [INSTALL_EN.md](INSTALL_EN.md) · [CHANGELOG_EN.md](CHANGELOG_EN.md) · [DEV_REPORT.md](DEV_REPORT.md) · [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) · [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) · [LICENSE.md](LICENSE.md)
- **Русский:** [README_RU.md](README_RU.md) · [INSTALL_RU.md](INSTALL_RU.md) · [CHANGELOG_RU.md](CHANGELOG_RU.md) · [GRAPHICS_INSTALL_RU.md](GRAPHICS_INSTALL_RU.md)
- **Visual showcases:** `docs/screenshots/var_v2/` (VAR v2 overlays) · `docs/screenshots/hd2d_v60/` (HD 2D++ regional stadium renders) · `screenshots/` (3D DX11 & UI captures)

## Requirements

- A clean install of Football Manager 2006 **`6.0.2f72973`**.
- **Windows 10 or 11 (64-bit recommended).**
  - The core game (`fm2006_2024.exe` + `fm2006_speedup.dll` + HD 2D++ + VAR v2) runs on both 32-bit and 64-bit Windows.
  - The optional **3D Match Viewer** (`fm2006_3d_viewer.exe`) requires **64-bit Windows** and a **DirectX 11**-capable GPU.
- About 600 MB of free disk space for the core files (plus ≈17.9 GB if you install the optional graphics pack).
- The patched executable is Large-Address-Aware (up to 4 GB RAM on 64-bit Windows).
