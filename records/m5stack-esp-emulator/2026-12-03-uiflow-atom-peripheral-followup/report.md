# Atom peripheral findings

The same AtomS3 guest wrote RGB (51, 34, 17) using driver.neopixel on GPIO35.
The baseline had no board LED node; the candidate reported the exact RGB
values and one decoded RMT update. The schematic identifies U3 as a WS2812.
AtomS3 and AtomS3R returned zero registered M5.Led instances. AtomS3R's LP5562
read back the three written PWM register values over its existing I²C model.

At 1 kHz, the active duty read 0 immediately after a write and 32768 after
the timer advanced. The updated matrix passed with its existing 300 ms dwell
placed before the readback assertion. The S3 divider is 18 bits including
eight fractional bits. At the nominal 17.5 MHz RC_FAST clock and 14-bit
resolution, the minimum is approximately 1.043 Hz. The tested UIFlow path
uses APB, with a higher minimum.

The M12 OV3660 initialized in JPEG mode and returned no frame without a JPEG
source. With a 320×240 baseline JPEG fixture, the guest captured 1,828 bytes
whose SHA-256 matched the fixture. JPEG initialization was rejected by the
GC0308 on CAM and StackChan. Those sensors support raw capture.

CAM and M12 accepted the same 600 ms GPIO41 input. The guest observed the
pin transitions while M5.BtnA stayed idle on board ID 144. This distinguishes
GPIO delivery from firmware button registration.

An instrumented virtual-device rerun observed guest reads of masked and raw
NACK bit 10 after a read to absent address 0x50. The guest still surfaced
OSError(259), the ESP-IDF invalid-state value. The UIFlow driver only maps
ESP_FAIL and ESP_ERR_TIMEOUT to POSIX I²C errors and passes other codes
through. See the diagnostic [patch](patches/trace-i2c-nack.patch), applied to
runtime source 85c52b53114194bf5dd4c661bd8ac2b4b2eda7ac. The patch adds
logging only and was excluded from the release.
