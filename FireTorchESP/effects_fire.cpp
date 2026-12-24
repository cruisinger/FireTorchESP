// Fire torch, based on "Fackelmob" by mrks (http://mrks.de/project/Elektrischer_Fackelmob/22)
#include "effects.h"
#include "leds.h"
#include <string.h>

static const uint8_t HIDDEN_ROWS = 2;   // rows below the panel where the fire is seeded
static const uint8_t PALETTE_SIZE = 128;

// row after row, matrixWidth values each
static const uint16_t CELLS = MAX_LEDS + HIDDEN_ROWS * MAX_LEDS_PER_WINDING;
static uint8_t fire[CELLS];
static uint8_t sparks[CELLS];
static CRGB palette[PALETTE_SIZE];

static CRGB hslToRgb(uint32_t hue, uint32_t sat, uint32_t lum) {
  uint32_t v = lum < 128 ? (lum * (256 + sat)) >> 8 : (((lum + sat) << 8) - lum * sat) >> 8;
  if (v == 0) return CRGB::Black;
  if (v > 255) v = 255;
  const int32_t m = 2 * lum > v ? 2 * lum - v : 0;
  hue *= 6;
  const uint8_t sextant = hue >> 8;
  const int32_t vsf = (int32_t)(hue & 0xFF) * ((int32_t)v - m) >> 8;
  const uint8_t up = m + vsf, down = v - vsf;
  switch (sextant) {
    case 0:  return CRGB(v, up, m);
    case 1:  return CRGB(down, v, m);
    case 2:  return CRGB(m, v, up);
    case 3:  return CRGB(m, down, v);
    case 4:  return CRGB(up, m, v);
    default: return CRGB(v, m, down);
  }
}

static void buildPalette() {
  for (uint8_t k = 0; k < PALETTE_SIZE; k++) {
    const uint16_t lum = (uint16_t)k * fx.fc4;
    palette[k] = hslToRgb(k / fx.fc1, fx.fc2, lum > fx.fc3 ? fx.fc3 : lum);
    if (palette[k].g == 1) palette[k].g = 0;
    if (palette[k].b == 1) palette[k].b = 0;
  }
}

uint16_t fxFiretorch() {
  static uint8_t used[4];
  const uint8_t wanted[4] = {fx.fc1, fx.fc2, fx.fc3, fx.fc4};
  if (fxStart) {
    memset(fire, 0, sizeof(fire));
    memset(sparks, 0, sizeof(sparks));
  }
  if (fxStart || memcmp(used, wanted, sizeof(used))) {
    memcpy(used, wanted, sizeof(used));
    buildPalette();
  }

  // seed coal and sparks
  for (uint8_t x = 0; x < matrixWidth; x++) {
    fire[x] = random8() > 150 ? 255 : 0;
    if (random16(512) == 0) {
      sparks[matrixWidth + x] = 128;
      sparks[matrixWidth + (x + 2) % matrixWidth] = 128;
    }
  }

  // let both rise, closed around the tube
  for (uint8_t y = matrixHeight + HIDDEN_ROWS - 1; y > 0; y--) {
    const uint16_t row = y * matrixWidth, below = row - matrixWidth, below2 = y > 1 ? below - matrixWidth : 0;
    for (uint8_t x = 0; x < matrixWidth; x++) {
      const uint8_t left = (x + matrixWidth - 1) % matrixWidth, right = (x + 1) % matrixWidth;
      fire[row + x] = (fire[below + left] + fire[below + x] + fire[below + right] + fire[below2 + x]) * 8 / 39;
      sparks[row + x] = (sparks[below + left] / 4 + sparks[below + right] / 4 + sparks[below + x] * 4 + sparks[below2 + x]) / 5;
    }
  }

  for (uint8_t y = 0; y < matrixHeight; y++) {
    for (uint8_t x = 0; x < matrixWidth; x++) {
      const uint16_t cell = (y + HIDDEN_ROWS) * matrixWidth + x;
      const uint16_t heat = (fire[cell] + sparks[cell]) / 2;
      leds[ledIndex(x, y)] = palette[heat < PALETTE_SIZE ? heat : PALETTE_SIZE - 1];
    }
  }
  return fx.speed;
}
