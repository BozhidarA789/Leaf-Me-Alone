// Copy this file to secrets.h and fill in your own values.
// secrets.h is ignored by Git (NFR2). Never commit real passwords.
#pragma once

#define WIFI_SSID "your-wifi-name"
#define WIFI_PASS "your-wifi-password"

#define MQTT_HOST "your-broker.example.com"
#define MQTT_USER "your-mqtt-user"
#define MQTT_PASS "your-mqtt-password"

static const char CA_CERT[] = R"(-----BEGIN CERTIFICATE-----
paste the CA certificate of the broker here
-----END CERTIFICATE-----
)";
