#!/bin/sh
set -eu
HARNESS_DIR="${HARNESS_DIR:-$(cd "$(dirname "$0")" && pwd)}"
root="$1"      # M5GFX source tree
out="$2"       # output directory for objects/binary
mkdir -p "$out"
SAN="-fsanitize=address -fno-omit-frame-pointer"
CXXFLAGS="-std=c++14 -g -O1 $SAN -I $root/src -I /opt/homebrew/include"
CFLAGS="-g -O1 $SAN -I $root/src"
CC=${CC:-clang}
CXX=${CXX:-clang++}

objs=""
for f in \
  "$root/src/lgfx/v1/LGFXBase.cpp" \
  "$root/src/lgfx/v1/lgfx_v1.cpp" \
  "$root/src/lgfx/v1/lgfx_v1_panel.cpp" \
  "$root/src/lgfx/v1/lgfx_v1_platforms.cpp" \
  "$root/src/lgfx/v1/lgfx_fonts.cpp" \
  $HARNESS_DIR/host_test.cpp \
  $HARNESS_DIR/sdl_stub.cpp
do
  base=$(basename "$f" .cpp)
  # include the tree name to keep object names unique per invocation directory
  obj="$out/${base}.o"
  $CXX $CXXFLAGS -c "$f" -o "$obj"
  objs="$objs $obj"
done
for f in \
  "$root/src/lgfx/Fonts/efont/lgfx_efont_cn.c" \
  "$root/src/lgfx/Fonts/efont/lgfx_efont_ja.c" \
  "$root/src/lgfx/Fonts/efont/lgfx_efont_kr.c" \
  "$root/src/lgfx/Fonts/efont/lgfx_efont_tw.c" \
  "$root/src/lgfx/Fonts/IPA/lgfx_font_japan.c" \
  "$root/src/lgfx/utility/lgfx_miniz.c" \
  "$root/src/lgfx/utility/lgfx_pngle.c" \
  "$root/src/lgfx/utility/lgfx_qoi.c" \
  "$root/src/lgfx/utility/lgfx_qrcode.c" \
  "$root/src/lgfx/utility/lgfx_tjpgd.c"
do
  base=$(basename "$f" .c)
  obj="$out/${base}.c.o"
  $CC $CFLAGS -c "$f" -o "$obj"
  objs="$objs $obj"
done
$CXX $SAN -Wl,-dead_strip $objs -o "$out/test"
echo "built $out/test"
