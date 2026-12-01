# Align native framebuffer replies with the control stream

The [PR #333](https://github.com/m5agent/m5stack-esp-emulator/pull/333) rollout extended the native socket idle budget to 15 seconds. Its live Tab5 canary still received frame HTTP 503 after 10.666 seconds. The per-command reply limit remained 10 seconds. PaperColor and StackChan passed their live canaries. After the queue and leases drained, the reviewer retained those two routes and returned the Tab5 playback route to QEMU.

The follow-up extends only the native `frame` command deadline to match the 15-second socket idle limit. The reviewer already allows up to 18 seconds for each native observation request. Inputs and other controls keep the 10-second deadline.

An isolated A/B comparison used the same Tab5 UserDemo firmware and the same esp32sim pin as the live reviewer. Both runs waited for a guest frame, paused the owned guest process for 12.5 seconds, requested a fresh frame, resumed the guest and collected another frame. The prior code gave HTTP 503 with source code `runtime_control_unavailable`. The aligned deadline returned a new PNG without restarting the guest, and both sessions stopped. The receipt records runtime and firmware identities, timings and frame SHA-256 values. [Previous pacing qualification](https://github.com/m5agent/agent-work-logs/blob/8f26db40718576a9aac6f0c1b4293de7bb2f4805/records/m5stack-esp-emulator/2026-12-01-native-reviewer-pacing/report.md)

The primary Device Service remains on PR #332. The frame deadline receiving a guest response is tested on an isolated service. The Tab5 playback route requires a live reviewer canary before restoration.
