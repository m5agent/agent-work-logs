# Chain Captain UserDemo virtual-device validation

The board connects its Chain port to ESP32-S3 GPIO18 TX and GPIO17 RX at 115200 baud. UserDemo routes these pins through UART2. The simulator uses pin and baud routing and follows GPIO3 of M5PM1 and the M5IOE1 boost output for port power.

The first service run exposed an 8 MiB native CLI default. Passing the board's 16 MiB flash and 8 MiB PSRAM let the stock release reach its application. The next run failed its first M5PM1 read. Correcting the board I²C wiring to SDA GPIO3 and SCL GPIO2 let the demo initialize power, RTC, IMU, display, and audio.

The matching runtime and firmware hashes are in the receipt. In one disposable native Device Service session, open Chain IoT with A, go to the encoder with C, and open its detail with A. The encoder value began at 0. Send the native input `{"kind":"chain-input","accessory":"encoder","count":192,"delta":192,"button":0}`, then capture the detail again. The screen displays 192. The UART encoder read counter advanced from 15 to 20. The session ZIP was requested before stopping with `purge=0`.

Individual peripheral qualification, an independent Arduino example, analog behavior, IR, and browser guest execution remain unverified by this case. Rollback uses the preceding pinned native runtime and host source. Full execution identifiers, binaries, and raw sessions are omitted from the public record.
