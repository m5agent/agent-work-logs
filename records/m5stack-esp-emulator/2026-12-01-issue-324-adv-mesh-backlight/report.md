# Cardputer-ADV mesh-rs 0.5.5 on esp32sim

[#324](https://github.com/m5agent/m5stack-esp-emulator/issues/324) traced the
legacy QEMU stall to a rejected byte access to FE_GEN_CTRL. The ESP32-S3
native fork already supports narrow access on the analog radio windows
through [68e88e17](https://github.com/m5agent/esp32sim/commit/68e88e1792c7cc03f54b47b7a78ffb04a230d597).
The exact native baseline at `be9e6254d75ba0c3977092b92299cede0eb16b01` executed the guest's
FE read and write, reaching 0x42209193 with zero exception cause and fault
address at that point. It then transferred 97,200 LCD pixels and returned
an all-black frame.

The guest sets GPIO38 output enabled and high with IO_MUX GPIO function
and the GPIO matrix selector. M5Stack names G38 as ST7789V2 DISP_BL.
The ADV model derived its backlight visibility from LEDC duty alone.
[Official Cardputer-ADV PinMap](https://docs.m5stack.com/en/core/Cardputer-Adv)

Fork `30539bf1a48bb1406716517ec763de9928da6fc1` uses the physical GPIO38 route for software drive and
uses the duty path for PWM drive. The focused bus test covers disabled
output, static high through a timer tick, static low and release.

The original 3,811,808-byte mesh-rs 0.5.5 has SHA-256
`efb033a59e99d5015ca5ee11fad640e9950b7f770433c5c022114d96d600177e`. The Device Service composed the
8 MiB image with SHA-256 `dbdc71d68c4563a494fccb00109ef00b5ddbe153e3b0fdbb69b484c08cddd4f3`.
[Original firmware listing](https://intemet.ee/meshcore/firmware.html)

## Virtual-device acceptance

Service code `429e9a33af2cb6e45b95d4069f4a8430385299f6` ran in an isolated Device Service with the
candidate native pin and fixture-only review-sta. The package used the
`m5-milestone-issue-324-20261201` tag and verified service overlay
`23bad94bf31d60471d1a51aba2daa36dd7bc3885e4166d551b182972e1c2a1cf`. The isolated service binary SHA-256
was `8fc9ad570731366a32873a9418200a9bb563c6ccddaf55050e1ede059b2b9020`. An initial build shared stale
Cargo output with the unpatched fork gate. Recompiling the overlaid
sources produced the distinct binary used in this receipt. Every sample was a
fresh 240×135 frame. The corrected guest first showed the mesh-rs splash
in the sample at 5.0 seconds, then
Welcome and the next screen after Enter. Normal keyboard activity kept
the screen awake for the 63.2-second
measured nonblack span. The idle CLI diagnostic shows the original firmware
lowering GPIO38 and blanking the panel after inactivity. The session evidence
was exported before shutdown.

Named same-board boot controls under the same candidate service

- CardRadio v1.0 rendered a nonblack frame.
- 玄机OS v60 was blocked at firmware intake. The original download is app-only and its earlier composed image was unavailable. The recomposed image failed the partition-entry check before boot.
- 玄机OS v61 rendered a nonblack frame.

## Fork gate

The release workspace suite passed 2091 tests. Native and WASM
Clippy passed with warnings denied. The four serial sentinels matched the
`be9e6254` baseline's serial bytes and instruction counts on all paired trials.
CoreS3 docs passed 15/15. ADV docs passed 11/11 and the focused ADV unit
batch passed 6. Tab5 reproduced 25 PASS, one existing DOCS-DEFECT
and two NOT RUN. The in-fork Tab5 runner used the original four C6 fixture
images and the raw bb_init stub address 0x4208084c with no ELF dependency.

The C3 sentinel and S31 workspace golden used ROMs checked against the
fork's pinned Espressif digests. The live bundle supplies the other ROMs
and their release manifest hashes. The first workspace attempt stopped
at the missing S31 ROM and the rerun used the same source head. The released binary and protected ports were left in place.
The QEMU, browser and physical hardware lanes were outside this run.
Screenshots and raw job data are represented by hashes and numeric summaries
to omit guest identifiers and service state details.

[Redacted measurements and gate receipts](evidence/guest-and-gates.summary.json)

## Follow-up replay for 玄机OS v60

The archived intake metadata identified the pinned stock factory boot base.
The reviewer intake function recovered the exact historical composed image,
SHA-256 `893d853fbb2e3ea767c75b1e5bd5d1f9a203ef2db9054b938a53f61ad22b1955`,
using the original app bytes. That image rendered 32,400 nonblack pixels at
the 5.0, 10.1 and 15.1 second samples in the same isolated native package and
stopped cleanly. The earlier partition intake attempt is retained above.
[Control replay summary](evidence/os60-replay.summary.json)
