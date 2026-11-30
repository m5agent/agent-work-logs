# Posted comment (2026-11-30)

Posted as one comment on https://github.com/m5stack/StackChan/issues/136:
https://github.com/m5stack/StackChan/issues/136#issuecomment-7271837526
The posted version appends the work-log permalink; this file keeps the text.

---

On the v1.6.2 points, I checked the released source (`m5stack/StackChan` @ `28b9f0c`, xiaozhi `v2.5.2`):

**Tap to end** — still valid on v1.6.2. The avatar panel tap calls `ToggleChatState` (`firmware/main/hal/board/stackchan_display.cc:256-266`, 2 s debounce); in `Listening` that is `CloseAudioChannel()` (`main/application.cc:817-818`). Closing resets the WebSocket, logs `Websocket disconnected`, and returns the device to idle (`main/protocols/websocket_protocol.cc:161-166` → `application.cc:570-577`). A tap while it is speaking only aborts the reply and re-enters listening (`:815-816`), so the tap has to land in the listening window.

**Does v1.6.2 still chain?** Yes, the path is unchanged: `tts stop` still returns a non-manual-stop session to `Listening` (`main/application.cc:629-638`). WN9L / esp-sr 2.4.7 is a model swap (`firmware/sdkconfig.defaults:14-15`), so a v1.6.2 occurrence would be the same chain rather than a new defect; I cannot measure whether WN9L false-accepts less in a given room.

**Log markers** — any `Wake word detected: <word> (state: N)` line is a wake event (`main/application.cc:904`); from idle a second `Wake word detected: <word>` follows when the channel opens (`:978`), while a wake during playback is a barge-in with only the first line. Listening has detection off (`Kconfig.projbuild:977-984`, `application.cc:1091-1099`), so turns taken from TV speech inside the same conversation show only `>>`/`<<` (`:663`, `:647`) and no wake line. A successful tap shows `Websocket disconnected` and then no further `>>`. Keep those line types, replace the transcript text and the MAC/Client-Id.

**OTA vs full flash** — the app OTA writes only the inactive app slot (`main/ota.cc:355-398`), so bootloader, the 4 MB assets partition and NVS persist; a full flash normally re-provisions Wi-Fi/binding. In the boot log `Running partition: ota_1` indicates an OTA-switched image, while `ota_0` does not discriminate because there is no `factory` partition (`firmware/partitions.csv`). WN9L travels in the app image, so OTA does deliver it.

**Evidence class: code-level verification.** No v1.6.2 unit and no virtual-device run: the local StackChan virtual profile has touch/display/network but no bound device with a live AI session, and the wake-vs-continuation answer depends on the reporter's own log. The unit-specific parts (does it recur on v1.6.2, OTA or full flash, log) still need the reporter.

Full notes: <work-log permalink>
