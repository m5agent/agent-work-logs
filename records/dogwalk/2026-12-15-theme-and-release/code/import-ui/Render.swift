import SwiftUI
import AppKit
import DogWalkCore

@main @MainActor
struct Render {
    static func main() throws {
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        let suite = "ImportSheetFixture." + UUID().uuidString
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }
        let settings = AppSettingsStore(defaults: defaults)
        settings.uiLayout.customGreeting = "仅用于测试的本机问候"
        settings.uiLayout.watchLayout.idleTipText = "手表原文"
        let seeded = CommandLine.arguments.contains("--existing-theme")
        if seeded {
            settings.uiLayout = try AgentLayoutJSONExtractor.parse(
                rawText: AppSettingsStore.themeExample, mergingOnto: settings.uiLayout
            ).layout
        }
        let base = settings.uiLayout
        let manager = WalkSessionManager()
        let paste = UIPasteboard.general
        let service = AgentExportService.shared
        let size = CGSize(width: 375, height: 680)
        let view = ThemeAndLayoutSettingsView()
            .formStyle(.grouped)
            .environment(settings)
            .environment(manager)
            .environment(\.locale, ChineseFormat.locale)
            .environment(\.colorScheme, .light)
            .frame(width: size.width, height: size.height)
            .coordinateSpace(name: "probe")
        let host = NSHostingView(rootView: view)
        let window = NSWindow(contentRect: NSRect(origin: .zero, size: size), styleMask: .borderless,
                              backing: .buffered, defer: false)
        window.contentView = host
        window.appearance = NSAppearance(named: .aqua)
        window.setFrameOrigin(NSPoint(x: -10000, y: -10000))
        window.orderFront(nil)
        defer { window.orderOut(nil) }
        func settle(_ seconds: TimeInterval = 0.12) {
            RunLoop.main.run(until: Date(timeIntervalSinceNow: seconds))
            host.layoutSubtreeIfNeeded()
        }
        func check(_ result: @autoclosure () -> Bool, _ message: String) {
            if !result() {
                print(Probe.frames, Probe.message ?? "no error")
                fflush(stdout)
                fatalError(message)
            }
        }
        func click(_ key: String, delay: TimeInterval = 0.10) {
            check(Probe.frames[key] != nil, "Cannot click " + key)
            let rect = Probe.frames[key]!
            let point = host.convert(NSPoint(x: rect.midX, y: rect.midY), to: nil)
            for kind in [NSEvent.EventType.leftMouseDown, .leftMouseUp] {
                let event = NSEvent.mouseEvent(with: kind, location: point, modifierFlags: [],
                    timestamp: ProcessInfo.processInfo.systemUptime, windowNumber: window.windowNumber,
                    context: nil, eventNumber: 0, clickCount: 1, pressure: 1.0)!
                window.sendEvent(event)
                settle(kind == .leftMouseUp ? delay : 0.015)
            }
        }
        func editor(_ view: NSView) -> NSTextView? {
            if let editor = view as? NSTextView, editor.isEditable { return editor }
            for child in view.subviews {
                if let result = editor(child) { return result }
            }
            return nil
        }
        func edit(_ value: String) {
            guard let field = editor(host) else { fatalError("No TextEditor found") }
            window.makeFirstResponder(field)
            field.isAutomaticQuoteSubstitutionEnabled = false
            field.isAutomaticTextReplacementEnabled = false
            field.isContinuousSpellCheckingEnabled = false
            field.insertText(value, replacementRange: NSRange(location: 0, length: (field.string as NSString).length))
            settle(0.045)
            check(Probe.input == value, "Binding not updated")
        }
        func capture(_ name: String) throws {
            let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(size.width) * 2,
                                       pixelsHigh: Int(size.height) * 2, bitsPerSample: 8,
                                       samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                       colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
            rep.size = size
            host.cacheDisplay(in: host.bounds, to: rep)
            let path = URL(fileURLWithPath: CommandLine.arguments[1]).appendingPathComponent(name + ".png")
            try rep.representation(using: .png, properties: [:])!.write(to: path)
            print(name, "apply=\(Probe.frames["apply"] != nil) error=\(Probe.message != nil) watchRequests=\(manager.watchCalls) exportRequests=\(service.calls)")
            fflush(stdout)
        }
        func visible(_ key: String) -> Bool { Probe.frames[key] != nil }
        func expectPreview() {
            check(visible("apply") && visible("preview") && !visible("error") && Probe.message == nil, "No preview")
            check(settings.uiLayout == base && settings.previousUILayout == nil && manager.watchCalls == 0 && service.calls == 0, "Premature commit")
        }
        func expectError() {
            check(!visible("apply") && !visible("preview") && visible("error") && Probe.message != nil, "Stale preview in error state")
            check(settings.uiLayout == base && settings.previousUILayout == nil && manager.watchCalls == 0 && service.calls == 0, "Mutation on error")
        }
        settle(0.32)
        check(host.bounds.size == size, "Unexpected geometry")
        if seeded {
            try capture("15-existing")
            click("open", delay: 0.30)
            paste.string = ##"{"accent":"#705CA5"}"##
            click("paste")
            expectPreview()
            click("apply", delay: 0.30)
            try capture("16-existing-accent")
            let after = settings.uiLayout
            var expected = base
            expected.themeTokens?.lightPalette?.accentHex = "#705CA5"
            expected.updatedAt = after.updatedAt
            check(expected == after, "Unexpected change beyond accent and time")
            check(manager.watchCalls == 1 && service.calls == 1, "No isolated palette sync, or duplicate")
            click("undo", delay: 0.30)
            try capture("17-existing-undo")
            var reverted = settings.uiLayout
            reverted.updatedAt = base.updatedAt
            check(reverted == base && manager.watchCalls == 2 && service.calls == 2, "Existing palette undo or sync failed")
            print("PASS same designer, same layout, only accent and timestamp changed. One sync request on each apply and undo.")
            return
        }
        try capture("01-entry")
        click("copy")
        check(paste.string == settings.agentDesignPromptGuide, "Prompt mismatch")
        check(paste.string!.contains(AppSettingsStore.themeExample) && paste.string!.contains(AppSettingsStore.themeGuideURL.absoluteString), "No inline example or guide")
        check(!paste.string!.contains("仅用于测试") && !paste.string!.contains("手表原文"), "Prompt included layout")
        click("open", delay: 0.30)
        try capture("02-import")
        check(visible("sample") && Probe.input.isEmpty, "Did not open blank")
        click("sample")
        try capture("03-sample")
        expectPreview()
        check(Probe.input == AppSettingsStore.themeExample, "Not the example")
        paste.string = "前文 {\"accent\":\"#XY1234\"} 后文"
        click("paste")
        try capture("04-invalid")
        expectError()
        click("clear")
        check(visible("sample") && !visible("apply") && Probe.message == nil && Probe.input.isEmpty, "Clear did not reset")
        click("sample")
        expectPreview()
        edit("{")
        try capture("05-editing")
        check(!visible("apply") && !visible("preview") && Probe.message == nil, "Stale preview while editing")
        settle(0.32)
        try capture("06-incomplete")
        expectError()
        edit(AppSettingsStore.themeExample)
        settle(0.5)
        try capture("06-edited")
        expectPreview()
        paste.string = nil
        click("paste")
        try capture("07-empty")
        expectError()
        edit(AppSettingsStore.themeExample.replacingOccurrences(of: "海盐薄荷", with: "手动方案"))
        click("paste", delay: 0.04)
        expectError()
        settle(0.43)
        try capture("07-interrupted")
        expectError()
        check(Probe.message?.contains("剪贴板") == true, "Stale delayed parse replaced explicit paste failure")
        let url = URL(fileURLWithPath: FileManager.default.currentDirectoryPath).appendingPathComponent("fixture.json")
        Probe.file = url
        try AppSettingsStore.themeExample.write(to: url, atomically: true, encoding: .utf8)
        click("file")
        expectPreview()
        try Data(repeating: 0x20, count: 256 * 1024 + 1).write(to: url)
        click("file")
        try capture("08-size")
        expectError()
        check(Probe.message!.contains("256 KB"), "No size message")
        paste.string = "这是配色。\n```json\n" + AppSettingsStore.themeExample.replacingOccurrences(of: "海盐薄荷", with: "海盐新绿") + "\n```\n复制即可。"
        click("paste")
        try capture("09-reply")
        expectPreview()
        click("apply", delay: 0.30)
        try capture("10-applied")
        check(!visible("paste") && visible("undo"), "No dismissal or undo")
        check(settings.previousUILayout == base && settings.uiLayout.themeTokens?.customThemeName == "海盐新绿", "Wrong layout applied")
        check(settings.uiLayout.watchLayout == base.watchLayout && settings.uiLayout.phoneHomeModules == base.phoneHomeModules, "Unrequested layout change")
        check(manager.watchCalls == 1 && service.calls == 1, "Expected one sync request on application")
        let reloaded = AppSettingsStore(defaults: defaults)
        check(reloaded.uiLayout.themeTokens?.customThemeName == "海盐新绿" && reloaded.previousUILayout != nil, "No persisted snapshot")
        click("undo", delay: 0.30)
        try capture("11-undo")
        let restored = AppSettingsStore(defaults: defaults)
        check(restored.previousUILayout == nil && restored.uiLayout.themeTokens == base.themeTokens && restored.uiLayout.watchLayout == base.watchLayout, "Undo failed")
        check(manager.watchCalls == 2 && service.calls == 2, "Expected one sync request on undo")
        let previous = settings.uiLayout
        click("open", delay: 0.30)
        paste.string = ##"{"accent":"#705CA5"}"##
        click("paste")
        try capture("12-accent-preview")
        check(visible("apply") && settings.uiLayout == previous, "Accent preview unavailable")
        check(manager.watchCalls == 2 && service.calls == 2, "Premature accent sync")
        click("apply", delay: 0.30)
        try capture("13-accent-applied")
        let edited = AppSettingsStore(defaults: defaults)
        check(edited.uiLayout.themeTokens?.lightPalette?.accentHex == "#705CA5", "Accent did not persist")
        check(edited.uiLayout.watchLayout == base.watchLayout && edited.uiLayout.customGreeting == base.customGreeting, "Accent changed hidden layout")
        check(manager.watchCalls == 3 && service.calls == 3, "Expected one sync request on accent-only change")
        click("undo", delay: 0.30)
        try capture("14-accent-undo")
        check(manager.watchCalls == 4 && service.calls == 4, "Expected one sync request on accent undo")
        let reverted = AppSettingsStore(defaults: defaults)
        check(reverted.uiLayout.themeTokens == base.themeTokens && reverted.previousUILayout == nil, "Accent undo failed")
        print("PASS copy, preview, invalid paste, edit/debounce, blank clipboard, interrupted edit, file reader, chat wrapper, apply/reload/undo, accent-only, sync counts.")
    }
}
