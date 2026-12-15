import SwiftUI
import DogWalkCore
import AppKit

@main @MainActor
struct Render {
    static func main() throws {
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        try exercise(width: 192, height: 174, tag: "status")
        try exercise(width: 148, height: 133, tag: "narrow")
        try exercise(width: 180, height: 260, tag: "tall")
    }

    static func exercise(width: CGFloat, height: CGFloat, tag: String) throws {
        let state = WatchWorkoutManager()
        let view = WatchRootView()
            .environment(state)
            .environment(\.colorScheme, .dark)
            .environment(\.locale, ChineseFormat.locale)
            .frame(width: width, height: height)
            .background(.black)
        let host = NSHostingView(rootView: view)
        let size = NSSize(width: width, height: height)
        let window = NSWindow(contentRect: NSRect(origin: .zero, size: size), styleMask: .borderless,
                              backing: .buffered, defer: false)
        window.contentView = host
        window.appearance = NSAppearance(named: .darkAqua)
        window.setFrameOrigin(NSPoint(x: -10000, y: -10000))
        window.orderFront(nil)
        defer { window.orderOut(nil) }
        func settle() { RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.14)) }
        settle()
        host.layoutSubtreeIfNeeded()
        precondition(host.bounds.size == size)
        func capture(_ name: String) throws {
            let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(width) * 2,
                                       pixelsHigh: Int(height) * 2, bitsPerSample: 8,
                                       samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                       colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
            rep.size = size
            host.cacheDisplay(in: host.bounds, to: rep)
            let path = URL(fileURLWithPath: CommandLine.arguments[1]).appendingPathComponent("\(tag)-\(name).png")
            try rep.representation(using: .png, properties: [:])!.write(to: path)
            print("macOS SwiftUI \(name) \(Int(width))x\(Int(height)) pt: \(state.summary), detail=\(state.showing), flushes=\(state.flushes)")
            fflush(stdout)
        }

        func click(_ y: CGFloat) {
            let point = host.convert(NSPoint(x: width / 2, y: y), to: nil)
            for kind in [NSEvent.EventType.leftMouseDown, .leftMouseUp] {
                let event = NSEvent.mouseEvent(with: kind, location: point, modifierFlags: [],
                    timestamp: ProcessInfo.processInfo.systemUptime, windowNumber: window.windowNumber,
                    context: nil, eventNumber: 0, clickCount: 1, pressure: 1.0)!
                window.sendEvent(event)
                settle()
            }
        }

        precondition(!state.showing && state.summary == "iPhone 已连接")
        try capture("reachable")
        precondition(state.background == nil)
        if tag == "narrow" {
            state.watchLayout.accentHex = "#000000"
            state.watchLayout.backgroundHex = "#FFFFFF"
            settle()
            try capture("adjusted")
            let accent = state.accent!.resolve(in: EnvironmentValues())
            let background = state.background!.resolve(in: EnvironmentValues())
            precondition(abs(accent.linearRed - 0.2) < 0.001 && abs(background.linearRed - 0.03) < 0.001)
            state.watchLayout.accentHex = "#FB7239"
            state.watchLayout.backgroundHex = "#112233"
            settle()
            try capture("preserved")
            let normal = state.accent!.resolve(in: EnvironmentValues())
            let dark = state.background!.resolve(in: EnvironmentValues())
            precondition(abs(normal.red - 251.0/255) < 0.001 && abs(dark.blue - 51.0/255) < 0.001)
            state.watchLayout = WatchLayoutSpec()
        }
        state.isPhoneReachable = false
        state.heartRateBPM = 0
        state.routePointCount = 0
        state.isPaused = true
        state.dogs[0].name = "测试多字狗狗昵称是否能自然截断"
        settle()
        precondition(!state.showing && state.summary == "手表记录")
        try capture("local")
        state.pendingTransferCount = 2
        state.routePointCount = 12345
        state.heartRateBPM = 124
        state.dogs[0].name = "豆包"
        state.isPaused = false
        settle()
        precondition(!state.showing && state.summary == "待传 2 条")
        try capture("pending")
        click(height / 2 + 38)
        try capture("details")
        precondition(state.showing && state.flushes == 0)
        if tag == "tall" {
            click(69)
            try capture("retry")
            precondition(state.flushes == 1)
            state.isPhoneReachable = true
            settle()
            precondition(state.summary == "待传 2 条")
            state.pendingTransferCount = 0
            state.workoutWriteMode = .localOnly
            settle()
            precondition(state.summary == "iPhone 已连接")
            try capture("reconnected")
            click(120)
            try capture("closed")
            precondition(!state.showing)
        }
    }
}
