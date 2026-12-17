#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
repo=$(cd "${1:-../../dogwalk}" && pwd)
work=$(mktemp -d "$PWD/.build.XXXXXXXX")
trap 'rm -r "$work"' EXIT
export TMPDIR="$work" CLANG_MODULE_CACHE_PATH="$work/module-cache"
export SWIFT_MODULECACHE_PATH="$work/module-cache"
mkdir -p "$work/commands" "$work/module-cache"
python3 assemble.py "$repo" "$work"
swiftc -j 4 -swift-version 6 -module-name DogWalkCore -emit-module -emit-library "$work"/core/*.swift -o "$work/libDogWalkCore.dylib"
swiftc -j 4 -swift-version 5 -parse-as-library -I "$work" -L "$work" -lDogWalkCore \
  "$repo/DogWalk/Intents/DogWalkAppIntents.swift" "$repo/DogWalkWatch/WatchStartWalkIntent.swift" \
  "$repo/DogWalk/Theme/DogWalkTheme.swift" "$work"/{Settings,Paths}.swift Probe.swift -o "$work/Probe"
(
  printf 'revision %s\n' "$(git -C "$repo" rev-parse HEAD)"
  swift --version | head -1
  printf 'scope local macOS harness / in-memory adapter in place of SwiftData / synthetic records\n'
  "$work/Probe" "$work/commands"
  cat "$work/phrases.txt"
  printf 'NOT RUN voice recognition, watch pairing, GPS, HealthKit authorization/read/write, NFC, system UI\n'
) | tee log.txt
