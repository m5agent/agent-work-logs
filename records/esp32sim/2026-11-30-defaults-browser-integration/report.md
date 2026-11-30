# Integration gate

The revised candidate `f8801a9fbbd645063f1532203de1210a1e98222a` contains two ordered `--no-ff` merges onto `9c0447e8e38d0bafc2f124e6e8b8cc5994d30eee`. Final Device Service qualification `6877a9bd155cf858482f714a3e3211f4a0b32939` landed first at `56a19940df78abb9f719330655117784acbca9cd`, followed by browser board parity `c2329ebeb1f0a258eedecbab0dac7390aa31987f`. Both merged cleanly. The result has the same tree as merging the updated qualification branch atop the first candidate.

The first candidate `5c41328605365932042c8e5427ac69c23fab23da` used the earlier qualification pin `4245d96b1cf3fae5c2360a87cd6b716bc1c94c9d`. The revised tree adds only the StamPLC LM75 temperature write route. Completed unaffected gates keep their first-candidate executable identities. The revised head reran StamPLC and StackChan, the still-running board lanes, and the build gates. The fork integration branch stayed at the base while all checks ran.

The qualification tip subsequently advanced to `e534bff0f3b1395718bc28d5124b6e5f0c6e99a4`, adding external NEC delivery through StackChan GPIO10. The final ordered merge first landed that tip at `7e2f653404f845a3b4cc1138eb1cfc806c3b9104`, then browser parity at `4cbb3e94091442386cea09aa2f1287725c1b995e`. The change from the preceding merged tree is limited to the StackChan and shared CoreS3 board files. The Tab5 standalone receipt remains bound to `f8801a9fbbd645063f1532203de1210a1e98222a` and has SHA-256 `6ae7f404f9f92f7508eabe4fbd5821be81932a8f29465f2aadd7b68f281a6ba8`.


## Execution

```sh
cargo build --locked --release -p esp32sim
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
cargo build --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm
CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=8 CARGO_PROFILE_RELEASE_DEBUG=0 \
  cargo test --locked --release --workspace --no-fail-fast -- --include-ignored --skip external_
```

On the first candidate, the four instruction sentinels booted the same S3, C3, C6 and Pocket Tank firmware and ROM inputs on fresh builds of the base and the candidate. The board replay runners used a frozen copy of the candidate binaries. CoreS3 used the archive copy of the runner after the original wrapper's checkout path proved unavailable. Its checker, the ADV checker and the candidate workspace goldens supplied native virtual-device validation. Node.js executed the compiled WASM module for four classic/S3 no-PSRAM controls and the classic PSRAM lifecycle.

