import DogWalkCore
import Foundation
@main @MainActor struct Test {
   static func main() throws {
     defer { UserDefaults.standard.removePersistentDomain(forName:testSuite) }
     let w = WristEntry(), c = ModelContext()
     let item = SocializationCatalog.builtinItems.first{$0.title=="电动车"}!
     let dogID = w.selectedDog.id
     c.insert(w.selectedDog)
     for _ in 0..<3 { w.logEvent(type:.social, socialTitle:item.title) }
     let simultaneous = Date().addingTimeInterval(-1)
     for i in w.events.indices { w.events[i].timestamp = simultaneous }
     let walk = WalkRecordDTO(id:w.activeWalkID,startDate:Date().addingTimeInterval(-120),endDate:Date(),activeSeconds:120,distanceMeters:120,source:.watch,dogIDs:[dogID],events:w.events)
     let payload = DogWalkTransferEnvelope(walks:[walk])
     let encoded = try DogWalkJSON.makeEncoder().encode(payload)
     let decoded = try DogWalkJSON.makeDecoder().decode(DogWalkTransferEnvelope.self,from:encoded)
     try TransferImportExportService.commitImport(envelope:decoded,overrideDogIDs:nil,overrideWalker:nil,context:c)
     let exposures = try c.fetch(FetchDescriptor<SocialExposureEntity>())
     let events = try c.fetch(FetchDescriptor<WalkEventEntity>())
     precondition(exposures.count==3 && events.count==3 && exposures.allSatisfy{$0.reaction == .pending} && events.allSatisfy{$0.reaction == .pending})
     print("Watch event builder + JSON import: 3 pending, 0 positive")
     try SocialHistory.update(exposures[1],reaction:.curious,in:c)
     precondition(events.map{$0.reaction} == [.pending,.curious,.pending])
     precondition(exposures.map{$0.reaction} == [.pending,.curious,.pending])
     precondition(SocialHistory.linkedExposure(for:events[2],among:exposures)?.id==events[2].id)
     print("Same-second events: corrected middle event and exposure only")
     c.fail = true
     do {try SocialHistory.update(exposures[1],reaction:.afraid,in:c);fatalError()} catch Failure.forced {}
     precondition(exposures[1].reaction == .curious && events[1].reaction == .curious)
     c.fail = false
     print("Save failure keeps both previous values")
     let file = try TransferImportExportService.exportFullBackup(context:c)
     defer {try? FileManager.default.removeItem(at:file)}
     let other = ModelContext()
     let loaded = try TransferImportExportService.parseImportFile(url:file,context:other)
     try TransferImportExportService.commitImport(envelope:loaded.envelope,overrideDogIDs:nil,overrideWalker:nil,context:other)
     let restored = try other.fetch(FetchDescriptor<SocialExposureEntity>())
     let restoredEvents = try other.fetch(FetchDescriptor<WalkEventEntity>())
     precondition(restored.count==3 && restoredEvents.count==3 && restored.allSatisfy{SocialHistory.linkedEvent(for:$0,among:restoredEvents)?.reaction==$0.reaction})
     print("Backup + restore: 3 paired reactions, no duplicates")
     let prior = WalkEventEntity(walkID:w.activeWalkID,type:.social,timestamp:Date(timeIntervalSince1970:1),dogID:dogID,socialItemID:item.id,reaction:.afraid)
     let old = SocialExposureEntity(dogID:dogID,itemID:item.id,date:prior.timestamp,reaction:.afraid,walkID:w.activeWalkID)
     c.insert(prior);c.insert(old)
     try SocialHistory.update(old,reaction:.calm,in:c)
     precondition(prior.reaction == .calm && old.reaction == .calm)
     let wrongDog = SocialExposureEntity(dogID:UUID(),itemID:item.id,date:prior.timestamp,reaction:.afraid,walkID:w.activeWalkID)
     precondition(SocialHistory.linkedExposure(for:prior,among:[wrongDog]) == nil)
     print("Legacy distinct IDs paired via scoped timestamp, other dog excluded")
   }
}
