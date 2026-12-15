import Foundation
import DogWalkCore
@main
struct Main {
    @MainActor static func main() async throws {
        let t = Date(timeIntervalSince1970: 1800000000)
        let source = ModelContainer()
        let src = source.mainContext
        let dog = DogEntity(name: "Test")
        src.insert(dog)
        let id = UUID(), workoutID = UUID()
        func ordinary() -> WalkEntity {
            WalkEntity(id: id, startDate: t, endDate: t.addingTimeInterval(1200), activeSeconds: 1200,
                distanceMeters: 1000, source: .watch, dogIDs: [dog.id], updatedAt: t)
        }
        src.insert(ordinary())
        LocalHealthBoundary.upsertLink(walkID: id, hkWorkoutID: workoutID, averageHeartRate: 104, in: src)
        try src.save()
        let zip = try await TransferImportExportService.exportStreamingBackupAsync(container: source,
            settingsSnapshot: AppBackupSettingsDTO(), includeMedia: false)
        let archive = try StreamingBackupArchiveReader(url: zip)
        let archived = try archive.readEnvelope()
        archive.close()
        precondition(archived.walks.count==1 && archived.walks.first?.hkWorkoutID==workoutID && archived.walks.first?.averageHeartRate==104)
        let json = zip.deletingLastPathComponent().appendingPathComponent("legacy.dogwalk")
        try DogWalkJSON.makeEncoder().encode(archived).write(to: json)
        for file in [zip,json] {
            for cloudFirst in [false,true] {
                let dst = ModelContainer()
                let ctx = dst.mainContext
                if cloudFirst {
                    ctx.insert(ordinary())
                    try ctx.save()
                }
                let preview = try await TransferImportExportService.parseImportFileAsync(url: file, container: dst)
                let outcome = try await TransferImportExportService.commitImportAsync(preview: preview, overrideDogIDs: nil, overrideWalkerID: nil,
                   overrideWalkerName: nil, restoreSettings: false, forceImportTimeOverlaps: false, container: dst)
                let rows = try ctx.fetch(FetchDescriptor<WalkEntity>())
                let links = try ctx.fetch(FetchDescriptor<LocalHealthLinkEntity>())
                precondition(rows.count == 1 && rows.first?.averageHeartRate == nil && rows.first?.hkWorkoutID == nil)
                let restored = links.count == 1 && links.first?.hkWorkoutID == workoutID && links.first?.averageHeartRate == 104
                print("BACKUP version=\(preview.archiveFormatVersion) cloudFixtureFirst=\(cloudFirst) previewNew=\(preview.newWalkCount) previewDup=\(preview.duplicateWalkCount) newIDs=\(outcome.importedWalkIDs.count) ordinary=\(rows.count) links=\(links.count) restored=\(restored)")
                precondition(restored == !cloudFirst)
                #if CURRENT
                precondition(preview.recoverableHealthLinkIDs.count == (cloudFirst ? 1 : 0))
                precondition(outcome.restoredHealthLinkCount == 0)
                if cloudFirst {
                    let accepted = try await confirm(preview, dst)
                    precondition(accepted.importedWalkIDs.isEmpty && accepted.restoredHealthLinkCount == 1)
                    let saved = try ctx.fetch(FetchDescriptor<LocalHealthLinkEntity>())
                    precondition(saved.count == 1 && saved.first?.averageHeartRate == 104 && saved.first?.hkWorkoutID == workoutID)
                    let next = try await TransferImportExportService.parseImportFileAsync(url: file, container: dst)
                    let again = try await confirm(next, dst)
                    precondition(next.recoverableHealthLinkIDs.isEmpty && again.importedWalkIDs.isEmpty && again.restoredHealthLinkCount == 0)
                    print("OPT_IN version=\(preview.archiveFormatVersion) eligible=1 newIDs=0 restored=1 repeat=0 ordinary=1 cloudFieldsNil=true")
                }
                #endif

            }
        }
        #if CURRENT
        let tests = ["foreign", "implicit", "alreadyLinked", "workoutConflict", "sourceChange", "dogChange", "dateChange", "duplicateID", "differentOwner", "deletedAfterPreview", "linkedAfterPreview", "newConflict", "unreadablePhoto", "automatic"]
        for test in tests {
            let db = ModelContainer()
            let ctx = db.mainContext
            let current = ordinary()
            var archive = archived
            switch test {
            case "foreign": archive.isFullBackup = false
            case "implicit": archive.isFullBackup = nil
            case "alreadyLinked": LocalHealthBoundary.upsertLink(walkID: id, averageHeartRate: 90, in: ctx)
            case "workoutConflict": LocalHealthBoundary.upsertLink(walkID: UUID(), hkWorkoutID: workoutID, in: ctx)
            case "sourceChange": current.source = .phone
            case "dogChange": current.dogIDs = [UUID()]
            case "dateChange": current.endDate = t.addingTimeInterval(600)
            case "duplicateID": archive.walks.append(archive.walks[0])
            case "differentOwner": ctx.insert(ordinary())
            case "unreadablePhoto": archive.walks[0].inlinePhotoMediaPaths = ["media/not-present.bin"]
            default: break
            }
            ctx.insert(current)
            try ctx.save()
            if test == "automatic" {
                let added = try TransferImportExportService.commitImportReturningWalkIDs(envelope: archive, overrideDogIDs: nil,
                    overrideWalker: nil, context: ctx)
                let count = try ctx.fetch(FetchDescriptor<LocalHealthLinkEntity>()).count
                precondition(added.isEmpty && count == 0)
                continue
            }
            try DogWalkJSON.makeEncoder().encode(archive).write(to: json)
            let preview = try await TransferImportExportService.parseImportFileAsync(url: json, container: db)
            let eligible = ["deletedAfterPreview","linkedAfterPreview","newConflict","unreadablePhoto"].contains(test)
            precondition(preview.recoverableHealthLinkIDs.count == (eligible ? 1 : 0), test)
            switch test {
            case "deletedAfterPreview": ctx.delete(current)
            case "linkedAfterPreview": LocalHealthBoundary.upsertLink(walkID:id, averageHeartRate: 90, in:ctx)
            case "newConflict": LocalHealthBoundary.upsertLink(walkID: UUID(), hkWorkoutID:workoutID, in:ctx)
            default: break
            }
            try ctx.save()
            let outcome = try await confirm(preview, db)
            let originals = try ctx.fetch(FetchDescriptor<WalkEntity>())
            let links = try ctx.fetch(FetchDescriptor<LocalHealthLinkEntity>())
            let restored = test == "unreadablePhoto"
            precondition(outcome.importedWalkIDs.isEmpty && outcome.restoredHealthLinkCount == (restored ? 1:0), test)
            precondition(!originals.contains { $0.hkWorkoutID != nil || $0.averageHeartRate != nil })
            precondition(links.filter { $0.walkID == id && $0.hkWorkoutID == workoutID }.count == (restored ? 1:0), test)
            if test == "alreadyLinked" || test == "linkedAfterPreview" { precondition(links.first?.averageHeartRate == 90) }
            if test == "deletedAfterPreview" { precondition(originals.isEmpty) }
        }
        print("GUARDS count=\(tests.count) cases=\(tests.joined(separator:",")) pass=true")
        #endif
    }

    #if CURRENT
    static func confirm(_ preview: ImportPreviewSummary, _ container: ModelContainer) async throws -> ImportCommitOutcome {
        try await TransferImportExportService.commitImportAsync(preview: preview, overrideDogIDs: nil, overrideWalkerID: nil,
            overrideWalkerName:nil, restoreSettings:false, forceImportTimeOverlaps:false, container:container,
            restoreMissingHealthLinks:true)
    }
    #endif
}
