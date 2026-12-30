# Подробная установка GTA4-NX

[English](INSTALL.en.md)

## Поддерживаемое издание

- **Grand Theft Auto IV: The Complete Edition** (PC, x86-32 `GTAIV.exe`).
- Файлы игры в релиз не входят — используется только ваша собственная копия.

## Структура файлов на SD-карте

```text
SD:/switch/pc2nx_gta4/
  pc2nx_gta4.nro           <- из GTAIV-NX.zip
  pc2nx_shaders.dkshpack   <- из GTAIV-NX.zip
  pc2nx_menu.ini           <- из GTAIV-NX.zip
  commandline.txt          <- из GTAIV-NX.zip
  GTAIV.exe                <- из вашей копии игры
  binkw32.dll              <- из вашей копии игры
  common/                  <- из вашей копии игры
  pc/                      <- из вашей копии игры
  movies/                  <- из вашей копии игры
  TBoGT/                   <- опционально
  TLAD/                    <- опционально
```

## Переключение языка

Отредактируйте `SD:/switch/pc2nx_gta4/commandline.txt`:
- **Русский язык и субтитры (по умолчанию):** оставить `-rglLanguage=ru-RU`.
- **Английский язык:** удалить строку `-rglLanguage=ru-RU`.

Не удаляйте строки `-norestrictions`, `-nomemrestrict` и `-novblank`, и **не добавляйте `-availablevidmem 2.5`** (это вызывает переполнение бюджета памяти в GTA IV и бесконечную загрузку).

## Оптимизированные конфиги RAGE (опционально)

Чтобы снизить число draw calls и стабилизировать 30 FPS в городе, можно прогнать скрипт на своей ПК-версии игры:

```text
python config/opt_gta4_data.py --game-dir "D:/Grand Theft Auto IV" --out-dir "./opt_data"
```

Скопируйте полученные файлы в `SD:/switch/pc2nx_gta4/` с заменой:
- `common/data/visualSettings.dat`
- `pc/data/timecyc.dat`
- `common/data/popcycle.dat`
