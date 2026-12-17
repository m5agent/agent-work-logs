"""Extract app paths into a throwaway, offline test build; no changes to the project."""
from pathlib import Path
import re, sys, shutil
repo, out = map(Path, sys.argv[1:])
app = repo / 'DogWalk'
core = repo / 'Packages/DogWalkCore/Sources/DogWalkCore'
(out / 'core').mkdir()
for f in core.rglob('*.swift'):
    shutil.copy(f, out / 'core' / f.name)
live = out / 'core/DogWalkLiveActivityModels.swift'
s = live.read_text()
assert s.count("UserDefaults(suiteName: DogWalkSchema.appGroupID)") == 4
# Isolate App Group storage and defaults, preserving the application's actual queue / JSON logic.
s = s.replace("UserDefaults(suiteName: DogWalkSchema.appGroupID)", "UserDefaults(suiteName: \"DogWalkLaunchProof.\" + ProcessInfo.processInfo.arguments[1].components(separatedBy: \"/\").dropLast().last!)")
key = "FileManager.default.containerURL(forSecurityApplicationGroupIdentifier: DogWalkSchema.appGroupID)"
assert s.count(key) == 1
s = s.replace(key, 'Optional(URL(fileURLWithPath: ProcessInfo.processInfo.arguments[1]))')
live.write_text(s)
settings = (app/'Services/AppSettingsStore.swift').read_text()
assert "static let shared = AppSettingsStore()" in settings
(out/'Settings.swift').write_text(settings.replace("static let shared = AppSettingsStore()", "static let shared = AppSettingsStore(defaults: Probe.defaults)"))
models = (app/'Models/SwiftDataModels.swift').read_text()
session = (app/'Services/WalkSessionManager.swift').read_text()
watch = (repo/'DogWalkWatch/WatchWorkoutManager.swift').read_text()
health = (app/'Services/HealthKitManager.swift').read_text()
comp = (repo/'DogWalkWatchWidgets/DogWalkWatchWidgetsBundle.swift').read_text()
def block(src, start, end='\n}'):
    i = src.index(start)
    return src[i:src.index(end, i)+len(end)]
def before(src, start, end):
    i = src.index(start)
    return src[i:src.index(end, i)]
def method(name):
    return block(session, '    func '+name+'(', '\n    }')
def line(src, needle):
    return next(l for l in src.splitlines() if needle in l)
paths = ['import Foundation\nimport CoreLocation\nimport SwiftData\nimport HealthKit\nimport OSLog\nimport DogWalkCore\nimport AppIntents\n']
for name in ['DogEntity','WalkEntity','WalkEventEntity','WeightEntryEntity','LocalHealthWalkEntity','SocialExposureEntity']:
    paths.append(block(models, 'final class '+name+' {').replace('@Attribute(.externalStorage) ',''))
paths.append(block(models, 'enum PersistenceHelper {'))
paths.extend(['@MainActor extension WalkSessionManager {',method('processPendingWidgetCommands'),method('refreshWidgetSnapshot'),'    @discardableResult',method('logQuickEvent'),'}'])
controls = (core/'LiveActivity/SharedControlIntents.swift').read_text()
controls = before(controls,'public struct WidgetStartWalkControlIntent:', '\n#endif')
controls = controls.replace(block(controls,'    static func postDarwinNotification()', '\n    }'), '    static func postDarwinNotification() { /* No system notifications in the harness. */ }')
paths.append(controls)
paths += ['struct ComplicationValues {','    let entry: (date: Date, snapshot: WidgetWalkSnapshot)',before(comp,'    private var minutesToday:','    var body:').replace('private var','var'),'}']
# Exercise only the actual configuration choice, never HKHealthStore.
paths += ['@MainActor enum HealthConfiguration {',
          '    static func phone(_ writeMode: HealthKitWorkoutWriteMode, isAvailable: Bool) -> HKWorkoutConfiguration? {',
          before(health, '        guard isAvailable, writeMode != .localOnly', '        let builder = HKWorkoutBuilder'),
          '        return config\n    }',
          '    static func wrist(available: Bool) -> HKWorkoutConfiguration? {',
          '        let applicationContext: [String: Any] = [',
          line(session,'"hkWriteMode": AppSettingsStore.shared.hkWriteMode.rawValue'), '        ]',
          line(watch,'let hkModeRaw = applicationContext["hkWriteMode"]'),
          '        var workoutWriteMode = HealthKitWorkoutWriteMode.localOnly',
          block(watch, '        if let hkModeRaw, let mode = HealthKitWorkoutWriteMode(', '\n        }'),
          before(watch,'        if workoutWriteMode != .localOnly, HKHealthStore.isHealthDataAvailable()','            var createdSession:').replace('HKHealthStore.isHealthDataAvailable()','available'),
          '            return config\n        }\n        return nil\n    }\n}']
(out/'Paths.swift').write_text('\n'.join(paths))
project = (repo/'DogWalk.xcodeproj/project.pbxproj').read_text()
name, = set(re.findall(r'INFOPLIST_KEY_CFBundleDisplayName = "([^"]+)";',project))
assert name == '带狗去'
lines=[]
for platform,path,counts in [('iPhone',app/'Intents/DogWalkAppIntents.swift',[3,2,2,2]),('Watch',repo/'DogWalkWatch/WatchStartWalkIntent.swift',[2])]:
    shortcuts = re.findall(r'AppShortcut\(\s*intent: (\w+)\(\),\s*phrases: \[(.*?)\],\s*shortTitle: "([^"]+)"', path.read_text(),re.S)
    assert counts == [len(re.findall(r'"([^"]+)"', p)) for _,p,_ in shortcuts]
    for intent, phrases, title in shortcuts:
        raw = re.findall(r'"([^"]+)"',phrases)
        assert all(r'\(.applicationName)' in t for t in raw)
        expanded = [t.replace(r'\(.applicationName)',name) for t in raw]
        lines.append(f'SOURCE {platform} {intent} [{title}] '+ ' / '.join(expanded))
assert '用带狗去开始遛狗' in lines[0] and '用带狗去查今天遛了多久' in lines[3]
(out/'phrases.txt').write_text('\n'.join(lines)+'\n')
