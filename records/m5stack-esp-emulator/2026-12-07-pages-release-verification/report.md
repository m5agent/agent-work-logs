# Pages post-release virtual-device validation

Tested [pages-20261207-80ddf627](https://github.com/m5agent/m5stack-esp-emulator/tree/pages-20261207-80ddf627) on the [public site](https://m5agent.github.io/m5stack-esp-emulator/). [Workflow run 47754048607](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47754048607) completed successfully on platform commit `80ddf62706976a8f944361e934e474062ac65422`.

## Integrity

The manifest SHA-256 was `881de4b354679de86d617989512f5abbbfa8b5a469c1606e696ed0ec25fce980`. Streamed and hashed each live asset independently. 2,294 of 2,294 matched the listed SHA-256 and byte count, with 327,925,613 bytes and 0 mismatches.

## Browser execution

The checks used installed headed Chrome with ANGLE Metal on Apple M4 and the installed Playwright WebKit and Firefox builds. A fresh browser profile was used per engine, and the mobile test used a separate 390×844 touch context. The desktop suite used one tab per board. The 27 additional one-click entries were checked for startup. An early black or missing frame in that subset does not establish a display failure. The esp32sim WASM SHA-256 was `8db166c9c3a9ac7baf7ee215c0246914bd99781e2fd5b8f7801ae513f9630644`. For each board, the site was opened with a device selection and autostart disabled. The harness clicked Run with both upload inputs empty and read real Worker serial, raw RGB framebuffer pixels and Stop teardown. It counted Chrome workers through CDP and WebKit/Firefox workers through Playwright. Non-black means at least one RGB pixel was nonzero. A first frame can be a splash or test pattern.

| Browser | Device | Outcome | Serial bytes | Frame and non-black pixels | Model | Workers/iframes | Errors or timeout |
| --- | --- | --- | ---: | --- | --- | --- | --- |
| chrome 158.0.8127.108 | Core P4X | Booted | 1,022 | 480×480, 6,388 | corep4x-three | 0/0 | Failed to load resource: the server responded with a status of 404 () |
| chrome 158.0.8127.108 | Tab5 | Booted | 11,386 | 720×1280, 870,372 | tab5-three | 0/0 | — |
| chrome 158.0.8127.108 | CoreS3 | Booted | 812 | 320×240, 0 | cores3-three | 0/0 | page.waitForFunction: Timeout 45000ms exceeded. |
| chrome 158.0.8127.108 | CoreS3 touch reference | Booted | 556 | 320×240, 717 | cores3-three | 0/0 | — |
| chrome 158.0.8127.108 | Core2 | Booted | 850 | 320×240, 74,798 | core2-three | 0/0 | — |
| chrome 158.0.8127.108 | Cardputer-ADV | Booted | 966 | 240×135, 29,065 | cardputer-adv-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3 | Booted | 1,032 | 128×128, 14,265 | atoms3-three | 0/0 | — |
| chrome 158.0.8127.108 | StickC Plus2 | Booted | 896 | 135×240, 29,559 | stickc-plus2-three | 0/0 | — |
| chrome 158.0.8127.108 | Basic v2.7 | Booted | 711 | 320×240, 31,993 | basic-v27-three | 0/0 | — |
| chrome 158.0.8127.108 | Atom Echo | Upload required | 0 | None captured | atom-echo-three | 0/0 | — |
| chrome 158.0.8127.108 | Core P4X mobile | Booted | 996 | 480×480, 6,388 | corep4x-three | 0/0 | — |
| chrome 158.0.8127.108 | Core P4X fallback | Booted | 996 | 480×480, 4,270 | DOM fallback | 0/0 | THREE.WebGLRenderer: THREE.WebGLRenderer: Error creating WebGL context. |
| chrome 158.0.8127.108 | StickS3 | Booted | 672 | 135×240, 0 | sticks3-three | 0/0 | — |
| chrome 158.0.8127.108 | M5Stick | Upload required | 0 | None captured | m5stick-three | 0/0 | — |
| chrome 158.0.8127.108 | M5StickT2 | Upload required | 0 | None captured | stickt2-three | 0/0 | — |
| chrome 158.0.8127.108 | StickC | Booted | 411 | 80×160, 0 | stickc-three | 0/0 | — |
| chrome 158.0.8127.108 | StickC Plus | Booted | 1,198 | 135×240, 30,081 | stickc-plus-three | 0/0 | — |
| chrome 158.0.8127.108 | StickC Plus SE | Booted | 868 | 135×240, 29,886 | stickc-plus-se-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3R | Booted | 504 | 128×128, 0 | atoms3r-three | 0/0 | — |
| chrome 158.0.8127.108 | Atom Lite | Booted | 862 | None captured | atom-lite-three | 0/0 | — |
| chrome 158.0.8127.108 | Atom Matrix | Booted | 878 | None captured | atom-matrix-three | 0/0 | — |
| chrome 158.0.8127.108 | Atom Matrix v1.1 | Booted | 886 | None captured | atom-matrix-v11-three | 0/0 | — |
| chrome 158.0.8127.108 | Atom VoiceS3R | Booted | 837 | None captured | atom-echos3r-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3 Lite | Booted | 504 | None captured | atoms3-lite-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3R-CAM | Booted | 672 | None captured | atoms3r-cam-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3R-M12 | Booted | 672 | None captured | atoms3r-m12-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomS3U | Booted | 672 | None captured | atoms3u-three | 0/0 | — |
| chrome 158.0.8127.108 | AtomU | Booted | 713 | None captured | atomu-three | 0/0 | — |
| chrome 158.0.8127.108 | Cardputer | Booted | 703 | 240×135, 30,139 | cardputer-three | 0/0 | — |
| chrome 158.0.8127.108 | PaperColor | Booted | 672 | None captured | papercolor-three | 0/0 | — |
| chrome 158.0.8127.108 | PaperDIY | Booted | 504 | None captured | paperdiy-three | 0/0 | — |
| chrome 158.0.8127.108 | PaperMono | Booted | 504 | None captured | papermono-three | 0/0 | — |
| chrome 158.0.8127.108 | PaperS3 | Booted | 504 | None captured | papers3-three | 0/0 | — |
| chrome 158.0.8127.108 | Dial | Booted | 672 | 240×240, 0 | dial-three | 0/0 | — |
| chrome 158.0.8127.108 | Chain Captain | Booted | 504 | 240×240, 0 | chain-captain-three | 0/0 | — |
| chrome 158.0.8127.108 | StamPLC | Booted | 504 | 240×135, 0 | stamplc-three | 0/0 | — |
| chrome 158.0.8127.108 | CoreMatrix | Booted | 854 | 16×16, 0 | corematrix-three | 0/0 | — |
| chrome 158.0.8127.108 | Arduino Nesso N1 | Booted | 460 | 135×240, 0 | nesso-n1-three | 0/0 | — |
| chrome 158.0.8127.108 | NanoC6 | Booted | 1,060 | None captured | nanoc6-three | 0/0 | — |
| chrome 158.0.8127.108 | StopWatch | Booted | 504 | 466×466, 0 | stopwatch-three | 0/0 | — |
| chrome 158.0.8127.108 | StackChan | Booted | 504 | 320×240, 0 | stackchan-three | 0/0 | — |
| webkit 27.2 | Core P4X | Booted | 1,022 | 480×480, 6,388 | corep4x-three | 0/0 | — |
| webkit 27.2 | Tab5 | Booted | 11,386 | 720×1280, 870,372 | tab5-three | 0/0 | — |
| firefox 157.0 | Core P4X | Booted | 1,022 | 480×480, 6,388 | corep4x-three | 0/0 | — |
| firefox 157.0 | Tab5 | Booted | 11,386 | 720×1280, 870,372 | tab5-three | 0/0 | — |

## Core P4X

The silver square C157 model rendered the 480×480 Arduino touch example. The front tap logged `Touch clicked at 239, 239`, and the visible click counter advanced. The rear view showed the exposed PCB rendered from the C157 reference reconstruction. Clicking the power cap yielded zero guest messages and an empty error banner. The tooltip read `电源键暂未模拟`. Input SHA-256 was `ed2f533f17c3e44d41d23457c1b55c8479ea77a8c4f75de3f185f21da9e26332`. The dedicated multi-touch example has a different firmware SHA and was outside the one-click reference. The WebGL-disabled fallback measurements were `{"glass": ["400px", "400px"], "screen": [346, 346], "disabled": true, "tooltip": "电源键暂未模拟"}`. In the mobile context a single tap on Run yielded 996 serial bytes and a non-black framebuffer.

## Tab5

Chrome fetched the UIFlow2 v2.5.5 BIN and ESP-Hosted 2.0.13 C6 ZIP with HTTP 200. It reached the launcher, saw `Resp_MSGId for req[0x116] is [0x216]`, and collected 11,386 serial bytes through 30.12 guest seconds. WebKit and Firefox each reached the same launcher and C6 response with 11,386 serial bytes. In each engine the stock firmware emitted no workbench-ready marker by 30 guest seconds. The stock firmware has no workbench marker binding. The runtime sets the marker for a recognized composed workbench or the explicitly allowlisted CoreMatrix stock REPL. Tab5 therefore reaches running with application readiness reported as unknown by design. [Marker binding](https://github.com/m5agent/m5stack-esp-emulator/blob/80ddf62706976a8f944361e934e474062ac65422/platform/web/public-browser-runtime.js#L787-L790)

## Picker and reload

The picker showed 35 one-click, 3 upload-only, 7 service, and 5 model-only devices. The `浏览器可运行` filter included 38 entries. 35 started with serial evidence. The three upload-only rows showed `此型号暂无参考固件` with Run disabled. The filter currently includes any truthy browser availability, including the upload-only branch. [Picker predicate](https://github.com/m5agent/m5stack-esp-emulator/blob/80ddf62706976a8f944361e934e474062ac65422/platform/web/public.js#L1258-L1264)

- default initial matched 112 HTML/JS assets, including 9 with different hashes in the previous release. The browser reported 0 service-worker responses, 0 HTTP-cache responses, 0 stale assets and 0 mismatches. CacheStorage keys were [].
- default reload matched 112 HTML/JS assets, including 9 with different hashes in the previous release. The browser reported 0 service-worker responses, 131 HTTP-cache responses, 0 stale assets and 0 mismatches. CacheStorage keys were [].
- qemu initial matched 112 HTML/JS assets, including 9 with different hashes in the previous release. The browser reported 112 service-worker responses, 100 HTTP-cache responses, 0 stale assets and 0 mismatches. CacheStorage keys were [].
- qemu reload matched 112 HTML/JS assets, including 9 with different hashes in the previous release. The browser reported 112 service-worker responses, 120 HTTP-cache responses, 0 stale assets and 0 mismatches. CacheStorage keys were [].

The cache test used a fresh persistent profile and the previous release manifest for byte comparison. It exercised a warm reload and the QEMU isolation worker. A pre-existing user profile dating from the previous deployment was outside this check.

## Observation boundaries

Chrome, WebKit and Firefox stopped with zero guest Workers and zero iframes in every started session. The forced fallback emitted `THREE.WebGLRenderer: THREE.WebGLRenderer: Error creating WebGL context.` and then used its DOM shell. [Fallback handler](https://github.com/m5agent/m5stack-esp-emulator/blob/80ddf62706976a8f944361e934e474062ac65422/platform/web/device-shell-factory.js#L45-L62)

A black default CoreS3 framebuffer accompanied `M5_UIFLOW_WORKBENCH_READY` and the REPL prompt. The default startup calls `M5.begin()` and prints the marker without issuing a drawing command. The separate touch reference rendered. [CoreS3 startup source](https://github.com/m5agent/m5stack-esp-emulator/blob/80ddf62706976a8f944361e934e474062ac65422/tests/browser-qemu/uiflow_workbench/main_cores3.py#L6-L8)

The initial Core P4X attempt timed out waiting for `DOMContentLoaded` with direct DNS override and asset rehashing in progress. The successful retry used Chrome's normal host networking and waited for the device UI. Chrome reported a separate `favicon.ico` HTTP 404 at the hosting origin. The exported HTML header omits a favicon declaration. [Document head](https://github.com/m5agent/m5stack-esp-emulator/blob/80ddf62706976a8f944361e934e474062ac65422/platform/web/index.html#L3-L21)

Physical hardware, uploaded firmware, and tests against Device Service were outside this browser verification.
