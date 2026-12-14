#!/bin/bash
# macOS host only. Provide a DogWalk checkout. The extracted source, fake
# device data and transfer queue live in a new disposable directory.
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d "$PWD/watch-check.XXXXXXXX")"
trap 'rm -rf -- "$out"' EXIT
cd "$out"
mkdir temp
export TMPDIR="$out/temp/"
swift build --package-path "$repo/Packages/DogWalkCore" > build.log || { cat build.log; exit 1; }
pkg="$repo/Packages/DogWalkCore/.build/debug"
python3 "$here/extract.py" "$repo/DogWalkWatch/WatchWorkoutManager.swift" > Manager.swift
cat "$here/Scenarios.swift" >> Manager.swift
swiftc -parse-as-library -swift-version 5 -I "$pkg/Modules" "$pkg"/DogWalkCore.build/*.swift.o "$here/Doubles.swift" Manager.swift -o WatchCheck
./WatchCheck
