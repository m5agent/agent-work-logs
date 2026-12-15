#!/bin/bash
set -euo pipefail
r="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
export TMPDIR="$PWD/scratch/"; mkdir scratch
pkg="$r/Packages/DogWalkCore"
build="$scratch/build"
if [[ -n "${SHARE_BUILD:-}" ]]; then build="$SHARE_BUILD"; fi
swift build --package-path "$pkg" --scratch-path "$build" > build.log || { tail -20 build.log; exit 1; }
bin="$build/debug"
sed '/^import SwiftData/d;/^import UIKit/d;/^@Model/d;s/@Attribute(.externalStorage) //g;/^enum ImageDownsampler/,$d' "$r/DogWalk/Models/SwiftDataModels.swift" > Models.swift
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)/' "$r/DogWalk/Services/AppSettingsStore.swift" > Settings.swift
sed 's/UIImage/NSImage/g;s/uiImage/nsImage/g;/navigationBarTitleDisplayMode/d;/^import SwiftData/d;s/@Environment(\\.modelContext) private var context/private let context = ModelContext(ModelContainer())/' "$r/DogWalk/Views/Walks/WalkShareCardSheet.swift" > Card.swift
sed -i '' 's/@Environment(AppSettingsStore.self) private var settings/private let settings = AppSettingsStore.shared/' Card.swift
# AppKit snapshots use a bottom-left origin, UIKit and SwiftUI a top-left origin.
sed -i '' 's/coordinates.map { map.point(for: \$0) }/coordinates.map { c in let p = map.point(for: c); return CGPoint(x: p.x, y: map.image.size.height - p.y) }/' Card.swift
swiftc -swift-version 5 -strict-concurrency=complete -I "$bin/Modules" -typecheck Models.swift Settings.swift "$r/DogWalk/Services/MapCoordinateBridge.swift" "$r/DogWalk/Theme/DogWalkTheme.swift" Card.swift "$here/Memory.swift"
echo 'PASS macOS typecheck'
source "$here/Click.sh"
# A mutable test box allows direct deterministic access to @State values outside a SwiftUI host.
sed -i '' 's/@State private var/@TrialValue private var/g' Card.swift
sed -i '' '/worker.start {/i\
        if Trial.suppressMapCallback { return }
' Card.swift
cat >>Card.swift <<'SWIFT'
@propertyWrapper private final class TrialValue<T> {
    var wrappedValue:T
    var projectedValue: Binding<T> { Binding(get:{self.wrappedValue},set:{self.wrappedValue=$0}) }
    init(wrappedValue:T){self.wrappedValue=wrappedValue}
}
SWIFT
cat "$here/Trial.swift" >> Card.swift
swiftc -O -parse-as-library -swift-version 5 -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o Models.swift Settings.swift "$r/DogWalk/Services/MapCoordinateBridge.swift" "$r/DogWalk/Theme/DogWalkTheme.swift" Card.swift "$here/Memory.swift" -o Trial
./Trial "$here"
