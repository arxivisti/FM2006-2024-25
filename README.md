# OldSchool FM (OSFM) - FM 2006 Modern Remaster (`v0.7.5.7` Full + Pixel 2.5D v2.4 | `base-0.5.7` Base | `era-0.2.5.7` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

**OldSchool FM (OSFM)** is a clean-room CC0 1.0 engine remaster and multi-era platform for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **290** tests on `main`, **325** tests and **6/6** multi-era harness on `exp/multi-era`), **Dynamic Era Graphics (`dynamic_era_graphics=1`)** with era/year-aware crests, flags, faces, kits, and per-row historical club badges in career/competition history tables, **Emerging UEFA Nations (`eur_mne_hooks=1/1`)** giving Montenegro (`2007/08+`), Gibraltar (`2014/15+`), and Kosovo (`2017/18+`) real European slots and live 5-year UEFA coefficients across Classic / `UECL-32` / `Swiss-36`, **`GROUP_STAGE::record_result` (`0x00B588EF`) & `RULE_GROUP_LIST` (`0x00ACB1DE`) OOB/crash shields**, the **Season Speedup Suite (5 `season_*` switches enabled by default)** plus **Zero-Risk Bit-Exact Speedups** and opt-in deterministic background match threading (`mt_match_sim=0`), **modern UEFA Super Cup straight-to-penalties rules (`2023+`)**, **five systemic modern database upgrades**, the **Pixel 2.5D v2.4 Match Viewer (`F10`, `<1 ms/frame`)** with automatic per-year era styling (`1999-2004`, `2005-2014`, `2015+`; hotkeys `Y`/`T`), **Dynamic Format Evolution** in retro Multi-Era saves, **HD 2D++ (`F9`)**, **`PSI_R6025` crash shield**, **Experimental `[TransferMarket]`**, **UEFA Nations League**, **5-in-3 / Extra Time substitutions**, and the **100% opt-in Club & Career Ecosystem**.

> **1 Single All-in-One Archive Per Edition (No More Split Files):** Every release on GitHub ships as **one self-contained extract-and-play ZIP** containing the engine DLL, INI config, complete database(s), modern skin, UI fixes, executable patcher (`create_fm2006_2024_exe.exe`), and (in Full & Multi-Era) the Pixel 2.5D v2.4 viewer + all `.bin` tables. Database binaries are never committed into the git source tree (the git repo remains 100% CC0 1.0 source code). `fm.exe` is never distributed, and the optional 17.9 GB graphics pack stays on FEX.NET.

---

## Choose Your Release Track: `v0.7.5.7` (Full) vs `base-0.5.7` (Base) vs `era-0.2.5.7` (Multi-Era Beta)

