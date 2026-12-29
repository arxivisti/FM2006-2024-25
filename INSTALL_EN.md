# Installation - FM 2006 (2024/25) `v0.6.3` (Full) & `v0.4.5` (Base)

Back to [README.md](README.md) | Русский: [INSTALL_RU.md](INSTALL_RU.md) | Third-Party Notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Requirements & Backup

1. Make sure you have a legitimate **Football Manager 2006 `6.0.2f72973`** installation (`fm.exe` = `15,904,768` bytes).
2. Close Football Manager 2006 completely.
3. Back up your FM 2006 game folder and your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Choose Your Release Track

| Track | Best For | Part 1 Archive (includes full skin + CC0 patcher + updated `server_db.dat`) | Shared DB Parts |
|---|---|---|---|
| **[`v0.6.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.3)** *(Latest - Full)* | Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), Freeze-Free Huge-DB Speedup, 2024/25 World DB, UEFA Access List & National Stadiums fixes, Modern Wide UI, opt-in Career Ecosystem | `FM2006_v0.6.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(unchanged from v0.6.2)* |
| **[`v0.4.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.5)** *(Stable - Base)* | Classic Manager experience with Freeze-Free Huge-DB Speedup, 2024/25 World DB, HD 2D++ (`F9`), modern tournaments, UEFA Access List & National Stadiums fixes | `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(unchanged from v0.4.4)* |

## 3. Clean 3-Step Installation (No Copyrighted `.exe` Distributed)

1. **Extract the archives** into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted:
   - Part 1 for your chosen track (`v0.6.3` Full or `v0.4.5` Base)
   - `FM2006_v0.4.5_v0.6.3_Part2_LangDB_2425.zip` *(unchanged from `v0.6.2` / `v0.4.4`)*
   - `FM2006_v0.4.5_v0.6.3_Part3_PeopleDB_2425.zip` *(unchanged from `v0.6.2` / `v0.4.4`)*
   - *(Upgrading from `v0.6.2` or `v0.4.4`? Both Part 2 and Part 3 are byte-for-byte identical, so you **only need Part 1**!)*
2. **Generate `fm2006_2024.exe` once:** Double-click **`create_fm2006_2024_exe.exe`** in your game folder.
   - It verifies your own `fm.exe` (`6.0.2f72973`) and writes **`fm2006_2024.exe`** (`LARGE_ADDRESS_AWARE` + 2024/25 hooks + `fm2006_speedup.dll` loader) next to it.
   - Your original `fm.exe` is **never modified or overwritten**.
   - Full open-source CC0 1.0 C++ source is in [`src/patcher/`](src/patcher/).
3. **Launch the mod via `fm2006_2024.exe`**.
   - Launching vanilla `fm.exe` starts unmodded FM 2006 and does **not** load `fm2006_speedup.dll`.
   - Existing saves remain 100% compatible with the updated `fm2006_speedup.dll` (the fixed 55-nation UEFA Coefficient Table & Access List refreshes automatically on load!). The updated national team stadiums in `server_db.dat` take effect on a New Game.

## 4. SHA-256 Checksums

| File | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.6.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `27.91 MiB` | `C11262420E29373D9B71AE996C90F6C2EA67AE92C73109B773BC089109433B3A` |
| `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | `25.34 MiB` | `96406BE7861D215A8ED9A8BF3001F61BFF90A6EC3708D129DD1085CB02B12DC8` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.5_v0.6.3_Part2_LangDB_2425.zip` *(shared, unchanged)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.5_v0.6.3_Part3_PeopleDB_2425.zip` *(shared, unchanged)* | `48.09 MiB` | `336AAED99D7EE54CDF8641A456E8C9139F0F66D6C3181ED375E31E2939B67F27` |
| `create_fm2006_2024_exe.exe` | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` | `3,649,024 B` | `413FB8A4B7440EFBA14A5A8CCBA76D61ED0DF770278E5F6DBDEE707292A76DBE` |
| `data/db/server_db.dat` *(UPDATED national stadiums)* | `45,550,718 B` | `B38457D94AA58683ABBD5D4D8AEA81724EA8CDB42DFFE03D8E3E53C35089A26B` |
| `data/db/people_db.dat` *(unchanged)* | `200,715,101 B` | `40880F24C0A8B21BE6E55E9E7BF7373F8C89B20C9EB5BF720A810AA17ADCFD58` |
| Generated `fm2006_2024.exe` *(from reference `fm.exe`)* | `15,904,768 B` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

To verify a file in PowerShell: `Get-FileHash <filename>`.

## 5. Default Opt-In Settings (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (choose `Manager` / `Director of Football` / `Club Owner` in the Main Menu before starting a New Game in `v0.6.3`).
- **Optional Ecosystem modules (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** all `Enabled=0` by default.
- **`[Speedup]`:** `throttle_ui_on_continue=0` (OFF by default to prevent UI micro-stutters), all Module 45A+45B I/O & cache optimizations `=1`, `include_russia_in_europe=0` by default (set to `1` to include Russian clubs in UEFA competitions).
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.6.3`):** `pixel25d=1` (`0` in `v0.4.5` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`, `redirect_si_updates=1`, `filter_pre2024_fixtures=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
