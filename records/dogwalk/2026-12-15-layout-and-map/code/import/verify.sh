#!/bin/bash
# macOS 26 SwiftUI + AppKit. Usage: bash verify.sh PATH_TO_DOGWALK OUTPUT_DIR
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$2"
out="$(cd "$2" && pwd)"
tmp="$(mktemp -d "$out/working.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
pkg="$repo/Packages/DogWalkCore"
app="$repo/DogWalk"
build="${IMPORT_CHECK_SCRATCH:-$tmp/build}"
swift build --package-path "$pkg" --scratch-path "$build" > "$tmp/build.log" 2>&1 || { cat "$tmp/build.log"; exit 1; }
bin="$(swift build --package-path "$pkg" --scratch-path "$build" --show-bin-path)"
cd "$tmp"
python3 "$here/adapt.py" "$app/Views/Settings"
swiftc -parse-as-library -swift-version 5 -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o \
    "$app"/Theme/*.swift "$app"/Views/Walks/{HomeActions,HomeNavigation}.swift "$app/Services/AppSettingsStore.swift" \
    ThemeAndLayoutSettingsView.swift AgentLayoutImportSheet.swift "$here/Fixture.swift" "$here/Render.swift" -o Render
./Render "$out" --default-layout
./Render "$out" --narrow
./Render "$out" --editors
./Render "$out"
./Render "$out" --existing-theme
