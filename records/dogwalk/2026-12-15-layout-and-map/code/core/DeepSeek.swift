import DogWalkCore
import Foundation

typealias Dict = [String: Any]
enum Failure: Error { case check(String) }

func verify(_ test: Bool, _ message: String) throws {
    if !test { throw Failure.check(message) }
}

func inspect(_ raw: String, previous: AgentUILayoutSpec) throws -> AgentUILayoutSpec {
    let parsed = try AgentLayoutJSONExtractor.parse(rawText: raw, mergingOnto: previous)
    let layout = parsed.layout
    let source = try JSONSerialization.jsonObject(with: Data(raw.utf8)) as! Dict
    let buttons = layout.phoneChrome?.quickActionButtons ?? []
    let tabs = layout.effectiveNavigationTabs.filter(\.enabled)
    let visible = layout.phoneHomeModules.filter(\.enabled)
    let rows = PhoneHomeModuleConfig.packedRows(layout.phoneHomeModules)
    let single = PhoneHomeModuleConfig.packedRows(layout.phoneHomeModules, allowsTwoColumns: false)
    try verify(rows.flatMap { $0 } == visible && single.flatMap { $0 } == visible && single.count == visible.count, "render order")
    if let modules = source["modules"] as? [Any] {
        try verify(modules.count == visible.count, "module count")
        for (value, actual) in zip(modules, visible) {
            let module = (value as? Dict) ?? ["kind": value]
            let ref = module["card"] as? String
            let expected = ref == nil ? module["kind"] as? String : "customCard"
            try verify(actual.kind.rawValue == expected && actual.customCardID == ref, "module id")
            try verify(actual.shape?.rawValue == module["shape"] as? String, "module shape")
            try verify(actual.styleVariant == module["style"] as? String, "module style")
            try verify(actual.columnSpan == module["span"] as? Int, "module span")
            try verify(actual.maxItems == module["limit"] as? Int, "module limit")
            try verify(actual.hiddenElements == module["hide"] as? [String], "hidden")
            try verify(actual.customTitle == module["title"] as? String, "module title")
        }
    } else {
        try verify(layout.phoneHomeModules == previous.phoneHomeModules, "omitted modules")
        try verify(layout.supportsSimpleHome == previous.supportsSimpleHome, "simple-home preference")
    }
    if let elements = source["actions"] as? [Any] {
        try verify(elements.count == buttons.count, "action count")
        for (element, button) in zip(elements, buttons) {
            let action = (element as? Dict) ?? ["action":element]
            try verify(button.action.rawValue == action["action"] as? String, "button action")
            try verify(button.shape?.rawValue == action["shape"] as? String, "button shape")
            try verify(button.prominent == (action["prominent"] as? Bool ?? false), "button priority")
            try verify(button.title == action["title"] as? String, "button title")
        }
    } else {
        try verify(layout.phoneChrome?.quickActionButtons == previous.phoneChrome?.quickActionButtons, "omitted buttons")
    }
    if let listed = source["tabs"] as? [Any] {
        try verify(listed.count == tabs.count, "tab count")
        for (item, tab) in zip(listed, tabs) {
            let expected = item as? String ?? (item as? Dict)?["kind"] as? String
            try verify(tab.kind.rawValue == expected, "tab order")
        }
    } else { try verify(layout.navigationTabs == previous.navigationTabs, "omitted tabs") }
    if let list = source["toolbar"] as? [String] {
        try verify(list == layout.phoneChrome?.toolbarActions?.map(\.rawValue), "toolbar")
    } else { try verify(layout.phoneChrome?.toolbarActions == previous.phoneChrome?.toolbarActions, "omitted toolbar") }
    if let cards = source["cards"] as? [Dict] {
        try verify((layout.customCards ?? []).map(\.id) == cards.compactMap { $0["id"] as? String }, "card ids")
        try verify((layout.customCards ?? []).map { $0.items.count } == cards.map { ($0["items"] as? [Dict])?.count ?? 0 }, "card items")
    } else { try verify(layout.customCards == previous.customCards, "omitted cards") }
    if let watch = source["watchLayout"] as? Dict {
        if let metrics = watch["primaryMetrics"] as? [String] {
            try verify(layout.watchLayout.primaryMetrics.map(\.rawValue) == metrics, "watch primaryMetrics")
        }
        if let compact = watch["compactMetrics"] as? Bool {
            try verify(layout.watchLayout.compactMetrics == compact, "watch compact bool")
        } else if let compact = watch["compactMetrics"] as? [String] {
            try verify(layout.watchLayout.compactMetrics == !compact.isEmpty, "watch compact")
        }
        if let pages = watch["pageOrder"] as? [String] {
            try verify(layout.watchLayout.effectivePageOrder.map(\.rawValue) == pages, "watch pages")
        }
        if let buttons = watch["quickButtons"] as? [String] {
            try verify(layout.watchLayout.quickButtons.map(\.rawValue) == buttons, "watch buttons")
        }
    } else { try verify(layout.watchLayout == previous.watchLayout, "omitted watch") }
    let encoded = try DogWalkJSON.makeEncoder().encode(layout)
    let copy = try DogWalkJSON.makeDecoder().decode(AgentUILayoutSpec.self, from: encoded).sanitized()
    let paste = try AgentLayoutJSONExtractor.parse(rawText: String(decoding: encoded, as: UTF8.self)).layout
    for restored in [copy, paste] {
        try verify(restored.phoneHomeModules == layout.phoneHomeModules, "roundtrip modules")
        try verify(restored.phoneChrome == layout.phoneChrome, "roundtrip actions")
        try verify(restored.navigationTabs == layout.navigationTabs, "roundtrip tabs")
        try verify(restored.watchLayout == layout.watchLayout, "roundtrip watch")
        try verify(restored.customCards == layout.customCards, "roundtrip cards")
        try verify(restored.themeTokens == layout.themeTokens, "roundtrip colors")
    }
    return layout
}

