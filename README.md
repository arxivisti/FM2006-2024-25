# FM 2006 (2024/25) - Modern Remaster (`v0.7.5.2` Full + Pixel 2.5D v2.3 | `v0.5.2` Base | `era-0.2.5.2` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A clean-room CC0 1.0 engine remaster for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **232/232** automated tests verified on `main`, **254/254** on `exp/multi-era`), **seamless `cmt_ramdisk` auto-spill past 32 MB** with paired data/index recovery, clean Save/Load/New Game cache coherency, and negative-index DB table guards (eliminating June 2026 / June 2028 `array access out of bounds` storms and downstream heap corruption), the **`PSI_R6025` self-heal crash shield** (eliminating `R6025 - pure virtual function call` crashes in player statistics recording and save serialization on new and existing saves), the **Experimental modular `[TransferMarket]` engine** (`Enabled=1` by default across Full, Base, and Multi-Era; 100% `.fm` save-compatible and disableable anytime via `[TransferMarket] Enabled=0`), the brand-new **Pixel 2.5D v2.3 Broadcast Match Viewer (`F10`)** with live in-game match captains (1-bit telemetry flag, zero shared-memory ABI change), daylight silhouettes and 4-mast evening floodlight shadows, upgraded rain/snow/fog weather with wet slide-tackle marks and the orange winter ball, velocity-driven goal net bulging physics, jumping free-kick walls, era-aware animated LED vs painted ad boards, era TV scoreboards, and smooth dynamic live camera zoom (`V` toggles classic pixel-lock), a clean-room local executable patcher (`create_fm2006_2024_exe.exe` that builds Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party executable), **zero blank national team staff rows**, **old-save even-year (`2026`/`2028`) World Cup 48 and EURO 24/28 out-of-bounds self-healing**, **save/reload-safe Europa League (`3Q`/`Play-Off`) to Conference League drop-downs with leap-year 2028 protection**, **Match UI polish** (widened Match Team Stats columns + automatic left-sidebar `Match Stats` hiding in neutral AI-vs-AI matches with `Alt+F6` / `Ctrl+F6` override), **UEFA Nations League enabled by default**, **World Cup 2026 and EURO 2028 stadium capacity floors + EURO multi-day knockout spread**, **~385 lower-league club-nation null auto-heal**, **55-nation UEFA Senior and Youth (U-21, U-19, U-23) national squad fixes**, **universal domestic cup stage underflow & draw crash protection**, **zero-ghost 55-nation UEL/UECL allocation**, **zero blank UEFA club coefficients**, **Weak National Team Grey Player Cap (FIFA 175+)**, **vanilla Match Engine set-piece crash protection**, **freeze-free Huge-DB & Save/Load Acceleration**, smooth **60 FPS HD 2D++ (`F9`)**, **World Cup 2026 / 2030 / 2034 (48 teams)**, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 XML layouts**, and the **100% opt-in Club & Career Ecosystem**.

> **Package Structure & Licensing Notice:** Engine/viewer packages (`FM2006_v0.7.5.2_Full_CC0.zip`, `FM2006_v0.5.2_Base_CC0.zip`, `FM2006_MultiEra_era-0.2.5.2_CC0.zip`, ~2-6 MiB) and the git source tree are 100% clean-room CC0 1.0 (Public Domain). Ready-to-play database packs (`2024/25` in 3 standalone ZIP parts on `v0.7.5.2`, and `2005/06`, `2008/09`, `2026/27` in 7 modular per-era standalone ZIP parts on `era-0.2.5.2`) are provided strictly as **separate optional ZIP assets in GitHub Releases** (never committed to the git repository and never bundled inside the CC0 engine ZIPs). `fm.exe` is never distributed (generated locally from your own `6.0.2f72973` `fm.exe` via `create_fm2006_2024_exe.exe`), and the optional 17.9 GB graphics pack stays on FEX.NET.

---

## Choose Your Release Track: `v0.7.5.2` (Full) vs `v0.5.2` (Base) vs `era-0.2.5.2` (Multi-Era Beta)