| Release Track | Status | What's Inside (1 Single All-in-One Archive) | Best For |
|---|---|---|---|
| **[`v0.7.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.7)** *(Full All-in-One: Pixel 2.5D v2.4 + 2024/25 DB + Season Speedups)* | **Latest - Full** | **Single 133.87 MB All-in-One archive:** `fm2006_speedup.dll` + `fm2006_speedup.ini` (`pixel25d=1`, all 5 `season_*=1`, `mt_match_sim=0`), `GROUP_STAGE::record_result` (`0x00B588EF`) & `RULE_GROUP_LIST` (`0x00ACB1DE`) OOB/crash shields, Pixel 2.5D v2.4 (`F10`) + all 6 `.bin` tables, upgraded `2024/25` DB, Italy/Belgium reserve-league schedule fallback + multi-season crash shields, UEFA Super Cup no-ET (`2023+`), HD 2D++ (`F9`), modern skin, wider `match team stats full.xml`, opt-in Career Ecosystem, and `create_fm2006_2024_exe.exe` | Players who want the recommended, battle-tested `2024/25` modern remaster with Pixel 2.5D v2.4 (`F10`), HD 2D++ (`F9`), and all engine & database fixes |
| **[`base-0.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/base-0.5.7)** *(Base All-in-One: Classic Lightweight Engine + 2024/25 DB + HD 2D++ `F9`)* | **Stable - Base** | **Single 129.37 MB lightweight All-in-One archive (`pixel25d=0`, NO Pixel 2.5D viewer):** exact same verified `fm2006_speedup.dll`, `GROUP_STAGE::record_result` (`0x00B588EF`) & `RULE_GROUP_LIST` (`0x00ACB1DE`) OOB/crash shields, Season Speedup Suite (`5/5` enabled by default) + Zero-Risk Speedups, upgraded `2024/25` DB, Italy/Belgium reserve-league fallback + multi-season crash shields, UEFA Super Cup no-ET (`2023+`), HD 2D++ (`F9`), UEFA Nations League, WC-48, 5-in-3 subs, modern skin, and `create_fm2006_2024_exe.exe` | Players who want a clean, lightweight Manager experience with maximum speed, HD 2D++ (`F9`), modern tournaments, and zero 2.5D / ecosystem extras |
| **[`era-0.2.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.7)** *(Multi-Era Beta All-in-One: ALL 6 Playable Eras `1999/00` - `2026/27` + Dynamic Era Graphics + Pixel 2.5D v2.4)* | **Pre-release - Beta** | **Single 466.96 MB Multi-Era All-in-One archive:** `fm2006_speedup.dll` + **Dynamic Era Graphics pack (`data/graphics/era_overrides/`, 758 files + `era_graphics.ini`, `dynamic_era_graphics=1`)** + **Emerging UEFA Nations (`eur_mne_hooks=1/1` for MNE/GIB/KOS slots & live UEFA coefficients)** + `GROUP_STAGE`/`RULE_GROUP_LIST` crash shields + `DynamicFormatEvolution=1` + Season Speedup Suite (`5/5` ON, `mt_match_sim=0`) + Pixel 2.5D v2.4 + all 6 `.bin` viewer tables + all 6 era profile `.bin` tables + **ALL 6 complete databases** (`1999/00`, `2005/06`, `2008/09`, `2013/14`, `2024/25`, `2026/27`), dynamic inflation, historical investors/renames, historical regens, EU/Brexit timeline, and `create_fm2006_2024_exe.exe` | Players and testers who want 6 playable eras (`1999/00` to `2026/27`) in one install, era-accurate dynamic crests/flags/history badges, and dynamic real-world tournament format evolution |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with engine speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.7.5.7` / `base-0.5.7` / `era-0.2.5.7`

### Shared Stability Fixes (`v0.7.5.7` Full, `base-0.5.7` Base & `era-0.2.5.7` Multi-Era)
- **Fix `GROUP_STAGE::record_result` Crash (`0x00B588EF`, `0xC0000005`):** Auto-heals out-of-bounds `group_index` (`fixture+0x69`) by matching fixture teams to their valid `LEAGUE_STAGE`, safely skips unrecoverable indices without triggering the `DEL_ARRAY<LEAGUE_STAGE*, int8_t>` OOB warning or `NULL` dereference crash, and guards the `group_index == -1` broadcast loop against `NULL` group slots (reported by `BoldFatCat`, June 11, 2027).
- **Fix `RULE_GROUP_LIST` `"Array access out of bounds"` (`0x00ACB1DE`):** Replaces signed `int8` indexing on `RULE_GROUP_LIST::get_at` (`0x01113988 -> 0x0049A540`) with a safe `uint8` bounds check returning a clean `NULL` fallback on save loads (zero OOB dialogs, plus safe `>127` rule-group support).

### Multi-Era Beta Additions (`era-0.2.5.7`)
- **Dynamic Era Graphics (`dynamic_era_graphics=1`, rollback `=0`):** Era/year-aware switching across `logos/`, `flags/`, `players/`, and `kits/` (`data/graphics/era_overrides/`, 758 clean normalized PNGs + user-editable `[EraCutoffs]` in `era_graphics.ini`), deterministic `config.xml` resolution priority (eliminates 50/50 stock shield flicker), clean July 1 cache flush (`+0` GDI/USER leaks), and direct per-row historical club badges in career/competition history tables (including `Juventus 1139` / `Inter 1135` small-icon fix).
- **Emerging UEFA Nations — European Spots & Live Coefficients (`eur_mne_hooks=1/1`):** Resolved the `0x00B662D0` hook collision between `Module 13` and `Module 48` so Montenegro (`2007/08+`), Gibraltar (`2014/15+`), and Kosovo (`2017/18+`) reliably receive real European slots; added native `EUR_SEEDING+0x48` registration (`0x2C` `UEFA_NATION_COEFF` + `NATION+0x148 >= 6`), accurate seasonal coefficient denominator (`+0x16`) tracking (including `UECL-32`), and clean `<2021` (Classic + Intertoto) / `2021–2023` (`UECL-32`) / `2024+` (`Swiss-36` / `UECL-36`) coordination.

### Previous Highlights Included from `v0.7.5.6` / `base-0.5.6` / `era-0.2.5.6`

- **Italy & Belgium New Game Crash Fixed (Universal Reserve-League Schedule Fallback + Competitive B-Team Types):**
  - Fixed a vanilla FM 2006 crash when starting a New Game with Italy or Belgium loaded after linking top-flight B-teams playing in lower tiers (`Juventus Next Gen`, `Milan Futuro`, `Atalanta U23` in Serie C; `Club NXT`, `KRC Jong Genk`, `RSCA Futures`, `SL16 FC` in Belgium D2). When a reserve/youth league had fewer teams than its mirrored parent division (`19 != 20` or `12 != 16`), the vanilla schedule builder left its match-date list empty. The engine now automatically falls back to FM 2006's built-in independent reserve schedule generator and skips incompatible fixture mirroring, fixing Italy, Belgium, and any other league with parent-linked reserve divisions.
  - Changed native B-teams in Italy, Belgium, and the Netherlands from age-restricted U21 team slots to proper competitive `B` / `-2` reserve team types (matching stock FM 2006 lower-division B-teams).
- **Full Nation Reputation Parity in FM 2006 Editor (`230/230` Nations Synced):**
  - Synchronized FIFA-calibrated national team reputations across both the national-team table AND the nation records in both `server_db.dat` and `client_db.dat` (`73` nations synced in `2024/25`, `210` in `2026/27`; e.g., `Afghanistan` now shows `1150` consistently in FM 2006 Editor as well as in-game). Confirmed `0` regressions across all `31,503` club reputations and all competition reputations.
- **Three Multi-Season Crash Fixes & Save-Time Shields (from `v0.7.5.5`):**
  - Fixed a cup fixture creation index decoding bug that could corrupt a live person record's date structure before saving (+ save-time self-heal shield).
  - Restricted Germany and Italy regional geo-box writes strictly to active regional-league subclasses (skipping inactive base competition objects) so adjacent competition history pointers are never overwritten (+ save-time competition-history shield and unsigned index guard).
  - Added a multi-season squad-array pointer validator that safely detaches or compacts stale/corrupted team player slots (`2027+` saves) without writing into reused memory.
- **Season Speedup Suite (5 Switches Enabled by Default) + Experimental Match Thread Pool (Opt-In):**
  - Enabled all 5 verified RNG-identical `[Speedup]` accelerators by default in `fm2006_speedup.ini`: `season_squad_cache=1` (precomputed squad profile for anti-hoarding checks), `season_no_idle_wait=1` (removes the 20 ms idle pause between clock steps), `season_comment_index=1` (fast press-comment lookup by person), `season_staff_scan=1` (eliminates the 84-second Dec 6 national-team staff scan freeze), and `season_shortlist_filter=1` (faster AI transfer search with identical outcomes and RNG sequence).
  - **How to disable / roll back:** Every switch is independently toggleable. If you ever want to disable one or all of them, open `fm2006_speedup.ini` under `[Speedup]` and set `season_squad_cache=0`, `season_no_idle_wait=0`, `season_comment_index=0`, `season_staff_scan=0`, or `season_shortlist_filter=0`.
  - Experimental deterministic worker pool for background matches (`mt_match_sim=0`, `mt_match_threads=0`) remains **OFF by default** (opt-in; verified bit-identical across 1, 4, and 8 threads over 512-match stress runs).
- **UEFA Super Cup Modern Tie-Break Rule (`2023+`):**
  - From 2023 onward, tied UEFA Super Cup finals go straight to a penalty shoot-out with **no Extra Time** (active immediately in `2024/25` and `2026/27`, and switches dynamically in long retro saves from 2023 while keeping Extra Time for 1999-2022).
- **Five Systemic Modern Database Upgrades (`2024/25` & `2026/27`; Retro `1999-2013` Untouched):**
  - **Native B-Team / U23 Multi-Team Ownership:** Converted `331` additional safe reserve/U23 teams (`857` total native B-teams, `0` orphans, `0` dangling contracts) across Italy, Belgium, Netherlands, Portugal, Spain, Germany, and Ukraine.
  - **Strictly Ukraine-Only Modern Latinization:** Updated `432` clubs, `287` cities, `617` stadiums, and `40` competitions strictly filtered to Ukrainian entities (`Sheptytskyi`, `Samar`, `Siverskodonetsk`, `Polissya`, `Mynai`, `Avanhard`, `Metalurh`, `Hirnyk`, `Ukrainian Premier League`), with zero foreign clubs or stadiums modified and retro eras untouched.
  - **Global Director of Football & Non-Coaching Staff Roles:** Moved `723` (`2024/25`) and `695` (`2026/27`) misclassified executives (`Giuseppe Marotta`, `Giovanni Sartori`, `Paolo Maldini`, `Edu Gaspar`, `Gabriele Oriali`, `Roberto Samaden`, `Frederic Massara`, etc.) out of Coach into proper Director of Football / Board / Scout / Physio roles with their native FM24 CA/PA preserved untouched and club coaching/board arrays synced.
  - **FIFA-Calibrated National Team Reputations:** Calibrated `73` (`2024/25`) and `66` (`2026/27`) lower-tier and outlier nations (`Afghanistan 1150`, `India 1650`, `Philippines 1250`, `Malta 1150`, `Andorra 850`, `Mongolia 550`, `San Marino 500`, `Anguilla 200`), synced across both team and nation tables.
  - **Realistic Worldwide Club Statuses (`Pro` / `Semi-Pro` / `Amateur`):** Normalized `16,417` clubs in `2024/25` (`3,810` Pro / `6,345` Semi-Pro / `14,479` Amateur) and `16,589` in `2026/27` (`4,043` Pro / `6,327` Semi-Pro / `14,270` Amateur), keeping top professional divisions (`Serie A/B/C`, `Bundesliga/2. Bundesliga/3. Liga`, `Premier League`, `Belgium D1/D2`, `Ukraine D1/D2`) 100% Professional while restoring authentic Semi-Pro and Amateur status to lower divisions.
- **Special Thanks:** Huge thanks to **`BoldFatCat`** and the community for crash dumps, FM Editor audits, and relentless live testing!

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

## Dynamic Format Evolution in Retro Saves (`era-0.2.5.7`)

Start a career in `1999/00`, `2005/06`, `2008/09`, or `2013/14` and watch real-world football formats evolve automatically on clean cycle/season boundaries (never mid-tournament or mid-qualification, zero new save needed):

- **UEFA Euro-24 (`16 -> 24` teams):** activates starting with the Euro 2016 cycle (Euro 2000/2004/2008/2012 remain 16-team tournaments).
- **UEFA Nations League:** replaces the abolished Confederations Cup (after 2017) starting in `2018/19`, with a single Final Four host nation every 2 years.
- **UEFA Conference League:** activates as `UECL-32` (`2021/22` - `2023/24`) and expands to `UECL-36` from `2024/25`.
- **UEFA Super Cup Straight to Penalties:** removes Extra Time from `2023` onward (preserving Extra Time in `1999-2022`).
- **UEFA Swiss-36 League Phase:** UCL, UEL, and UECL transition to the 36-club Swiss format from `2024/25`.
- **FIFA World Cup 48 (`32 -> 48` teams) + All 6 Confederation Qualifiers:** activates from the World Cup 2026 cycle (`UEFA`, `CAF`, `AFC`, `CONMEBOL`, `CONCACAF`, `OFC` + intercontinental play-offs).
- **Kill-Switch:** Set `DynamicFormatEvolution=0` under `[MultiEra]` in `fm2006_speedup.ini`, or set environment variable `FM2006_NO_DYNAMIC_FORMAT_EVOLUTION=1`, to keep classic formats throughout a retro save. Never alters `2024/25` or `2026/27` profiles.

---

## Recommended League Setup & Honest Multi-Era Status

- **Recommended League Setup:** Load **5 to 10 nations** and their **top 1 to 2 divisions** for optimal simulation speed and realistic transfer/continental balance.
- **Beta Disclaimer:** `v0.7.5.7 Full` and `base-0.5.7 Base` are the recommended stable releases for `2024/25`. Multi-Era (`era-0.2.5.7`) is an active **Beta** branch covering 6 eras, Dynamic Era Graphics, and dynamic multi-decade format transitions; please keep rotating saves and report any edge cases.

---

## Quick 3-Step Installation & Checksums (`v0.7.5.7` / `base-0.5.7` / `era-0.2.5.7`)

**Requirement:** A clean, legal installation of **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90`).

1. Download **one single All-in-One ZIP** for your preferred edition (`Full`, `Base`, or `Multi-Era Beta`) from GitHub Releases.
2. Extract ALL contents directly into your clean FM 2006 folder (overwrite when prompted).
3. Run **`create_fm2006_2024_exe.exe`** once (verifies your `fm.exe` and creates **`fm2006_2024.exe`** locally), then launch **`fm2006_2024.exe`** and start a New Game!

| Edition / File | Size | SHA-256 |
|---|---|---|
| `OSFM_v0.7.5.7_Full_AllInOne_CC0.zip` *(Latest Full: Engine + Pixel 2.5D v2.4 + 2024/25 DB + Patcher)* | `133.87 MB` | `495E7E88C7FBAAD43CF0B74BB549BD35B81F7B2D52F223FADFBFE3B25EBD379F` |
| `OSFM_base-0.5.7_Base_AllInOne_CC0.zip` *(Stable Base: Engine + HD 2D++ + 2024/25 DB + Patcher, `pixel25d=0`)* | `129.37 MB` | `1DD8184FEB57E0BD2DE4B3B3DFB873CB9275CEDF76FF0E71069B16349853FC9A` |
| `OSFM_MultiEra_era-0.2.5.7_AllInOne_CC0.zip` *(Multi-Era Beta: Engine + Dynamic Era Graphics + Pixel 2.5D v2.4 + ALL 6 DBs + `.bin` + Patcher)* | `466.96 MB` | `DEA94ACB95F147F01A212D54AE9FF69172C63D1E8D23E22B3F5E9CE6C75F41D2` |
| `fm2006_speedup.dll` *(inside `v0.7.5.7` & `base-0.5.7`, `main`)* | `4,022,272 B` | `7E713E1C93EADE5F57329B770B307479212D6A6EF62286C2874AB575DD1919D0` |
| `fm2006_speedup.dll` *(inside `era-0.2.5.7`, `exp/multi-era`)* | `4,320,256 B` | `FAA8B7AF8F2FA1420A6E03573C880FDD53875B556797C014B6512C0D204337F4` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(Pixel 2.5D v2.4, inside `v0.7.5.7` & `era-0.2.5.7`)* | `1,261,056 B` | `DC518969C009E665E273EAD1124C25C3EBA36BA3D731159F07EC67C4AB06A2FE` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match, `v0.7.5.7` & `era-0.2.5.7`)* | Toggle **Pixel 2.5D v2.4** Match Viewer (`Y`/`T` = cycle/toggle era visual style, `C` = camera, `V` = live/classic zoom, `F12` = pixel scale, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden in neutral AI-vs-AI replays) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.5.7` / `era-0.2.5.7`)* | Pick Season Profile (`1999/00`..`2026/27`), Career Mode (`Manager` / `Director of Football` / `Club Owner`), and opt-in Ecosystem modules before New Game |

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
