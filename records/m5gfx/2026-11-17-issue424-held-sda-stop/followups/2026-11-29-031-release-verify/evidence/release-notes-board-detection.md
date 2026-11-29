# M5GFX 0.3.1 release notes (fetched 2026-11-29 UTC; excerpt for #427 only)

## Board detection

  - After a reset in the middle of an I2C read, board detection could fail to free the internal bus and detect the wrong board or none (`getBoard()` returned `0x00` on ToughC5 and Arduino Nesso N1, and on ESP32-P4 a board was detected as one without a display). The device was still sending the rest of its byte: the clocking stopped as soon as SDA went high on a 1 bit, and the device pulled SDA low again for its next 0 bit, so the STOP did not take hold. The bus release now tries a STOP after every clock, for up to 10 clocks. Boots where SDA is not held are unchanged (by @GOB52, #427)

  - Core2 / Tough: after a reset (EN / RST button) while the screen was on, the screen could stay blank while the firmware ran, every second reset on some ILI9342E panels. The LCD reset during detection makes the panel reload its registers for up to 120 ms, and the init sequence sent meanwhile was lost. After an LCD reset of a panel that was displaying, the init sequence now waits until 122 ms after the reset release. Power-on and starts from Sleep In do not wait; a warm reset of a displaying panel takes about 90 ms longer (#440)

  - StopWatch V1.1 (CST9217 touch): the built-in Type-C USB data lines were disconnected after startup, because the power-on sequence drove M5IOE1 G1 high, which routes USB to the rear connector on V1.1. G1 is now set after the touch controller is identified: low (built-in Type-C) on V1.1, high (rear USB) as before on boards with CST820 (by @hlym123, #442)

  - StickS3: the power-on sequence cleared bit 2 of the M5PM1 GPIO function register (`0x16`), which is half of gpio1's function, instead of gpio2's two function bits (LCD power). A gpio1 function set by the application was changed on every start, and a gpio2 function left set before an ESP32 reset was kept (the M5PM1 keeps its registers across an ESP32 reset). It now clears gpio2's function bits (`0x30`). Needs the M5Unified with the same fix for gpio3 (#449)

## PaperDIY
