// 2D effects from "FunkyClouds Compendium" by Stefan Petrick
// (https://github.com/StefanPetrick/FunkyClouds, MIT license, Copyright (c) 2014 StefanPetrick)
#include "effects.h"
#include "leds.h"
#include <math.h>

static const uint8_t SIZE = CANVAS_SIZE;

static uint8_t osci[4];          // linear ramps
static uint8_t p[4];             // sine of the ramps, 0-15
static uint8_t col, row;
static uint16_t noiseX, noiseY, noiseZ, noiseX2, noiseY2, noiseZ2;

static void resetOnStart() {
  if (!fxStart) return;
  col = row = 0;
  noiseX = random16(); noiseY = random16(); noiseZ = random16();
  noiseX2 = random16(); noiseY2 = random16(); noiseZ2 = random16();
}

static void moveOscillators() {
  static const uint8_t step[4] = {5, 2, 3, 4};
  for (uint8_t i = 0; i < 4; i++) {
    osci[i] += step[i];
    p[i] = sin8(osci[i]) / 17;
  }
}

static void pixel(int x, int y, uint8_t hue) { canvas(x, y) = CHSV(hue, 255, 255); }

// ---- operations on the canvas ----------------------------------------------

// mirror the first quarter to the other three
static void mirrorQuarter() {
  for (uint8_t x = 0; x < SIZE / 2; x++) {
    for (uint8_t y = 0; y < SIZE / 2; y++) {
      const CRGB c = canvas(x, y);
      canvas(SIZE - 1 - x, y) = c;
      canvas(x, SIZE - 1 - y) = c;
      canvas(SIZE - 1 - x, SIZE - 1 - y) = c;
    }
  }
}

// rotate the first quarter to the other three
static void rotateQuarter() {
  for (uint8_t x = 0; x < SIZE / 2; x++) {
    for (uint8_t y = 0; y < SIZE / 2; y++) {
      canvas(SIZE - 1 - x, y) = canvas(y, x);
      canvas(SIZE - 1 - x, SIZE - 1 - y) = canvas(x, y);
      canvas(x, SIZE - 1 - y) = canvas(y, x);
    }
  }
}

// add one triangle of the first quarter to its other half
static void addTriangle() {
  for (uint8_t y = 0; y < 7; y++) {
    for (uint8_t x = y + 1; x < 8; x++) canvas(7 - x, 7 - y) += canvas(x, y);
  }
}

static void addDimmed(int x, int y, int fromX, int fromY, uint8_t dim) {
  canvas(x, y) += canvas(fromX, fromY);
  canvas(x, y).nscale8(dim);
}

// square twister around x, y with radius r
static void spiralStream(int x, int y, int r, uint8_t dim) {
  for (int d = r; d >= 0; d--) {
    for (int i = x - d; i <= x + d; i++) addDimmed(i, y - d, i + 1, y - d, dim);
    for (int i = y - d; i <= y + d; i++) addDimmed(x + d, i, x + d, i + 1, dim);
    for (int i = x + d; i >= x - d; i--) addDimmed(i, y + d, i - 1, y + d, dim);
    for (int i = y + d; i >= y - d; i--) addDimmed(x - d, i, x - d, i - 1, dim);
  }
}

// linear tail to the side
static void horizontalStream(uint8_t scale) {
  for (uint8_t y = 0; y < SIZE; y++) {
    for (uint8_t x = 1; x < SIZE; x++) addDimmed(x, y, x - 1, y, scale);
    canvas(0, y).nscale8(scale);
  }
}

// ---- effects ---------------------------------------------------------------

uint16_t fxDots1() {
  horizontalStream(125);
  moveOscillators();
  canvas(p[0], p[1]) = CHSV(1, 255, 255);
  canvas(p[2], p[3]) = CHSV(1, 255, 150);
  pixel((p[2] + p[0]) / 2, (p[1] + p[3]) / 2, 50);
  canvasToLeds();
  return fx.speed;
}

uint16_t fxDots2() {
  horizontalStream(125);
  moveOscillators();
  pixel((p[2] + p[0] + p[1]) / 3, (p[1] + p[3] + p[2]) / 3, osci[3]);
  canvasToLeds();
  return fx.speed;
}

uint16_t fxSlowMandala() {
  resetOnStart();
  canvasClear();
  pixel(col, row, 1);
  spiralStream(4, 4, 4, 127);
  mirrorQuarter();
  canvasToLeds();
  if (++row >= SIZE) { row = 0; col = (col + 1) % SIZE; }
  return fx.speed;
}

uint16_t fxSlowMandala2() {
  resetOnStart();
  moveOscillators();
  pixel(col, row, (osci[0] + osci[1]) / 2);
  spiralStream(4, 4, 4, 127);
  rotateQuarter();
  canvasToLeds();
  if (++col >= SIZE) { col = 0; row = (row + 1) % 9; }
  return fx.speed;
}

