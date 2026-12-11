#include <time.h>
#include "cloud.h"

static void onCommand(const char *json) { Serial.println(json); }

void setup() {
  Serial.begin(115200);
  cloudInit(onCommand);
}

void loop() {
  static unsigned long last = 0;
  cloudLoop();
  if (millis() - last >= 60000) {          // FR12
    last = millis();
    char json[128];
    snprintf(json, sizeof(json),
             "{\"ts\":%ld,\"light\":%d,\"uv\":%.1f,\"state\":\"%s\"}",
             (long)time(nullptr), 55, 0.4, "happy");   // test values
    cloudPublish(json);
  }
}
