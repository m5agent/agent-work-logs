# PaperDIY TRMNL FastEPD scan completion

Virtual-device validation of the same TRMNL 1.8.20-1 normalized Flash used isolated native Device Service sessions. The original run reached the M5PM1 at I2C address 0x6e and wrote EPD rail control. It latched 45,814 panel rows while recording zero complete scans, zero refreshes and a uniform frame. A separate formatted SD run did not change that result.

The existing PaperS3 FastEPD qualification and final-row deadlines excluded the PaperDIY board. Both boards use the ET047TC1 display. The runtime now shares that processing and combines its panel and PaperDIY PMIC deadlines. The same firmware latched 45,814 rows, completed 84 scans and three refreshes, and produced a nonuniform frame without a reset. Both compared sessions collected ZIP evidence before a retained stop. Six focused Rust tests passed. This result covers the panel data path and excludes physical optical behavior and application networking.

- [Runtime PR](https://github.com/m5agent/esp32sim/pull/7)
- [Device Service PR](https://github.com/m5agent/m5stack-esp-emulator/pull/370)
- [Firmware source at the reviewed version](https://github.com/dcarnicer/trmnl-paperdiy/tree/paperdiy-v1.8.20-1)

The native service cutover verified an empty active-session list and retained the previous launcher. The same TRMNL image then produced a nonuniform frame, 84 scans, three refreshes and zero resets. The evidence ZIP was collected before stop. The affected PENDING count was zero. [Deployment evidence](deployment.json)
