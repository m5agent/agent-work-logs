# CoreS3 OLED and sensor workbench fixtures on Pages

Browser-WASM virtual-device validation replayed 11 unchanged UIFlow2 Python originals through the public workbench. All 9 detached controls produced their expected outcome. Every worker closed. [Verified Pages release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-59804044)

Host 5980404495e86d6a4b1d2786cc31542f701e8ff2, fork d9b9e92bfc924aa2ac10ea540f516a3893fa96c8, WASM 25f6ff561be80e494aa8c245fa38d28207708a99e75c89215577b4d3b0e7ce8e and CoreS3 UIFlow2 v2.5.3 Flash b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49. The same manifest a84fbfc3ade84cafa4c51ea98350e305c81db19d8181ec0d7966d7d6f6725de3 matched before and after the guest runs.

GLASS, GLASS2, Mini OLED and OLED drew on their modeled Port A controllers. Their fresh detached sessions reported missing I²C devices. The per-case data retains the exact source digests, I²C data counts, panel frames and cleanup.

The Watering and Grove2Grove guests showed both model ADC levels. The Watering GPIO changed low, high and low. Catch emitted 50 Hz LEDC pulses. Thermal kept the same warm-pixel count as the center moved. The NFC example retrieved the data it wrote after tag re-presentation and issued no writes during removal. Two onboard sensor examples accepted valid light or motion amplitudes, rejected invalid samples and changed their guest frames.

Physical hardware measurements were NOT RUN. [Guest and controller receipts](evidence.summary.json)
