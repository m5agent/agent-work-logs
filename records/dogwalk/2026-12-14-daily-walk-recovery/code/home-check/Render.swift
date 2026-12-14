import AppKit
import SwiftUI
import DogWalkCore

@main @MainActor
struct Render {
    static func main() throws {
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        try exercise(name: nil)
        try exercise(name: "  汤圆  ")
    }

    static func exercise(name: String?) throws {
        AppSettingsStore.shared.selectedDogID = nil
        let session = Session()
        let db = session.modelContext!
        let home = Home(session: session)
            .environment(\.colorScheme, .light)
            .environment(\.locale, Locale(identifier: "zh-Hans"))
        let host = NSHostingView(rootView: home)
        let size = host.fittingSize
        let window = NSWindow(contentRect: NSRect(origin: .zero, size: size), styleMask: .borderless,
                              backing: .buffered, defer: false)
        window.contentView = host
        window.appearance = NSAppearance(named: .aqua)
        window.setFrameOrigin(NSPoint(x: -10000, y: -10000))
        window.orderFront(nil)
        defer { window.orderOut(nil) }
        func settle() { RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.12)) }
        settle()
        host.layoutSubtreeIfNeeded()
        precondition(host.bounds.width == 375 && host.bounds.size == size)

        func capture(scale: Int, file: String) throws {
            let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(size.width) * scale,
                                       pixelsHigh: Int(size.height.rounded(.up)) * scale, bitsPerSample: 8,
                                       samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                       colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
            rep.size = size
            host.cacheDisplay(in: host.bounds, to: rep)
            let path = URL(fileURLWithPath: CommandLine.arguments[1]).appendingPathComponent(file)
            try rep.representation(using: .png, properties: [:])!.write(to: path)
            print("SwiftUI macOS: \(Int(size.width))x\(Int(size.height)) pt, \(rep.pixelsWide)x\(rep.pixelsHigh) px")
        }

        // Local mouse events are sent only to this process's offscreen test window.
        // Use distances from the lower edge so the content above can wrap.
        func click(_ x: CGFloat, aboveBottom: CGFloat) {
            let point = host.convert(NSPoint(x: x, y: size.height - aboveBottom), to: nil)
            for kind in [NSEvent.EventType.leftMouseDown, .leftMouseUp] {
                let event = NSEvent.mouseEvent(with: kind, location: point, modifierFlags: [],
                    timestamp: ProcessInfo.processInfo.systemUptime, windowNumber: window.windowNumber,
                    context: nil, eventNumber: 0, clickCount: 1, pressure: 1.0)!
                window.sendEvent(event)
                settle()
            }
        }

        if let name {
            func input(_ view: NSView) -> NSTextField? {
                if let field = view as? NSTextField { return field }
                for child in view.subviews {
                    if let field = input(child) { return field }
                }
                return nil
            }
            guard let field = input(host), window.makeFirstResponder(field), let editor = field.currentEditor() else {
                fatalError("Text field unavailable")
            }
            editor.insertText(name)
            window.makeFirstResponder(nil)
            settle()
            precondition(field.stringValue == name)
            click(84, aboveBottom: 28)
            let marks = try db.fetch(FetchDescriptor<WalkEventEntity>())
            let profiles = try db.fetch(FetchDescriptor<DogEntity>())
            precondition(profiles.count == 1 && profiles[0].name == "汤圆")
            precondition(marks.count == 1 && marks[0].type == .pee && marks[0].dogID == profiles[0].id)
            precondition(marks[0].walkID == nil && session.undoableEventID == marks[0].id)
            print("随手记尿尿: named profile created, one linked standalone event, undo target set")
        } else {
            try capture(scale: 1, file: "home-375.png")
            try capture(scale: 2, file: "home.png")
            click(70, aboveBottom: 148)
            precondition(session.openedProfile)
            click(280, aboveBottom: 28)
            precondition(session.openedPicker && db.container.rows.isEmpty)
            print("先填写完整档案 / 随手记便便: sheet flags set, no premature inserts")
        }
        click(187, aboveBottom: 84)
        let dogs = try db.fetch(FetchDescriptor<DogEntity>())
        precondition(dogs.count == 1 && dogs[0].name == (name == nil ? "我的狗狗" : "汤圆"))
        precondition(AppSettingsStore.shared.selectedDogID == dogs[0].id)
        precondition(session.activeDogIDs == [dogs[0].id] && session.activeDogName == dogs[0].name)
        precondition(session.isRecording && session.shouldPresentActiveWalk && session.openedWalk)
        print("开始遛狗: recording=true walk sheet requested, profiles=1 active=\(dogs[0].name)")
    }
}
