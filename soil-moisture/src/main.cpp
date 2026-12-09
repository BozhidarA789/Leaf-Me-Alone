/*
 * main.cpp - Example usage / test program for the SoilMoisture component
 * Leaf Me Alone - Block A (Sprint 1 demo)
 *
 * Wiring (check against the pin plan in Chapter 3):
 *   Module VCC -> GPIO33 (power pin, only on during a measurement)
 *   Module GND -> GND
 *   Module A0  -> GPIO36 (ADC1_CH0)
 *   Module D0  -> not connected
 *
 * The program prints the raw value and the percentage every 10 s on the Serial Monitor.
 * Calibration: note the raw value in completely dry soil (rawDry) and in fully watered
 * soil (rawWet), using the same soil, pot and probe depth, and fill them in below.
 */
#include <Arduino.h>
#include "SoilMoisture.h"

#define SOIL_ADC_PIN    36      /* ADC1 pin from the pin plan (ADC1_CH0) */
#define SOIL_POWER_PIN  33      /* output pin from the pin plan */
#define SOIL_INTERVAL   2000   /* requirement: measure every 10 s */

#define SOIL_RAW_DRY    1141    /* TODO: replace with the measured value in completely dry soil */
#define SOIL_RAW_WET    804    /* TODO: replace with the measured value in fully watered soil */

void setup()
{
    Serial.begin(115200);
    if (!SoilMoisture_init(SOIL_ADC_PIN, SOIL_POWER_PIN, SOIL_INTERVAL)) {
        Serial.println("SoilMoisture: invalid pin or interval");
    }
    SoilMoisture_setCalibration(SOIL_RAW_DRY, SOIL_RAW_WET);
    Serial.println("Leaf Me Alone - soil moisture demo");
}

void loop()
{
    SoilMoisture_update();                  /* never blocks */

    if (SoilMoisture_isNewValue()) {
        Serial.print("Raw: ");
        Serial.print(SoilMoisture_getRaw());
        Serial.print("   Moisture: ");
        Serial.print(SoilMoisture_getPercent());
        Serial.println(" %");
    }
    /* other components (display, LED, MQTT...) can run here at the same time */
}