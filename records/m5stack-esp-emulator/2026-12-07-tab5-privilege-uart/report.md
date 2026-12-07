# ESP32-P4 Tab5 startup acceptance

## Root cause and review

The old core stayed in machine mode after `mret`, so the first sandbox system call was reported as cause 11. The new model records the originating privilege in MPP, restores it on `mret`, and sets MPP to U. The focused tests cover cause 8 from U-mode, cause 11 from M-mode, MPRV data permissions, and execution and data access faults. [RISC-V privileged architecture, machine-level ISA](https://docs.riscv.org/reference/isa/v20240411/priv/machine.html).

Review corrected the P4 PMP grain to 128 bytes and made NA4 an unsupported mode. TOR and NAPOT matching preserve lowest-entry priority, first-match coverage, and machine-mode lock effects. Revision 3 exposes 32 entries and its XL configuration lock. A machine-mode cached region runs when the whole fetch window is executable. Compiled loads and stores apply the data permission check before calling the bus. U-mode and MPRV accesses retain the interpreter path. [P4 v1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=123), [P4 TRM](https://documentation.espressif.com/esp32-p4_technical_reference_manual_en.pdf#page=142).

UART2–4 and LP_UART now have the modeled write-one-to-update behavior at offset `0x98`. The six-controller register test observes divisor application, FIFO reset after synchronization, and self-clear. Review also corrected the LP FIFO capacity, count and threshold fields. [Espressif HP UART definitions](https://github.com/espressif/esp-idf/blob/v5.5.4/components/soc/esp32p4/register/hw_ver1/soc/uart_reg.h), [LP UART definitions](https://github.com/espressif/esp-idf/blob/v5.5.4/components/soc/esp32p4/register/hw_ver1/soc/lp_uart_reg.h).

## Virtual-device validation

| Issue | Exact firmware | Observed in its own cold boot |
| --- | --- | --- |
| #423 | Errant Moving Map v0.1.1 | World map frames changed, and serial showed a post-startup `gfx_h` host call |
| #423 | Jinxed Writer v0.1.0 | Editor showed a cursor, dated document, word count and the no-keyboard indicator |
| #423 | Spurious Dictionary Reader v0.1.0 | The app rendered its No dictionary screen and StarDict media instructions |
| #419 | MeshCore-P4 Tab5 v1.0.1 | Serial advanced from GPIO7 into `esp_hosted_init()`. The radio connection menu continued changing |

The [replay summary](evidence/replays-summary.json) records the original upload and padded 16 MiB Flash hashes, runtime SHA, per-run serial excerpts, sampled pixel digests, panel scans and session cleanup. It abbreviates session identifiers and retains the hashes of the original serial and ZIP captures. Frame samples were checked against the app screens, including the deliberately blank storage case. MeshCore provenance uses the exact release BIN and the admitted Flash SHA from the session. The issue's reproduction lists a different Flash SHA from the original session metadata. The record preserves the verified upload and admission hashes. Frame color counts are useful as supporting evidence for visibly distinct images. All four runs had zero resets and returned a stopped session with its mutable Flash released after the evidence request.

## Reproduction

1. Obtain the original BIN for each release with the upload SHA in the replay summary. Use the runtime lock to bootstrap the two release executables, pinned mask ROMs and ESP-Hosted 2.0.13 co-processor assets through `scripts/bootstrap-esp32sim-runtime.py --with-tab5 --rom-dir <pinned-ROMs>`.
2. Start the Device Service on a free loopback port with a separate state directory and private API credential. Set `M5_ESP32SIM_RUNTIME_DIR` to the bootstrapped directory and use `--max-program-revisions 4096`.
3. Upload the BIN with `POST /api/v1/artifacts`. Create a merged Tab5 manifest with `POST /api/v1/firmware`. Verify the admitted Flash SHA against the replay summary, then start `POST /api/v1/sessions` with `device_id=tab5`, the returned firmware ID and `runtime=esp32sim`. Leave the default blank microSD attached.
4. Read `/serial` and fresh `/frame.png?max_age_ms=0` from that session, query `/machine/board/panel` for the frame counter, and fetch `/evidence?include=manifest,serial,frames,logs,qom` before stopping with `purge=0`.

## Timing and checks

See the [command results and boot comparison](evidence/checks-summary.json). The HamRadio Suite v2.30 timing marker is the first captured language-selection screen with identical decoded pixels. The measurements include session startup and sampling delay on the shared host.

Physical testing, text entry, dictionary lookup with supplied media, GPS acquisition and RF transport were `NOT RUN`. To roll back the code path, restore the preceding runtime lock from host main.
