// Effect registry. To add an effect: write a step function in effects_*.cpp,
// declare it here and append one line to the table in effects.cpp.
#pragma once
#include <stdint.h>

struct EffectParams {
  uint8_t  red, green, blue;
  uint16_t speed;                 // ms per step, smaller is faster
  uint16_t eyeWidth, eyeSpace;    // LEDs
  uint8_t  fade;                  // 0 or 1
  uint8_t  fadeSpeed;             // 1-255
  uint16_t flashes, delay, pause; // count, ms, ms
  uint8_t  fc1, fc2, fc3, fc4;    // fire: hue divider, saturation, brightness limit, brightness slope
};

// Which parameters an effect uses. The web interface only shows these.
enum : uint16_t {
  USES_COLOR = 1, USES_SPEED = 2, USES_EYE = 4, USES_EYESPACE = 8, USES_FADE = 16,
  USES_FADESPEED = 32, USES_FLASHES = 64, USES_STROBE = 128, USES_FIRE = 256
};

// Draws the next step and returns the time in ms until the following one.
// Must not block: WiFi, web server and MQTT run in between.
typedef uint16_t (*EffectStep)();

struct Effect {
  const char  *name;
  EffectStep   step;
  uint16_t     uses;
  EffectParams defaults;
};

const uint8_t EFFECT_COUNT = 31;
extern const Effect effects[EFFECT_COUNT];

extern EffectParams fx;           // parameters of the running effect
extern EffectParams effectParams[EFFECT_COUNT];  // your parameters of every effect
extern bool fxStart;              // true during the first step after an effect change

void effectsLoadDefaults();                   // all effects
void effectSelect(uint8_t number);            // continues with your last parameters of the effect
void effectResetParams();                     // only the running effect
void effectStoreParams();                     // copies fx to effectParams
void effectRestart();
uint8_t effectCurrent();
bool effectLoop(uint32_t now);                // true if a new frame has to be shown
bool effectSetParam(const char *name, long value);  // false if the name is unknown

// effects_strip.cpp
uint16_t fxOff(); uint16_t fxColorWipe(); uint16_t fxCyclonBounce(); uint16_t fxFadeInOut();
uint16_t fxHalloweenEyes(); uint16_t fxMeteorRain(); uint16_t fxNewKitt(); uint16_t fxRainbowCycle();
uint16_t fxRgbLoop(); uint16_t fxRunningLights(); uint16_t fxSnowSparkle(); uint16_t fxSparkle();
uint16_t fxStrobe(); uint16_t fxTheaterChase(); uint16_t fxTheaterChaseRainbow();
uint16_t fxTwinkleRandom(); uint16_t fxTwinkle(); uint16_t fxSolid();
// effects_fire.cpp
uint16_t fxFiretorch();
// effects_matrix.cpp
uint16_t fxDots1(); uint16_t fxDots2(); uint16_t fxSlowMandala(); uint16_t fxSlowMandala2();
uint16_t fxSlowMandala3(); uint16_t fxMandala8(); uint16_t fxNoise1(); uint16_t fxNoise2();
uint16_t fxNoise3(); uint16_t fxNoise4(); uint16_t fxNoise6(); uint16_t fxMetaBalls();
