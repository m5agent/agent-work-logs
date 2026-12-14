#!/bin/bash
# Compile-time A/B for M5GFX #465 using Arduino-ESP32 3.3.13 (ESP-IDF 5.5).
# Place the M5GFX tree under test in <libsdir>/M5GFX, then:
#   ./build.sh <libsdir> <builddir>
set -eu
: "${1:?libs dir}" "${2:?build dir}"
HERE=$(cd "$(dirname "$0")" && pwd)
arduino-cli compile --fqbn esp32:esp32:esp32 --libraries "$1" --build-path "$2/sketch_normal" "$HERE/repro"
arduino-cli compile --fqbn esp32:esp32:esp32 --libraries "$1" --build-path "$2/sketch_shadow3" "$HERE/shadow3"
arduino-cli compile --fqbn esp32:esp32:esp32 --libraries "$1" --build-path "$2/sketch_shadow2" "$HERE/shadow2"

# head:   repro PASS, shadow3 PASS, shadow2 must FAIL (head selects SPI3)
# base:   repro PASS, shadow3 must FAIL (base selects SPI2), shadow2 PASS
