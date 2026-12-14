#include <Arduino.h>

#define UV_PIN 34   // SIG from GUVA-S12SD (use 36 on the TTGO T-Display)

const char* uvLevel(float uv) {
  if (uv < 3)  return "Low";
  if (uv < 6)  return "Moderate";
  if (uv < 8)  return "High";
  if (uv < 11) return "Very high";
  return "Extreme";
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  analogReadResolution(12);          // 0..4095
  analogSetAttenuation(ADC_11db);    // measure up to ~3.3 V
  Serial.println();
  Serial.println("=== GUVA-S12SD UV sensor test ===");
  Serial.println("Reading |  Voltage  | UV index | Level      | Bar");
  Serial.println("--------+-----------+----------+------------+---------------------");
}

void loop() {
  static int count = 0;

  // Average 20 readings to smooth out noise
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogReadMilliVolts(UV_PIN);
    delay(5);
  }
  int mV = sum / 20;

  float uvIndex = mV / 100.0;        // rule of thumb for this module

  // Simple bar: one '#' per 50 mV, max 20
  char bar[21];
  int len = constrain(mV / 50, 0, 20);
  for (int i = 0; i < len; i++) bar[i] = '#';
  bar[len] = '\0';

  count++;
  Serial.printf("%7d | %6d mV | %8.1f | %-10s | %s\n",
                count, mV, uvIndex, uvLevel(uvIndex), bar);

  delay(1000);                       // one reading per second
}
