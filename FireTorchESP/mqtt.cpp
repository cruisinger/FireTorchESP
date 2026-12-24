#include "mqtt.h"
#include "config.h"
#include "platform.h"
#include "settings.h"
#include <PubSubClient.h>

static const uint32_t RETRY_MIN_MS = 5000, RETRY_MAX_MS = 60000;

static WiFiClient network;
static PubSubClient client(network);
static uint32_t lastAttempt = 0, retryMs = 0;
static int publishedEffect = -1;

static void onMessage(char *topic, byte *payload, unsigned int length) {
  const size_t prefix = strlen(MQTT_TOPIC_CMND);
  if (strncmp(topic, MQTT_TOPIC_CMND, prefix) != 0) return;
  const char *name = topic + prefix;

  char text[12];
  if (length == 0 || length >= sizeof(text)) return;
  memcpy(text, payload, length);
  text[length] = '\0';
  char *end;
  const long value = strtol(text, &end, 10);
  if (end == text) return;                  // not a number

  if (!strcmp(name, "prg")) {
    if (value < 0 || value >= EFFECT_COUNT) return;
    effectSelect(value);
  } else if (!strcmp(name, "bright")) {
    setBrightness(value);
  } else if (!strcmp(name, "powcap")) {
    setPowerLimit(value);
  } else if (!effectSetParam(name, value)) {
    return;
  }
  settingsChanged();
}

void mqttBegin() {
  client.disconnect();
  client.setServer(settings.mqttServer, settings.mqttPort);
  client.setCallback(onMessage);
  client.setSocketTimeout(2);               // seconds
#if defined(ESP8266)
  network.setTimeout(1000);                 // ms, an unreachable server must not stop the fire for long
#endif
  retryMs = 0;
}

bool mqttConnected() { return client.connected(); }

static void connect() {
  char id[24];
  snprintf(id, sizeof(id), "FireTorchESP-%06x", (unsigned)chipId());
  const bool login = settings.mqttUser[0] != '\0';
  if (client.connect(id, login ? settings.mqttUser : nullptr, login ? settings.mqttPassword : nullptr)) {
    client.subscribe(MQTT_TOPIC_CMND "+");
    publishedEffect = -1;
    retryMs = 0;
    Serial.println(F("MQTT connected"));
  } else {
    retryMs = retryMs ? min(retryMs * 2, RETRY_MAX_MS) : RETRY_MIN_MS;
    Serial.printf("MQTT failed, state %d, next attempt in %u s\n", client.state(), (unsigned)(retryMs / 1000));
  }
  lastAttempt = millis();
}

void mqttLoop() {
  if (settings.mqttServer[0] == '\0' || WiFi.status() != WL_CONNECTED) return;
  if (!client.loop()) {
    if (millis() - lastAttempt >= retryMs) connect();
    return;
  }
  if (publishedEffect != effectCurrent()) {
    char text[4];
    snprintf(text, sizeof(text), "%u", effectCurrent());
    if (client.publish(MQTT_TOPIC_STATE, text)) publishedEffect = effectCurrent();
  }
}
