# ESP32sim candidate board gaps and StopWatch STA

Virtual-device validation used isolated native and Device Service sessions. The source branch starts at fork commit `447a0dcb`, tagged `m5-milestone-final-defaults-candidate-20261130`. The candidate Service worktree was advanced by concurrent delivery during the run. The final probe commit `b7ecd61d5b2d0a77ddf51cf8ad6605f7f9b61ad8` adds StackChan evidence on top of `2454ce156`, which already contains public StopWatch chord support.

## StackChan BMM150

The paired probe exercises BMM150 slave address 0x10 through BMI270 AUX. The Bosch sensor publishes signed X/Y/Z and unsigned RHALL in an eight-byte burst. The model retains the forced result until read, clears data-ready when the burst is consumed, and exposes the existing trim bank used for signed conversion. Injected +30/−20/+45 µT yielded raw codes +98/−66/+128, RHALL 6926 and data-ready 1. The preexisting QEMU-specific expected application float remains supported in the probe. Native acceptance used the signed raw values and the corresponding guest application axis conversion. The same session reported AXP2101 87%, 4000 mV and charging, INA226 4.00 V, 0.25 A and 1.00 W, and a passing IR input. [Bosch BMM150 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmm150-ds001.pdf)

## StopWatch Demo Plus and the saved review

