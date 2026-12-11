// cloud.h - Wi-Fi, time and MQTT over TLS
#pragma once
#include <Arduino.h>

typedef void (*CommandHandler)(const char *json);

void cloudInit(CommandHandler onCommand);  // call once in setup()
void cloudLoop(void);                      // call often, handles reconnect
bool cloudIsConnected(void);
bool cloudPublish(const char *json);       // adds nothing, sends as is
