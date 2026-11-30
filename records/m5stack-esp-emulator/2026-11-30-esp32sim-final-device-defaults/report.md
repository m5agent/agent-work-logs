# ESP32sim final Device Service default candidate

**PARTIAL · virtual-device validation** on 2026-11-30. The candidate passed several independent behaviors. Default qualification remains open for all eleven boards.

## Source and runtime provenance

| Item | Identity |
| --- | --- |
| Fork baseline | `7993285e` on `m5/main` |
| Integrated Wi-Fi bridge | `7570431fe33b7ccf4fca816a230197d68b700120`, merged locally in `d6830438` |
| Fork candidate | `m5/fix-final-defaults` at `447a0dcb659ac2d591ce11b29d32111ded30d3f2` |
| Locked service runtime source | `71762d48bfd61c434f902db980e6d42261ca30b4` |
| Native ESP32-S3 binary SHA-256 | `ab6145c52890ebe56a8e22a47ac94050db1c80bce088321dcaf0dc84d5c196c6` |
| Native ESP32-P4 binary SHA-256 | `d5052c4721371471231a4a81d00b5aa7ad8f894b1b594d529a67451e51eff88c` |
| Device Service baseline | `d7ef480b1b7de9914f50fc085b446566f025fba4` |
| Device Service candidate | `88501ebbb38f240aec482dd28219db2ce1df0be1` |
| Service commit at time of guest runs | `e2bf2381548a775e03b82883c35ab3ba30c66976` with local evidence-run adjustments where stated |

The final fork-only commit restores legacy CLI error wording. Service head verification was performed from a clean checkout. Guest results identify the packaged native runtime independently of Rust workspace checks. The final service commit binds provisioning evidence to its actual selected runtime and refreshes generated inventory metadata. The legacy service snapshot and runtime-map setting were preserved. No release tag, service PR, default switch or cutover was performed.

## Device qualification

| Device | Current default | Candidate evidence and remaining acceptance |
| --- | --- | --- |
| Atom EchoS3R | QEMU | Reviewer selected esp32sim. Headless readiness returned `SIM_PARTIAL / E_SIM_APP_READY_PARTIAL`. |
| AtomS3U | QEMU | Reviewer selected esp32sim. Headless readiness returned `SIM_PARTIAL / E_SIM_APP_READY_PARTIAL`. |
| AtomS3R-CAM | QEMU | Reviewer selected esp32sim with display assertions scoped to the runtime capability. Startup readiness remains partial. |
| AtomS3R-M12 | QEMU | Reviewer selected esp32sim with display assertions scoped to the runtime capability. Startup readiness remains partial. |
| AtomS3 Lite | QEMU | Paired UIFlow2 press and release passed on both runtimes. Reviewer startup remains partial. The separate Arduino document button example still missed its serial edges in the batch. |
| Basic v2.7 | QEMU | Reviewer startup passed. IP5306 no-cell readings previously diverged at register 0x70. The Arduino SD and WAV checks failed on the candidate and the same baseline probes. |
| PaperColor | QEMU | `review-sta` guest passed. `uiflow2-papercolor-unified` accepted and booted a compatible stock guest. Exact combined Wi-Fi and BLE guest unavailable. Arduino document batch still has failures. |
| StackChan | QEMU | AXP2101 and INA226 emitted the requested power values. The combined image still reports a magnetometer assertion failure. |
| StickS3 | QEMU | Local AP + STA provisioning passed with finalized pcap. The reviewer correctly recorded the local fixture pass and returned `SIM_PARTIAL / E_NETWORK_PARTIAL` for the full firmware scope. |
| StopWatch | QEMU | B-button managed `review-sta` control passed, with an uninjected control reporting `NOT_USED`. The exact Demo Plus application halted before association. Its saved dedicated STA job still requires the Linux worker contract. |
| Tab5 | QEMU | The candidate accepted 4-channel 48 kHz PCM through ES7210 and I2S. Two native leases booted with the fixture and the Rust test checked lane order and DMA bytes. Exact application recording and complete two-run paired evidence remain open. |

### Basic v2.7

