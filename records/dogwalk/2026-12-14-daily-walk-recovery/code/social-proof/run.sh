#!/bin/bash
# macOS host. Run against the exact checkout being tested. No user data,
# SwiftData store, HealthKit, WCSession, interactive UI or location queries.
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d "$PWD/social-check.XXXXXXXX")"
trap 'rm -rf -- "$out"' EXIT
cd "$out"
mkdir tmp
export TMPDIR="$PWD/tmp/"
swift build --package-path "$repo/Packages/DogWalkCore" >build.log || { cat build.log; exit 1; }
pkg="$repo/Packages/DogWalkCore/.build/debug"
view="$repo/DogWalk/Views/Footprints/FootprintsAndTripsView.swift"
cp "$here/Memory.swift" "$here/Check.swift" .
sed '/^import UIKit/d;/^@Model/d;s/@Attribute(.externalStorage) //g;/^enum ImageDownsampler/,$d' "$repo/DogWalk/Models/SwiftDataModels.swift" > Models.swift
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: testSuite)!)/' "$repo/DogWalk/Services/AppSettingsStore.swift" > Settings.swift
echo 'let testSuite = UUID().uuidString' >> Settings.swift
cat > Wrist.swift <<'SW'
import DogWalkCore
import Foundation
import CoreLocation
final class WristEntry {
   let activeWalkID = UUID()
   let isRecording = true, isStarting = false, isEnding = false, pendingFinish: Bool? = nil
   let selectedDog = DogEntity(name:"Puppy")
   let customSocialIDByTitle: [String:UUID] = [:]
   var events:[WalkEventDTO] = []
SW
sed -n '/    func logEvent(/,/events.append(ev)/p' "$repo/DogWalkWatch/WatchWorkoutManager.swift"|sed 's/let loc = latestLocation ?? locationManager.location/let loc: CLLocation? = nil/' >> Wrist.swift
echo '}}' >> Wrist.swift
swiftc -parse-as-library -swift-version 5 -I "$pkg/Modules" "$pkg"/DogWalkCore.build/*.swift.o Memory.swift Settings.swift Models.swift Wrist.swift "$repo/DogWalk/Services/SocialHistory.swift" "$repo/DogWalk/Services/TransferImportExportService.swift" Check.swift -o Check
./Check
cat > MapCheck.swift <<'SW'
import DogWalkCore
import MapKit
import SwiftUI
enum TestAuthStatus { case notDetermined, authorizedAlways, denied, restricted, authorizedWhenInUse }
struct TestSession {
    var locationAuthStatus: TestAuthStatus = .notDetermined
    var latestLocation: CLLocation?
    var requests = 0
    mutating func requestCurrentLocationOnce() { requests += 1 }
}
struct TestWalk { var geoBounds: GeoBounds? }
struct TestSettings { var homeCoordinate: GeoCoordinate? }
@MainActor final class Camera {
    var session = TestSession()
    var settings = TestSettings()
    var walks = [TestWalk]()
    var cachedClusters = [PlaceCluster]()
SW
sed -n '/@State private var camera/,/@State private var selectedPlaceID/p' "$view" | sed 's/@State private //g' >> MapCheck.swift
sed -n '/    private func applyDefaultCamera/,/    \/\/ MARK: - 足迹地图模式/p' "$view" | sed 's/private func /func /' >> MapCheck.swift
cat >> MapCheck.swift <<'SW'
}
@main @MainActor struct Test {
  static func main() {
    let ui = Camera()
    ui.applyDefaultCamera(animated: false)
    precondition(ui.camera == .automatic && ui.session.requests == 0)
    ui.walks.append(TestWalk(geoBounds:GeoBounds(minLat:30,maxLat:30,minLon:120,maxLon:120)))
    ui.applyDefaultCamera(animated: false)
    precondition(ui.camera.region != nil && ui.session.requests == 0)
    let recent = ui.camera
    ui.settings.homeCoordinate = GeoCoordinate(latitude:37, longitude:-122)
    ui.applyDefaultCamera(animated: false)
    precondition(ui.camera.region != nil && ui.camera != recent && ui.session.requests == 0)
    print("Automatic, recent walk, home: 0 location requests")
    ui.requestNearby()
    precondition(ui.locating && ui.session.requests == 1)
    ui.session.locationAuthStatus = .denied
    ui.requestNearby()
    precondition(!ui.locating && ui.locationMessage != nil && ui.session.requests == 1)
    print("Explicit tap: 1 request. Denied: no retry, hint visible")
    ui.session.locationAuthStatus = .authorizedAlways
    ui.requestNearby()
    precondition(ui.locating && ui.session.requests == 2 && ui.locationMessage == nil)
    ui.session.latestLocation = CLLocation(coordinate:CLLocationCoordinate2D(latitude:35, longitude:-121),altitude:12,horizontalAccuracy:10,verticalAccuracy:1,timestamp:Date().addingTimeInterval(-180))
    ui.showNearbyIfReady()
    precondition(ui.locating && ui.nearbyCoordinate == nil)
    ui.session.latestLocation = CLLocation(latitude:35, longitude:-121)
    ui.showNearbyIfReady()
    precondition(!ui.locating && ui.nearbyCoordinate?.latitude == 35 && ui.camera.region?.center.latitude == 35)
    print("Authorized nearby: stale fix ignored, current fix accepted")
    let park = PlaceCluster(id:"park",title:"test",city:nil,centroid:GeoCoordinate(latitude:39,longitude:-122),walkIDs:[UUID()],lastVisited:.now,totalActiveSeconds:30,totalDistanceMeters:20)
    ui.requestNearby()
    ui.select(park)
    ui.session.latestLocation = CLLocation(latitude:42, longitude:-122)
    ui.showNearbyIfReady()
    precondition(!ui.locating && ui.selectedPlaceID == park.id && ui.camera.region?.center.latitude == 39)
    print("Place selection wins over a late location response")
  }
}
SW
swiftc -parse-as-library -swift-version 5 -I "$pkg/Modules" "$pkg"/DogWalkCore.build/*.swift.o "$repo/DogWalk/Services/MapCoordinateBridge.swift" MapCheck.swift -o MapCheck
./MapCheck
