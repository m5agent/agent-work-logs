import DogWalkCore
import Foundation
import SwiftUI

@main @MainActor
struct Matrix {
    static func main() throws {
        let dir = URL(fileURLWithPath:CommandLine.arguments[1])
        let words = ["original","薄荷","奶茶","星空","樱花","赛博","敦煌","森林","极夜"]
        func luminance(_ c: Color, env: EnvironmentValues) -> Double {
            let resolved = c.resolve(in: env)
            return 0.2126 * Double(resolved.linearRed) + 0.7152 * Double(resolved.linearGreen) + 0.0722 * Double(resolved.linearBlue)
        }
        func ratio(_ x:Color,_ y:Color,env:EnvironmentValues)->Double {
            let a = luminance(x,env:env), b = luminance(y,env:env)
            return (max(a,b)+0.05)/(min(a,b)+0.05)
        }
        print("preset,input,system,selected,titleOnCard,titleOnCanvas,captionOnCard,captionOnCanvas,buttonOnAccent,accentOnCard")
        for preset in AppThemePreset.allCases {
            var base = AgentUILayoutSpec.default
            base.theme = preset
            for word in words {
                let spec:AgentUILayoutSpec
                if word=="original" { spec = base }
                else {
                    let text = try String(contentsOf:dir.appendingPathComponent(word+".txt"),encoding:.utf8)
                    spec = try AgentLayoutJSONExtractor.parse(rawText:text,mergingOnto:base).layout
                }
                for scheme:ColorScheme in [.light,.dark] {
                    let p=DogWalkThemePalette.resolve(spec:spec,systemScheme:scheme)
                    var env=EnvironmentValues()
                    env.colorScheme = scheme
                    let pairings=[(p.primaryText,p.card),(p.primaryText,p.canvas),(p.secondaryText,p.card),(p.secondaryText,p.canvas),(p.onAccent,p.accent),(p.accent,p.card)]
                    let values=pairings.map { String(format:"%.2f",ratio($0.0,$0.1,env:env)) }
                    print(([preset.rawValue,word,scheme == .light ? "light" : "dark",p.isDarkCanvas ? "dark" : "light"]+values).joined(separator:","))
                }
            }
        }
    }
}
