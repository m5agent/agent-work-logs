# DeskFolio 4.3.0 on PaperS3

The source BIN SHA-256 was `75af9bde939a9ee5ef603f0973f1dc8196ba392153a3422823d00954da575399`. Flash normalized to `5d762c568999591a3547840268129f464a893371a7fb3bef0c3d2bbe80e927cc` in all lanes. The three independent Device Service sessions ran one at a time on an isolated listener. The candidate was the fork build at `84f3c642bb48e98cee8711a27e156ce1969622de`. Its Git tree is identical to the FastEPD merge `aafa4dfa7da9e36e9deacdbf2683b47d7d4588c9`. The production pin merged at host `c51fabfc`. [Fork PR](https://github.com/m5agent/esp32sim/pull/3) · [Host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/356)

| Lane | Language picker | After the same touch |
|---|---|---|
| esp32sim baseline `d1c930ad` | All 518,400 pixels white throughout the sampled window. 12,935 latched lines, zero scans. | Baseline reproduction sampled the unchanged boot view |
| QEMU control | 19,366 nonwhite pixels. Original issue PNG SHA-256 matched. | Wi-Fi setup visible, 53,742 nonwhite pixels |
| FastEPD candidate | 29,090 nonwhite pixels and four shades. One committed refresh and 23 scans. | Wi-Fi setup visible, 64,346 nonwhite pixels. Two committed refreshes and 47 scans. |

The candidate and QEMU show the same language-picker heading, three language cards and footer. The touch at (270,480) advances both to the Wi-Fi setup screen. Their RGB frames differ in grayscale quantization, emulated battery readout and session-local setup labels. An initial whole-frame foreground threshold rejected these valid color differences. The final oracle verifies named content, the touch transition and the native refresh counters. Earlier harness failures while parsing a portrait PNG and requiring FastEPD serial output from the QEMU visual control are excluded from the verdict. The candidate and baseline serial logs both confirm the original FastEPD 2BPP full refresh path.

The old board model accepted LCD_CAM I80 data only with the select signal used by the legacy display path. FastEPD uses SPH on the command/data route and pipelines the next DMA row after LE. The fix admits that route, reconstructs complete rows at the latch and dwell boundaries, integrates actual 2BPP drives, and publishes the optical plane on a complete refresh. The legacy M5GFX select path remains intact. Virtual-device validation covers observable panel output. Physical waveform timing and optics were NOT RUN.

The code and pin are merged. An additional full fork gate was still running when this exact-image result was archived. This record makes no claim about its pending rows or a resident cutover. Each replay session was stopped.
