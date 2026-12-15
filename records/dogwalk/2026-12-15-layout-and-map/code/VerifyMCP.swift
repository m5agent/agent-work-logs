import DogWalkCore
import Foundation
let json = try Data(contentsOf: URL(fileURLWithPath: CommandLine.arguments[1]))
let spec = try DogWalkJSON.makeDecoder().decode(AgentUILayoutSpec.self, from: json).sanitized()
let rows = HomeNavigation.packedRows(spec.phoneHomeModules,simpleHome: false,allowsTwoColumns:true)
precondition(rows[0][0].shape == .square)
precondition(rows[1].map(\.shape) == [.chamfered,.rounded])
precondition(spec.phoneChrome?.quickActionButtons?.first?.shape == .capsule)
precondition(!rows.flatMap{$0}.contains{$0.kind == .weatherPawTip})
precondition(HomeNavigation(layout:spec).destination(for:.dogs) == .push(.dogs))
precondition(HomeNavigation(layout:spec).destination(for:.footprints) == .push(.footprints))
print("Swift decoded proposal: 2-column row, four shapes, hidden weather and both secondary pages reachable PASS")
