/*
 * SoilMoisture.cpp
 * Leaf Me Alone - Block A: implementation of the soil moisture component.
 * See SoilMoisture.h for the API description.
 */
#include <Arduino.h>
#include "SoilMoisture.h"

#define SOIL_POWER_ON_DELAY_MS  100   /* time for the module output to settle after power on */
#define SOIL_NUM_SAMPLES        10   /* number of ADC samples that are averaged */
#define SOIL_ADC_MAX            4095 /* 12-bit ADC of the ESP32 */

/* States of the measurement state machine */
typedef enum {
    SOIL_STATE_IDLE,      /* sensor off, waiting for the next measurement */
    SOIL_STATE_POWERED    /* sensor on, waiting until the output is stable */
} SoilState;

/* All variables that must be remembered between function calls */
typedef struct {
    uint8_t   adcPin;
    uint8_t   powerPin;
    uint32_t  intervalMs;
    uint16_t  rawDry;
    uint16_t  rawWet;
    SoilState state;
    uint32_t  lastMeasurementMs;
    uint32_t  powerOnMs;
    uint16_t  raw;
    uint8_t   percent;
    bool      newValue;
    bool      firstMeasurement;
} SoilMoisture;

static SoilMoisture soil;

/* Convert a raw reading to 0-100 % using the two calibration points
 * (dry soil = 0 %, wet soil = 100 %). map() handles both directions
 * (dry reading higher or lower than wet reading); constrain() limits the result. */
static uint8_t SoilMoisture_rawToPercent(uint16_t raw)
{
    if (soil.rawDry == soil.rawWet) {
        return 0;                                   /* invalid calibration */
    }
    long pct = map((long)raw, (long)soil.rawDry, (long)soil.rawWet, 0L, 100L);
    return (uint8_t)constrain(pct, 0L, 100L);
}

bool SoilMoisture_init(uint8_t adcPin, uint8_t powerPin, uint32_t intervalMs)
{
    /* Only ADC1 pins (GPIO32-39) can be used while Wi-Fi is active, e.g. GPIO36 */
    if (adcPin < 32 || adcPin > 39 || intervalMs < SOIL_POWER_ON_DELAY_MS) {
        return false;
    }
    /* GPIO34-39 are input-only, so they cannot power the sensor */
    if (powerPin >= 34 && powerPin <= 39) {
        return false;
    }
    soil.adcPin            = adcPin;
    soil.powerPin          = powerPin;
    soil.intervalMs        = intervalMs;
    soil.rawDry            = SOIL_ADC_MAX;  /* default, replace with SoilMoisture_setCalibration() */
    soil.rawWet            = 1500;          /* default, replace with SoilMoisture_setCalibration() */
    soil.state             = SOIL_STATE_IDLE;
    soil.lastMeasurementMs = 0;
    soil.raw               = 0;
    soil.percent           = 0;
    soil.newValue          = false;
    soil.firstMeasurement  = true;

    pinMode(soil.powerPin, OUTPUT);
    digitalWrite(soil.powerPin, LOW);       /* sensor off: protects the probe */
    analogReadResolution(12);               /* 0-4095 */
    analogSetPinAttenuation(soil.adcPin, ADC_11db); /* input range up to about 3.1 V */
    return true;
}

void SoilMoisture_setCalibration(uint16_t rawDry, uint16_t rawWet)
{
    soil.rawDry = rawDry;
    soil.rawWet = rawWet;
}

void SoilMoisture_update(void)
{
    uint32_t now = millis();

    switch (soil.state) {
    case SOIL_STATE_IDLE:
        /* Start a new measurement when the interval has passed (or at start-up) */
        if (soil.firstMeasurement || (now - soil.lastMeasurementMs >= soil.intervalMs)) {
            digitalWrite(soil.powerPin, HIGH);  /* switch the sensor on */
            soil.powerOnMs = now;
            soil.state = SOIL_STATE_POWERED;
        }
        break;

    case SOIL_STATE_POWERED:
        /* Wait (without blocking) until the output of the module is stable */
        if (now - soil.powerOnMs >= SOIL_POWER_ON_DELAY_MS) {
            uint32_t sum = 0;
            for (uint8_t i = 0; i < SOIL_NUM_SAMPLES; i++) {
                sum += analogRead(soil.adcPin);  /* each read takes only a few microseconds */
            }
            digitalWrite(soil.powerPin, LOW);   /* switch the sensor off again */

            soil.raw               = (uint16_t)(sum / SOIL_NUM_SAMPLES);
            soil.percent           = SoilMoisture_rawToPercent(soil.raw);
            soil.newValue          = true;
            soil.firstMeasurement  = false;
            soil.lastMeasurementMs = soil.powerOnMs;
            soil.state             = SOIL_STATE_IDLE;
        }
        break;
    }
}

bool SoilMoisture_isNewValue(void)
{
    bool result = soil.newValue;
    soil.newValue = false;                      /* report each new value only once */
    return result;
}

uint8_t SoilMoisture_getPercent(void)
{
    return soil.percent;
}

uint16_t SoilMoisture_getRaw(void)
{
    return soil.raw;
}