# Hardware Specification: Guition JC3248W535C

This document defines the **non-negotiable** hardware configuration and coding rules for the Guition JC3248W535C board (ESP32-S3-N16R8, 16MB QIO Flash, 8MB Octal PSRAM, 3.5" 320x480 capacitive touch IPS LCD). Reference this file for all future tasks.

## Display & Touch IC
- **Controller IC:** `AXS15231B`
- **Resolution:** `320 x 480`

## Display Driver & Framebuffer
- **Library:** `Arduino_GFX` (`moononournation/GFX Library for Arduino`)
- **Bus & Panel:** `Arduino_ESP32QSPI` + `Arduino_AXS15231B`
- **Framebuffer:** Wrapped in `Arduino_Canvas(320, 480, panel)` backed by PSRAM.
- **Forbidden:** **NEVER** use `TFT_eSPI`.

## Pinout
### QSPI Display Bus
| Signal | GPIO |
| :--- | :--- |
| CS | `45` |
| SCK | `47` |
| D0 | `21` |
| D1 | `48` |
| D2 | `40` |
| D3 | `39` |

### Backlight
- **Pin:** `GPIO 1` (must be configured as `OUTPUT` and driven `HIGH` to turn on)

### Capacitive Touch (I2C)
- **SDA:** `GPIO 4`
- **SCL:** `GPIO 8`
- **I2C Address:** `0x3B`
- **Read Command:** 8-byte AXS15231B read command:
  ```cpp
  const uint8_t axs_read_cmd[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00, 0x00, 0x08};
  ```

## Coding Rules
1. **Zero `delay()` calls in `loop()`.** All timing, polling, and animations in `loop()` must be non-blocking (e.g., using `millis()` / `micros()`).
2. **Framebuffer Rendering:** Always draw to the `Arduino_Canvas` framebuffer (`gfx->...`) and call `gfx->flush()` once per frame.
