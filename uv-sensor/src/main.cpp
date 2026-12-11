#include <Arduino.h>

#define UV_PIN 36   // SIG from GUVA-S12SD (GPIO34 on the DevKit test board)

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);          // 0..4095
  analogSetAttenuation(ADC_11db);    // measure up to ~3.3 V
}

void loop() {
  long sum = 0;
  for (int i = 0; i < 20; i++) {     // average 20 readings
    sum += analogReadMilliVolts(UV_PIN);
    delay(5);
  }
  int mV = sum / 20;
  float uvIndex = mV / 100.0;        // about 0.1 V per UV index point
  Serial.printf("UV output: %d mV   UV index: %.1f\n", mV, uvIndex);
  delay(1000);
}
