#!/usr/bin/env bash
# Host-level follow-up harness for M5GFX PR #481 (PV61522 mode-aware dithering).
# Usage: ./run.sh /path/to/M5GFX/checkout [empty|narrow|skip|all]
# Verified heads: 28f98e8 (before reviewer findings) and e91cd1a (fix commit).
set -euo pipefail
SRC="${1:?usage: run.sh /path/to/M5GFX/checkout-at-PR-head}"
TEST="${2:-all}"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp -R "$HERE/stubs/." "$WORK/"
cp "$HERE/main.cpp" "$WORK/main.cpp"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522.hpp" "$WORK/src/"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522.inl" "$WORK/src/"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522_dither.inl" "$WORK/src/"
cd "$WORK"
g++ -std=c++11 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable \
  -DCONFIG_IDF_TARGET_ESP32S3 -I. -Isrc main.cpp -o host_test
./host_test "$TEST"
