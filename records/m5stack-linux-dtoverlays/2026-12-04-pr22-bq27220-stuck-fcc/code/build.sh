#!/bin/sh
# Rebuild and run the host-level harnesses for PR #22.
#
# The *.inc files are function bodies extracted verbatim from the driver:
#   git show <commit>:modules/bq27220-1.0/bq27xxx_battery.c \
#     | awk '/^static int bq27220_battery_read_design_dt/,/^}/' > read_dt_<ver>.inc
#   git show <commit>:modules/bq27220-1.0/bq27xxx_battery.c \
#     | awk '/^static void bq27220_battery_clear_stuck_fcc/,/^}/' > clear_stuck_fcc.inc
# base = a3fd3e8 (main), patched = 0f2a619 (PR head).
set -eu
cd "$(dirname "$0")"
CC=${CC:-cc}

$CC -std=gnu11 -Wall -Wextra -O1 -o helper test_clear_stuck_fcc.c
$CC -std=gnu11 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter \
    -O1 -o ab_base test_read_dt_ab.c
$CC -std=gnu11 -DPATCHED -Wall -Wextra -Wno-unused-function \
    -Wno-unused-parameter -O1 -o ab_patched test_read_dt_ab.c

echo "===== helper: boundary / ordering / error paths ====="
./helper
echo
echo "===== base a3fd3e8: probe path model ====="
./ab_base
echo
echo "===== head 0f2a619: probe path model ====="
./ab_patched
