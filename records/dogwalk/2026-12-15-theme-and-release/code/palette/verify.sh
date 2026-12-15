#!/bin/bash
set -euo pipefail
root=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
pkg="$root/Packages/DogWalkCore"
swift build --package-path "$pkg" >/dev/null
d=$(swift build --package-path "$pkg" --show-bin-path)
swiftc -parse-as-library -swift-version 5 -I "$d/Modules" "$d"/DogWalkCore.build/*.swift.o "$root/DogWalk/Services/AppSettingsStore.swift" "$root"/DogWalk/Theme/*.swift "$here/Render.swift" -o "$tmp/replay"
"$tmp/replay" "$2"
