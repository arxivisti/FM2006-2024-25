# FM 2006 (2024/25) — Beta 0.1.27 (Core)

A total-conversion mod that moves **Football Manager 2006** into the **2024/25** season: a rebuilt world database, a patched game executable, a runtime hook library (`fm2006_speedup.dll`) and a modern widescreen skin (`fm2006_modern_wide`).

New in this build: **Germany down to the Regionalliga** (3. Liga + 5 Regionalliga groups, reserve-team rules, DFB-Pokal) and **Serbia with its own three-level system** (SuperLiga, Prva liga, Srpska liga), plus many crash and hang fixes — see [CHANGELOG_EN.md](CHANGELOG_EN.md).

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes,
SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`). Other builds are not supported.

> ## ⚠️ Beta status — please read
> This is an **early Beta 0.1.27** release. Expect bugs, balance errors, database and regen inaccuracies, and occasional crashes — especially in **long saves** and **international/continental tournaments**.
> **Keep backup copies of your save games** (the `games` folder) and save under a new name every few in-game months.
> Crash reports help a lot — see *How to report a bug* in [INSTALL_EN.md](INSTALL_EN.md#how-to-report-a-bug).

## Download

| | |
|---|---|
| **Core** (database, exe, DLL, skin, ~540 MB unpacked) | `FM2006_2024_Beta0.1.27_Core.zip` in the [v0.1.27-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.27-beta) |
| **Graphics pack** (~17.9 GB) | torrent (magnet link) or FEX.NET mirror (6 zip parts), both in the same [release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.27-beta); see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) |

Installation: [INSTALL_EN.md](INSTALL_EN.md). Check your download against [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt).

## Screenshots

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

**Match day**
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
| Patched executable | `fm2006_2024.exe` (start the game with this file) |
| Hook library + settings | `fm2006_speedup.dll`, `fm2006_speedup.ini` |
| 2024/25 database | `data/db/*.dat`, `data/db/lnc/all/*.lnc` |
| Match-text data | `data/match events/events.cfg`, `data/match events/matchevents-ENGLISH.dat` |
| Flag mapping (synced to the new nation IDs) | `data/graphics/flags/config.xml` |
| Match-pitch visuals | `data/graphics/pitch/…` (balls, grass textures, 2D kit icons) |
| Skin | `data/skins/fm2006_modern_wide/…` (XML panels, fonts, UI graphics) |
| Integrity list | `MANIFEST_SHA256.txt` (path, size in bytes, SHA-256 of every file) |

The heavy graphics (≈17.9 GB: flags, faces, logos, kits, stadiums, city and trophy pictures) are **not** included; they come as a separate pack — see [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md).

## Documentation

- [INSTALL_EN.md](INSTALL_EN.md) — installation, first run, disabling DynamicLeagueRep, uninstalling, bug reports
- [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) — installing the separate graphics pack
- [CHANGELOG_EN.md](CHANGELOG_EN.md) — full list of changes, incl. the `[DynamicLeagueRep]` settings reference
- [LICENSE.md](LICENSE.md) — licence and rights

## Requirements

- A clean install of Football Manager 2006 `6.0.2f72973`.
- Windows 10 or 11 (32/64-bit). On Windows 7/8.1 the Universal C Runtime must be present (it ships with the Microsoft Visual C++ 2015–2022 Redistributable, x86) because `fm2006_speedup.dll` uses it.
- About 600 MB of free disk space for the core files (plus ≈17.9 GB if you install the graphics pack).
- The patched executable is Large-Address-Aware (can use up to 4 GB of RAM on 64-bit Windows).

## Known limitations of Beta 0.1.27

- **Graphics are a separate pack.** Without it, faces, club logos, kits, stadium/city/trophy pictures and most flags for the new nations are blank; the skin's picture panels stay empty.
- **Skin rough edges.** `fm2006_modern_wide` is tuned for 16:9 (1080p/1440p). Some less-visited screens may still show clipped text, overlapping elements or misaligned icons.
- **Dynamic league reputation and regens are still being calibrated** using feedback from long saves; reputation of small nations may rise or fall faster or slower than expected.
- **Long saves / continental cups** are the most likely place for crashes. The DLL catches many faults and writes `crash_minidump.dmp` / `crash_newgame.log` so they can be fixed.
- **Germany below the Regionalliga** (Oberliga and lower) is not playable yet; the Regionalliga promotion play-off is replaced by a fixed rotation.
- Database contents (players, staff, contracts, PA/CA) are an approximation of 2024/25 and will contain mistakes.
- Only the `6.0.2f72973` executable is supported; `fm.exe` (vanilla) must not be used with this database.