Both stable releases (`v0.7.5.2` Full and `v0.5.2` Base) share the latest `fm2006_speedup.dll` (**232/232 + 4/4** tests PASS, including seamless `cmt_ramdisk` spill-to-disk past 32 MB, paired `*_dt.cmt`/`*_id.cmt` recovery, Save/Load/New Game cache coherency, negative-index DB table guards, 1-bit live match captain telemetry, the `PSI_R6025` pure virtual crash shield, **Experimental `[TransferMarket]`** engine, zero blank national team staff rows, old-save even-year `2026`/`2028` out-of-bounds self-healing, stateless save/reload-safe Europa League to Conference League drop-downs with leap-year 2028 fix, neutral AI-vs-AI Match Stats sidebar auto-hide, widened `match team stats full.xml` headers, World Cup 2026 & EURO 2028 venue capacity floors and EURO knockout spread, club-nation null auto-heal, UEFA Nations League default ON, 55-nation UEFA Senior/Youth squad fixes, complete 55-nation UECL/UEL entrant closure, Weak National Team Grey Player Cap, Match Engine set-piece crash protection, and Huge-DB speedups), clean-room `create_fm2006_2024_exe.exe`, safe `data/settings/settings.xml`, and clean defaults (`Mode=manager`, all 5 optional Career Ecosystem modules `Enabled=0`, `[NationsLeague] Enabled=1`, `[TransferMarket] Enabled=1` *(Experimental)*, `weak_nt_grey_cap=1`, `throttle_ui_on_continue=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.7.5.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.2)** *(Full Edition: `cmt_ramdisk` Spill-to-Disk + Pixel 2.5D v2.3 + Live Captains + `PSI_R6025` Shield + Experimental `[TransferMarket]`)* | **Latest - Full** | **Everything in `v0.5.2` (Base) plus Pixel 2.5D v2.3 (`F10`) and the complete opt-in Career Ecosystem:** seamless `cmt_ramdisk` auto-spill past 32 MB, paired `_dt`/`_id` recovery, Save/Load coherency & neg-idx DB guards; **Pixel 2.5D v2.3** (live in-game captains, 4-mast floodlight shadows, rain/snow/fog weather, goal net bulging physics, era LED vs painted boards, era TV scoreboards, dynamic zoom); `PSI_R6025` self-heal crash shield; **Experimental `[TransferMarket]`** (`Enabled=1`, disableable via `Enabled=0`); zero blank NT staff; EL `3Q`/`Play-Off` -> UECL drop-downs; Match UI polish; WC26/EURO28 venue floors; UEFA Nations League default ON; plus opt-in DoF 2.0, Club Owner 2.0, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the recommended complete modern remaster with Pixel 2.5D v2.3 (`F10`), HD 2D++ (`F9`), long-save `cmt_ramdisk` & `PSI_R6025` protection, Experimental `[TransferMarket]`, UEFA Nations League, optional Career Ecosystem, and every stability and UI fix |
| **[`v0.5.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.2)** *(Stable - Base Edition: Classic Engine + `cmt_ramdisk` Stability + `PSI_R6025` Shield + Experimental `[TransferMarket]` + HD 2D++ `F9`)* | **Stable - Base** | **Clean classic base edition (`pixel25d=0`, no Career Ecosystem payloads):** seamless `cmt_ramdisk` auto-spill past 32 MB, paired `_dt`/`_id` recovery, Save/Load coherency & neg-idx DB guards; live match captain telemetry; `PSI_R6025` self-heal crash shield; **Experimental `[TransferMarket]`** (`Enabled=1`, disableable via `Enabled=0`); zero blank national team staff rows; old-save even-year (`2026`/`2028`) OOB self-heal; save/reload-safe EL `3Q`/`Play-Off` -> UECL drop-downs & leap-year 2028 fix; widened Match Team Stats columns & neutral AI-vs-AI Match Stats auto-hide; WC26/EURO28 stadium capacity floors & EURO knockout schedule spread; lower-league club-nation null auto-heal; UEFA Nations League default ON; 55-nation UEFA Senior & Youth squad fixes; zero blank UEFA club coefficients; Weak National Team Grey Player Cap; Match Engine set-piece crash fix; freeze-free Huge-DB speedups; World Cup 48 & Euro U-21; calibrated xG v2; and 5-in-3 / Extra Time substitution rules | Players who want a clean classic Manager experience with rock-solid long-save stability, smooth Huge-DB performance, `PSI_R6025` crash protection, Experimental `[TransferMarket]`, UEFA Nations League, HD 2D++ (`F9`), modern tournaments, and every stability and UI fix |
| **[`era-0.2.5.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.2)** *(Experimental Pre-release: Multi-Era Engine `2005/06`, `2008/09`, `2024/25`, `2026/27` + Pixel 2.5D v2.3 + `cmt_ramdisk` Fix + `SCG->SRB+MNE` & `GIB`/`KOS`)* | **Pre-release - Beta** | **Single-executable Multi-Era engine + era-aware Pixel 2.5D v2.3 viewer + CC0 Python builders (plus separate optional modular per-era DB ZIPs in Releases):** 4 selectable season profiles (`2005/06`, `2008/09`, `2024/25`, `2026/27`) with save-scoped lock; full `cmt_ramdisk` auto-spill + paired `_dt`/`_id` recovery + era-switch coherency & neg-idx DB guards; **Pixel 2.5D v2.3** (era LED vs painted boards, era TV scoreboards, live captains, 4-mast shadows, weather, net physics, dynamic zoom); July 2006 `SCG -> SRB + MNE` league split + `2007/08` Montenegrin UEFA slots; year-gated Gibraltar (`2013/2014`) & Kosovo (`2016/2017`) club/UEFA admission; `PSI_R6025` shield & **Experimental `[TransferMarket]`** (`Enabled=1`); multi-era kit & reputation sync tooling (`tools/sync_era_kits_and_reps.py`); full `2008/09` competition history (`1,084` verified 2006-2008 rows, 0 reserve leaks) and authentic Year-1 qualifiers; dynamic inflation economy, historical hosts, year-gated match rules, historical regens, and retro facepack overlay | Testers who want to run multiple historical and future eras (`2005/06`, `2008/09`, `2024/25`, `2026/27`) out of the box (via separate optional per-era DB packs) or rebuild from their own FM databases while keeping `v0.7.5.2` / `v0.5.2` as the stable daily driver |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with engine speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.7.5.2` (Full), `v0.5.2` (Base) & `era-0.2.5.2` (Beta)

### Highlights (`v0.7.5.2`, `v0.5.2` & `era-0.2.5.2`)
- **Long-Save `cmt_ramdisk` Stability Overhaul (Fixes June 2026/2028 OOB Storms & Euro 2028 Heap Crash):**
  - Replaced the hard 24 MB ceiling in the temporary `.cmt` RAM-disk with **seamless lossless spill-to-disk past 32 MB** (`24 MB` attach cap, `64 MB` total pool), eliminating silent truncation when `player_stats_hist_dt.cmt` grows past 24 MB on long huge-DB saves.
  - Upgraded `FILESTREAM_RPB_RECOVERED` to close sibling `DATA_FILE` stream slots and remove/evict **both** `*_dt.cmt` and `*_id.cmt` together so stale index offsets can never seek mid-record into a regrown data file.
  - Flushed dirty `.cmt` buffers deterministically before `SAVE_PACKER` packs compressed or uncompressed saves, discarded stale buffers cleanly on save load / database clear / New Game / era switch, blocked negative relative seeks on `.cmt` headers, upgraded `DbTable` bounds checks to unsigned, and added negative-index guards on `StepArray` and `DbTable` writes.
- **Pixel 2.5D v2.3 Match Viewer (`F10`, in `v0.7.5.2` Full & `era-0.2.5.2` Beta):**
  - **Live Match Captains from FM 2006:** Wired a 1-bit live captain flag in match telemetry (zero shared-memory ABI change) so the captain's armband follows FM 2006's active captain and transfers automatically on substitutions.
  - **Lighting, Weather & Net Physics:** Daylight player silhouettes, 4-mast evening floodlight shadows without double-darkening overlaps, rain with wet slide-tackle marks, falling winter snow with the orange winter ball, overcast winter lighting, drifting fog, velocity-driven goal net bulging physics, jumping free-kick walls, and foul/offside gestures.
  - **Era Presentation & Dynamic Live Camera:** Animated scrolling LED boards (`GOAL!` flash) and flat TV scoreboards from 2013 onward vs painted static boards and glossy bevelled scoreboards in retro 2005-2012 seasons, plus smooth dynamic zoom on set pieces, shots, and goals (`V` toggles classic pixel-lock camera anytime).
  - **30-Second 1080p Showcase Video:** [Download / Watch `pixel25d_showcase_v23.mp4`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.7.5.2/pixel25d_showcase_v23.mp4) (`7/7` self-test PASS, `0.72 ms` avg frame time at 1080p evening rain, `dGDI=+0`, `dUSER=+0`, `VEH_FAULTS=0`).
- **`PSI_R6025` Self-Heal Shield & Experimental `[TransferMarket]` Module 52 (`Enabled=1` by Default):**
  - Eliminates `R6025 - pure virtual function call` and null-vtable crashes inside `PLAYER_STATS_INFO` across save, destructor, clear, set, and add paths on new and existing saves.
  - Brings all 10 modular modern transfer improvements (Age/PA wonderkid pricing, final contract year discounts, year-gated inflation, AI squad anti-hoarding, 18-21 youth loans, free-agent post-window wage decay, `2023+` modern transfer flows, loan future fees, sell-on & ESP/POR/BRA release clauses, and 48-hour Deadline Day logic). 100% `.fm` save-compatible; set `[TransferMarket] Enabled=0` in `fm2006_speedup.ini` anytime to restore classic behavior.
- **Multi-Era `era-0.2.5.2` Highlights (`exp/multi-era` Pre-release):**
  - July 2006 `SCG -> SRB + MNE` club-league separation (`Prva Liga SCG` split + `2007/08` Montenegrin UEFA slots), year-gated Gibraltar (`2013/2014`) & Kosovo (`2016/2017`, 14 canonical clubs) club and UEFA activation, and clean-room kit/colour & club reputation sync tooling (`tools/sync_era_kits_and_reps.py`) verified across all 4 eras.
- **Synced Stability & Match UI Fixes (All Tracks):**
  - Zero blank national team staff rows, old-save even-year `2026`/`2028` OOB self-heal, stateless save/reload-safe `EL 3Q/PO -> UECL` drop-downs + leap-year 2028 fix, widened `data/skins/fm2006_modern_wide/panels/match team stats full.xml` columns, and neutral AI-vs-AI `Match Stats` left-sidebar auto-hide (`Alt+F6` / `Ctrl+F6`).

### Included from `v0.7.0` through `v0.7.4` / `v0.4.5` through `v0.4.9`
- **World Cup 2026 & EURO 2028 Venues + EURO Knockout Spread:** Round-tiered minimum stadium capacity floors (WC: 40k/50k/70k; EURO: 30k/40k/55k), locked US venues from WC 2026 QF onward (Final at Rose Bowl), and EURO knockouts spread across R16 (4d), QF (2d), and SF (2d).
- **Pixel 2.5D Match Viewer Upgrade (`F10`, Full & Multi-Era):** True player height scaling across the pitch, 1,823 real club captains wearing armbands, and new goalkeeper, tackle, and goal celebration animations.
- **UEFA Nations League Default ON & 55-Nation UEFA Senior/Youth Squads:** Day-1 and `World -> International` dropdown branding, real home national stadiums, March Extra Time and Penalties, June Final Four + history, clean multi-cycle rollover, and full Day-1 Senior/U-21/U-19/U-23 national squads across all 55 UEFA associations.
- **Complete 55-Nation UEFA Closure, Zero Blank Coeffs, Weak-NT Grey Cap & Crash Protection:** Strict Season 1 database-tag priority, automatic 20% association coefficient floor, Weak National Team Grey Player Cap (`FIFA rank 175+`), ~385 lower-league club-nation null auto-heal, universal domestic cup draw crash protection, and vanilla Match Engine set-piece crash protection.

**Pixel 2.5D Animations Preview:**

https://github.com/user-attachments/assets/33593dbd-c2e0-40c3-a4fa-3df6e7554493

---

## Installation & Release Checksums (`v0.7.5.2` Full / `v0.5.2` Base / `era-0.2.5.2` Beta)

**Requirement:** A clean installation of **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90`). Other FM editions (e.g. FM 24) and other FM 2006 patch builds are not compatible.

1. **Fresh install (2024/25 Full or Base):** Download your CC0 engine ZIP (`FM2006_v0.7.5.2_Full_CC0.zip` or `FM2006_v0.5.2_Base_CC0.zip`) + the 3 separate optional 2024/25 database ZIPs hosted on [`v0.7.5.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.2) (`126.00 MiB` total: [`Part 1 Core`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.7.5.2/FM2006_DB_2024_25_Part1_Core_v0.7.5.2.zip), [`Part 2 LangDB`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.7.5.2/FM2006_DB_2024_25_Part2_LangDB_v0.7.5.2.zip), [`Part 3 PeopleDB`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.7.5.2/FM2006_DB_2024_25_Part3_PeopleDB_v0.7.5.2.zip)). Extract all archives directly into your FM 2006 root directory (each part is a standard standalone Windows ZIP, no multi-volume tool required).
   - *For Multi-Era (`era-0.2.5.2`):* Also download and extract whichever era profile ZIP parts you want from [`era-0.2.5.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.2) (`2005/06`: 2 parts, `2008/09`: 2 parts, `2026/27`: 3 parts) into your FM 2006 root directory (`data/db_profiles/`).
2. **Updating from an earlier mod version:** Download and extract **only** the small engine ZIP (`~2-6 MiB`). Downloading the refreshed database ZIPs is optional (Part 1 adds 6,046 updated club kits and 558 club reputation fixes for new saves).
3. **Playing on the original 2005/06 database:** Skip the database ZIPs completely; the engine, HD 2D++ (`F9`), and Pixel 2.5D v2.3 (`F10`) work cleanly on the stock FM 2006 database.
4. **Build `fm2006_2024.exe` locally (one-time step):** Double-click **`create_fm2006_2024_exe.exe`** once (included inside every engine ZIP, or standalone in `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`. Always launch the mod via **`fm2006_2024.exe`**. Full patcher source code is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.7.5.2_Full_CC0.zip` *(Latest Stable Full Engine + Pixel 2.5D v2.3, CC0 1.0)* | `4.97 MiB` | `9837A3A7BBDF7CF24288AE74C3A3A5549DFF9708EDF6F9798C09879C0CECC559` |
| `FM2006_v0.5.2_Base_CC0.zip` *(Stable Base Engine, `pixel25d=0`, CC0 1.0)* | `1.96 MiB` | `A6D970BFDD72329AF68CB29C2FB5D9578AAB9463923B61379CD48AE4AF70403C` |
| `FM2006_MultiEra_era-0.2.5.2_CC0.zip` *(Multi-Era Beta Engine + Pixel 2.5D v2.3, CC0 1.0)* | `5.85 MiB` | `D2996EA1A4935050BF01C4DA51D775A274FB35C688D108CE0A71E7A32FEA63C8` |
| `FM2006_DB_2024_25_Part1_Core_v0.7.5.2.zip` *(Optional `2024/25` DB Part 1/3: core, history, lnc; on `v0.7.5.2`)* | `47.48 MiB` | `5BF9E7ECA3B2DE6B5979CF63E5458F0D73EE03984DD6DB96C176623A287873A0` |
| `FM2006_DB_2024_25_Part2_LangDB_v0.7.5.2.zip` *(Optional `2024/25` DB Part 2/3: `lang_db.dat`; on `v0.7.5.2`)* | `31.07 MiB` | `03047B9EAD20273C0F81C89D4E34CCC1C96819913072FEEA222D0460D51D9773` |
| `FM2006_DB_2024_25_Part3_PeopleDB_v0.7.5.2.zip` *(Optional `2024/25` DB Part 3/3: `people_db.dat`; on `v0.7.5.2`)* | `47.45 MiB` | `E7CDD06BCCC722ECDBDE92E861819D50DDCDBF5AA20630B9B7D521AD35CEA4CF` |
| `FM2006_MultiEra_DB_2005_06_Part1_Core_era-0.2.5.2.zip` *(Optional `2005/06` DB Part 1/2; on `era-0.2.5.2`)* | `31.43 MiB` | `CA96D6F4665BA74539B7AEC22D75B26BD2081DA9B6C0C2B59A6FEDC3776BF26E` |
| `FM2006_MultiEra_DB_2005_06_Part2_People_era-0.2.5.2.zip` *(Optional `2005/06` DB Part 2/2; on `era-0.2.5.2`)* | `18.38 MiB` | `2D791D56B434976287B4CF1FE72669A4EA694EFD661CC8991AE1C3C1677646E0` |
| `FM2006_MultiEra_DB_2008_09_Part1_Core_era-0.2.5.2.zip` *(Optional `2008/09` DB Part 1/2; on `era-0.2.5.2`)* | `35.67 MiB` | `27D6214E50FA898C81A98D3711943B798960D145D517E1149B5FB1D26541A74E` |
| `FM2006_MultiEra_DB_2008_09_Part2_People_era-0.2.5.2.zip` *(Optional `2008/09` DB Part 2/2; on `era-0.2.5.2`)* | `19.64 MiB` | `69E5CD175CB3510AA9B0513E00946E763F53C99F1BC2857FCCE6CF20C1488755` |
| `FM2006_MultiEra_DB_2026_27_Part1_Server_PlHist_era-0.2.5.2.zip` *(Optional `2026/27` DB Part 1/3; on `era-0.2.5.2`)* | `45.36 MiB` | `0B30772C11CED33A691193E479B35C668640237D31EAA12EEF1D9BD2B0052BEE` |
| `FM2006_MultiEra_DB_2026_27_Part2_Client_Lang_era-0.2.5.2.zip` *(Optional `2026/27` DB Part 2/3; on `era-0.2.5.2`)* | `39.75 MiB` | `7AEDB0DF1436B9756A643242E339D14FA3BE627B9B541F6281489179957E55EF` |
| `FM2006_MultiEra_DB_2026_27_Part3_People_era-0.2.5.2.zip` *(Optional `2026/27` DB Part 3/3; on `era-0.2.5.2`)* | `36.79 MiB` | `5EEB955DA45B63C9CBBFF4DE40EAB593C88FE970556F676CDD00FA6714CB9B70` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone clean-room patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `pixel25d_showcase_v23.mp4` *(30s 1080p Pixel 2.5D v2.3 demo on `v0.7.5.2`)* | `28.89 MiB` | `8C45BC9FA284038C984DCBC9C6E874923930C0A7FDDA0547A940DB50A06A456B` |
| `create_fm2006_2024_exe.exe` *(inside all engine ZIPs)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside `v0.7.5.2` & `v0.5.2`, 232/232 + 4/4 tests PASS)* | `3,829,760 B` | `991258FD65DD020C8B839D2EFFC66DFC0FF1BA344C9CC16D3D61E2605F39FA88` |
| `fm2006_speedup.dll` *(inside `era-0.2.5.2` Multi-Era Beta, 254/254 + 4/4 tests PASS)* | `3,977,216 B` | `6BDD1AB2928F3D2E90650CCD55CF34ED12086F9D812DD8875D75DD2986184D9D` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(Pixel 2.5D v2.3, inside `v0.7.5.2` & `era-0.2.5.2`)* | `1,230,848 B` | `873B7C0D19EC26910728B6D5DD280A14A13DC3F2B813426E21CFAF2E87BF89B6` |

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes -> generated `fm2006_2024.exe` SHA-256 `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`).

