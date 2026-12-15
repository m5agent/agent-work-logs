#!/bin/bash
set -euo pipefail
cd "$1/Packages/DogWalkCore"
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
dev="$(xcode-select -p)/Library/Developer"
args=(--scratch-path "$build")
if [[ -d "$dev/Frameworks/Testing.framework" ]]; then
    args+=(-Xswiftc -F -Xswiftc "$dev/Frameworks" -Xlinker -rpath -Xlinker "$dev/Frameworks"
           -Xlinker -F -Xlinker "$dev/Frameworks" -Xlinker -rpath -Xlinker "$dev/usr/lib")
fi
swift test "${args[@]}" > "$build/results" 2>&1 || { cat "$build/results"; exit 1; }
sed -n '/Test run started/,$p' "$build/results"
