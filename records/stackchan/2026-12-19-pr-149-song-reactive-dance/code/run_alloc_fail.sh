#!/usr/bin/env bash
# Host-level partial-allocation failure test for StackChan PR #149.
# Usage: STACKCHAN_PR=/path/to/StackChan ./run_alloc_fail.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
PR_DIR="${STACKCHAN_PR:?set STACKCHAN_PR to a checkout of the PR branch}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/inc/stackchan/song" "$TMP/inc/esp"
cp "$PR_DIR/firmware/main/stackchan/song/"*.h "$TMP/inc/stackchan/song/"
cp "$ROOT/sdkconfig.h" "$TMP/inc/sdkconfig.h"
cp "$ROOT/esp_heap_caps_fail.h" "$TMP/inc/esp_heap_caps.h"
g++ -O1 -g -std=c++17 -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I "$TMP/inc" -I "$PR_DIR/firmware/main" \
  "$ROOT/test_alloc_fail.cpp" "$PR_DIR/firmware/main/stackchan/song/song_features.cpp" \
  -o "$TMP/test_alloc_fail"
"$TMP/test_alloc_fail"
