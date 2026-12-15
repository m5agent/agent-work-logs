#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
build="$here/swift-build/debug"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
swiftc -target arm64-apple-macosx15.0 -swift-version 6 -I "$build/Modules" "$build"/DogWalkCore.build/*.swift.o "$here/DeepSeek.swift" -o "$tmp/probe"
"$tmp/probe" "$1"
