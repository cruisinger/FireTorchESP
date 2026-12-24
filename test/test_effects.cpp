// Runs every effect on the computer, without a torch. Build and run: test/run.sh
// With a file name as argument it also writes a contact sheet (PPM) of all effects.
#include "../FireTorchESP/effects.h"
#include "../FireTorchESP/leds.h"
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(condition, ...) do { if (!(condition)) { failures++; printf("FAILED: " __VA_ARGS__); printf("\n"); } } while (0)

static bool anyLit() {
  for (int i = 0; i < numLeds; i++) if (leds[i]) return true;
  return false;
}

static void runAll(const char *title) {
  for (uint8_t n = 0; n < EFFECT_COUNT; n++) {
    const EffectParams changed = fx;
    effectSelect(n);
    if (title[0] == 'd') effectResetParams();
    if (title[0] != 'd') fx = changed;      // everything but "defaults"
    uint32_t now = 0, lit = 0;
    for (int step = 0; step < 600; step++) {
      now += 10001;                         // longer than every pause
      CHECK(effectLoop(now), "%s, %s: step was not due", title, effects[n].name);
      lit += anyLit();
    }
    const bool black = n == 0 || ((effects[n].uses & USES_COLOR) && !fx.red && !fx.green && !fx.blue && n != 10);
    CHECK(black ? lit == 0 : lit > 0, "%s, %s: lit in %u of 600 steps", title, effects[n].name, (unsigned)lit);
  }
}

static void setAllParams(long value) {
  static const char *names[] = {"red", "green", "blue", "speed", "eyewidth", "eyespace", "fade", "fadespeed",
                                "flashes", "delay", "pause", "fc1", "fc2", "fc3", "fc4"};
  for (const char *name : names) CHECK(effectSetParam(name, value), "parameter %s is unknown", name);
}

// The tube is round, so the first and last column must behave like all others.
static void testFireSeam() {
  effectSelect(17);
  effectResetParams();
  CHECK(!strcmp(effects[17].name, "Firetorch"), "effect 17 has to stay the fire torch");
  std::vector<double> column(matrixWidth), row(matrixHeight);
  double total = 0;
  for (int step = 0; step < 10000; step++) {
    effectLoop((step + 1) * 10001u);
    for (int y = 0; y < matrixHeight; y++) for (int x = 0; x < matrixWidth; x++) {
      const CRGB c = leds[ledIndex(x, y)];
      const int sum = c.r + c.g + c.b;
      column[x] += sum; row[y] += sum; total += sum;
    }
  }
  for (int x = 0; x < matrixWidth; x++) {
    const double relative = column[x] * matrixWidth / total;
    CHECK(relative > 0.97 && relative < 1.03, "fire: column %d has %.3f of the average brightness", x, relative);
  }
  CHECK(row[0] > row[matrixHeight - 1], "fire: the bottom has to be brighter than the top");
}

static void contactSheet(const char *file) {
  const int S = 6, perRow = 10, cw = matrixWidth * S + 8, ch = matrixHeight * S + 8;
  const int rows = (EFFECT_COUNT + perRow - 1) / perRow, w = cw * perRow, h = ch * rows;
  std::vector<uint8_t> image(w * h * 3, 40);
  for (uint8_t n = 0; n < EFFECT_COUNT; n++) {
    effectSelect(n);
    effectResetParams();
    for (int step = 0; step < 60; step++) effectLoop((step + 1) * 10001u);
    for (int py = 0; py < matrixHeight * S; py++) for (int px = 0; px < matrixWidth * S; px++) {
      const CRGB c = leds[ledIndex(px / S, matrixHeight - 1 - py / S)];
      uint8_t *out = &image[((n / perRow * ch + 4 + py) * w + n % perRow * cw + 4 + px) * 3];
      out[0] = c.r; out[1] = c.g; out[2] = c.b;
    }
  }
  if (FILE *f = fopen(file, "wb")) {
    fprintf(f, "P6 %d %d 255\n", w, h);
    fwrite(image.data(), 1, image.size(), f);
    fclose(f);
  }
}

int main(int argc, char **argv) {
  ledsBegin();
  effectsLoadDefaults();
  static const long sizes[][2] = {{3, 3}, {60, 10}, {3, 200}, {12, 25}, {14, 22}};   // LEDs per winding, windings
  for (const auto &size : sizes) {
    CHECK(ledsSetSize(size[0], size[1]), "size %ldx%ld was refused", size[0], size[1]);
    printf("%ld LEDs per winding, %ld windings\n", size[0], size[1]);
    runAll("defaults");
    setAllParams(-100000); runAll("smallest values");
    setAllParams(100000);  runAll("largest values");
    for (int i = numLeds; i < MAX_LEDS; i++) CHECK(!leds[i], "LED %d is outside the torch but lit", i);
    if (numLeds > 200) testFireSeam();
  }
  CHECK(!ledsSetSize(60, 11) && !ledsSetSize(2, 22) && !ledsSetSize(14, 0) && matrixWidth == 14 && matrixHeight == 22,
        "impossible size was accepted");
  effectSelect(17); effectSetParam("fc1", 7);
  effectSelect(3);  effectSelect(17);
  CHECK(fx.fc1 == 7, "the fire forgot its parameters while another effect was running");
  effectResetParams();
  CHECK(fx.fc1 == 2, "the defaults were not restored");
  CHECK(!effectSetParam("unknown", 1), "unknown parameter was accepted");
  effectSelect(200);
  CHECK(effectCurrent() == 17, "invalid effect number was accepted");
  if (argc > 1) contactSheet(argv[1]);
  printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
  return failures ? 1 : 0;
}
