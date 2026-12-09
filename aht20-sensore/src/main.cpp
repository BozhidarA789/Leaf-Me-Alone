#include <Arduino.h>          // basic Arduino functions (Serial, delay, ...)
#include <Wire.h>             // I2C communication library
#include <Adafruit_AHTX0.h>   // library that talks to the AHT20 sensor

Adafruit_AHTX0 aht;           // object that represents our sensor

void setup() {
  Serial.begin(115200);       // start the Serial Monitor (set it to 115200 baud)
  Wire.begin(21, 22);         // start I2C: SDA = GPIO21, SCL = GPIO22

  // Try to find the sensor on the I2C bus (address 0x38)
  if (!aht.begin()) {
    // begin() returns false if the sensor does not answer
    Serial.println("AHT20 not found, check wiring");
    while (true) delay(1000); // stop here forever, nothing works without the sensor
  }
  Serial.println("AHT20 ready");
}

void loop() {
  sensors_event_t humidity, temp;   // two boxes that will hold the results

  aht.getEvent(&humidity, &temp);   // ask the sensor to measure and fill both boxes

  // Print both values; %.1f = 1 decimal, %.0f = no decimals, %% prints a % sign
  Serial.printf("Temperature: %.1f C   Humidity: %.0f %%\n",
                temp.temperature, humidity.relative_humidity);

  delay(2000);                      // wait 2 seconds before the next measurement
}
// #include <Arduino.h>
// #include <Wire.h>

// void setup() {
//   Serial.begin(115200);
//   Wire.begin(21, 22);        // SDA = GPIO21, SCL = GPIO22
//   delay(1000);
// }

// void loop() {
//   Serial.println("Scanning...");
//   int found = 0;
//   for (uint8_t a = 1; a < 127; a++) {
//     Wire.beginTransmission(a);
//     if (Wire.endTransmission() == 0) {      // 0 means a device answered
//       Serial.printf("Found device at 0x%02X\n", a);
//       found++;
//     }
//   }
//   if (found == 0) Serial.println("No I2C devices found");
//   delay(5000);
// }