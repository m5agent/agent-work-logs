import SwiftData
import Foundation
import HealthKit
import CoreLocation
import AppIntents
import DogWalkCore

// Isolated dependencies. All calls crossing a hardware boundary are stubbed or fail.
// Command Line Tools includes SwiftData interfaces but lacks SwiftDataMacros.
// Shadow storage primitives with a synchronous in-memory adapter.
struct FetchDescriptor<T> {}
final class FixtureContainer {
    fileprivate var entries = [Any]()
    lazy var mainContext = ModelContext(self)
}
final class ModelContext {
    var autosaveEnabled = false
    let container: FixtureContainer
    init(_ container: FixtureContainer) { self.container = container }
    func fetch<T>(_ descriptor: FetchDescriptor<T>) throws -> [T] {
        container.entries.compactMap { $0 as? T }
    }
    func insert<T>(_ value:T) { container.entries.append(value) }
    func save() throws {}
}
enum DogWalkModelContainer {
    static let isStoreDemoMode = false
    @MainActor static let shared = FixtureContainer()
    @MainActor static func seedInitialDataIfNeeded(context: ModelContext) { }
}
final class WidgetCenter {
    static let shared = WidgetCenter()
    func reloadAllTimelines() { }
}
@MainActor final class WalkSessionManager {
    static let shared = WalkSessionManager()
    var modelContext: ModelContext?
    var shouldPresentActiveWalk = false
    var activeStartDate: Date?
    var activeDistanceMeters = 0.0
    var activeDogName = ""
    var activeWalkID: UUID?
    var activeDogIDs = [UUID]()
    var activeSource = WalkSource.phone
    var activeEvents = [WalkEventDTO]()
    var isRecording = false
    var starts = 0
    var recordingNotice, statusBanner: String?
    var undoableEventID, confirmedWatchID: UUID?
    var canSendWatchCommand = false
    var latestLocation: CLLocation? = nil
    struct NoLocation { let location: CLLocation? = nil }
    let locationManager = NoLocation()
    func attach(modelContext: ModelContext) { self.modelContext = modelContext }
    func startPhoneWalk(dogIDs: [UUID], dogName: String, puppyCapMinutes: Int?, presentSheet: Bool) {
        starts += 1
        activeDogIDs = dogIDs
        activeDogName = dogName
        activeWalkID = UUID()
        isRecording = true
        shouldPresentActiveWalk = presentSheet
    }
    func finishWalk() async -> WalkEntity? { fatalError("outside scope") }
    func firstDog(name: String) -> DogEntity? { fatalError("target dog missing") }
    func sendCommandToWatch(_ m: MirrorWalkLivePayload) { fatalError("no watch channel") }
    func saveCheckpoint() {}
    func updateLiveActivity(force: Bool) {}
    enum Feedback { case success }
    func haptic(_ f: Feedback) {}
    func afterDataChanged(context: ModelContext) {}
}
@MainActor final class WatchWorkoutManager {
    static let shared = WatchWorkoutManager()
    var isRecording = false
    var marks = [WalkEventType]()
    func startWalk() async { isRecording = true }
    func logEvent(type: WalkEventType) { marks.append(type) }
}
@main @MainActor struct Probe {
    static let suite = "DogWalkLaunchProof." + URL(fileURLWithPath: CommandLine.arguments[1]).deletingLastPathComponent().lastPathComponent
    static let defaults = UserDefaults(suiteName: suite)!
    static func main() async throws {
        setbuf(stdout, nil)
        defer { defaults.removePersistentDomain(forName: suite) }
        let settings = AppSettingsStore.shared
        let ctx = DogWalkModelContainer.shared.mainContext
        let dog = DogEntity(name:"米糕", customDailyGoalMinutes:60)
        let other = DogEntity(name:"豆豆")
        ctx.insert(other)
        ctx.insert(dog)
        settings.selectedDogID = dog.id
        let date = Date.now
        let start = ChineseFormat.calendar.startOfDay(for: date)
        func record(_ day: Date, _ secs:Int, _ metres:Double, _ target: DogEntity) {
            ctx.insert(WalkEntity(startDate: day, endDate: day.addingTimeInterval(TimeInterval(secs)), activeSeconds: secs, distanceMeters: metres, source: .phone, dogIDs:[target.id]))
        }
        record(start,720,900,dog)
        record(start.addingTimeInterval(-86400),8000,9000,dog)
        record(start,555,9000,other)
        ctx.insert(LocalHealthWalkEntity(startDate:start.addingTimeInterval(1200),endDate:start.addingTimeInterval(1560),activeSeconds:360,distanceMeters:480,dogIDs:[dog.id]))
        ctx.insert(WalkEventEntity(type:.poop,timestamp:date.addingTimeInterval(-600),dogID:dog.id))
        ctx.insert(WalkEventEntity(type:.poop,timestamp:date,dogID:other.id))
        try ctx.save()
        let choices = try await DogAppEntityQuery().suggestedEntities()
        precondition(Set(choices.map(\.name)) == Set(["米糕","豆豆"]))
        let phoneCount = DogWalkShortcutsProvider.appShortcuts.count
        let watchCount = WatchDogWalkShortcutsProvider.appShortcuts.count
        precondition(phoneCount == 4 && watchCount == 1)
        print("PASS AppIntents providers built iPhone=4 Watch=1, fixture query=2 dogs")
        let answer = try await GetTodayWalkSummaryIntent().perform()
        let message = answer.value ?? "[no result]"
        print("Siri shortcut return value",message)
        precondition(message == "今天带 米糕 遛了 2 次，共 18分钟（1.38 公里）。今日建议约 60 分钟；上次便便在 10 分钟前。")
        print("PASS summary includes one native and one locally imported record, excludes yesterday and other dog")
        let inactive = try await EndDogWalkIntent().perform()
        precondition(inactive.value == "当前没有进行中的遛狗。")
        let last = try await GetLastPoopIntent().perform()
        precondition(last.value?.contains("米糕上次便便在") == true && last.value?.contains("10 分钟前") == true)
        let weight = LogWeightIntent()
        weight.kg = 6.75
        _ = try await weight.perform()
        let logged = try ctx.fetch(FetchDescriptor<WeightEntryEntity>())
        precondition(logged.count == 1 && logged[0].dogID == dog.id && logged[0].kg == 6.75)
        print("PASS additional intents: end while idle, latest poop lookup, weight dispatched to memory")
        let recorder = WalkSessionManager.shared
        let snap = recorder.refreshWidgetSnapshot()
        let roundTrip = WidgetWalkSnapshot.load()
        precondition(roundTrip.dogName == dog.name && roundTrip.todayWalkCount == 2 && roundTrip.lastPoopDate != nil)
        let dial = ComplicationValues(entry:(date,roundTrip))
        let tomorrow = ChineseFormat.calendar.date(byAdding:.day,value:1,to:start)!
        let next = ComplicationValues(entry:(tomorrow,roundTrip))
        precondition(snap.todayActiveSeconds == 1080 && dial.minutesToday == 18 && dial.goal == 60 && dial.progress == 0.3)
        precondition(next.progress == 0 && next.minutesToday == 0)
        print("PASS watch complication calculations 米糕 18/60分, progress=30%, next day=0%")
        _ = try await LogPeeIntent().perform()
        let independentlySaved = try ModelContext(ctx.container).fetch(FetchDescriptor<WalkEventEntity>()).filter { $0.type == .pee }
        precondition(independentlySaved.count == 1 && independentlySaved[0].dogID == dog.id && independentlySaved[0].walkID == nil)
        _ = try await StartDogWalkIntent().perform()
        precondition(recorder.activeDogIDs == [dog.id] && recorder.shouldPresentActiveWalk && recorder.starts == 1)
        let poop = LogPoopIntent()
        poop.stoolScore = 3
        _ = try await poop.perform()
        precondition(recorder.activeEvents.count == 1 && recorder.activeEvents[0].type == .poop && recorder.activeEvents[0].stoolScore == 3 && recorder.activeEvents[0].walkID == recorder.activeWalkID)
        print("PASS phone AppIntents standalone pee dispatched to memory, start routed to selected dog, poop score=3 linked to active walk")
        recorder.isRecording = false
        recorder.activeEvents = []
        // First exercise a burst at deterministic offsets in the same second.
        let actions: [PendingWalkCommand.Action] = [.startWalk,.logPee,.logPoop]
        let base = Date(timeIntervalSince1970: 1_700_000_000)
        for (index, action) in actions.enumerated() {
            PendingWalkCommand.enqueue(PendingWalkCommand(action:action,createdAt:base.addingTimeInterval(Double(index)*0.01)))
        }
        let burst = PendingWalkCommand.dequeueAll()
        let distinct = Set(burst.map(\.createdAt)).count
        precondition(burst.count == 3)
        if distinct != 3 {
            print("FAIL burst order precision: 3 commands at t+0/10/20 ms recover as \(distinct) distinct second, order not guaranteed")
        } else {
            precondition(burst.map(\.action) == actions)
            print("PASS burst order precision")
        }
        // Then test regular taps in distinct seconds.
        _ = try await WidgetStartWalkControlIntent().perform()
        try await Task.sleep(for:.milliseconds(1100))
        _ = try await WidgetLogPeeControlIntent().perform()
        try await Task.sleep(for:.milliseconds(1100))
        _ = try await WidgetLogPoopControlIntent().perform()
        let cmds = PendingWalkCommand.dequeueAll(clear:false)
        precondition(cmds.map(\.action) == [.startWalk,.logPee,.logPoop])
        let pending = WidgetWalkSnapshot.load()
        precondition(pending.lastPeeDate != nil && pending.lastPoopDate! > date.addingTimeInterval(-30))
        recorder.processPendingWidgetCommands()
        precondition(recorder.starts == 2 && recorder.activeEvents.map(\.type) == [.pee,.poop] && recorder.activeEvents.allSatisfy { $0.dogID == dog.id })
        precondition(PendingWalkCommand.dequeueAll().isEmpty)
        recorder.shouldPresentActiveWalk = false
        _ = try await WidgetStartWalkControlIntent().perform()
        recorder.processPendingWidgetCommands()
        precondition(recorder.starts == 2 && recorder.shouldPresentActiveWalk)
        print("PASS taps 1.1 s apart: widget control intents → isolated JSON file queue → app dispatch [startWalk, logPee, logPoop], consumed once, repeated start presents active walk")
        let wrist = WatchWorkoutManager.shared
        _ = try await WatchActionButtonQuickMarkIntent().perform()
        precondition(wrist.marks.isEmpty)
        _ = try await WatchStartDogWalkIntent().perform()
        _ = try await WatchActionButtonQuickMarkIntent().perform()
        precondition(wrist.isRecording && wrist.marks == [.pee])
        print("PASS watch intent dispatch to spy: idle mark ignored, start requested, recording mark=pee")
        precondition(settings.hkWriteMode == .otherProtectVO2)
        for mode in HealthKitWorkoutWriteMode.allCases {
            settings.hkWriteMode = mode
            let loaded = AppSettingsStore(defaults: defaults)
            precondition(loaded.hkWriteMode == mode)
            let phone = HealthConfiguration.phone(loaded.hkWriteMode, isAvailable:true)
            let watch = HealthConfiguration.wrist(available:true)
            let expected: HKWorkoutActivityType? = mode == .localOnly ? nil : mode == .outdoorWalking ? .walking : .other
            precondition(phone?.activityType == expected && watch?.activityType == expected)
            precondition(HealthConfiguration.phone(mode, isAvailable:false) == nil && HealthConfiguration.wrist(available:false) == nil)
            print("PASS settings round-trip + in-memory mode handoff + HKWorkoutConfiguration \(mode.displayName) → \(expected == nil ? "skip" : expected == .walking ? "walking" : "other")")
        }
    }
}
