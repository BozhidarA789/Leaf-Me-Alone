// Leaf Me Alone - all sensors + ST7789 display + button (GPIO25)
// Board: LilyGO TTGO T-Display (ESP32, 1.14" ST7789V, 135 x 240)
//
// Combines the branches:
//   soil_moisture : SoilMoisture component (A0 -> GPIO36, power -> GPIO33)
//   scd30-sensor  : SCD30 CO2 + temperature + humidity (I2C SDA 26, SCL 27)
//   aht20-only    : AHT20 temperature + humidity (own I2C bus: SDA 13, SCL 15)
//   UV_sensor     : GUVA-S12SD UV sensor (SIG -> GPIO37)
//   tds-sensor    : analog TDS meter (signal -> GPIO32)
//   Light_sensor  : LDR voltage divider (middle -> GPIO39)
//   Display       : ST7789 screens + button (moved to GPIO25)
//
// Display:
//   - One plant value per screen, with its unit and what it means.
//   - Short press on GPIO25: next screen. Long press (> 1 s): auto cycling on/off.
// Serial Monitor (115200): one line with all values every SENSOR_INTERVAL ms.
//
// Nothing in loop() blocks for long, so the button stays responsive.

#include <Arduino.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include "SparkFun_SCD30_Arduino_Library.h"
#include <Adafruit_AHTX0.h>
#include <algorithm>
#include "SoilMoisture.h"

TFT_eSPI       tft;                        // pins come from platformio.ini
SCD30          scd30;
Adafruit_AHTX0 aht;

const uint32_t SENSOR_INTERVAL = 2000;     // LDR + UV + AHT20 + Serial print every 2 s

// ---------- Soil moisture (soil_moisture branch) ----------
#define SOIL_ADC_PIN    36
#define SOIL_POWER_PIN  33
#define SOIL_INTERVAL   2000
#define SOIL_RAW_DRY    1141               // calibrated: completely dry soil
#define SOIL_RAW_WET    804                // calibrated: fully watered soil

// ---------- SCD30 (scd30-sensor branch) ----------
const int      SCD_SDA       = 26;
const int      SCD_SCL       = 27;
const uint32_t SCD_I2C_HZ    = 50000;     // SCD30 uses clock stretching: keep I2C slow
const uint32_t SCD_POLL_MS   = 500;       // ask "data ready?" every 0.5 s
const uint32_t SCD_RETRY_MS  = 5000;      // if not found, try again every 5 s
bool scdOk = false;

// Tries to start the SCD30; it needs about 2 s after power-up before it answers.
void startScd30() {
  scdOk = scd30.begin(Wire);
  if (scdOk) scd30.setMeasurementInterval(2);   // new measurement every 2 s
  Serial.println(scdOk ? "SCD30 ready" : "SCD30 not found, check wiring (SDA 26, SCL 27)");
}

// ---------- AHT20 (aht20-only branch) ----------
// Uses the second I2C bus (Wire1) on its own pins, so GPIO26/27 stay for the SCD30.
const int AHT_SDA   = 13;
const int AHT_SCL   = 15;
bool     ahtOk      = false;
uint32_t ahtRetryMs = 0;

void startAht20() {
  ahtOk = aht.begin(&Wire1);
  ahtRetryMs = millis();
  Serial.println(ahtOk ? "AHT20 ready" : "AHT20 not found, check wiring (SDA 13, SCL 15)");
}

// ---------- UV sensor (UV_sensor branch, GUVA-S12SD) ----------
#define UV_PIN       37                    // SIG, ADC1 input-only pin
#define UV_SAMPLES   20

float uvMilliVolts = 0;

float readUvIndex() {                      // about 20 ms
  long sum = 0;
  for (int i = 0; i < UV_SAMPLES; i++) {
    sum += analogReadMilliVolts(UV_PIN);
    delay(1);
  }
  uvMilliVolts = sum / UV_SAMPLES;
  return uvMilliVolts / 100.0;             // rule of thumb for this module
}

