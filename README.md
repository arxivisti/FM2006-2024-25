# FM 2006 (2024/25) — Beta 0.1.31 (Core + 3D Match Viewer & HD 2D++)

> English · Русский: [README_RU.md](README_RU.md)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** season: a rebuilt modern world database, a patched executable, a runtime hook & engine-speedup library (`fm2006_speedup.dll` **v50**), a standalone **64-bit DirectX 11 PBR 3D Match Viewer** (`fm2006_3d_viewer.exe`), a hardware-accelerated **HD 2D++** match renderer, and a modern widescreen skin (`fm2006_modern_wide`).

**New in Beta 0.1.31 (DLL v50 + 3D Viewer v49):**
- **Standalone 64-bit DirectX 11 PBR 3D Match Viewer (`F10` / `Ctrl+F9`):** toggle live 3D match rendering on or off during any match with full process isolation (zero CPU/RAM overhead on FM 2006 when disabled). Features 32-bone GPU-skinned footballers, real height & BMI anthropometry, a 285,117-player facepack appearance cache + multicultural regen generator, 4 stadium architectures with organic trees and pitched-roof cottages, `2048×2048` GPU-mipmapped PBR turf, Verlet 3D goal nets, dynamic weather/twilight/floodlights, and 4 broadcast cameras.
- **HD 2D++ Match Renderer (`F9`):** hardware-accelerated Direct2D / DirectWrite 2D pitch at 60/120/144 FPS with full 1:1 native-resolution turf, dugouts, ball height/shadow/trail, real fixture weather, stadium occupancy indicator, and optional surnames for all 22 players.
- **DLL v50 Large-DB Engine Speedup Suite:** fixes a subtle 2-byte `wchar_t` alignment bug in persistent mmap fast-open (`pl_hist*.dat`: **249.4×** faster, eliminating `94,000+` weekly `CreateFileW`/`CloseHandle` syscalls), devirtualizes `PERSON::get_club_contract` / `get_club` / `get_club_team` (`2.04×` faster, eliminating `TINY_ARRAY::get_at` on `711M+` calls), extends `PLAYER::get_attribute` LUT coverage to weighted technical/mental attributes `0x19..0x30` (`2.73×` vs SSE2 double / `>10×` vs x87), and optimizes `TEAM::get_nation` into a frameless leaf path.
- **Germany Playable Down to Tier 6:** full pyramid from Bundesliga down to **Oberliga (D5, 14 groups)** and **Verbandsliga/Landesliga (D6, 35 groups)** with filled squads, native two-legged relegation play-offs, fixed reserve (`II`) team promotion rules, and D1–D6 competition logos included.
- **Modern World Database & Stability:** 2024/25 UEFA coefficients and European entrants, Russia autumn–spring calendar, 2024 EU/Brexit rules, calibrated economy, `mimalloc` + `zlib-ng` fast saves, youth/Olympic competition integrity (`[CompAudit]`), and critical crash fixes (`v34–v46`) — see [CHANGELOG_EN.md](CHANGELOG_EN.md).

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes,
SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

