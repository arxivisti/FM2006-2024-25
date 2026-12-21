# Установка — FM 2006 (2024/25) Beta 0.1.31 (Core + 3D Match Viewer и DLL v50)

Назад к [README_RU.md](README_RU.md) · English: [INSTALL_EN.md](INSTALL_EN.md)

## 1. Сделайте резервную копию папки игры

1. Полностью закройте Football Manager 2006.
2. Скопируйте **всю** папку игры (где лежит `fm.exe`, например `…\Football Manager 2006\`) в надёжное место, например `Football Manager 2006_BACKUP`.
3. Отдельно сохраните папку `games`, если хотите сохранить прежние сейвы.

Только полная копия гарантирует быстрый откат.

## 2. Чистая установка (или переход с Beta 0.1.27)

> **Важно:** при переходе с Beta 0.1.27 нужно начать **Новую игру**, так как база 0.1.31 включает Германию до D6, обновлённые правила ЕС/Brexit, коэффициенты УЕФА 2024/25 и перекалибровку сборных и клубов.

1. Скачайте **`FM2006_2024_Beta0.1.31_Core.zip`** из [релиза v0.1.31-beta](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta).
2. Распакуйте **всё** в папку игры (рядом с `fm.exe`) с **заменой существующих файлов**.
3. *(Рекомендуется)* Поверх распакуйте **`FM2006_2024_Beta0.1.31_v50_Update.zip`** с заменой — это установит новейшую **DLL v50** (ускорение большой базы) и обновлённый `fm2006_speedup.ini`.
4. Убедитесь, что в корне папки игры лежат:
   - `fm2006_2024.exe`
   - `fm2006_speedup.dll` (v50)
   - `fm2006_speedup.ini`
   - `fm2006_3d_viewer.exe` (64-битный DirectX 11 PBR 3D Match Viewer)
   - `assets\player_appearance.bin` (кэш внешности на 285 117 игроков)
   - `data\` (обновлённая база данных, `.lnc`, логотипы Германии D1–D6, скин `fm2006_modern_wide`)
5. *(По желанию)* Сверьте контрольные суммы по [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) в PowerShell:
   ```powershell
   Get-FileHash -Algorithm SHA256 ".\fm2006_speedup.dll", ".\fm2006_3d_viewer.exe", ".\data\db\people_db.dat"
   ```

## 2b. Быстрое обновление (если уже установлена Beta 0.1.31 v44–v49)

1. Закройте игру.
2. Скачайте **`FM2006_2024_Beta0.1.31_v50_Update.zip`** (~1,9 МБ) из [релиза v0.1.31-beta](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta).
3. Распакуйте в папку игры с заменой (`fm2006_speedup.dll`, `fm2006_3d_viewer.exe`, `fm2006_speedup.ini`, `assets\player_appearance.bin`).
4. Продолжайте текущий сейв Beta 0.1.31 — **новая игра не требуется**.

## 3. Первый запуск и настройка скина

1. Запускайте игру строго через **`fm2006_2024.exe`** (не через ванильный `fm.exe`).
2. Откройте **Настройки (Preferences) → Изображение и звук**:
   - выберите скин **«FM 2006 Modern Wide»**;
   - **снимите** галочку *Использовать кэш скина (Use Skin Cache)*;
   - **поставьте** *Перезагружать скин при подтверждении (Reload Skin)* и нажмите **Подтвердить**.
3. Один раз перезапустите игру. Когда скин отображается корректно, *Use Skin Cache* можно включить обратно.
4. Если осталась старая графика — закройте игру и очистите папку `data\cache\`.

## 4. Проверка работы и матчевых рендеров (HD 2D++ и 3D Viewer)

1. Начните **Новую игру** — стартовая дата должна быть в **июне/июле 2024 года**.
2. Прямо во время матча:
   - **`F9`** — переключение **HD 2D++** (Direct2D / DirectWrite 60–144 FPS) ↔ классическое 2D-поле FM 2006.
   - **`F10`** (или **`Ctrl+F9`**) — запуск/переключение **64-битного 3D Match Viewer** (DirectX 11 PBR) поверх поля.
   - При активном 3D: **`C`** / **`F11`** — переключение 4 камер (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*), **`F12`** — ручное освещение (*Авто*, *День*, *Закат*, *Ночь*).
   - Повторное нажатие **`F10`** мгновенно возвращает 2D без остановки матча.
3. 3D-вьюер можно проверить отдельно без запуска игры:
   ```powershell
   .\fm2006_3d_viewer.exe --demo
   ```
   *(Клавиши в `--demo`: `[1–4]` уровень стадиона, `[T]` архитектура, `[5–7]` зрители, `[8–0]` погода, `[C/F11]` камеры, `[F12]` свет, `[Space]` пауза, `[Esc]` выход.)*
4. В папке игры появятся `crash_newgame.log` (строка `Speedup v50 installed:` подтверждает работу v50) и `perf_profile.log`.

## 5. Отключение отдельных модулей (`fm2006_speedup.ini`)

Любой модуль можно безопасно выключить в `fm2006_speedup.ini` (сохраните и перезапустите игру):

- **Выключить 3D Match Viewer:**
  ```ini
  [Match3D]
  enabled=0
  ```
- **Выключить HD 2D++ (только классическое 2D):**
  ```ini
  [HD2D]
  hd2d_enabled=0
  ```
- **Выключить динамическую репутацию лиг (Модуль 18):**
  ```ini
  [DynamicLeagueRep]
  enabled=0
  ```
- **Выключить балансные хуки / аудит турниров:** `enabled=0` в `[BalanceHooks]` или `[CompAudit]`.
- **Выключить любое ускорение v32–v50:** поставьте `0` напротив нужного ключа в `[Speedup]` (`rtti_cache`, `direct_alloc`, `db_ram_cache`, `mmap_fast_open`, `fast_player_attr`, `fast_player_attr_weighted`, `fast_contract_lookup`, `fast_person_club`, `fast_string_intern`, `filestream_guard`) или `[Memory] allocator=windows`.

Все правки базы данных (составы 2024/25, 4 тира, PA/CA, экономика, Германия D1–D6) продолжают работать независимо от флагов `.ini`. Полный справочник ключей — в [CHANGELOG_RU.md](CHANGELOG_RU.md#справочник-настроек-fm2006_speedupini).

## 6. Полный откат

**Рекомендуется:** удалите папку игры и восстановите бэкап из шага 1.

**Ручной откат:**
1. Удалите добавленные файлы: `fm2006_2024.exe`, `fm2006_speedup.dll`, `fm2006_speedup.ini`, `fm2006_3d_viewer.exe`, `assets\player_appearance.bin`, `data\skins\fm2006_modern_wide\`, `data\db\lnc\all\fm2024_*.lnc`, `.md`-файлы и `MANIFEST_SHA256.txt`.
2. Верните оригиналы файлов из `MANIFEST_SHA256.txt` (`data\db\*.dat`, стоковые `.lnc`, `data\match events\`, `data\graphics\flags\config.xml`, `data\graphics\pitch\`).
3. Удалите создаваемые при работе логи и дампы (`crash_minidump.dmp`, `hang_minidump_*.dmp`, `crash_newgame.log`, `perf_profile.log`, `dynamic_league_rep.log`, `dynamic_league_rep_state.dat`, `season_audit.log`, `fm2006_gfx_debug.log`, `comp_audit.log`) и очистите `data\cache\`.
4. Запустите `fm.exe` и верните стандартный скин. *(Сейвы мода в ванильной FM 2006 не откроются.)*

## Как сообщить о баге

Приложите из папки игры:

- `crash_minidump.dmp` (а также `FM 2006 v6.0.2.72973 (...).dmp` из `Документы\Sports Interactive\Football Manager 2006\crash dumps\`);
- `hang_minidump_*.dmp` — создаётся автоматически при зависании;
- `crash_newgame.log` — лог запуска, хуков и моста 3D;
- `perf_profile.log` — замеры старта и недельной производительности;
- `dynamic_league_rep.log` / `season_audit.log` (если есть).

И укажите:
- выбранные **лиги** и **размер базы** (`Small` / `Medium` / `Large`);
- точную **игровую дату** и действие в момент проблемы;
- были ли включены **HD 2D++ (`F9`)** или **3D Match Viewer (`F10`)**;
- установлен ли пак графики.

*(Скопируйте логи и дампы до следующего запуска — при новом запуске они перезаписываются.)*
