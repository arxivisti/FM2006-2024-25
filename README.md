# OldSchool FM (OSFM) - FM 2006 Modern Remaster (`v0.7.5.4` Full + Pixel 2.5D v2.4 | `v0.5.4` Base | `era-0.2.5.4` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

**OldSchool FM (OSFM)** is a clean-room CC0 1.0 engine remaster and multi-era platform for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **248/248** tests verified on `main`, **282/282** tests and **6/6** multi-era harness verified on `exp/multi-era`), the **Zero-Risk Bit-Exact Speedup Suite** (SSE2 match geometry, ASCII fast-path sorting, SSE2 MT19937 RNG, skin/XML/PKS cache, AI tail opt), the **Pixel 2.5D v2.4 Match Viewer (`F10`, `<1 ms/frame`)** with automatic per-year era styling (`1999-2004`, `2005-2014`, `2015+`; hotkeys `Y`/`T`), **Dynamic Format Evolution** in retro Multi-Era saves (Euro-24 from 2016, UEFA Nations League from 2018/19, Conference League from 2021, Swiss-36 from 2024/25, World Cup 48 from 2026), **verified international tournament hosts across all 6 databases**, **Germany DFL-Supercup & 10-year lower-league pyramid conservation**, **exact 110-team 2024/25 UEFA Conference League access list**, **native B-team parent linkage across all 6 eras** (`0` orphaned B-teams), **HD 2D++ (`F9`)**, **Italy Serie C/D/Eccellenza pyramid rotation**, **modern France Barrages**, **`PSI_R6025` crash shield**, **Experimental `[TransferMarket]`**, **UEFA Nations League**, **5-in-3 / Extra Time substitutions**, and the **100% opt-in Club & Career Ecosystem**.

> **1 Single All-in-One Archive Per Edition (No More Split Files):** Every release on GitHub now ships as **one self-contained extract-and-play ZIP** containing the engine DLL, INI config, complete database(s), modern skin, UI fixes, executable patcher (`create_fm2006_2024_exe.exe`), and (in Full & Multi-Era) the Pixel 2.5D v2.4 viewer + all `.bin` tables. Database binaries are never committed into the git source tree (the git repo remains 100% CC0 1.0 source code). `fm.exe` is never distributed, and the optional 17.9 GB graphics pack stays on FEX.NET.

---

## Choose Your Release Track: `v0.7.5.4` (Full) vs `v0.5.4` (Base) vs `era-0.2.5.4` (Multi-Era Beta)

| Release Track | Status | What's Inside (1 Single All-in-One Archive) | Best For |
|---|---|---|---|
| **[`v0.7.5.4`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.4)** *(Full All-in-One: Pixel 2.5D v2.4 + 2024/25 DB + Zero-Risk Speedups)* | **Latest - Full** | **Single 133.80 MB All-in-One archive:** `fm2006_speedup.dll` + `fm2006_speedup.ini` (`pixel25d=1`), Pixel 2.5D v2.4 (`F10`) + all 6 `.bin` tables, complete `2024/25` DB, Zero-Risk Bit-Exact Speedup Suite, verified international hosts, DFL-Supercup & Germany pyramid conservation, exact 110-team 2024/25 UECL access list, native B-team parent links, HD 2D++ (`F9`), modern skin, wider `match team stats full.xml`, opt-in Career Ecosystem, and `create_fm2006_2024_exe.exe` | Players who want the recommended, battle-tested `2024/25` modern remaster with Pixel 2.5D v2.4 (`F10`), HD 2D++ (`F9`), and all engine & database fixes |
| **[`v0.5.4`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.4)** *(Base All-in-One: Classic Lightweight Engine + 2024/25 DB + HD 2D++ `F9`)* | **Stable - Base** | **Single 129.30 MB lightweight All-in-One archive (`pixel25d=0`, NO Pixel 2.5D viewer):** exact same verified `fm2006_speedup.dll`, Zero-Risk Bit-Exact Speedup Suite, complete `2024/25` DB, HD 2D++ (`F9`), verified hosts, DFL-Supercup, exact 2024/25 UECL, native B-team links, UEFA Nations League, WC-48, 5-in-3 subs, modern skin, and `create_fm2006_2024_exe.exe` | Players who want a clean, lightweight Manager experience with maximum speed, HD 2D++ (`F9`), modern tournaments, and zero 2.5D / ecosystem extras |
| **[`era-0.2.5.4`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.4)** *(Multi-Era Beta All-in-One: ALL 6 Playable Eras `1999/00` - `2026/27` + Pixel 2.5D v2.4)* | **Pre-release - Beta** | **Single 464.59 MB Multi-Era All-in-One archive:** `fm2006_speedup.dll` (`6/6` era harness PASS, `8/8` B-team harness PASS) + `DynamicFormatEvolution=1` + Pixel 2.5D v2.4 + all 6 `.bin` viewer tables + all 6 era profile `.bin` tables + **ALL 6 complete databases** (`1999/00`, `2005/06`, `2008/09`, `2013/14`, `2024/25`, `2026/27`), `1999/00` Chornomorets-2 / CSKA-2 & global B-team links, dynamic inflation, historical investors/renames, historical regens, EU/Brexit timeline, and `create_fm2006_2024_exe.exe` | Players and testers who want 6 playable eras (`1999/00` to `2026/27`) in one install and dynamic real-world tournament format evolution |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with engine speedups | Players who prefer traditional 2006 tournament structures |

