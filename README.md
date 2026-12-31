# OldSchool FM (OSFM) - FM 2006 Modern Remaster (`v0.7.5.3` Full + Pixel 2.5D v2.4 | `v0.5.3` Base | `era-0.2.5.3` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

**OldSchool FM (OSFM)** is a clean-room CC0 1.0 engine remaster and multi-era platform for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **240/240 + 4/4** automated tests verified on `main`, **271/271 + 4/4** tests and **6/6** era harness verified on `exp/multi-era`), the brand-new **Pixel 2.5D v2.4 Match Viewer (`F10`, `<1 ms/frame`)** with automatic per-year era styling (`1999-2004`, `2005-2014`, `2015+`; hotkeys `Y`/`T`), authentic `1999-2004` retro balls, wooden ad boards, deep sagging box nets, retro 2-line scoreboards, 90% black boots, Edgar Davids' orange goggles (`1999-2008`), and 4 dedicated per-era player appearance tables (`1999`, `retro 2005-2012`, `2013-2014`, `2015+`), **Dynamic Format Evolution** in retro Multi-Era saves (automatically evolving Euro-16 -> Euro-24 from 2016, UEFA Nations League from 2018/19, Conference League from 2021, Swiss-36 UCL/UEL/UECL from 2024/25, and World Cup 48 + all 6 confederation qualifiers from 2026 without starting a new save), **HD 2D++ (`F9`)** with zero pitch-resize drift, **Italy Serie C/D/Eccellenza pyramid rotation & self-heal**, **modern France Barrages (`L1/L2/National`)**, **clean Barcelona & Atletico Madrid UCL first-team seeding**, **global continental cup null-safety & extinct-club cleanup**, **seamless `cmt_ramdisk` auto-spill past 32 MB**, **`PSI_R6025` crash shield**, **Experimental `[TransferMarket]` (`Enabled=1`)**, **UEFA Nations League default ON**, **World Cup 48**, **odd-year Euro U-21**, **calibrated xG v2**, **5-in-3 / Extra Time substitutions**, and the **100% opt-in Club & Career Ecosystem**.

> **Package Structure & All Databases Out of the Box:** Engine/viewer packages (`OSFM_v0.7.5.3_Full_CC0.zip`, `OSFM_v0.5.3_Base_CC0.zip`, `OSFM_MultiEra_era-0.2.5.3_CC0.zip`, `~2-7 MiB`) and the git source tree are 100% clean-room CC0 1.0 (Public Domain). Ready-to-play database packs for **all 6 eras** (`2024/25` on every release, plus `1999/00`, `2005/06`, `2008/09`, `2013/14`, and `2026/27` on `era-0.2.5.3`) are attached directly as **separate standalone ZIP assets (`<= 50 MiB` per part) right on the GitHub Releases pages** so you can extract and play out of the box (never committed into the git tree and never mixed inside the CC0 engine ZIPs). `fm.exe` is never distributed (built locally from your own `6.0.2f72973` `fm.exe` via `create_fm2006_2024_exe.exe`), and the optional 17.9 GB graphics pack stays on FEX.NET.

---

## Choose Your Release Track: `v0.7.5.3` (Full) vs `v0.5.3` (Base) vs `era-0.2.5.3` (Multi-Era Beta)

