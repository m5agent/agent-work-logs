
import AppKit
@main @MainActor struct Click {
    static var renders = 0
    static var selected = ""
    static var hasMap = false
    static var mapActive = false
    static func main() throws {
        setbuf(stdout,nil)
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        let dog = DogEntity(name: "卷卷")
        let time = Date(timeIntervalSince1970: 1797321600)
        let points = (0...100).map { i in
            let angle = Double(i) * 5.9 / 100
            return RoutePoint(timestampOffsetSeconds: Double(i)*15,
                              latitude: 37.331 + 0.0027 * sin(angle),
                              longitude: -122.029 + 0.0029 * cos(angle) + 0.0011 * sin(angle * 3))
        }
        let walk = WalkEntity(startDate:time,endDate:time.addingTimeInterval(1500),activeSeconds:1500,
                           distanceMeters:2170,source:.watch,dogIDs:[dog.id],placeName:"阳光小径", cityName:"示例城市",
                           note:"今天绕着花园走了一圈。",points:points)
        let events:[WalkEventEntity] = [
            .init(walkID:walk.id,type:.pee), .init(walkID:walk.id,type:.pee), .init(walkID:walk.id,type:.poop),
            .init(walkID:walk.id,type:.social), .init(walkID:walk.id,type:.note,note:"喝水"),
            .init(walkID:walk.id,type:.note,note:"中途喝水")]
        let sheet = WalkShareCardSheet(walk:walk, events:events, dogs:[dog])
        let host = NSHostingView(rootView:sheet.environment(\.locale,ChineseFormat.locale))
        let size=CGSize(width:390,height:1130)
        let window=NSWindow(contentRect:NSRect(origin:.zero,size:size),styleMask:.borderless,backing:.buffered,defer:false)
        window.contentView=host
        window.setFrameOrigin(NSPoint(x:-10000,y:-10000))
        window.orderFront(nil)
        defer { window.orderOut(nil) }
        func settle() { RunLoop.main.run(until:Date(timeIntervalSinceNow:0.16)) }
        settle()
        host.layoutSubtreeIfNeeded()
        func capture(_ name:String) throws {
            let rep=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:Int(size.width),pixelsHigh:Int(size.height),
                bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
            rep.size=size
            host.cacheDisplay(in:host.bounds,to:rep)
            try rep.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent(name+".png"))
        }
        func click(_ x:CGFloat,_ y:CGFloat) {
            let p=host.convert(NSPoint(x:x,y:y),to:nil)
            for kind in [NSEvent.EventType.leftMouseDown,.leftMouseUp] {
                let e=NSEvent.mouseEvent(with:kind,location:p,modifierFlags:[],timestamp:ProcessInfo.processInfo.systemUptime,
                     windowNumber:window.windowNumber,context:nil,eventNumber:0,clickCount:1,pressure:1.0)!
                window.sendEvent(e)
                settle()
            }
        }
        for _ in 0..<20 where renders == 0 { settle() }
        try capture("controls")
        precondition(renders == 1 && selected.isEmpty && !hasMap && !mapActive)
        click(70,690)
        precondition(selected == "尿尿")
        click(300,690)
        precondition(selected == "尿尿喝水")
        click(70,690)
        precondition(selected == "喝水")
        print("PASS macOS click pee/water/unselect pee")
        click(40,490)
        precondition(mapActive)
        for _ in 0..<100 where !hasMap { settle() }
        precondition(hasMap)
        try capture("controls-map")
        click(40,490)
        precondition(!mapActive && !hasMap)
        print("PASS macOS click private -> Apple map -> private, delivered images=\(renders)")
    }
}
