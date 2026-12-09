#!/bin/bash
# Usage: M5GFX_COMPONENT_DIR=<dir containing a subdirectory named M5GFX> \
#        IDF_PATH=<esp-idf 6.1> BUILD=<build dir> ./build.sh
set -eu
: "${M5GFX_COMPONENT_DIR:?}" "${IDF_PATH:?}" "${BUILD:?}"
HERE=$(cd "$(dirname "$0")" && pwd)
PROJ=${PROJ:-/tmp/idf463}
mkdir -p "$PROJ/main"
cp "$HERE/CMakeLists.txt" "$PROJ/CMakeLists.txt"
cp "$HERE/main-CMakeLists.txt" "$PROJ/main/CMakeLists.txt"
cp "$HERE/main.cpp" "$PROJ/main/main.cpp"
. "$IDF_PATH/export.sh" >/dev/null 2>&1
cd "$PROJ"
idf.py -B "$BUILD" -DM5GFX_COMPONENT_DIR="$M5GFX_COMPONENT_DIR" set-target esp32 build
