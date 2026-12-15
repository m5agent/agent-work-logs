
import AppKit

extension ShareRouteMap {
    // Exercise failure, retry and callbacks arriving out of order without depending on service delays.
    func race(_ request: Request, result: Result) {
        Trial.suppressMapCallback = true
        let began = Date()
        load(request)
        let expired = activeID!
        for _ in 0..<180 where activeID != nil {
            RunLoop.main.run(until:Date(timeIntervalSinceNow:0.1))
        }
        precondition(Date().timeIntervalSince(began) >= 14.9)
        Trial.suppressMapCallback = false
        precondition(failed == request && self.result == nil && activeID == nil)
        load(request)
        let latest = activeID!
        complete(id: expired, request: request, result: result)
        precondition(activeID == latest && self.result == nil && failed == nil)
        reset()
        complete(id: latest, request: request, result: result)
        precondition(activeID == nil && self.result == nil && failed == nil)
        print("PASS 15s timeout with injected no-response, retry, stale response, privacy reset")
    }
}
@main @MainActor struct Trial {
    static var suppressMapCallback = false
    static func main() throws {
        setbuf(stdout, nil)
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        let dog = DogEntity(name:"卷卷")
        let time = Date(timeIntervalSince1970: 1797321600)
        // A synthetic loop at a public landmark. No personal data, account or live location.
        let points = (0...100).map { i in
            let angle = Double(i) * 5.9 / 100
            return RoutePoint(timestampOffsetSeconds: Double(i)*15,
                              latitude: 37.331 + 0.0027 * sin(angle),
                              longitude: -122.029 + 0.0029 * cos(angle) + 0.0011 * sin(angle * 3))
        }
        let w = WalkEntity(startDate:time,endDate:time.addingTimeInterval(1500),activeSeconds:1500,
                           distanceMeters:2170,source:.watch,dogIDs:[dog.id],placeName:"阳光小径",cityName:"示例城市",
                           note:"今天绕着花园走了一圈。",points:points)
        let events: [WalkEventEntity] = [
            .init(walkID:w.id,type:.pee), .init(walkID:w.id,type:.pee), .init(walkID:w.id,type:.poop),
            .init(walkID:w.id,type:.social), .init(walkID:w.id,type:.note,note:"喝水"),
            .init(walkID:w.id,type:.note,note:"中途喝水"), .init(walkID:w.id,type:.note,note:"不是喝水打点"),
            .init(walkID:UUID(),type:.pee)]
        var sheet = WalkShareCardSheet(walk:w,events:events,dogs:[dog])
        try sheet.exercise()
    }
}
extension WalkShareCardSheet {
    private func save(_ label:String) throws -> Data {
        let input = cardInput(route:route, counts:eventCounts)
        renderCardImage(for:input)
        guard let state = renderedCard, state.input == input, let image = state.image else {
            fatalError("missing rendered result")
        }
        let cg = image.cgImage(forProposedRect:nil,context:nil,hints:nil)!
        precondition(cg.width == 1080 && cg.height == 1440)
        let rep = NSBitmapImageRep(cgImage:cg)
        let png = rep.representation(using:.png,properties:[:])!
        if !label.isEmpty {
            try png.write(to:URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent(label + ".png"))
        }
        let out = NSBitmapImageRep(data: png)!
        precondition(out.bitsPerPixel == 32)
        return Data(bytes: out.bitmapData!, count: out.bytesPerRow * out.pixelsHigh)
    }

    // Metal can dither a color gradient by 1–2 levels after rendering the map image.
    private func changed(_ lhs: Data, _ rhs: Data) -> Int {
        precondition(lhs.count == rhs.count, "byte count changed")
        return lhs.withUnsafeBytes { a in
            rhs.withUnsafeBytes { b in
                let left = a.bindMemory(to: UInt8.self)
                let right = b.bindMemory(to: UInt8.self)
                var pixels = 0
                for i in 0..<left.count where abs(Int(left[i]) - Int(right[i])) > 2 {
                    pixels += 1
                }
                return pixels
            }
        }
    }

