#include "effects.h"
#include "leds.h"
#include <string.h>

EffectParams fx;
EffectParams effectParams[EFFECT_COUNT];
bool fxStart = true;

static uint8_t current = 0;
static uint32_t lastStep = 0;
static uint16_t waitMs = 0;

// The numbers are used by MQTT and by saved settings, so only append.
// Defaults:                                                        r    g    b  speed eyeW eyeS fade fadeSp flash delay pause fc1..fc4
const Effect effects[EFFECT_COUNT] = {
  /*  0 */ {"Off",                 fxOff,                 0,                                  {  0,   0,   0,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  1 */ {"ColorWipe",           fxColorWipe,           USES_COLOR | USES_SPEED,            {128,   0,   0,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  2 */ {"CyclonBounce",        fxCyclonBounce,        USES_COLOR | USES_SPEED | USES_EYE, {  0, 127,   0,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  3 */ {"FadeInOut",           fxFadeInOut,           USES_COLOR | USES_SPEED,            {  0,   0, 127,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  4 */ {"HalloweenEyes",       fxHalloweenEyes,       USES_COLOR | USES_EYE | USES_EYESPACE | USES_FADE,
                                                                                              {128, 128, 128,  100, 1, 4, 1, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  5 */ {"MeteorRain",          fxMeteorRain,          USES_COLOR | USES_SPEED | USES_EYE | USES_FADE | USES_FADESPEED,
                                                                                              { 20,  40,  10,  200, 2, 4, 1, 150,  0,  0,    0, 2, 255, 128, 2}},
  /*  6 */ {"NewKITT",             fxNewKitt,             USES_COLOR | USES_SPEED | USES_EYE, {200,   0,   0,   50, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  7 */ {"RainbowCycle",        fxRainbowCycle,        USES_SPEED,                         {120,   0,   0,   20, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  8 */ {"RGBLoop",             fxRgbLoop,             USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /*  9 */ {"RunningLights",       fxRunningLights,       USES_COLOR | USES_SPEED,            { 20,  40,  10,  150, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 10 */ {"SnowSparkle",         fxSnowSparkle,         USES_COLOR | USES_SPEED,            { 20,  40,  10,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 11 */ {"Sparkle",             fxSparkle,             USES_COLOR | USES_SPEED,            { 20,  40,  10,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 12 */ {"Strobe",              fxStrobe,              USES_COLOR | USES_FLASHES | USES_STROBE,
                                                                                              {120,   0,   0,   10, 2, 4, 0, 200, 10, 50, 1000, 2, 255, 128, 2}},
  /* 13 */ {"TheatreChase",        fxTheaterChase,        USES_COLOR | USES_SPEED,            { 20,  40,  10,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 14 */ {"TheatreChaseRainbow", fxTheaterChaseRainbow, USES_SPEED,                         {120,   0,   0,   75, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 15 */ {"TwinkleRandom",       fxTwinkleRandom,       USES_SPEED | USES_FLASHES | USES_FADE,
                                                                                              {120,   0,   0,  250, 2, 4, 1, 200, 10,  0,    0, 2, 255, 128, 2}},
  /* 16 */ {"Twinkle",             fxTwinkle,             USES_COLOR | USES_SPEED | USES_FLASHES | USES_FADE,
                                                                                              { 20,  40,  10,  250, 2, 4, 1, 200, 10,  0,    0, 2, 255, 128, 2}},
  /* 17 */ {"Firetorch",           fxFiretorch,           USES_SPEED | USES_FIRE,             {120,   0,   0,   50, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 18 */ {"Dots1",               fxDots1,               USES_SPEED,                         {120,   0,   0,   50, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 19 */ {"Dots2",               fxDots2,               USES_SPEED,                         {120,   0,   0,   50, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 20 */ {"SlowMandala",         fxSlowMandala,         USES_SPEED,                         {120,   0,   0,   50, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 21 */ {"SlowMandala2",        fxSlowMandala2,        USES_SPEED,                         {120,   0,   0,   20, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 22 */ {"SlowMandala3",        fxSlowMandala3,        USES_SPEED,                         {120,   0,   0,   20, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 23 */ {"Mandala8",            fxMandala8,            USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 24 */ {"NoiseExample1",       fxNoise1,              USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 25 */ {"NoiseExample2",       fxNoise2,              USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 26 */ {"NoiseExample3",       fxNoise3,              USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 27 */ {"NoiseExample4",       fxNoise4,              USES_SPEED,                         {120,   0,   0,   10, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 28 */ {"MetaBalls",           fxMetaBalls,           USES_SPEED,                         {120,   0,   0,   30, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 29 */ {"Solid",               fxSolid,               USES_COLOR,                         {128, 128, 128,  100, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
  /* 30 */ {"NoiseExample6",       fxNoise6,              USES_SPEED,                         {120,   0,   0,   20, 2, 4, 0, 200,  0,  0,    0, 2, 255, 128, 2}},
};

void effectsLoadDefaults() {
  for (uint8_t i = 0; i < EFFECT_COUNT; i++) effectParams[i] = effects[i].defaults;
  fx = effectParams[current];
}

void effectStoreParams() { effectParams[current] = fx; }
void effectResetParams() { fx = effects[current].defaults; }

uint8_t effectCurrent() { return current; }

void effectRestart() {
  setAll(CRGB::Black);
  canvasClear();
  fxStart = true;
  waitMs = 0;
}

void effectSelect(uint8_t number) {
  if (number >= EFFECT_COUNT) return;
  effectStoreParams();
  current = number;
  fx = effectParams[number];
  effectRestart();
}

bool effectLoop(uint32_t now) {
  if (now - lastStep < waitMs) return false;
  lastStep = now;
  waitMs = effects[current].step();
  if (waitMs == 0) waitMs = 1;
  fxStart = false;
  return true;
}

static long limit(long value, long low, long high) {
  return value < low ? low : value > high ? high : value;
}

bool effectSetParam(const char *name, long v) {
  if      (!strcmp(name, "red"))       fx.red       = limit(v, 0, 255);
  else if (!strcmp(name, "green"))     fx.green     = limit(v, 0, 255);
  else if (!strcmp(name, "blue"))      fx.blue      = limit(v, 0, 255);
  else if (!strcmp(name, "speed"))     fx.speed     = limit(v, 1, 5000);
  else if (!strcmp(name, "eyewidth"))  fx.eyeWidth  = limit(v, 1, numLeds / 4);
  else if (!strcmp(name, "eyespace"))  fx.eyeSpace  = limit(v, 1, numLeds / 4);
  else if (!strcmp(name, "fade"))      fx.fade      = v != 0;
  else if (!strcmp(name, "fadespeed")) fx.fadeSpeed = limit(v, 1, 255);
  else if (!strcmp(name, "flashes"))   fx.flashes   = limit(v, 1, 255);
  else if (!strcmp(name, "delay"))     fx.delay     = limit(v, 1, 5000);
  else if (!strcmp(name, "pause"))     fx.pause     = limit(v, 1, 10000);
  else if (!strcmp(name, "fc1"))       fx.fc1       = limit(v, 1, 10);
  else if (!strcmp(name, "fc2"))       fx.fc2       = limit(v, 1, 255);
  else if (!strcmp(name, "fc3"))       fx.fc3       = limit(v, 1, 255);
  else if (!strcmp(name, "fc4"))       fx.fc4       = limit(v, 1, 50);
  else return false;
  return true;
}
