#!/bin/bash
# Compare production observation + attribution handling with a deterministic service.
set -euo pipefail
repo=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
pkg="$repo/Packages/DogWalkCore"
swift build --package-path "$pkg" >/dev/null
d=$(swift build --package-path "$pkg" --show-bin-path)
src=DogWalk/Services/WeatherService.swift
git -C "$repo" show 91ca0501f75447b48c494fce29c1370b23c7f452:$src > before.swift
cp "$repo/$src" after.swift
for stage in before after; do
  sed '/^import WeatherKit/d; /^    private static func mapCondition/,$d' "$stage.swift" > Service.swift
  echo '    private static func mapCondition(_ condition: String) -> WalkWeatherCondition { .clear }' >>Service.swift
  echo '    private static func legacyWMOCode(for condition: WalkWeatherCondition) -> Int { 0 }' >>Service.swift
  echo '}' >>Service.swift
  swiftc -parse-as-library -swift-version 5 -I "$d/Modules" "$d"/DogWalkCore.build/*.swift.o Service.swift "$here/Weather.swift" -o check
  ./check "$stage"
done
