import AppKit
import SwiftUI
import DogWalkCore
import UniformTypeIdentifiers

enum DogWalkModelContainer { static let isStoreDemoMode = false }

@MainActor
final class UIPasteboard {
    static let general = UIPasteboard()
    var string: String?
}

@MainActor @Observable
class WalkSessionManager {
    var watchCalls = 0
    func syncDogsCatalogToWatch() { watchCalls += 1 }
}

@MainActor
class AgentExportService {
    static let shared = AgentExportService()
    var calls = 0
    func scheduleSync(context: Int, settings: AppSettingsStore) { calls += 1 }
}

struct PhoneHomeModulesSettingsView: View { var body: some View { EmptyView() } }
struct NavigationTabsSettingsView: View { var body: some View { EmptyView() } }
struct WatchLayoutSettingsView: View {
    let socialItems: [Int]
    var body: some View { EmptyView() }
}

@MainActor
enum Probe {
    static var frames: [String:CGRect] = [:]
    static var input = ""
    static var message: String?
    static var file: URL?
}

private struct TestDismiss: EnvironmentKey { static let defaultValue: () -> Void = {} }
extension EnvironmentValues {
    var testDismiss: () -> Void {
        get { self[TestDismiss.self] }
        set { self[TestDismiss.self] = newValue }
    }
}

extension View {
    @MainActor func track(_ name: String) -> some View {
        onGeometryChange(for: CGRect.self) { $0.frame(in: .named("probe")) } action: { rect in
            Probe.frames[name] = rect
        }.onDisappear { Probe.frames.removeValue(forKey: name) }
    }
    @MainActor func testSheet<V: View>(isPresented: Binding<Bool>, @ViewBuilder content: @escaping () -> V) -> some View {
        overlay {
            if isPresented.wrappedValue {
                content().environment(\.testDismiss, { isPresented.wrappedValue = false })
            }
        }
    }
    @MainActor func testImporter(isPresented: Binding<Bool>, allowedContentTypes: [UTType],
                                 onCompletion: @escaping (Result<URL, Error>) -> Void) -> some View {
        onChange(of: isPresented.wrappedValue) { _, flag in
            if flag {
                isPresented.wrappedValue = false
                onCompletion(.success(Probe.file!))
            }
        }
    }
}
