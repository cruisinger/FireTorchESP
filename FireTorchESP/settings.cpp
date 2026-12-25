#include "settings.h"
#include "leds.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>

static const uint32_t MAGIC = 0x46543031;   // "FT01", change it when Settings changes
static const uint32_t SAVE_DELAY_MS = 5000; // protects the flash when a slider is moved

struct Stored {
  uint32_t magic;
  Settings settings;
  EffectParams params[EFFECT_COUNT];
  uint32_t checksum;
};
static Stored stored;

Settings settings;
static bool dirty = false;
static uint32_t changedAt = 0;

static uint32_t checksum(const Stored &s) {
  const uint8_t *bytes = (const uint8_t *)&s;
  uint32_t hash = 2166136261UL;             // FNV-1a
  for (size_t i = 0; i < offsetof(Stored, checksum); i++) hash = (hash ^ bytes[i]) * 16777619UL;
  return hash;
}

void copyText(char *target, size_t size, const char *source) {
  strncpy(target, source, size - 1);
  target[size - 1] = '\0';
}

void setBrightness(long value) { settings.brightness = constrain(value, 0L, 255L); }
void setPowerLimit(long value) { settings.powerLimitMa = constrain(value, (long)MIN_POWER_MA, (long)MAX_POWER_MA); }

bool setTorchSize(long ledsPerWinding, long windings) {
  if (!ledsSetSize(ledsPerWinding, windings)) return false;
  settings.ledsPerWinding = matrixWidth;
  settings.windings = matrixHeight;
  effectSetParam("eyewidth", fx.eyeWidth);  // the limits depend on the size
  effectSetParam("eyespace", fx.eyeSpace);
  effectRestart();
  return true;
}

void settingsBegin() {
  EEPROM.begin(sizeof(Stored));
  EEPROM.get(0, stored);
  if (stored.magic == MAGIC && stored.checksum == checksum(stored) && stored.settings.effect < EFFECT_COUNT &&
      ledsSizeValid(stored.settings.ledsPerWinding, stored.settings.windings)) {
    settings = stored.settings;
    memcpy(effectParams, stored.params, sizeof(effectParams));
    fx = effectParams[0];                   // effectSelect() stores it again
    effectSelect(settings.effect);
    setTorchSize(settings.ledsPerWinding, settings.windings);
    return;
  }
  effectsLoadDefaults();
  memset(&settings, 0, sizeof(settings));
  settings.effect = DEFAULT_EFFECT;
  settings.brightness = DEFAULT_BRIGHTNESS;
  settings.powerLimitMa = DEFAULT_POWER_MA;
  settings.mqttPort = MQTT_DEFAULT_PORT;
  effectSelect(settings.effect);
  setTorchSize(DEFAULT_LEDS_PER_WINDING, DEFAULT_WINDINGS);
}

void settingsChanged() {
  dirty = true;
  changedAt = millis();
}

void settingsLoop() {
  if (dirty && millis() - changedAt > SAVE_DELAY_MS) settingsSaveNow();
}

void settingsSaveNow() {
  dirty = false;
  if (effectCurrent() != 0) settings.effect = effectCurrent();   // the torch should not start dark
  effectStoreParams();
  memset(&stored, 0, sizeof(stored));
  stored.magic = MAGIC;
  stored.settings = settings;
  memcpy(stored.params, effectParams, sizeof(effectParams));
  stored.checksum = checksum(stored);
  EEPROM.put(0, stored);                    // only writes to flash if something changed
  if (!EEPROM.commit()) Serial.println(F("Saving the settings failed"));
}
