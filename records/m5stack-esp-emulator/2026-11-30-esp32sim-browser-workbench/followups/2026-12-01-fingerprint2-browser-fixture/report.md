# CoreS3 Fingerprint2 Unit browser examples

## Virtual-device validation

On an exported local workbench, Chromium 158.0.8127.37 ran the three
official CoreS3 Fingerprint2 Python files from the UIFlow2 tree at
`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`. The source loader verifies the
files before sending them to the guest REPL. The UIFlow2 v2.5.3 CoreS3 image
SHA-256 was `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

The staged host is `051c26016b22aaa960dcfe885fcf984552e3ee3e`. The staged
fork branch `m5/fix-issue-browser-255-fingerprint2` is
`ed11596e76dddef519ee4b9a2a6d5eb857abaf50`. Its WebAssembly SHA-256 is
`d19939a7d0142cf7ac067f72e5f416a90c8fbc436f30456fdc24cd0423d6790d`.
This result covers a local candidate.

| Original | Guest action | Oracle |
| --- | --- | --- |
| Enroll, recognize and delete | Five present/release actions using synthetic sample A; recognize sample B, then A; delete slot 0 | LCD reports enrollment, rejection, recognition ID 0 and deletion; controller slot list ends empty |
| Upload image | Present sample A | Guest receives 65 data packets carrying a total of 8,320 sample bytes; LCD shows completion and 130 selected raster samples match |
| Upload and download template | Enroll A, use Upload, then Download | Both directions transfer 7,262 bytes; the image's LittleFS file is SHA-256 `23dfb530ed0e68d34202b8f35afc35d2745003d4dfdb8cc2686d66ccee93e91f`; host-model slots end at 0 and 66; LCD confirms storage |
| Detached control | Run the unchanged template original on the base CoreS3 profile | The guest prints its wait marker and remains at the initial screen |

The model sends responses at the configured UART2 rate on Port A
(GPIO2 TX, GPIO1 RX, 115200 baud). Guest packet parsing, the template writes
and the UI run in firmware. Sample A and sample B are generated test patterns.
All four Workers terminated. The fixture covers the serial protocol and
synthetic raster. Physical fingerprint sensing and matching are outside scope.

## Reproduction

Build the browser WebAssembly at the commit above with the source checkout
option of `platform/tools/bootstrap_browser_runtime.py` and export the
browser site at the matching host commit. In the CoreS3 programming
workbench, select each Fingerprint2 example, start the guest and load and run
the original. Use the guest touch controls and sample chooser as described
in the table. The [result summary](evidence.summary.json) includes the exact
source and framebuffer digests, touched positions, serial markers, controller
counters and raster comparison for each run.
