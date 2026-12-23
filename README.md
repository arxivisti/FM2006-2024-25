# FM 2006 (2024/25) — Beta 0.1.33 (DLL v62 + HD 2D++ 50 Stadiums & Modern Economy)

> English · Русский: [README_RU.md](README_RU.md)

> **NEW Experimental Pre-release — [`v0.2.0-beta.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.1) (Modern Tournament Formats):** Plug-and-play archive with **UCL-36 / UEL-36 / UECL-36 League Phases**, **48-team World Cup**, **24-team Euro**, **Multi-Host support (2–3+ hosts)**, **VAR v2**, **Global B-Teams**, **2024/25 FIFA Rankings**, **55/55 x86 tests PASS**, holiday-tested to 2030 (including vanilla `0x008ABFA2` crash fix, Euro U-21 & `.cmt` RAM-disk fixes, stable DX11 3D Viewer). Stable **`Beta 0.1.33`** remains `Latest` for classic formats.

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** season: a rebuilt modern world database, a patched executable (`fm2006_2024.exe`), a runtime hook & engine-speedup library (`fm2006_speedup.dll` **v62**), a standalone **64-bit DirectX 11 PBR 3D Match Viewer** (`fm2006_3d_viewer.exe`), a hardware-accelerated **HD 2D++** match renderer with **50 regional stadium variations**, and a modern widescreen skin (`fm2006_modern_wide`).

**New in Beta 0.1.33 (DLL v60 → v62):**
- **Russia Autumn–Spring Start, Eurocups & Season 2+ Rollover (DLL v60–v61):** patched `RUS_TR_setup_windows (0x00BAB0F0)` (`21` binary patches in `russia_pyramid.h`) so New Game offers **`Russia (June 2024)`** instead of broken legacy February 2024/2025 starts — UCL, UEL, Intertoto, Super Cup, RPL (16), and FNL (18) launch cleanly from Season 1 and roll over smoothly into Season 2+ (including Save Load via `rus_refresh_flags()`). Eliminated **11,336 → 0** leaked foreign `Regional Divisions` (`n184`) and repaired **18,441 → 0** players missing natural positions (`max(pos15) < 10`, strictly in-place, `0 UID drift`).
- **UEFA 5-Year Club Coefficients — Variant A (DLL v61):** cleared all **380** obsolete 2000–2005 `+0x190` club coefficient blocks and embedded official **2019/20–2023/24** 5-year coefficients for **323 European clubs across all 55/55 UEFA nations** directly into `server_db.dat` (synced with `uefa_club_coeffs_2024.h` safe `was_null` fallback for New Game, Load Game, and Season 2+ native recalculation).
- **Modern Economy, `FinanceSync` & Universal `×2.80` Currency Scaling (DLL v62):**
  - **Universal Currency Scaling (`[CurrencyScale]`, Module 23):** scales all **53** UI currencies identically — including base **GBP**, **EUR**, **USD**, **RUB**, **PLN**, **JPY** — by **`×2.80`** (`GBP 1.00 → 2.80`, `EUR 1.45 → 4.06`, `USD 1.93 → 5.404`) with nearest-integer rounded reverse input (`0x00C6C750`) and exact `M / M = 1.000` cross-currency invariance (`0x00C6CA00`). Top player valuations display at modern 2024/25 levels (**Haaland `~€42M → ~€118M` / `~£81M`**) without disturbing the internal AI engine.
  - **Targeted DB Finance & Wage Calibration:** repaired **1,868** anomalous clubs (`bal == 1`: `1,490 → 0`, `ann_wage / bal > 2×`: `326 → 0`), recalibrated **53,405** player + **14,760** staff contracts and **12,714** club balances/budgets so displayed wages (superstars `€270k–€320k/wk`, peaks `< €600k/wk`, mid-table `€40k–€80k/wk`) and transfer budgets (giants `€52M–€170M`, mid-table `€10M–€40M`) match 2024/25 reality.
  - **Division-Aware `[FinanceSync]` (Module 22):** monthly broadcast & commercial bridge with wealth-saturation ceiling (`£75M → £175M` internal = `€305M → €710M` displayed), reducing 4-season worst-case insolvencies across 24 benchmark clubs to **`0 / 24`**.
- **HD 2D++ Broadcast Renderer — 50 Stadium Variations across 12 Regions (DLL v59–v60):** GPS-driven stadium styling across **12** real architectural regions (including Galicia/Carpathians, British Isles, DACH/Alpine, Mediterranean, Balkans, Eastern Europe, etc.) and **4** club reputation tiers, 100% baked into `static_bg_bmp` (**`~1.34 ms/frame`**, `0` steady rebuilds, `0` COM leaks, `F9` live toggle).
- **Ukraine Druha Liha A/B (`10 + 10`) & FC Druzhba Myrivka (`UID 1900020514`):** balanced multi-tier amateur promotion lottery, restored Druzhba founding year (`1961`) and authentic `normal`/`small` crests.
- **Massive Engine Speedups (DLL v51 → v58):**
  - **Game Launch (`689k`-file graphics pack):** `~171.3 s → 3.18–3.21 s` (**`53.8×` faster**) via O(1) `ShadowHashIndex` + `fmix32` on `STRING_POOL` (fixing O(N²) `"/portrait"` hash collisions) and `SYM_MAP` (cutting startup `operator==` calls **`100.1M → 26`**), plus `FindFirstFileExW` + `list_dir` PNG pre-filter.
  - **New Game Creation (Large DB, 206 leagues):** `698.88 s → 190.85 s` (**`3.66×` faster**; core DB + `lang_db.dat ×4` loads in **`~6.5 s`**, **`32×–54×` faster** via `256 MB` read-only `MapViewOfFile`).
  - **Weekly Simulation (33 active nations, Large DB):** `420–449 s → 121–196 s` CPU (**`2.5×–3.5×` faster**, **`-110..170 MB` RAM**) via L3-resident flat AI transfer & staff bucket indexes (`AiBucketFlatIndexV56`, `StaffBucketFlatV57`, MRU cache, SSE2 4-wide mask — **`12.87×` / `3.77×` / `4.57×`**, `87–92%` L3 skip), coherent in-memory `.cmt` R/W + `"rb"` RAM-disk (**`18,854×` R/W** / **`696.7×` `"rb"`**), devirtualized AI/eligibility hot paths, `4 MB` streaming save reader, SIMD `zlib-ng` level-1 saving, and 4-pixel SSE2 2D alpha blitters (**`5.73×`** / **`2.13×`**).
  - Verified with **`39/39` x86 unit tests PASS** and **`30/30` DB diagnostics PASS (`0 UID drift`)**.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes,
SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

> ## ⚠️ Beta 0.1.33 status — please read
> - **Upgrading to Beta 0.1.33 requires starting a New Game** to receive all database fixes (323 UEFA club coefficients, recalibrated wages/budgets, Russia `n184` & 18,441 player positions, FC Druzhba Myrivka).
> - **First-time installers:** install **`FM2006_2024_Beta0.1.31_Core.zip`** (from [v0.1.31-beta](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta)) first to get `fm2006_2024.exe`, the widescreen skin, `assets/player_appearance.bin`, and German D1–D6 logos, then extract **`FM2006_2024_25_Beta_0.1.33.zip`** over it (allowing overwrites).
> - **Keep backup copies of your save games** (`games` folder). Crash diagnostics (`crash_minidump.dmp`, `crash_newgame.log`, `season_audit.log`) are written automatically — see [INSTALL_EN.md](INSTALL_EN.md#how-to-report-a-bug).

## Download

| Package | Contents | Download |
|---|---|---|
| **Beta 0.1.33 Update / DB + DLL v62 (Latest)** | Complete Beta 0.1.33 database (`data/db/*.dat` + `lnc/all/*.lnc`), **`fm2006_speedup.dll` v62**, `fm2006_speedup.ini`, 64-bit `fm2006_3d_viewer.exe`, 2D broadcast nets, FC Druzhba Myrivka crests & `MANIFEST_SHA256.txt` (`127.09 MB` zip, SHA-256 `9401B7BA06095100…`) | `FM2006_2024_25_Beta_0.1.33.zip` in the [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) |
| **Base Core (First-Time Install Base)** | Patched `fm2006_2024.exe`, widescreen skin `fm2006_modern_wide`, 285k facepack appearance cache (`assets/player_appearance.bin`), match events & German D1–D6 logos (`139.55 MB` zip) — install first, then overlay Beta 0.1.33 | `FM2006_2024_Beta0.1.31_Core.zip` in the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Graphics Pack (optional)** | Faces, club/competition logos, kits, stadiums, city & trophy pictures (~17.9 GB, multi-part zip) | [FEX.NET folder](https://fex.net/uk/s/dde1cs5); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation guide: [INSTALL_EN.md](INSTALL_EN.md). Detailed engineering audit: [DEV_REPORT.md](DEV_REPORT.md). Checksums: [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt).

## Match Controls & Hotkeys

All modern match renderers can be toggled instantly during any live match without restarting FM 2006:

| Key | Action |
|---|---|
| **`F9`** | Toggle **HD 2D++** (Direct2D 60–144 FPS, 50 regional stadium variations) ↔ native FM 2006 2D pitch |
| **`F10`** or **`Ctrl+F9`** | Toggle **64-bit 3D Match Viewer** (DirectX 11 PBR) ↔ 2D pitch |
| **`C`** or **`F11`** | Cycle 3D camera angles (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*) |
| **`F12`** | Cycle 3D lighting mode (*Auto Real Time*, *Daylight*, *Golden Dusk*, *Night Floodlights*) |

Every runtime module (`[CurrencyScale]`, `[FinanceSync]`, `[Match3D]`, `[HD2D]`, `[Speedup]`, `[CompAudit]`, `[DynamicLeagueRep]`, `[BalanceHooks]`) can be tuned or individually disabled in [fm2006_speedup.ini](fm2006_speedup.ini).

## Screenshots

### HD 2D++ Visual Upgrade — 50 Stadium Variations across 12 Regions (DLL v60–v62)

Real offscreen Direct2D GPU captures directly from `fm2006_speedup.dll` (`~1.34 ms/frame`, `0` steady-state rebuilds, `0` COM leaks, `50/50` variants reachable across all `31,500` DB stadiums):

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

### 64-bit DirectX 11 PBR 3D Match Viewer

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

## Repository Structure & Documentation

- **English:** [INSTALL_EN.md](INSTALL_EN.md) · [CHANGELOG_EN.md](CHANGELOG_EN.md) · [DEV_REPORT.md](DEV_REPORT.md) · [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) · [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) · [LICENSE.md](LICENSE.md)
- **Русский:** [README_RU.md](README_RU.md) · [INSTALL_RU.md](INSTALL_RU.md) · [CHANGELOG_RU.md](CHANGELOG_RU.md) · [GRAPHICS_INSTALL_RU.md](GRAPHICS_INSTALL_RU.md)
- **Key v60–v62 C++ hook modules:** `src/speedup/` (`currency_scale_mod.h`, `finance_sync_mod.h`, `russia_pyramid.h`, `uefa_club_coeffs_2024.h`) + reference config [fm2006_speedup.ini](fm2006_speedup.ini)
- **HD 2D++ v60 stadium renders:** `docs/screenshots/hd2d_v60/`

## Requirements

- A clean install of Football Manager 2006 **`6.0.2f72973`**.
- **Windows 10 or 11 (64-bit recommended).**
  - The core game (`fm2006_2024.exe` + `fm2006_speedup.dll` v62 + HD 2D++) runs on both 32-bit and 64-bit Windows.
  - The optional **3D Match Viewer** (`fm2006_3d_viewer.exe`) requires **64-bit Windows** and a **DirectX 11**-capable GPU.
- About 600 MB of free disk space for the core files (plus ≈17.9 GB if you install the optional graphics pack).
- The patched executable is Large-Address-Aware (up to 4 GB RAM on 64-bit Windows).
