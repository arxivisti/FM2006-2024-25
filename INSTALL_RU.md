# Установка — FM 2006 (2024/25) `v0.3.0-beta.3`

Назад к [README_RU.md](README_RU.md) · English: [INSTALL_EN.md](INSTALL_EN.md) · Лицензии: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Сделайте бэкап игры и сохранений

1. Полностью закройте Football Manager 2006.
2. Сохраните копию папки игры FM 2006 `6.0.2f72973` (рядом с `fm.exe`).
3. Сохраните папку сейвов (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Установка Plug-and-Play (`v0.3.0-beta.3` — только HD 2D++)

1. Распакуйте **`FM2006_2024_25_v0.3.0-beta.3.zip`** прямо в папку FM 2006 `6.0.2f72973` (рядом с `fm.exe`) с заменой файлов. **Отдельный Core и ручная правка `.ini` не требуются!**
   - *(Примечание: в `v0.3.0-beta.3` 3D-режим полностью отключён и не компилируется — оставлен только **HD 2D++ (`F9`)**. При обновлении поверх прошлых бет старые файлы `fm2006_3d_viewer*.exe` можно удалить.)*
2. Запустите **`fm2006_2024.exe`** и начните **Новую игру**.

## 3. Контрольные суммы SHA-256 (`v0.3.0-beta.3`)

| Файл | Размер | SHA-256 |
|---|---:|---|
| `fm2006_speedup.dll` *(только HD 2D++, без 3D)* | `1,779,200` Б | `E64DD2DA4F621129A7EC46C9E09B5E6A060157F5E6E4C8646A15F488E213F420` |
| `fm2006_speedup.ini` | `9,189` Б | `144AB65B0460659CC0738C2A8FD025A87EFD2832BBD3D5C6B9652E89C37E2224` |
| `fm2006_2024.exe` | `15,904,768` Б | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

## 4. Ключевые настройки (`fm2006_speedup.ini`)

- **`[HD2D]` (HD 2D++, `F9`):** `hd2d_enabled=1`, `hd2d_fps=60` (`60`/`120`/`144`/`0` VSync), `surroundings_mode=2`, `hd2d_real_stadiums=1` (30 знаковых + 50 региональных арен).
- **`[InactiveLeagueSim]` («Живой мир»):** `InactiveLeagueSim=1`, `InactiveLeagueScope=1` (`1` = Европа/УЕФА, `2` = весь мир), `InactiveCupSim=1`, `InactiveLeagueCupSim=1`, `InactiveSuperCupSim=1`, `InactiveLivingWorld=1`. Отключение: `InactiveLeagueSim=0` или `FM2006_NO_INACTIVE_SIM=1`.
- **`[ModernFormats]`:** `SuspendRussianClubsUEFA=1` (`1` = отстранение клубов РФ в УЕФА, 54 активные ассоциации; `0` — вернуть по коэффициенту). Все 6 геополитических разведений УЕФА (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`) действуют всегда.
- **`[CompAudit]`:** `keep_nt_staff=1` сохраняет кликабельный персонал всех ~230 национальных сборных.
