# Leaf Me Alone 🌱

THUAS ACS project: a smart plant monitor built on an ESP32.
It measures the plant's soil, water and surroundings and shows every value on the built-in
display, with a clear LOW / OK / HIGH status and what to do about it.

## What is in this repository

| Path | What it is |
|---|---|
| [`combined/`](combined) | Firmware: all sensors, display and button in one PlatformIO project |
| [`leafmealone-dashboard.html`](leafmealone-dashboard.html) | Web dashboard that connects to the MQTT broker and shows the plant's telemetry and alarms |

The development history of each sensor is kept in its own branch:
`soil_moisture`, `tds-sensor`, `Light_sensor`, `scd30-sensor`, `aht20-only`, `UV_sensor`,
`Display` and `dashboard`.

## Hardware

Board: **LilyGO TTGO T-Display** (ESP32 with a 1.14" ST7789 display, 135 x 240).

| Sensor | Measures | ESP32 pins |
|---|---|---|
| Sensirion SCD30 | CO2, temperature, humidity | I2C: SDA GPIO26, SCL GPIO27 |
| AHT20 | Temperature, humidity | Second I2C bus: SDA GPIO13, SCL GPIO15 |
| Resistive soil moisture (YL-69 / FC-28) | Soil moisture | A0 GPIO36, VCC GPIO33 |
| Analog TDS meter (DFRobot SEN0244) | Nutrients in the water (ppm) | GPIO32 |
| GUVA-S12SD | UV index | GPIO37 |
| LDR voltage divider | Light level | GPIO39 |
| Push button | Change screen | GPIO25 to GND |

All sensors run on **3.3 V**; all GND wires go to the board's GND.
Full wiring and details are in [`combined/README.md`](combined/README.md).

## Display

One value per screen, with its unit and status:

| Screen | LOW | OK | HIGH |
|---|---|---|---|
| Nutrients (ppm) | < 400 – feed the plant | 400 – 1000 | > 1000 – too salty, flush soil |
| Soil moisture (%) | < 30 – water the plant | 30 – 70 | > 70 – too wet |
| Temperature (°C) | < 16 – too cold | 16 – 28 | > 28 – too warm |
| Air humidity (%) | < 40 – too dry | 40 – 60 | > 60 – risk of mould |
| CO2 (ppm) | < 350 | 350 – 1500 | > 1500 – ventilate the room |
| Light (%) | < 20 – too dark | 20 – 90 | > 90 |
| UV index | – | ≤ 8 | > 8 – very high UV |

Temperature and humidity are shown for both the SCD30 and the AHT20.
**Short press** on the button: next screen. **Long press** (> 1 s): automatic cycling on/off.

## Getting started

1. Install [VS Code](https://code.visualstudio.com/) with the **PlatformIO** extension.
2. Open the `combined` folder in VS Code (the folder itself, not `src`).
3. Connect the T-Display with a USB-C **data** cable.
4. Click **Upload** (→) in the PlatformIO bar at the bottom.
   If it hangs on "Connecting...", hold **BOOT**, press the side **RST** button, release BOOT and try again.
5. Open the **Serial Monitor** (115200 baud) to see all values every 2 seconds:

```
SCD30: 1185 ppm 25.7 C 45 % | AHT20: 22.1 C 51 % | Soil: 41 % (raw 980) | TDS: 230 ppm (0.512 V) | Light: 63 % | UV: 0.4 Low (40 mV)
```

## Calibration

The soil moisture and light sensors use two-point calibration values at the top of
[`combined/src/main.cpp`](combined/src/main.cpp) (`SOIL_RAW_DRY` / `SOIL_RAW_WET`,
`LDR_RAW_DARK` / `LDR_RAW_BRIGHT`). Measure the raw values on your own setup and fill them in.

## Dashboard

Open `leafmealone-dashboard.html` in a browser, log in to the broker and it shows the
telemetry and alarms for the plant. The firmware does not publish to MQTT yet;
Wi-Fi and MQTT are the next step.
