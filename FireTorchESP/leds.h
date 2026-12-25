// LED buffer and drawing helpers.
#pragma once
#include "config.h"

#define FASTLED_INTERNAL              // no version banner while compiling
#define FASTLED_ALLOW_INTERRUPTS 0    // WiFi interrupts would cause flicker on the ESP8266
#define FASTLED_INTERRUPT_RETRY_COUNT 0
#define FASTLED_ESP8266_RAW_PIN_ORDER // LED_PIN is a GPIO number with every board setting
#include <FastLED.h>

extern CRGB leds[MAX_LEDS];

// Size of the torch, only changed by ledsSetSize()
extern uint8_t matrixWidth;    // LEDs per winding
extern uint8_t matrixHeight;   // windings
extern uint16_t numLeds;       // matrixWidth * matrixHeight

void ledsBegin();
bool ledsSizeValid(long ledsPerWinding, long windings);
bool ledsSetSize(long ledsPerWinding, long windings);   // false if the size is not possible
void ledsShow(uint8_t brightness, uint16_t powerLimitMa);

// Position on the tube to index on the strip. y = 0 is the bottom row.
inline uint16_t ledIndex(uint8_t x, uint8_t y) { return (uint16_t)y * matrixWidth + x; }

void setPixel(int index, const CRGB &color);   // ignores positions outside the strip
void setAll(const CRGB &color);

// The FunkyClouds effects are written for 16x16. They draw on this canvas,
// which is then scaled to the size of the panel.
const uint8_t CANVAS_SIZE = 16;
CRGB &canvas(int x, int y);                    // limits x and y to the canvas
void canvasClear();
void canvasToLeds();
