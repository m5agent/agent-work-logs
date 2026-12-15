import SwiftUI
import AppKit
import DogWalkCore
enum DogWalkModelContainer { static let isStoreDemoMode = false }

@main @MainActor
struct DashboardTest {
    static func main() throws {
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        let suite = "DashboardFixture." + UUID().uuidString
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }
        let settings = AppSettingsStore(defaults: defaults)
        let out = URL(fileURLWithPath: CommandLine.arguments[1])
        let input = ##"{"name":"早春","accent":"#166352","background":"#F3F8EF","modules":[{"kind":"quickActions","shape":"rounded"}],"actions":[{"action":"startWalk","shape":"capsule","prominent":true},{"action":"openDogs","shape":"square"},{"action":"openFootprints","shape":"chamfered"},"logPee","logWater"],"tabs":["walks","settings"]}"##
        let base = settings.uiLayout
        let parsed = try AgentLayoutJSONExtractor.parse(rawText: input, mergingOnto: base)
        settings.applyAgentLayout(parsed.layout)
        let restored = AppSettingsStore(defaults: defaults).uiLayout
        let navigation = HomeNavigation(layout: restored)
        precondition(!navigation.moreActions.contains(.openThemeSettings))
        precondition(navigation.moreActions.contains(.openDogs) && navigation.moreActions.contains(.openFootprints))
        precondition(navigation.destination(for: .dogs) == .push(.dogs))
        precondition(navigation.destination(for: .footprints) == .push(.footprints))
        precondition(navigation.destination(for: .settings) == .tab(.settings))
        let buttons = restored.phoneChrome!.quickActionButtons!
        print("Reload",buttons.map { $0.shape?.rawValue ?? "inherit" })
        print("Menu",navigation.moreActions.map(\.rawValue))
        var taps:[AgentAppActionKind] = []
        let palette = DogWalkThemePalette.resolve(spec:restored,systemScheme:.light)
        let config = restored.phoneHomeModules.first!
        let view = HomeActions(config:config,buttons:buttons,palette:palette,dogName:"米糕",recording:false,perform:{taps.append($0)})
            .frame(width:343)
            .padding(16)
            .background(palette.canvas)
            .environment(\.locale, ChineseFormat.locale)
            .environment(\.colorScheme,.light)
        let host=NSHostingView(rootView:view)
        let window=NSWindow(contentRect: NSRect(origin:.zero,size:host.fittingSize),styleMask:.borderless,backing:.buffered,defer:false)
        window.contentView=host
        window.setFrameOrigin(NSPoint(x:-10000,y:-10000))
        window.orderFront(nil)
        defer {window.orderOut(nil)}
        RunLoop.main.run(until:.now.addingTimeInterval(0.25))
        host.layoutSubtreeIfNeeded()
        let bmp=host.bitmapImageRepForCachingDisplay(in:host.bounds)!
        host.cacheDisplay(in:host.bounds,to:bmp)
        try bmp.representation(using:.png, properties:[:])!.write(to:out.appendingPathComponent("actions.png"))
        print("Canvas",host.bounds.size)
        for (x,y) in [(180.0,42.0),(95,100),(270,100),(95,155),(270,155)] {
            let p = host.convert(NSPoint(x:x,y:y),to:nil)
            for kind in [NSEvent.EventType.leftMouseDown,.leftMouseUp] {
                let e=NSEvent.mouseEvent(with:kind,location:p,modifierFlags:[],timestamp:ProcessInfo.processInfo.systemUptime,windowNumber:window.windowNumber,context:nil,eventNumber:0,clickCount:1,pressure:1)!
                window.sendEvent(e)
            }
            RunLoop.main.run(until:.now.addingTimeInterval(0.1))
        }
        print("Taps",taps.map(\.rawValue))
        fflush(stdout)
        precondition(taps == [.startWalk,.openDogs,.openFootprints,.logPee,.logWater])
        for dog in [false,true] {
            for map in [false,true] {
                var spec=base
                spec.navigationTabs = AgentUILayoutSpec.defaultTabs.map {
                    var t=$0
                    if t.kind == .dogs { t.enabled=dog }
                    if t.kind == .footprints { t.enabled=map }
                    return t
                }
                for custom in [false,true] {
                    if custom {spec.phoneChrome=AgentPhoneChromeSpec(toolbarActions:[.openDogs,.openFootprints])}
                    let route=HomeNavigation(layout:spec.sanitized())
                    precondition(route.moreActions.filter{$0 == .openDogs}.count == ((!dog || custom) ? 1 : 0))
                    precondition(route.moreActions.filter{$0 == .openFootprints}.count == ((!map || custom) ? 1 : 0))
                    precondition(route.destination(for:.dogs) == (dog ? .tab(.dogs) : .push(.dogs)))
                    precondition(route.destination(for:.footprints) == (map ? .tab(.footprints) : .push(.footprints)))
                    print("Visible dogs=\(dog) map=\(map) custom=\(custom) PASS")
                }
            }
        }
        precondition(settings.revertToPreviousUILayout())
        precondition(HomeNavigation(layout:settings.uiLayout).destination(for:.dogs) == .tab(.dogs))
        var paths=[Path]()
        for shape in PhoneHomeModuleShape.allCases {
            let path=PhoneModuleOutline(shape:shape,fallbackRadius:20).path(in:CGRect(x:0,y:0,width:238,height:54))
            precondition(path.contains(CGPoint(x:119,y:27)) && !paths.contains(path))
            paths.append(path)
        }
        print("Undo, default navigation, four distinct outlines PASS")
        let sample=try AgentLayoutJSONExtractor.parse(rawText:AppSettingsStore.layoutExample)
        let rows=PhoneHomeModuleConfig.packedRows(sample.layout.phoneHomeModules)
        precondition(rows.map(\.count)==[1,1,2])
        precondition(PhoneHomeModuleConfig.packedRows(sample.layout.phoneHomeModules,allowsTwoColumns:false).count==4)
        print("App template layout",rows.map { $0.map(\.id) },"narrow=4 PASS")
        try settings.offlineDesignPromptGuide.write(to:out.appendingPathComponent("offline.txt"),atomically:true,encoding:.utf8)
        try settings.agentDesignPromptGuide.write(to:out.appendingPathComponent("online.txt"),atomically:true,encoding:.utf8)
    }
}
