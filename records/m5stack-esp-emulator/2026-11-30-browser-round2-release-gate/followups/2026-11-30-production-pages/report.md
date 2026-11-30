# Browser round 2 production deployment

Pages deployed from merge `ed2db6c9f12716bc15d3f9f57e869f671588e480` in the standard hosted workflow. The live HTTPS manifest matched the hosted artifact byte for byte, and every indexed asset passed its size and SHA-256 check. [Pages](https://m5agent.github.io/m5stack-esp-emulator/) [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857) [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261130-ed2db6c9)

Manifest SHA-256 `1ebb8ce6fe5bef5372fd3ec9f06f94b9fd581291150e54fcf0d8e1aa594f1543`. Archive SHA-256 `24b56ecc606b15e46603581fdcb5ced25eda390e59e6adc3bd2bdda575ba5529`. esp32sim WASM SHA-256 `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`. Assets verified **2215/2215**.

## Hosted browser gate

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| blocking | 44 | 0 | 0 |
| diagnostic | 43 | 1 | 0 |

All 88 planned cases ran, including the 19 that the earlier fail-fast gate had skipped. The hosted Cardputer-ADV QEMU-WASM keyboard diagnostic timed out waiting for the original key IRQ callback and press/release. The required esp32sim cases passed. The independent local Cardputer QEMU-WASM fixed failure remains in the [exact main gate record](../2026-11-30-main-gate/report.md).

## Live per-device results

Chrome executed these virtual-device checks against the published manifest. Selector PASS means the live workbench advertised the reported backend and default. Guest coverage is listed by case. The [machine-readable summary](summary.json) carries firmware, framebuffer, ROM and receipt hashes and cleanup where available.

| Board | Admission | Default | Live evidence |
| --- | --- | --- | --- |
| nesso-n1 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| nanoc6 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on Pages |
| atom-echo | Excluded | — | PASS selector. Unavailable. Separate exact-WASM diagnostic stalled. |
| atom-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atom-matrix | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atom-matrix-v11 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atomu | Excluded | — | PASS selector. Unavailable. Separate exact-WASM diagnostic stalled. |
| basic-v27 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| core2 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe / PASS esp32sim 8 MiB HIMEM probe |
| m5stick | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| stickt2 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| stickc | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| stickc-plus | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| stickc-plus-se | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| stickc-plus2 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| tab5 | esp32sim | esp32sim | PASS selector. PASS esp32sim stock rev0 and C6 / FAIL esp32sim P4 rev 3 C6 negotiation diagnostic |
| atom-echos3r | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3r | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| atoms3r-cam | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3r-m12 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3u | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| cardputer | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe / PASS esp32sim stock-uiflow |
| cardputer-adv | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe / PASS esp32sim display / PASS esp32sim keyboard / PASS esp32sim button / PASS esp32sim stock-uiflow / PASS esp32sim cross-origin editor Run and Interrupt |
| cores3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim display / PASS esp32sim touch / PASS esp32sim uiflow / PASS esp32sim cross-origin editor Run and Interrupt |
| dial | esp32sim | esp32sim | PASS selector. Guest NOT RUN on Pages |
| papercolor | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| paperdiy | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on Pages |
| papermono | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on Pages |
| papers3 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on Pages |
| stackchan | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim continuous servo |
| stamplc | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| sticks3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| stopwatch | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on Pages |
| corematrix | qemu-wasm | qemu-wasm | PASS selector. PASS qemu-wasm stock CoreMatrix encoder, button and display |

## Separate diagnostics and limits

- AtomU and classic Echo were unavailable on live Pages. The same final WASM with diagnostic-only profiles stopped progressing after the RGB-ready and speaker setup at 0.50 and 0.52 guest seconds, respectively, in both interpreter and JIT. Both alternate guest runs lacked continued heartbeats and released their Workers.
- StackChan completed eight successive guest SCS UART pose commands and eight matching readbacks on live Pages, over 16.10 guest seconds. It retained the QEMU-WASM browser default. Earlier esp32sim replays stopped after a read failure or a Y-axis write failure.
- Tab5 stock P4 rev 0 completed the C6 2.0.13 SDIO transport exchange, request 0x116 and response 0x216. The corrected P4 rev 3 diagnostic configured CLK 12, CMD 13, D0–D3 11/10/9/8, and reset 15. The C6 booted and initialized its SDIO slave interface. The P4 did not complete negotiation by 76.90 guest seconds on Pages. The diagnostic timed out and the Worker was released.
- The exact classic Core2 8 MiB PSRAM probe passed on live Pages. It exercised distinct HIMEM pages 127, 128 and 255 with the 8 MiB profile.

All listed functional observations are virtual-device validation. Hardware validation was NOT RUN.
