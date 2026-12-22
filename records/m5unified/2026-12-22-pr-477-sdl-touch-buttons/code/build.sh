#!/bin/sh
# Build the SDL host test for the M5Unified PC/SDL (M5UNIFIED_PC_BUILD) path.
# Requirements: host SDL2 development files (sdl2-config), a C++17 compiler.
# Environment:
#   M5UNIFIED_SRC  path to the M5Unified checkout to test
#   M5GFX_SRC      path to the matching M5GFX checkout
# Usage:
#   BOARD_ID=31 sh build.sh /path/to/out [extra compiler flags...]
# Notes:
#   - For CoreP4X on SDL, M5GFX needs the 480x480 SDL panel size (M5GFX PR #473);
#     develop at 33fecf6 lacks it and falls back to 320x240. Core2 (BOARD_ID=2)
#     works with unmodified M5GFX.
#   - Add -DM5GFX_SHOW_FRAME to enable the 400x400 Core2 picture frame
#     (used for the out-of-panel bounds test).
set -e
: "${M5UNIFIED_SRC:?set M5UNIFIED_SRC}"
: "${M5GFX_SRC:?set M5GFX_SRC}"
: "${BOARD_ID:?set BOARD_ID (2=Core2, 31=CoreP4X)}"
OUT="$1"; shift
EXTRA="$*"
SRC_DIR=$(cd "$(dirname "$0")" && pwd)
OBJDIR="${OUT}.objs"
rm -rf "$OBJDIR"; mkdir -p "$OBJDIR"
CFLAGS=$(sdl2-config --cflags)
LDFLAGS=$(sdl2-config --libs)
for f in $(find "$M5GFX_SRC/src" -name '*.cpp'); do
  clang++ -std=c++17 -O1 -DSDL_MAIN_HANDLED $EXTRA $CFLAGS -I"$M5UNIFIED_SRC/src" -I"$M5GFX_SRC/src" \
    -c "$f" -o "$OBJDIR/$(echo "$f" | tr '/' '_').o"
done
for f in $(find "$M5GFX_SRC/src" -name '*.c'); do
  clang -O1 $CFLAGS -I"$M5GFX_SRC/src" -c "$f" -o "$OBJDIR/$(echo "$f" | tr '/' '_').o"
done
clang++ -std=c++17 -O1 -DSDL_MAIN_HANDLED -DBOARD_ID=$BOARD_ID $EXTRA $CFLAGS \
  -I"$M5UNIFIED_SRC/src" -I"$M5GFX_SRC/src" -c "$M5UNIFIED_SRC/src/M5Unified.cpp" -o "$OBJDIR/M5Unified.o"
clang++ -std=c++17 -O1 -DSDL_MAIN_HANDLED -DBOARD_ID=$BOARD_ID $EXTRA $CFLAGS \
  -I"$M5UNIFIED_SRC/src" -I"$M5GFX_SRC/src" "$SRC_DIR/sdl_touch_buttons_test.cpp" \
  "$OBJDIR"/*.o $LDFLAGS $EXTRA -lpthread -o "$OUT"
echo "built $OUT"
