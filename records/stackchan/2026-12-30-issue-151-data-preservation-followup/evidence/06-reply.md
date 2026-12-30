Posted as a single English comment: https://github.com/m5stack/StackChan/issues/151#issuecomment-8206393673

---

**Conclusion**

I cannot confirm internal M5Stack engineering tracking, an ETA, or that a test firmware will be released or advertised through OTA. The analysis is public in this issue; for an official request, please also contact M5Stack support and reference this thread.

On preserving your data: based on the firmware source, an OTA update (or an app-only restore of the original firmware) does not require unbinding or factory reset and preserves your local settings and server-side profile. On the device, Wi-Fi, account name, servo/motion, display/audio and AI.AGENT settings live in the NVS partition, separate from the OTA app slots and the `assets` SPIFFS partition (`partitions.csv`). The update path downloads an app image with `esp_https_ota` into the inactive OTA slot (`ota.c`, `hal_ota.cpp`); it does not erase NVS or `assets`. Your personality, conversation history, long-term memories, and AI Agent configuration are server-side XiaoZhi/M5Stack agent data tied to the bound device/account (the server `Agent` model has fields such as `memory`, `long_memory_switch`, and `character`), not part of the app image. The OTA image also has to be advertised by the update server as a newer version, so a test build can only arrive this way if M5Stack publishes it there.

The action to avoid is **Unbind & Reset** or any factory reset. In the current firmware, "Unbind & Reset" calls the server unbind endpoint, and the server runs `RestoreDefaultAgent`, which resets the device's agent to the default template; the separate `factoryReset()` calls `nvs_flash_erase()`, erasing local NVS (Wi-Fi, account name, settings). An OTA update does neither.

**Evidence class: code-level verification** (`m5stack/StackChan` @ `0ba4c6b`, source review only; hardware and virtual-device validation NOT RUN).

- Partition layout: https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/partitions.csv
- OTA implementation: https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/utils/ota/ota.c and https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/hal_ota.cpp
- NVS settings / local reset: https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/hal_account.cpp and https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/hal.cpp
- Server agent config / unbind reset: https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/server/internal/model/xiaozhi/agent.go and https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/server/internal/service/agent.go
- Virtual-device validation: NOT RUN. The local `stackchan` virtual profile exists (display/flash/serial/network), but no test firmware containing the fix exists to install, and the profile's power model does not model the SY7088 boost inrush / AXP2101 under-voltage path from the earlier analysis. Hardware validation: NOT RUN — no StackChan K151 here.

**Safe procedure** (general; get build-specific instructions from M5Stack when a build is provided)

1. Record your current version at **Setup → Firmware → Version** and keep the matching official firmware image.
2. Before installing any test build, back up the full flash over USB with `esptool.py` (use `flash_id` to read the flash size, then `read_flash 0x0 <size> stackchan-full-backup.bin`). This captures NVS (`0x9000`, `0x4000`) and `assets` (`0xA00000`, `4M`); server-side memories/history are not in this local backup.
3. Install the test build only through an M5Stack-provided OTA update (**Setup → Firmware → Check for Updates**) or an app-only image from M5Stack. Do not use a full-chip erase or full merged-flash image without the backup and explicit instructions. Do not press **Unbind & Reset** or factory reset.
4. To restore, reinstall the recorded official version through the same OTA/app-only path; NVS and `assets` remain intact. If the device is not in a normal state, write the full backup back with `esptool.py write_flash 0x0 stackchan-full-backup.bin`. Restoring the app does not roll back server-side conversations/memories created during testing, and a local backup cannot restore server-side agent state after an unbind/reset — so keep the binding untouched.
5. I cannot provide build-specific steps until M5Stack provides a test build and confirms its version/partition compatibility.

**What to do meanwhile**

- Keep using the USB-boot-then-unplug workaround. I would not replace the battery or disassemble the unit for this issue; the source analysis points to the firmware `BOOST_EN` startup edge, not battery degradation.
- Waiting for an official fix is reasonable if you do not want to risk a test flash. If you want to help track it, share your current firmware version and a USB-boot serial log in this issue.

**Not covered**

- No test firmware is public; I cannot confirm whether M5Stack engineering will adopt the fix, publish a test build over OTA, or whether a future build changes the NVS schema.
- Hardware validation NOT RUN; virtual-device validation NOT RUN; no firmware build, flash, or OTA was performed.

Full notes: https://github.com/m5agent/agent-work-logs/blob/cee20818fc991409772eeb75b3f0ade684a1edc0/records/stackchan/2026-12-30-issue-151-data-preservation-followup/README.md
