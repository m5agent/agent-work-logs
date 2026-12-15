#!/bin/bash
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$repo"
src=DogWalk/Views/Footprints/FootprintsAndTripsView.swift
base=91ca0501f75447b48c494fce29c1370b23c7f452
git show "$base:$src" > "$tmp/before.swift"
git show "$base:Config/DogWalk-Info.plist" > "$tmp/before.plist"
cp "$src" "$tmp/after.swift"
cp Config/DogWalk-Info.plist "$tmp/after.plist"
swift build --package-path Packages/DogWalkCore --scratch-path "$tmp/swift" > "$tmp/build.log" || { tail -30 "$tmp/build.log"; exit 1; }
for label in before after; do
    python3 - "$tmp" "$here" "$label" <<'PY'
from pathlib import Path
import sys
tmp,here,label = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
src=(tmp/f"{label}.swift").read_text()
body=src.split(".task(id: refreshKey) {",1)[1].split("// 仅对最近",1)[0]
if label=="before":
    body += "\n".join(l for l in src.splitlines() if "let cities = " in l or "let totalKm = " in l)
    body += "\ncachedCityCount = cities.count\ncachedDistanceMeters = totalKm"
else:
    assert 'CreateTripSheet(allWalks: walks.filter { $0.source != .healthKit }' in src
(tmp/"main.swift").write_text((here/"footprint.swift").read_text().replace("// VIEW_LOGIC",body))
PY
    swiftc "$tmp/main.swift" -I "$tmp/swift/debug/Modules" "$tmp/swift/debug/DogWalkCore.build/"*.swift.o -o "$tmp/$label"
    parent=$(plutil -extract UTExportedTypeDeclarations.0.UTTypeConformsTo.0 raw "$tmp/$label.plist")
    "$tmp/$label" "$label" "$parent" "$tmp"
done
