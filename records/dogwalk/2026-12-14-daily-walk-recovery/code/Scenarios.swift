import Foundation
import DogWalkCore

@main @MainActor struct Scenarios {
    typealias Service = TransferImportExportService

    static func main() async throws {
        if CommandLine.arguments.dropFirst().first == "--volume-only" {
            try roundtrip(payloadMiB: 104)
            return
        }
        try await watch()
        try await dogs()
        for amount in [74, 76, 104] { try roundtrip(payloadMiB: amount) }
        try oversizedRecord()
    }

    static func sync(_ context: ModelContext, to folder: String) async throws {
        let settings = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)
        let service = AgentExportService.shared
        try service.saveFolderSelection(url: URL(fileURLWithPath: folder, isDirectory: true), settings: settings)
        service.syncNow(context: context, settings: settings)
        for _ in 0..<500 where service.isSyncing { try await Task.sleep(for: .milliseconds(20)) }
        precondition(service.lastSyncError == nil && !service.isSyncing && settings.agentLastSyncDate != nil)
    }

    static func watch() async throws {
        let sim = WristEntry(), context = ModelContext()
        let item = SocializationCatalog.builtinItems.first { $0.title == "电动车" }!
        context.insert(sim.selectedDog)
        context.insert(SocialItemEntity(id: item.id, category: item.category, title: item.title))
        for _ in 1...3 { sim.logEvent(type: .social, socialTitle: item.title) }
        let now = Date()
        let walk = WalkRecordDTO(
            id: sim.activeWalkID, startDate: now.addingTimeInterval(-120), endDate: now,
            activeSeconds: 120, distanceMeters: 100, source: .watch,
            dogIDs: [sim.selectedDog.id], events: sim.events
        )
        let data = try DogWalkJSON.makeEncoder().encode(DogWalkTransferEnvelope(walks: [walk]))
        let parsed = try DogWalkJSON.makeDecoder().decode(DogWalkTransferEnvelope.self, from: data)
        try Service.commitImport(envelope: parsed, overrideDogIDs: nil, overrideWalker: nil, context: context)
        let group = try context.fetch(FetchDescriptor<SocialExposureEntity>())
        let events = try context.fetch(FetchDescriptor<WalkEventEntity>())
        let check = ProgressCheck(dog: sim.selectedDog, allExposures: group)
        precondition(group.count == 3 && events.count == 3 && check.positive(item) == 0)
        precondition(group.allSatisfy { $0.reaction == .pending } && events.allSatisfy { $0.reaction == .pending })
        print("Watch event builder + JSON import, no explicit reactions: pending=3 calm=0 positive=0")
        try await sync(context, to: "watch")
        try SocialHistory.update(group[1], reaction: .curious, in: context)
        precondition(check.positive(item) == 1 && events.map(\.reaction) == [.pending, .curious, .pending])
        print("Correct middle reaction: pending=2 positive=1, matching walk event updated")
    }

    static func dogs() async throws {
        let db = ModelContext(), restored = ModelContext()
        let a = DogEntity(name: "A"), b = DogEntity(name: "B")
        db.insert(a)
        db.insert(b)
        let now = Date(), workoutID = UUID()
        let sample = Data(repeating: 65, count: 512 * 1024)
        let route = [RoutePoint(timestampOffsetSeconds: 0, latitude: 1, longitude: 1),
                     RoutePoint(timestampOffsetSeconds: 30, latitude: 1.0005, longitude: 1)]
        for (i, dog) in [a, b].enumerated() {
            let start = now.addingTimeInterval(-3600 * Double(i+1))
            let walk = WalkEntity(
                startDate: start, endDate: start.addingTimeInterval(600), activeSeconds: 600,
                distanceMeters: 500, averageHeartRate: i == 0 ? 99 : nil,
                source: i == 0 ? .healthKit : .phone, hkWorkoutID: i == 0 ? workoutID : nil,
                dogIDs: [dog.id], inlinePhotoDatas: [sample], points: route
            )
            db.insert(walk)
            db.insert(WalkEventEntity(walkID: walk.id, type: .poop, timestamp: start,
                                      stoolScore: i == 0 ? 6 : 2, dogID: dog.id))
        }
        try db.save()
        try await sync(db, to: "agent")
        print("Folder sync completed, no home set, synthetic health fields supplied")
        let backup = try Service.exportFullBackup(context: db)
        let parsed = try Service.parseImportFile(url: backup, context: restored)
        for attempt in 1...2 {
            let n = try Service.commitImport(envelope: parsed.envelope, overrideDogIDs: nil,
                                             overrideWalker: nil, context: restored)
            let walks = try restored.fetch(FetchDescriptor<WalkEntity>())
            let events = try restored.fetch(FetchDescriptor<WalkEventEntity>())
            let photos = walks.flatMap(\.inlinePhotoDatas)
            precondition(n == (attempt == 1 ? 2 : 0) && walks.count == 2 && events.count == 2)
            precondition(photos == [sample, sample] && walks.allSatisfy { $0.routePoints.count == 2 })
            precondition(walks.contains { $0.averageHeartRate == 99 && $0.hkWorkoutID == workoutID })
            print("Private backup pass=\(attempt) inserted=\(n) walks=2 events=2 photos=2 healthFieldsPreserved=true")
        }
        let view = Selection(context: db, dog: b)
        let before = view.counts()
        view.remove(a)
        let after = view.counts()
        precondition(view.allDogs.map(\.id) == [b.id] && before == [1, 1] && after == before)
        precondition(view.walks.count == 2 && view.allEvents.count == 2)
        print("Delete A, B 14d [walks, stools] before=\(before) after=\(after), history retained")
    }

    static func oversizedRecord() throws {
        let db = ModelContext()
        db.insert(WalkEntity(startDate: .now, endDate: .now, activeSeconds: 10, distanceMeters: 5,
                             source: .phone, inlinePhotoDatas: Array(repeating: Data(repeating: 1, count: 1048576), count: 97)))
        do {
            _ = try Service.exportBackupVolumes(context: db)
            fatalError("Oversized record should fail")
        } catch TransferFile.SizeError.record {}
        let noMedia = try Service.exportBackupVolumes(context: db, includeMedia: false)
        let summary = try Service.parseImportFile(url: noMedia[0], context: ModelContext())
        precondition(summary.envelope.walks.count == 1 && summary.envelope.walks[0].inlinePhotosBase64 == nil)
        print("97 MiB photos in one record rejected, explicit no-media backup parsed: walks=1 photos=0")
    }

    static func roundtrip(payloadMiB: Int) throws {
        let db = ModelContext(), restored = ModelContext()
        let dog = DogEntity(name: "A")
        db.insert(dog)
        let now = Date()
        // Same dog, fully overlapping walks with distinct IDs and distinct bytes.
        for i in 0...1 {
            let bytes = Data(repeating: UInt8(65+i), count: 524288)
            let walk = WalkEntity(
                startDate: now.addingTimeInterval(-600), endDate: now, activeSeconds: 600, distanceMeters: 480,
                source: .phone, dogIDs: [dog.id], inlinePhotoDatas: Array(repeating: bytes, count: payloadMiB)
            )
            db.insert(walk)
            db.insert(WalkEventEntity(walkID: walk.id, type: .pee, dogID: dog.id))
        }
        let urls = try payloadMiB == 104 ? Service.exportBackupVolumes(context: db) : [Service.exportFullBackup(context: db)]
        let sizes = try urls.map { try $0.resourceValues(forKeys: [.fileSizeKey]).fileSize! }
        precondition(sizes.allSatisfy { $0 <= 128 * 1048576 } && sizes.count == (payloadMiB == 104 ? 2 : 1))
        let total = sizes.reduce(0, +)
        precondition((payloadMiB == 74) == (total <= 100 * 1048576))
        if payloadMiB == 104 { precondition(total > 128 * 1048576) }
        for pass in 1...2 {
            var added = 0
            for file in urls {
                let summary = try Service.parseImportFile(url: file, context: restored)
                let inserted = try Service.commitImport(envelope: summary.envelope, overrideDogIDs: nil,
                                                        overrideWalker: nil, context: restored)
                precondition(summary.isFullBackup && inserted == summary.newWalkCount)
                added += inserted
            }
            precondition(added == (pass == 1 ? 2 : 0))
        }
        let walks = try restored.fetch(FetchDescriptor<WalkEntity>())
        let events = try restored.fetch(FetchDescriptor<WalkEventEntity>())
        let origin = try db.fetch(FetchDescriptor<WalkEntity>())
        precondition(walks.count == 2 && events.count == 2)
        for walk in origin {
            guard let twin = walks.first(where: { $0.id == walk.id }) else { fatalError("Missing walk") }
            precondition(walk.inlinePhotoDatas == twin.inlinePhotoDatas && twin.dogIDs == [dog.id])
            precondition(events.filter { $0.walkID == walk.id && $0.dogID == dog.id }.count == 1)
        }
        let size = String(format: "%.2f", Double(total) / 1048576)
        print("Media=\(payloadMiB) MiB archive=\(size) MiB parts=\(sizes) walks=2 events=2 bytesEqual=true repeatedInsert=0")
    }
}
