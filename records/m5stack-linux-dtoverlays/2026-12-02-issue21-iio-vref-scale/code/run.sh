#!/bin/sh
# Reproduce the reported attribute sequence on the stock driver and on the fix.
set -e
cd "$(dirname "$0")"
./build.sh
echo "=== stock main (a3fd3e8) ==="
./h_stock
echo
echo "=== with the issue's proposed fix ==="
./h_patched
