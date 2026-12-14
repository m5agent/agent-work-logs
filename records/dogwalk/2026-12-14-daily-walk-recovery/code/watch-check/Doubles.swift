import Foundation
import CoreLocation

// No HK session, WC connection, haptics, location or widget access.
final class CLLocationManager {
    let location: CLLocation? = nil
    var allowsBackgroundLocationUpdates = false
    func startUpdatingLocation() {}
    func stopUpdatingLocation() {}
}
final class HKWorkoutSession {
    private(set) var pauses = 0
    private(set) var resumes = 0
    func pause() { pauses += 1 }
    func resume() { resumes += 1 }
    func end() {}
}
final class HKLiveWorkoutBuilder {
    func discardWorkout() {}
}
final class HKWorkoutRouteBuilder {
    func discard() {}
}
struct WKInterfaceDevice {
    enum Haptic { case start, stop, success }
    static func current() -> Self { Self() }
    func play(_ haptic: Haptic) {}
}
final class WCSession {
    enum Activation { case activated }
    struct Transfer {
        struct File { let fileURL: URL }
        let file: File
    }
    static func isSupported() -> Bool { true }
    static let `default` = WCSession()
    let activationState = Activation.activated
    private(set) var outstandingFileTransfers: [Transfer] = []
    func transferFile(_ file: URL, metadata: [String:String]) {
        precondition(metadata["walkFile"] == file.lastPathComponent)
        outstandingFileTransfers.append(Transfer(file: Transfer.File(fileURL: file)))
    }
}