---

## Showcase & Screenshots

### Pixel 2.5D v2.3 Broadcast Match Viewer (`F10`) & Clickable Boardroom
<p align="center">
<img src="docs/screenshots/v23/scene1_retro_day.png" alt="Pixel 2.5D v2.3 - Retro 2005/06 Daylight Silhouettes, Painted Boards and Glossy Scoreboard" width="49%">
<img src="docs/screenshots/v23/scene2_floodlights_rain.png" alt="Pixel 2.5D v2.3 - Modern 2024/25 Evening 4-Mast Floodlight Shadows, LED Boards and Rain" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v23/scene3_goal.png" alt="Pixel 2.5D v2.3 - Free Kick Jumping Wall, Dynamic Zoom and Goal Net Bulging Physics" width="49%">
<img src="docs/screenshots/v23/scene4_winter.png" alt="Pixel 2.5D v2.3 - Winter Snow, Orange Ball and Worn Goalmouth" width="49%">
</p>
<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/1_goals_on_the_byline.png" alt="Pixel 2.5D - Goals Right on the Byline" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/2_evening_52000_flags_banners.png" alt="Pixel 2.5D - Evening 52,000+ Crowd Stands with Club Flags and Banners" width="49%">
</p>
<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/3_celebration_and_card.png" alt="Pixel 2.5D - Live Goal Celebrations and Referee Cards" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/4_rain_splashes.png" alt="Pixel 2.5D - Dynamic Rain Splashes and Weather Pitch" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/pixel25d_var_offside.png" alt="Pixel 2.5D Live VAR Offside Lines and Goal Check" width="49%">
<img src="docs/screenshots/v056/pixel25d_heatmap.png" alt="Pixel 2.5D Live MatchAnalytics GPU Heatmap" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/chairman_clubinfo.png" alt="Club Information - Native Clickable Chairman Row" width="49%">
<img src="docs/screenshots/v056/chairman_profile.png" alt="Chairman Native Profile Opened via Mouse Click" width="49%">
</p>

