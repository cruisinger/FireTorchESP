// Effects along the strip, based on "All LEDStrip effects in one"
// (https://www.tweaking4all.com/forums/topic/all-effects-esp8266-with-web-interface/)
#include "effects.h"
#include "leds.h"
#include <math.h>

static uint16_t pos, phase;      // shared by the effects, reset on start
static uint8_t level, state;

static void resetOnStart() {
  if (fxStart) { pos = phase = 0; level = state = 0; }
}
static CRGB color() { return CRGB(fx.red, fx.green, fx.blue); }
static CRGB scaled(uint8_t scale) { CRGB c = color(); return c.nscale8(scale); }

static CRGB wheel(uint8_t p) {
  if (p < 85)  return CRGB(p * 3, 255 - p * 3, 0);
  if (p < 170) { p -= 85; return CRGB(255 - p * 3, 0, p * 3); }
  p -= 170;
  return CRGB(0, p * 3, 255 - p * 3);
}

// Eye with dimmed edges for CyclonBounce and NewKITT
static uint16_t eyeEnd() { return numLeds - fx.eyeWidth - 2; }
static void drawEye(int start) {
  const CRGB edge(fx.red / 10, fx.green / 10, fx.blue / 10);
  setPixel(start, edge);
  for (uint16_t i = 1; i <= fx.eyeWidth; i++) setPixel(start + i, color());
  setPixel(start + fx.eyeWidth + 1, edge);
}

uint16_t fxOff()   { setAll(CRGB::Black); return 500; }
uint16_t fxSolid() { setAll(color()); return 100; }

uint16_t fxColorWipe() {
  resetOnStart();
  setPixel(pos, state ? CRGB(CRGB::Black) : color());
  if (++pos >= numLeds) { pos = 0; state = !state; }
  return fx.speed;
}

uint16_t fxCyclonBounce() {
  resetOnStart();
  if (pos > eyeEnd()) pos = eyeEnd();      // eye width was changed
  setAll(CRGB::Black);
  drawEye(pos);
  if (state == 0 && pos >= eyeEnd()) state = 1;
  else if (state == 1 && pos == 0) state = 0;
  if (state == 0) pos++; else pos--;
  return fx.speed;
}

uint16_t fxFadeInOut() {
  resetOnStart();
  if (level == 255) state = 1;
  if (level == 0) state = 0;
  level += state ? -1 : 1;
  setAll(scaled(level));
  return fx.speed;
}

uint16_t fxHalloweenEyes() {
  static uint16_t first, second, stepMs;
  resetOnStart();
  if (state == 0) {                        // open the eyes somewhere
    const uint16_t size = 2 * fx.eyeWidth + fx.eyeSpace;
    first = random16(numLeds - size);
    second = first + fx.eyeWidth + fx.eyeSpace;
    stepMs = fx.fade ? random16(5, 50) : random16(50, 150);
    level = 255;
    state = 1;
  } else {
    level = fx.fade ? level - 1 : 0;
  }
  setAll(CRGB::Black);
  for (uint16_t i = 0; i < fx.eyeWidth; i++) {
    setPixel(first + i, scaled(level));
    setPixel(second + i, scaled(level));
  }
  if (level > 0) return stepMs;
  state = 0;
  return random16(1000, 5000);
}

uint16_t fxMeteorRain() {
  resetOnStart();
  for (uint16_t i = 0; i < numLeds; i++) {
    if (!fx.fade || random8(10) > 5) leds[i].fadeToBlackBy(fx.fadeSpeed);
  }
  for (uint16_t i = 0; i < fx.eyeWidth; i++) setPixel((int)pos - i, color());
  if (++pos >= numLeds) pos = 0;
  return fx.speed;
}

// right, left, both, left, right, both
uint16_t fxNewKitt() {
  resetOnStart();
  const uint16_t end = eyeEnd();
  if (pos > end) pos = end;
  const bool both = state == 2 || state == 5, down = state == 1 || state == 3;
  setAll(CRGB::Black);
  drawEye(down ? end - pos : pos);
  if (both) drawEye(end - pos);
  if (++pos > end) { pos = 0; state = (state + 1) % 6; }
  return both ? fx.speed * 2 : fx.speed;
}

uint16_t fxRainbowCycle() {
  resetOnStart();
  phase++;
  for (uint16_t i = 0; i < numLeds; i++) leds[i] = wheel((uint32_t)i * 256 / numLeds + phase);
  return fx.speed;
}

uint16_t fxRgbLoop() {
  resetOnStart();
  if (level == 255) state = 1;
  if (level == 0 && state) { state = 0; pos = (pos + 1) % 3; }
  level += state ? -1 : 1;
  setAll(CRGB(pos == 0 ? level : 0, pos == 1 ? level : 0, pos == 2 ? level : 0));
  return fx.speed;
}

uint16_t fxRunningLights() {
  resetOnStart();
  phase = (phase + 1) % (numLeds * 2);
  for (uint16_t i = 0; i < numLeds; i++) leds[i] = scaled(sinf(i + phase) * 127 + 128);
  return fx.speed;
}

uint16_t fxSnowSparkle() {
  static uint16_t untilFlash;
  if (fxStart) untilFlash = 0;
  setAll(color());
  if (untilFlash <= fx.speed) {
    setPixel(random16(numLeds), CRGB(250, 250, 250));
    untilFlash = random16(100, 1000);
  } else {
    untilFlash -= fx.speed;
  }
  return fx.speed;
}

uint16_t fxSparkle() {
  setAll(CRGB::Black);
  setPixel(random16(numLeds), color());
  return fx.speed;
}

uint16_t fxStrobe() {
  resetOnStart();
  state = !state;
  setAll(state ? color() : CRGB(CRGB::Black));
  if (state) return fx.delay;
  if (++pos < fx.flashes) return fx.delay;
  pos = 0;
  return fx.pause;
}

static uint16_t theater(bool rainbow) {
  resetOnStart();
  setAll(CRGB::Black);
  for (uint16_t i = pos; i < numLeds; i += 3) leds[i] = rainbow ? wheel(i + phase) : color();
  pos = (pos + 1) % 3;
  phase++;
  return fx.speed;
}
uint16_t fxTheaterChase()        { return theater(false); }
uint16_t fxTheaterChaseRainbow() { return theater(true); }

static uint16_t twinkle(bool randomColor) {
  resetOnStart();
  if (fx.fade || pos >= fx.flashes) setAll(CRGB::Black);
  if (pos >= fx.flashes) pos = 0;
  setPixel(random16(numLeds), randomColor ? CRGB(random8(), random8(), random8()) : color());
  pos++;
  return fx.speed;
}
uint16_t fxTwinkleRandom() { return twinkle(true); }
uint16_t fxTwinkle()       { return twinkle(false); }
