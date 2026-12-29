# M5_Hardware #24 stock 同机全 NAK 后的 STM32 I2C 地址恢复与其他芯片地址持久性核对

- 日期：`2026-12-30`（CST）
- 结果：`REVIEW`（code-level verification：STM32 内置固件、官方驱动、Voice Pyramid 原理图、stock xiaozhi 源码；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`；stock `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`
- 环境：macOS 主机；只读公开源码与原理图；本地 Device Service 设备列表只读查询

## 结论

作者在同一入座单元上确认 factory stock 固件也显示 `CheckPyramidConnection()` 的错误界面，说明入座全 NAK 是当前板+底座的共同状态，不是作者固件总线配置独有。本轮回答作者提出的三个恢复问题，并指出 0xFF 地址移动并不足以解释当前五地址全 NAK。

1. **STM32 0xFF 地址可恢复，但只影响 STM32 一个地址。**
   - 地址字节存放在 STM32 内部 Flash 第 15 页 `0x08007800`，不是 ESP32 NVS；写入 `0xFF` 后立即改地址、写 Flash 并重配 I2C2，掉电不丢；读出擦除态 `0xFF` 时启动回落到默认 `0x1A`。
   - 若还能在总线上找到 STM32：只读扫描 `0x08–0x77`，用 `0xFE == 0x02`（版本）或 `0xFF`（当前地址）确认是 STM32 后，向该地址写两字节 `[0xFF, 0x1A]` 即可恢复；恢复后应验证 `0x1A` ACK 且 `0xFF` 读出 `0x1A`。不要向每个地址盲写 `0xFF`。
   - 若总线上找不到：通过底座 `J3 ISP` 5-pin SWD（`SYS_3V3/SWCLK/SWDIO/RST/GND`）用 ST-LINK 擦除第 15 页（擦除后为 `0xFF`，下次启动回到 `0x1A`）或重刷官方 STM32 镜像。没有按钮恢复序列，单纯断电不会清除该地址。
   - 官方驱动的 `setI2CAddress()` 存在，但正常初始化和 stock 流程都不调用它。
2. **其余四颗芯片没有地址持久化寄存器。** ES8311 由 CE 引脚选中 `0x18/0x19`（本板 CE=GND → `0x18`）；ES7210 由 AD1/AD0 选中（本板均接 GND → `0x40`）；AW87559 为 `0x5B`（板级电阻/器件固定）；Si5351A-B-GTR 为 `0x60`。这些都是硬件 strap/固定地址，不能像 STM32 那样由固件写入并跨掉电保存。
3. **当前五地址全 NAK 不能由 0xFF 地址移动解释。** 即使 STM32 被改到其他地址，ES8311/ES7210/AW87559/Si5351 仍应在固定地址 ACK；当前连四颗固定地址芯片也干净 NAK，方向应回到板+底座的共享 I2C 通路/连接或供电状态。Voice Pyramid 没有用户复位按键；STM32 的 NRST 只引到 J3 pin4，I2C 超时分支只重初始化 I2C2，`0xFD` 只复位 MCU 不清 Flash。
4. **下一步最值钱的硬件判别**：确认这次 stock 报错观察时 Atom USB-C 已断开（Pyramid 单电源），排除双供电混淆；然后断电重插 Atom、检查 J5 12-pin 板对板接触，量底座侧 3.3 V、USB_5V/AUDIO_VDD 与 SDA/SCL 通断/空闲电平，并用第二块 AtomS3R 或第二个 Pyramid 交叉隔离是哪一侧故障。

## 关键证据

- `m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`：
  - `code/Echo_Pyramid_APP/Core/Inc/main.h:125-152`：`I2C_ADDR_REG_DEFAULT=0x1A`、范围 `0x08–0x77`、`I2C_ADDR_REG_ADDR=0xFF`、`IAP_UPDATE_REG_ADDR=0xFD`。
  - `code/Echo_Pyramid_APP/Core/Inc/myflash.h:18-27`：Flash 页 15 起始 `0x08007800`，`I2C_ADDR` 位于页首字节。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:133-139`：启动读地址，擦除态 `0xFF` 回落 `0x1A` 并写回。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:222-232`：`0xFD=1` 只 `NVIC_SystemReset()`；`0xFF` 写地址后 `set_i2c_addr()` 并 `user_i2c_init()` 立即生效。
  - `code/Echo_Pyramid_APP/Core/Src/myflash.c:103-130`：`set_i2c_addr()` 擦写 `STM32G0xx_FLASH_PAGE15_STARTADDR`；`get_i2c_addr()` 读页首字节。
  - `code/Echo_Pyramid_APP/Core/Src/i2c.c:139,149`：`OwnAddress1 = i2c_addr_reg << 1` 并同步软件地址匹配。
  - `code/Echo_Pyramid_IAP/Core/Src/main.c:48-51`：应用从 `0x08001800` 开始，CRC 结束于 `0x080067FC`，第 15 页为应用之后的数据页。
- `m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`：
  - `src/STM32Ctrl.cpp:170-184`：`setI2CAddress()`/`getI2CAddress()` 写/读 `0xFF`；正常 `begin()`（`:13-18`）只写 `0xA0=1`。
  - `src/AW87559.h:20,34`：7-bit 地址 `0x5B`，寄存器表中无地址修改寄存器。
- Voice Pyramid 原理图（2025-07-28）与已发布原理图文本：
  - ES8311：`CE` 接 GND，地址 `0x18`（CE 高为 `0x19`）。
  - ES7210：`AD0/AD1` 接 GND，地址 `0x40`。
  - AW87559 标注 `0x5B`；Si5351A-B-GTR 标注 `0x60`。
  - `J3 ISP` 5-pin：pin1 `SYS_3V3`、pin2 `SWCLK`、pin3 `SWDIO`、pin4 `RST`、pin5 `GND`。
- stock xiaozhi `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:633-664,855-866`：失败路径显示未连接界面并每秒重扫；正常构造与驱动不写 STM32 `0xFF`。
- 本地 Device Service 只读查询：45 个 profile，含 `atoms3r`（esp32sim simulated/display），无 Voice Pyramid 底座或五颗 I2C 从机模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/stm32-address-recovery-evidence.md`：源码/原理图摘录
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid，无法恢复地址或测通断/供电）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Echo Pyramid 底座、STM32 与四颗音频/时钟 I2C 从机）。
- 入座全 NAK 的根因仍未定位；STM32 地址是否被改过、底座供电与 J5 接触状态需作者实测确认。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8199650372>
  （1 条，英文，仅回答本轮新增的 STM32 地址恢复、其他芯片地址持久性与底座复位问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）
