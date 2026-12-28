# Installation - FM 2006 (2024/25) `v0.6.1` (Full) & `v0.4.3` (Base)

Back to [README.md](README.md) | Русский: [INSTALL_RU.md](INSTALL_RU.md) | Third-Party Notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Requirements & Backup

1. Make sure you have a legitimate **Football Manager 2006 `6.0.2f72973`** installation (`fm.exe` = `15,904,768` bytes).
2. Close Football Manager 2006 completely.
3. Back up your FM 2006 game folder and your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Choose Your Release Track

| Track | Best For | Part 1 Archive (includes full skin + CC0 patcher) | Shared DB Parts |
|---|---|---|---|
| **[`v0.6.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.1)** *(Latest - Full)* | Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), Huge-DB Speedup, 2024/25 World DB, Modern Wide UI, opt-in Career Ecosystem | `FM2006_v0.6.1_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |
| **[`v0.4.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.3)** *(Stable - Base)* | Classic Manager experience with Huge-DB Speedup, 2024/25 World DB, HD 2D++ (`F9`), modern tournaments & engine fixes | `FM2006_v0.4.3_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |

## 3. Clean 3-Step Installation (No Copyrighted `.exe` Distributed)

1. **Extract all 3 archives** into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted:
   - Part 1 for your chosen track (`v0.6.1` Full or `v0.4.3` Base)
   - `FM2006_v0.4.3_v0.6.1_Part2_LangDB_2425.zip`
   - `FM2006_v0.4.3_v0.6.1_Part3_PeopleDB_2425.zip`
   - *(Upgrading from `v0.6.0` or `v0.4.2`? Part 2 and Part 3 are byte-for-byte unchanged, so you only need Part 1!)*
2. **Generate `fm2006_2024.exe` once:** Double-click **`create_fm2006_2024_exe.exe`** in your game folder.
   - It verifies your own `fm.exe` (`6.0.2f72973`) and writes **`fm2006_2024.exe`** (`LARGE_ADDRESS_AWARE` + 2024/25 hooks + `fm2006_speedup.dll` loader) next to it.
   - Your original `fm.exe` is **never modified or overwritten**.
   - Full open-source CC0 1.0 C++ source is in [`src/patcher/`](src/patcher/).
3. **Launch the mod via `fm2006_2024.exe`**.
   - Launching vanilla `fm.exe` starts unmodded FM 2006 and does **not** load `fm2006_speedup.dll`.
   - If you previously installed an older version of the mod, clear the skin cache once (`Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat`) so the updated `player profile.xml` loads cleanly.
   - Existing `v0.6.0` / `v0.4.2` saves remain compatible (including automatic Season 1 Italy promotion/relegation healing on save load). For the Moldova Super Liga DB fix (Sheriff Tiraspol), start a New Game.

## 4. SHA-256 Checksums

| File | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.6.1_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `27.89 MiB` | `0540602B9FC862EEEDBCFC5C8B93A2AFE19540FC85B29B0B713C8F113A1CA6C7` |
| `FM2006_v0.4.3_Part1_Engine_ServerClientDB_Base.zip` | `25.33 MiB` | `7220161EDF13909C155ECD432C107119D412516A7B7EA58913800792D93C3E79` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.3_v0.6.1_Part2_LangDB_2425.zip` *(shared)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.3_v0.6.1_Part3_PeopleDB_2425.zip` *(shared)* | `47.45 MiB` | `0D9130BF5F7B2876A0E6832C01373EEF7B0CA956669B303F25E9ABA0859551B5` |
| `create_fm2006_2024_exe.exe` | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` | `3,616,256 B` | `52C3C52039AD5991CD6FB78A7AC034050BB02287A29629DB1350608B29F94E44` |
| `data/db/server_db.dat` | `45,550,718 B` | `30E6EF5FD1E5756E62B24B6B728DAF5962234B02052460C0B1A6DBE8169A0BFF` |
| Generated `fm2006_2024.exe` *(from reference `fm.exe`)* | `15,904,768 B` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

To verify a file in PowerShell: `Get-FileHash <filename>`.

## 5. Default Opt-In Settings (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (choose `Manager` / `Director of Football` / `Club Owner` in the Main Menu before starting a New Game in `v0.6.1`).
- **Optional Ecosystem modules (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** all `Enabled=0` by default.
- **`[Speedup]`:** all Module 45A+45B Huge-DB & Save/Load optimizations `=1`; `include_russia_in_europe=0` by default (set to `1` to include Russian clubs in UEFA competitions).
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.6.1`):** `pixel25d=1` (`0` in `v0.4.3` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`, `redirect_si_updates=1`, `filter_pre2024_fixtures=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
