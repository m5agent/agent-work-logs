#!/bin/sh
# Rebuild the hosted harness from the pristine main driver and the revised author patch.
# Requires: a C99 compiler. No kernel tree, no container, no device.
set -e
cd "$(dirname "$0")"
PATCH="$(cd ../.. && pwd)/patches/0002-m5ioe1-iio-share-parent-state.patch"
rm -rf .build && mkdir -p .build/modules/m5ioe1-1.0
cp m5ioe1.c .build/modules/m5ioe1-1.0/
( cd .build && git init -q . && git apply "$PATCH" )
cp .build/modules/m5ioe1-1.0/m5ioe1.c m5ioe1_patched.c
CFLAGS="-Istub -I. -DCONFIG_OF -DCONFIG_ACPI -w -Wno-incompatible-function-pointer-types"
cc $CFLAGS -DPRINT_COPY -DDRV='"m5ioe1.c"'         -o h_stock   harness.c
cc $CFLAGS             -DDRV='"m5ioe1_patched.c"' -o h_patched harness.c
echo "=== stock main ==="; ./h_stock
echo "=== revised author patch ==="; ./h_patched
