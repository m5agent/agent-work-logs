Thanks for the fix — this is the right change, and I found no blocking issues.

**Evidence level:** virtual-device validation (CoreS3 + Unit 8Angle model in the local esp32sim
Device Service) plus code-level verification of arduino-esp32 3.3.13 and the Unit 8Angle
firmware source. Physical hardware validation: **NOT RUN**.

Why the change is correct:
- In arduino-esp32 3.3.13, `Wire::endTransmission(false)` does not transmit anything; it only
  sets `nonStop=true`, and the following `requestFrom()` calls `i2cWriteReadNonStop()`
  (repeated START). With `endTransmission(true)`, the register write is sent with STOP, and
  `requestFrom()` then issues a separate `i2cRead()` (`Wire.cpp:445-476`, `512-539`).
- The public Unit firmware (`m5stack/M5Unit-8Angle-Internal-FW @ 26957170`) prepares the read
  response only in the STOP/listen-complete path: `HAL_I2C_ListenCpltCallback` ->
  `i2c1_receive_callback()` -> `i2c1_set_send_data()` (`Core/i2c_ex/i2c_ex.c:61-70`,
  `Core/Src/main.c:128-177`). On a repeated START there is no STOPF, the HAL stays in
  `BUSY_RX`, and the address event only clears ADDR instead of calling the address callback
  (`stm32f0xx_hal_i2c.c:5232-5234`, `5300-5310`), so `tx_buffer` is not prepared before the read.
- The original driver at `8811e48` also used `endTransmission()` (STOP); `54515d5` changed it
  to `false`. Your change at `src/M5_ANGLE8.cpp:48` restores the original sequence.

Virtual-device verification:
- Built a minimal sketch against PR head `3b606e9` (arduino-cli, `esp32:esp32:m5stack_cores3`),
  flashed the merged image to `cores3` with `8angle` attached on PORT.A at 0x43, fixtures
  `adc12-raw=[100,800,1000,1500,2000,2500,3000,3500]`, `adc8-raw=[10,20,30,40,50,60,70,80]`,
  `switch-pressed=true`.
- Serial output: begin=1, version=0x01, digital=0x01, ADC12 ch0..7 =
  100/800/1000/1500/2000/2500/3000/3500, ADC8 ch0=10, LED write returns 1.
- I also built current main (`54515d5`, repeated START) and got identical output, because the
  `8angle` emulator model accepts both transaction forms and does not model the STM32 slave
  firmware callbacks. The emulator confirms the STOP path works; the transaction difference is
  established by the firmware source analysis above.

Not covered:
- Physical Unit-8Angle on real hardware: NOT RUN (no bus capture / electrical check).
- Emulator Unit fixtures are fixed at session creation; live potentiometer/switch changes,
  LED visual output, and `setDeviceAddr()` persistence were not exercised (not touched by this PR).
- Full details: <public work-log permalink>
