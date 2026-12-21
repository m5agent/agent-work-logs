# Issue #150 body (captured 2026-12-21)

Title: [Bug] K151 v1.18.0: Second wake word detected in state: 3 (idle) but never transitions to connecting
Author: maxkim19931209-sudo
State: OPEN; comments: 0

```text
Device: StackChan K151
Firmware: v1.18.0 (self-hosted xiaozhi-esp32-server)
Wake word: 你好小智

First wake works, session closes cleanly. Second wake is detected in serial log but never transitions idle -> connecting. Tapping screen still works.

Log:
Wake word detected (state: 3) -> idle -> connecting -> listening -> speaking -> idle
Wake word detected (state: 3) -> no state transition

Expected: second detection transitions like the first.
```
