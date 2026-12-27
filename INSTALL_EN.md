# Installation — FM 2006 (2024/25) `v0.5.7` & `v0.4.1.8`

Back to [README.md](README.md) · Русский: [INSTALL_RU.md](INSTALL_RU.md) · Third-Party Notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Back up your game folder & saves

1. Close Football Manager 2006 completely.
2. Back up your FM 2006 `6.0.2f72973` game folder (where `fm.exe` is located).
3. Back up your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Choose your version

| Version | Best for | Full build | Update patch |
|---|---|---|---|
| **[`v0.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.7)** (Full Ecosystem) | New UI and optional Club & Career modes | [`FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.5.7/FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip) | [`FM2006_v0.5.7_Update_Patch.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.5.7/FM2006_v0.5.7_Update_Patch.zip) |
| **[`v0.4.1.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.8)** (Base) | Classic Manager experience | [`FM2006_2024-25_v0.4.1.8_HD2D_Base.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.4.1.8/FM2006_2024-25_v0.4.1.8_HD2D_Base.zip) | [`FM2006_v0.4.1.8_Update_Patch.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.4.1.8/FM2006_v0.4.1.8_Update_Patch.zip) |

> `v0.5.8` and `v0.4.1.9` are pre-releases with a known crash. To play, use the stable `v0.5.7` or `v0.4.1.8`.

### Fresh install (full build)

1. Extract the full build directly into your FM 2006 `6.0.2f72973` folder (next to `fm.exe`), replacing existing files.
2. If another version of the mod was installed before, delete the skin cache once: `Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat`.
3. Launch **`fm2006_2024.exe`** and start a **New Game**. In `v0.5.7`, the Career Mode and Ecosystem modules are chosen in the Main Menu **before** starting a New Game; they are off by default.

### Updating with a patch

- **To `v0.5.7`:** from `v0.5.6` or `v0.5.5`.
- **To `v0.4.1.8`:** from `v0.4.1.7` or `v0.4.1.6`.
- From any other version, use the full build.

1. Extract the patch into your game folder, replacing existing files.
2. When updating from `v0.5.5` or `v0.4.1.6`, delete the skin cache once (path above) so the Chairman row appears.
3. Launch **`fm2006_2024.exe`**. Engine fixes also work in existing saves; database changes apply only in a New Game.

## 3. SHA-256 Checksums

| Archive | Size | SHA-256 |
|---|---:|---|
| `FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip` | `141.66 MB` | `7594CE5F6948A540037CCEA0FED2BA3AA34E0596D37BAD3CCFC169C09264829B` |
| `FM2006_v0.5.7_Update_Patch.zip` | `16.27 MB` | `55B3250FC83EC6178E6EB728A32BC4EBF882E6188DC5461024A1FE08A844121C` |
| `FM2006_2024-25_v0.4.1.8_HD2D_Base.zip` | `141.56 MB` | `68E7B89CBADFD8D997F97889AE7E2A0A02D88B984F0FDE5962646EA21E715CE3` |
| `FM2006_v0.4.1.8_Update_Patch.zip` | `16.17 MB` | `2785B09B5098EF24EB107E696036296D8D39E58465815158B606259FB7A6086F` |

To check an archive in PowerShell: `Get-FileHash archive_name.zip`.

## 4. Key Configuration (`fm2006_speedup.ini`)

- **`[HD2D]` (HD 2D++ Broadcast Renderer, `F9`):** `hd2d_enabled=1`, `hd2d_fps=60` (`60`/`120`/`144`/`0` VSync), `surroundings_mode=2`, `hd2d_real_stadiums=1` (30 iconic + 50 regional variations).
- **`[InactiveLeagueSim]` (Living World):** `InactiveLeagueSim=1`, `InactiveLeagueScope=1` (`1`=UEFA, `2`=World), `InactiveCupSim=1`, `InactiveLeagueCupSim=1`, `InactiveSuperCupSim=1`, `InactiveLivingWorld=1`. Kill-switch: `InactiveLeagueSim=0` or env `FM2006_NO_INACTIVE_SIM=1`.
- **`[ModernFormats]`:** `SuspendRussianClubsUEFA=1` (`1` = 2024/25 UEFA suspension, 54 active associations; `0` = include Russia by coefficient). All 6 UEFA geopolitical draw exclusions (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`) are always enforced.
- **`[CompAudit]`:** `keep_nt_staff=1` keeps active national team staff clickable across all ~230 nations.
- **`[Match3D]` (Pixel 2.5D, `F10`):** `pixel25d=1` (`0` = off).
- **`[BalanceHooks]`:** `ukr_rus_filter=1` prevents RUS–UKR friendlies.
- **`[CareerMode]` (Ecosystem, `v0.5.7`):** `Mode=manager` (`manager` / `dof` / `owner`). The `[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]` and `[ScoutingCenter]` modules default to `Enabled=0`.
