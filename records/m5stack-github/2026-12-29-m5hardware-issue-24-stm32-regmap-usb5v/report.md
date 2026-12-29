# M5_Hardware #24 Voice Pyramid STM32 寄存器映射与 USB_5V 门控核对报告

## 背景

- 来源：https://github.com/m5stack/M5_Hardware/issues/24（作者 Yalaha-Technical，英文）
- 上一轮已确认：Voice Pyramid 音频轨无 STM32 电源门控，仅在 `0xA0 = 0x01` 时由 STM32 产生 100 ms 的 AW87559 复位脉冲。
- 本轮新问题：
  1. STM32 `0xB0` 暴露的 `USB_5V`（mV）是否有推荐最低电压，用于使能 AW87559 boost/PA 前做电压门控？
  2. STM32 在 I2C 地址 `0x1A` 上还做了什么，是否有看门狗、状态寄存器、LED/触摸冲突？
- 作者自述：Seated 失败时 ES7210/ES8311 不 ACK，固件回退到基础能力；无 panic/brownout，复位 silent；准备加入 `0xA0=0x01` 与 100 ms 复位及重试。

## 结论

- 状态：`REVIEW`（code-level verification；实机与虚拟设备 `NOT RUN`）
- 关键判断：
  1. **无官方最低 `USB_5V` 门限。** STM32 固件、V2 协议、官方驱动和 stock xiaozhi-esp32 均未定义门限，也都不读取 `0xB0` 来决定初始化。
  2. **`0xB0` 不适合做门控或 inrush 监测。** `main.c:458-461` 每 1000 ms 调一次 `user_adc_update_usb_5v()`；`main.c:344-367` 每次对 VREFINT 和 ADC_CH3 各做 20 次采样求平均，成功后写入 `usb_5v_reg = temp * 2`（10K/10K 分压）；`usb_5v_reg` 初始值为 0，因此 STM32 启动后约 1 s 内读取为 0；采样失败时保留上一次有效值。它反映秒级平均值，无法观测 boost/PA 开启瞬间的跌落。
  3. **作者的 seated 失败发生在 codec 探测阶段。** 按其描述 ES7210/ES8311 NAK、回退基础能力；按官方初始化顺序，AW87559 boost/PA 在 codec 初始化之后才使能，因此功放 inrush 不是该 NAK 的原因。
  4. **AW87559 公开供电范围 2.8–5.5 V**（AWINIC 产品页/数据手册）。若担心播放时 5V 余量，可通过 `0x03`（默认 9.5 V）降低 boost 目标、`0x05`（默认 3.5 A）降低峰值电流限制；官方库提供了 `setBoostVoltage()` / `setBoostIPeak()`，但默认 `begin()` 未设置，沿用芯片默认值。
  5. **`0x1A` 完整寄存器映射（FW V2 / 0x02）：**
     - `0x00–0x03` R：4 路触摸按键状态（0 释放 / 1 按下）；单字节读返回从该偏移起的剩余按键字节。
     - `0x10–0x11` R/W：通道 1/2 RGB 亮度 0–100，默认 50。
     - `0x20–0x57` R/W：通道 1 RGB，14 颗灯 × 4 字节（B,G,R,0）。
     - `0x60–0x97` R/W：通道 2 RGB，同样 14 颗 × 4 字节。
     - `0xA0` W：仅双字节写 `0x01` 生效，拉低 PB7 `SPK_RST` 100 ms 后拉高并清零请求。
     - `0xB0–0xB1` R：`USB_5V` 电压，mV，小端 `(H<<8)|L`。
     - `0xF0` W：1 保存通道 1 亮度到 Flash，2 保存通道 2；Flash 擦写约 20 ms，固件对相同值不重复写。
     - `0xFD` W：写 1 触发 `NVIC_SystemReset()`（IAP 更新路径）。
     - `0xFE` R：固件版本（当前 `0x02`）。
     - `0xFF` R/W：I2C 地址 `0x08–0x77`，默认 `0x1A`；写入立即切换地址并持久化到 Flash。
     - Watchdog：仅为内部独立看门狗 IWDG（预分频 16，重载 4095，主循环喂狗），无 I2C 寄存器可读写。
     - 总线异常：`i2c_stop_timeout_counter > 50` 时仅 DeInit/重新初始化 I2C2 并 `HAL_Delay(500)`，不重启整机。
     - 无中断/状态/错误寄存器，无其他 LED 或触摸控制冲突；LED 数据经 `0x10/0x11/0x20–0x97` 读写，触摸状态经 `0x00–0x03` 读取。
     - 文档勘误：V2 协议 PDF 将 Firmware Version 和 I2C Address 都标为 `0xF0`，与源码的 `0xFE` / `0xFF` 不符。
