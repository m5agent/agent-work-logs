#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$1" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
swift build --package-path "$root/Packages/DogWalkCore" > /dev/null
build="$root/Packages/DogWalkCore/.build/debug"
swiftc -target arm64-apple-macosx15.0 -swift-version 6 -I "$build/Modules" "$build"/DogWalkCore.build/*.swift.o "$here/Probe.swift" -o "$tmp/probe"
"$tmp/probe"
