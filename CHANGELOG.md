# Changelog

## v1.1.0 — 2027-01-01
- Major **`pc2nx` core performance upgrade** (`kkozhelin/pc2nx` `7abe667`):
  - **8-GPR native register return ABI** (`{ i32 x 8 }`), zero-dead-store `RET`, per-XMM bitmask, interprocedural `XMM`/`x87` call pruning, `noalias`/`nonnull`/`dereferenceable`/`!tbaa` metadata.
  - **Fresh Switch `PC2NX_PGO_GEN` + 2-target polymorphic ICP** (`4,959` sites, `658` profiled functions, `1,316` hot symbols in `hot_order.lds`).
  - **O(1) inline indirect dispatch** (`g_slow_rva_table` + `g_com_thunk_table`) eliminating `5.53M` table lookups (`-100%`).
  - **Wave 1–3 `deko3d` optimizations**: lock-free `SetStreamSource`/`SetIndices` fast paths, 1:1 `dkCmdBufCopyImage` bypass, updated `pc2nx_shaders.dkshpack` (`4.17 MB`).
  - NRO shrunk **`69.15 MB -> 50.38 MB` (`-27.1%`)**.
- **Console FXAA 3.11** added to `deko3d` and Quick Menu (`Upscaler: OFF / FSR1 / NIS-SHARP / FXAA`).
- **Crisp zero-blur X360-grade defaults**: `visualSettings.dat` & `timecyc.dat` overrides updated in `config/opt_gta4_data.py` (full `100x220` reflections, zero DOF/motion blur, tamed bloom, `FarClp=750.00`), `pc2nx_menu.ini` (`FXAA 50%`, `Render Scale 85% / 1088x612`, `Shadow Scale 50%`, `Aniso 4x`), and X360-grade `commandline.txt`.
- **Measured on Switch hardware** (stock `1020 MHz`): CPU frame time `46.43 ms -> 27.68 ms` (**`-40.4%`**, `36.1 FPS` CPU ceiling); `25–30 FPS` stock / `30–40+ FPS` OC.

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
