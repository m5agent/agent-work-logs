#!/bin/bash
# Rebuild the ESP-IDF 6.1 probe for one M5GFX revision.
# Usage:
#   IDF_PATH=<esp-idf 6.1> M5GFX_COMPONENT_DIR=<dir containing M5GFX/> \
#   BUILD=<build dir> EXPECT_NORMAL=<1|2> EXPECT_SHADOW=<1|2> ./build.sh
set -eu
: "${IDF_PATH:?}" "${M5GFX_COMPONENT_DIR:?}" "${BUILD:?}" "${EXPECT_NORMAL:?}" "${EXPECT_SHADOW:?}"
HERE=$(cd "$(dirname "$0")" && pwd)
PROJ=${PROJ:-${TMPDIR:-/tmp}/idf465}
mkdir -p "$PROJ/main"
cp "$HERE/CMakeLists.txt" "$PROJ/CMakeLists.txt"
cp "$HERE/main-CMakeLists.txt" "$PROJ/main/CMakeLists.txt"
cp "$HERE/main.cpp" "$HERE/check_normal.cpp" "$HERE/check_shadow.cpp" "$PROJ/main/"
. "$IDF_PATH/export.sh" >/dev/null 2>&1
cd "$PROJ"
idf.py -B "$BUILD" -DM5GFX_COMPONENT_DIR="$M5GFX_COMPONENT_DIR" \
       -DEXPECT_NORMAL="$EXPECT_NORMAL" -DEXPECT_SHADOW="$EXPECT_SHADOW" \
       set-target esp32 build

# base:      EXPECT_NORMAL=1 EXPECT_SHADOW=1
# head:      EXPECT_NORMAL=2 EXPECT_SHADOW=2
# base with EXPECT_NORMAL=2 must fail the static_assert (reproduces the bug).
