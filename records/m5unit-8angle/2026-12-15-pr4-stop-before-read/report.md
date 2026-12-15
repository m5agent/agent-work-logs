# 报告：M5Unit-8Angle PR #4 STOP-before-read 复核

## 1. 背景

`m5stack/M5Unit-8Angle` PR #4（作者 allen1279960730，OPEN，0 评论）修改
`src/M5_ANGLE8.cpp` 一行：`readBytes()` 中寄存器地址写入后的 `endTransmission(false)`
改为 `endTransmission(true)`，使总线序列从
`START+addrW+reg+Sr+addrR+data+STOP` 变为
`START+addrW+reg+STOP; START+addrR+data+STOP`。

PR 说明 `false` 会让后续 `requestFrom()` 变成 repeated START，使用 `true` 在地址写之后发 STOP。
条目为英文，外部用户提交，需复核后发一条英文回复。

## 2. 结论

改动正确，无阻塞问题：

1. arduino-esp32 3.3.13 的 `Wire::endTransmission(false)` 不发送任何总线字节，只置
   `nonStop=true`；随后 `requestFrom()` 调用 `i2cWriteReadNonStop()`，写地址与读数据合成一笔
   repeated-START 事务。`endTransmission(true)` 调用 `i2cWrite()` 发送寄存器写并带 STOP，
   随后 `requestFrom()` 调用 `i2cRead()` 发起独立读事务。
2. Unit-8Angle 内部固件（`m5stack/M5Unit-8Angle-Internal-FW @ 26957170`）通过 STM32F0 HAL
   listen 模式处理 I2C。写方向地址匹配时 `HAL_I2C_AddrCallback` 启动
   `HAL_I2C_Slave_Receive_IT`；寄存器字节在 STOP/listen-complete 回调里交给
   `i2c1_receive_callback()`，它按寄存器号调用 `i2c1_set_send_data()` 填 `tx_buffer`，
   下一次读事务才发送该缓冲。repeated START 没有 STOPF，HAL 仍为 `BUSY_RX`，地址事件走
   `I2C_ITAddrCplt` 的非 listen 分支只清 ADDR，不会调用 `HAL_I2C_AddrCallback` 准备读缓冲。
3. 仓库初始驱动 `8811e48` 原本使用 `endTransmission()`（即 `true`）；`54515d5`
   （2026-12-09）在错误处理重构时改成 `false`。本 PR 恢复原行为。

已发布一条英文回复：<https://github.com/m5stack/M5Unit-8Angle/pull/4#issuecomment-7732577569>
（发布后条目保持 OPEN，评论数 1；未 push、未关闭、未修改他人仓库）。

## 3. 环境与构建

- 主机：macOS，`gh` 只读。
- 工具链：`arduino-cli`，`esp32:esp32` 3.3.13，FQBN `esp32:esp32:m5stack_cores3`。
- 库版本：PR head `3b606e9` 与 base main `54515d5` 分别作为 `--libraries` 编译同一探针 sketch。
- 固件仓库：`m5stack/M5Unit-8Angle-Internal-FW @ 26957170dfe2cda158fdfaa33c99324ff3daabfe`。
- 虚拟设备：本机 Device Service，`cores3` + `esp32sim` runtime，附带 `8angle` Unit（PORT.A，
  yellow=SDA G2，white=SCL G1，7-bit 地址 0x43）；固件通过 merged flash 导入并烧录。

命令（路径以占位符表示）：

```bash
arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 \
  --libraries <M5Unit-8Angle checkout @ PR head or main> \
  --output-dir build angle8_probe
```

探针：`code/angle8_probe.ino`。调用 `angle8.begin(0x43, 2, 1)`（CoreS3 PORT.A 引脚），
然后读 firmware version、digital input、8 路 12-bit ADC、1 路 8-bit ADC，并写一次 LED。

## 4. 虚拟设备结果

夹具（创建 Unit 时固定）：

- `adc12-raw = [100, 800, 1000, 1500, 2000, 2500, 3000, 3500]`
- `adc8-raw = [10, 20, 30, 40, 50, 60, 70, 80]`
- `switch-pressed = true`

PR head 构建（merged bin SHA256 `3cad6e755e3d866fbe7700772651d1ea1ff17a0bb42c7d63a312ba92755d4b5e`）
串口输出：

