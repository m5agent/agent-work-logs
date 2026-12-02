# Issue 363 — BTDM startup on StickC Plus2

The exact m5fido v1.0.5 app BIN `4c26a137200ecdfb6378fd95ba033eb789e39e561939f6822cb47204b44eb4a9` was inserted into its pinned OTA boot context at offset `0x10000`. The prepared 8 MiB flash SHA-256 was `3fada7917c0f89c1e4a7783d472b4efad7eb4fee259ceb60731f956452e6860f` and the ESP32 ECO3 ROM ELF SHA-256 was `920b70635440517866aab2230964a570d2cf2b676658d93c52fbac108c1cca31`. The independently built base CLI reproduced `StoreProhibited` at PC `0x40197017` with EXCVADDR `0x19c`. [Issue](https://github.com/m5agent/m5stack-esp-emulator/issues/363)

The SDK copies `0x1830` bytes to `0x3ffae6e0` from the ROM address found at `_data_start_btdm_rom`. The symbol at `0x4000d4f4` points to `0x4000d890`. The ELF contains the bytes at the RAM address and no file payload at the ROM source. The copy therefore erased the table pointer at `0x3ffafd68`. The fix reconstructs the source from the ELF section through the ROM symbol, including S3's equivalent 12-byte section. C3 retains its existing behavior. Its BSS and the other BTDM BSS regions are cleared through the guest's ROM or SDK startup routines.

With the copy alone, the original firmware held in `r_ld_read_clock` polling the sample busy bit at `0x3ff7101c`. The next replay identified an ECO3 `r_ld_reset` assertion on `0x3ff71004` when the version register read zero. The final change models classic link clock snapshots, version reads and reset/abort strobes through MMIO. The ECO3 ROM disassembly, ESP-IDF ROM symbols and the existing classic QEMU virtual controller informed the register behavior. [ESP-IDF linker symbols](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_rom/esp32/ld/esp32.rom.ld)

Fork `55fb180ee98ba8881c1465b58cf143fa35a506e0` on `22e198350d26498d38f29fc63ecbf55ee8040dfd` boots the same flash, keeps the table pointer `0x3ffafd6c`, traces `r_rwble_reset` at guest time 1.6432 s and reaches the firmware's advertising screen and runs for 65 emulated seconds. The packaged Device Service session independently showed “Waiting for a Client” at 2.300 and 62.661 guest seconds. The same session recorded zero resets and no panic signatures and stopped with evidence retained.

Reproduce the bounded CLI run with `ESP32SIM_ROM_DIR=$ROM_DIR esp32sim --chip esp32 --board m5stack-stickc-plus2 --boot rom --flash-image flash.bin --max-seconds 65 --console uart0 --peek 0x3ffafd68 --trace-fn r_rwble_reset --tft-png end.png`.

The first base executable copied from the shared Cargo target had the candidate digest and its comparisons were discarded. The base was rebuilt in a separate Cargo target and the comparisons were rerun. The first two browser replays stopped in staging due to a stale source pin and a relative fixture path. Both were corrected in the temporary harness before validation.

Both inherited strict Clippy receipts passed. A complete rerun of `cargo +stable test --locked --release --workspace` passed 2082 tests with 118 ignored and zero failures. The native CLI builds used two Cargo jobs, release LTO disabled, eight codegen units and separate build targets for base and candidate. All four sentinels matched the base serial hashes and retired instruction counts. CoreS3 passed 15/15, ADV 11/11 and Tab5 25 PASS. The original Tab5 speaker sketch has a DOCS-DEFECT (double hash on the include). The pinned docs provide no standalone RS485 or Tab5-specific UIFlow2 sketch, so both were NOT RUN. The matched local browser Workbench passed six radio pairs on each revision, CC1101, LoRa1262 and LoRa868 on each of CoreS3 and ADV.

| LX6 suite | Base | Candidate |
| --- | --- | --- |
| stickc-plus2 | 11 PASS, 1 DOCS-DEFECT | 11 PASS, 1 DOCS-DEFECT |
| basic-v27 | 9 PASS, 1 DOCS-DEFECT | 9 PASS, 1 DOCS-DEFECT |
| core2 | 15 PASS | 15 PASS |
| core2-axp192 | 14 PASS, 1 FAIL | 14 PASS, 1 FAIL |
| atom-lite | 7 PASS | 7 PASS |
| atom-matrix | 8 PASS | 8 PASS |
| atom-matrix-v11 | 8 PASS | 8 PASS |
| atomu | 3 PASS | 3 PASS |
| atom-echo | 3 DOCS-DEFECT, 3 PASS, 1 FAIL | 3 DOCS-DEFECT, 3 PASS, 1 FAIL |

The Core2 AXP192 battery case is a pre-existing harness mismatch. Both executables reject the `ina` input on this board. The Atom Echo stock firmware emits `ImportError: no module named 'M5Things'` before reaching the REPL on both executables. The two failures are retained in the table.

All firmware execution here is virtual-device validation. Physical testing, FIDO authentication, BLE pairing and RF emission were NOT RUN. The screen is an application startup oracle. Revert the fork commit or restore the previous native pin to roll back.

[Machine-readable results](evidence/results.summary.json)
