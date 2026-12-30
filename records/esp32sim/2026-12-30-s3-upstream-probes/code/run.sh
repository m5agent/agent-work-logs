#!/bin/sh
# Run from the esp32sim root. Arguments are executable, probe binary and base|head.
set -eu
sim=$1
app=$2
expect=$3
case "$(basename "$app")" in
    indexed.bin) boot=app; seconds=1; marker=LSOK; peek=0x3fca0010,2; failure='unimplemented at 40380036 : ee.ldxq.32'; check='3fca0014: 12345678' ;;
    cache.bin)   boot=rom; seconds=0.05; marker=CHOK; peek=0x600c4034,3; failure='last bus fault: write 0x3c000024'; check='600c403c: 00000400' ;;
    *) exit 2 ;;
esac
fw=web/wasm/fw
for mode in jit no-jit; do
    set --
    if [ "$mode" = no-jit ]; then set -- --no-jit; fi
    rc=0
    output=$("$sim" --chip s3 --board none --boot "$boot" --rom "$fw/esp32s3_rev0_rom.elf" \
        --flash-mb 8 --psram-mb 2 --bootloader "$fw/public/hello-bootloader.bin" \
        --ptable "$fw/public/hello-ptable.bin" --app "$app" --max-seconds "$seconds" \
        --timeout 5s --console uart0 --exit-on "$marker" --peek "$peek" "$@" 2>&1) || rc=$?
    printf '%s %s rc=%s\n' "$expect" "$mode" "$rc"
    case "$expect" in
        base)
            test "$rc" = 1
            printf '%s\n' "$output" | grep -F "$failure"
            ;;
        head)
            test "$rc" = 0
            printf '%s\n' "$output" | grep -F "matched on uart0"
            printf '%s\n' "$output" | grep -F "$check"
            ;;
        *) exit 2 ;;
    esac
done
