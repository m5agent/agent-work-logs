import Foundation
import Vision

let framePath = URL(fileURLWithPath: CommandLine.arguments[1])
let request = VNRecognizeTextRequest()
request.recognitionLevel = .accurate
request.usesLanguageCorrection = false
request.recognitionLanguages = ["en-US"]
let handler = VNImageRequestHandler(url: framePath)
try handler.perform([request])
let strings = (request.results ?? []).compactMap { $0.topCandidates(1).first?.string }
let result = strings.joined(separator:" ").lowercased()
let six = result.range(of:#"(?<![0-9])\d{6}(?![0-9])"#,options:.regularExpression) != nil
let keyword = result.range(of:#"pair|code|token|pin|bind|key"#,options:.regularExpression) != nil
print("{\"six_digits\":\(six),\"keyword\":\(keyword),\"count\":\(strings.count)}")
