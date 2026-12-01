# CoreS3 monochrome display Unit originals

Virtual-device validation. Fork `37fc7b5f74a6d7f613f268c0b0a8129a8987ee74`, WASM SHA-256 `87c0a1195cd1a3215c147840041d18af8a8799d4648f7a840a1684dcb037d76f`, and CoreS3 UIFlow2 v2.5.3 composed firmware `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`. The browser source matches host candidate `2a1d30aa7e44ee2918053f03ea233db7b5cecd63`. The host change is staged for integration.

GLASS and GLASS2 drew GLASS and GLASS2 at 128×64. Mini OLED drew Mini at 72×40. OLED drew OLED at 64×128. All four official examples ran through the workbench. A separate guest bus probe confirmed the address before each run, the original constructors completed, and the I²C controller sent display data before the browser showed the accessory frame. Each detached session reported that the corresponding I²C address was absent. All eight Workers closed.

The fork gate passed 2080 workspace tests, both Clippy lanes, four sentinel cases, 15 CoreS3 examples and 11 ADV examples. Tab5 had 25 passes, one existing source defect, and two cases with no standalone sketch. The CoreS3 and ADV CC1101, LoRa1262 and LoRa868 pairs passed. The previous PWM and Port B positives and controls also passed. The native matrix suites ran in sequence on the same hash-verified binaries.

The pre-rebase development runs exposed a one-byte presence probe and an upside-down SSD panel. Their corrections are included in this result. Hosted Pages replay follows integration and publication.

[Exact originals, controller traffic counts, display and native binary hashes](evidence.summary.json)
