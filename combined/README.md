# Leaf Me Alone – combined sensors + display

All sensors in one PlatformIO project for the LilyGO TTGO T-Display (ESP32, ST7789 135 x 240).
Combines the `soil_moisture`, `tds-sensor`, `Light_sensor`, `scd30-sensor`, `aht20-only`,
`UV_sensor` and `Display` branches.

## Wiring

| Part | Part pin | ESP32 pin |
|---|---|---|
| SCD30 (I2C, `Wire`) | SDA / SCL | GPIO26 / GPIO27 |
| AHT20 (I2C, `Wire1`) | SDA / SCL | GPIO13 / GPIO15 |
| Soil moisture | A0 / VCC | GPIO36 / GPIO33 (powered only while measuring) |
| TDS meter | A (signal) | GPIO32 |
| UV sensor (GUVA-S12SD) | SIG | GPIO37 |
| LDR divider | middle | GPIO39 (3V3 – LDR – pin – resistor – GND) |
| Button | – | GPIO25 to GND (internal pull-up) |
| Display | – | built in (19, 18, 5, 16, 23, 4) |

All sensors are powered from 3V3; all GND wires go to the board's GND.

## Display

One value per screen with LOW / OK / HIGH status: Nutrients (TDS), humidity and temperature
(SCD30 and AHT20), soil moisture, light, CO2 and UV index.
Short press on the button = next screen; long press (> 1 s) = automatic cycling on/off.

## Serial Monitor

115200 baud, one line with all values every 2 s.

## Build and upload

Open this folder in VS Code with PlatformIO and click Upload. If it hangs on "Connecting...",
hold BOOT, press the side (RST) button, release BOOT, then upload.
