/*
 * Leaf Me Alone - TDS (nutrient) sensor test
 *
 * Reads the analog TDS meter and prints the voltage and the TDS value in ppm.
 *
 * Wiring:  + -> 3V3,  - -> GND,  A (signal) -> GPIO32
 *
 * Serial Monitor (115200 baud): type A, B or C to label the sample
 *   A = distilled water, B = soil water, C = tap water
 *
 * Drafted with AI help (Claude).
 * Conversion formula and temperature compensation: DFRobot wiki, SEN0244
 * https://wiki.dfrobot.com/Gravity__Analog_TDS_Sensor___Meter_For_Arduino_SKU__SEN0244
 */

#include <Arduino.h>
#include <algorithm>

const int TDS_PIN = 32;           // ADC1 pin, so it keeps working with Wi-Fi on
const int SAMPLE_COUNT = 30;      // readings per measurement
const int SAMPLE_DELAY_MS = 40;   // 30 x 40 ms = about 1.2 s per measurement
const float WATER_TEMP_C = 22.0;  // fixed room temperature for now

char sample = 'A';                // label printed with each reading

// Median of SAMPLE_COUNT readings, in volts. The median ignores single spikes.
float readVoltage() {
  int readings[SAMPLE_COUNT];
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    readings[i] = analogReadMilliVolts(TDS_PIN);
    delay(SAMPLE_DELAY_MS);
  }
  std::sort(readings, readings + SAMPLE_COUNT);
  return readings[SAMPLE_COUNT / 2] / 1000.0;
}

// Converts the sensor voltage to TDS in ppm, corrected to 25 degrees C.
float toTDS(float voltage) {
  float compensation = 1.0 + 0.02 * (WATER_TEMP_C - 25.0);
  float v = voltage / compensation;
  return (133.42 * v * v * v - 255.86 * v * v + 857.39 * v) * 0.5;
}

// Changes the sample label when A, B or C is typed in the Serial Monitor.
void readSampleLabel() {
  while (Serial.available()) {
    char c = toupper(Serial.read());
    if (c == 'A' || c == 'B' || c == 'C') {
      sample = c;
      Serial.printf("# sample set to %c\n", sample);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("# Type A, B or C to choose the sample");
  Serial.println("time_s,sample,voltage_V,tds_ppm");
}

void loop() {
  readSampleLabel();
  float voltage = readVoltage();
  Serial.printf("%lu,%c,%.3f,%.0f\n", millis() / 1000, sample, voltage, toTDS(voltage));
}