The merged image starts its application partition at 0x20000. The instruction at PC 0x420caa18 decodes to `s32i.n a10, a2, 0`. The data ROM table pointer stored at 0x3fcefff8 resolves to `dsps_fft2r_w_table_fc32_1024_data` at 0x3ff1c050. The driver generates a table through the pointer. Existing QEMU-compatible mask-ROM semantics discard writes. The esp32sim change applies those semantics to the mask data ROM while preserving the contents and ordinary unmapped-address faults. The stock app subsequently reached its first-run guide and Settings. [Espressif DSP table implementation](https://github.com/espressif/esp-dsp/blob/master/modules/fft/float/dsps_fft2r_fc32_ansi.c)

The saved NVS was applied to the image at the verified partition offset. The portable `review-sta` probe replayed the saved A+B hold, launcher touch navigation, Settings drag and Wi-Fi controls. The first portable run captured guest Wi-Fi initialization, scan, association, DHCP discovery and lease, and isolated capture. A second passing run on the final fork located the Wi-Fi menu row in the live frame before tapping it. The saved setup used fixed screen coordinates and sometimes tapped Volume or Button while the list was moving. The final attempt completed the same menu sequence, captured two isolated flows, and saw the app serial marker `Got IP:`. The last captured app frame was Connecting. The managed worker verdict is a separate acceptance step.

The snapshot incompatibility arose at reviewer dispatch. A direct replay without the configured managed worker did not supply a managed case and returned `E_LINUX_SNAPSHOT_INCOMPATIBLE` before inspecting firmware. The normal snapshot selector with the configured worker chose `stopwatch_preconfigured_sta`. Read-only worker identity and readiness checks passed. Target-specific read-only device and network-capability requests returned HTTP 403 `scope_denied`. The managed saved application verdict remains unverified and #238 stays open.

## Tab5 recording

The pinned Arduino mic sketch was played through the exact ES7210 and I2S DMA path. Controlled four-channel, 48 kHz input carried 733 Hz on ADC1 and 991 Hz on ADC2 in the corresponding TDM slots. Before the change, left input played and right-only input produced silence. Standard I2S now exposes ADC1 and ADC2 in stereo. TDM retains the ADC1, ADC3, ADC2, ADC4 wire order. With the same capture, the projected amplitudes were approximately 2,629 and 2,623 PCM counts. Both channels correlated with their respective tones and the amplitude difference was below 0.4%.

The saved Tab5 speaker reviewer test accepted GT911 touch input on each simulator and ended `SIM_PARTIAL / E_INTERACTION_CLAIM_PARTIAL` because the target application crop did not arrive. Repeated docs-image attempts on esp-emu reached the ESP32-P4 ROM entry marker. The longer 100-second session never observed the REC frame or produced recorded playback. Cross-runtime gain and channel parity therefore remain open.

## Basic v2.7

An A/B run of stock UIFlow2 v2.5.4 showed that IP5306 register 0x70 bit 3 changes the guest charging result with the same empty-cell status. The stock API yielded true for 0x08 and false for 0x00. The model reports 0x08 for the empty-cell scenario with USB input and charge enabled. M5Stack's legacy power behavior describes a charging indication with USB and no battery. This is documentation-backed virtual behavior. [M5Stack power capabilities](https://github.com/m5stack/M5Stack/blob/master/docs/Power_capabilities.md)

Both storage symptoms also reproduced at the base commit. The SD evidence checker was querying LBA zero as a FAT volume despite the card's partition at LBA 2048. The corrected check verified the exact bytes of `WriteTest.txt`. The WAV example opens `sample-6s.wav`; the previous fixture contained only `sample-12s.wav`. A partitioned seed with the requested filename and known 733 Hz, 12 kHz PCM yielded the expected capture and playback completion with the same app image. Empty capture now yields a readable checker failure.

## PaperColor combined Wi-Fi and BLE

The archived combined image could not be recovered from the saved jobs, boot contexts or test artifacts. A source rebuild used UIFlow2 release/2.5.3 at `db526eccc003335a89c3237112fcf2d1eb2d0904`, ESP-IDF `735507283d5b2f9fb363a1901172dbd9e847945d`, and the checked-in `tests/uiflow2/unified_papercolor` application. The build selected external NimBLE H4 on UART1 at 921600 baud, RX GPIO32 and TX GPIO33. It reused the pinned stock 2.5.3 system filesystem, verified the exact partition layout, and formatted the probe VFS at 0x820000. The rebuilt firmware SHA-256 is `520ad518ab353d10eca5e246c4a47ac1c91b9ca0a7f4ab4d223699a142af1428`.

On both esp32sim and the QEMU reference, one guest completed Wi-Fi association and DHCP, fetched the controlled HTTP response, and returned the BLE notification ACK through the H4/Bumble path. Both accepted button A and the native guest emitted its key marker. The QEMU frame changed. The native frame remained white during the original fixture run. The fixture configures its debug UART on GPIO44/45, which are the e-paper chip select and audio codec power enable. An alternate UART assignment produced a panel update and then timed out before radio setup. Combining drawing calls into fewer refreshes with the same alternate pin assignment also timed out. Simultaneous frame and radio acceptance remains open. [PaperColor pin map](https://docs.m5stack.com/en/core/PaperColor)

## Saved frame replays

Nesso Meshtastic reached the four-device I2C scan and changed frame after all three saved button inputs. Frame reads were taken one second after each input to observe guest repaint. Start and end captures were also retained, including a black display after an idle timeout. StopWatch Star Touchpad accepted two taps and a drag. OCR detected 1.5× sensitivity and the post-Start Bluetooth pairing screen. This verifies the saved frame sequence. A matched replay of the patched 447a0dcb build also met both cases. The milestone incorrectly depended on sampled frame filenames and immediate post-input capture. The new evidence uses the observed state transitions with the original inputs. BLE pairing and HID reports on Star Touchpad were outside this attempt.

The initial diagnostic runtime omitted the Service control patch, causing an unreliable frame/input comparison. That attempt was excluded from positive results. The qualified runs use the pinned patch, runtime manifests, exact images and retained stop receipts.

## Regression and integration

- Release workspace ran 2,063 tests with zero failures after staging the pinned cosimulation input files. The first attempt had missing P4 fixture files.
- Native and WASM Clippy passed with warnings denied. The release WASM build completed and stripped DWARF while retaining names. No browser guest test is claimed.
- Four boot sentinels and Pocket Tank matched baseline stdout and instruction counts.
- CoreS3 passed 15/15. Cardputer ADV passed 11/11. The Tab5 checker reported 25 PASS, one existing speaker source typo, and two intentionally unexercised documentation cases.
- Basic v2.7 passed the corrected SD, WAV and stock checks. The onboard IMU documentation case remains classified as a documentation defect. StackChan RTC passed with a matching virtual AP, and audio passed with the checker’s documented fixture tones and silent control. The StopWatch PM1 amplifier restoration trace and four PaperColor Arduino batch checks reproduced the previous milestone outcomes and remain failed.
- The service suite reported 2,605 tests, with 2,595 passing and 10 skipped. The four generated validators and the branch scope check passed. No resident routing change or merge was applied.

Use the fork branch below with the candidate service commits and the pinned control patch. The native experiments used an optimized build from the identified commit and the release suite used the standard release profile. The receipt identifies the runtime binaries, firmware, and stopped sessions by digest. The archive excludes private endpoints, worker configuration, identifiers and raw firmware/ZIP bytes.

- [Fork branch](https://github.com/m5agent/esp32sim/tree/m5/fix-board-gaps-final)
- [Candidate Service commit](https://github.com/m5agent/m5stack-esp-emulator/commit/b7ecd61d5b2d0a77ddf51cf8ad6605f7f9b61ad8)

Run the release and static checks with the pinned ROMs and cosimulation fixtures from the fork's validation environment.

```sh
cargo +stable test --release --workspace -- --include-ignored --skip external_
cargo +stable clippy --workspace --all-targets -- -D warnings
cargo +stable clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
```

Reproduce the PaperColor app with an H4 UIFlow2 build and the checked-in guest in the candidate service repository.

```sh
python tests/uiflow2/run_profile_ui_test.py --base "$PAPERCOLOR_H4_BASE" \
--machine m5papercolor --files-dir tests/uiflow2/unified_papercolor \
--vfs-offset 0x820000 --vfs-size 0x7df000 --flash-size 0x1000000 \
--expected-size 400x600 --layout-policy strict --format-vfs --build-only
```

Upload the composed image to Device Service `/api/v1`, create a session using the `uiflow2-papercolor-unified` network profile, then capture serial, network, frames, button A and evidence before stopping with `purge=0`. Use the profile's default application marker. For rollback, omit the fork branch commits from integration and retain the prior runtime pin and routing.
