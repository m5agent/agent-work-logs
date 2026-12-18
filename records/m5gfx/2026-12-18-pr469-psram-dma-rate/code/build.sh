#!/usr/bin/env bash
# Rebuild the PR #469 probe for CoreS3 / Arduino-ESP32 3.3.13.
# Usage (from a directory containing probe469/, libs/M5GFX -> M5GFX checkout,
# libs/M5Unified -> M5Unified 0.3.1):
#   bash build.sh <head|base> <out-dir> <build-dir>
set -euo pipefail
REV=${1:?head or base}
OUT=${2:?out dir}
BUILD=${3:?build dir}
if [ "$REV" = base ]; then
  arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 --libraries ./libs \
    --build-property "compiler.cpp.extra_flags=-DPROBE_BASE=1" \
    --build-path "$BUILD" --output-dir "$OUT" probe469
else
  arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 --libraries ./libs \
    --build-path "$BUILD" --output-dir "$OUT" probe469
fi
