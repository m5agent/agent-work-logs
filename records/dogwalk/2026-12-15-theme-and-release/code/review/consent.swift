// Native macOS SwiftUI rendering of the exact toggle, confirmation action and submit method.
// A minimal host replaces navigation, toolbar, database queries, and the app's session object.
import AppKit
import SwiftUI
import DogWalkCore
import Foundation

@MainActor
final class Session {
    var statusBanner: String?
    func afterDataChanged(context: ModelContext) {}
}

@MainActor
struct Consent: View {
    let preview: ImportPreviewSummary
    let session: Session
    let context: ModelContext
    let walkers = [WalkerEntity]()
    func dismiss() {}
    // FORM_STATE
    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            VStack(alignment: .leading) {
                // REAL_SELECTION
            }.toggleStyle(.checkbox).frame(width: 360, alignment: .leading)
            VStack {
                // REAL_CONFIRMATION
            }
            .buttonStyle(.plain)
            .frame(width: 360, height: 36)
        }.padding(12).frame(width:384)
    }
    // REAL_SUBMIT
}

@main @MainActor
struct App {
    static func main() throws {
        let app=NSApplication.shared
        app.setActivationPolicy(.prohibited)
        app.finishLaunching()
        for consent in [false,true] {
            let id = UUID()
            let date = Date(timeIntervalSince1970: 1800000000)
            let end = date.addingTimeInterval(900)
            let db=ModelContainer()
            let ctx=db.mainContext
            ctx.insert(WalkEntity(id:id,startDate:date,endDate:end,activeSeconds:900,distanceMeters:760,source:.watch))
            let dto=WalkRecordDTO(id:id,startDate:date,endDate:end,activeSeconds:900,distanceMeters:760,averageHeartRate:104,source:.watch,hkWorkoutID:UUID())
            let packet=DogWalkTransferEnvelope(isFullBackup:true,walks:[dto])
            let zip=try StreamingBackupArchiveWriter().finish(envelope:packet,includeMedia:false)
            var preview: ImportPreviewSummary?
            Task { preview = try await TransferImportExportService.parseImportFileAsync(url: zip, container: db) }
            func settle() { RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.08)) }
            for _ in 0..<40 where preview == nil { settle() }
            let session=Session()
            precondition(preview?.recoverableHealthLinkIDs == [id])
            let host=NSHostingView(rootView: Consent(preview: preview!,session: session,context:ctx))
            let size=host.fittingSize
            let window=NSWindow(contentRect:NSRect(origin:.zero,size:size),styleMask:.borderless,backing:.buffered,defer:false)
            window.contentView=host
            window.setFrameOrigin(NSPoint(x:-10000,y:-10000))
            window.orderFront(nil)
            defer { window.orderOut(nil) }
            settle()
            host.layoutSubtreeIfNeeded()
            func click(_ x:CGFloat, _ y:CGFloat) {
                let p=host.convert(NSPoint(x:x,y:y),to:nil)
                for kind in [NSEvent.EventType.leftMouseDown,.leftMouseUp] {
                    let e=NSEvent.mouseEvent(with:kind,location:p,modifierFlags:[],timestamp:ProcessInfo.processInfo.systemUptime,
                         windowNumber:window.windowNumber,context:nil,eventNumber:0,clickCount:1,pressure:1.0)!
                    window.sendEvent(e)
                    settle()
                }
            }
            if consent { click(20,20) }
            click(192,size.height-30)
            for _ in 0..<40 where session.statusBanner == nil { settle() }
            let links = try ctx.fetch(FetchDescriptor<LocalHealthLinkEntity>())
            let rows = try ctx.fetch(FetchDescriptor<WalkEntity>())
            let banner=session.statusBanner ?? "NO RESPONSE"
            print("CONSENT macOS switchClicked=\(consent) ordinary=\(rows.count) localLinks=\(links.count) message=\(banner)")
            precondition(rows.count == 1 && links.count == (consent ? 1 : 0))
            precondition(banner.contains("新增 0 条") && banner.contains("补回 1 条") == consent)
        }
    }
}