| Release Track | Status | What's Inside (Ready to Play Out of the Box) | Best For |
|---|---|---|---|
| **[`v0.7.5.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.3)** *(Full Edition: Pixel 2.5D v2.4 + 2024/25 DB + Pyramid/Cup Stability)* | **Latest - Full** | **Everything in `v0.5.3` (Base) plus Pixel 2.5D v2.4 (`F10`), all 6 appearance/leader tables, and the opt-in Career Ecosystem:** `fm2006_speedup.dll` (`240/240 + 4/4` PASS), Pixel 2.5D v2.4 (`<1 ms/frame`, era auto-style `1999-2004` / `2005-2014` / `2015+`, Davids' goggles, live captains, 4-mast shadows, weather, net physics), HD 2D++ zero-drift pitch resize, Italy pyramid slot rotation & self-heal, modern France Barrages, Barcelona/Atletico UCL first-team seeding, universal cup stage null guard, `cmt_ramdisk` spill-to-disk, `PSI_R6025` shield, Experimental `[TransferMarket]` (`Enabled=1`), UEFA Nations League default ON, plus **`2024/25` DB ready in 3 standalone ZIP parts** | Players who want the recommended complete `2024/25` modern remaster with Pixel 2.5D v2.4 (`F10`), HD 2D++ (`F9`), opt-in Career Ecosystem, and every stability and UI fix |
| **[`v0.5.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.3)** *(Stable - Base Edition: Classic Engine + 2024/25 DB + HD 2D++ `F9`)* | **Stable - Base** | **Clean classic base edition (`pixel25d=0`, no 2.5D or Career Ecosystem payloads):** same verified `fm2006_speedup.dll` (`240/240 + 4/4` PASS) with HD 2D++ zero-drift resize, Italy pyramid rotation & self-heal, modern France Barrages, Barcelona/Atletico UCL fix, universal cup null guard, `cmt_ramdisk` spill-to-disk, `PSI_R6025` shield, Experimental `[TransferMarket]` (`Enabled=1`), UEFA Nations League default ON, World Cup 48, odd-year Euro U-21, xG v2, 5-in-3 subs, plus **`2024/25` DB ready in 3 standalone ZIP parts** | Players who want a clean classic Manager experience with maximum long-save stability, HD 2D++ (`F9`), modern tournaments, and zero extra modules |
| **[`era-0.2.5.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.3)** *(Multi-Era Beta: 6 Playable Eras `1999/00` - `2026/27` + Dynamic Format Evolution + Pixel 2.5D v2.4)* | **Pre-release - Beta** | **Single-executable Multi-Era engine (`271/271 + 4/4` PASS, `6/6` era harness PASS) + Pixel 2.5D v2.4 + ALL 6 DBs out of the box (`1999/00`, `2005/06`, `2008/09`, `2013/14`, `2024/25`, `2026/27`):** automatic cycle-gated **Dynamic Format Evolution** in retro saves (Euro-24 from 2016, Nations League from 2018/19, UECL from 2021, Swiss-36 from 2024/25, WC-48 + all 6 confederation qualifiers from 2026; kill-switch `DynamicFormatEvolution=0`), authentic `1999/00` era with `TEAM_CLUB` & `WC_ASIA`/`WC_AFRICA` fixes, `2005/06` `SCG -> SRB + MNE` split & `GIB`/`KOS` admission, `2008/09` & `2013/14` full profiles, `2026/27` future profile, dynamic inflation economy, historical investors/renames, historical regens, EU/Brexit timeline, and CC0 Python builders | Players and testers who want to play across 6 football eras (`1999/00`, `2005/06`, `2008/09`, `2013/14`, `2024/25`, `2026/27`) and watch tournaments evolve naturally through football history |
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

- **Watch / Download 1999-2004 Retro Showcase Video (1080p MP4):** [`legends_1999_2004_pixel.mp4` (`27.50 MiB`)](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.7.5.3/legends_1999_2004_pixel.mp4)
- **Performance & Zero Leaks:** `0.79 ms/frame` average at `1920x1080` evening rain with 52,000 seats (`1,068 FPS` unthrottled), `7/7` automated self-tests PASS, `dGDI=+0`, `dUSER=+0`, `VEH_FAULTS=0`.
- **Automatic Styling by Match Year (`Y`/`T` hotkeys to preview/override):**
  - **`1999-2004`:** classic 90s/early-2000s match balls, wooden advertising boards, deep sagging box nets, retro 2-line scoreboards, 90% black boots, and Edgar Davids' iconic orange goggles (`1999-2008`).
  - **`2005-2014`:** painted static perimeter boards, glossy bevelled broadcast scoreboards, mid-2000s/early-2010s boot palette.
  - **`2015+`:** animated scrolling LED boards with `GOAL!` flash, modern flat TV scoreboards, modern boot palette.
- **Per-Era Appearance & Captain Tables (All 6 `.bin` Assets Included):** `pixel25d_player_traits_1999.bin` (`56,430` players), `pixel25d_player_traits_retro.bin` (`149,591` players, 2005-2012), `pixel25d_player_traits_2013.bin` (`102,581` players, 2013-2014), `pixel25d_player_traits.bin` (`232,408` players, 2015+), `pixel25d_leaders.bin` (`177,143` leaders across all 6 eras), plus live 1-bit captain transfer telemetry from FM 2006.

---

## Dynamic Format Evolution in Retro Saves (`era-0.2.5.3`)

Start a career in `1999/00`, `2005/06`, `2008/09`, or `2013/14` and watch real-world football formats evolve automatically on clean cycle/season boundaries (never mid-tournament or mid-qualification, zero new save needed):

- **UEFA Euro-24 (`16 -> 24` teams):** activates starting with the Euro 2016 cycle (Euro 2000/2004/2008/2012 remain 16-team tournaments).
- **UEFA Nations League:** replaces the abolished Confederations Cup (after 2017) starting in `2018/19`, with a single Final Four host nation every 2 years.
- **UEFA Conference League:** activates as `UECL-32` (`2021/22` - `2023/24`) and expands to `UECL-36` from `2024/25`.
- **UEFA Swiss-36 League Phase:** UCL, UEL, and UECL transition to the 36-club Swiss format from `2024/25`.
- **FIFA World Cup 48 (`32 -> 48` teams) + All 6 Confederation Qualifiers:** activates from the World Cup 2026 cycle (`UEFA`, `CAF`, `AFC`, `CONMEBOL`, `CONCACAF`, `OFC` + intercontinental play-offs).
- **Kill-Switch:** Set `DynamicFormatEvolution=0` under `[MultiEra]` (or `[Era]`) in `fm2006_speedup.ini`, or set environment variable `FM2006_NO_DYNAMIC_FORMAT_EVOLUTION=1`, to keep classic formats throughout a retro save. Never alters `2024/25` or `2026/27` profiles.
- **Note:** FIFA Club World Cup 32 remains a stub for a future update.

---

## Key Engine & 6-Database Fixes in This Release

- **Italy Pyramid (`Serie C / Serie D / Eccellenza`):** fixed regional group slot rotation and added automatic self-healing for damaged saves.
- **Modern France Barrages:** implemented modern `Ligue 1 / Ligue 2 / National` promotion/relegation play-offs (`Barrages`).
- **Barcelona & Atletico Madrid UCL Seeding:** moved Champions League continental slots cleanly off B-teams onto the first teams.
- **1999/00 Era & Global Cup Safety:** added `TEAM_CLUB` next-division out-of-bounds guard, 18-site `WC_ASIA`/`WC_AFRICA` year-gate symmetry, universal `CUP_STAGE::collect_teams` null guard, and cleanup of 16 extinct clubs across continental competitions in all 6 databases.
- **HD 2D++ & Match UI Polish:** fixed HD 2D++ pitch resize drift (`0.0000px`, markings strictly bound inside `pitch_rect` on resize and match reset), eliminated the 2D replay ghost frame, unclipped `Skip to FT`, fixed dual-team subs display, auto-hid `Match Stats` in neutral AI-vs-AI replays (`Alt+F6`/`Ctrl+F6` override), fixed blocked-shot xG accounting, added NT crest fallback, UEFA Super Cup venue rotation, balanced `<= 4` matches/day WC-48 schedule spread, and `Transfers -> History` floor.
- **Special Thanks:** Huge thanks to **`BoldFatCat`** for thorough multi-season testing, bug reports, and crash dumps!

---

## Recommended League Setup & Important Disclaimer

- **Recommended League Setup:** For the best simulation speed and multi-season stability, load **5 to 10 nations** and their **top 1 to 2 divisions**. Avoid loading 50+ nations alongside deep 3rd-4th regional tiers simultaneously.
- **Use at Your Own Risk:** All new eras, league pyramids, and dynamic format transitions passed extensive automated and regression verification (`271/271 + 4/4` x86 tests on Multi-Era, `240/240 + 4/4` on Stable, `6/6` era harness, `7/7` Pixel 2.5D v2.4 self-test), however long live multi-decade playthroughs have limited real-world testing so far. Please keep rotating saves, share feedback, and attach `crash_minidump.dmp` if you encounter any issue.

---

## Installation & Release Checksums (`v0.7.5.3` Full / `v0.5.3` Base / `era-0.2.5.3` Beta)

**Requirement:** A clean installation of **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90`).

