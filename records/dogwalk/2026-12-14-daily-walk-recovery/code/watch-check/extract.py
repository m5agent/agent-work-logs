"""Build an isolated macOS host around production Watch command and queue code."""
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text()


def between(start, end):
    i = source.index(start)
    j = source.index(end, i + len(start))
    return source[i:j]


def method(name):
    # Only top-level methods with the repository's four-space indentation.
    start = source.index("func " + name + "(")
    start = source.rindex("\n", 0, start) + 1
    return source[start:source.index("\n    }", start) + 6] + "\n"


def replace_once(data, old, new):
    assert data.count(old) == 1, old
    return data.replace(old, new)


print("import DogWalkCore\nimport Foundation\nimport CoreLocation")
print(between("struct WatchDogSummary:", "\n@MainActor"))
print("@MainActor final class WatchWorkoutManager {")
print(between("    var dogs:", "    private let healthStore"))
print(between("    private let locationManager", "    func cycleSelectedDog("))
print("""
    var outgoing = [String]()
    var queueFailures = 0
    func sendLiveStateToPhone(state: String) { outgoing.append(state) }
    func showToast(_ text: String) { statusToast = text }
    func updateComplicationSnapshot(isWalking: Bool, addedSeconds: Int = 0, lastEvents: [WalkEventDTO] = []) {}

    func seed() {
        workoutWriteMode = .localOnly
        let now = Date().addingTimeInterval(-65)
        let walkID = UUID()
""")
print(between("        activeDog = selectedDog", "        isRecording = true"))
print("""
        isRecording = true
        session = HKWorkoutSession()
        saveCheckpoint()
    }
""")
for name in ["togglePause", "logEvent", "discardWalk", "applyRemoteCommand", "finishTransfer"]:
    print(method(name))

# .localOnly never enters the HealthKit branch. Keep all other finish logic.
finish = method("endWalk")
i = finish.index("        if let session, let builder {")
j = finish.rindex("        } else if heartRateBPM > 0", i)
finish = finish[:i] + "        if heartRateBPM > 0" + finish[j+len("        } else if heartRateBPM > 0"):]
print(finish.replace("var hkID: UUID? = nil", "let hkID: UUID? = nil"))

# Retain both decoders. Await each delivery so the caller controls ordering.
for signature in [
    "    nonisolated func workoutSession(_ workoutSession: HKWorkoutSession, didReceiveDataFromRemoteWorkoutSession",
    "    nonisolated func session(_ session: WCSession, didReceiveMessage",
]:
    receive = between(signature, "\n    }") + "\n    }"
    receive = replace_once(receive, "nonisolated func", "func")
    receive = receive.replace(") {\n", ") async {\n", 1)
    receive = replace_once(receive, "Task { @MainActor in", "do {")
    print(receive)

queue = between("    private var pendingDirectory:", "    private func updateComplicationSnapshot(")
base = between("        let base = FileManager.default.urls(for: .applicationSupportDirectory", "        let dir = base.")
queue = replace_once(queue, base, "        let base = URL(fileURLWithPath: FileManager.default.currentDirectoryPath).appendingPathComponent(\"temp\")\n")
log = next(line for line in queue.splitlines() if "logger.error(" in line)
queue = replace_once(queue, log, "            queueFailures += 1")
assert ".userDomainMask" not in queue
print(queue)
print("}")
