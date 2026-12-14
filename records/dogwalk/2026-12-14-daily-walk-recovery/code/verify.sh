#!/bin/bash
# Run with the repository as argument. Keep generated data and build output separate.
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
cd "$out"
mkdir -p agent watch tmp
export TMPDIR="$PWD/tmp/"
app="$repo/DogWalk"
pkg="$repo/Packages/DogWalkCore"
swift build --package-path "$pkg" --scratch-path "$out/build" > build.log 2>&1 || { cat build.log; exit 1; }
bin="$(swift build --package-path "$pkg" --scratch-path "$out/build" --show-bin-path)"

# Keep model conversions and save helper. Replace SwiftData storage, omit UIKit.
sed '/^import UIKit$/d; /^import SwiftData$/d; /^@Model$/d; s/@Attribute(.externalStorage) //g; /^enum ImageDownsampler/,$d' \
    "$app/Models/SwiftDataModels.swift" > Models.swift
# Never read the user's shared app preferences.
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)/' \
    "$app/Services/AppSettingsStore.swift" > Settings.swift
grep -qF 'static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)' Settings.swift

# Compile named members directly, without rendering SwiftUI or running WatchKit.
cat > Selection.swift <<'SW'
import CoreLocation
import Foundation
import DogWalkCore

@MainActor final class WalkSessionManager {
    static let shared = WalkSessionManager()
    var statusBanner: String?
    func syncDogsCatalogToWatch() {}
    func afterDataChanged(context: ModelContext) {}
}

@MainActor final class Selection {
    var saveFailed = false
    init(context: ModelContext, dog: DogEntity) { self.context = context; self.dog = dog }
    let context: ModelContext
    let dog: DogEntity
    let settings = AppSettingsStore.shared
    let session = WalkSessionManager.shared
    func dismiss() {}
    var walks: [WalkEntity] {try! context.fetch(FetchDescriptor<WalkEntity>())}
    var allDogs: [DogEntity] {try! context.fetch(FetchDescriptor<DogEntity>())}
    var allEvents: [WalkEventEntity] {try! context.fetch(FetchDescriptor<WalkEventEntity>())}
SW
sed -n '/^    private var cutoff14Days:/,/^    }$/p; /^    private var recentWalks:/,/^    }$/p; /^    private var recentPoops:/,/^    }$/p' \
    "$app/Views/Dogs/VetSummarySheet.swift" >> Selection.swift
sed -n '/^    private func deleteDog(/,/^    }$/p' "$app/Views/Dogs/DogsHubView.swift" >> Selection.swift
cat >> Selection.swift <<'SW'
    func remove(_ a: DogEntity) {deleteDog(a)}
    func counts() -> [Int] {[recentWalks.count, recentPoops.count]}
}

final class WristEntry {
    let selectedDog = DogEntity(name:"Puppy")
    let customSocialIDByTitle: [String:UUID] = [:]
    let activeWalkID = UUID()
    let isRecording = true, isEnding = false, isStarting = false
    let pendingFinish: WalkRecordDTO? = nil
    var events: [WalkEventDTO] = []
SW
# Retain recording guards and DTO construction. No GPS, checkpoint, haptics or transport.
sed -n '/^    func logEvent(/,/^        events.append(ev)$/p' "$repo/DogWalkWatch/WatchWorkoutManager.swift" |
    sed 's/let loc = latestLocation ?? locationManager.location/let loc: CLLocation? = nil/' >> Selection.swift
cat >> Selection.swift <<'SW'
    }
}
struct ProgressCheck {
    let dog: DogEntity
    let allExposures: [SocialExposureEntity]
SW
social="$app/Views/Dogs/SocializationView.swift"
sed -n '/^    private var dogExposures:/,/^    }$/p' "$social" >> Selection.swift
echo '    func positive(_ item: SocialItemDTO) -> Int {' >> Selection.swift
sed -n '/let exps = dogExposures.filter/p; /let positiveCount = exps.filter/p' "$social" >> Selection.swift
echo '        return positiveCount
    }
}' >> Selection.swift

swiftc -parse-as-library -swift-version 5 -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o \
    Models.swift Settings.swift Selection.swift "$here/Memory.swift" "$here/Scenarios.swift" \
    "$app/Services/TransferImportExportService.swift" "$app/Services/AgentExportService.swift" \
    "$app/Services/SocialHistory.swift" -o Scenarios
./Scenarios
# A separate process, not the compiler or any previous test, measures one two-volume scenario.
if [ -n "${2:-}" ]; then
    /usr/bin/time -l ./Scenarios --volume-only > "$2" 2> metric.txt
    grep -E 'maximum resident set size|peak memory footprint' metric.txt >> "$2"
fi
python3 "$here/client.py" "$repo/tools/dogwalk-mcp/dogwalk_mcp.py" agent watch
