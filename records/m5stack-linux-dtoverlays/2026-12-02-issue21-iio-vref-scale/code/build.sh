#!/bin/sh
# Build the hosted harness twice: stock driver vs the fix proposed in issue #21.
# Requirements: clang or gcc with C99. No kernel tree, no container.
set -e
cd "$(dirname "$0")"
CFLAGS="-Istub -I. -DCONFIG_OF -DCONFIG_ACPI -Wno-incompatible-function-pointer-types -w"
cc $CFLAGS -DPRINT_COPY -DDRV='"m5ioe1.c"'         -o h_stock   harness.c
cc $CFLAGS             -DDRV='"m5ioe1_patched.c"' -o h_patched harness.c
echo "built: h_stock h_patched"
