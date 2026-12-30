# Detailed Installation — GTA4-NX

[Русский](INSTALL.ru.md)

## Supported Edition

- **Grand Theft Auto IV: The Complete Edition** (PC, x86-32 `GTAIV.exe`).
- Commercial game files are not distributed; use your own legal copy.

## SD Card Layout

```text
SD:/switch/pc2nx_gta4/
  pc2nx_gta4.nro           <- from GTAIV-NX.zip
  pc2nx_shaders.dkshpack   <- from GTAIV-NX.zip
  pc2nx_menu.ini           <- from GTAIV-NX.zip
  commandline.txt          <- from GTAIV-NX.zip
  GTAIV.exe                <- from your PC copy
  binkw32.dll              <- from your PC copy
  common/                  <- from your PC copy
  pc/                      <- from your PC copy
  movies/                  <- from your PC copy
  TBoGT/                   <- optional
  TLAD/                    <- optional
```

## Switching Language

Edit `SD:/switch/pc2nx_gta4/commandline.txt`:
- **Russian UI & subtitles (default):** keep `-rglLanguage=ru-RU`.
- **English:** remove the `-rglLanguage=ru-RU` line.

Keep `-norestrictions`, `-nomemrestrict`, and `-novblank`, and **do not add `-availablevidmem 2.5`** (it overflows GTA IV's signed 32-bit VRAM budget and causes an infinite loading screen).

## Optional RAGE Config Optimizer

To tighten draw calls and hold locked 30 FPS outdoors, run the script on your own PC copy:

```text
python config/opt_gta4_data.py --game-dir "D:/Grand Theft Auto IV" --out-dir "./opt_data"
```

Copy the output files into `SD:/switch/pc2nx_gta4/`:
- `common/data/visualSettings.dat`
- `pc/data/timecyc.dat`
- `common/data/popcycle.dat`
