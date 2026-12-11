#include <Arduino.h>

#define LDR_PIN        39     // middle of the divider (ADC1_CH3)
#define LDR_SAMPLES    10     // number of readings that are averaged
#define LDR_INTERVAL   1000   // time between measurements in ms

#define LDR_RAW_DARK    645   // calibrated: LDR fully covered
#define LDR_RAW_BRIGHT  3050  // calibrated: phone flashlight on the LDR

int readLdrRaw() {
  long sum = 0;
  for (int i = 0; i < LDR_SAMPLES; i++) {
    sum += analogRead(LDR_PIN);
    delay(5);
  }
  return sum / LDR_SAMPLES;
}

void setup() {
  Serial.begin(115200);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);  // full 0-3.3 V range
}

void loop() {
  int raw = readLdrRaw();
  int percent = map(raw, LDR_RAW_DARK, LDR_RAW_BRIGHT, 0, 100);
  percent = constrain(percent, 0, 100);
  Serial.printf("Raw: %d   Light: %d %%\n", raw, percent);
  delay(LDR_INTERVAL);
}
