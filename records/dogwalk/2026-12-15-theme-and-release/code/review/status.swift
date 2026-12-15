import Foundation
import HealthKit
import CloudKit
import OSLog
// Extracted from the Core enum with all known cases.
// WRITE_MODE

// Use HealthKit sample object types without presenting permission dialogs or accessing patient data.
@MainActor
final class AccessStub {
    var locationRequests = 0, healthRequests = 0
    func requestWhenInUseAuthorization() { locationRequests += 1 }
    func requestAuthorization(toShare: Set<HKSampleType>, read: Set<HKObjectType>) async throws {
        precondition(toShare.count == 4 && read.count == 3 && read.contains(HKQuantityType(.heartRate)))
        healthRequests += 1
    }
}
@MainActor
enum HKHealthStore {
    static var available = true
    static func isHealthDataAvailable() -> Bool { available }
}
@MainActor
final class WatchTest {
    let logger = Logger(subsystem: "DogWalkReview", category: "watch")
    let healthStore = AccessStub(), locationManager = AccessStub()
    var workoutWriteMode: HealthKitWorkoutWriteMode = .otherProtectVO2
    // REAL_REQUEST
}
@MainActor
enum DogWalkModelContainer {
    enum Mode { case localDemoMemory, localDisabledByUser, localFallback(String), cloudKit }
    static var containerMode: Mode = .cloudKit
}
enum DogWalkSchema { static let iCloudContainerID = "synthetic" }
@MainActor
struct CKContainer {
    let identifier: String
    static var status: CKAccountStatus = .available
    func accountStatus() async throws -> CKAccountStatus { Self.status }
}
@MainActor
final class CloudTest {
    let logger = Logger(subsystem: "DogWalkReview", category: "cloud")
    // REAL_CLOUD
}
@main
struct Main {
    @MainActor static func main() async {
        let stage = CommandLine.arguments[1]
        var calls = [Int]()
        for enabled in [true, false] {
            HKHealthStore.available = enabled
            for mode in [HealthKitWorkoutWriteMode.localOnly, .otherProtectVO2, .outdoorWalking] {
                let watch = WatchTest()
                watch.workoutWriteMode = mode
                await watch.requestPermissions()
                precondition(watch.locationManager.locationRequests == 1)
                let expected = enabled && (mode != .localOnly || stage == "before") ? 1 : 0
                precondition(watch.healthStore.healthRequests == expected)
                calls.append(watch.healthStore.healthRequests)
            }
        }
        print("WATCH stage=\(stage) locationRequests=6/6 healthCallsLocalOtherWalking=\(Array(calls.prefix(3))) unavailable=\(Array(calls.suffix(3)))")
        let cloud = CloudTest()
        var observed: Set<String> = []
        func record() {
            let short = cloud.shortStatusText, detail = cloud.detailedStatusText
            precondition(!detail.isEmpty && !short.isEmpty)
            if stage == "after" {
                precondition(!short.contains("同步中") && !detail.contains("自动恢复"))
                if cloud.accountState == .demoMode { precondition(detail.contains("演示")) }
                if cloud.accountState == .disabledByUser { precondition(detail.contains("不会删除")) }
                if cloud.accountState == .localFallback("synthetic") { precondition(!detail.contains("synthetic")) }
            }
            observed.insert(short)
        }
        record()
        for status in [CKAccountStatus.available, .restricted, .temporarilyUnavailable, .couldNotDetermine, .noAccount] {
            CKContainer.status = status
            await cloud.refreshAccountStatus()
            record()
            if status == .available {
                precondition(cloud.accountState == .available)
                print("CLOUD stage=\(stage) availableLabel=\(cloud.shortStatusText) completionObserved=false")
            }
        }
        for mode in [DogWalkModelContainer.Mode.localDemoMemory, .localDisabledByUser, .localFallback("synthetic")] {
            DogWalkModelContainer.containerMode = mode
            await cloud.refreshAccountStatus()
            record()
        }
        precondition(observed.count == (stage == "before" ? 7 : 8))
        print("CLOUD stage=\(stage) testedStates=8 uniqueShortLabels=\(observed.count)")
    }
}
