# CoreS3 Battery, PPS and RS232 browser fixtures

Browser-WASM virtual-device validation ran three unchanged CoreS3 UIFlow2 v2.5.3 originals. Host e625d48b9d2f81482def645543a8cda2f051a65f, fork 87b0abd4c4682be537ca51063769e4266c246eb2, WASM 4a42ec26c73221b447d324da4a376681e0df494e5c67ca4fc32a78466fd7c7db, manifest 47ac84b64da16608a9c02cb585204992d0d7b0529797a370d40f7f56c3ad4241.

- The 16340 Battery original read the INA226 at I²C address 0x45. Its display changed from about 7.8 V and 0.250 A to 6.8 V and 0.750 A, then returned to its initial frame.
- The PPS original used I²C address 0x35. Its simulated load changed the readback from constant voltage at 5.5 V and 0.275 A to constant current at 2.0 V and 1.0 A. The original restored its first frame when the load was reset.
- The RS232 original printed both test lines from GPIO10 UART1 RX. The model delivered 10 and 20 bytes, including the line endings. An oversized input was rejected and changed neither the guest output nor the delivered count.
- The three detached controls omitted the fixture. All six successful sessions closed their Workers. Eight additional Laser TX, MIDI, Synth and ASR browser runs passed on the same runtime.

The first local candidate build stopped at a JSON constructor type mismatch. The corrected candidate compiled. The first RS232 replay observed no output after it sent while the editor was starting the program. A retry on the same runtime waited for the original's setup frame and reproduced both messages and the controller counter.

The native gate passed 2,087 workspace tests, both Clippy lanes, four sentinel groups, CoreS3 15/15 and ADV 11/11. Tab5 recorded 25 PASS, one existing Speaker source defect and two no-original cases. Physical analog behavior and serial voltage levels were NOT RUN. Live Pages replay is pending. [Exact sources, firmware and controller receipts](evidence.summary.json)
