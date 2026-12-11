// Leaf Me Alone - ST7789 display + button (GPIO35) demo
// Board: LilyGO TTGO T-Display (ESP32, 1.14" ST7789V, 135 x 240)
//
// What it does:
//   - Shows one plant value per screen, with its unit and what it means
//     (for example "Nutrients: 20 ppm NaCl" -> "LOW - feed the plant").
//   - Short press on the GPIO35 button: go to the next screen.
//   - Long press (> 1 s): switch automatic cycling on or off.
//   - Values are DEMO values for now. Later the sensor components call
//     setValue() with real readings; the display code does not change.

#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft;                              // pins come from platformio.ini

// ---------- Button (GPIO35) ----------
const int      BTN_PIN      = 35;          // input-only pin, pull-up is on the board
const uint32_t DEBOUNCE_MS  = 30;          // ignore contact bounce shorter than this
const uint32_t LONG_MS      = 1000;        // hold this long for a long press

enum ButtonEvent { BTN_NONE, BTN_SHORT, BTN_LONG };

ButtonEvent readButton() {
  static bool     stable     = HIGH;       // debounced state (HIGH = released)
  static bool     lastRaw    = HIGH;
  static uint32_t changedAt  = 0;
  static uint32_t pressedAt  = 0;
  static bool     longSent   = false;

  bool raw = digitalRead(BTN_PIN);
  uint32_t now = millis();

  if (raw != lastRaw) {                    // pin changed: restart debounce timer
    lastRaw = raw;
    changedAt = now;
  }
  if (now - changedAt >= DEBOUNCE_MS && raw != stable) {
    stable = raw;                          // change lasted long enough: accept it
    if (stable == LOW) {                   // pressed (active-low)
      pressedAt = now;
      longSent = false;
    } else if (!longSent) {                // released before LONG_MS
      return BTN_SHORT;
    }
  }
  if (stable == LOW && !longSent && now - pressedAt >= LONG_MS) {
    longSent = true;                       // fire once while still held
    return BTN_LONG;
  }
  return BTN_NONE;
}

// ---------- Values and their meaning ----------
struct Reading {
  const char *label;     // name on the screen
  const char *unit;      // unit after the number
  int         decimals;  // digits after the decimal point
  float       value;     // current value
  float       low;       // below this: LOW
  float       high;      // above this: HIGH
  const char *lowText;   // what LOW means for the plant
  const char *okText;
  const char *highText;
};

// Thresholds are first estimates from the research (see document, section 3).
// Tune them per plant once the real sensors are connected.
Reading readings[] = {
  // label        unit        dec  value  low    high    LOW meaning           OK meaning             HIGH meaning
  {"Nutrients",   "ppm NaCl", 0,   20,    400,   1000,  "Feed the plant",     "Nutrients OK",        "Too salty, flush soil"},
  {"Humidity",    "%",        0,   60,    40,    60,    "Air too dry",        "Air humidity OK",     "Humid, risk of mould"},
  {"Soil moisture","%",       0,   35,    30,    70,    "Water the plant",    "Soil moisture OK",    "Too wet, skip watering"},
  {"Temperature", "C",        1,   21.5,  16,    28,    "Too cold",           "Temperature OK",      "Too warm"},
};
const int NUM_SCREENS = sizeof(readings) / sizeof(readings[0]);

// Other components (sensors, MQTT) will use this to update a value.
void setValue(int index, float v) {
  if (index >= 0 && index < NUM_SCREENS) readings[index].value = v;
}

// ---------- Drawing ----------
int  screen     = 0;
bool autoCycle  = true;
const uint32_t CYCLE_MS = 5000;            // time per screen in auto mode
uint32_t lastSwitch = 0;

void drawScreen() {
  const Reading &r = readings[screen];

  // Decide the status and its colour
  const char *status; const char *meaning; uint16_t colour;
  if (r.value < r.low)       { status = "LOW";  meaning = r.lowText;  colour = TFT_ORANGE; }
  else if (r.value > r.high) { status = "HIGH"; meaning = r.highText; colour = TFT_RED;    }
  else                       { status = "OK";   meaning = r.okText;   colour = TFT_GREEN;  }

  tft.fillScreen(TFT_BLACK);

  // Top bar: project name, DEMO tag, auto/manual and screen number
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.drawString("Leaf Me Alone  DEMO", 4, 4, 2);
  tft.setTextDatum(TR_DATUM);
  String page = String(autoCycle ? "auto " : "hold ") + (screen + 1) + "/" + NUM_SCREENS;
  tft.drawString(page, tft.width() - 4, 4, 2);

  // Middle: "Label: value unit", e.g. "Nutrients: 20 ppm NaCl"
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(String(r.label) + ":", tft.width() / 2, 45, 4);
  tft.drawString(String(r.value, r.decimals) + " " + r.unit, tft.width() / 2, 75, 4);

  // Bottom: coloured status bar with the meaning
  tft.fillRect(0, 100, tft.width(), 35, colour);
  tft.setTextColor(TFT_BLACK, colour);
  tft.drawString(String(status) + " - " + meaning, tft.width() / 2, 118, 2);

  // Same line on the Serial Monitor, useful for testing without looking at the screen
  Serial.printf("%s: %.*f %s -> %s (%s)\n",
                r.label, r.decimals, r.value, r.unit, status, meaning);
  lastSwitch = millis();
}

void nextScreen() {
  screen = (screen + 1) % NUM_SCREENS;
  drawScreen();
}

// ---------- Main ----------
void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT);                 // NOT INPUT_PULLUP: GPIO35 has no internal pull-up
  tft.init();                              // also switches the backlight (GPIO4) on
  tft.setRotation(1);                      // landscape: 240 x 135
  drawScreen();
}

void loop() {
  ButtonEvent e = readButton();
  if (e == BTN_SHORT) nextScreen();
  if (e == BTN_LONG)  { autoCycle = !autoCycle; drawScreen(); }

  if (autoCycle && millis() - lastSwitch >= CYCLE_MS) nextScreen();
}
