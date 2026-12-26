#!/usr/bin/env bash
# Replays the controller regression on fresh copies of both images.
set -euo pipefail
if [[ $# -ne 2 ]]; then
    echo "usage: bash run.sh {cores3|tab5|tab5-loaded} IMAGE_DIR" >&2
    exit 2
fi
: "${ESP32SIM:?set ESP32SIM to the esp32sim release binary}"
: "${ESP32SIM_ROM_DIR:?set ESP32SIM_ROM_DIR to the ROM directory}"
case "$1" in
    cores3) chip=s3; board=m5stack-cores3; psram=8; pins=2,1 ;;
    tab5|tab5-loaded) chip=p4; board=m5stack-tab5-auto; psram=32; pins=53,54 ;;
    *) echo "unknown profile $1" >&2; exit 2 ;;
esac
rom="$ESP32SIM_ROM_DIR/esp32${chip}_rev0_rom.elf"
work=$(mktemp -d "${TMPDIR:-/tmp}/i2c-run.XXXXXX")
trap 'rm -rf "$work"' EXIT
shasum -a 256 "$ESP32SIM" "$rom" "$2/old.bin" "$2/fix.bin"
for v in old fix; do
    for port in empty cardkb; do
        args=()
        if [[ $port == cardkb ]]; then
            args=(--i2c-unit "$pins,cardkb,1,65,66")
        fi
        cp "$2/$v.bin" "$work/flash.bin"
        "$ESP32SIM" --chip "$chip" --board "$board" --flash-mb 16 --psram-mb "$psram" \
            --flash-image "$work/flash.bin" --boot rom --rom "$rom" --max-seconds 3 \
            --console both --no-dump --debug i2c ${args[@]+"${args[@]}"} >"$work/serial" 2>"$work/bus"
        printf '%s %s %s\n' "$1" "$v" "$port"
        cat "$work/serial" "$work/bus" >"$work/output"
        grep -a '^PROBE ' "$work/output" | awk '!seen[$0]++'
        grep -aq 'PROBE complete' "$work/output"
        if [[ $v == fix ]]; then
            grep -aq 'PROBE empty_addr=0x08 not_found=100 ack=0 other=0' "$work/output"
            if [[ $port == cardkb ]]; then
                grep -aq 'PROBE cardkb_probe=0x0' "$work/output"
                grep -aFq 'PROBE cardkb_read[0]=0x0 data=0x00' "$work/output"
                grep -aFq 'PROBE cardkb_read[1]=0x0 data=0x41' "$work/output"
                grep -aFq 'PROBE cardkb_read[2]=0x0 data=0x42' "$work/output"
            else
                grep -aq 'PROBE cardkb_probe=0x105' "$work/output"
            fi
            if [[ $1 != tab5-loaded ]]; then
                grep -aq 'PROBE absent_rx=0x103 data=0xa5' "$work/output"
                grep -aq 'PROBE after_rx=0x105' "$work/output"
            fi
        fi
    done
done