---

## Pixel 2.5D v2.4 Showcase (`<1 ms/frame` Era-Aware Match Viewer)

<p align="center">
<img src="docs/screenshots/v24/eras_1999_2005_2013_2025.png" alt="OldSchool FM Pixel 2.5D v2.4 - 4-Era Visual Evolution (1999, 2005, 2013, 2025)" width="98%">
</p>
<p align="center">
<img src="docs/screenshots/v24/legends_davids_tackle.png" alt="Pixel 2.5D v2.4 - 1999/00 Retro Wooden Boards, Deep Sagging Box Net, Black Boots and Edgar Davids' Orange Goggles" width="49%">
<img src="docs/screenshots/v24/legends_zidane_volley.png" alt="Pixel 2.5D v2.4 - 1999/00 Retro 2-Line Scoreboard, Classic Ball and Volley Animation" width="49%">
</p>

- **Watch 1999-2004 Retro Showcase on YouTube:** [Legends 1999-2004 in Pixel 2.5D v2.4](https://www.youtube.com/watch?v=kioNziDb-aM)
- **Performance & Zero Leaks:** `0.79 ms/frame` average at `1920x1080` evening rain with 52,000 seats (`1,068 FPS` unthrottled), `7/7` automated self-tests PASS, `dGDI=+0`, `dUSER=+0`, `VEH_FAULTS=0`.
- **Automatic Styling by Match Year (`Y`/`T` hotkeys to preview/override):**
  - **`1999-2004`:** classic 90s/early-2000s match balls, wooden advertising boards, deep sagging box nets, retro 2-line scoreboards, 90% black boots, and Edgar Davids' iconic orange goggles (`1999-2008`).
  - **`2005-2014`:** painted static perimeter boards, glossy bevelled broadcast scoreboards, mid-2000s/early-2010s boot palette.
  - **`2015+`:** animated scrolling LED boards with `GOAL!` flash, modern flat TV scoreboards, modern boot palette.
- **Per-Era Appearance & Captain Tables (All 6 `.bin` Assets Included):** `pixel25d_player_traits_1999.bin` (`56,430` players), `pixel25d_player_traits_retro.bin` (`149,591` players, 2005-2012), `pixel25d_player_traits_2013.bin` (`102,581` players, 2013-2014), `pixel25d_player_traits.bin` (`232,408` players, 2015+), `pixel25d_leaders.bin` (`177,143` leaders across all 6 eras), plus live 1-bit captain transfer telemetry from FM 2006.

---

## Dynamic Format Evolution in Retro Saves (`era-0.2.5.4`)

Start a career in `1999/00`, `2005/06`, `2008/09`, or `2013/14` and watch real-world football formats evolve automatically on clean cycle/season boundaries (never mid-tournament or mid-qualification, zero new save needed):

- **UEFA Euro-24 (`16 -> 24` teams):** activates starting with the Euro 2016 cycle (Euro 2000/2004/2008/2012 remain 16-team tournaments).
- **UEFA Nations League:** replaces the abolished Confederations Cup (after 2017) starting in `2018/19`, with a single Final Four host nation every 2 years.
- **UEFA Conference League:** activates as `UECL-32` (`2021/22` - `2023/24`) and expands to `UECL-36` from `2024/25`.
- **UEFA Swiss-36 League Phase:** UCL, UEL, and UECL transition to the 36-club Swiss format from `2024/25`.
- **FIFA World Cup 48 (`32 -> 48` teams) + All 6 Confederation Qualifiers:** activates from the World Cup 2026 cycle (`UEFA`, `CAF`, `AFC`, `CONMEBOL`, `CONCACAF`, `OFC` + intercontinental play-offs).
- **Kill-Switch:** Set `DynamicFormatEvolution=0` under `[MultiEra]` in `fm2006_speedup.ini`, or set environment variable `FM2006_NO_DYNAMIC_FORMAT_EVOLUTION=1`, to keep classic formats throughout a retro save. Never alters `2024/25` or `2026/27` profiles.

---

## Key Engine & 6-Database Improvements in `v0.7.5.4` / `v0.5.4` / `era-0.2.5.4`

- **Zero-Risk Bit-Exact Speedup Suite:** 5 toggleable `[Speedup]` accelerators verified bit-exact on 1,000,000+ inputs (`3.76x` SSE2 match geometry, `5.82x` ASCII string sorting for faster New Game setup, `6.61x` SSE2 MT19937 RNG + AI tail optimizations, small skin/XML/PKS asset RAM cache excluding `.pkm` match files) + post-CRT startup fix.
- **Verified International Tournament Hosts (All 6 DBs):** Audited and fixed all post-2006 international competition host records across World Cup, Euro, Copa America, AFCON, Asian Cup, Gold Cup, Confederations Cup, and youth tournaments (eliminates Nepal WC 2022 / Senegal WC 2010 bugs -> Qatar 2022 / South Africa 2010 + realistic future host filtering).
- **Germany DFL-Supercup & Lower-League Conservation:** Authentic single-match DFL-Supercup with 2010-2023 history and 2024 double-winner pairing (Leverkusen vs Stuttgart) in `2013/14+` while preserving DFB-Ligapokal in `1999/00` to `2008/09`, plus 10-season Regionalliga/Oberliga/Verbandsliga pyramid stability (`0` lost clubs).
- **Exact 2024/25 UEFA Conference League Access List:** Complete 110 direct entrants (5 Play-Off, 55 2QR, 50 1QR) with Russia suspended (FK TransINVEST 2QR, GFK Tikves 1QR, accurate Bulgaria/Slovakia 2QR seeding).
- **Native B-Team Parent Links Audit (All 6 DBs):** Linked `FC Chornomorets-2 Odesa -> Chornomorets Odesa` and `FC CSKA-2 Kyiv -> FC CSKA Kyiv` in `1999/00` Persha Liha (native reserve-team layout matching `Dynamo-2` & `Shakhtar-2`, while keeping `CSKA Kiev` & `FC Ivan Odesa` historically independent from `2005/06+`) plus 40 additional orphaned B-teams across all 6 databases (`0` remaining orphans, `0` dangling contracts).
- **Special Thanks:** Huge thanks to **`BoldFatCat`** and the community for thorough multi-season live testing, bug reports, and crash dumps!

---

## Recommended League Setup & Honest Multi-Era Status

- **Recommended League Setup:** Load **5 to 10 nations** and their **top 1 to 2 divisions** for optimal simulation speed and realistic transfer/continental balance.
- **Beta Disclaimer:** `v0.7.5.4 Full` and `v0.5.4 Base` are the recommended stable releases for `2024/25`. Multi-Era (`era-0.2.5.4`) is an active **Beta** branch covering 6 eras and dynamic multi-decade format transitions; all 6 eras pass automated verification (`282/282` x86 tests, `6/6` era harness, `8/8` B-team harness), but please keep rotating saves and report any edge cases.

---

## Quick 3-Step Installation & Checksums (`v0.7.5.4` / `v0.5.4` / `era-0.2.5.4`)

**Requirement:** A clean, legal installation of **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90`).

1. Download **one single All-in-One ZIP** for your preferred edition (`Full`, `Base`, or `Multi-Era Beta`) from GitHub Releases.
2. Extract ALL contents directly into your clean FM 2006 folder (overwrite when prompted).
3. Run **`create_fm2006_2024_exe.exe`** once (verifies your `fm.exe` and creates **`fm2006_2024.exe`** locally), then launch **`fm2006_2024.exe`** and start a New Game!

| Edition / File | Size | SHA-256 |
|---|---|---|
| `OSFM_v0.7.5.4_Full_AllInOne_CC0.zip` *(Latest Full: Engine + Pixel 2.5D v2.4 + 2024/25 DB + Patcher)* | `133.80 MB` | `565EA0ADE5D00D95A6A46B9D1D2D12BA3DA2039DAC89D33A6DAF1BD48485D6BD` |
| `OSFM_v0.5.4_Base_AllInOne_CC0.zip` *(Stable Base: Engine + HD 2D++ + 2024/25 DB + Patcher, `pixel25d=0`)* | `129.30 MB` | `D4C5B1D459619F50263EC48690B1A844ADA5225DB2303B9268E5995ECF701F23` |
| `OSFM_MultiEra_era-0.2.5.4_AllInOne_CC0.zip` *(Multi-Era Beta: Engine + Pixel 2.5D v2.4 + ALL 6 DBs + `.bin` + Patcher)* | `464.59 MB` | `79880F5ABF98DA6D3F51DBBA547A24CC0AD38940F7004D3BF9B2E8011A9B0A73` |
| `fm2006_speedup.dll` *(inside `v0.7.5.4` & `v0.5.4`, `main`)* | `3,925,504 B` | `866BCA54FAAD7F75A12836FCDE98C7F5979960960C5FA37D3CACEFC4CCA530D8` |
| `fm2006_speedup.dll` *(inside `era-0.2.5.4`, `exp/multi-era`)* | `4,155,392 B` | `1526321F85099ECBC2D47F81CD20FD7F4248093EA6091A1F14E88A263492C3A2` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(Pixel 2.5D v2.4, inside `v0.7.5.4` & `era-0.2.5.4`)* | `1,261,056 B` | `DC518969C009E665E273EAD1124C25C3EBA36BA3D731159F07EC67C4AB06A2FE` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match, `v0.7.5.4` & `era-0.2.5.4`)* | Toggle **Pixel 2.5D v2.4** Match Viewer (`Y`/`T` = cycle/toggle era visual style, `C` = camera, `V` = live/classic zoom, `F12` = pixel scale, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden in neutral AI-vs-AI replays) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.5.4` / `era-0.2.5.4`)* | Pick Season Profile (`1999/00`..`2026/27`), Career Mode (`Manager` / `Director of Football` / `Club Owner`), and opt-in Ecosystem modules before New Game |

