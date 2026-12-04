#!/bin/bash
# usage: ./merge.sh <builddir> <sketchname> <out.bin>
set -e
B="$1"; S="$2"; OUT="$3"
CORE=~/Library/Arduino15/packages/esp32/hardware/esp32/3.3.13
BOOTAPP=$(find "$CORE" -name boot_app0.bin | head -1)
ESPTOOL=$(find ~/Library/Arduino15/packages/esp32/tools/esptool_py -name esptool -type f | head -1)
echo "boot_app0=$BOOTAPP"
echo "esptool=$ESPTOOL"
"$ESPTOOL" --chip esp32p4 merge-bin -o "$OUT" --flash-mode dio \
  --flash-freq 80m --flash-size 16MB --pad-to-size 16MB \
  0x2000 "$B/$S.ino.bootloader.bin" \
  0x8000 "$B/$S.ino.partitions.bin" \
  0xe000 "$BOOTAPP" \
  0x10000 "$B/$S.ino.bin"
sha256sum "$OUT" 2>/dev/null || shasum -a 256 "$OUT"
ls -l "$OUT"
