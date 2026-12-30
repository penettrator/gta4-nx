# Changelog

## v1.0.0 — 2026-12-30
- Initial public release of **GTA4-NX** (Grand Theft Auto IV for Nintendo Switch) powered by [`kkozhelin/pc2nx`](https://github.com/kkozhelin/pc2nx).
- Native **`deko3d`** graphics backend (`VK_SYMS=0`, zero Vulkan runtime overhead) with precompiled `pc2nx_shaders.dkshpack` shader pack and online shader compilation fallback.
- **Direct LLVM 19 IR** code generation with `preserve_none`, ThinLTO (`-O2`), backward `EFLAGS` liveness (`53.8%` exit-flag writes eliminated), `--x87-msvc-abi`, auto-detected NEON `memcpy` hooks, Sample-PGO (`653` profiled functions), speculative ICP (`49` sites), and HFSort `hot_order.lds` (`1,306` hot symbols).
- **`Core 3` (4th CPU core) support** via 39-bit Switch HOME forwarder (`GTAIV-Switch-forwarder.nsp`, author `penettrator`, custom 256×256 icon, `VideoCapture=Disable`):
  - Render Thread pinned to `Core 0`, Main Thread to `Core 1`, workers across `Core 1/2/3`, audio mixer and guest audio offloaded to `Core 3` (`mask=0x8`, safe priority `0x29`).
  - Unlock-before-notify futex synchronization and AArch64 NEON saturating audio mix.
  - Seamless 3-core (`0x7`) fallback when launched via standard `hbmenu`.
- **Russian UI & subtitles** enabled by default (`-rglLanguage=ru-RU` in `commandline.txt`); `commandline.txt` flags are now loaded into the Win32 process command line at launch.
- **Quick Menu (`L + R + Minus`)** with 5 live UI controls (`Upscaler`, `Sharpness`, `Shadow Scale`, `FPS Cap`, `HUD`; additional parameters live in `pc2nx_menu.ini`).
- **Clean exit (`L + R + Plus`)** back to `hbmenu` with zero Switch error dialogs.
- Measured on Nintendo Switch hardware: **29.4–37.0 FPS** (`32.4` median, `100% >= 29 FPS` on outdoor sample) with overclocking; **20–25 FPS** at stock `1020 MHz`.
