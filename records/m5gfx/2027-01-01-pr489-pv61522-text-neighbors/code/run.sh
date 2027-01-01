#!/usr/bin/env bash
# Host-level follow-up harness for M5GFX PR #489 epd_text ARGB background-neighbor fix.
# Usage: ./run.sh /path/to/M5GFX/checkout [none|asan]
# Verified: head 38b9727d vs base 6af6163 (neutral-gray parity and same-width span isolation).
set -euo pipefail
SRC="${1:?usage: run.sh /path/to/M5GFX/checkout [none|asan]}"
SAN="${2:-none}"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp -R "$HERE/stubs/." "$WORK/"
cp "$HERE/main.cpp" "$WORK/main.cpp"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522.hpp" "$WORK/src/"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522.inl" "$WORK/src/"
cp "$SRC/src/lgfx/v1/panel/Panel_PV61522_dither.inl" "$WORK/src/"
cd "$WORK"
FLAGS="-std=c++11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable -DCONFIG_IDF_TARGET_ESP32S3 -I. -Isrc"
if [ "$SAN" = "asan" ]; then
  FLAGS="$FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all"
fi
g++ $FLAGS main.cpp -o host_test
./host_test followup