    mutating func exercise() throws {
        let base = cardInput(route:route,counts:eventCounts)
        let defaults = selected
        precondition(hideExactLocation && base.mapRequest == nil && base.location == nil)
        precondition(base.note == nil && base.observations.isEmpty && base.metrics.map(\.field) == [.duration,.distance])
        precondition(base.silhouette.count >= 2 && base.silhouette.count < route.count)
        let brief = cardInput(route:Array(route.prefix(5)),counts:eventCounts)
        precondition(brief.silhouette.isEmpty && brief.mapRequest == nil && brief.location == nil)
        hideExactLocation = false
        selected.remove(.route)
        let named = cardInput(route:route,counts:eventCounts)
        precondition(named.mapRequest == nil && named.silhouette.isEmpty && named.location != nil)
        selected = defaults
        hideExactLocation = true
        print("PASS 5 points redacted, route off with location on has no map request")
        let privatePixels = try save("private")
        let savedName = walk.placeName, savedNote = walk.note
        walk.placeName = "DO NOT DRAW THIS"
        walk.cityName = "OR THIS"
        walk.note = "OR THIS NOTE"
        let anonymousPixels = try save("")
        precondition(changed(anonymousPixels, privatePixels) == 0)
        walk.placeName = savedName
        walk.note = savedNote
        precondition(eventCounts == [.pee:2,.poop:1,.water:2,.social:1])
        selected = Set(Field.allCases)
        let all = cardInput(route:route, counts:eventCounts)
        precondition(all.observations.map(\.value) == ["2","1","2","1"] && all.metrics.count == 3)
        let detailed = try save("private-all")
        for item in Field.allCases {
            selected.remove(item)
            let less = try save("")
            precondition(changed(less, detailed) > 100, "field not reflected: \(item.rawValue)")
            selected.insert(item)
        }
        print("PASS 1080x1440 hidden city/place/note, cropped silhouette, all 11 content switches, phone+watch water counts")
        hideExactLocation = false
        let pending = cardInput(route:route,counts:eventCounts)
        precondition(pending.location == savedName && pending.silhouette.isEmpty)
        renderCardImage(for:pending)
        precondition(renderedCard == nil)
        let request = pending.mapRequest!
        map.load(request)
        for _ in 0..<200 where map.result == nil && map.failed == nil {
            RunLoop.main.run(until:Date(timeIntervalSinceNow:0.1))
        }
        guard let real = map.result else { fatalError("MapKit unavailable or timed out") }
        precondition(real.points.count == request.route.count)
        precondition(real.points.allSatisfy { (0...320).contains($0.x) && (0...ShareRouteMap.size.height).contains($0.y) })
        let mapped = try save("map-all")
        precondition(changed(mapped, detailed) > 1000)
        selected = defaults
        let direct = try save("map")
        precondition(changed(direct,mapped) > 100 && changed(direct,privatePixels) > 1000 && map.result?.id == real.id)
        print("PASS native MKMapSnapshotter \(real.points.count) projected points inside map, pending blocked, changed options kept map")
        hideExactLocation = true
        let privateAgain = try save("private-again")
        precondition(cardInput(route:route, counts:eventCounts) == base, "input changed")
        precondition(changed(privatePixels,privateAgain) == 0)
        map.race(request,result:real)
        for style in CardTheme.allCases {
            cardTheme = style
            let card = try save("")
            precondition(card.count == privatePixels.count && cardInput(route:route, counts:eventCounts).mapRequest == nil)
        }
        cardTheme = .warmPaper
        selected = []
        let bare = try save("minimal")
        precondition(changed(bare,privateAgain) > 100)
        walk.updateRoute([])
        walk.activeSeconds = 0
        walk.distanceMeters = 0
        walk.placeName = nil
        walk.cityName = nil
        hideExactLocation = false
        selected = defaults
        let none = cardInput(route:route,counts:[:])
        precondition(none.mapRequest == nil && none.silhouette.isEmpty && none.metrics.isEmpty)
        _ = try save("no-route")
        print("PASS 4 themes, hidden again identical within 2/255 gradient tolerance even with old map, no-route and no-stat fallback")
    }
}
