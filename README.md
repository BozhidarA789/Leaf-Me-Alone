# Leaf Me Alone – ST7789 display + button (GPIO35)

Hardware part: the built-in ST7789 display of the LilyGO TTGO T-Display (ESP32) and the
on-board button on GPIO35. The display shows one plant value per screen with its unit and
meaning (LOW / OK / HIGH). Values are demo values until the sensors are connected.

## Files
| Path | What it is |
|---|---|
| `platformio.ini` | PlatformIO project; all TFT_eSPI display settings are build flags |
| `src/main.cpp` | Display + button demo (4 screens, short press = next, long press = auto/hold) |
| `extras/display_test.cpp` | Screen-only test (colours, edges, rotation) |
| `docs/ST7789_display_and_button.docx` | Documentation (research, pinout, software design, test plan) |
| `docs/screens_preview_simulated.png` | Simulated preview of the four screens (not a photo) |

## Build and upload
1. Open this folder in VS Code with PlatformIO.
2. Connect the T-Display with a USB-C data cable.
3. Upload, then open the Serial Monitor (115200 baud).

## Connecting the sensors later
Sensor code calls `setValue(index, value)`:
0 = nutrients (ppm NaCl), 1 = humidity (%), 2 = soil moisture (%), 3 = temperature (°C).