### Native Modern Wide v3.2 UI & Opt-In Career Ecosystem
<p align="center">
<img src="docs/screenshots/v055/main_menu_1920x1080.png" alt="Redesigned Main Menu with 1-Click Career Mode and Opt-In Ecosystem Modules" width="49%">
<img src="docs/screenshots/v055/match_analytics.png" alt="Upgraded Direct2D MatchAnalytics Sidebar and Pitch Overlays" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/home_sidebar_1920x1080.png" alt="Native Section-List Left Sidebar Integration in Modern Wide v3.2" width="49%">
<img src="docs/screenshots/v055/dof_overview_1920x1080.png" alt="Director of Football 2.0 Hub - Board, Head Coach DNA, and Recruitment" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/campus_1920x1080.png" alt="Club Campus 2.0 - Architectural CAD Masterplan Blueprint on Native FM 2006 Facilities" width="49%">
<img src="docs/screenshots/v055/owner_overview_1920x1080.png" alt="Club Owner 2.0 - Shares, Club Valuation, Board Control, and Takeover Market" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/owner_finances_1920x1080.png" alt="Owner Financial Cockpit - Live P&L, PSR Compliance, Loans, and Dividends" width="49%">
<img src="docs/screenshots/v055/personal_1920x1080.png" alt="Personal Life 2.0 - Market Salary, Comfort Tiers, Family, and Academy Son" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/merchandise_1920x1080.png" alt="Merch Studio 2.0 - 6 Product Lines, Real Star Player, Rivals, and Club Nicknames" width="49%">
<img src="docs/screenshots/v055/sponsors_1920x1080.png" alt="Sponsors 2.0 - Native SPONSOR Negotiations and Stadium Naming Lock" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/training_1920x1080.png" alt="Training Studio - 9 Live Sliders Writing Directly to Native TRAINING_MGR and Coach Stars" width="49%">
<img src="docs/screenshots/v055/medical_1920x1080.png" alt="Medical Center - 8-Zone Anatomical Injury Map and Squad Overload Radar" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/scouting_1920x1080.png" alt="Scouting Center 2.0 - Interactive World Reach Map, Sub-1ms 35k Search, and 8-Column Fog-of-War Sorting" width="75%">
</p>

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match, `v0.7.5.2` Full)* | Toggle **Pixel 2.5D v2.3** Broadcast Match Viewer (`C` = cycle camera, `V` = live/classic zoom, `F12` = pixel scale, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden by default in neutral AI-vs-AI matches) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.5.2` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

---

## Classic Match, VAR v2 & HD 2D++ Stadium Screenshots

<p align="center">
<img src="docs/screenshots/v0413/v0413_04_ucl_homegrown.png" alt="Live UEFA Champions League Registration - Homegrown Counters" width="49%">
<img src="docs/screenshots/v0413/v0413_05_postmatch_report.png" alt="1600x960 Broadcast Post-Match Analytics PNG Export" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/var_v2/var_v2_extended_check.png" alt="VAR v2 Extended Check" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_2_british_cathedral.png" alt="HD 2D++ British Cathedral Stadium" width="49%">
</p>
<p align="center">
<img src="screenshots/01_manager_home.png" alt="Manager home" width="49%">
<img src="screenshots/04_player_profile_haaland.png" alt="Player profile" width="49%">
</p>

**Optional Graphics Pack (~17.9 GB):** [FEX.NET folder](https://fex.net/uk/s/dde1cs5) | [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) | [INSTALL_EN.md](INSTALL_EN.md) | [CHANGELOG_EN.md](CHANGELOG_EN.md).

## License & Public Domain Dedication
All original engine hooks, C++ modules in [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/), and [`src/patcher/`](src/patcher/), Python tooling, skin XML customizations, and event catalogs created for this project are dedicated to the **Public Domain under CC0 1.0 Universal** (where applicable). Third-party vendored components (`zlib-ng`, `mimalloc`) keep their permissive upstream licenses (`THIRD_PARTY_NOTICES.txt`). Football Manager 2006 is copyright Sports Interactive / SEGA; you must own a legitimate copy of FM 2006 (`6.0.2f72973`).
