# StickS3 社区固件显示链路与面板识别

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户反馈 CYBER CLOCK v1.1.2 在 StickS3 模拟器中只显示固件一角
- 源码版本：`m5stack-esp-emulator @ d79487cf19191c42a06294be06cc2acdf146144f`
- 环境：`qemu-esp32s3` StickS3 模拟器、Device Service、QEMU WiFi 用户网络；不涉及真实硬件

## 结论

“只显示一角”是模拟面板身份错误，不是社区固件绘制错误。`m5sticks3`
继承了通用面板默认的 ST7735 ID `0x7683`，M5GFX 的 LGA56 自动探测因此先命中
AtomS3R 分支，把应用装进 128×128 ST7735 坐标；CYBER CLOCK 实际使用
240×135 横屏。将 StickS3 面板 ID 改为 ST7789 系列 `0x81` 后，完整界面恢复，
按键注入也能触发 `Connecting...`。Wi-Fi 关联通过，但 NTP 仍失败，因此总体
记录为 `PARTIAL`，且不能作为真实硬件验证。

## 关键证据

- 修复前 SPI 初始化序列使用 `B1/B2/B3/B4` ST7735S 命令，首帧窗口为 128×128。
- 修复后 SPI 初始化序列切换为 `B7/BB/C0/C2` ST7789 命令，完整 240×135 UI 可见。
- B 键注入后依次观察到 `Connecting...`、`WiFi connected!` 和 `NTP failed`。
- UIFlow2 StickS3 定向回归 `sticks3-peripherals` 通过，平台测试共 146 项通过。

## 文件

- `report.md`：根因、修复、验证和边界
- `run.json`：结构化记录
- `evidence/`：修复前后截图、界面和网络阶段的 summary
- `patches/0021-sticks3-st7789-panel-id.patch`：最小 QEMU 修复

## 未覆盖项

- 未在真实 StickS3 上验证；本轮结论仅适用于模拟器。
- QEMU 用户网络完成了 Wi-Fi 关联，但未完成可证明的 NTP 公网请求/响应。
- 未对 CYBER CLOCK 全部动画、麦克风和省电路径做长时间压测。
