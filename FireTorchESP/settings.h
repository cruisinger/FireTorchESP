// Settings and effect parameters that survive a restart (EEPROM emulation, works on ESP8266 and ESP32).
#pragma once
#include <stddef.h>
#include "effects.h"

struct Settings {
  uint8_t      effect;            // last effect other than "Off"
  uint8_t      brightness;
  uint16_t     powerLimitMa;
  uint8_t      ledsPerWinding, windings;
  char         mqttServer[41];    // empty = MQTT off
  uint16_t     mqttPort;
  char         mqttUser[33];
  char         mqttPassword[65];
};

extern Settings settings;

void settingsBegin();
void settingsChanged();           // saves a few seconds after the last change
void settingsLoop();
void settingsSaveNow();
void setBrightness(long value);
void setPowerLimit(long value);
bool setTorchSize(long ledsPerWinding, long windings);  // false if not possible
void copyText(char *target, size_t size, const char *source);  // always terminates