---

## More Showcase Screenshots

<p align="center">
<img src="docs/screenshots/v23/scene1_retro_day.png" alt="Pixel 2.5D - Retro Daylight Silhouettes and Painted Boards" width="49%">
<img src="docs/screenshots/v23/scene2_floodlights_rain.png" alt="Pixel 2.5D - Modern Evening 4-Mast Floodlights, LED Boards and Rain" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v23/scene3_goal.png" alt="Pixel 2.5D - Free Kick Jumping Wall and Goal Net Bulging Physics" width="49%">
<img src="docs/screenshots/v23/scene4_winter.png" alt="Pixel 2.5D - Winter Snow, Orange Ball and Worn Goalmouth" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/main_menu_1920x1080.png" alt="Main Menu with 1-Click Career Mode and Opt-In Ecosystem Modules" width="49%">
<img src="docs/screenshots/v055/match_analytics.png" alt="Direct2D MatchAnalytics Sidebar and Pitch Overlays" width="49%">
</p>

**Optional Graphics Pack (~17.9 GB):** [FEX.NET folder](https://fex.net/uk/s/dde1cs5) | [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) | [INSTALL_EN.md](INSTALL_EN.md) | [CHANGELOG_EN.md](CHANGELOG_EN.md).

## License & Public Domain Dedication
All original engine hooks, C++ modules in [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/), and [`src/patcher/`](src/patcher/), Python tooling, skin XML customizations, and event catalogs created for this project are dedicated to the **Public Domain under CC0 1.0 Universal** (where applicable). Third-party vendored components (`zlib-ng`, `mimalloc`) keep their permissive upstream licenses (`THIRD_PARTY_NOTICES.txt`). Football Manager 2006 is copyright Sports Interactive / SEGA; you must own a legitimate copy of FM 2006 (`6.0.2f72973`).
