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
            print("App import: \(title) (\(mode)) PASS")
        }
        precondition(lines.count == 7)
    }
}