uint16_t fxSlowMandala3() {
  resetOnStart();
  moveOscillators();
  pixel(col, col, (osci[0] + osci[1]) / 2);
  spiralStream(4, 4, 4, 127);
  rotateQuarter();
  canvasToLeds();
  col = (col + 1) % SIZE;
  return fx.speed;
}

uint16_t fxMandala8() {
  moveOscillators();
  pixel(p[0] / 2, p[1] / 2, osci[2]);
  pixel(p[2] / 2, p[3] / 2, osci[3]);
  addTriangle();
  rotateQuarter();
  horizontalStream(110);
  canvasToLeds();
  return fx.speed;
}

uint16_t fxNoise1() {
  resetOnStart();
  moveOscillators();
  noiseX = p[0] * 16;
  const uint8_t scale2 = 30 + p[1] * 3;
  for (uint8_t x = 0; x < SIZE; x++) {
    for (uint8_t y = 0; y < SIZE; y++) {
      const uint8_t a = inoise8(noiseX + 50 * x, noiseY + 50 * y, noiseZ);
      const uint8_t b = inoise8(noiseX2 + scale2 * x, noiseY2 + scale2 * y, noiseZ2);
      canvas(x, y) = CHSV(a << 1, 255, (a + b) / 2);
    }
  }
  noiseY += 10;
  noiseY2 += 30;
  canvasToLeds();
  return fx.speed;
}

uint16_t fxNoise2() {
  moveOscillators();
  canvasClear();
  const uint16_t offset = 2000 - p[2] * 100;
  for (uint8_t i = 0; i < SIZE; i++) {
    for (uint8_t j = 0; j < SIZE; j++) {
      const uint8_t n = inoise8(offset + 100 * i, 100 + 100 * j, 100);
      if (i < p[2]) canvas(i, j) += CRGB(n, 0, 0);
      if (i < p[1]) canvas(j, i) += CRGB(0, 0, n);
    }
  }
  canvasToLeds();
  return fx.speed;
}

uint16_t fxNoise3() {
  moveOscillators();
  canvasClear();
  for (uint8_t i = 0; i < SIZE; i++) {
    for (uint8_t j = 0; j < SIZE; j++) {
      const uint8_t n = inoise8(p[1] * 100 + 100 * i, p[2] * 100 + 100 * j, 100);
      if (i < p[1]) canvas(i, j) += CRGB(CHSV(n, 255, 200));
      if (i < p[3]) canvas(j, i) += CRGB(CHSV(128 + n, 255, 200));
    }
  }
  canvasToLeds();
  return fx.speed;
}

uint16_t fxNoise4() {
  moveOscillators();
  canvasClear();
  for (uint8_t i = 0; i <= p[0]; i++) {
    for (uint8_t j = 0; j < SIZE; j++) {
      canvas(i, j) = CHSV(inoise8(100 + 100 * i, 100 + 100 * (j + p[2]), 100), 255, 255);
    }
  }
  canvasToLeds();
  return fx.speed;
}

// zooms in and out
uint16_t fxNoise6() {
  static uint8_t zoom;
  static bool zoomIn;
  resetOnStart();
  if (fxStart) { zoom = 1; zoomIn = false; }
  noiseZ++;
  for (uint8_t x = 0; x < SIZE; x++) {
    for (uint8_t y = 0; y < SIZE; y++) {
      canvas(x, y) = CHSV(50 + inoise8(zoom + zoom * x, zoom + zoom * y, noiseZ), 255, 255);
    }
  }
  if (zoom >= 200) zoomIn = true;
  if (zoom <= 1) zoomIn = false;
  zoom += zoomIn ? -1 : 1;
  canvasToLeds();
  return fx.speed;
}

uint16_t fxMetaBalls() {
  const uint32_t now = millis();
  // one Lissajous figure and two random moving points
  const uint8_t px[3] = {beatsin8(23, 0, 15), (uint8_t)(inoise8(now, 25355, 685) / 16), (uint8_t)(inoise8(now, 55355, 6685) / 16)};
  const uint8_t py[3] = {beatsin8(28, 0, 15), (uint8_t)(inoise8(now, 355, 11685) / 16), (uint8_t)(inoise8(now, 25355, 22685) / 16)};
  for (uint8_t y = 0; y < SIZE; y++) {
    for (uint8_t x = 0; x < SIZE; x++) {
      uint8_t dist = 0;
      for (uint8_t i = 0; i < 3; i++) {
        const int dx = x - px[i], dy = y - py[i];
        dist += (i == 0 ? 2 : 1) * sqrtf(dx * dx + dy * dy);
      }
      const uint16_t hue = dist ? 1000 / dist : 255;
      canvas(x, y) = CHSV(hue < 60 ? hue * 9 : 0, 255, 255);
    }
  }
  for (uint8_t i = 0; i < 3; i++) canvas(px[i], py[i]) = CRGB::White;
  canvasToLeds();
  return fx.speed;
}