const char *uvLevel(float uv) {
  if (uv < 3)  return "Low";
  if (uv < 6)  return "Moderate";
  if (uv < 8)  return "High";
  if (uv < 11) return "Very high";
  return "Extreme";
}

// ---------- TDS (tds-sensor branch) ----------
const int   TDS_PIN         = 32;          // ADC1 pin, keeps working with Wi-Fi on
const int   TDS_SAMPLES     = 30;          // readings per measurement
const int   TDS_SAMPLE_MS   = 40;          // 30 x 40 ms = about 1.2 s per measurement
const float WATER_TEMP_C    = 22.0;        // fixed water temperature for now

// Converts the sensor voltage to TDS in ppm, corrected to 25 degrees C
// (DFRobot SEN0244 formula).
float toTDS(float voltage) {
  float compensation = 1.0 + 0.02 * (WATER_TEMP_C - 25.0);
  float v = voltage / compensation;
  return (133.42 * v * v * v - 255.86 * v * v + 857.39 * v) * 0.5;
}

// Non-blocking version of readVoltage(): takes one sample every TDS_SAMPLE_MS.
// After TDS_SAMPLES samples it stores the median (ignores spikes) and returns true.
float tdsVoltage = 0;
float tdsPpm     = 0;

bool updateTds() {
  static int      readings[TDS_SAMPLES];
  static int      count  = 0;
  static uint32_t lastMs = 0;

  if (millis() - lastMs < TDS_SAMPLE_MS) return false;
  lastMs = millis();
  readings[count++] = analogReadMilliVolts(TDS_PIN);
  if (count < TDS_SAMPLES) return false;

  count = 0;
  std::sort(readings, readings + TDS_SAMPLES);
  tdsVoltage = readings[TDS_SAMPLES / 2] / 1000.0;
  tdsPpm     = toTDS(tdsVoltage);
  return true;
}

// ---------- Light sensor (LDR) ----------
#define LDR_PIN         39                 // middle of the divider (ADC1_CH3)
#define LDR_SAMPLES     10                 // number of readings that are averaged
#define LDR_RAW_DARK    645                // calibrated: LDR fully covered
#define LDR_RAW_BRIGHT  3050               // calibrated: phone flashlight on the LDR

int readLdrRaw() {                         // about 50 ms, short enough for the button
  long sum = 0;
  for (int i = 0; i < LDR_SAMPLES; i++) {
    sum += analogRead(LDR_PIN);
    delay(5);
  }
  return sum / LDR_SAMPLES;
}

// ---------- Button (GPIO25) ----------
const int      BTN_PIN      = 25;          // button between GPIO25 and GND, internal pull-up
const uint32_t DEBOUNCE_MS  = 30;
const uint32_t LONG_MS      = 1000;

enum ButtonEvent { BTN_NONE, BTN_SHORT, BTN_LONG };

ButtonEvent readButton() {
  static bool     stable     = HIGH;       // debounced state (HIGH = released)
  static bool     lastRaw    = HIGH;
  static uint32_t changedAt  = 0;
  static uint32_t pressedAt  = 0;
  static bool     longSent   = false;

  bool raw = digitalRead(BTN_PIN);
  uint32_t now = millis();

  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = now;
  }
  if (now - changedAt >= DEBOUNCE_MS && raw != stable) {
    stable = raw;
    if (stable == LOW) {
      pressedAt = now;
      longSent = false;
    } else if (!longSent) {
      return BTN_SHORT;
    }
  }
  if (stable == LOW && !longSent && now - pressedAt >= LONG_MS) {
    longSent = true;
    return BTN_LONG;
  }
  return BTN_NONE;
}

// ---------- Values and their meaning ----------
struct Reading {
  const char *label;
  const char *unit;
  int         decimals;
  float       value;
  float       low;       // below this: LOW
  float       high;      // above this: HIGH
  const char *lowText;
  const char *okText;
  const char *highText;
  bool        valid;     // false until the sensor gave a first reading
};

