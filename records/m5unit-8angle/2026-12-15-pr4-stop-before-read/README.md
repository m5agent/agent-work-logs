# M5Unit-8Angle #4: send STOP after register address before read

- 日期：`2026-12-15`
- 结果：`PASS`（virtual-device validation + code-level verification；本机物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5Unit-8Angle/pull/4>（作者 allen1279960730，OPEN，无既有评论）
- 源码版本：PR head `3b606e92b143cede2893c36b15b7ea2962548abf`，base `main @ 54515d5cff26fb1ec6b2bbaab8311883a3a53238`；单文件 1 行改动
- 环境：arduino-cli + `esp32:esp32` 3.3.13（FQBN `esp32:esp32:m5stack_cores3`）；本机 Device Service 的 `cores3` + `esp32sim` runtime 与 `8angle` Unit 模型（PORT.A，0x43）

## 结论

未发现阻塞性缺陷。该 PR 把 `M5_ANGLE8::readBytes()` 的 `endTransmission(false)` 恢复为
`endTransmission(true)`，即寄存器地址写入后发出 STOP，再单独发起读事务；这与原始驱动
`8811e48` 的 `endTransmission()` 一致，也与 Unit-8Angle 内部固件的 I2C 从机状态机匹配。
`54515d5` 把该行改成 `false` 后，arduino-esp32 会把它变成一次 combined write+read
（repeated START），不会进入固件依赖的 STOP/listen-complete 路径来准备 `tx_buffer`。

## 关键证据

- 代码级：`Wire::endTransmission(false)` 只置 `nonStop=true`，随后 `requestFrom()` 走
  `i2cWriteReadNonStop()`（`Wire.cpp:445-476`、`:512-539`）；`true` 则先发真正的
  `i2cWrite()`（含 STOP），再单独 `i2cRead()`。
- 固件级：`M5Unit-8Angle-Internal-FW @ 26957170` 在 `HAL_I2C_AddrCallback` 收到写方向后进入
  `HAL_I2C_Slave_Receive_IT`；寄存器字节只在 STOP 触发的
  `HAL_I2C_ListenCpltCallback` / `HAL_I2C_SlaveRxCpltCallback` 中交给
  `i2c1_receive_callback`（`Core/i2c_ex/i2c_ex.c:44-94`、`Core/Src/main.c:128-177`），
  由它调用 `i2c1_set_send_data()` 准备下一笔读的 `tx_buffer`。repeated START 时 HAL 仍处于
  `BUSY_RX`，地址事件只清 ADDR（`stm32f0xx_hal_i2c.c:5232-5234`、`:5300-5310`），不会走上述回调。
- 虚拟设备：CoreS3 + Unit 8Angle 模型（PORT.A，0x43，夹具 ADC12、ADC8、开关）上，PR head
  构建烧录后 `begin()` 返回 1，`getVersion()=0x01`，`getDigitalInput()=0x01`，ADC12 ch0..7
  读回 `100/800/1000/1500/2000/2500/3000/3500`，ADC8 ch0 读回 `10`，LED 写入返回 1。
- 对照限制：当前 main（`54515d5`，repeated START）在同一模拟器里得到相同串口输出，说明
  `8angle` 模型不区分 STOP 与 repeated START，也未建模 STM32 从机 HAL 回调；虚拟设备只证明
  STOP 路径在新固件下可正常走通，两者差异由上述固件源码核对支撑。
- 已发布回复（唯一一条，英文）：<https://github.com/m5stack/M5Unit-8Angle/pull/4#issuecomment-7732577569>；
  发布后条目保持 OPEN，评论数 1，未 push、未改他人仓库。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：PR 元数据与 diff、Wire/固件源码摘录、两个构建的串口输出、回复正文
- `code/`：最小 Arduino 探针 sketch

## 未覆盖项

- 本机无 Unit-8Angle 实机，`hardware validation` `NOT RUN`；未做总线波形或电气测量，也未在
  实机上确认 repeated START 的具体失败现象（NACK/旧值/超时）。
- 虚拟设备夹具在会话创建时固定，未覆盖实时电位器/开关变化、`setDeviceAddr()` 持久性和 LED
  视觉输出（本次 PR 未改动这些路径，探针仅检查寄存器读值与 LED 写返回值）。
- 仅在 `esp32:esp32` 3.3.13 上构建验证，未覆盖其他 Arduino-ESP32 版本。
