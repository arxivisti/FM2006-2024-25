# Installation - FM 2006 (2024/25) `v0.7.0` (Full) & `v0.4.5` (Base)

Back to [README.md](README.md) | Русский: [INSTALL_RU.md](INSTALL_RU.md) | Third-Party Notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Requirements & Backup

1. Make sure you have a legitimate **Football Manager 2006 `6.0.2f72973`** installation (`fm.exe` = `15,904,768` bytes).
2. Close Football Manager 2006 completely.
3. Back up your FM 2006 game folder and your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Choose Your Release Track

| Track | Best For | Part 1 Archive (includes full skin + CC0 patcher + `server_db.dat`) | Shared DB Parts |
|---|---|---|---|
| **[`v0.7.0`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.0)** *(Latest - Full)* | Pixel 2.5D v2.1 (`F10`), HD 2D++ (`F9`), Optional UEFA Nations League (Beta), ME Set-Piece Crash Fix, Freeze-Free Huge-DB Speedup, 2024/25 World DB, UEFA Access List & National Stadiums fixes, Modern Wide UI, opt-in Career Ecosystem | `FM2006_v0.7.0_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(unchanged from v0.6.2/v0.6.3)* |
| **[`v0.4.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.5)** *(Stable - Base)* | Clean classic Manager experience with ME Set-Piece Crash Fix, Freeze-Free Huge-DB Speedup, 2024/25 World DB, HD 2D++ (`F9`), modern tournaments, UEFA Access List & National Stadiums fixes | `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(unchanged from v0.4.4)* |

## 3. Clean 3-Step Installation (No Copyrighted `.exe` Distributed)

1. **Extract the archives** into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted:
   - Part 1 for your chosen track (`v0.7.0` Full or `v0.4.5` Base)
   - `FM2006_v0.4.5_v0.7.0_Part2_LangDB_2425.zip` *(unchanged from `v0.6.2` / `v0.6.3` / `v0.4.4`)*
   - `FM2006_v0.4.5_v0.7.0_Part3_PeopleDB_2425.zip` *(unchanged from `v0.6.2` / `v0.6.3` / `v0.4.4`)*
   - *(Upgrading from `v0.6.2`, `v0.6.3`, or `v0.4.4`? Both Part 2 and Part 3 are byte-for-byte identical, so you **only need Part 1**.)*
2. **Generate `fm2006_2024.exe` once:** Double-click **`create_fm2006_2024_exe.exe`** in your game folder.
   - It verifies your own `fm.exe` (`6.0.2f72973`) and writes **`fm2006_2024.exe`** (`LARGE_ADDRESS_AWARE` + 2024/25 hooks + `fm2006_speedup.dll` loader) next to it.
   - Your original `fm.exe` is **never modified or overwritten**.
   - Full open-source CC0 1.0 C++ source is in [`src/patcher/`](src/patcher/).
3. **Launch the mod via `fm2006_2024.exe`**.
   - Launching vanilla `fm.exe` starts unmodded FM 2006 and does **not** load `fm2006_speedup.dll`.
   - Existing saves remain 100% compatible with the updated `fm2006_speedup.dll` (the ME set-piece crash guard and UEFA Coefficients Access List fix apply automatically on load). Updated national team stadiums in `server_db.dat` and opt-in UEFA Nations League (`[NationsLeague] Enabled=1`) apply on a New Game.

## 4. SHA-256 Checksums

| File | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.7.0_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `27.99 MiB` | `BB606B3F0CB6C8AE9F0EA69CB7BAE4B8624AE76DCCE1D29167EC3D5205A82FC3` |
| `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | `25.37 MiB` | `9BB6650FEAF755C617AEFCE74151113984FDC128D6FC1058DE22CDFC3364988F` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.5_v0.7.0_Part2_LangDB_2425.zip` *(shared, unchanged)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.5_v0.7.0_Part3_PeopleDB_2425.zip` *(shared, unchanged)* | `48.09 MiB` | `336AAED99D7EE54CDF8641A456E8C9139F0F66D6C3181ED375E31E2939B67F27` |
| `create_fm2006_2024_exe.exe` | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` | `3,709,952 B` | `75106A8D5773E38E08043E0CD9D89FBE883D0FA04BE55EF7E0B162D87B8213F7` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(v2.1, `v0.7.0` Full)* | `1,086,976 B` | `D3A6E157060872C98F7946193E1509D4F6CF0C45B1C671F644E5BF6874BE0912` |
| `data/db/server_db.dat` | `45,550,718 B` | `B38457D94AA58683ABBD5D4D8AEA81724EA8CDB42DFFE03D8E3E53C35089A26B` |
| `data/db/people_db.dat` *(unchanged)* | `200,715,101 B` | `40880F24C0A8B21BE6E55E9E7BF7373F8C89B20C9EB5BF720A810AA17ADCFD58` |
| Generated `fm2006_2024.exe` *(from reference `fm.exe`)* | `15,904,768 B` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

To verify a file in PowerShell: `Get-FileHash <filename>`.

## 5. Default Opt-In Settings (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (choose `Manager` / `Director of Football` / `Club Owner` in the Main Menu before starting a New Game in `v0.7.0`).
- **Optional Ecosystem modules (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** all `Enabled=0` by default.
- **`[NationsLeague]`:** `Enabled=0` by default (set `Enabled=1` before starting a New Game to enable UEFA Nations League Beta).
- **`[Speedup]`:** `throttle_ui_on_continue=0`, all Module 45A+45B I/O & cache optimizations `=1`, `include_russia_in_europe=0` by default.
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.7.0`):** `pixel25d=1` (`0` in `v0.4.5` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`, `redirect_si_updates=1`, `filter_pre2024_fixtures=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
