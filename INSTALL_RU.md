# Установка - FM 2006 (2024/25) `v0.6.3` (Full) и `v0.4.5` (Base)

Назад к [README_RU.md](README_RU.md) | English: [INSTALL_EN.md](INSTALL_EN.md) | Лицензии: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Требования и бэкап

1. Требуется установленная **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = `15 904 768` Б).
2. Полностью закройте Football Manager 2006.
3. Сделайте копию папки игры и папки сохранений (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Выберите ветку релиза

| Ветка | Кому подойдёт | Архив Part 1 (полный скин + CC0-патчер + обновлённая `server_db.dat`) | Общие части БД |
|---|---|---|---|
| **[`v0.6.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.3)** *(Latest - Full)* | Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), ускорение Huge-DB без фризов, база мира 2024/25, фиксы таблицы УЕФА и стадионов сборных, Modern Wide UI и опциональная Экосистема | `FM2006_v0.6.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(без изменений с v0.6.2)* |
| **[`v0.4.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.5)** *(Stable - Base)* | Классический режим менеджера с плавным ускорением Huge-DB, базой 2024/25, HD 2D++ (`F9`), современными турнирами, фиксами таблицы УЕФА и стадионов сборных | `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) *(без изменений с v0.4.4)* |

## 3. Чистая установка в 3 шага (без распространения чужого `.exe`)

1. **Распакуйте архивы** в папку FM 2006 (`6.0.2f72973`, рядом с `fm.exe`) с заменой файлов:
   - Part 1 выбранной ветки (`v0.6.3` Full или `v0.4.5` Base)
   - `FM2006_v0.4.5_v0.6.3_Part2_LangDB_2425.zip` *(без изменений с `v0.6.2` / `v0.4.4`)*
   - `FM2006_v0.4.5_v0.6.3_Part3_PeopleDB_2425.zip` *(без изменений с `v0.6.2` / `v0.4.4`)*
   - *(Если вы обновляетесь с `v0.6.2` или `v0.4.4`, Part 2 и Part 3 побайтово не менялись - достаточно распаковать **ТОЛЬКО Part 1**!)*
2. **Один раз создайте `fm2006_2024.exe`:** дважды кликните по **`create_fm2006_2024_exe.exe`** в папке игры.
   - Утилита проверит ваш `fm.exe` (`6.0.2f72973`) и локально создаст **`fm2006_2024.exe`** (4 ГБ RAM `LARGE_ADDRESS_AWARE` + старт в 2024 + загрузка `fm2006_speedup.dll`).
   - Исходный **`fm.exe` не изменяется и не перезаписывается**.
   - Открытый CC0 1.0 исходный код патчера: [`src/patcher/`](src/patcher/).
3. **Всегда запускайте мод через `fm2006_2024.exe`**.
   - Запуск обычного `fm.exe` открывает ванильную FM 2006 и **не загружает** `fm2006_speedup.dll`.
   - Существующие сейвы полностью совместимы с новой `fm2006_speedup.dll` (исправленная таблица коэффициентов и квот УЕФА автоматически обновляется при загрузке сейва). Обновлённые национальные стадионы сборных в `server_db.dat` применяются при старте Новой игры.

## 4. Контрольные суммы SHA-256

| Файл | Размер | SHA-256 |
|---|---|---|
| `FM2006_v0.6.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `27.91 MiB` | `C11262420E29373D9B71AE996C90F6C2EA67AE92C73109B773BC089109433B3A` |
| `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` | `25.34 MiB` | `96406BE7861D215A8ED9A8BF3001F61BFF90A6EC3708D129DD1085CB02B12DC8` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(отдельный патчер)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.5_v0.6.3_Part2_LangDB_2425.zip` *(общая, без изменений)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.5_v0.6.3_Part3_PeopleDB_2425.zip` *(общая, без изменений)* | `48.09 MiB` | `336AAED99D7EE54CDF8641A456E8C9139F0F66D6C3181ED375E31E2939B67F27` |
| `create_fm2006_2024_exe.exe` | `87 552 Б` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` | `3 649 024 Б` | `413FB8A4B7440EFBA14A5A8CCBA76D61ED0DF770278E5F6DBDEE707292A76DBE` |
| `data/db/server_db.dat` *(ОБНОВЛЕНА - стадионы сборных)* | `45 550 718 Б` | `B38457D94AA58683ABBD5D4D8AEA81724EA8CDB42DFFE03D8E3E53C35089A26B` |
| `data/db/people_db.dat` *(без изменений)* | `200 715 101 Б` | `40880F24C0A8B21BE6E55E9E7BF7373F8C89B20C9EB5BF720A810AA17ADCFD58` |
| Созданный `fm2006_2024.exe` *(из эталонного `fm.exe`)* | `15 904 768 Б` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

Проверка в PowerShell: `Get-FileHash <имя_файла>`.

## 5. Настройки по умолчанию (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (в `v0.6.3` режим карьеры и модули Экосистемы выбираются в Главном меню до старта Новой игры).
- **Опциональные модули Экосистемы (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** все `Enabled=0` по умолчанию.
- **`[Speedup]`:** `throttle_ui_on_continue=0` (выключено по умолчанию для максимальной плавности интерфейса), остальные ускорения Module 45A+45B `=1`; `include_russia_in_europe=0` по умолчанию (выставьте `1`, чтобы вернуть российские клубы в еврокубки).
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.6.3`):** `pixel25d=1` (`0` в `v0.4.5` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`, `redirect_si_updates=1`, `filter_pre2024_fixtures=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