let dir = URL(fileURLWithPath: CommandLine.arguments[1])
let baseline = try AgentLayoutJSONExtractor.parse(rawText: """
    {"name":"红茶","accent":"#744311","modules":[{"kind":"quickActions","shape":"square"},{"card":"kit","shape":"rounded"}],
     "cards":[{"id":"kit","title":"测试卡"}],"actions":["startWalk",{"action":"openStats","shape":"chamfered"}],
     "toolbar":["openThemeSettings"], "tabs":["walks","dogs","settings"],"watchLayout":{"idleHeadline":"带狗出门"}}
    """).layout
var failures = 0
var missing = 0
for name in ["双列","极简","薄荷","赛博","露营"] {
    do {
        guard let content = try? String(contentsOf: dir.appending(path: name+".txt"), encoding: .utf8), !content.isEmpty else {
            print("NOT RUN",name,"missing model output")
            missing += 1
            continue
        }
        let layout = try inspect(content, previous: .default)
        _ = try inspect(content, previous: baseline)
        let rows = PhoneHomeModuleConfig.packedRows(layout.phoneHomeModules).map { row in
            row.map { m in m.id + (m.shape.map { "/" + $0.rawValue } ?? "") }.joined(separator:"+")
        }.joined(separator:" ")
        let buttons = (layout.phoneChrome?.quickActionButtons ?? []).map { b in b.action.rawValue + (b.shape.map { "/" + $0.rawValue } ?? "") }
        let tabs = layout.effectiveNavigationTabs.filter(\.enabled).map(\.kind.rawValue)
        print("PASS", name, "default+custom, stored+reimported, rows:", rows)
        print("  actions:", buttons.isEmpty ? "default" : buttons.joined(separator:" "), "tabs:", tabs.joined(separator:" "), "simple:", layout.supportsSimpleHome, "compact:", layout.watchLayout.compactMetrics?.description ?? "nil")
    } catch let e as Failure {
        print("FAIL",name,e)
        failures += 1
    } catch {
        print("FAIL",name,error.localizedDescription)
        failures += 1
    }
}
print("TOTAL", 5-failures-missing, "/5", "failed", failures, "missing", missing)
exit(failures == 0 && missing == 0 ? 0 : 1)
