# tds-sensor

Test program for the analog TDS meter (section 4.4 of the report).

Wiring: red to 3V3, black to GND, signal (purple) to GPIO32.

Open this folder in PlatformIO, upload, and open the Serial Monitor at 115200 baud.
Type A (distilled water), B (soil water) or C (tap water) to label the readings.

The test results in the report were measured with the signal on GPIO4, before it moved to GPIO32.