enum { IDX_NUTRIENTS, IDX_HUMIDITY, IDX_SOIL, IDX_TEMP, IDX_LIGHT, IDX_CO2,
       IDX_AHT_TEMP, IDX_AHT_HUM, IDX_UV };

Reading readings[] = {
  // label          unit        dec value low   high   LOW meaning          OK meaning           HIGH meaning
  {"Nutrients",     "ppm NaCl", 0,  0,    400,  1000,  "Feed the plant",    "Nutrients OK",      "Too salty, flush soil", false},
  {"Hum SCD30",     "%",        0,  0,    40,   60,    "Air too dry",       "Air humidity OK",   "Humid, risk of mould",  false},
  {"Soil moisture", "%",        0,  0,    30,   70,    "Water the plant",   "Soil moisture OK",  "Too wet, skip watering",false},
  {"Temp SCD30",    "C",        1,  0,    16,   28,    "Too cold",          "Temperature OK",    "Too warm",              false},
  {"Light",         "%",        0,  0,    20,   90,    "Too dark",          "Light OK",          "Very bright",           false},
  {"CO2",           "ppm",      0,  0,    350,  1500,  "CO2 low",           "CO2 OK",            "Ventilate the room",    false},
  {"Temp AHT20",    "C",        1,  0,    16,   28,    "Too cold",          "Temperature OK",    "Too warm",              false},
  {"Hum AHT20",     "%",        0,  0,    40,   60,    "Air too dry",       "Air humidity OK",   "Humid, risk of mould",  false},
  {"UV index",      "",         1,  0,    -1,   8,     "",                  "UV level OK",       "Very high UV",          false},
};
const int NUM_SCREENS = sizeof(readings) / sizeof(readings[0]);

int  screen     = 0;
bool autoCycle  = true;
const uint32_t CYCLE_MS = 5000;
uint32_t lastSwitch = 0;

void drawScreen() {
  const Reading &r = readings[screen];

  const char *status; const char *meaning; uint16_t colour;
  if (!r.valid)              { status = "--";   meaning = "No reading yet"; colour = TFT_DARKGREY; }
  else if (r.value < r.low)  { status = "LOW";  meaning = r.lowText;  colour = TFT_ORANGE; }
  else if (r.value > r.high) { status = "HIGH"; meaning = r.highText; colour = TFT_RED;    }
  else                       { status = "OK";   meaning = r.okText;   colour = TFT_GREEN;  }

  tft.fillScreen(TFT_BLACK);

  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.drawString("Leaf Me Alone", 4, 4, 2);
  tft.setTextDatum(TR_DATUM);
  String page = String(autoCycle ? "auto " : "hold ") + (screen + 1) + "/" + NUM_SCREENS;
  tft.drawString(page, tft.width() - 4, 4, 2);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(String(r.label) + ":", tft.width() / 2, 45, 4);
  String val = r.valid ? String(r.value, r.decimals) + " " + r.unit : String("--");
  tft.drawString(val, tft.width() / 2, 75, 4);

  tft.fillRect(0, 100, tft.width(), 35, colour);
  tft.setTextColor(TFT_BLACK, colour);
  tft.drawString(String(status) + " - " + meaning, tft.width() / 2, 118, 2);
}

// Stores a new value; redraws only if that value is on the screen right now.
void setValue(int index, float v) {
  if (index < 0 || index >= NUM_SCREENS) return;
  readings[index].value = v;
  readings[index].valid = true;
  if (index == screen) drawScreen();
}

void nextScreen() {
  screen = (screen + 1) % NUM_SCREENS;
  drawScreen();
  lastSwitch = millis();
}

