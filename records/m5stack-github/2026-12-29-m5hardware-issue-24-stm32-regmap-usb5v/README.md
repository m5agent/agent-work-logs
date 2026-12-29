# M5_Hardware #24 Voice Pyramid STM32 寄存器映射与 USB_5V 门控核对

- 日期：`2026-12-29`
- 结果：`REVIEW`（code-level verification：公开 STM32 固件 + V2 I2C 协议 + 官方驱动 + AWINIC 公开参数；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`；`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`
- 环境：macOS 主机；只读 clone 公开仓库；PyMuPDF 读取协议 PDF；本地 Device Service 设备列表只读查询

## 结论

本次只回答作者新增的两个问题：

1. **AW87559 使能前没有官方推荐的最低 `USB_5V` 阈值。** STM32 固件、V2 协议和官方驱动均未定义电压门限，官方驱动与 stock xiaozhi-esp32 都不读取 `0xB0`。
   `0xB0` 的用途是诊断而非门控：它由 STM32 主循环每 1000 ms 更新一次（每次连续 20 次 ADC 平均），
   STM32 复位后首个约 1 s 内读出为 0，转换失败时保留上一次值；因此既看不到 5V 瞬时跌落，也不能用来判断功放 inrush。
   另外，作者上一轮描述的现象是 codec（ES7210/ES8311）在探测时不 ACK，而此时按参考顺序尚未使能 AW87559 boost/PA，
   功放 inrush 不能解释探测失败。若实际担心播放时 5V 跌落，可先降低 AW87559 的默认 boost 目标（`0x03`，默认 9.5 V）
   或峰值电流限制（`0x05`，默认 3.5 A），官库提供 `setBoostVoltage()` / `setBoostIPeak()`，但默认初始化并未调用。
   器件本身公开供电范围为 2.8–5.5 V（AWINIC 产品页/数据手册）。

2. **STM32 `0x1A` 的完整 I2C 行为：** 触摸按键状态（`0x00–0x03` R）、两路 RGB 亮度（`0x10–0x11` R/W，0–100，默认 50）、
   两路 RGB 像素（`0x20–0x57`、`0x60–0x97` R/W，14 颗 × 4 字节 B/G/R/0）、SPK 复位（`0xA0` W 1，拉低 PB7 100 ms）、
   `USB_5V` 电压（`0xB0–0xB1` R，mV 小端）、亮度写 Flash（`0xF0` W 1/2）、IAP 重启（`0xFD` W 1）、
   固件版本（`0xFE` R，0x02）、I2C 地址（`0xFF` R/W，0x08–0x77，默认 0x1A，立即生效并写 Flash 持久保存）。
   没有可通过 I2C 读写的看门狗/状态/中断寄存器；IWDG 仅在内部主循环喂狗；I2C 总线异常时固件只重初始化 I2C2（不重启整机）；
   LED/触摸与音频无地址或寄存器冲突。V2 协议 PDF 把固件版本和 I2C 地址都标成 `0xF0`，与源码（`0xFE`/`0xFF`）不一致，属文档笔误。

结论为代码级核对；作者固件在底座上的实际根因仍未定位。

## 关键证据

- STM32 固件 `Core/Src/main.c:180-270,284-295,344-367,437-466`、`Core/Src/gpio.c:51-59`、`Core/Src/iwdg.c:28-44`、`Core/Inc/main.h:125-152`
- 协议 PDF：`protocol/M5Stack_Echo_Pyramid_I2C_Protocol_V2.pdf`
- 官方驱动：`src/STM32Ctrl.cpp:13-18,134-150`、`src/AW87559.cpp:13-29`、`src/AW87559.h`（默认 boost 9.5 V、峰值 3.5 A）
- stock xiaozhi-esp32：`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`（不读 `0xB0`）
- 设备列表（2026-12-29 查询）：45 个 profile，含 `atoms3r`（esp32sim，simulated/display）；无 Voice Pyramid 底座 profile 或音频外设/电源轨模型
- 器件公开参数：AW87559FCR Power Supply 2.8–5.5 V（AWINIC 产品页）

## 文件

- `report.md`：完整核对报告
- `run.json`：结构化记录
- `evidence/stm32-regmap-and-usb5v.md`：寄存器、时序与源码证据摘录

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 Voice Pyramid + AtomS3R 实物；未测量 `USB_5V` 跌落或 inrush 波形）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 存在，但未建模 Voice Pyramid 底座 STM32/AW87559/ES8311/ES7210/Si5351 与电源轨）。
- 作者固件复位根因：未定位；等待作者 seated checkpoint 日志与修订后测试结果。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8188286740>
  （1 条，英文；仅回答本轮新增的电压门控与 STM32 寄存器问题；issue 仍 OPEN，未 close、未 push 外部仓库）