1. **Fresh install (`2024/25` Full or Base):** Download `OSFM_v0.7.5.3_Full_CC0.zip` (or `OSFM_v0.5.3_Base_CC0.zip`) plus the 3 `OSFM_DB_2024_25_Part*.zip` archives hosted right on the same release page. Extract all ZIPs into your FM 2006 root directory (each part is a standard standalone Windows ZIP).
2. **Multi-Era (`era-0.2.5.3`):** Download `OSFM_MultiEra_era-0.2.5.3_CC0.zip`, the 3 `2024/25` DB parts (`data/db/`), and whichever era profile DB packs you want (`1999/00`, `2005/06`, `2008/09`, `2013/14`, `2026/27` -> `data/db_profiles/`), all available right on [`era-0.2.5.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.3). Extract into your FM 2006 root directory and pick your Season Profile in the Main Menu before starting a New Game.
3. **One-time executable build:** Run **`create_fm2006_2024_exe.exe`** once (included in every engine ZIP, or standalone in `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`. Always launch OSFM via **`fm2006_2024.exe`**.

| File / Package | Size | SHA-256 |
|---|---|---|
| `OSFM_v0.7.5.3_Full_CC0.zip` *(Latest Full Engine + Pixel 2.5D v2.4 + 6 `.bin` tables, CC0 1.0)* | `6.47 MiB` | `587D331145E9C6ECBC092957EE112B7D0E331D491DD17064764FCC7B2B57B271` |
| `OSFM_v0.5.3_Base_CC0.zip` *(Stable Base Engine, `pixel25d=0`, CC0 1.0)* | `1.98 MiB` | `AFDE76F99827C9CEC6B7C724F164DE075EED5932FA5939F29EBCA1E53E6AACAC` |
| `OSFM_MultiEra_era-0.2.5.3_CC0.zip` *(Multi-Era Beta Engine + Pixel 2.5D v2.4 + 6 `.bin` tables + CC0 tools)* | `6.89 MiB` | `03589A88063A096E3439347BB62F7593C0B822D65F1A6298EFF8B4BB9A0FC6CE` |
| `OSFM_DB_2024_25_Part1_Core_v0.7.5.3.zip` *(`2024/25` DB Part 1/3: core, history, lnc)* | `47.70 MiB` | `1450CD3105B4E5CA80C8A353B9DFEC0FBF7965AEF97862BC1AB6657A54023F52` |
| `OSFM_DB_2024_25_Part2_LangDB_v0.7.5.3.zip` *(`2024/25` DB Part 2/3: `lang_db.dat`)* | `31.44 MiB` | `C520555FD38B2F0D00A829345156278CA73249BF39D205DC652ED09032D445BE` |
| `OSFM_DB_2024_25_Part3_PeopleDB_v0.7.5.3.zip` *(`2024/25` DB Part 3/3: `people_db.dat`)* | `48.15 MiB` | `1ADB2E998E3232C2FD2D246E1424C23F9C17156D6B36936D7495A167BDD5451C` |
| `OSFM_MultiEra_DB_1999_00_era-0.2.5.3.zip` *(`1999/00` OldSchool DB, complete single ZIP; on `era-0.2.5.3`)* | `32.49 MiB` | `05B272949DBDB5A93D171CC76FD671345AA7DAB95D0FC9216D0529205CF4D799` |
| `OSFM_MultiEra_DB_2005_06_Part1_Core_era-0.2.5.3.zip` *(`2005/06` DB Part 1/2; on `era-0.2.5.3`)* | `31.79 MiB` | `B9E684DBE6DA8A32589566E1675AAD8ACB610EA74873F8E002A0D463D15B9124` |
| `OSFM_MultiEra_DB_2005_06_Part2_People_era-0.2.5.3.zip` *(`2005/06` DB Part 2/2; on `era-0.2.5.3`)* | `18.91 MiB` | `F75C202F3155ED9A2BB96AF0333776026C7CDD4EF4D33CDCAA687CF7A5619885` |
| `OSFM_MultiEra_DB_2008_09_Part1_Core_era-0.2.5.3.zip` *(`2008/09` DB Part 1/2; on `era-0.2.5.3`)* | `36.04 MiB` | `782C31CC8FCB330DC0CC9A26E812AD22F93A8995D1292D8F29B2E749BAAE3FD8` |
| `OSFM_MultiEra_DB_2008_09_Part2_People_era-0.2.5.3.zip` *(`2008/09` DB Part 2/2; on `era-0.2.5.3`)* | `19.98 MiB` | `D53A6D596115F67B53BEC26F9E57E28F29C40BE686DA26DCB3B7C99056F0634E` |
| `OSFM_MultiEra_DB_2013_14_Part1_Core_era-0.2.5.3.zip` *(`2013/14` DB Part 1/2; on `era-0.2.5.3`)* | `42.95 MiB` | `6BF2C6CFB19A1ED1C34B061AC87D33E53447DFB9CA0DF4C160B151165E05BC6F` |
| `OSFM_MultiEra_DB_2013_14_Part2_People_era-0.2.5.3.zip` *(`2013/14` DB Part 2/2; on `era-0.2.5.3`)* | `22.72 MiB` | `553BBBB7B4FF0639C827EB5B5C930355DAE534B803A6D02E5765BF5515487A90` |
| `OSFM_MultiEra_DB_2026_27_Part1_Server_PlHist_era-0.2.5.3.zip` *(`2026/27` DB Part 1/3; on `era-0.2.5.3`)* | `45.63 MiB` | `9750C0B1835F52947C5EA4B35DCE7873CA421B156593DF8F2D62E7DB22F03E6D` |
| `OSFM_MultiEra_DB_2026_27_Part2_Client_Lang_era-0.2.5.3.zip` *(`2026/27` DB Part 2/3; on `era-0.2.5.3`)* | `40.15 MiB` | `657CB5B28A811CCE9697AEC7EE4ACB3C912FB3858BFE659C1633C1B7940617A1` |
| `OSFM_MultiEra_DB_2026_27_Part3_People_era-0.2.5.3.zip` *(`2026/27` DB Part 3/3; on `era-0.2.5.3`)* | `37.53 MiB` | `3BECC55263BB9626AA2C740EFFB655386D1FB673656CE70FB74D8779EB8E7E21` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone clean-room patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `legends_1999_2004_pixel.mp4` *(Pixel 2.5D v2.4 1999-2004 1080p showcase video)* | `27.50 MiB` | `9473AD750EBF83EE63FFFD2DCAB65082BB5A00BEE79F1EEED41AB4996E33B08C` |
| `eras_1999_2005_2013_2025.png` *(Pixel 2.5D v2.4 4-era visual comparison)* | `0.22 MiB` | `7333BB075BA1B42CDB1AA5B692D76912B7EF9A2B65E2DA86794C65C45172E9E6` |
| `fm2006_speedup.dll` *(inside `v0.7.5.3` & `v0.5.3`, 240/240 + 4/4 PASS)* | `3,852,800 B` | `ED502001DC6491EE61AD627A4778686471EEF7CA9C6C7E50D67BCD825519D888` |
| `fm2006_speedup.dll` *(inside `era-0.2.5.3`, 271/271 + 4/4 PASS, 6/6 harness)* | `4,069,888 B` | `C2FD6711CCE531A0AB77B08ABD8D517F3A07CA39288F0FFBAE35840243BE8EC4` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(Pixel 2.5D v2.4, inside `v0.7.5.3` & `era-0.2.5.3`)* | `1,261,056 B` | `DC518969C009E665E273EAD1124C25C3EBA36BA3D731159F07EC67C4AB06A2FE` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match, `v0.7.5.3` & `era-0.2.5.3`)* | Toggle **Pixel 2.5D v2.4** Match Viewer (`Y`/`T` = cycle/toggle era visual style, `C` = camera, `V` = live/classic zoom, `F12` = pixel scale, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden in neutral AI-vs-AI replays) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.5.3` / `era-0.2.5.3`)* | Pick Season Profile (`1999/00`..`2026/27`), Career Mode (`Manager` / `Director of Football` / `Club Owner`), and opt-in Ecosystem modules before New Game |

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
