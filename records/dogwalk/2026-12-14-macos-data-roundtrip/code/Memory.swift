// Only the CRUD operations needed by the test. No database or CloudKit is exercised.
struct FetchDescriptor<T> {}
final class ModelContext {
    var rows: [AnyObject] = []
    func fetch<T>(_ what: FetchDescriptor<T>) throws -> [T] {rows.compactMap{$0 as? T}}
    func insert<T:AnyObject>(_ row:T) { rows.append(row) }
    func delete<T:AnyObject>(_ row:T) { rows.removeAll{$0 === row} }
    func save() throws {}
}
enum DogWalkModelContainer { static let isStoreDemoMode = false }
