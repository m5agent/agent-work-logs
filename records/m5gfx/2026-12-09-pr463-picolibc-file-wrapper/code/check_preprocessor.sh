#!/bin/bash
# Usage: M5GFX_BASE=<tree at develop> M5GFX_PR=<tree at PR head> ./check_preprocessor.sh
# Toolchains: ESP-IDF xtensa-esp-elf 14.2 and 15.2 (set TOOLS to ~/.espressif/tools).
set -u
: "${M5GFX_BASE:?}" "${M5GFX_PR:?}"
TOOLS=${TOOLS:-$HOME/.espressif/tools/xtensa-esp-elf}
HERE=$(cd "$(dirname "$0")" && pwd)
for TC in esp-14.2.0_20260121 esp-15.2.0_20251204; do
  CXX=$TOOLS/$TC/xtensa-esp-elf/bin/xtensa-esp32-elf-g++
  echo "### toolchain $TC"
  for SPEC in "" "--specs=picolibc.specs"; do
    echo "--- libc: ${SPEC:-newlib}"
    for HDR in string.h stdio.h; do
      printf '#include <%s>\n' "$HDR" > /tmp/mk.cpp
      printf '%s only markers: ' "$HDR"
      $CXX -std=gnu++17 $SPEC -E -dM /tmp/mk.cpp 2>/dev/null \
        | grep -E '^#define (__FILE_defined|_FILE_DEFINED|_FSTDIO|_FILE_DECLARED)' | awk '{print $2}' | tr '\n' ' '
      echo
    done
    for REV in "$M5GFX_BASE" "$M5GFX_PR"; do
      for P in probe_header_only probe_stdio_first; do
        if $CXX -std=gnu++17 $SPEC -mlongcalls -I"$REV/src" -c "$HERE/$P.cpp" -o /tmp/p.o 2>/tmp/p.err; then
          R=PASS
        else
          R="FAIL($(grep -m1 -o 'static assertion failed[^;]*\|error: .*' /tmp/p.err | cut -c1-60))"
        fi
        echo "  $(basename "$REV") $P -> $R"
      done
    done
  done
done
