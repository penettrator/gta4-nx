# Grand Theft Auto IV для Nintendo Switch (GTA4-NX) — 1.0.0

[English](README.en.md)

> **⭐ Этот порт создан благодаря статическому рекомпайлеру [`pc2nx`](https://github.com/kkozhelin/pc2nx)!**
> **Если вам понравилась игра на Nintendo Switch — пожалуйста, отблагодарите автора и поставьте звезду (Star) репозиторию на GitHub:**
> **👉 https://github.com/kkozhelin/pc2nx**

Автор порта: [penettrator](https://github.com/penettrator).

Нативный порт **Grand Theft Auto IV (PC x86-32 / Direct3D 9)** для **Nintendo Switch (ARM64 / `deko3d`)** на базе статической рекомпиляции [`pc2nx`](https://github.com/kkozhelin/pc2nx) — **без эмуляции x86 и без Vulkan**. Нужна собственная официальная копия игры **Grand Theft Auto IV: The Complete Edition**; файлы игры в релизы не входят.

---

## Что нужно

- Nintendo Switch с **Atmosphère** (прошитая консоль).
- Не менее **25 ГБ** свободного места на SD-карте.
- **DBI** или другой менеджер установки `.nsp`.
- Ваша копия **Grand Theft Auto IV: The Complete Edition** для ПК.

---

## Установка

### 1. Скачайте файлы порта

Скачайте готовые файлы из раздела **[Releases](https://github.com/penettrator/gta4-nx/releases)**:

| Файл | Назначение |
|---|---|
| `GTAIV-NX.zip` | Готовый порт и настройки: папка `switch/pc2nx_gta4/` (`pc2nx_gta4.nro`, `pc2nx_shaders.dkshpack`, `pc2nx_menu.ini`, `commandline.txt`) |
| `GTAIV-Switch-forwarder.nsp` | Иконка **Grand Theft Auto IV** в меню HOME; включает **Full RAM (39-bit)** и **4 ядра CPU (`0–3`)** |

Распакуйте `GTAIV-NX.zip` в **корень SD-карты**. Получится папка `SD:/switch/pc2nx_gta4/`. Самостоятельная сборка для установки не нужна.

### 2. Добавьте файлы своей игры

Скопируйте файлы вашей ПК-версии **Grand Theft Auto IV: The Complete Edition** в `SD:/switch/pc2nx_gta4/` (с сохранением структуры папок):

```text
SD:/switch/pc2nx_gta4/
  pc2nx_gta4.nro
  pc2nx_shaders.dkshpack
  pc2nx_menu.ini
  commandline.txt
  GTAIV.exe
  binkw32.dll
  common/
  pc/
  movies/
  TBoGT/
  TLAD/
  ...остальные файлы вашей игры
```

*(Опционально)* Для максимального FPS примените скрипт оптимизации данных RAGE к вашей копии игры:
```text
python config/opt_gta4_data.py --game-dir "D:/Grand Theft Auto IV" --out-dir "./opt_data"
```
и скопируйте сгенерированные `visualSettings.dat`, `timecyc.dat` и `popcycle.dat` поверх соответствующих файлов в `SD:/switch/pc2nx_gta4/`.

### 3. Установите форвардер и запустите

Установите **`GTAIV-Switch-forwarder.nsp`** через **DBI** и запускайте игру с иконки **Grand Theft Auto IV** в меню **HOME**. NSP запускает NRO с SD-карты, поэтому оставьте папку `switch/pc2nx_gta4/` на карте.

**Четвёртое ядро (`Core 3`) уже разрешено этим NSP.** Заменять `atmosphere/hbl.nsp` или править системные файлы не нужно. Автоматическая запись видео отключена ради дополнительной памяти, скриншоты работают.

Подробнее об установке: [docs/INSTALL.ru.md](docs/INSTALL.ru.md). Подробнее о 4-м ядре: [docs/FOURTH_CORE.ru.md](docs/FOURTH_CORE.ru.md).

---

## Язык и русские субтитры

- В комплекте в `SD:/switch/pc2nx_gta4/commandline.txt` уже прописан параметр **`-rglLanguage=ru-RU`** — он включает **русский интерфейс и русские субтитры** (`common/text/russian.gxt`).
- Чтобы переключиться на английский, просто удалите строку `-rglLanguage=ru-RU` из `commandline.txt`.
- Субтитры включаются в меню игры: **Настройки → Дисплей → Субтитры**.

---

## Управление и настройки

| Комбинация | Действие |
|---|---|
| **`L + R + Minus (-)`** | Открыть **Quick Menu** (`Upscaler`, `Sharpness`, `Shadow Scale`, `FPS Cap`, `HUD`; остальные параметры — в `pc2nx_menu.ini`) |
| **`L + R + Plus (+)`** | Чистый выход из игры в `hbmenu` |

Настройки по умолчанию (`SD:/switch/pc2nx_gta4/pc2nx_menu.ini`):

| Параметр | По умолчанию | Значение |
|---|---|---|
| `upscaler` | `2` (`FSR1`) | Пространственный апскейлер AMD FSR 1 (`0` = OFF, `2` = FSR1) |
| `sharpness_pct` | `50` | Резкость FSR 1 (RCAS), `0–100%` |
| `render_scale_pct` | `67` | Внутреннее разрешение рендера (`67%` ≈ `856×480` → `1280×720`) |
| `shadow_scale_pct` | `100` | Разрешение теней (`50%` / `100%`) |
| `fps_cap` | `0` | Ограничение FPS (`0` = без лимита, `30` = ровные 30 FPS) |
| `hud_mode` | `1` | Отображение счётчика FPS (`0` = выкл, `1` = FPS) |
| `auto_core_balance` | `1` | Автораспределение потоков по ядрам `0–3` (звук вынесен на `Core 3`) |

---

## Производительность на Nintendo Switch

| Режим (открытый мир, `scale=67%`, `FSR1 50%`) | FPS |
|---|---|
| Базовые частоты (`1020 MHz`) | `20–25 FPS` (медиана `~22 FPS`) |
| Разгон `sys-clk` (CPU `1785 MHz`, RAM `1600 MHz+`) | **`29.4–37.0 FPS` (медиана `32.4 FPS`, без провалов ниже 29)** |

Для максимально ровного консольного фреймпейсинга рекомендуем включить **`FPS Cap = 30`** в Quick Menu (`L + R + Minus`).

---

## Частые вопросы (FAQ)

- **Нужен ли эмулятор (Box64 / Wine / Linux / Android)?** Нет. Игра статически перекомпилирована в нативный ARM64-код для Horizon OS через [`pc2nx`](https://github.com/kkozhelin/pc2nx) и рендерится напрямую через `deko3d`.
- **Можно ли запускать через Альбом?** Нет — в режиме апплета недостаточно памяти. Используйте `GTAIV-Switch-forwarder.nsp` с HOME.
- **Где лежат сохранения?** `SD:/switch/pc2nx_gta4/.1911/GTA IV/profile/`.
- **Работает ли изменение настроек графики прямо в игре?** Да, можно менять настройки в меню игры без вылетов и перезапуска.

---

## Исходники, сборка и лицензии

- **Статический рекомпайлер:** **[`kkozhelin/pc2nx`](https://github.com/kkozhelin/pc2nx)** — не забудьте поставить ⭐ на GitHub!
- Инструкции для разработчиков: [docs/BUILD.ru.md](docs/BUILD.ru.md).
- Лицензия: [MIT License](LICENSE). Сторонние компоненты: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Проект не связан с Rockstar Games, Take-Two Interactive или Nintendo.
