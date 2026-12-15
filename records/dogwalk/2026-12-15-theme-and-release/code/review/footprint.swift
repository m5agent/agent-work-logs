import Foundation
import UniformTypeIdentifiers
import DogWalkCore

// SwiftData's queries are replaced by in-memory DTOs with the same fields.
// The view's aggregation logic and real cluster, suggestions and archive engines execute here.
extension WalkRecordDTO { func toSummaryDTO() -> WalkRecordDTO { self } }
extension TripDTO { func toDTO() -> TripDTO { self } }
let settings = (homeCoordinate: GeoCoordinate(latitude: 30, longitude: 110), tripDistanceThresholdKm: 30.0)
let trips = [TripDTO]()
let now = Date(timeIntervalSince1970: 1_800_000_000)
func walk(_ source: WalkSource, _ city: String, _ lat: Double, _ distance: Double) -> WalkRecordDTO {
    WalkRecordDTO(startDate: now, endDate: now.addingTimeInterval(1800), activeSeconds: 1800, distanceMeters: distance,
                  source: source, cityName: city, bounds: .init(minLat: lat, maxLat: lat + 0.001, minLon: 111, maxLon: 111.001),
                  updatedAt: now)
}
let phone = walk(.phone, "A", 31, 1000)
let health = walk(.healthKit, "B", 31.2, 2500)
let watch = walk(.watch, "A", 31.1, 500)

func report(walks: [WalkRecordDTO], localHealthWalks: [WalkRecordDTO]) -> (Int, Double, [UUID], Int) {
    var cachedCityCount = 0
    var cachedDistanceMeters = 0.0
    var cachedClusters = [PlaceCluster]()
    var cachedTripSuggestions = [TripSuggestion]()
    // VIEW_LOGIC
    return (cachedCityCount, cachedDistanceMeters, cachedTripSuggestions.flatMap(\.matchingWalkIDs), cachedClusters.flatMap(\.walkIDs).count)
}
let stage = CommandLine.arguments[1]
let mixed = report(walks: [phone, watch], localHealthWalks: [health])
let healthOnly = report(walks: [], localHealthWalks: [health])
let overlap = report(walks: [phone, health], localHealthWalks: [health])
if stage == "before" {
    precondition(mixed.0 == 1 && mixed.1 == 1500 && mixed.2.contains(health.id) && mixed.3 == 3)
    precondition(healthOnly.2 == [health.id])
} else {
    precondition(mixed.0 == 2 && mixed.1 == 4000 && Set(mixed.2) == Set([phone.id,watch.id]) && mixed.3 == 3)
    precondition(healthOnly.0 == 1 && healthOnly.1 == 2500 && healthOnly.2.isEmpty && healthOnly.3 == 1)
    precondition(overlap.0 == 2 && overlap.1 == 3500 && overlap.2 == [phone.id] && overlap.3 == 2)
}
print("FOOTPRINTS stage=\(stage) mixedCities=\(mixed.0) mixedMeters=\(Int(mixed.1)) localVisits=\(mixed.3) healthInTrip=\(mixed.2.contains(health.id)) healthOnlyTripIDs=\(healthOnly.2.count) transitionVisits=\(overlap.3)")

let exportType = UTType(CommandLine.arguments[2])!
let envelope = DogWalkTransferEnvelope(exportedAt: now, isFullBackup: true, walks: [phone, watch, health])
let legacy = URL(fileURLWithPath: CommandLine.arguments[3]).appendingPathComponent("legacy.dogwalk")
try DogWalkJSON.makeEncoder().encode(envelope).write(to: legacy)
let writer = try StreamingBackupArchiveWriter()
let url = try writer.finish(envelope: envelope, includeMedia: false)
defer { try? FileManager.default.removeItem(at: url.deletingLastPathComponent()) }
let legacyIsZip = try StreamingBackupArchiveReader.isZipArchive(at: legacy)
let archiveIsZip = try StreamingBackupArchiveReader.isZipArchive(at: url)
let v1 = try DogWalkJSON.makeDecoder().decode(DogWalkTransferEnvelope.self, from: Data(contentsOf: legacy))
let reader = try StreamingBackupArchiveReader(url: url)
defer { reader.close() }
let v2 = try reader.readEnvelope()
precondition(legacy.pathExtension == url.pathExtension && url.pathExtension == "dogwalk")
precondition(!legacyIsZip && archiveIsZip && v1.walks == envelope.walks && v2.walks == envelope.walks)
let both = UTType.json.conforms(to: exportType) && UTType.zip.conforms(to: exportType)
precondition(both == (stage == "after"))
print("DOCUMENTS stage=\(stage) extension=\(url.pathExtension) recordsJSON=\(v1.walks.count) recordsZIP=\(v2.walks.count) declaredParent=\(exportType.identifier) coversBoth=\(both)")
