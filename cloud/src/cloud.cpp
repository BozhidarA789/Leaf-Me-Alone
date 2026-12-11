// cloud.cpp
// Sources: PubSubClient and WiFiClientSecure examples. Drafted with AI help (Claude).
#include "cloud.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "secrets.h"   // WIFI_*, MQTT_*, CA_CERT - not in Git (NFR2)

static const char *TOPIC_TELEMETRY = "leafmealone/plant1/telemetry";
static const char *TOPIC_CMD       = "leafmealone/plant1/cmd";

static WiFiClientSecure net;
static PubSubClient mqtt(net);
static CommandHandler handler = nullptr;
static unsigned long lastTry = 0;

static void onMessage(char *topic, byte *payload, unsigned int length) {
  char msg[200];
  if (length >= sizeof(msg) || handler == nullptr) return;
  memcpy(msg, payload, length);
  msg[length] = '\0';
  handler(msg);
}

void cloudInit(CommandHandler onCommand) {
  handler = onCommand;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");   // NTP (FR13)
  net.setCACert(CA_CERT);
  mqtt.setServer(MQTT_HOST, 8883);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMessage);
}

void cloudLoop(void) {
  if (mqtt.connected()) { mqtt.loop(); return; }
  if (millis() - lastTry < 5000) return;   // retry without a wait loop (NFR5)
  lastTry = millis();
  if (WiFi.status() != WL_CONNECTED) { WiFi.reconnect(); return; }
  if (mqtt.connect("leafmealone-esp32", MQTT_USER, MQTT_PASS)) {
    mqtt.subscribe(TOPIC_CMD);
  } else {
    Serial.printf("MQTT failed, state %d\n", mqtt.state());
  }
}

bool cloudIsConnected(void) { return mqtt.connected(); }

bool cloudPublish(const char *json) {
  return mqtt.connected() && mqtt.publish(TOPIC_TELEMETRY, json);
}
