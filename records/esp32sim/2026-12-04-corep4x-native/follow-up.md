# Core P4X follow-up

- Source PR head: [d4801b8b0de43849beca6c1be07f558d287b2ca1](https://github.com/m5agent/esp32sim/commit/d4801b8b0de43849beca6c1be07f558d287b2ca1).
- Firmware archive PR head: [383c9466ca4c3c1d6f7c51736dc1480cbe8266cd](https://github.com/m5agent/m5stack-firmware-archive/commit/383c9466ca4c3c1d6f7c51736dc1480cbe8266cd).
- Runtime source: `156438b25bad59e3af4635acc87a16688f17a5a5`. Comparison baseline: `55786fbf5b1833c54580cf02f4c88f24472889ff`.

The old P4 interrupt refresh scanned DMA2D RX2 on every refresh on rev3
and included RX2 routing logic in the shared refresh on both revisions.
The new path specializes refresh until the guest configures the RX2 map.
Console hashes and per-core guest instruction counts are recorded with
the paired CPU samples. The repeat retained matching guest work while the
revised medians were within 0.70% of the branch-point build. See the [reproduction receipt](https://github.com/m5agent/esp32sim/tree/d4801b8b0de43849beca6c1be07f558d287b2ca1/docs/evidence/corep4x-rx2-routing).

M5Unified read back control registers 0x10–0x12, then timed out polling
status 0x1E because XLDA and GDA stayed clear. On the revised I2C model
the same image reports IMU enabled and stationary board-frame acceleration
(0, 0, −1.000) g, with zero angular velocity. The replay checker also
verified the centered marker. Run `tools/corep4x/run.sh imu OUT` followed by
`python3 tools/corep4x/check.py imu OUT` using the archive and pinned ROM.

The factory board profile exposes USB_PHY_SEL at eFuse BLK0 bit 57, as
defined by ESP-IDF v6.1 esp32p4/esp_efuse_table_v3.0.csv. UserDemo recorded
that the startup prompt was skipped at 4.945 guest seconds. The framebuffer
remained visibly active to the 10-second limit. The touch at (390, 460)
left the startup image unchanged. A left swipe at y=245 opened the Function
menu and produced a different framebuffer. Ethernet EMAC reset timed out and the
application continued. See the [guest summary](evidence/follow-up-guest-summary.json).

Both Clippy invocations passed with warnings denied. The CI-style native
workspace suite passed 2,179 tests with 35 external cases filtered. All 16
Node WASM manifest replays and the production section check passed. Native
virtual-device evidence covers stationary IMU data, startup and input.
Physical hardware, sensor timing and motion, USB electrical behavior and
Ethernet data transfer were not run.
