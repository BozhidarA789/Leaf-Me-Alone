# TDS (nutrient) sensor

Test program for the analog TDS meter of Leaf Me Alone (section 4.4 of the report).
It measures the total dissolved solids in a water sample, in ppm.

## Wiring

| TDS board  | ESP32  |
|------------|--------|
| + (VCC)    | 3V3    |
| - (GND)    | GND    |
| A (signal) | GPIO32 |

GPIO32 belongs to ADC1, which keeps working while Wi-Fi is on.

## Run

1. Open this folder in PlatformIO and upload.
2. Open the Serial Monitor at 115200 baud.
3. Remove the protective cap and put the probe in the water sample.
4. Type `A` (distilled water), `B` (soil water) or `C` (tap water) to label the readings.

A new line appears about every 1.2 seconds:

```
time_s,sample,voltage_V,tds_ppm
800,B,2.049,1018
```

## Notes

- The sensor is not calibrated with a reference solution, so the values are estimates.
- The water temperature is fixed at 22 °C.
- The test results in the report were measured with the signal on GPIO4. The program has not been tested on the board with GPIO32 yet.
