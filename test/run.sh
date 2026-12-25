#!/bin/sh
# Runs the effect tests on the computer (Linux or macOS, needs git and g++).
# FASTLED=/path/to/FastLED uses an existing copy instead of downloading it.
set -e
cd "$(dirname "$0")"
FASTLED=${FASTLED:-build/FastLED}
mkdir -p build
[ -d "$FASTLED" ] || git clone -q --depth 1 --branch 3.10.10 https://github.com/FastLED/FastLED "$FASTLED"
FLAGS="-std=gnu++17 -g -O1 -DFASTLED_STUB_IMPL -DFASTLED_USE_STUB_ARDUINO -isystem $FASTLED/src -isystem $FASTLED/src/platforms/stub"
if [ ! -f build/fastled.a ]; then
  # each library file on its own, on all processor cores
  find "$FASTLED/src" -name '*.cpp' | FLAGS=$FLAGS xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} \
    sh -c 'g++ $FLAGS -w -c "$1" -o "build/$(echo "$1" | tr / _).o"' sh {}
  ar rcs build/fastled.a build/*.cpp.o
fi
# shellcheck disable=SC2086
g++ $FLAGS -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
  test_effects.cpp ../FireTorchESP/effects*.cpp ../FireTorchESP/leds.cpp build/fastled.a -lpthread -o build/test_effects
build/test_effects "$@"
