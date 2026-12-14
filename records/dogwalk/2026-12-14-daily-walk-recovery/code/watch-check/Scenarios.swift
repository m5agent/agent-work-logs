private extension WatchWorkoutManager {
    func hk(_ packet: MirrorWalkLivePayload) async throws {
        let bytes = try DogWalkJSON.makeEncoder().encode(packet)
        await workoutSession(HKWorkoutSession(), didReceiveDataFromRemoteWorkoutSession: [bytes])
    }

    func wc(_ packet: MirrorWalkLivePayload) async throws {
        let bytes = try DogWalkJSON.makeEncoder().encode(packet)
        await session(WCSession.default, didReceiveMessage: ["mirrorPayload": bytes])
    }

    func run() async throws {
        let fs = FileManager.default
        let dec = DogWalkJSON.makeDecoder()
        let scratch = URL(fileURLWithPath: fs.currentDirectoryPath).appendingPathComponent("temp")
        precondition(pendingDirectory.deletingLastPathComponent().resolvingSymlinksInPath().path == scratch.resolvingSymlinksInPath().path)
        seed()
        let id = activeWalkID!
        let sessionProbe = session!
        precondition(readCheckpoint()?.walkID == id)
        let pause = MirrorWalkLivePayload(kind: .phoneCommand, walkID: id, command: .togglePause,
                                          pauseRequested: true, commandTime: 10)
        var resume = pause
        resume.pauseRequested = false
        resume.commandTime = 12
        try await hk(pause)
        try await wc(pause)
        precondition(isPaused && sessionProbe.pauses == 1 && sessionProbe.resumes == 0)
        try await wc(resume)
        try await hk(resume)
        var late = pause
        late.commandTime = 11
        try await hk(late)
        precondition(!isPaused && sessionProbe.pauses == 1 && sessionProbe.resumes == 1)
        precondition(outgoing == ["paused", "paused", "recording", "recording", "recording"])
        print("PASS  both decoders, duplicate pause and resume, late pause: 1 pause, 1 resume")

        var previous = pause
        previous.walkID = UUID()
        previous.commandTime = 100
        try await wc(previous)
        previous.command = .endWalk
        try await hk(previous)
        previous.command = .discardWalk
        try await wc(previous)
        precondition(isRecording && !isPaused && outgoing.count == 5 && activeWalkID == id)
        var current = pause
        current.commandTime = 13
        try await wc(current)
        precondition(isPaused && sessionProbe.pauses == 2)
        print("PASS  stale walk ID: pause, finish, discard rejected without poisoning the active clock")

        let event = WalkEventDTO(walkID: id, type: .social, socialItemID: SocializationCatalog.builtinItems[0].id)
        let packet = MirrorWalkLivePayload(kind: .phoneCommand, walkID: id, command: .logEvent, singleEvent: event)
        try await hk(packet)
        try await wc(packet)
        precondition(events.count == 1 && events[0].id == event.id && events[0].reaction == .pending)
        precondition(readCheckpoint()?.events.first?.reaction == .pending)
        print("PASS  repeated social event: 1 pending event in the checkpoint")

        // A real directory blocking the target forces Data.write(.atomic) to fail.
        let target = pendingDirectory.appendingPathComponent("\(id.uuidString).dogwalk")
        try fs.createDirectory(at: target, withIntermediateDirectories: false)
        let finish = MirrorWalkLivePayload(kind: .phoneCommand, walkID: id, command: .endWalk, finishNote: "keep")
        try await wc(finish)
        let saved = try Data(contentsOf: checkpointURL)
        let checkpoint = try dec.decode(WatchActiveCheckpoint.self, from: saved)
        precondition(queueFailures == 1 && pendingFinish?.id == id && isRecording)
        precondition(checkpoint.finished?.id == id && checkpoint.finished?.note == "keep")
        precondition(!outgoing.contains("ended") && WCSession.default.outstandingFileTransfers.isEmpty)
        print("PASS  blocked atomic package write: final DTO on disk, no ended signal or transfer")
        let blockedRestart = WatchWorkoutManager()
        blockedRestart.recoverInterruptedCheckpointIfNeeded()
        blockedRestart.flushPendingTransfers()
        let kept = try Data(contentsOf: checkpointURL)
        precondition(kept == saved && blockedRestart.queueFailures == 1)
        precondition(blockedRestart.pendingTransferCount == 0 && WCSession.default.outstandingFileTransfers.isEmpty)
        print("PASS  restart while still blocked: checkpoint unchanged, directory excluded from queue")
        try fs.removeItem(at: target)

        let restarted = WatchWorkoutManager()
        restarted.recoverInterruptedCheckpointIfNeeded()
        restarted.recoverInterruptedCheckpointIfNeeded()
        restarted.flushPendingTransfers()
        let bytes = try Data(contentsOf: target)
        let received = try dec.decode(DogWalkTransferEnvelope.self, from: bytes)
        precondition(received.walks.count == 1 && received.walks[0].id == id)
        precondition(received.walks[0].activeSeconds >= 65 && received.walks[0].note == "keep")
        precondition(received.walks[0].events.map(\.id) == [event.id])
        precondition(received.walks[0].events[0].reaction == nil)
        precondition(SocialReaction.recorded(for: .social, choice: received.walks[0].events[0].reaction) == .pending)
        precondition(!fs.fileExists(atPath: checkpointURL.path))
        precondition(restarted.pendingTransferCount == 1 && WCSession.default.outstandingFileTransfers.count == 1)
        precondition(WCSession.default.outstandingFileTransfers.first?.file.fileURL == target)
        print("PASS  restart after removing obstruction: 1 decoded package, 1 simulated outstanding transfer")

        // Simulate termination after writing the package but before checkpoint deletion.
        try saved.write(to: checkpointURL, options: .atomic)
        restarted.recoverInterruptedCheckpointIfNeeded()
        restarted.flushPendingTransfers()
        let preserved = try Data(contentsOf: target)
        precondition(preserved == bytes && !fs.fileExists(atPath: checkpointURL.path))
        precondition(WCSession.default.outstandingFileTransfers.count == 1)
        print("PASS  matching queued package survives replay unchanged, no duplicate transfer")
        let broken = Data("not a checkpoint".utf8)
        try broken.write(to: checkpointURL, options: .atomic)
        restarted.recoverInterruptedCheckpointIfNeeded()
        let invalid = try fs.contentsOfDirectory(at: pendingDirectory, includingPropertiesForKeys: nil)
            .filter { $0.pathExtension == "invalid" }
        precondition(invalid.count == 1 && !fs.fileExists(atPath: checkpointURL.path))
        let retained = try Data(contentsOf: invalid[0])
        precondition(retained == broken)
        print("PASS  corrupt checkpoint quarantined with its original bytes")
    }
}

@main @MainActor struct Check {
    static func main() async throws {
        try await WatchWorkoutManager().run()
    }
}
