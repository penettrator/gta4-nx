# Fourth CPU Core (`Core 3`) — GTA4-NX

[Русский](FOURTH_CORE.ru.md)

Nintendo Switch has four CPU cores (`0–3`). Default `hbmenu` setups often restrict processes to cores `0–2` (`mask = 0x7`).

## How GTA4-NX Uses `Core 3`

**`GTAIV-Switch-forwarder.nsp`** configures the process `NPDM` with:
- **Address Space:** `39-bit` (Full RAM).
- **CPU IDs:** `0, 1, 2, 3` (`mask = 0xF`).
- **VideoCapture:** disabled (frees memory; screenshots remain enabled).

At startup, `pc2nx_gta4.nro` probes `InfoType_CoreMask`:
- **When `Core 3` is available (`0xF`):**
  - Render Thread is pinned to `Core 0` (`mask & 0x7`).
  - Main Thread (`tid=1000`) runs on `Core 1`.
  - RAGE workers are distributed across `Core 1 / 2 / 3`.
  - Audio mixer (`audout`) and guest audio threads are offloaded to **`Core 3` (`mask = 0x8`, safe priority `0x29`)**.
- **When launched via standard 3-core `hbmenu` (`0x7`):** gracefully falls back to cores `0–2`.

No replacement of `atmosphere/hbl.nsp` is needed.