void printAll() {
  Serial.printf("SCD30: %.0f ppm %.1f C %.0f %% | AHT20: %.1f C %.0f %% | "
                "Soil: %u %% (raw %u) | TDS: %.0f ppm (%.3f V) | Light: %.0f %% | "
                "UV: %.1f %s (%.0f mV)\n",
                readings[IDX_CO2].value, readings[IDX_TEMP].value, readings[IDX_HUMIDITY].value,
                readings[IDX_AHT_TEMP].value, readings[IDX_AHT_HUM].value,
                SoilMoisture_getPercent(), SoilMoisture_getRaw(),
                tdsPpm, tdsVoltage, readings[IDX_LIGHT].value,
                readings[IDX_UV].value, uvLevel(readings[IDX_UV].value), uvMilliVolts);
}

// ---------- Main ----------
void setup() {
  Serial.begin(115200);
  Serial.println("Leaf Me Alone - combined sensors");

  // Display + button
  pinMode(BTN_PIN, INPUT_PULLUP);          // released = HIGH, pressed = LOW
  tft.init();
  tft.setRotation(1);                      // landscape: 240 x 135

  // ADC (12 bit, full 0-3.3 V range on every analog pin)
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
  analogSetPinAttenuation(TDS_PIN, ADC_11db);
  analogSetPinAttenuation(UV_PIN, ADC_11db);

  // Soil moisture
  if (!SoilMoisture_init(SOIL_ADC_PIN, SOIL_POWER_PIN, SOIL_INTERVAL)) {
    Serial.println("SoilMoisture: invalid pin or interval");
  }
  SoilMoisture_setCalibration(SOIL_RAW_DRY, SOIL_RAW_WET);

  // SCD30 (do not stop the program if it is missing, the other sensors still work)
  Wire.begin(SCD_SDA, SCD_SCL, SCD_I2C_HZ);
  Wire.setTimeOut(200);
  delay(2000);                             // SCD30 start-up time
  startScd30();
  Wire1.begin(AHT_SDA, AHT_SCL);           // second I2C bus for the AHT20
  startAht20();

  drawScreen();
  lastSwitch = millis();
}

void loop() {
  // Button
  ButtonEvent e = readButton();
  if (e == BTN_SHORT) nextScreen();
  if (e == BTN_LONG)  { autoCycle = !autoCycle; drawScreen(); lastSwitch = millis(); }
  if (autoCycle && millis() - lastSwitch >= CYCLE_MS) nextScreen();

  // Soil moisture (non-blocking state machine)
  SoilMoisture_update();
  if (SoilMoisture_isNewValue()) setValue(IDX_SOIL, SoilMoisture_getPercent());

  // TDS (non-blocking, new value about every 1.2 s)
  if (updateTds()) setValue(IDX_NUTRIENTS, tdsPpm);

  // SCD30: read when a new measurement is ready; retry if it was not found
  static uint32_t lastScdMs = 0;
  if (scdOk && millis() - lastScdMs >= SCD_POLL_MS) {
    lastScdMs = millis();
    if (scd30.dataAvailable()) {
      setValue(IDX_CO2,      scd30.getCO2());
      setValue(IDX_TEMP,     scd30.getTemperature());
      setValue(IDX_HUMIDITY, scd30.getHumidity());
    }
  } else if (!scdOk && millis() - lastScdMs >= SCD_RETRY_MS) {
    lastScdMs = millis();
    startScd30();
  }

  // LDR + Serial line every SENSOR_INTERVAL
  static uint32_t lastSensorMs = 0;
  if (millis() - lastSensorMs >= SENSOR_INTERVAL) {
    lastSensorMs = millis();

    int raw = readLdrRaw();
    int percent = constrain(map(raw, LDR_RAW_DARK, LDR_RAW_BRIGHT, 0, 100), 0, 100);
    setValue(IDX_LIGHT, percent);

    setValue(IDX_UV, readUvIndex());

    if (ahtOk) {
      sensors_event_t humidity, temp;
      aht.getEvent(&humidity, &temp);
      setValue(IDX_AHT_TEMP, temp.temperature);
      setValue(IDX_AHT_HUM,  humidity.relative_humidity);
    } else if (millis() - ahtRetryMs >= SCD_RETRY_MS) {
      startAht20();                        // retry every 5 s until it is found
    }

    printAll();
  }
}
