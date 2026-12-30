# Четвёртое ядро (`Core 3`) — GTA4-NX

[English](FOURTH_CORE.en.md)

У Nintendo Switch четыре ядра CPU (`0–3`). По умолчанию стандартный `hbmenu` часто ограничивает процесс ядрами `0–2` (`mask = 0x7`).

## Как работает в GTA4-NX

Установленный **`GTAIV-Switch-forwarder.nsp`** уже запрашивает в `NPDM`:
- **Address Space:** `39-bit` (Full RAM).
- **CPU IDs:** `0, 1, 2, 3` (`mask = 0xF`).
- **VideoCapture:** отключён (освобождает память; скриншоты работают).

При запуске `pc2nx_gta4.nro` автоматически проверяет `InfoType_CoreMask`:
- **Если `Core 3` доступно (`0xF`):**
  - Render Thread закреплён на `Core 0` (`mask & 0x7`).
  - Main Thread (`tid=1000`) — `Core 1`.
  - Воркеры RAGE распределяются по `Core 1 / 2 / 3`.
  - Потоки звука (`audout` микшер и гостевой аудио-поток) выносятся на **`Core 3` (`mask = 0x8`, приоритет `0x29`)**.
- **Если запущено через обычный 3-ядерный `hbmenu` (`0x7`):** игра корректно работает на ядрах `0–2`.

Заменять `atmosphere/hbl.nsp` не требуется.
