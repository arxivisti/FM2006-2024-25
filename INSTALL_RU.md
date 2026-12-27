# Установка — FM 2006 (2024/25) `v0.5.7` и `v0.4.1.8`

Назад к [README_RU.md](README_RU.md) · English: [INSTALL_EN.md](INSTALL_EN.md) · Лицензии: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Сделайте бэкап игры и сохранений

1. Полностью закройте Football Manager 2006.
2. Сохраните копию папки игры FM 2006 `6.0.2f72973` (рядом с `fm.exe`).
3. Сохраните папку сейвов (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Выберите версию

| Версия | Кому подойдёт | Полная сборка | Патч |
|---|---|---|---|
| **[`v0.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.7)** (Full Ecosystem) | Новый интерфейс и опциональные режимы клуба и карьеры | [`FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.5.7/FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip) | [`FM2006_v0.5.7_Update_Patch.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.5.7/FM2006_v0.5.7_Update_Patch.zip) |
| **[`v0.4.1.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.8)** (Base) | Классический режим менеджера | [`FM2006_2024-25_v0.4.1.8_HD2D_Base.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.4.1.8/FM2006_2024-25_v0.4.1.8_HD2D_Base.zip) | [`FM2006_v0.4.1.8_Update_Patch.zip`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.4.1.8/FM2006_v0.4.1.8_Update_Patch.zip) |

> `v0.5.8` и `v0.4.1.9` — предварительные версии (Pre-release) с известным крашем. Для игры используйте стабильные `v0.5.7` или `v0.4.1.8`.

### Установка с нуля (полная сборка)

1. Распакуйте полную сборку прямо в папку FM 2006 `6.0.2f72973` (рядом с `fm.exe`) с заменой файлов.
2. Если раньше стояла другая версия мода, один раз удалите кеш скина: `Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat`.
3. Запустите **`fm2006_2024.exe`** и начните **Новую игру**. В `v0.5.7` режим карьеры и модули Ecosystem выбираются в главном меню **до** начала новой игры; по умолчанию они выключены.

### Обновление патчем

- **До `v0.5.7`:** с `v0.5.6` или `v0.5.5`.
- **До `v0.4.1.8`:** с `v0.4.1.7` или `v0.4.1.6`.
- С любой другой версии ставьте полную сборку.

1. Распакуйте патч в папку игры с заменой файлов.
2. При обновлении с `v0.5.5` или `v0.4.1.6` один раз удалите кеш скина (путь выше), чтобы появилась строка председателя.
3. Запустите **`fm2006_2024.exe`**. Фиксы движка работают и в старых сейвах, правки базы — только в новой игре.

## 3. Контрольные суммы SHA-256

| Архив | Размер | SHA-256 |
|---|---:|---|
| `FM2006_2024-25_v0.5.7_Ecosystem_ModernWide_Pixel25D.zip` | `141.66 МБ` | `7594CE5F6948A540037CCEA0FED2BA3AA34E0596D37BAD3CCFC169C09264829B` |
| `FM2006_v0.5.7_Update_Patch.zip` | `16.27 МБ` | `55B3250FC83EC6178E6EB728A32BC4EBF882E6188DC5461024A1FE08A844121C` |
| `FM2006_2024-25_v0.4.1.8_HD2D_Base.zip` | `141.56 МБ` | `68E7B89CBADFD8D997F97889AE7E2A0A02D88B984F0FDE5962646EA21E715CE3` |
| `FM2006_v0.4.1.8_Update_Patch.zip` | `16.17 МБ` | `2785B09B5098EF24EB107E696036296D8D39E58465815158B606259FB7A6086F` |

Проверить архив в PowerShell: `Get-FileHash имя_архива.zip`.

## 4. Ключевые настройки (`fm2006_speedup.ini`)

- **`[HD2D]` (HD 2D++, `F9`):** `hd2d_enabled=1`, `hd2d_fps=60` (`60`/`120`/`144`/`0` VSync), `surroundings_mode=2`, `hd2d_real_stadiums=1` (30 знаковых + 50 региональных арен).
- **`[InactiveLeagueSim]` («Живой мир»):** `InactiveLeagueSim=1`, `InactiveLeagueScope=1` (`1` = Европа/УЕФА, `2` = весь мир), `InactiveCupSim=1`, `InactiveLeagueCupSim=1`, `InactiveSuperCupSim=1`, `InactiveLivingWorld=1`. Отключение: `InactiveLeagueSim=0` или `FM2006_NO_INACTIVE_SIM=1`.
- **`[ModernFormats]`:** `SuspendRussianClubsUEFA=1` (`1` = отстранение клубов РФ в УЕФА, 54 активные ассоциации; `0` — вернуть по коэффициенту). Все 6 геополитических разведений УЕФА (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`) действуют всегда.
- **`[CompAudit]`:** `keep_nt_staff=1` сохраняет кликабельный персонал всех ~230 национальных сборных.
- **`[Match3D]` (Pixel 2.5D, `F10`):** `pixel25d=1` (`0` — выключить).
- **`[BalanceHooks]`:** `ukr_rus_filter=1` — без товарищеских матчей RUS–UKR.
- **`[CareerMode]` (Ecosystem, `v0.5.7`):** `Mode=manager` (`manager` / `dof` / `owner`). Модули `[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]` и `[ScoutingCenter]` по умолчанию `Enabled=0`.
