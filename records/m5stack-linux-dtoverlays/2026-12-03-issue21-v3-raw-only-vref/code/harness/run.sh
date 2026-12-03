#!/bin/sh
# Rebuild the hosted harness from pristine main (a3fd3e8) and the v3 author patch.
# Requires: C99 compiler, GNU patch, git. No kernel tree, container or device.
set -e
cd "$(dirname "$0")"
PATCH="$(cd ../.. && pwd)/patches/0002-m5ioe1-iio-share-parent-state.patch"
rm -rf .build
mkdir -p .build/modules/m5ioe1-1.0
cp m5ioe1.c .build/modules/m5ioe1-1.0/
( cd .build && patch -p1 -s < "$PATCH" )
cp .build/modules/m5ioe1-1.0/m5ioe1.c m5ioe1_patched.c

rm -rf .gitapply
mkdir -p .gitapply/modules/m5ioe1-1.0
cp m5ioe1.c .gitapply/modules/m5ioe1-1.0/
( cd .gitapply && git init -q . && git apply "$PATCH" )
cp .gitapply/modules/m5ioe1-1.0/m5ioe1.c m5ioe1_gitapply.c

CFLAGS="-Istub -I. -DCONFIG_OF -DCONFIG_ACPI -w -Wno-incompatible-function-pointer-types"
cc $CFLAGS -DPRINT_COPY -DDRV='"m5ioe1.c"'         -o h_stock    harness_v3.c
cc $CFLAGS             -DDRV='"m5ioe1_patched.c"' -o h_patched  harness_v3.c
echo "=== stock main ===";          ./h_stock
echo "=== v3 patch (GNU patch) ==="; ./h_patched
echo "=== v3 patch (git apply) compile check ==="
if cc $CFLAGS -DDRV='"m5ioe1_gitapply.c"' -o h_gitapply harness_v3.c 2>gitapply-build.log; then
    echo "git apply variant compiled (unexpected)"; exit 1
else
    echo "git apply variant does not compile:"; cat gitapply-build.log
fi
