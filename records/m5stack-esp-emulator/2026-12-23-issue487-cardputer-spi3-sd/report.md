# Cardputer shared SPI3 loses display writes with an SD card

Both board models stopped delivering LCD transfers when firmware mirrored SPI3 onto the LCD and SD pin groups. The LCD uses GPIO36 for clock, GPIO35 for MOSI and GPIO37 for CS. The SD socket uses GPIO40 for clock, GPIO14 for MOSI, GPIO39 for MISO and GPIO12 for CS.

`SpiPins::transfer_sd` returned idle MISO bytes whenever the socket clock appeared in the route, even when SD CS was high. Both boards treated the returned bytes as a completed SD transaction, so they skipped their panel. The helper now releases the card and returns `None` in that case, allowing the board's existing dispatch to reach the LCD. Boards with no selected device continue to return idle MISO bytes. SD command exchange and the GPIO deselection handling are retained. The SPI controller, GPIO matrix and panel model require no production-code changes. [Issue #487](https://github.com/m5agent/m5stack-esp-emulator/issues/487)

## Reproduction

The baseline uses the rollout binary at `3266dad3a5a506ff530ff2752d913a9bff5560ca`. Build the fixed binary at `50e0ab2810b0457a994dfbe5f2c642ca77788ff1` on macOS arm64 with Rust 1.100.1.

```sh
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim
```

Set `FW` to the exact 1,233,264-byte meshcore-cardputer v1.1.0 image from the issue, `S3_ROM` to `esp32s3_rev0_rom.elf`, and `SIM` to the runtime to compare. Run in a scratch directory. The firmware image starts at offset zero and is padded to 8 MiB with erased bytes.

```bash
python3 - "$FW" <<'PY'
import hashlib
import sys
from pathlib import Path

firmware = Path(sys.argv[1]).read_bytes()
assert len(firmware) == 1233264
assert hashlib.sha256(firmware).hexdigest() == "a770ef67e7833c2d9d377ba96d09919c31a367332e3f46af2041ce3f60416920"
flash = firmware.ljust(8 << 20, b"\xff")
assert hashlib.sha256(flash).hexdigest() == "eb36932828a262f23466075e72fd5faa8fef8a2a2fedaa357f797a9c65fe17a7"
Path("flash.bin").write_bytes(flash)
PY
truncate -s 64M blank-fat32.img
mformat -i blank-fat32.img -F -c 1 -N 0x12345678 ::
for board in m5stack-cardputer m5stack-cardputer-adv; do
  for media in sd no-sd; do
    name="$board-$media"
    (
      set --
      if [[ "$media" == sd ]]; then
        cp blank-fat32.img "$name.img"
        set -- --sd-rw "$name.img"
      fi
      "$SIM" --chip s3 --board "$board" --rom "$S3_ROM" --boot rom \
        --flash-image flash.bin --console none --max-seconds 30 \
        "$@" --tft-png "$name.png" --no-dump > "$name.log" 2>&1
    )
    rg 'RAMWR|\[sd-spi\]' "$name.log"
    shasum -a 256 "$name.png"
  done
done
```

Read RAMWR and pixel-write counts from the emulator logs. Decode each PNG as RGB and count all pixels other than `(0, 0, 0)`. The JSON summary records the runtime, ROM, flash, initial SD image and PNG hashes. Each guest stopped at its 30-second virtual-time limit. The exact-firmware acceptance runs issued no console or keyboard input. [Run metadata](run.json) · [Firmware summary](evidence/firmware-summary.json)

## Rust regression

The Cardputer test configures the SPI3 controller and GPIO matrix with both wire groups. On both board profiles, with and without a card, it checks the selected LCD's RAMWR and pixel write, SD CMD0, idle MISO and response discard across a rising SD CS edge. With the original helper, the test observed zero RAMWR on the first Cardputer with SD where it expected one. The StamPLC test uses its shared SPI2 wires and verifies that LCD, SD and idle responses follow their chip selects. The helper test exercises different clock and data routes and partial-command discard.

The helper's other production callers pass a missing SD reply to their existing idle-MISO fallback or continue to the selected panel. The classic ESP32 Core family already dispatches the LCD and SD independently. CoreS3 uses its own SD routing.

```sh
CARGO_BUILD_JOBS=2 cargo test -p esp32s3 --lib cardputer_spi3_routes_mirrored_clock_and_data_by_chip_select
CARGO_BUILD_JOBS=2 cargo test -p esp32s3 --lib -- --skip jittered_preambles_with_pinned_dma_widths
CARGO_BUILD_JOBS=2 cargo test -p esp-soc --lib
```

The first broad debug run was stopped in the unrelated PaperS3/PaperDIY preamble sweep after the changed-path tests had completed. The report records the release gate separately.

## Scope and rollback

