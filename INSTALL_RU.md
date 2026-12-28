# Установка - FM 2006 (2024/25) `v0.6.0` (Full) и `v0.4.2` (Base)

Назад к [README_RU.md](README_RU.md) | English: [INSTALL_EN.md](INSTALL_EN.md) | Лицензии: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)

## 1. Требования и бэкап

1. Требуется установленная **Football Manager 2006 `6.0.2f72973`** (`fm.exe` = `15 904 768` Б).
2. Полностью закройте Football Manager 2006.
3. Сделайте копию папки игры и папки сохранений (`Documents\Sports Interactive\Football Manager 2006\games`).

## 2. Выберите ветку релиза

| Ветка | Кому подойдёт | Архив Part 1 (содержит CC0-патчер) | Общие части БД |
|---|---|---|---|
| **[`v0.6.0`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.0)** *(Latest - Full)* | Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), база мира 2024/25, Modern Wide UI и опциональная Экосистема | `FM2006_v0.6.0_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |
| **[`v0.4.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.2)** *(Stable - Base)* | Классический режим менеджера с базой 2024/25, HD 2D++ (`F9`), современными турнирами и фиксами движка | `FM2006_v0.4.2_Part1_Engine_ServerClientDB_Base.zip` | Part 2 (`lang_db.dat`) + Part 3 (`people_db.dat`) |

## 3. Чистая установка в 3 шага (без распространения чужого `.exe`)

1. **Распакуйте все 3 архива** в папку FM 2006 (`6.0.2f72973`, рядом с `fm.exe`) с заменой файлов:
   - Part 1 выбранной ветки (`v0.6.0` Full или `v0.4.2` Base)
   - `FM2006_v0.4.2_v0.6.0_Part2_LangDB_2425.zip`
   - `FM2006_v0.4.2_v0.6.0_Part3_PeopleDB_2425.zip`
   - *(Если вы уже скачивали Part 1/2/3 ранее, достаточно скачать отдельный архив `FM2006_Create_2024_EXE_Patcher.zip` на 48.3 КБ и распаковать его рядом с `fm.exe`.)*
2. **Один раз создайте `fm2006_2024.exe`:** дважды кликните по **`create_fm2006_2024_exe.exe`** в папке игры.
   - Утилита проверит ваш `fm.exe` (`6.0.2f72973`) и локально создаст **`fm2006_2024.exe`** (4 ГБ RAM `LARGE_ADDRESS_AWARE` + старт в 2024 + загрузка `fm2006_speedup.dll`).
   - Исходный **`fm.exe` не изменяется и не перезаписывается**.
   - Открытый CC0 1.0 исходный код патчера: [`src/patcher/`](src/patcher/).
3. **Всегда запускайте мод через `fm2006_2024.exe`** и начните **Новую игру**.
   - Запуск обычного `fm.exe` открывает ванильную FM 2006 и **не загружает** `fm2006_speedup.dll`.
   - Если ранее стояла другая версия мода, один раз удалите кеш скина (`Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat`).

## 4. Контрольные суммы SHA-256

| Файл | Размер | SHA-256 |
|---|---|---|
| `FM2006_v0.6.0_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` | `24.98 MiB` | `0BE028BBE57B34D78550521BD5DB4F41BB0473A87F04021B521F20A0FAEBBFE3` |
| `FM2006_v0.4.2_Part1_Engine_ServerClientDB_Base.zip` | `22.42 MiB` | `4758F0081955612A736423FE2DAC76EFAEF5B6E98906189C1EA38F0BF8E39A94` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(отдельный патчер)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.2_v0.6.0_Part2_LangDB_2425.zip` *(общая)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.2_v0.6.0_Part3_PeopleDB_2425.zip` *(общая)* | `47.45 MiB` | `0D9130BF5F7B2876A0E6832C01373EEF7B0CA956669B303F25E9ABA0859551B5` |
| `create_fm2006_2024_exe.exe` | `87 552 Б` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| Созданный `fm2006_2024.exe` *(из эталонного `fm.exe`)* | `15 904 768 Б` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |

Проверка в PowerShell: `Get-FileHash <имя_файла>`.

## 5. Настройки по умолчанию (`fm2006_speedup.ini`)

- **`[CareerMode]`:** `Mode=manager` (в `v0.6.0` режим карьеры и модули Экосистемы выбираются в Главном меню до старта Новой игры).
- **Опциональные модули Экосистемы (`[ClubCampus]`, `[PersonalLife]`, `[MerchStudio]`, `[TrainMedical]`, `[ScoutingCenter]`):** все `Enabled=0` по умолчанию.
- **`[HD2D]` (`F9`):** `hd2d_enabled=1`, `hd2d_fps=60`.
- **`[Match3D]` (`F10`, `v0.6.0`):** `pixel25d=1` (`0` в `v0.4.2` Base).
- **`[LegacyFixes]`:** `unlock_chairman_click=1`.
- **`[BalanceHooks]`:** `ukr_rus_filter=1`.
