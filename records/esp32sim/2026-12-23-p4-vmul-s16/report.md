# ESP32-P4 PIE v2.2 signed vector arithmetic

Glassland3D v1.19.0 on CoreP4X exposed two unmodeled instructions in a row. At baseline `ee5179a690272eb9a785bd732a64aa4a861a5f42`, the guest raised illegal instruction with `MEPC=0x48045d66` and `MTVAL=0x8bc79a1f`. With multiply alone (`c770991a1def86f1c1360b7c55808662c44328fb`), it advanced to `MEPC=0x48045d6a` and `MTVAL=0x9ac7231b` in both execution modes. The second commit models the signed add. Both instructions use PIE v2.2 and its existing extension-state handling.

| Instruction | Decode mask | Match | Fields |
| --- | --- | --- | --- |
| `esp.vmul.s16` | `0x03fe647f` | `0x03c6001f` | qz[9:7], qx[31:29], qy[28:26], sat[16], rm[2:0] in bits 15, 12, 11 |
| `esp.vadd.s16` | `0x038effff` | `0x0286231b` | qv[22:20], qx[31:29], qy[28:26], sat[16] |

Espressif binutils 2.43.1 (`esp-14.2.0_20260121`) matched all 8,192 combinations of the multiply's registers, saturation and rounding fields and all 1,024 register and saturation combinations for the add. Corpus rows also check fixed-bit boundaries. Signed multiply forms eight 32-bit products, uses `SAR[5:0]` and rounds according to the encoded mode or `CFG.vxrm`. Both operations clamp signed lane results with `sat` and keep the low 16 bits with `trunc`. References cover the numeric rules in §4.7.2.92, §4.7.2.147 and Tables 4.4-3/4. [ESP32-P4 TRM v1.0](https://documentation.espressif.com/esp32-p4_technical_reference_manual_en.pdf)

esp-emu v1.6.0 reproduced signed saturation, dynamic ties-to-even, and the inexact flag. With FLOOR, counts 31, 32 and 63 sign-filled negative products and zero-filled positive products. The vendor probe trapped at `0x8bc7021f` (explicit FLOOR). The other explicit forms and truncation use the toolchain and TRM as their references. The register-only forms are modeled. Fused signed multiply load/store forms remain outside this patch. The test probe, compiled as a rev 3.1 app, is in [code/vmul-s16.S](code/vmul-s16.S).

## Virtual-device replay

```sh
CARGO_BUILD_JOBS=2 CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=8 \
  cargo +stable build --locked --release -p esp32sim --bin esp32sim-p4

python3 replay.py /path/to/esp32sim-p4 /path/to/results /path/to/roms /path/to/images \
  glassland3d corep4x-1210 corep4x-1213 tab5-1210 tab5-1213
```

Use Pillow 13.0.0 and name the supplied input images after the case keys. The reproducer checks the image and ROM SHA-256 values and runs each case for five emulated seconds with 32 MiB PSRAM, ROM boot, both consoles, and a final PNG. The flash images, ROMs, PNGs and original serial logs are kept outside Git. The baseline build also used `CARGO_PROFILE_RELEASE_DEBUG=0`.

Glassland3D printed `grassland3d on M5Stack CoreP4X: frame 480x480, 12 strips of 40 rows, two cores` and `scene ready in 3391 ms`. The exact firmware was 790,592 bytes with SHA-256 `fe43f09cd65fd2445a6d52e3b0b30c2b203dcc3f12a68e699843c47592451199`. The final PNG has 523 distinct RGB colors. JIT and interpreter agree on the frame, DSI scans and emulated instruction counts. The capture verifies a scene rendered by the five-second checkpoint. First-frame timing was not instrumented.

The bounded replay summaries retain application and device markers. Full UART output, local paths, and process details are omitted. The two commits can be reverted in reverse order to restore the prior model.

## Vendor instruction probe

```sh
riscv32-esp-elf-as-xespv2p2 -march=rv32imafc_zicsr_zifencei_xesploop_xespv -o probe.o code/vmul-s16.S
riscv32-esp-elf-ld -m elf32lriscv --no-relax -Ttext=0x4ff30000 -o probe.elf probe.o
python3 -m esptool --chip esp32p4 elf2image --min-rev-full 301 --flash-mode dio --flash-size 16MB -o probe-app.bin probe.elf
python3 -c 'from pathlib import Path; Path("probe-flash.bin").write_bytes(bytes([255]) * 0x2000 + Path("probe-app.bin").read_bytes())'
esp-emu --chip esp32p4 --firmware probe-flash.bin --timeout 2s --exit-on PIE_PROBE_DONE
```

The vendor's observed default-form lane outputs, as four packed 32-bit words, included these vectors.

| SAR | CFG.vxrm | Packed results |
| --- | --- | --- |
| 0 | FLOOR | `80007fff fffafff6 000a0006 0005fffb` |
| 32 or 63 | FLOOR | `ffff0000 ffffffff 00000000 0000ffff` |
| 2 | HALF_EVEN | `80007fff fffefffe 00020002 0001ffff` |
| 2 | UNNECESSARY | `80007fff fffefffd 00020001 0001fffe` |

esp-emu reported `CFG=0x7c` in the last row, with the inexact bit and saturation status set even though the modeled CFG enable bit reads clear. esp32sim follows the TRM enable-bit behavior.


## Regression gates

- RV32 tests passed (118 passed, two developer-input listings ignored).
- RV32, native workspace, and wasm32 Clippy passed with `-D warnings`.
- The release workspace suite passed (2,408 passed, zero failed, 38 filtered by `--skip external_`). It ran with the pinned P4 and MicroPython fixtures, the CI ROM set, LTO disabled, eight codegen units and release debug info disabled.
- `git diff --check`, branch scope and tracked evidence privacy checks passed.

Both CoreP4X TulipCC images reached the MicroPython prompt with 257 DSI scans. Both Tab5 images reached it with 250 scans. For each fixture, JIT and interpreter had identical frame hashes and guest instruction counts.
