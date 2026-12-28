# Установка - FM 2006 (2024/25) `v0.6.1` (Full) и `v0.4.3` (Base)

Назад к [README_RU.md](README_RU.md) | English: [INSTALL_EN.md](INSTALL_EN.md) | Лицензии: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Требования и бэкап

1. Требуется установленная **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = `15 904 768` Б).
2. Полностью закройте Football Manager 2006.
3. Сделайте копию папки игры и папки сохранений (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Выберите ветку релиза

| Ветка | Кому подойдёт | Архив Part 1 (полный скин + CC0-патчер) | Общие части БД |
|---|---|---|---|
| **[`v0.6.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.1)** *(Latest - Full)* | Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), ускорение Huge-DB, база мира 2024/25, Modern Wide UI и опциональная Экосистема | `FM2006_v0.6.1_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |
| **[`v0.4.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.3)** *(Stable - Base)* | Классический режим менеджера с ускорением Huge-DB, базой 2024/25, HD 2D++ (`F9`), современными турнирами и фиксами движка | `FM2006_v0.4.3_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |

## 3. Чистая установка в 3 шага (без распространения чужого `.exe`)

1. **Распакуйте все 3 архива** в папку FM 2006 (`6.0.2f72973`, рядом с `fm.exe`) с заменой файлов:
   - Part 1 выбранной ветки (`v0.6.1` Full или `v0.4.3` Base)
   - `FM2006_v0.4.3_v0.6.1_Part2_LangDB_2425.zip`
   - `FM2006_v0.4.3_v0.6.1_Part3_PeopleDB_2425.zip`
   - *(Если вы обновляетесь с `v0.6.0` или `v0.4.2`, Part 2 и Part 3 не менялись - достаточно распаковать только **Part 1**!)*
2. **Один раз создайте `fm2006_2024.exe`:** дважды кликните по **`create_fm2006_2024_exe.exe`** в папке игры.
   - Утилита проверит ваш `fm.exe` (`6.0.2f72973`) и локально создаст **`fm2006_2024.exe`** (4 ГБ RAM `LARGE_ADDRESS_AWARE` + старт в 2024 + загрузка `fm2006_speedup.dll`).
   - Исходный **`fm.exe` не изменяется и не перезаписывается**.
   - Открытый CC0 1.0 исходный код патчера: [`src/patcher/`](src/patcher/).
3. **Всегда запускайте мод через `fm2006_2024.exe`**.
   - Запуск обычного `fm.exe` открывает ванильную FM 2006 и **не загружает** `fm2006_speedup.dll`.
   - После обновления один раз удалите кеш скина (`Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat`), чтобы подхватился исправленный `player profile.xml`.
   - Существующие сейвы `v0.6.0` / `v0.4.2` полностью совместимы (включая автоматическое исправление обмена лиг Италии в 1-м сезоне при загрузке). Для базы Суперлиги Молдовы (Шериф) потребуется Новая игра.

## 4. Контрольные суммы SHA-256

| Файл | Размер | SHA-256 |
|---|---|---|
| `FM2006_v0.6.1_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `27.89 MiB` | `0540602B9FC862EEEDBCFC5C8B93A2AFE19540FC85B29B0B713C8F113A1CA6C7` |
| `FM2006_v0.4.3_Part1_Engine_ServerClientDB_Base.zip` | `25.33 MiB` | `7220161EDF13909C155ECD432C107119D412516A7B7EA58913800792D93C3E79` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(отдельный патчер)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.3_v0.6.1_Part2_LangDB_2425.zip` *(общая)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.3_v0.6.1_Part3_PeopleDB_2425.zip` *(общая)* | `47.45 MiB` | `0D9130BF5F7B2876A0E6832C01373EEF7B0CA956669B303F25E9ABA0859551B5` |
| `create_fm2006_2024_exe.exe` | `87 552 Б` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` | `3 616 256 Б` | `52C3C52039AD5991CD6FB78A7AC034050BB02287A29629DB1350608B29F94E44` |
| `data/db/server_db.dat` | `45 550 718 Б` | `30E6EF5FD1E5756E62B24B6B728DAF5962234B02052460C0B1A6DBE8169A0BFF` |
| Созданный `fm2006_2024.exe` *(из эталонного `fm.exe`)* | `15 904 768 Б` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

Проверка в PowerShell: `Get-FileHash <имя_файла>`.

## 5. Настройки по умолчанию (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (в `v0.6.1` режим карьеры и модули Экосистемы выбираются в Главном меню до старта Новой игры).
- **Опциональные модули Экосистемы (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** все `Enabled=0` по умолчанию.
- **`[Speedup]`:** все ускорения огромных баз Module 45A+45B `=1`; `include_russia_in_europe=0` по умолчанию (выставьте `1`, чтобы вернуть российские клубы в еврокубки).
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.6.1`):** `pixel25d=1` (`0` в `v0.4.3` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`, `redirect_si_updates=1`, `filter_pre2024_fixtures=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
