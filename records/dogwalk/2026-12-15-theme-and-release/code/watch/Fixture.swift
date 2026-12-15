
extension WatchRootView {
    var body: some View {
        Group {
            if showStatusDetails { statusDetails } else { statusPage }
        }
        .background { if let bg = themeBackground { bg.ignoresSafeArea() } }
        .onChange(of: watchLayoutPair, initial: true) { _, _ in
            manager.accent = themeAccent
            manager.background = themeBackground
        }
        .onChange(of: (showStatusDetails), initial: true) { _, value in manager.showing = value }
        .onChange(of: connectionSummary, initial: true) { _, value in manager.summary = value }
    }
    var watchLayoutPair: [String?] { [manager.watchLayout.accentHex, manager.watchLayout.backgroundHex] }
}

// Stand-in for observable workout state. This test never starts a real workout.
@MainActor @Observable
final class WatchWorkoutManager {
    struct Dog {
        var name = "米糕"
        let puppyCapMinutes = 0
    }
    var dogs = [Dog()]
    var selectedDog: Dog { dogs[0] }
    var watchLayout = WatchLayoutSpec()
    var workoutWriteMode = HealthKitWorkoutWriteMode.otherProtectVO2
    var isRecording = true
    var isPaused = false
    var elapsedSeconds = 1122
    var distanceMeters = 1385.0
    var heartRateBPM = 106.0
    var events: [WalkEventDTO] = []
    var routePointCount = 42
    var pendingTransferCount = 0
    var isPhoneReachable = true
    var hasAlertedPuppyCap = false
    var autoEndSuggestion: AutoEndDetectionReason?
    var statusToast: String?
    var showing = false
    var summary = ""
    var flushes = 0
    var accent: Color?
    var background: Color?
    func flushPendingTransfers() { flushes += 1 }
    func cycleSelectedDog() { fatalError() }
    func endWalk() async { fatalError() }
    func discardWalk() async { fatalError() }
    func startWalk() async { fatalError() }
    func togglePause() { fatalError() }
    func logEvent(type: WalkEventType, stoolScore: Int? = nil, socialTitle: String? = nil, note: String? = nil) {
        fatalError()
    }
}
