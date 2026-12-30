# M5GFX #486 Tab5 ST7121 polling-interval ghost contacts

- 日期：`2026-12-30`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：[m5stack/M5GFX#486](https://github.com/m5stack/M5GFX/issues/486)（作者 hir10jp-wq，英文）
- 源码版本：`m5stack/M5GFX` `0.2.30`（`b863d50dd3ca57b65c61a468001925fee70b3e05`）、`0.3.3`（`0ef95eeccf50cfc4bd477419a4617abc14f049f0`）、`develop`（`376520f80092234328d69692982a8bb42d29b811`）
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；FQBN `esp32:esp32:m5stack_tab5`；本机 Device Service 的 `tab5` profile（`esp32sim`，720x1280，模拟 ST7123 触摸）；无实机

## 结论

当前 M5GFX（`0.2.30`、`0.3.3`、`develop`）的 `Touch_ST7123::getTouchRaw()` 仍然每次发起三次独立 I2C 事务
（`0x0010` 读 1 字节、`0x0009` 读 1 字节、`0x0014` 读 `7 * max_touches` 字节），没有单次 74 字节读取，
也没有任何边缘、面积、强度或去抖过滤；`area` 映射到 `touch_point_t::size`，`intensity` 被丢弃。
`0.2.30` 到 `0.3.3` 在该驱动中只增加了 #419 的读取失败检查，读取结构和过滤行为未变。
作者报告的鬼点形状与 #418 记录的轨形帧一致（x=0/719、y 约 630-650、area 32、intensity 13-20）。

在虚拟 Tab5 上构建并运行了 M5GFX `0.2.30` 与 `0.3.3` 的最小探针：无输入时 4/8/11/16/20 ms 轮询各 4 s
均为 0 帧，注入中心/边缘点击和边缘长按均返回注入坐标与 area=20，无边缘跳变。但模拟器只在主机注入后
生成报告，没有空闲扫描/鬼点模型，且返回触摸固件版本 3（ST7123）而非 ST7121 FW 01，因此鬼点本身
**NOT RUN**；证据等级为 code-level verification + 部分 virtual-device check。

## 关键证据

- 构建与镜像：`0.2.30` merged 镜像 SHA256 `fce1ee11439d00e655126b0497707d20b0819dabfa2932dff841e1f13ffc7adf`；
  `0.3.3` merged 镜像 SHA256 `2a60eb895ea4056fce730129d4c92a6ea91e9f28bf5c1d1638cd3a4799140420`；
  均为 16 MiB。
- 驱动代码：`src/lgfx/v1/platforms/esp32p4/Touch_ST7123.inl` 第 109-157 行（`0.3.3` 与 `develop` 一致，
  该文件 SHA256 `be385c755542ebdf7ad38f8aac3a80ced9daca4d4c1ad47a1b92433ccbedde7a`）；
  `Panel_Device.inl` 的 `getTouch()` 只做旋转/仿射变换。
- 虚拟设备串口：`0.2.30` 与 `0.3.3` 全部 idle 窗口 `frames=0 points=0`；点击/长按逐样本日志见
  `evidence/serial-0.2.30.txt`、`evidence/serial-0.3.3.txt`。
- 模拟器限制：`tab5-st7123-gpio/src/lib.rs` 仅在 `start_contact()` 后置报告，固件版本寄存器 `0x0000` 返回 3。

## 文件

- `report.md`：完整报告、源码核对、运行过程与问题边界
- `run.json`：结构化记录
- `evidence/`：两版固件的串口日志与构建信息
- `code/`：可重建的 Tab5 探针 sketch 与 Device Service 运行脚本
- `patches/`：不适用（未修改上游代码）

## 未覆盖项

- 物理 Tab5（ST7121 面板、触摸 FW 01）硬件验证 `NOT RUN`。
- 空闲鬼点复现 `NOT RUN`：模拟器的 ST7123 模型没有空闲扫描/鬼点行为。
- 键盘程序的调度负载、`M5Unified 0.2.20` 调用栈 `NOT RUN`；探针直接使用 M5GFX。
- 作者正文中「轮询间隔表」与「small program getTouch() 7-25 ms 无触点」是否使用同一读取路径存在歧义，
  已在回复中请作者澄清。
