// FireTorchESP: LED torch with many more effects for ESP8266 and WS2812B.
// Settings for your hardware are in config.h, how to add an effect is in effects.h.
#include "config.h"
#include "platform.h"
#include "leds.h"
#include "effects.h"
#include "settings.h"
#include "mqtt.h"
#include "web.h"
#include <WiFiManager.h>
#include <ArduinoOTA.h>

#if defined(ESP8266)
ADC_MODE(ADC_VCC);                          // supply voltage for the web interface, A0 stays unused
#endif

static WiFiManager wifiManager;
static WiFiManagerParameter portalMqttServer("server", "MQTT server (optional)", "", sizeof(settings.mqttServer) - 1);
static bool networkReady = false;

static volatile bool effectButtonPressed = false;

// Interrupt routines have to be in RAM, otherwise the ESP8266 crashes at boot.
void IRAM_ATTR onEffectButton() { effectButtonPressed = true; }

void eraseWlanAndRestart() {
  Serial.println(F("Erasing WiFi credentials"));
  wifiManager.resetSettings();
  delay(200);
  ESP.restart();
}

static void savePortalSettings() {
  copyText(settings.mqttServer, sizeof(settings.mqttServer), portalMqttServer.getValue());
  settingsSaveNow();
}

static void startNetworkServices() {
  networkReady = true;
  Serial.print(F("Web interface: http://"));
  Serial.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP() : WiFi.softAPIP());
  ArduinoOTA.setHostname(HOST_NAME);
  if (strlen(OTA_PASSWORD)) ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.begin();                       // also starts mDNS: http://led-fackel.local
  MDNS.addService("http", "tcp", 80);
  webBegin();
  mqttBegin();
}

static void networkBegin() {
  setHostName(HOST_NAME);
  portalMqttServer.setValue(settings.mqttServer, sizeof(settings.mqttServer) - 1);
  wifiManager.addParameter(&portalMqttServer);
  wifiManager.setSaveConfigCallback(savePortalSettings);
  wifiManager.setSaveParamsCallback(savePortalSettings);
  wifiManager.setConnectTimeout(15);
  wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
  wifiManager.setConfigPortalBlocking(false);   // the torch burns while the portal is open
  if (wifiManager.autoConnect(PORTAL_SSID, AP_PASSWORD)) startNetworkServices();
}

static void networkLoop() {
  if (networkReady) {
    ArduinoOTA.handle();
    webLoop();
    mqttLoop();
    return;
  }
  wifiManager.process();
  if (wifiManager.getConfigPortalActive()) return;
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("No WiFi configured, starting own access point"));
    WiFi.mode(WIFI_AP);
    WiFi.softAP(FALLBACK_SSID, AP_PASSWORD);
  }
  startNetworkServices();
}

static void buttonLoop() {
  static uint32_t lastPress = 0, wlanDownSince = 0;
  if (effectButtonPressed) {
    effectButtonPressed = false;
    if (millis() - lastPress > 200) {       // debounce
      const uint8_t next = effectCurrent() + 1;
      effectSelect(next < EFFECT_COUNT ? next : 1);
      settingsChanged();
    }
    lastPress = millis();
  }
  if (digitalRead(WLAN_BUTTON) == HIGH) {
    wlanDownSince = 0;
  } else if (wlanDownSince == 0) {
    wlanDownSince = millis() | 1;
  } else if (millis() - wlanDownSince > WLAN_BUTTON_HOLD_MS) {
    eraseWlanAndRestart();
  }
}

void setup() {
  Serial.begin(115200);
  random16_set_seed(hardwareRandom());
  ledsBegin();
  settingsBegin();

  pinMode(EFFECT_BUTTON, INPUT_PULLUP);
  pinMode(WLAN_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(EFFECT_BUTTON), onEffectButton, FALLING);

  networkBegin();
}

void loop() {
  networkLoop();
  buttonLoop();
  settingsLoop();
  if (effectLoop(millis())) ledsShow(settings.brightness, settings.powerLimitMa);
}
