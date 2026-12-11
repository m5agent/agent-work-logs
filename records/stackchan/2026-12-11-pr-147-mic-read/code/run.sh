#!/usr/bin/env bash
# Rebuild the extracted Read() bodies from the pinned sources and run the host test.
# Usage: STACKCHAN_REPO=/path/to/StackChan PR_XIAOZHI=/path/to/xiaozhi-esp32 ./run.sh
set -euo pipefail
REPO="${STACKCHAN_REPO:?set STACKCHAN_REPO to the StackChan checkout}"
XIAOZHI="${PR_XIAOZHI:?set PR_XIAOZHI to the patched xiaozhi-esp32 checkout (PR head)}"

# Base body: pristine xiaozhi-esp32 v2.5.2 HEAD (49b4380b), before the StackChan patch.
git -C "$XIAOZHI" show HEAD:main/boards/m5stack/core-s3/cores3_audio_codec.cc \
  | sed -n '/^int CoreS3AudioCodec::Read/,/^}/p' > read_base.cc

# PR body: the patched file in the working tree.
sed -n '/^int CoreS3AudioCodec::Read/,/^}/p' \
  "$XIAOZHI/main/boards/m5stack/core-s3/cores3_audio_codec.cc" > read_pr.cc

cat prelude.inc read_base.cc tests.inc > test_base.cc
cat prelude.inc read_pr.cc   tests.inc > test_pr.cc
g++ -std=c++17 -Wall -Wextra -O0 -o test_base test_base.cc
g++ -std=c++17 -Wall -Wextra -O0 -o test_pr   test_pr.cc
echo "=== pristine v2.5.2 (pre-PR)"; ./test_base || true
echo "=== PR head"; ./test_pr
