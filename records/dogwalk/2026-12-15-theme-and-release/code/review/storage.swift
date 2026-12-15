// Real macOS SwiftData storage engine, reduced synthetic schema, no HealthKit account or iCloud transport.
// Equivalent of @Attribute(.externalStorage) var encodedRouteData: Data, without the Xcode @Model plug-in.
import Foundation
import SwiftData
import Observation
import OSLog

enum PersistenceHelper {
    static let logger = Logger(subsystem: "DogWalkReview", category: "Persistence")
}
final class LocalHealthWalkEntity: PersistentModel {
    var persistentBackingData: any BackingData<LocalHealthWalkEntity> = LocalHealthWalkEntity.createBackingData()
    init(backingData: any BackingData<LocalHealthWalkEntity>) { self.persistentBackingData = backingData }
    static var schemaMetadata: [Schema.PropertyMetadata] {
        [.init(name: "encodedRouteData", keypath: \LocalHealthWalkEntity.encodedRouteData, defaultValue: Data(), metadata: Schema.Attribute(.externalStorage))]
    }
    var encodedRouteData: Data {
        get { getValue(forKey: \LocalHealthWalkEntity.encodedRouteData) }
        set { setValue(forKey: \LocalHealthWalkEntity.encodedRouteData, to: newValue) }
    }
    init(data: Data) { self.encodedRouteData = data }
}

// EXACT_HELPER
func excluded(_ url: URL) throws -> Bool {
    try url.resourceValues(forKeys: [.isExcludedFromBackupKey]).isExcludedFromBackup == true
}
let parent = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
let stage = CommandLine.arguments[2]
let previous = Int(CommandLine.arguments[3])!
let url = parent.appendingPathComponent("DogWalkLocalHealth.store")
let schema = Schema([LocalHealthWalkEntity.self])
let config = ModelConfiguration("DogWalkLocalHealth", schema: schema, url: url, cloudKitDatabase: .none)
let container = try ModelContainer(for: schema, configurations: [config])
let ctx = ModelContext(container)
let mainStore = parent.appendingPathComponent("DogWalk.store")
if previous == 0 { try Data([17]).write(to: mainStore) }
let mainBefore = try excluded(mainStore)
let expected = stage != "before"
Probe.run(url)
let store = try excluded(url)
let mainAfter = try excluded(mainStore)
precondition(store && !mainBefore && !mainAfter)
for suffix in ["-wal", "-shm"] {
    let sidecar = URL(fileURLWithPath: url.path + suffix)
    if FileManager.default.fileExists(atPath: sidecar.path) {
        let marked = try excluded(sidecar)
        precondition(marked)
    }
}
func checkData(count: Int) throws {
    let rows = try ctx.fetch(FetchDescriptor<LocalHealthWalkEntity>())
    precondition(rows.count == count)
    let values = rows.map(\.encodedRouteData)
    for idx in 0..<count {
        precondition(values.contains(Data(repeating: UInt8(12+idx), count: 5000000)))
    }
}
try checkData(count: previous)
ctx.insert(LocalHealthWalkEntity(data: Data(repeating: UInt8(12+previous), count: 5000000)))
try ctx.save()
try checkData(count: previous+1)
let files = try FileManager.default.subpathsOfDirectory(atPath: parent.path)
var blobs = [Bool]()
for item in files {
    let file = parent.appendingPathComponent(item)
    let size = try file.resourceValues(forKeys:[.fileSizeKey]).fileSize ?? 0
    if size == 5000000 { blobs.append(try excluded(file)) }
}
precondition(blobs.count == previous+1 && blobs.allSatisfy { $0 == expected })
print("STORAGE stage=\(stage) previousRowsIntact=\(previous) totalRows=\(blobs.count) primaryMarked=\(store) excludedExternalFiles=\(blobs.filter{$0}.count) ordinaryStoreMarked=\(mainAfter)")
