import DogWalkCore
import Foundation
@main
struct Guide {
    static func main() throws {
        let lines = try String(contentsOfFile: CommandLine.arguments[1], encoding:.utf8).split(separator:"\n")
        for line in lines {
            let res = try AgentLayoutJSONExtractor.parse(rawText: String(line),mergingOnto:.default)
            let title = res.layout.themeTokens?.customThemeName ?? "accent only"
            let mode = res.layout.themeTokens?.appearance?.rawValue ?? "inherited"
            if title == "松间" { precondition(res.layout.themeTokens?.darkPalette?.cardHex == "#1C2E24" && mode == "system") }
            if title == "晚风" { precondition(res.layout.watchLayout.accentHex == "#FFBB84" && res.layout.phoneChrome?.homeTitle == "晚风散步") }
            if let json = try JSONSerialization.jsonObject(with: Data(line.utf8)) as? [String: Any],
               let modules = json["modules"] as? [Any] {
                let enabled = res.layout.phoneHomeModules.filter(\.enabled)
                precondition(enabled.count == modules.count)
                if modules.count == 4 {
                    precondition(enabled.map(\.shape) == [.chamfered,.capsule,.rounded,.square])
                    precondition(PhoneHomeModuleConfig.packedRows(enabled).map(\.count) == [1,1,2])
                }
                print("Layout",enabled.map(\.id))
            }
            print("App import: \(title) (\(mode)) PASS")
        }
        precondition(lines.count >= 12)
    }
}
