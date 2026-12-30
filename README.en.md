# Grand Theft Auto IV for Nintendo Switch (GTA4-NX) — 1.0.0

[Русский](README.md)

> **⭐ This port was made possible by the [`pc2nx`](https://github.com/kkozhelin/pc2nx) static recompiler!**
> **If you enjoy playing GTA IV on Nintendo Switch, please thank the author by leaving a Star on GitHub:**
> **👉 https://github.com/kkozhelin/pc2nx**

Port author: [penettrator](https://github.com/penettrator).

Native static recompilation port of **Grand Theft Auto IV (PC x86-32 / Direct3D 9)** to **Nintendo Switch (ARM64 / `deko3d`)**, powered by [`pc2nx`](https://github.com/kkozhelin/pc2nx) — **no x86 emulation, no Vulkan overhead**. You must supply your own legitimate PC copy of *Grand Theft Auto IV: The Complete Edition*; no game files are included.

---

## Requirements

- Nintendo Switch running **Atmosphère**.
- At least **25 GB** free space on your SD card.
- **DBI** or another `.nsp` installer.
- Your own PC copy of **Grand Theft Auto IV: The Complete Edition**.

---

## Installation

### 1. Download port files

Download the latest release from **[Releases](https://github.com/penettrator/gta4-nx/releases)**:

| File | Purpose |
|---|---|
| `GTAIV-NX.zip` | Prebuilt port & configs: `switch/pc2nx_gta4/` (`pc2nx_gta4.nro`, `pc2nx_shaders.dkshpack`, `pc2nx_menu.ini`, `commandline.txt`) |
| `GTAIV-Switch-forwarder.nsp` | **Grand Theft Auto IV** HOME icon; enables **Full RAM (39-bit)** and **4 CPU cores (`0–3`)** |

Extract `GTAIV-NX.zip` to the **root of your SD card** so that you get `SD:/switch/pc2nx_gta4/`. No compiling required.

### 2. Add your own game files

Copy the files from your PC **Grand Theft Auto IV: The Complete Edition** installation into `SD:/switch/pc2nx_gta4/`:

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
  ...other files from your PC copy
```

*(Optional)* For maximum FPS, run the included RAGE data optimizer against your own PC game folder:
```text
python config/opt_gta4_data.py --game-dir "D:/Grand Theft Auto IV" --out-dir "./opt_data"
```
and copy the generated `visualSettings.dat`, `timecyc.dat`, and `popcycle.dat` into `SD:/switch/pc2nx_gta4/`.

### 3. Install the forwarder and launch

Install **`GTAIV-Switch-forwarder.nsp`** using **DBI** and launch **Grand Theft Auto IV** from the Switch **HOME** menu. The NSP launches the `.nro` from SD, so keep `switch/pc2nx_gta4/` on your card.

**The 4th CPU core (`Core 3`) is already enabled by this NSP.** You do not need to replace `atmosphere/hbl.nsp`. Video capture is disabled to free extra memory; screenshots still work.

See also: [docs/INSTALL.en.md](docs/INSTALL.en.md) and [docs/FOURTH_CORE.en.md](docs/FOURTH_CORE.en.md).

---

## Language & Subtitles

- `SD:/switch/pc2nx_gta4/commandline.txt` ships with **`-rglLanguage=ru-RU`** (Russian UI and Russian subtitles via `common/text/russian.gxt`).
- To switch to **English**, simply remove the `-rglLanguage=ru-RU` line from `commandline.txt`.
- Toggle subtitles in-game under **Settings → Display → Subtitles**.

---

## Controls & Quick Menu

| Chord | Action |
|---|---|
| **`L + R + Minus (-)`** | Open **Quick Menu** (`Upscaler`, `Sharpness`, `Shadow Scale`, `FPS Cap`, `HUD`; additional parameters live in `pc2nx_menu.ini`) |
| **`L + R + Plus (+)`** | Clean exit back to `hbmenu` |

Default settings (`SD:/switch/pc2nx_gta4/pc2nx_menu.ini`):

| Key | Default | Description |
|---|---|---|
| `upscaler` | `2` (`FSR1`) | AMD FSR 1 spatial upscaling (`0` = OFF, `2` = FSR1) |
| `sharpness_pct` | `50` | FSR 1 RCAS sharpness (`0–100%`) |
| `render_scale_pct` | `67` | Internal render scale (`67%` ≈ `856×480` → `1280×720`) |
| `shadow_scale_pct` | `100` | Shadow map scale (`50%` / `100%`) |
| `fps_cap` | `0` | Frame rate limiter (`0` = uncapped, `30` = locked 30 FPS) |
| `hud_mode` | `1` | FPS counter overlay (`0` = off, `1` = FPS) |
| `auto_core_balance` | `1` | Auto core balancing across Cores `0–3` (audio on `Core 3`) |

---

## Performance on Nintendo Switch

| Mode (open world, `scale=67%`, `FSR1 50%`) | FPS |
|---|---|
| Stock clocks (`1020 MHz`) | `20–25 FPS` (`~22 FPS` median) |
| Overclocked (`sys-clk`, CPU `1785 MHz`, RAM `1600 MHz+`) | **`29.4–37.0 FPS` (`32.4 FPS` median, zero dips below 29)** |

Set **`FPS Cap = 30`** in the Quick Menu (`L + R + Minus`) for locked console frame pacing.

---

## FAQ

- **Does this use Wine, Box64, Linux, or Android?** No. It is statically recompiled to native ARM64 Horizon OS code via [`pc2nx`](https://github.com/kkozhelin/pc2nx) and rendered directly with **`deko3d`**.
- **Can I launch it from the Album (applet mode)?** No — applet mode does not provide enough memory. Launch via `GTAIV-Switch-forwarder.nsp` from HOME.
- **Where are savegames stored?** `SD:/switch/pc2nx_gta4/.1911/GTA IV/profile/`.
- **Do in-game graphics settings work?** Yes, live graphics changes work without crashes or restarts.

---

## Source, Building & Credits

- **Static recompiler:** **[`kkozhelin/pc2nx`](https://github.com/kkozhelin/pc2nx)** — please consider leaving a ⭐ on GitHub!
- Developer build instructions: [docs/BUILD.en.md](docs/BUILD.en.md).
- License: [MIT License](LICENSE). Third-party notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Not affiliated with Rockstar Games, Take-Two Interactive, or Nintendo.
