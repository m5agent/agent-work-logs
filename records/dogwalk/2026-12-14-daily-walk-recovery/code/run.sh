#!/bin/bash
# macOS 26, Apple Silicon, Swift 6.3 and Python 3.13. Use a clean disposable checkout.
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$2"
out="$(cd "$2" && pwd)"
date -Iseconds > "$out/start.txt"
bash "$here/test-core.sh" "$repo" > "$out/swift.log"
(cd "$repo/tools/dogwalk-mcp" && PYTHONDONTWRITEBYTECODE=1 python3 -m unittest -v test_dogwalk_mcp.py) > "$out/python.log" 2>&1
bash "$here/verify.sh" "$repo" "$out/memory.log" > "$out/roundtrip.log"
python3 "$here/assets.py" "$repo" >> "$out/roundtrip.log"
bash "$here/watch-check/run.sh" "$repo" > "$out/watch.log"
python3 "$here/phone.py" "$repo" > "$out/phone.log"
bash "$here/social-proof/run.sh" "$repo" > "$out/social.log"
bash "$here/card.sh" "$repo" > "$out/card.log"
bash "$here/home-check/verify.sh" "$repo" "$out" > "$out/home.log"
date -Iseconds > "$out/end.txt"
