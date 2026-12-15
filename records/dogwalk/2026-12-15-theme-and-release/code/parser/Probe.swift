import Foundation
import DogWalkCore
let cases: [(String,String)] = [
    ("old-guide-briefing", ##"{"agentBriefing":{"title":"出发","message":"别忘了水壶","badge":"今日"}}"##),
    ("simple", ##"{"name":"海盐薄荷","accent":"#14735F","background":"#EFF8F5","card":"#FFFFFF","text":"#163C32"}"##),
    ("noisy", ##"方案如下 ```json ｛“主题名”：“薄荷”， “主色”：“#14735f”， ｝ ```"##),
    ("unknown-action", ##"{"phoneChrome":{"toolbarActions":["unknown"]}}"##),
    ("bad-color", ##"{"themeTokens":{"lightPalette":{"accentHex":"#XYZ"}}}"##)
]
for (name, input) in cases {
    do {
        let value = try AgentLayoutJSONExtractor.parse(rawText:input).layout
        print(name, "accepted", value.agentBriefing?.message ?? "-", value.themeTokens?.lightPalette?.accentHex ?? "-", value.phoneChrome?.toolbarActions?.first?.rawValue ?? "-")
    } catch { print(name, "rejected", error.localizedDescription) }
}
