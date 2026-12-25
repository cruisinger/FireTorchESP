#include "leds.h"

CRGB leds[MAX_LEDS];
uint8_t matrixWidth = DEFAULT_LEDS_PER_WINDING;
uint8_t matrixHeight = DEFAULT_WINDINGS;
uint16_t numLeds = DEFAULT_LEDS_PER_WINDING * DEFAULT_WINDINGS;
static CRGB canvasPixels[CANVAS_SIZE * CANVAS_SIZE];

void ledsBegin() {
  FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, MAX_LEDS).setCorrection(TypicalLEDStrip);
  FastLED[0].setLeds(leds, numLeds);
}

bool ledsSizeValid(long ledsPerWinding, long windings) {
  return ledsPerWinding >= MIN_LEDS_PER_WINDING && ledsPerWinding <= MAX_LEDS_PER_WINDING &&
         windings >= MIN_WINDINGS && windings <= MAX_WINDINGS && ledsPerWinding * windings <= MAX_LEDS;
}

bool ledsSetSize(long ledsPerWinding, long windings) {
  if (!ledsSizeValid(ledsPerWinding, windings)) return false;
  // switch everything off first, LEDs beyond a smaller size would stay lit
  for (uint16_t i = 0; i < MAX_LEDS; i++) leds[i] = CRGB::Black;
  FastLED[0].setLeds(leds, MAX_LEDS);
  FastLED.show();
  matrixWidth = ledsPerWinding;
  matrixHeight = windings;
  numLeds = matrixWidth * matrixHeight;
  FastLED[0].setLeds(leds, numLeds);
  return true;
}

void ledsShow(uint8_t brightness, uint16_t powerLimitMa) {
  FastLED.setMaxPowerInVoltsAndMilliamps(LED_VOLTAGE, powerLimitMa);
  FastLED.setBrightness(brightness);
  FastLED.show();
}

void setPixel(int index, const CRGB &color) {
  if (index >= 0 && index < numLeds) leds[index] = color;
}

void setAll(const CRGB &color) {
  for (uint16_t i = 0; i < numLeds; i++) leds[i] = color;
}

CRGB &canvas(int x, int y) {
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x >= CANVAS_SIZE) x = CANVAS_SIZE - 1;
  if (y >= CANVAS_SIZE) y = CANVAS_SIZE - 1;
  return canvasPixels[y * CANVAS_SIZE + x];
}

void canvasClear() {
  for (uint16_t i = 0; i < CANVAS_SIZE * CANVAS_SIZE; i++) canvasPixels[i] = CRGB::Black;
}

// Position of panel pixel `pos` on the canvas in 1/256 pixels, outer edges aligned.
static uint16_t canvasPos(uint8_t pos, uint8_t size) {
  return size > 1 ? (uint32_t)pos * (CANVAS_SIZE - 1) * 256 / (size - 1) : 0;
}

void canvasToLeds() {
  for (uint8_t y = 0; y < matrixHeight; y++) {
    const uint16_t cy = canvasPos(y, matrixHeight);
    for (uint8_t x = 0; x < matrixWidth; x++) {
      const uint16_t cx = canvasPos(x, matrixWidth);
      const uint8_t x0 = cx >> 8, y0 = cy >> 8;
      const CRGB lower = blend(canvas(x0, y0), canvas(x0 + 1, y0), cx & 0xFF);
      const CRGB upper = blend(canvas(x0, y0 + 1), canvas(x0 + 1, y0 + 1), cx & 0xFF);
      leds[ledIndex(x, y)] = blend(lower, upper, cy & 0xFF);
    }
  }
}
