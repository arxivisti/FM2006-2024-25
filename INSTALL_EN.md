# Installation — FM 2006 (2024/25) `v0.3.0-beta.3`

Back to [README.md](README.md) · Русский: [INSTALL_RU.md](INSTALL_RU.md) · Third-Party Notices: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Back up your game folder & saves

1. Close Football Manager 2006 completely.
2. Back up your FM 2006 `6.0.2f72973` game folder (where `fm.exe` is located).
3. Back up your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Plug-and-Play Install (`v0.3.0-beta.3` — HD 2D++ Only)

1. Download and extract **`FM2006_2024_25_v0.3.0-beta.3.zip`** directly into your FM 2006 `6.0.2f72973` folder (next to `fm.exe`), replacing existing files. **No Base Core and no manual `.ini` edits required!**
   - *(Note: 3D Match Viewer is compiled out in `v0.3.0-beta.3` — only **HD 2D++ (`F9`)** is included. If upgrading over an older beta, you can safely remove legacy `fm2006_3d_viewer*.exe`.)*
2. Launch **`fm2006_2024.exe`** and start a **New Game**.

## 3. Core File SHA-256 Checksums (`v0.3.0-beta.3`)

| File | Size | SHA-256 |
|---|---:|---|
| `fm2006_speedup.dll` *(HD 2D++ only, NO 3D)* | `1,779,200` B | `E64DD2DA4F621129A7EC46C9E09B5E6A060157F5E6E4C8646A15F488E213F420` |
| `fm2006_speedup.ini` | `9,189` B | `144AB65B0460659CC0738C2A8FD025A87EFD2832BBD3D5C6B9652E89C37E2224` |
| `fm2006_2024.exe` | `15,904,768` B | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

## 4. Key Configuration (`fm2006_speedup.ini`)

- **`[HD2D]` (HD 2D++ Broadcast Renderer, `F9`):** `hd2d_enabled=1`, `hd2d_fps=60` (`60`/`120`/`144`/`0` VSync), `surroundings_mode=2`, `hd2d_real_stadiums=1` (30 iconic + 50 regional variations).
- **`[InactiveLeagueSim]` (Living World):** `InactiveLeagueSim=1`, `InactiveLeagueScope=1` (`1`=UEFA, `2`=World), `InactiveCupSim=1`, `InactiveLeagueCupSim=1`, `InactiveSuperCupSim=1`, `InactiveLivingWorld=1`. Kill-switch: `InactiveLeagueSim=0` or env `FM2006_NO_INACTIVE_SIM=1`.
- **`[ModernFormats]`:** `SuspendRussianClubsUEFA=1` (`1` = 2024/25 UEFA suspension, 54 active associations; `0` = include Russia by coefficient). All 6 UEFA geopolitical draw exclusions (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`) are always enforced.
- **`[CompAudit]`:** `keep_nt_staff=1` keeps active national team staff clickable across all ~230 nations.
