import CoreLocation
import Foundation
import DogWalkCore
enum DogWalkModelContainer { static let isStoreDemoMode = false }
@MainActor final class AppSettingsStore {
    static let shared = AppSettingsStore()
    var weatherTipEnabled = true
}
enum WeatherKit {
    struct Reading {
        let temperature = Measurement(value: 19.0, unit: UnitTemperature.celsius)
        let apparentTemperature = Measurement(value: 19.0, unit: UnitTemperature.celsius)
        let humidity = 0.6, condition = "clear", isDaylight = true, symbolName = "sun.max"
        struct UV { let value = 1 }
        let uvIndex = UV()
    }
    struct Branding {
        let legalPageURL = URL(string:"https://weatherkit.apple.com/legal-attribution.html")!
        let combinedMarkLightURL = URL(string:"https://example.org/light")!
        let combinedMarkDarkURL = URL(string:"https://example.org/dark")!
    }
    @MainActor final class WeatherService {
        static let shared = WeatherService()
        var fail = true
        enum Kind { case current }
        func weather(for location: CLLocation, including:Kind) async throws -> Reading { Reading() }
        var attribution: Branding {
            get async throws { if fail { throw URLError(.timedOut) }; return Branding() }
        }
    }
}
@main @MainActor struct Verify {
    static func main() async throws {
        let stage = CommandLine.arguments[1]
        let service = WeatherService()
        let point = GeoCoordinate(latitude:45,longitude:45)
        await service.refreshIfNeeded(coordinate:point,force:true)
        print("\(stage) attributionUnavailable canShowObservation=\(service.snapshot != nil)")
        precondition((service.snapshot != nil) == (stage == "before"))
        WeatherKit.WeatherService.shared.fail = false
        await service.refreshIfNeeded(coordinate:point,force:true)
        precondition(service.attributionLegalURL != nil && service.attributionMarkLightURL != nil && service.attributionMarkDarkURL != nil && service.advice != nil)
        AppSettingsStore.shared.weatherTipEnabled = false
        await service.refreshIfNeeded(coordinate:point)
        precondition(service.snapshot == nil && service.advice == nil)
        print("\(stage) attributionRestored=PASS disableClearsObservation=PASS")
    }
}