- 改动范围：只读核对；未修改任何仓库，未关闭 issue，未 push 外部仓库代码。

## 证据

- `m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`
  - `code/Echo_Pyramid_APP/Core/Inc/main.h:125-152`：寄存器地址与常量。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:155-270`：写寄存器与单字节读寄存器逻辑。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:284-295,437-439`：SPK 复位状态机。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:344-367,458-461`：USB_5V ADC 采集与 1000 ms 更新。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:448-455`：I2C 超时恢复。
  - `code/Echo_Pyramid_APP/Core/Src/main.c:466`：IWDG 喂狗。
  - `code/Echo_Pyramid_APP/Core/Src/gpio.c:51-59`：SPK_RST 上电默认高。
  - `code/Echo_Pyramid_APP/Core/Src/iwdg.c:28-44`：IWDG 配置。
  - `protocol/M5Stack_Echo_Pyramid_I2C_Protocol_V2.pdf`：寄存器表与说明。
- `m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`
  - `src/STM32Ctrl.cpp:13-18,134-150`：`begin()` 复位 SPK 并等 100 ms；`getUSB5V()` 存在但初始化流程未调用。
  - `src/AW87559.cpp:13-29`：ID 校验后使能 SW/Boost/PA 并设 16.5 dB；未设置 boost 电压与峰值电流，沿用默认 9.5 V / 3.5 A。
  - `src/AW87559.h:229-290`：boost 6.5–9.5 V（默认 9.5 V），峰值电流 2.0–4.5 A（默认 3.5 A）。
- `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`
  - `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`：探测重试 20×250 ms，初始化 SI5351 → STM32 复位 → AW87559；不读取 `0xB0`。
- 器件公开参数：AW87559FCR Power Supply 2.8–5.5 V（AWINIC 产品页 https://www.awinic.com/ko/productDetail/AW87559FCR ）。

## 执行

- 环境：macOS 主机；公开仓库只读 clone 到临时目录；PyMuPDF 提取协议 PDF；`curl` 只读查询本地 Device Service `/api/v1/devices`。
- 动作：
  - `gh issue view 24 --repo m5stack/M5_Hardware --comments` 读取完整正文与评论，确认最新评论为 Yalaha-Technical 且 m5agent 未回复该条。
  - 固定 commit 检出官方 STM32 固件与官方驱动库，逐行核对寄存器处理、ADC 更新、IWDG、I2C 恢复路径与 AW87559 默认值。
  - 检查 stock xiaozhi-esp32 对应板卡代码是否使用 `0xB0`。
  - 查询本地 Device Service 设备列表确认 profile 覆盖情况。
- 结果：完成 code-level verification；未进行实机或虚拟设备运行验证。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `NOT RUN` | 本任务不涉及构建 |
| flash | `NOT RUN` | 无实机 |
| transport | `NOT RUN` | 未运行 I2C；仅核对源码与协议 |
| device_response | `NOT RUN` | 无实机/虚拟底座 |
| data_behavior | `NOT RUN` | 无实机/虚拟底座 |
| visual_or_physical | `NOT RUN` | 未测电压跌落或声学输出 |
| review | `PASS` | STM32 源码、协议 PDF、官方驱动、stock 固件交叉核对一致 |

## 验证边界

- 实机验证 `NOT RUN`：本机无 Voice Pyramid + AtomS3R 实物，无法测量 `USB_5V` 或复现 seated 失败。
- 虚拟设备验证 `NOT RUN`：Device Service 当前 45 个 profile 含 `atoms3r`（simulated/display），但无 Voice Pyramid 底座 profile，也未建模 STM32G030、AW87559、ES8311、ES7210、Si5351 或音频电源轨。
- 作者固件根因未定位：缺少 seated checkpoint 日志、复位原因与 I2C 轨迹。
- 未取得 AW87559 数据手册全文；供电范围取自 AWINIC 公开产品页参数，未引用未授权全文。

## 风险与回滚

- 未执行烧录、写操作或外部仓库修改；无回滚事项。
- 回复保持 issue OPEN，仅发布一条英文评论。
