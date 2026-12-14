#!/bin/bash
# Run in a disposable directory with a clean checkout as the only argument.
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
test "$(git -C "$repo" rev-parse HEAD)" = 1bff1bca3f4e77441b2409fdb9dda0945d0f55b6
test -z "$(git -C "$repo" status --porcelain --untracked-files=no)"
out="$(mktemp -d "$PWD/validation.XXXXXXXX")"
cd "$out"
mkdir -p agent tmp
export TMPDIR="$PWD/tmp/"
pkg="$repo/Packages/DogWalkCore"
app="$repo/DogWalk"
# Keep entity transformations, use test memory storage instead of SwiftData.
sed '5,6d;/^@Model/d;s/@Attribute(.externalStorage) //g;522,$d' "$app/Models/SwiftDataModels.swift" > Models.swift
# Use isolated preferences so the backup never sees any actual user settings.
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)/' "$app/Services/AppSettingsStore.swift" > Settings.swift
# Exercise the original predicates against fresh memory fetches. No view rendering.
cat > Selection.swift <<'SW'
import Foundation

import DogWalkCore
@MainActor struct Selection {
    let context: ModelContext
    let dog: DogEntity
    let settings = AppSettingsStore.shared
    var walks: [WalkEntity] {try! context.fetch(FetchDescriptor<WalkEntity>())}
    var allDogs: [DogEntity] {try! context.fetch(FetchDescriptor<DogEntity>())}
    var allEvents: [WalkEventEntity] {try! context.fetch(FetchDescriptor<WalkEventEntity>())}
SW
sed -n '25,54p' "$app/Views/Dogs/VetSummarySheet.swift" >> Selection.swift
sed -n '609,633p' "$app/Views/Dogs/DogsHubView.swift" >> Selection.swift
cat >> Selection.swift <<'SW'
    }
    func remove(_ a: DogEntity) {deleteDog(a)}
    func counts() -> [Int] {[recentWalks.count, recentPoops.count]}
}
// The optional Watch UI layout notification is never needed by these scenarios.
@MainActor final class WalkSessionManager {
    static let shared = WalkSessionManager()
    var statusBanner: String?
    func syncDogsCatalogToWatch() { fatalError("Watch path outside this test") }
}
SW
# Assemble the Watch event builder and the phone progress calculation from source.
cat >> Selection.swift <<'SW'
import CoreLocation
final class WristEntry {
    let selectedDog = DogEntity(name:"Puppy")
    let customSocialIDByTitle: [String:UUID] = [:]
    let activeWalkID = UUID()
    var events: [WalkEventDTO] = []
SW
sed -n '275,304p' "$repo/DogWalkWatch/WatchWorkoutManager.swift" | sed 's/let loc = latestLocation ?? locationManager.location/let loc: CLLocation? = nil/' >> Selection.swift
cat >> Selection.swift <<'SW'
    }
}
struct ProgressCheck {
    let dog: DogEntity
    let allExposures: [SocialExposureEntity]
SW
sed -n '25,27p' "$app/Views/Dogs/SocializationView.swift" >> Selection.swift
echo '    func positive(_ item:SocialItemDTO) -> Int {' >> Selection.swift
sed -n '73,74p' "$app/Views/Dogs/SocializationView.swift" >> Selection.swift
echo '        return positiveCount
    }
}' >> Selection.swift
swiftc -parse-as-library -swift-version 5 -I "$pkg/.build/debug/Modules" "$pkg"/.build/debug/DogWalkCore.build/*.swift.o Models.swift Settings.swift Selection.swift "$here/Memory.swift" "$app/Services/TransferImportExportService.swift" "$app/Services/AgentExportService.swift" "$here/Scenarios.swift" -o Scenarios
./Scenarios
python3 "$here/client.py" "$repo/tools/dogwalk-mcp/dogwalk_mcp.py" agent
