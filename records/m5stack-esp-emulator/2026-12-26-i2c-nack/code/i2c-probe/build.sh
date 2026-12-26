#!/usr/bin/env bash
# Requires ESP-IDF v5.5.5 with its target toolchain and Python environment active.
set -euo pipefail
if [[ $# -ne 2 ]]; then
    echo "usage: bash build.sh {cores3|tab5|tab5-loaded} NEW_OUTPUT_DIR" >&2
    exit 2
fi
case "$1" in
    cores3) chip=esp32s3 ;;
    tab5|tab5-loaded) chip=esp32p4 ;;
    *) echo "unknown profile $1" >&2; exit 2 ;;
esac
: "${IDF_PATH:?activate ESP-IDF v5.5.5 first}"
test "$(git -C "$IDF_PATH" rev-parse HEAD)" = b774170ff46c393eeb5e495ea37936038d3f4f4f || {
    echo "Expected ESP-IDF v5.5.5" >&2
    exit 1
}
src=$(cd "$(dirname "$0")" && pwd)
mkdir "$2"
out=$(cd "$2" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/i2c-probe.XXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir main components
cp "$src/main/CMakeLists.txt" main/
cp "$src/sdkconfig.$chip" sdkconfig.defaults
cp -R "$IDF_PATH/components/esp_driver_i2c" components/
if [[ $chip == esp32p4 ]]; then
    sed 's/cores3_nack_probe/tab5_nack_probe/' "$src/CMakeLists.txt" >CMakeLists.txt
else
    cp "$src/CMakeLists.txt" .
fi
case "$1" in
    cores3) cp "$src/main/probe.c" main/ ;;
    tab5) sed 's/\.sda_io_num = 2, \.scl_io_num = 1,/.sda_io_num = 53, .scl_io_num = 54,/' "$src/main/probe.c" >main/probe.c ;;
    tab5-loaded) cp "$src/main/tab5-loaded.c" main/probe.c ;;
esac
driver=components/esp_driver_i2c/i2c_master.c
base=735507283d5b2f9fb363a1901172dbd9e847945d
fix=1d76676c781a3c26e8bbc5949f946dc9d3cd35a4
curl -fsSL "https://raw.githubusercontent.com/espressif/esp-idf/$base/$driver" -o "$driver"
curl -fsSL "https://github.com/espressif/esp-idf/commit/$fix.patch" -o fix.patch
echo "ec60ff88f7c922bb16d43b99a006e4e8d7fbaf6d1677737b077e25e05b81294b  $driver" | shasum -a 256 -c -
echo 'eb38a89811b38d5f83d4b958670a55c89578d0821d1e687ceed55d20dede46c7  fix.patch' | shasum -a 256 -c -
export IDF_COMPONENT_MANAGER=0
cmake -S . -B build -G Ninja -DIDF_TARGET="$chip" -DPYTHON="$(command -v python)"
for name in old fix; do
    if [[ $name == fix ]]; then
        git apply --check --no-index fix.patch
        git apply --no-index fix.patch
        echo "89de78de4ea74027030ae333a5d1f1ee6d6e5c2236258b4c1fcb296dc8f27516  $driver" | shasum -a 256 -c -
    fi
    cmake --build build --parallel 4
    (cd build && python -m esptool --chip "$chip" merge_bin --fill-flash-size 16MB -o "$out/$name.bin" @flash_args)
    shasum -a 256 "$out/$name.bin"
done
