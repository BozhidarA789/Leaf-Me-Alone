/*
 * SoilMoisture.h
 * Leaf Me Alone - Block A: soil moisture sensor (resistive YL-69 / FC-28 with LM393 module)
 *
 * Software component that reads the analog output (A0) of the soil moisture module,
 * averages several samples and converts the result to a percentage (0-100 %)
 * with a two-point calibration (dry soil = 0 %, fully watered soil = 100 %).
 *
 * The sensor is powered from a GPIO pin and is only switched on during a measurement,
 * to slow down corrosion of the probe.
 * All functions return immediately (no waiting loops): call SoilMoisture_update()
 * as often as possible from loop().
 */
#ifndef SOIL_MOISTURE_H
#define SOIL_MOISTURE_H

#include <stdint.h>
#include <stdbool.h>

/* Initialise the component.
 *   adcPin     : analog input pin of the sensor (must be an ADC1 pin, e.g. GPIO36)
 *   powerPin   : output pin that powers the sensor module (VCC of the module, not GPIO34-39)
 *   intervalMs : time between two measurements in ms (e.g. 10000 for 10 s)
 * Returns true if the parameters are valid. */
bool SoilMoisture_init(uint8_t adcPin, uint8_t powerPin, uint32_t intervalMs);

/* Set the calibration values (raw ADC readings, 0-4095).
 *   rawDry : reading with the probe in completely dry soil (= 0 %)
 *   rawWet : reading with the probe in fully watered soil (= 100 %) */
void SoilMoisture_setCalibration(uint16_t rawDry, uint16_t rawWet);

/* Run the measurement state machine. Call this every loop(); it never blocks. */
void SoilMoisture_update(void);

/* Returns true once after a new measurement is available. */
bool SoilMoisture_isNewValue(void);

/* Last measured value as a percentage (0-100 %). */
uint8_t SoilMoisture_getPercent(void);

/* Last averaged raw ADC value (0-4095), useful for calibration and testing. */
uint16_t SoilMoisture_getRaw(void);

#endif /* SOIL_MOISTURE_H */