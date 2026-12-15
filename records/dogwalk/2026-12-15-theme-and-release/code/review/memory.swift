// In-memory model context. The import, export, duplicate, route and split logic remains from the app.
// No iCloud or live SwiftData in this fixture.
import Foundation
typealias PersistentIdentifier = ObjectIdentifier
struct FetchDescriptor<T> {}
final class ModelContainer: @unchecked Sendable {
    var rows: [AnyObject] = []
    var mainContext: ModelContext { .init(self) }
}
final class ModelContext {
    let container: ModelContainer
    init(_ container: ModelContainer) { self.container = container }
    var autosaveEnabled = false
    func fetch<T>(_ what: FetchDescriptor<T>) throws -> [T] { container.rows.compactMap{$0 as? T} }
    func insert<T:AnyObject>(_ row:T) { container.rows.append(row) }
    func delete<T:AnyObject>(_ row:T) { container.rows.removeAll{$0 === row} }
    func save() throws {}
    func model(for id: PersistentIdentifier) -> AnyObject? { container.rows.first { ObjectIdentifier($0) == id } }
}
enum DogWalkModelContainer { static let isStoreDemoMode = false; static let shared = ModelContainer() }
protocol FixtureKey: AnyObject {}
extension FixtureKey { var persistentModelID: PersistentIdentifier { ObjectIdentifier(self) } }
extension MediaPhotoEntity: FixtureKey {}
extension DogEntity: FixtureKey {}
extension WalkEntity: FixtureKey {}
extension TripEntryEntity: FixtureKey {}