> ## ⚠️ Beta 0.1.31 status — please read
> This is an **active Beta 0.1.31** release. Expect occasional bugs, database/regen edge cases, or crashes in long saves and continental tournaments.
> - **Upgrading from Beta 0.1.27 requires starting a New Game** (the database changed substantially).
> - **Upgrading from earlier Beta 0.1.31 builds (v44–v49)** with the lightweight **v50 Update zip** is **100% save-compatible**.
> - **Keep backup copies of your save games** (the `games` folder) and save under a new name every few in-game months.
> - Crash reports help a lot — see *How to report a bug* in [INSTALL_EN.md](INSTALL_EN.md#how-to-report-a-bug).

## Download

| Package | Contents | Download |
|---|---|---|
| **Core (Full Beta 0.1.31)** | Complete database, patched exe, DLL, 64-bit 3D Viewer, facepack appearance cache (`285k` players), skin & German D1–D6 logos (`139.55 MB` zip / ~540 MB unpacked) | `FM2006_2024_Beta0.1.31_Core.zip` in the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Quick Update (v50)** | Drop-in **DLL v50** (Large-DB engine speedup pass) + 3D Viewer + HD 2D++ + appearance cache + updated `fm2006_speedup.ini` for users **already on Beta 0.1.31** (~`1.9 MB` zip) | `FM2006_2024_Beta0.1.31_v50_Update.zip` in the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) |
| **Graphics Pack (optional)** | Faces, club/competition logos, kits, stadiums, city & trophy pictures (~17.9 GB, multi-part zip) | [FEX.NET folder](https://fex.net/uk/s/dde1cs5); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation guide: [INSTALL_EN.md](INSTALL_EN.md). File checksums are listed in [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt).

## Match Controls & Hotkeys

All modern match renderers can be toggled instantly during any live match without restarting FM 2006:

| Key | Action |
|---|---|
| **`F9`** | Toggle **HD 2D++** (Direct2D 60–144 FPS) ↔ native FM 2006 2D pitch |
| **`F10`** or **`Ctrl+F9`** | Toggle **64-bit 3D Match Viewer** (DirectX 11 PBR) ↔ 2D pitch |
| **`C`** or **`F11`** | Cycle 3D camera angles (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*) |
| **`F12`** | Cycle 3D lighting mode (*Auto Real Time*, *Daylight*, *Golden Dusk*, *Night Floodlights*) |

You can also test the 3D engine standalone at any time by running `fm2006_3d_viewer.exe --demo`. Every module (`[Match3D]`, `[HD2D]`, `[Speedup]`, `[CompAudit]`, `[DynamicLeagueRep]`, `[BalanceHooks]`) can be tuned or individually disabled in `fm2006_speedup.ini`.

## Screenshots

### 64-bit DirectX 11 PBR 3D Match Viewer & HD 2D++

<p align="center">
<img src="screenshots/16_match_3d_daylight_modern.png" alt="3D Match Viewer: Daylight Modern Bowl Arena, 2048x2048 PBR turf, 32-bone players" width="49%">
<img src="screenshots/17_match_3d_evening_provincial.png" alt="3D Match Viewer: 19:30 Twilight Provincial Ground with organic trees and glowing cottages" width="49%">
</p>
<p align="center">
<img src="screenshots/18_match_3d_night_rain_behind_goal.png" alt="3D Match Viewer: Night floodlights, heavy rain, wet turf reflections and Behind-Goal camera" width="49%">
<img src="screenshots/19_match_hd2d_v49.png" alt="HD 2D++ Direct2D/DirectWrite match pitch with 1:1 mowed turf, player names, ball trail and stadium occupancy" width="49%">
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

**Match day (in-game FM 2006)**
<p align="center">
<img src="screenshots/09_match_2d_ucl_final.png" alt="2D match engine" width="49%">
<img src="screenshots/10_match_result_ucl_final.png" alt="Match result" width="49%">
</p>

**New game, competitions and new nations**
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

## What is in this package

| Part | Files |
|---|---|
| Patched executable | `fm2006_2024.exe` (launch the game with this file) |
| Runtime hook, engine speedup & HD 2D++ library | `fm2006_speedup.dll` (v50), `fm2006_speedup.ini` |
| Standalone 64-bit 3D Match Viewer | `fm2006_3d_viewer.exe` (DirectX 11 PBR) |
| Offline player appearance cache | `assets/player_appearance.bin` (285,117 facepack skin/hair profiles, 2.18 MB) |
| 2024/25 database (Beta 0.1.31) | `data/db/*.dat`, `data/db/lnc/all/*.lnc` (incl. `fm2024_modern_names.lnc`, `fm2024_v16_balkan_gibraltar_names.lnc`, `fm2024_v42_comp_real_names.lnc`) |
| Match-text data | `data/match events/events.cfg`, `data/match events/matchevents-ENGLISH.dat` |
| Flag & German D1–D6 logo mappings | `data/graphics/flags/config.xml`, `data/graphics/pictures/logos/Europe/Germany/Competitions/…` |
| Match-pitch visuals | `data/graphics/pitch/…` (balls, grass textures, 2D kit icons) |
| Widescreen skin | `data/skins/fm2006_modern_wide/…` (XML panels, fonts, UI graphics) |
| Integrity manifest | `MANIFEST_SHA256.txt` (path, byte size, SHA-256 of every file) |

The heavy graphics pack (≈17.9 GB: faces, club logos, kits, stadiums, city and trophy pictures) is **not** included in the Core zip and is available separately — see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md).

## Documentation

- **English:** [INSTALL_EN.md](INSTALL_EN.md) · [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) · [CHANGELOG_EN.md](CHANGELOG_EN.md) · [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) · [LICENSE.md](LICENSE.md)
- **Русский:** [README_RU.md](README_RU.md) · [INSTALL_RU.md](INSTALL_RU.md) · [GRAPHICS_INSTALL_RU.md](GRAPHICS_INSTALL_RU.md) · [CHANGELOG_RU.md](CHANGELOG_RU.md)

## Requirements

- A clean install of Football Manager 2006 **`6.0.2f72973`**.
- **Windows 10 or 11 (64-bit recommended).**
  - The core game (`fm2006_2024.exe` + `fm2006_speedup.dll` + HD 2D++) runs on both 32-bit and 64-bit Windows (Universal C Runtime / VC++ 2015–2022 Redistributable x86 required on Windows 7/8.1).
  - The optional **3D Match Viewer** (`fm2006_3d_viewer.exe`) requires **64-bit Windows** and a **DirectX 11**-capable GPU.
- About 600 MB of free disk space for the core files (plus ≈17.9 GB if you install the graphics pack).
- The patched executable is Large-Address-Aware (up to 4 GB RAM on 64-bit Windows).

## Known limitations of Beta 0.1.31

- **Heavy graphics are a separate pack.** Without it, faces, club logos (outside the bundled German D1–D6 league logos), kits, stadium/city/trophy pictures and most flags for new nations remain blank; the 3D Viewer still generates realistic skin/hair appearances automatically using the bundled `assets/player_appearance.bin` cache.
- **3D Match Viewer is an active feature in development.** It runs as an isolated click-through overlay synced to FM 2006's live pitch; pressing `F10` (or `Ctrl+F9`) returns to 2D at any moment with zero impact on match simulation.
- **Skin rough edges.** `fm2006_modern_wide` is tuned for 16:9 (1080p/1440p). Some rarely visited screens may still show clipped labels or slight alignment quirks.
- **Dynamic league reputation and regens continue to be tuned** based on multi-season test saves.
- **Long saves / continental cups** remain the highest-risk areas for rare engine bugs. The DLL automatically writes `crash_minidump.dmp` / `crash_newgame.log` on any fault so issues can be diagnosed and fixed quickly.
- Database contents (players, staff, contracts, PA/CA) are a 2024/25 conversion and may contain occasional inaccuracies.
- Only the **`6.0.2f72973`** executable is supported; vanilla `fm.exe` must not be used with this database.
