import SwiftUI
import CoreLocation
import DogWalkCore

// The SwiftData macros are unavailable in the standalone Command Line Tools.
// Keep the app models and persistence helper, supply in-memory fetch/insert/delete.
struct FetchDescriptor<T> {}
final class Store { var rows = [AnyObject]() }
final class ModelContext {
    let container: Store
    var autosaveEnabled = false
    init(_ store: Store = Store()) { container = store }
    func fetch<T>(_ descriptor: FetchDescriptor<T>) throws -> [T] { container.rows.compactMap { $0 as? T } }
    func insert<T: AnyObject>(_ row: T) { container.rows.append(row) }
    func delete<T: AnyObject>(_ row: T) { container.rows.removeAll { $0 === row } }
    func save() throws {}
}
final class DogWalkModelContainer {
    static let shared = DogWalkModelContainer()
    let mainContext = ModelContext()
}
final class AppSettingsStore {
    static let shared = AppSettingsStore()
    var selectedDogID: UUID?
    let uiLayout = AgentUILayoutSpec()
}

// No platform services or real device data.
struct NoGPS {
    let location: CLLocation? = nil
    let authorizationStatus: CLAuthorizationStatus = .denied
}

@MainActor final class Session {
    var canSendWatchCommand = false
    let locationManager = NoGPS()
    let checkpointURL = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
    var modelContext: ModelContext? = ModelContext()
    var isRecording = false, isPaused = false, shouldPresentActiveWalk = false
    var activeWalkID: UUID?, activeStartDate: Date?, activeElapsedSeconds = 0, activeDistanceMeters = 0.0
    var activeSource: WalkSource = .phone
    var activeDogIDs = [UUID](), activeDogName = "", activePuppyCapMinutes: Int?
    var activePoints = [RoutePoint](), activeEvents = [WalkEventDTO](), activeAverageHeartRate: Double?
    var hasTriggeredPuppyCapAlert = false, hasPromptedAutoEnd = false, autoEndSuggestion: AutoEndDetectionReason?
    var accumulatedActiveSeconds = 0.0, segmentResumeDate: Date?, pauseStartDate: Date?, pauseIntervals = [DateInterval]()
    var lastAutoEndCheckDate: Date?, lastLiveActivityUpdateDate: Date?, lastLiveActivityDistance = 0.0
    var recordingNotice: String?, statusBanner: String?, latestLocation: CLLocation?
    var confirmedWatchID: UUID?, undoableEventID: UUID?
    func syncDogsCatalogToWatch() {}
    func recoverPhoneCheckpointIfNeeded() { fatalError() }
    func requestLocationPermission() { fatalError() }
    func enablePhoneLocationUpdatesIfAuthorized() {}
    func appendLocation(_ point: CLLocation, startDate: Date) { fatalError() }
    func startTickTimer() {}
    func startLiveActivity() {}
    func saveCheckpoint() {}
    func refreshWidgetSnapshot() {}
    func updateLiveActivity(force: Bool) {}
    func sendCommandToWatch(_ payload: MirrorWalkLivePayload) { fatalError() }
    func afterDataChanged(context: ModelContext) {}
    enum Feedback { case medium, success }
    func haptic(_ feedback: Feedback) {}
    var openedProfile = false, openedPicker = false, openedWalk = false
}

// First run only. Omit navigation, modal content and the rest of the dashboard.
struct Home: View {
    let session: Session
    let settings = AppSettingsStore.shared
    let activeDog: DogEntity? = nil
    let guidance: ExerciseGuidance? = nil
    @Environment(\.colorScheme) var colorScheme
    var palette: DogWalkThemePalette { .resolve(spec: settings.uiLayout, systemScheme: colorScheme) }
    @State var firstDogName = ""
    @State var showAddDogSheet = false
    @State var showPoopPickerSheet = false
    @State var showActiveWalkSheet = false
    @State var navigateToStats = false
    @State var navigateToTheme = false
    @State var showManualWalkSheet = false
    func onSwitchTab(_ tab: AppTabKind) { fatalError() }
    var body: some View {
        VStack(spacing: palette.sectionSpacing) {
            firstDogOnboardingCard
            primaryActionSection(settings.uiLayout.phoneHomeModules.first { $0.kind == .quickActions }!)
        }
        .padding(.horizontal, 16)
        .padding(.vertical, 10)
        .frame(width: 375)
        .dogWalkCanvas(palette)
        .onChange(of: showAddDogSheet) { _, flag in session.openedProfile = flag }
        .onChange(of: showPoopPickerSheet) { _, flag in session.openedPicker = flag }
        .onChange(of: showActiveWalkSheet) { _, flag in session.openedWalk = flag }
    }
}
