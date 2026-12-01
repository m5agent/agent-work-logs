# CoreS3 ImagePlus offline fallback

Virtual-device validation ran the unchanged ImagePlus original in stock UIFlow2 v2.5.3. The absent-file control on Pages repeatedly logged a missing fallback image. Importing the official default PNG through the guest LittleFS changed the display only in the expected 32×32 rectangle.

The browser candidate began with that same file absent. The original editor Run fetched the pinned 1,012-byte PNG over HTTPS, verified its SHA-256 and imported it into LittleFS. The original drew exactly the same guest frame as the independent explicit LittleFS import. All 1,024 pixels matched the source composited over white within 6 levels per RGB channel. The three sessions closed their Workers.

The original remote PNG retrieval is still a separate controlled-network path. This run exercises the offline fallback. The first candidate export rejected a runtime that included the four OLED profiles before the host had been rebased onto the OLED PR. The matching host and runtime export then passed.

The same Run path passed after rebasing onto the combined OLED and sensor source. The browser again fetched the exact PNG and reproduced the previous fallback frames. The host suite ran 2,606 tests with 11 skips. Four validators, Node browser contracts and scope checks passed.

[Exact source, runtime and framebuffer evidence](evidence.summary.json)