Exact-firmware evidence is native esp32sim virtual-device validation. The firmware was compiled for Cardputer-ADV. The original Cardputer profile is an additional simulator comparison for the same firmware and SPI wiring. Physical hardware, QEMU, Device Service and browser runs of this exact firmware are outside the exercised path. Revert `50e0ab2810b0457a994dfbe5f2c642ca77788ff1` to roll back. [Source commit](https://github.com/m5agent/esp32sim/commit/50e0ab2810b0457a994dfbe5f2c642ca77788ff1)

## Measured results

| Runtime | Board | SD | RAMWR | Pixel writes | Non-black pixels | PNG SHA-256 |
| --- | --- | --- | ---: | ---: | ---: | --- |
| base | m5stack-cardputer | sd | 2 | 64800 | 0 | `fdeea095fb81bf634fe7e4d875b2a8d06dca2d547eca77ce5699dc43e13bd923` |
| base | m5stack-cardputer | no-sd | 9 | 291600 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |
| base | m5stack-cardputer-adv | sd | 2 | 64800 | 0 | `fdeea095fb81bf634fe7e4d875b2a8d06dca2d547eca77ce5699dc43e13bd923` |
| base | m5stack-cardputer-adv | no-sd | 9 | 291600 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |
| fixed | m5stack-cardputer | sd | 10 | 324000 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |
| fixed | m5stack-cardputer | no-sd | 9 | 291600 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |
| fixed | m5stack-cardputer-adv | sd | 10 | 324000 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |
| fixed | m5stack-cardputer-adv | no-sd | 9 | 291600 | 8140 | `b199359cd68278930dc880ac81b920b71acdd0fe88714485e77e6dc18322a3d8` |

The pixel-write counter includes repeated writes to the same pixel. Every SD-attached run handled 20 SD commands and read three blocks. All four fixed-runtime PNGs match the two original no-SD PNGs byte for byte. The report retains the black-frame failures on the original runtime.

## Check results

| Check | Result | Details |
| --- | --- | --- |
| Cardputer model regression on original SD routing | FAIL | RAMWR observed 0, expected 1 with SD attached |
| esp-soc debug library tests | PASS | 380 passed, 2 ignored |
| esp32s3 debug library tests | PASS | 232 passed, 1 filtered (PaperS3/PaperDIY preamble sweep) |
| native CLI release build | PASS |  |
| base firmware with SD | FAIL | 2 RAMWR, 64800 pixel writes, 0 non-black pixels on each board |
| base firmware without SD | PASS |  |
| fixed firmware with and without SD | PASS | All four PNGs match the original no-SD controls |
| git diff --check and PR scope | PASS | 3 source blobs, 0 evidence bytes |
| default fat-LTO release workspace | NOT RUN | Stopped during linking to limit load on the shared host. The firmware validation binary used the default release profile. |
| physical boards, QEMU, Device Service and exact-firmware browser run | NOT RUN | Separate execution paths |
| native-clippy | PASS | `cargo clippy --workspace --all-targets -- -D warnings` |
| wasm-clippy | PASS | `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` |
| release-workspace | PASS | 2,376 passed, 0 failed, 38 filtered. All 48 firmware goldens passed. The shared-host release suite used LTO disabled and two build jobs. · `CARGO_PROFILE_RELEASE_LTO=false CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 ESP32SIM_ROM_DIR=<pinned ROMs> cargo test --release --workspace --no-fail-fast -- --include-ignored --skip external_` |
| native-vq | PASS | 48 passed, 0 failed · `CARGO_PROFILE_RELEASE_LTO=false CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops` |
| wasm-build | PASS | `tools/wasm-build.sh` |
| wasm-sections | PASS | `node tools/check-wasm-sections.mjs web/wasm/esp32sim.wasm` |
| wasm-smoke | PASS | 16 demos and the JIT scheduler handoff passed with Node 24.24.0 · `ESP32SIM_ROM_DIR=<pinned ROMs> node tools/wasm-test.mjs hello c3-hello c6-hello c6-xiao c6-wifi p4-hello p4-c6-hosted p4-lcd35-synth s31-mosaico c6-energy-scan c6-contiki c6-contiki-net c6-rpl-net panel tdisplay-prices tdisplay-schematik` |
| evidence-privacy | PASS | `node tools/check-evidence-privacy.mjs` |
| platform-suite | FAIL | 2,720 tests, 11 skipped and 4 failures because Node 26 rejected --experimental-default-type=module · `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` |
| platform-node22-replay | PASS | 3 test methods passed with Node 22.23.5, covering all 4 failed assertions · `PYTHONPATH=platform/tools:platform/tests python3 -m unittest test_public_qemu_profiles.PublicQemuProfileContracts.test_profiles test_public_site.PublicSiteTests.test_browser_runtime_contracts test_public_site.PublicSiteTests.test_browser_url_and_firmware_contracts` |
| runtime_coverage | PASS | `python3 platform/tools/runtime_coverage.py --check` |
| peripheral_catalog | PASS | `python3 platform/tools/peripheral_catalog.py --check` |
| qemu_profiles | PASS | `python3 platform/tools/qemu_profiles.py --check` |
| project_snapshot | PASS | PASS on Python 3.12. Initial invocation lacked Pillow. · `python3 platform/tools/project_snapshot.py --check` |
