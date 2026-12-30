#!/bin/sh
# Rebuild the two independent ESP32-S3 probes into the directory named by $1.
set -eu
src=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
cd "$1"
for test in indexed cache; do
    xtensa-esp32s3-elf-as --text-section-literals -o "$test.o" "$src/$test.S"
    set --
    if [ "$test" = cache ]; then
        set -- --section-start=.flash.rodata=0x3c010020 --section-start=.flash.text=0x42020020
    fi
    xtensa-esp32s3-elf-ld -Ttext=0x40380000 "$@" -e _start -o "$test.elf" "$test.o"
    xtensa-esp32s3-elf-objdump -d "$test.elf" > "$test.dis"
    esptool.py --chip esp32s3 elf2image -o "$test.bin" "$test.elf"
done
shasum -a 256 indexed.bin cache.bin
