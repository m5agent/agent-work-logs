#!/bin/sh
# Usage:
#   esptool-flash-verify.sh <serial-url> <firmware.bin>
# Start esp-emu beforehand in ESP32-S3 UART download mode with --uart-tcp.
set -eu
PORT="$1"
IMAGE="$2"

python3 -m esptool -p "$PORT" --chip esp32s3 --before no-reset --after no-reset \
  flash-id
python3 -m esptool -p "$PORT" --chip esp32s3 --before no-reset --after no-reset \
  write-flash --flash-size 16MB --compress 0x0 "$IMAGE"
python3 -m esptool -p "$PORT" --chip esp32s3 --before no-reset --after no-reset \
  verify-flash --flash-size 16MB 0x0 "$IMAGE"
