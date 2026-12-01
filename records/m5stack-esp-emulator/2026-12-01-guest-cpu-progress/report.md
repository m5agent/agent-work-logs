# Expose native guest CPU progress

The reviewer could not verify sustained guest execution through the Device Service session API. The new schema 1 sample returns cumulative retired instructions per core and in aggregate, scheduler time, and completed chip resets with the SoC cause. Reads run at a scheduler boundary on the guest thread with no deferred-tick flush. Idle advances, traps and host function substitutions add nothing to retirement.

- Device Service source `4769f1a3cfbdee7fef82e1383bbb8cab7d6fd28c` from `5980404495e86d6a4b1d2786cc31542f701e8ff2`.
- esp32sim integration change `c51f196b6eea7dd476ad43a56d738dd845a1043b` from `8c428b8b8971a8f46309b7f405d61a66ec040cc3`.
- The host branch carries a backport in its existing service-control overlay. Live verification exercised the patched service pin `30539bf1a48bb1406716517ec763de9928da6fc1`, overlay SHA-256 `6df418f41eb142463adff71fe63be92b2a3d37e6cdba43ef37be2eb1ea8384f0`.
- Native binary SHA-256 `e82b7546c8c030b65ae6540c29eed0557c8d63511cb573fd513857aaee6159df`. Verified ESP32-S3 ROM SHA-256 `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`. Both profiles used the same native binary and ROM.

## Virtual-device validation

| Device | Executed Flash SHA-256 | First → middle → last | Elapsed | Delta |
| --- | --- | ---: | ---: | ---: |
| cores3 | `44c7912db911b32efb994e43bbb4ff7164265111e6c5efcfa8867bd86e2ff4c8` | 98,435,131 → 146,735,585 → 195,036,091 | 2.210 s | +96,600,960 |
| cardputer-adv | `b7ac8a5a71938f5432c59f0baa00836f766c92b6dbf7e417fed15c0bd9e227a9` | 79,836,975 → 142,629,967 → 195,762,554 | 2.120 s | +115,925,579 |

Both firmware examples produced changing multicolor frames. Both same-session reviewer progress checks returned PASS. An HTTP reset request rebooted each guest and changed `reset_count` from 0 to 1 and `last_reset_reason` from null to 1 (POWERON). Per-core counters remained nondecreasing across each reset. Device-state component probing was unavailable on both board profiles. The samples came from session detail. A chip-model unit test also requests an RTC software system reset and checks its distinct cause.

The two original binaries are the display examples in [the firmware archive](https://github.com/m5agent/m5stack-firmware-archive/tree/9803a2ebb182082470cf9bc8485822e93bfd5a8e/devices). The Cardputer-ADV archive input SHA-256 is `67bbe34e0e965f6d0491668d45b8007f153ba80be6ab3f8ec2e31e0223ee7972`. The normalized Flash has an extra 4 MiB of erased bytes. The launch image hash is shown above.

The first harness attempt aborted when it treated the normal flashing state as an error. The next attempt passed CoreS3 and stopped before Cardputer-ADV boot when it compared the normalized Flash hash with the unpadded file. The final harness accepted transient startup states and computed the hash after erased-byte padding. All leases were closed with `purge=0`. The final run exported its hashed ZIPs before stop and read back stopped sessions without a live progress sample. Session handles were replaced with board-scoped aliases in this record. ZIP hashes, byte counts and observed data are in the [bounded summary](evidence/progress-summary.json).

## Reproduction

1. Build the native backend with the host branch's `bootstrap-esp32sim-runtime.py` and its pinned ROMs. Use `cargo build --locked --release -j 4 -p esp32sim --bin esp32sim` for the fork checkout build.
2. Start one Device Service with a private state directory and capacity one. Verify device/backend readiness. Upload the original merged examples from the archive, import for the correct board, and create one `esp32sim` lease at a time.
3. Read `GET /api/v1/sessions/{id}` three times with about one second between reads. Require the same ID and running state, strictly increasing `guest_progress.value` and nondecreasing per-core counts. Check changing multicolor frames and unchanged reset count.
4. Call `POST /api/v1/sessions/{id}/reset`, then poll session detail to observe reset count/reason and retained CPU counts. Export evidence and delete the lease with `purge=0`. Verify stopped history, then shut down the owned service.

## Boundaries

This observation establishes CPU execution, including ROM and idle-task instructions. A busy loop can keep the counter moving, so application progress requires independent evidence. Ordinary QEMU profiles have icount disabled. Separately configured QEMU icount USB/HID sessions remain unqualified. No physical hardware, browser guest, application-initiated reset or production rollout was exercised.

## Verification commands

- Full Python platform suite on Python 3.12.14 and Node 22.14.0, 2,613 tests with 11 skips. The initial run found the status-page line limit and a Node 26 flag incompatibility. The final run passed after correcting the docs and selecting Node 22.
- Affected Rust tests, 355 passed. This includes the ESP32-S3 scheduler idle/reset test and the Xtensa trapping-instruction assertion.
- Native and WASM Clippy with Rust 1.100.1 and `-D warnings` passed. Cargo emitted an existing unused-manifest-dependency warning in the native run.
- Rust release workspace with the CI filter `--include-ignored --skip external_` and one test thread, PASS, 2,098 passed, 0 failed, 0 ignored, 35 filtered by the CI exclusion. The first compile was restarted with the complete verified ROM set and explicit test serialization.
- Runtime coverage, peripheral catalog, QEMU profiles, project snapshot, patch forward/reverse checks, PR scope against host `origin/main` and whitespace checks passed.
