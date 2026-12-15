#!/bin/bash
# macOS SwiftUI verification.  bash verify.sh /path/to/dogwalk [output]
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "${2:-.}"
out="$(cd "${2:-.}" && pwd)"
tmp="$(mktemp -d "$out/working.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
src="$repo/DogWalkWatch/WatchRootView.swift"
swiftc -frontend -parse "$src"
swiftc -frontend -parse -DDEBUG "$src"
pkg="$repo/Packages/DogWalkCore"
build="${WATCH_SCRATCH:-$tmp/build}"
swift build --package-path "$pkg" --scratch-path "$build" > "$tmp/build.log" 2>&1 || { cat "$tmp/build.log"; exit 1; }
bin="$(swift build --package-path "$pkg" --scratch-path "$build" --show-bin-path)"
cd "$tmp"
# Only replace watchOS's TabView style and the presentation wrapper, keeping
# the production SwiftUI status page, button actions, details, and data bindings.
sed -e 's/var body: some View {/var originalBody: some View {/' -e '/\.tabViewStyle(.page)/d' "$src" > Watch.swift
cat "$here/Fixture.swift" >> Watch.swift
swiftc -parse-as-library -swift-version 5 -DDEBUG -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o \
    Watch.swift "$here/Render.swift" -o Render
./Render "$out"