The captured guest maps `READ0` to IP5306 0x70 and `READ1` to 0x71. The earlier no-cell comparison was QEMU `READ0 0x08`, esp32sim `READ0 0x00`, and `READ1 0x00` on both. Section 2.3, page 2 of the data sheet assigns bit 3 of 0x70 to charging state and bit 3 of 0x71 to charge completion. It supplies no battery-disconnected measurement, so the strict parity assertion remains open. [Injoinic I2C IP5306 Register V1.4](https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/docs/datasheet/core/IIC_IP5306_REG_V1.4_cn.pdf)

### StackChan

The guest's INA226 converts two 8,244 μs channels with 16 averages. The fixture waits through the 264 ms conversion interval before evaluating telemetry. The native AXP2101 control changes state of charge through the existing I2C model. The exact candidate guest emitted `STACKCHAN_PMIC_POWER 87 4000 1`, `STACKCHAN_POWER 4.00 0.25 1.00` and `STACKCHAN_MAG 216.0 145.5 -282.2`, followed by `STACKCHAN_PERIPHERAL_DONE FAIL`. The frozen comparison expected the earlier synthetic magnetometer result `118.9 77.3 -356.8`. Resolving BMM150 register packing and compensation across the two backends requires additional matched evidence.

### Tab5

P4 I2S receives all four signed samples in TDM slot order. ES7210 slot enable determines which channels deliver ADC samples. Existing one- and two-channel input paths remain covered by the workspace tests. The exact UserDemo binary SHA-256 is `2d30fa8918bac1e8d09b59eb2fc72ea40500d097efa4812e241ac875ee86e781`. Fixture WAV SHA-256 is `eb4232602c34c301998d654ec2ce0e007b720d572f7176efafb74c0e6ee32b6a` and delivered PCM SHA-256 is `ffb190fbbd4aa141f0e933b1763c54f170a56efe1f6f659c091e0f4ce4e91b4d`. Service receipts report 48,000 frames, 48 kHz, s16le and four channels. This check stops at the guest-facing controller path. [ES7210 Data Sheet](https://files.waveshare.com/wiki/common/ES7210_DS.pdf)

### Network and #238

Native STA uses the fork's isolated virtual AP to Ethernet socket bridge and the service DHCP, DNS, HTTP, TCP, UDP and MQTT fixtures. The positive board matrix exercised 34 catalog devices with flash-compatible control builds. WPA2 wrong-passphrase and offline controls reported `wifi_auth_failed` and `NOT_USED` as expected. Input-free StopWatch reported `NOT_USED`. The passing B hold control SHA-256 is `b0bd91871008355dde07a31f94ebb05f6b89c6d806f09bb3c584c9c4280e88d2`. These rebuilt controls have their own identities. The earlier archived issue report lists two unavailable original control images. [Previous #238 evidence](../2026-11-30-esp32sim-review-sta/report.md)

For StickS3, a single guest starts the SoftAP and exercises onboarding. The native Wi-Fi controller bridges the isolated AP/provisioning relay and the actual STA association through the same session. The exact app SHA-256 is `5c7c0b74a49cef246d11d907c87f97029c238c5f5441ab29585432120e260cd6`. The executed image SHA-256 is `9627c7bc4a313841b5e30477030af7c68d0b76c1172b7a46072938322ba3ec70`. Both the portal client and the guest uplink obtained leases and exchanged HTTP. The retained pcap had 106 packets and SHA-256 `b6bf45916018bdab125a9af3edfe6563f5f275da961fcc0302c87668cffd7753`. Hosted cloud-assistant behavior was outside the fixture.

For PaperColor, the candidate routes the unified profile to the isolated Wi-Fi bridge and models a UART1 connection to the per-session H4 Bluetooth fixture. A compatible stock admission boot passed. The exact combined Wi-Fi/BLE acceptance firmware `10bdf592c27b2e10aa798fd8a536ae8646b5339813934030e4d65f49b0285b65` was unavailable for the paired run.

The StopWatch Demo Plus raw image SHA-256 is `606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac`, with saved NVS SHA-256 `6e1f5296e41a7f2a3ed94e2898d030e10d259cb6d9e2f0fbef90d6f6c87974fd`. The seeded image SHA-256 is `b4a7aca979647244e280f122e9814a520f8f6072b9c0b6320c998e890bac31d8`. Exact-image Service replay on esp32sim with `review-sta` halted with `StoreProhibited`, PC `0x420caa18`, target `0x3ff1c050`, ahead of setup. The network report returned `NOT_USED / no_station_activity`. With the same seeded bytes, the QEMU portable STA diagnostic also returned `NOT_USED / wifi_not_initialized`. Prior ROM symbol analysis identified a write to the read-only `dsps_fft2r_w_table_fc32_1024_data` table. The dedicated saved reviewer job independently returned `E_LINUX_SNAPSHOT_INCOMPATIBLE`. Same-guest application acceptance remains open. [Issue #238](https://github.com/m5agent/m5stack-esp-emulator/issues/238)

## Reproduction and gates

Use the named fork and service commits and the pinned ROM and fixture inputs. Build release Rust tests, native and WASM Clippy and the WASM package. Use the pinned service bootstrap for the native binaries. Run services with isolated state directories. Route arbitrary firmware through Device Service `/api/v1`, upload the SHA-bound input, choose the board and named network profile, wait for guest output, apply board input, retrieve the evidence ZIP and stop with `purge=0`. Use `tests/network/review_sta_controls/build.sh` and `run_matrix.py --runtime esp32sim` for the STA controls. Use the named managed provisioning fixture for StickS3 and select the isolated reviewer runtime map with submissions disabled.

Run the fork's CoreS3, ADV, Tab5 and affected Arduino board regression runners and their checkers with the pinned firmware archive. From a Python 3.12 environment with Node available, run `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` in a clean checkout. Check `runtime_coverage.py`, `peripheral_catalog.py`, `qemu_profiles.py` and `project_snapshot.py` with `--check`, then `check_pr_scope.py` against the service base and `git diff --check` in both repos.

- Rust release workspace passed 2,060 tests. Native and WASM Clippy and the WASM build passed. Four chip hello and Pocket Tank sentinels matched their baseline instruction counts and serial summaries.
- CoreS3 15/15, Cardputer ADV 11/11, K132 Cardputer Arduino 11/11 and Tab5 25 PASS, 1 DOCS-DEFECT, 2 NOT RUN. Nine paired-radio and isolation lanes passed across Nesso N1, PaperMono and Cardputer ADV SX1262, LoRa868 and CC1101.
- Clean service suite passed with 2,601 tests, 11 skipped. Four project validators and candidate scope and whitespace checks passed.
- Reviewer unit coverage passed 370 tests. Thirteen of 20 flag-ON job probes reached `SIM_VERIFIED`. The seven partial jobs were device-input assertion, encoder, dictionary pronunciation, fixed SoftAP, crash control, filesystem output and SD write. Fixed SoftAP network evidence passed while its general frame gate remained partial. Dictionary pronunciation reached its authorized worker environment requirement on retry. The crash control produced its expected partial verdict. The running worker selection remained QEMU wherever the map did not opt in.
- Eleven original #238 reviewer replays ended with 7 `SIM_VERIFIED` and 4 `SIM_PARTIAL` after a capacity retry. Networking was 4 PASS, 5 NOT_USED, 1 PARTIAL and 1 unavailable for the dedicated StopWatch job. No submission was requested. See the [qualification receipt](evidence/qualification.summary.json).
- Arduino board batches contained independent failures on AtomS3 Lite, Basic v2.7, PaperColor, StickS3 and StopWatch. StackChan initially missed the RTC network control and passed it on a matched virtual AP retry. The dedicated combined magnetometer assertion remains open.
- Thirteen of fifteen additional issue replay checks passed their firmware, runtime and application criteria. Meshtastic saw four I2C devices but missed the required two input-driven frame changes. Star Touchpad missed the required frame sequence. StackChan reached all eight servo poses and both StopWatch stock brightness controls passed.
- The JSON receipts summarize local raw artifacts. Instance identifiers, network addresses and workspace paths were removed. Firmware, native runtime, ZIP and pcap hashes allow comparison against the retained source evidence.
- The overall gate remains partial because several reviewer, Arduino fixture, exact-image and paired check conditions remain open. Physical tests and live watcher/reviewer cutover canaries were not run. Candidate services used separate state and were stopped. Resident rollout was skipped, so no new rollback action is required.
