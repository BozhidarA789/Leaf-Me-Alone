// TDS test program. Drafted with AI help (Claude).
#include <Arduino.h>

const int TDS_PIN = 32;           // signal (purple wire), ADC1 so it works with Wi-Fi on
const float TEMPERATURE = 22.0;   // room temperature in °C

char sample = 'A';   // A = distilled water, B = soil water, C = tap water

float readVoltage() {
  const int N = 30;
  int s[N];
  for (int i = 0; i < N; i++) {
    s[i] = analogReadMilliVolts(TDS_PIN);
    delay(40);
  }
  for (int i = 0; i < N - 1; i++) {
    for (int j = i + 1; j < N; j++) {
      if (s[j] < s[i]) { int t = s[i]; s[i] = s[j]; s[j] = t; }
    }
  }
  return s[N / 2] / 1000.0;   // middle value, in volts
}

// Conversion formula and temperature compensation from the DFRobot TDS wiki (SEN0244):
// https://wiki.dfrobot.com/Gravity__Analog_TDS_Sensor___Meter_For_Arduino_SKU__SEN0244
float toTDS(float voltage) {
  float comp = 1.0 + 0.02 * (TEMPERATURE - 25.0);
  float v = voltage / comp;
  return (133.42 * v * v * v - 255.86 * v * v + 857.39 * v) * 0.5;
}

void setup() {
  Serial.begin(115200);
  Serial.println("# Type A, B or C to choose the sample");
  Serial.println("time_s,sample,voltage_V,tds_ppm");
}

void loop() {
  if (Serial.available()) {
    char c = toupper(Serial.read());
    if (c == 'A' || c == 'B' || c == 'C') {
      sample = c;
      Serial.printf("# sample set to %c\n", sample);
    }
  }
  float v = readVoltage();
  Serial.printf("%lu,%c,%.3f,%.0f\n", millis() / 1000, sample, v, toTDS(v));
}
