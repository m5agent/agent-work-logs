# Tab5 stock launcher and touch in browser esp32sim

Virtual-device validation exercised the browser default by selecting Tab5 with no engine override and uploading the stock image and pinned C6 ZIP. Both the source-built d426316d export and the live 95c38ee4 export passed in Chrome 158.0.8127.37. The browser loaded the P4 rev 0 machine and rendered a 720 × 1280 stock launcher. Both P4 bootloaders declare minimum silicon revision 0 at offset 0x200f.

| Stock image | Input SHA-256 | Touch at (83,755) | Workers before/after Stop |
| --- | --- | --- | --- |
| UIFlow2 v2.5.3 | `787d5e3c282bc3d200be941a48d7b7ff24acdbe0d9e682a2cfc14796b392feec` | PASS, ADC indicator red 74 → 255 | 1 → 0 |
| UIFlow2 v2.5.4 | `94b6b43c02a95cfac1e7c70a6166ad669f308d0d16389c272de5ca7c2d45ef37` | PASS, ADC indicator red 74 → 255 | 1 → 0 |

Both guests carried ESP-Hosted 2.0.13, printed the C6 initialization and replied `0x216` to host RPC `0x116`. The test verified the archive and four firmware segments, then compared the C6 flash and C6 ROM SHA-256 against the bytes actually sent to the Worker. A one-byte corrupt archive control was rejected before Worker creation. The targeted aggregate verified two source-bound receipts, both PASS. [Runtime, ROM, firmware, input, framebuffer and gate details](summary.json)

Reproduce from source commit `0c9e7c376c998c3d53abd27230a3823bb8c89bb2` by running the board guest test against a locally served export or Pages with `M5_BROWSER_USE_DEFAULT=1` and arguments `tab5 tab5-v254`. With no path overrides the script retrieves and verifies the exact images and C6 ZIP. The same gate evidence is required in subsequent production runs.

The corrected rev 3 ESP-IDF station fixture separately passed C6 transport in Chrome and native interpreter. Stock rev 3 launcher/touch remains NOT RUN. No distinct rev 3 GT911 stock image was identified in the Tab5 firmware listing. M5Stack also documents later Tab5 display and touch controller revisions, which have separate hardware contracts. [Fork regression and baseline](../2026-11-30-tab5-fork-regression/report.md) [Tab5 product revision history](https://docs.m5stack.com/en/core/Tab5)