```text
PROBE_BEGIN
PROBE_BEGIN_RET=1
PROBE_VERSION=0x01
PROBE_DIGITAL=0x01
PROBE_ADC12_0=100
PROBE_ADC12_1=800
PROBE_ADC12_2=1000
PROBE_ADC12_3=1500
PROBE_ADC12_4=2000
PROBE_ADC12_5=2500
PROBE_ADC12_6=3000
PROBE_ADC12_7=3500
PROBE_ADC8_0=10
PROBE_LED_RET=1
PROBE_DONE
```

base main 构建（merged bin SHA256 `1af2f019ac0db9c2b6dc140ba0eb47119005bbdeafb8423e23d956b77c9b7284`）
在同一模拟器得到完全相同的串口输出。原因：`8angle` 模型在抽象寄存器层实现读写，接受
combined write+read 与分笔事务两种形式，不建模 STM32 从机固件的 STOP/repeated-START 回调
差异。因此虚拟设备验证证明 PR 的 STOP 路径在该模型上功能正常，但不能单独区分两种总线序列
的实机影响；该差异由第 5 节的源码核对论证。

## 5. 代码级核对

### 5.1 arduino-esp32 3.3.13

`libraries/Wire/src/Wire.cpp`：

- `endTransmission(bool sendStop)`（`:445-476`）：`sendStop == true` 调用 `i2cWrite()`；
  `false` 只设 `nonStop = true`，不发总线。
- `requestFrom()`（`:512-539`）：`nonStop` 为真时校验地址一致后调用
  `i2cWriteReadNonStop()`；否则调用 `i2cRead()`。

### 5.2 Unit-8Angle 内部固件

`Core/i2c_ex/i2c_ex.c`：

- `HAL_I2C_AddrCallback()`（`:44-58`）：写方向进入 `HAL_I2C_Slave_Receive_IT()`；
  读方向进入 `HAL_I2C_Slave_Transmit_IT(tx_buffer, tx_len)`。
- `HAL_I2C_ListenCpltCallback()`（`:61-70`）：`tx_state != 1` 时调用
  `i2c1_receive_callback(rx_buffer, I2C_RECEIVE_BUFFER_LEN - XferSize)`。
- `HAL_I2C_ErrorCallback()`（`:88-94`）：重新使能 listen 并产生 NACK；STM32 HAL 在 STOP
  提前结束接收时经此回调再进入 listen-complete 路径。

`Core/Src/main.c`：

- `i2c1_receive_callback()`（`:128-177`）：按 `rx_data[0]` 寄存器号调用
  `i2c1_set_send_data()`，把 ADC/开关/版本/地址等值装入 `tx_buffer`。

STM32 HAL：

- `HAL_I2C_EnableListen_IT()`（`stm32f0xx_hal_i2c.c:4190-4206`）只在 `State == READY` 时置
  `LISTEN`。
- `I2C_ITAddrCplt()`（`:5232-5234`）只有在 listen 状态位成立时才调用 `HAL_I2C_AddrCallback`；
  否则只清 ADDR（`:5300-5310`）。写地址阶段 HAL 处于 `BUSY_RX`（`0x22`），所以 repeated
  START 的地址事件不会进入 `HAL_I2C_AddrCallback` 准备读缓冲。
- STOP 路径经 `I2C_ITSlaveCplt` → `I2C_ITError` → 固件 `HAL_I2C_ErrorCallback` 重新进入
  listen，再走 `I2C_ITListenCplt` 调用 `HAL_I2C_ListenCpltCallback`，从而在下一笔读之前
  执行 `i2c1_receive_callback()`。

历史对照：`8811e48` 的 `M5_ANGLE8::readBytes()` 使用 `_wire->endTransmission();`；
`54515d5` 改写为 `endTransmission(false)`；PR head `3b606e9` 恢复为显式
`endTransmission(true)`。

## 6. 边界与回滚

- 未验证：实机总线波形、repeated START 在真实固件上的具体失败模式、不同控制器型号/固件
  版本、LED 视觉输出、`setDeviceAddr()` 持久性、模拟器实时输入变化。
- 回滚方式：将 `src/M5_ANGLE8.cpp` 该行改回 `false`（不推荐，会恢复固件不匹配的
  repeated-START 序列）。PR 未修改其他文件。