The cumulative board replay used the [LX6-B table](https://github.com/m5agent/agent-work-logs/tree/6806ff46edbe0a5d3c7a28059ca1e6b0adbd6d2e/records/esp32sim/2026-11-27-lx6b-integration). The original example tree and several Tab5 probes had been removed. A separate scratch overlay restored retained inputs and staged rebuilt documentation firmware where available. The [firmware receipt](evidence/firmware-summary.json) records the original and used hashes. Guest replay on rebuilt input helps evaluate the candidate. The pinned-image gate still requires the original inputs.

The older ADV CAP harness uses a host UDP peer and reported `no radio peer joined` on the current synchronized transport. The replay used the [synchronized radio gate](https://github.com/m5agent/agent-work-logs/tree/6806ff46edbe0a5d3c7a28059ca1e6b0adbd6d2e/records/esp32sim/2026-11-27-radio-peer-synchronization) with two actual guest endpoints and isolated controls. The host-wall retries serialized the affected lanes and increased the wall timeout.

Physical hardware and browser UI execution were NOT RUN. Packet counts measure modeled delivery. The baseline stayed published, so no rollback was required.

## Common gates on the first candidate

| Gate | Result |
| --- | --- |
| Release workspace | 2,047 passed, zero failed |
| Native and WASM Clippy | PASS with warnings denied |
| WASM compile and Node.js checks | PASS, including four no-PSRAM controls and classic PSRAM lifecycle |
| Instruction sentinels | 4/4 with identical serial and instruction counts |
| CoreS3 | 15/15 docs and stock CDC/input/frame validation PASS |
| Cardputer-ADV | 11/11 docs and stock CDC/input/frame validation PASS, both CAP NFC variants selected the tag 33 times |
| Synchronized radio | Nesso N1 14/14, PaperMono 4/4, both ADV LoRa variants 1/1, ADV CC1101 7/7. Isolated receivers had zero payloads. Nesso N1 and PaperMono used rebuilt images. |
| C6 pair fixtures | Thread delivered five payloads to the child and zero in isolation. Zigbee toggled the LED, reset, rejoined and toggled again. The Arduino pair inputs were rebuilt. |

SX1262 and CC1101 checks exercise guest-side payload delivery. Radio retries reproduced the expected counts and retain the earlier host timeout status in the gate receipt. The S3, C3, C6 and Pocket Tank instruction counts matched while other validation jobs shared the host. This run does not qualify CPU timing.

## Revised candidate fixture outcomes

StamPLC passed 12 Arduino cases and the stock UIFlow2 test, with the expected display documentation defect. StackChan passed 25 Arduino cases and the stock UIFlow2 test, with the expected documentation defect. The socket probe used the same StamPLC sensor sketch on both candidates. The first candidate rejected the LM75 write and the guest read 25.00 °C. The revised candidate accepted both writes and the guest read 25.00, −6.25 and 38.12 °C over I²C. [Socket evidence](evidence/lm75-summary.json)

Tab5 reproduced **25 PASS, 1 DOCS-DEFECT and 2 NOT RUN**. The retained stock 2.5.3 and 2.5.4 images matched their original firmware hashes. The Arduino examples and the three recovered probes used rebuilt images. Source hashes and replacement firmware hashes are included in the receipts. The original speaker source was recompiled with Arduino CLI 1.3.1 and the pinned board package, reproducing the stray `##` error. The corrected speaker, microphone capture and replay, GT911 and ST7123 touch, RTC, Wi-Fi, SD, rail outputs, USB HID and both USB MSC probes passed their existing checker assertions. The two NOT RUN rows remain the missing RS485 and board-specific UIFlow2 sketches. [Archived probe sources](https://github.com/m5agent/agent-work-logs/tree/6806ff46edbe0a5d3c7a28059ca1e6b0adbd6d2e/records/esp32sim/2026-11-26-tab5-launcher/code/board-validation)

On `4cbb3e94`, CoreS3 passed 15/15, both S3-C boards matched their historical verdict sets, and all four instruction sentinels preserved serial output and instruction counts. A separate StackChan stock UIFlow2 probe installed the IR callback over USB CDC, injected `ir-nec 11 34` and `ir-nec 22 56` at 14 and 15 guest seconds, and observed the guest callback pairs `17 52` and `34 86`. The idle control reached the same readiness marker and received zero frames. The first assertion used the callback argument order incorrectly. The corrected replay confirmed both frames. [NEC receipt](evidence/stackchan-nec-summary.json)

## Publication decision

The final release workspace run passed 2,047 tests. Native and WASM Clippy, the WASM build, the latest CoreS3 and S3-C replays, and the four instruction sentinels passed. The cumulative gate retained one new mismatch against the historical table. PaperMono recorded 24 PASS, one DOCS-DEFECT, and one FAIL. The two earlier LoRa exceptions now pass with four ordered payloads and a zero-payload isolated control. Its IMU case failed the second-measurement and stationary-control framebuffer check. The same rebuilt firmware produced byte-identical frames on the base and final candidate, and both failed the unchanged checker. A search found zero copies of the original firmware SHA-256 across 456 candidate binaries. The other per-case verdicts matched the historical gate, including the four e-paper stock home, CDC, and input controls. [Case comparison](evidence/gate-summary.json) · [PaperMono IMU evidence](evidence/papermono-imu-summary.json) · [Paper stock evidence](evidence/paper-stock-summary.json)

The cumulative gate is red because the historical IMU check remains unqualified. The fork's `m5/main` remains at `9c0447e8e38d0bafc2f124e6e8b8cc5994d30eee`, and the milestone tag was withheld.
