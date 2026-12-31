#!/usr/bin/env bash
# Reproduce the ThreadSanitizer check for m5stack/StackChan-BSP PR #14.
# Usage: ./run_tsan.sh /path/to/StackChan-BSP <base-ref> <pr-ref>
set -euo pipefail
REPO=${1:?repo path}
BASE_REF=${2:?base ref}
PR_REF=${3:?pr ref}
HERE="$(cd "$(dirname "$0")" && pwd)"
run_one() {
  name=$1
  srcdir=$2
  out=$(mktemp -d)
  clang++ -std=c++17 -g -O1 -fsanitize=thread -pthread \
    -I"$HERE/stubs" -I"$srcdir" \
    "$srcdir/src/utils/motion/motion.cpp" "$srcdir/src/utils/motion/servo.cpp" \
    "$srcdir/src/utils/uitk/src/core/easing/ease.cpp" \
    "$srcdir/src/utils/uitk/src/core/animation/animate_value/animate_value.cpp" \
    "$srcdir/src/utils/uitk/src/core/animation/animate/animate.cpp" \
    "$srcdir/src/utils/uitk/src/core/animation/generators/easing/easing.cpp" \
    "$srcdir/src/utils/uitk/src/core/animation/generators/spring/spring.cpp" \
    "$srcdir/src/utils/uitk/src/core/hal/hal.cpp" \
    "$HERE/harness.cpp" -o "$out/harness"
  TSAN_OPTIONS="halt_on_error=0" "$out/harness" > "$out/run.log" 2>&1 || true
  echo "== $name races: $(grep -c 'WARNING: ThreadSanitizer: data race' "$out/run.log")"
  echo "log: $out/run.log"
}
git -C "$REPO" checkout -q "$BASE_REF"
run_one base "$REPO"
git -C "$REPO" checkout -q "$PR_REF"
run_one pr14 "$REPO"
