
#include <Arduino.h>
#include <Wire.h>
#include "SparkFun_SCD30_Arduino_Library.h"

SCD30 scd30;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== SCD30 test ===");

  Wire.begin(21, 22, 50000);  
  Wire.setTimeOut(200);

  delay(2000);

  while (!scd30.begin(Wire)) {
    Serial.println("SCD30 not found - check wiring. Retrying...");
    delay(2000);
  }
  Serial.println("SCD30 found!");

  scd30.setMeasurementInterval(2);
}

void loop() {
  if (scd30.dataAvailable()) {
    Serial.printf("CO2: %u ppm | Temp: %.2f C | Humidity: %.2f %%\n",
                  scd30.getCO2(), scd30.getTemperature(), scd30.getHumidity());
  }
  delay(500);
}
