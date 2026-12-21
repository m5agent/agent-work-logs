**Conclusion**

This is a state-machine bug in xiaozhi-esp32 `v2.2.6`, which is the upstream version bundled in `kisaragi-mochi/stackchan-mcp` `firmware-v1.18.0`. The `v1.18.0` version string and the `Wake word detected (state: 3)` log line match that third-party build. It is not present in the current M5Stack StackChan firmware (`v1.6.2`), which bundles xiaozhi-esp32 `v2.5.2` with the fix.

Why the second wake is dropped: after the first session ends the device is back in `idle` (state 3), but the WebSocket is still connected. On the next wake word, `HandleWakeWordDetectedEvent()` takes the "channel already opened" branch and calls `ContinueWakeWordInvoke()` without first changing the state to `connecting`. `ContinueWakeWordInvoke()` immediately returns unless the state is `connecting`, so no transition happens. The first wake works because the channel is initially closed and the code does set `connecting`; tapping the screen works because it takes a different handler.

**Evidence class: code-level verification** (source and version comparison only).

- Code locations in `stackchan-mcp` `firmware-v1.18.0`: [`firmware/main/application.cc:951-966`](https://github.com/kisaragi-mochi/stackchan-mcp/blob/firmware-v1.18.0/firmware/main/application.cc#L951-L966) calls `ContinueWakeWordInvoke()` directly while still idle when `IsAudioChannelOpened()` is true; [`firmware/main/application.cc:989-994`](https://github.com/kisaragi-mochi/stackchan-mcp/blob/firmware-v1.18.0/firmware/main/application.cc#L989-L994) rejects any state other than `connecting`. The same bug exists in [`xiaozhi-esp32 v2.2.6 main/application.cc:785-799`](https://github.com/78/xiaozhi-esp32/blob/v2.2.6/main/application.cc#L785-L799) and [`v2.2.6 main/application.cc:822-826`](https://github.com/78/xiaozhi-esp32/blob/v2.2.6/main/application.cc#L822-L826); `stackchan-mcp` `CHANGELOG.md` confirms its upstream is `v2.2.6`.
- Upstream fix: [`xiaozhi-esp32 v2.4.0 main/application.cc:845-867`](https://github.com/78/xiaozhi-esp32/blob/v2.4.0/main/application.cc#L845-L867) adds `BeginWakeWordInvoke()`, which always transitions to `connecting` first ("Always pass through the connecting state, even if the audio channel is already opened. ContinueWakeWordInvoke() rejects any other state, so skipping this transition would silently drop the wake word invocation."). `v2.5.2` keeps it.
- Current official firmware: `m5stack/StackChan` `firmware/CMakeLists.txt` is `PROJECT_VER "1.6.2"` and `firmware/repos.json` pins `78/xiaozhi-esp32` `v2.5.2`; the official patch does not alter `BeginWakeWordInvoke()`, so official `v1.6.2` is not affected.

**Fix / next step**

Use a firmware build with xiaozhi-esp32 `>= v2.4.0`, or backport the `BeginWakeWordInvoke()` transition so `HandleWakeWordDetectedEvent()` always calls `SetDeviceState(kDeviceStateConnecting)` before `ContinueWakeWordInvoke()`. Since `firmware-v1.18.0` is from `kisaragi-mochi/stackchan-mcp` and its current main still has the old handler, please report this there or update to a newer build that includes the upstream fix. If you are actually running a different build than `stackchan-mcp firmware-v1.18.0`, please share its repository/release and build commit.

**Not covered**

- Hardware validation: NOT RUN — no StackChan K151 and no self-hosted xiaozhi-esp32-server here.
- Virtual-device validation: NOT RUN. Reason virtual-device validation was not used: the local `stackchan` profile (esp32sim) exists and models display/touch/network/state, but it exposes no wake-word engine and no self-hosted xiaozhi-esp32-server session fixture to drive two consecutive microphone wake-word events; `v1.18.0` is also a third-party build not in the official repository.
- Not verified against your exact self-hosted server or build; the defect is in device-side state handling before/around opening the audio channel.
- Did not modify or rebuild the third-party firmware.

Full notes: https://github.com/m5agent/agent-work-logs/blob/a8bf435f1ca2235d4d96d1b85941212ce2add0e4/records/stackchan/2026-12-21-issue-150-wake-word-idle/README.md
