# Core P4X Port A independent review

## Source and diff

Reviewed [PR #439](https://github.com/m5agent/m5stack-esp-emulator/pull/439) at `850052a5646e98931905b5fe911a0874acaa59cb` against `8f8d82428cc56e1b3d549e479627e19ef4ab519e`. The 14-file diff adds the host entry, scopes native admission to Joystick2, gates the P4/C6 I²C runtime feature, and registers board-local coverage. The hardware fixture uses the guest Arduino Wire API and reads from the modeled P4 controller.

The host entry follows the Tab5 Grove shape and states the limits of power switching and browser attachment. The [official Core P4X pin map](https://docs.m5stack.com/en/core/CoreP4X#pinmap) gives external SDA GPIO18 and SCL GPIO16 and internal SDA GPIO11 and SCL GPIO9. The pinned fork attaches external peers to both P4 I²C controllers and resolves each controller's input and output GPIO matrix route before addressing a peer. The onboard peers carry a distinct pin tuple. The controller matches peer pins and address together. [Runtime setup](https://github.com/m5agent/esp32sim/blob/334b8fcb98963e692a5d05c775e2b76b053ed0df/cli/src/lib.rs#L945-L950) · [GPIO routing](https://github.com/m5agent/esp32sim/blob/334b8fcb98963e692a5d05c775e2b76b053ed0df/esp32p4/src/periph.rs#L763-L782) · [Address resolution](https://github.com/m5agent/esp32sim/blob/334b8fcb98963e692a5d05c775e2b76b053ed0df/esp-periph/src/i2c.rs#L353-L366)

The eight guard exceptions are pre-existing catalog omissions pending a separate connector inventory. In a scratch copy of the host catalog, removing only `corep4x` caused the new guard to fail with `'corep4x'` as the sole unexpected missing device. The same HTTP handler returned 404 with code `unknown_device` and message `unknown host: corep4x`. The intact catalog passed both Core P4X discovery tests.

## Independent virtual-device validation

Built the checked-in Wire probe with the `m5stack:esp32@3.3.10-a` core and `m5stack:esp32:m5stack_corep4x` FQBN using the [PR reproduction commands](https://github.com/m5agent/m5stack-esp-emulator/blob/850052a5646e98931905b5fe911a0874acaa59cb/tests/firmware/corep4x/README.md#native-port-a-joystick2). The fresh 16 MiB image had its own SHA-256. Both sessions used that image, the same P4 rev3 ROM and the same native `m5stack-corep4x` runtime binary from commit `334b8fcb98963e692a5d05c775e2b76b053ed0df`.

| Session | Guest serial |
| --- | --- |
| Detached | `COREP4X_PORT_A_NO_ACK status=2` |
| Attached with x=1234, y=-2345 and button pressed | `COREP4X_PORT_A_JOYSTICK2 x=1234 y=-2345 button=0` |

Both evidence ZIPs were collected while the guests were running and passed ZIP integrity checks. Each contains serial, runtime identity and controller telemetry. The reported software I²C counter was zero. The register reads exercised the hardware-controller path. Both guests reached `stopped` after `purge=0` and reported `flash_retained=false`. The isolated listener was shut down. The evidence summary retains hashes and selected observations with unique IDs and local paths removed.

## Scope

The review covers native Joystick2 discovery and I²C reads on Core P4X. Browser guest attachment, other Units, display rendering, power switching and physical hardware were outside the probe. The PR source and branch were unchanged.

## Test results

The focused API and Unit tests passed all 39 cases. The first full Python run with Node 26 recorded four wrapper failures because that Node release rejected the module-default flag. With Node 22.23.5, the full suite ran 2659 tests in 227.825s with 11 conditional skips. Two of the conditional skips were littlefs fixtures. Both passed separately when the installed dependency directory was made available to their test loader. All 38 Node contract scripts passed. The catalog, coverage, profile and snapshot validators passed. The PR scope check reported 14 new blobs, 2,574 evidence bytes and zero errors. Both whitespace checks passed.

GitHub reported success for platform-contracts and network-namespace-policy at the reviewed head. The checks were read through the GitHub integration. [CI run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47793381201)

**APPROVE.** The review found no blocking defects. No fix commits were needed.
