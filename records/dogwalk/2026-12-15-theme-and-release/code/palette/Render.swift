import AppKit
import SwiftUI
import DogWalkCore

enum DogWalkModelContainer { static let isStoreDemoMode = false }

struct Screen: View {
    @Environment(AppSettingsStore.self) private var settings
    @Environment(\.colorScheme) private var scheme
    var body: some View {
        let palette = DogWalkThemePalette.resolve(spec: settings.uiLayout, systemScheme: scheme)
        VStack(spacing: 0) {
            DogWalkList {
                Section("外观与 AI 定制") {
                    Label(palette.themeDisplayName, systemImage: "paintpalette")
                    Text("遛狗、定位与设备").foregroundStyle(palette.primaryText)
                }
                Section("关于与支持") {
                    Text("隐私政策与数据边界")
                }
            }
            DogWalkForm {
                Section("外观") {
                    Text("文字与背景").foregroundStyle(palette.primaryText)
                    Toggle("提醒", isOn: .constant(true))
                }
            }.formStyle(.grouped)
            Text("应用此主题").padding(12).foregroundStyle(palette.onAccent)
                .background(palette.accent, in: Capsule()).padding().frame(maxWidth: .infinity).dogWalkPage()
        }
        .frame(width: 375,height: 500)
    }
}

@main @MainActor
struct Render {
    static func main() throws {
        let app = NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        let path = URL(fileURLWithPath: CommandLine.arguments[1])
        let suite = "app.walk.theme.test.\(UUID().uuidString)"
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }
        let settings = AppSettingsStore(defaults: defaults)
        let prompt = try String(contentsOf: path.appendingPathComponent("prompt.txt"), encoding:.utf8)
        precondition(prompt == settings.agentDesignPromptGuide)
        print("Prompt matches app copy verbatim (\(prompt.count) characters)")
        for word in ["薄荷","赛博","奶茶","星空","樱花","敦煌","森林","极夜"] {
            let source = try String(contentsOf:path.appendingPathComponent(word+".txt"),encoding:.utf8)
            let json = try JSONSerialization.jsonObject(with: Data(source.utf8)) as! [String:String]
            let base = settings.uiLayout
            let result = try AgentLayoutJSONExtractor.parse(rawText: source, mergingOnto: base)
            precondition(settings.uiLayout == base)
            settings.applyAgentLayout(result.layout,designer:result.designerName)
            let restored = AppSettingsStore(defaults: defaults)
            let spec = restored.uiLayout
            let palette = DogWalkThemePalette.resolve(spec:spec,systemScheme:.dark)
            let chosen = palette.isDarkCanvas ? spec.themeTokens?.darkPalette : spec.themeTokens?.lightPalette
            precondition(palette.themeDisplayName == json["name"] && chosen?.accentHex == json["accent"])
            precondition(chosen?.canvasHex == json["background"] && chosen?.cardHex == json["card"] && chosen?.primaryTextHex == json["text"])
            precondition(spec.watchLayout == base.watchLayout && spec.effectiveNavigationTabs == base.effectiveNavigationTabs)
            precondition(spec.phoneHomeModules == base.phoneHomeModules)
            let view = Screen().environment(restored).environment(\.colorScheme,palette.isDarkCanvas ? .dark : .light)
            let host = NSHostingView(rootView:view)
            let window = NSWindow(contentRect: NSRect(origin:.zero,size:host.fittingSize),styleMask:.borderless,backing:.buffered,defer:false)
            window.appearance = NSAppearance(named: palette.isDarkCanvas ? .darkAqua : .aqua)
            window.contentView = host
            window.setFrameOrigin(.init(x:-10000,y:-10000))
            window.orderFront(nil)
            RunLoop.main.run(until:Date(timeIntervalSinceNow:0.25))
            host.layoutSubtreeIfNeeded()
            let rep = host.bitmapImageRepForCachingDisplay(in:host.bounds)!
            host.cacheDisplay(in:host.bounds,to:rep)
            try rep.representation(using:.png,properties:[:])!.write(to:path.appendingPathComponent(word+".png"))
            window.orderOut(nil)
            precondition(settings.revertToPreviousUILayout())
            let check = AppSettingsStore(defaults:defaults)
            precondition(check.previousUILayout == nil && check.uiLayout.watchLayout == base.watchLayout)
            precondition(check.uiLayout.themeTokens == base.themeTokens && check.uiLayout.theme == base.theme)
            print("\(word) -> \(palette.themeDisplayName), \(palette.isDarkCanvas ? "dark" : "light"), preview/apply/reload/colors/navigation/modules/watch/render/undo PASS")
        }
    }
}
