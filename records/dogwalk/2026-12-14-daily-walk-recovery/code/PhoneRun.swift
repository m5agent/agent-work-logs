    static func exercise() async throws {
        let db = DogWalkModelContainer.shared.mainContext
        let owner = WalkSessionManager()
        owner.startPhoneWalk(dogIDs: [], dogName: "狗狗", puppyCapMinutes: nil, presentSheet: true, firstDogName:"  团子  ")
        let dogs = try db.fetch(FetchDescriptor<DogEntity>())
        precondition(dogs.count == 1 && dogs[0].birthday == nil && dogs[0].name == "团子")
        precondition(owner.isRecording && owner.activeDogIDs == [dogs[0].id] && owner.shouldPresentActiveWalk)
        let other = UUID()
        let marker = owner.logQuickEvent(type:.pee, dogID:other)!
        precondition(marker.dogID == dogs[0].id)
        let start = Date().addingTimeInterval(-12)
        owner.activeStartDate = start
        func add(_ offset:Double, _ latitude:Double) {
            owner.appendLocation(CLLocation(coordinate: .init(latitude:latitude, longitude:120), altitude:0,
                horizontalAccuracy:4, verticalAccuracy:4, timestamp:start.addingTimeInterval(offset)), startDate:start)
        }
        add(0,30)
        add(3,30.00005)
        owner.togglePause()
        owner.pauseStartDate = start.addingTimeInterval(4)
        owner.togglePause()
        owner.pauseIntervals = [DateInterval(start:start.addingTimeInterval(4),end:start.addingTimeInterval(9))]
        add(7,30.0003)
        add(9,30.0005)
        add(12,30.00055)
        precondition(owner.activePoints.count == 4 && (11.0...11.3).contains(owner.activeDistanceMeters))
        let file = owner.checkpointURL
        db.container.fail = true
        let failed = await owner.finishWalk(note:"留存")
        precondition(failed == nil && owner.isPaused && owner.isRecording && owner.recordingNotice != nil)
        let bytes = try Data(contentsOf:file)
        let next = WalkSessionManager()
        next.startPhoneWalk(dogIDs: [], dogName:"狗狗", puppyCapMinutes:nil)
        precondition(!next.isRecording)
        let kept = try Data(contentsOf:file)
        precondition(bytes == kept)
        db.container.fail = false
        next.recoverPhoneCheckpointIfNeeded()
        try bytes.write(to:file)
        next.recoverPhoneCheckpointIfNeeded()
        let saved = try db.fetch(FetchDescriptor<WalkEntity>())
        precondition(saved.count == 1 && saved[0].note == "留存" && (11.0...11.3).contains(saved[0].distanceMeters))
        let events = try db.fetch(FetchDescriptor<WalkEventEntity>())
        precondition(events.count == 1 && events[0].dogID == dogs[0].id && !FileManager.default.fileExists(atPath:file.path))
        print("First walk: 1 named profile, selected owner preserved; 4 fixes, pause relocation excluded, 11.12 m.")
        print("Injected save failure: draft intact, no overwrite; reopen + repeated recovery: 1 walk, 1 event, note intact.")
        let quick = next.logQuickEvent(type:.poop, stoolScore:4)!
        precondition(quick.dogID == dogs[0].id && next.undoableEventID == quick.id)
        next.undoLastStandaloneEvent()
        next.undoLastStandaloneEvent()
        let keptEvents = try db.fetch(FetchDescriptor<WalkEventEntity>())
        precondition(keptEvents.count == 1 && keptEvents[0].id == marker.id)
        next.startPhoneWalk(dogIDs: [], dogName:"狗狗", puppyCapMinutes:nil)
        db.container.fail = true
        let firstAttempt = await next.finishWalk(note:"短途")
        precondition(firstAttempt == nil && next.isRecording)
        db.container.fail = false
        let secondAttempt = await next.finishWalk(note:"短途")
        precondition(secondAttempt != nil && !next.isRecording)
        let profiles = try db.fetch(FetchDescriptor<DogEntity>())
        precondition(profiles.count == 1)
        print("Quick event + double undo removed only the standalone event; failed short walk saved on retry, 1 profile.")
        let id = UUID()
        let remote = MirrorWalkLivePayload(kind:.watchState, walkID:id, state:"recording", startDate:.now)
        await next.applyWatchLivePayload(remote)
        let unavailable = next.logQuickEvent(type: .pee)
        precondition(unavailable == nil && next.activeEvents.isEmpty)
        print("Watch disconnected: no local success and no speculative marker.")
        next.togglePause()
        precondition(next.sent.last?.pauseRequested == true && next.sent.last?.walkID == id && !next.isPaused)
        let finish = await next.finishWalk()
        precondition(finish == nil && next.isRecording)
        func deliver(_ transferID:UUID, _ offset:Double) throws -> Bool {
            let end = Date().addingTimeInterval(offset)
            let walk = WalkRecordDTO(id:transferID,startDate:end.addingTimeInterval(-60),endDate:end,
                activeSeconds:60,distanceMeters:50,source:.watch,dogIDs:[dogs[0].id])
            let bytes = try DogWalkJSON.makeEncoder().encode(DogWalkTransferEnvelope(walks:[walk]))
            return next.ingestWatchPackageData(bytes,persistOnFailure:false)
        }
        let older = try deliver(UUID(),-7200)
        precondition(older && next.isRecording)
        let latest = try deliver(id,-3600)
        precondition(latest && !next.isRecording)
        await next.applyWatchLivePayload(remote)
        precondition(!next.isRecording)
        print("Watch mirror: awaited acknowledgement, unrelated file ignored, matching package closed state, stale state ignored.")
    }
}
struct FakeActivity { let id=UUID() }
final class FakeLocation {
    enum Permission { case denied, authorizedWhenInUse, authorizedAlways, notDetermined }
    let authorizationStatus = Permission.denied
    var location: CLLocation?
    var allowsBackgroundLocationUpdates=false, showsBackgroundLocationIndicator=false
    func startUpdatingLocation() {}
    func stopUpdatingLocation() {}
}
struct FetchDescriptor<T> {
    var predicate: ((T)->Bool)? = nil
}
final class ModelContext {
    final class Container { var rows:[AnyObject]=[]; var fail=false }
    let container:Container
    var inserted:[AnyObject]=[], removed:[AnyObject]=[]
    var autosaveEnabled=false
    init(_ container:Container=Container()) {self.container=container}
    func fetch<T>(_ request:FetchDescriptor<T>) throws -> [T] {
        (container.rows+inserted).compactMap{$0 as? T}.filter{request.predicate?($0) ?? true}
    }
    func fetchCount<T>(_ request:FetchDescriptor<T>) throws -> Int {try fetch(request).count}
    func insert<T:AnyObject>(_ obj:T) {inserted.append(obj)}
    func delete<T:AnyObject>(_ obj:T) {removed.append(obj)}
    func save() throws {
        if container.fail {throw CocoaError(.fileWriteOutOfSpace)}
        container.rows += inserted
        container.rows.removeAll { obj in removed.contains(where:{$0 === obj}) }
        inserted=[];removed=[]
    }
}
@MainActor final class DogWalkModelContainer {
    static let shared = DogWalkModelContainer()
    let mainContext = ModelContext()
    static let isStoreDemoMode=false
}
@main enum Run {
    static func main() async throws {try await WalkSessionManager.exercise()}
}
