import Foundation

import DogWalkCore

@main @MainActor struct Scenarios {
    static func main() async throws {
        let sim = WristEntry()
        let item = SocializationCatalog.builtinItems.first{$0.title == "电动车"}!
        for _ in 1...3 { sim.logEvent(type:.social,socialTitle:item.title) }
        let current = Date()
        let trial = ModelContext()
        let rec = WalkRecordDTO(id:sim.activeWalkID,startDate:current.addingTimeInterval(-120),endDate:current,activeSeconds:120,distanceMeters:100,source:.watch,dogIDs:[sim.selectedDog.id],events:sim.events)
        try TransferImportExportService.commitImport(envelope: DogWalkTransferEnvelope(walks:[rec]),overrideDogIDs:nil,overrideWalker:nil,context:trial)
        let group = try trial.fetch(FetchDescriptor<SocialExposureEntity>())
        let count = ProgressCheck(dog:sim.selectedDog,allExposures:group).positive(item)
        print("watch event builder, no explicit reactions, imported 3; calm=\(group.filter{$0.reaction == .calm}.count) positive=\(count)")
        let ctx = ModelContext(), other = ModelContext()
        let a = DogEntity(name:"A"), b = DogEntity(name:"B")
        ctx.insert(a); ctx.insert(b)
        let now = Date()
        let sample = Data(repeating: 65, count: 512 * 1024)
        let route = [RoutePoint(timestampOffsetSeconds:0, latitude:1, longitude:1), RoutePoint(timestampOffsetSeconds:30, latitude:1.0005, longitude:1)]
        for (i,dog) in [a,b].enumerated() {
            let start = now.addingTimeInterval(-3600 * Double(i+1))
            let walk = WalkEntity(startDate:start, endDate:start.addingTimeInterval(600), activeSeconds:600, distanceMeters:500, averageHeartRate: i == 0 ? 99 : nil, source:i == 0 ? .healthKit : .phone, hkWorkoutID:i == 0 ? UUID() : nil, dogIDs:[dog.id], inlinePhotoDatas:[sample], points:route)
            ctx.insert(walk)
            ctx.insert(WalkEventEntity(walkID:walk.id, type:.poop, timestamp:start, stoolScore:i == 0 ? 6 : 2, dogID:dog.id))
        }
        try ctx.save()
        let dest = URL(fileURLWithPath: "agent", isDirectory:true)
        let folder = UserDefaults(suiteName: UUID().uuidString)!
        let settings = AppSettingsStore(defaults: folder)
        let svc = AgentExportService.shared
        try svc.saveFolderSelection(url:dest, settings:settings)
        svc.syncNow(context:ctx, settings:settings)
        for _ in 0..<500 where svc.isSyncing { try await Task.sleep(for:.milliseconds(20)) }
        precondition(svc.lastSyncError == nil && !svc.isSyncing && settings.agentLastSyncDate != nil)
        print("folder sync completed; no home set, synthetic data only")
        let backup = try TransferImportExportService.exportFullBackup(context:ctx)
        defer {try? FileManager.default.removeItem(at:backup)}
        let parsed = try TransferImportExportService.parseImportFile(url:backup,context:other)
        for attempt in 1...2 {
            let n = try TransferImportExportService.commitImport(envelope:parsed.envelope,overrideDogIDs:nil,overrideWalker:nil,context:other)
            let walks = try other.fetch(FetchDescriptor<WalkEntity>())
            let events = try other.fetch(FetchDescriptor<WalkEventEntity>())
            let photos = walks.flatMap{$0.inlinePhotoDatas}
            print("import \(attempt) inserted=\(n) walks=\(walks.count) events=\(events.count) payloads=\(photos.count)")
            precondition(n == (attempt == 1 ? 2 : 0) && walks.count == 2 && events.count == 2 && photos == [sample,sample] && walks.allSatisfy{$0.routePoints.count == 2})
        }
        let view = Selection(context:ctx, dog:b)
        let before = view.counts()
        view.remove(a)
        let after = view.counts()
        print("delete A; B 14d [walks, stools] before=\(before) after=\(after) expected=[1, 1]")
        let walks = try ctx.fetch(FetchDescriptor<WalkEntity>())
        for perWalk in [74,76] {
            for w in walks {
                w.inlinePhotoDatas = Array(repeating:sample,count:perWalk)
                w.photoCount = perWalk
            }
            try ctx.save()
            let file = try TransferImportExportService.exportFullBackup(context:ctx)
            let size = try file.resourceValues(forKeys:[.fileSizeKey]).fileSize!
            let label = String(format:"media=%d MiB archive=%d bytes (%.2f MiB)", perWalk, size, Double(size)/1048576.0)
            do {
                let result = try TransferImportExportService.parseImportFile(url:file,context:other)
                print("\(label) parsed, walks=\(result.envelope.walks.count)")
            } catch {
                let err = error as NSError
                print("\(label) rejected \(err.domain) \(err.code) \(err.localizedDescription)")
            }
        }
    }
}
