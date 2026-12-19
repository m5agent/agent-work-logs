#!/usr/bin/env bash
# Host-level feature-extractor parity test for StackChan PR #149.
# Usage: STACKCHAN_PR=/path/to/StackChan ./run.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
PR_DIR="${STACKCHAN_PR:?set STACKCHAN_PR to a checkout of the PR branch}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/inc/stackchan/song" "$TMP/inc/esp"
cp "$PR_DIR/firmware/main/stackchan/song/"*.h "$TMP/inc/stackchan/song/"
cp "$ROOT/sdkconfig.h" "$TMP/inc/sdkconfig.h"
cp "$ROOT/esp_heap_caps.h" "$TMP/inc/esp_heap_caps.h"
g++ -O2 -std=c++17 -I "$TMP/inc" -I "$PR_DIR/firmware/main" \
  "$ROOT/test_features.cpp" "$PR_DIR/firmware/main/stackchan/song/song_features.cpp" \
  -o "$TMP/test_features"
"$TMP/test_features"
