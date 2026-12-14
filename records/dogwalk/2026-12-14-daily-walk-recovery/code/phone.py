"""Run the phone recorder with real files, deterministic location input and an in-memory save fault."""
from pathlib import Path
import sys, tempfile, subprocess
repo=Path(sys.argv[1]).resolve()
app=repo/'DogWalk'
bin=repo/'Packages/DogWalkCore/.build/debug'
runner=Path(__file__).with_name('PhoneRun.swift').resolve()
source=(app/'Services/WalkSessionManager.swift').read_text()
def section(a,b):
    i=source.index(a)
    return source[i:source.index(b,i)]
def method(name):
    i=source.index('    ',source.rindex('\n',0,source.index('func '+name+'(')))
    return source[i:source.index('\n    }',i)+6]+'\n'
models=(app/'Models/SwiftDataModels.swift').read_text().split('enum ImageDownsampler')[0]
for fragment in ['import SwiftData','import UIKit','@Model','@Attribute(.externalStorage) ']:
    models=models.replace(fragment,'')
code='import Foundation\nimport DogWalkCore\nimport CoreLocation\nimport OSLog\n'
code+=section('private struct PhoneActiveCheckpoint','@MainActor')
code+='@MainActor final class WalkSessionManager {\n'+section('    static let shared = WalkSessionManager()', '    private var currentActivity:')
code=code[:code.index('    var canSendWatchCommand:')] + '    var canSendWatchCommand = false\n' + code[code.index('    private var confirmedWatchID:'):]
code=code.replace('let locationManager = CLLocationManager()', 'let locationManager = FakeLocation()')
code+='''
    var currentActivity: FakeActivity?
    var mirroredWorkoutSession: Bool?
    let checkpointURL = URL(fileURLWithPath: "active.json")
    let watchRetryDirectory = URL(fileURLWithPath: ".")
    enum HapticStyle { case medium, light, success }
    func haptic(_ style:HapticStyle) {}
    func requestLocationPermission() {}
    func syncDogsCatalogToWatch() {}
    func startTickTimer() {}
    func startLiveActivity() { currentActivity = FakeActivity() }
    func endLiveActivity() async { currentActivity = nil }
    func updateLiveActivity(force:Bool) {}
    func refreshWidgetSnapshot() {}
    func afterDataChanged(context:ModelContext) {}
    func reverseGeocode(coordinate:GeoCoordinate) async -> (String?,String?) { (nil,nil) }
    var sent:[MirrorWalkLivePayload] = []
    func sendCommandToWatch(_ payload:MirrorWalkLivePayload) { sent.append(payload) }
'''
for name in ['firstDog','startPhoneWalk','enablePhoneLocationUpdatesIfAuthorized','togglePause',
             'storeWalk','logQuickEvent','undoLastStandaloneEvent','saveCheckpoint','clearCheckpoint',
             'recoverPhoneCheckpointIfNeeded','appendLocation','resetActiveState','fetchDefaultWalker',
             'applyWatchLivePayload','ingestWatchPackageData']:
    code+=method(name)
code+=section('    func finishWalk(', '        // 异步补全').replace('guard let savedContext = storeWalk(entity, events: eventsSnapshot, in: context) else','guard storeWalk(entity, events: eventsSnapshot, in: context) != nil else').replace('        let pausesSnapshot = pauseIntervals','')
code+='        return entity\n    }\n'
code=code.replace('predicate: #Predicate {', 'predicate: {')
code+=runner.read_text()
if not (bin/'Modules').exists():
    subprocess.run(['swift','build','--package-path',str(repo/'Packages/DogWalkCore')],check=True)
with tempfile.TemporaryDirectory() as root:
    settings=(app/'Services/AppSettingsStore.swift').read_text().replace('static let shared = AppSettingsStore()', 'static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)')
    assert 'AppSettingsStore(defaults: UserDefaults(suiteName: UUID()' in settings
    Path(root,'Settings.swift').write_text(settings)
    Path(root,'Session.swift').write_text(code)
    Path(root,'Models.swift').write_text(models)
    subprocess.run(['swiftc','-parse-as-library','-swift-version','5','-I',str(bin/'Modules'),
        *sorted(map(str,(bin/'DogWalkCore.build').glob('*.swift.o'))),'Models.swift','Session.swift','Settings.swift',
        str(app/'Services/TransferImportExportService.swift'),'-o','Phone'],cwd=root,check=True)
    subprocess.run(['./Phone'],cwd=root,check=True)
