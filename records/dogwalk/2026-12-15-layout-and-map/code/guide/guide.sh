#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$1" && pwd)
out="$2"
mkdir -p "$out"
node "$here/guide.cjs" "${3:-$root}" "$out/examples.jsonl" "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
pkg="$root/Packages/DogWalkCore"
swift build --package-path "$pkg" >/dev/null
d=$(swift build --package-path "$pkg" --show-bin-path)
swiftc -parse-as-library -swift-version 5 -I "$d/Modules" "$d"/DogWalkCore.build/*.swift.o "$here/Guide.swift" -o "$tmp/guide"
"$tmp/guide" "$out/examples.jsonl"
