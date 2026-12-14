#!/bin/bash
set -euo pipefail
r="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
swift build --package-path "$r/Packages/DogWalkCore" > /dev/null
build="$r/Packages/DogWalkCore/.build/debug"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
mkdir tmp
export TMPDIR="$PWD/tmp"
sed '/^import SwiftData/d;/^import UIKit/d;/^@Model/d;s/@Attribute(.externalStorage) //g;/^enum ImageDownsampler/,$d' "$r/DogWalk/Models/SwiftDataModels.swift" > Models.swift
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)/' "$r/DogWalk/Services/AppSettingsStore.swift" > Settings.swift
sed 's/UIImage/NSImage/g;s/uiImage/nsImage/g;/navigationBarTitleDisplayMode/d' "$r/DogWalk/Views/Walks/WalkShareCardSheet.swift" > Card.swift
cat >>Card.swift <<'SWIFT'
struct DogWalkThemePalette {
    let canvas = Color.white, accent = Color.green, onAccent = Color.white
    static func resolve(spec: AgentUILayoutSpec, systemScheme: ColorScheme) -> Self { Self() }
}
extension Color { init?(hex:String) {self = .black} }
extension View { func warmCard(_ palette:DogWalkThemePalette,padding:Int) -> some View { self } }
SWIFT
swiftc -typecheck -target arm64-apple-macosx15.0 -swift-version 5 -I "$build/Modules" Models.swift Settings.swift Card.swift "$here/Memory.swift"
echo 'SwiftUI macOS compatibility typecheck passed'
sed -i '' 's/@Environment(AppSettingsStore.self) private var settings/private let settings = AppSettingsStore.shared/' Card.swift
cat >> Card.swift <<'SWIFT'
@main @MainActor struct Trial {
    static func main() {
        let now = Date()
        let points = (0...12).map { i in RoutePoint(timestampOffsetSeconds: Double(i) * 60, latitude: 30+Double(i)*0.001, longitude: 120) }
        let w = WalkEntity(startDate:now,endDate:now.addingTimeInterval(720),activeSeconds:720,distanceMeters:1300,source:.phone, placeName:"住宅具体地址",cityName:"杭州",note:"住宅门牌号",points:points)
        var sheet = WalkShareCardSheet(walk:w,events:[],dogs:[])
        sheet.check()
    }
}
extension WalkShareCardSheet {
    private func raster() -> Data {
        let renderer = ImageRenderer(content:shareCardCanvas(for:cardInput).frame(width:360,height:480).clipped().environment(\.locale, ChineseFormat.locale))
        renderer.scale = 3.0
        let cg = renderer.cgImage!
        precondition(cg.width == 1080 && cg.height == 1440)
        return cg.dataProvider!.data! as Data
    }
    mutating func check() {
        let initial=cardInput
        precondition(initial.hideExactLocation && initial.note==nil)
        precondition(sanitizedRoutePoints(for:initial).count < walk.routePoints.count)
        let blank = raster()
        walk.note = "PRIVATE OTHER"
        precondition(cardInput == initial && blank == raster())
        _includeNote=State(initialValue:true)
        let rich = cardInput
        precondition(rich != initial && rich.note == "PRIVATE OTHER")
        let opted = raster()
        precondition(opted != blank)
        _includeNote=State(initialValue:false)
        precondition(cardInput != rich && cardInput == initial && blank == raster())
        _hideExactLocation=State(initialValue:false)
        let exposed=cardInput
        precondition(exposed != initial && sanitizedRoutePoints(for:exposed).count == walk.routePoints.count && blank != raster())
        _hideExactLocation=State(initialValue:true)
        precondition(cardInput != exposed && blank == raster())
        print("Rendered 1080x1440, default hidden, note ignored until opt-in, toggling note or place back restores original pixels")
    }
}
SWIFT
swiftc -parse-as-library -target arm64-apple-macosx15.0 -swift-version 5 -I "$build/Modules" "$build"/DogWalkCore.build/*.swift.o Models.swift Settings.swift Card.swift "$here/Memory.swift" -o Run
./Run
