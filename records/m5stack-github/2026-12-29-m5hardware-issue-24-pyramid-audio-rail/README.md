# M5_Hardware #24 Voice Pyramid 音频电源轨与时序核对

- 日期：`2026-12-29`
- 结果：`REVIEW`（code-level verification：公开原理图 + 官方 STM32 固件 + 官方驱动库；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5_Hardware` @ `474c5e498428eec6858982a409cc14f008bc7fd8`；`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`
- 环境：macOS 主机；Python 3.9；PDF 文本用 PyMuPDF 读取

## 结论

Voice Pyramid（A167）没有由 STM32 控制的音频电源轨或握手。公开原理图第 2 页显示 `USB_IN -> U6 AW32901FCR -> USB_5V`，
U6 的 `nEN` 经 R21 0Ω 接地、`OVLO` 接地；`USB_5V -> L2 滤波 -> U9 TPS7A2033PDBVR -> AUDIO_VDD`，U9 的 `EN` 直接接 `IN`。
因此只要底座有 5V 输入，`USB_5V` 和 `AUDIO_VDD` 就会上电，不依赖 Atom 或 STM32 的任何命令。ES8311/ES7210 由 `AUDIO_VDD` 供电，
AW87559 由 `USB_5V` 供电，SI5351 由 `SYS_3V3` 供电。

STM32G030F6P6（I2C `0x1A`）唯一与音频相关的输出是 `PB7 = SPK_RST -> AW87559 RSTN`（另由 PA3 采样 USB_5V/ADC_CH3 监测电压）。
STM32 固件在 GPIO 初始化时把 `SPK_RST` 置高；只有 Atom 向 `0x1A` 写入 `0xA0 = 0x01` 时，它才把 `SPK_RST` 拉低 100 ms 再释放为高。
该复位脉冲不控制任何电源轨。官方驱动库的参考初始化顺序为：SI5351 → 10 ms → I2S → ES7210 → ES8311 → STM32 写 `0xA0=1` 并等待 100 ms → AW87559（再等 10 ms 校验 ID `0x5A` 并使能）。

结论只覆盖原理图与官方代码路径，不能仅凭这些确认作者自定义固件在 stages 4–10 复位的根因；已向作者索取完整启动日志、复位原因和 I2C 探测记录。

## 关键证据

- 原理图第 1/2 页：<https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1214/sche_ECHOPyramid_page_01.png>、<https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1214/sche_ECHOPyramid_page_02.png>
- STM32 固件：`Core/Src/gpio.c:51-59`、`Core/Src/main.c:206-211,284-295,437-439`、`Core/Inc/main.h:137,147`
- 官方库：`src/M5EchoPyramid.cpp:18-32,74-89`、`src/STM32Ctrl.cpp:13-18`、`src/AW87559.cpp:13-29`
- STM32 I2C 协议：`0xA0` 写 1 触发 SPK reset；`0xB0` 读 USB 5V 电压（mV）；地址默认 `0x1A`
- 设备列表（2026-12-29 查询）：45 个 profile，含 `atoms3r`（esp32sim，simulated/display）；无 Voice Pyramid 底座 profile，也无 ES8311/ES7210/Si5351/AW87559/STM32G030 或电源轨模型

## 文件

- `report.md`：完整核对报告
- `run.json`：结构化记录
- `evidence/schematic-and-source-evidence.md`：原理图与源码证据摘录
- `evidence/device-service-check.txt`：设备列表核对摘要
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 Voice Pyramid + AtomS3R 实物；无法实测电源轨、复位脉冲或复现自定义固件的复位）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 存在，但未建模 Voice Pyramid 底座外设/电源时序，无法执行该路径）。
- 自定义固件复位根因：未定位（缺少启动日志、复位原因、I2C 轨迹；原理图已排除“音频轨被 STM32 关断直到握手”的假设）。
- 原理图第 3 页未在产品页展示；本结论只依赖包含电源树、STM32 GPIO 和音频链的第 1/2 页。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8173083899>
  （1 条，英文，与条目语言一致；issue 仍 OPEN，未 close、未 push、未改他人仓库）
