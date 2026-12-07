# m5stack/esphome-yaml PR #130 LDO3 on_boot A/B 虚拟验证

- 日期：`2026-12-07`
- 结果：`PASS`（virtual-device 层；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7472167747>
- 源码版本：`m5stack/esphome-yaml @ 509fabb97c93cc8c4604d446758417a00c588bf8`（PR head）
- 环境：macOS 主机；ESPHome 2026.11.2（Python venv）；ESP-IDF 5.5.6；本机 Device Service
  `stickc-plus` esp32sim profile（ESP32-PICO-D4，135×240 ST7789v2，4 MiB Flash）

## 结论

作者在 `509fabb` 中按建议加入 `on_boot`（priority 899）`output.turn_on: lcd_power` 后，
LDO3 / `LCD_LOGIC_VCC` 的使能确实发生在 ST7789 初始化之前：同一份提交的虚拟设备启动串口
显示 `AXP192 PMU Init Success!` → `DLD03 millivolt 3000` → `Setup display took 395ms`，
首帧为 ESPHome 测试卡而非全黑。

对同一 YAML 只删除该 `on_boot` 块得到的对照构建（control）串口在 `setup() finished`
之后才写 LDO3，135×240 首帧为全黑。因此这不是"未测试路径"，而是可复现的时序缺陷，且
`509fabb` 的修复在虚拟设备层生效。

README 措辞与 PR 描述已按要求更正；`feat-axp` 迁移建议作者判为另库另分支的后续工作，
与本 PR 不冲突。物理 StickC Plus 的冷启动、亮度、按键/IR/LED 仍为 `NOT RUN`。

## 关键证据

- 构建或运行：`esphome config` → `Configuration is valid!`；`esphome compile` → success
  （ESPHome 2026.11.2 / ESP-IDF 5.5.6）。
- 产物或部署：factory 镜像 1,004,880 bytes，SHA256
  `e9d8d0f0a6a19819b5bf3bb6a4f524a6a9ad0ddeb41edbec3ef8bbe91dbece48`；Device Service
  `firmware_id` `70d1dbb691d093a4955c983ac326bdef13a43cf848a27e6c2e0d3ba07b676159`。
- 实机或服务执行：`stickc-plus` esp32sim 会话 `25746eb04d4f48bcb0af46f4926ff5bb`，
  `running`；对照会话 `b0e7976868c74ae08b5edb4f472e968b`。
- 日志、测量或协议：首帧 PNG SHA256 `d09af908…`（测试卡，1460 bytes）对对照
  `6137776e…`（全黑，174 bytes）；串口顺序见 `evidence/serial-summary.log` 与
  `evidence/control-serial-summary.log`。

## 文件

- `report.md`：完整报告（接口、时序、对照设计、限制）
- `run.json`：结构化记录
- `evidence/`：脱敏串口摘要、构建/校验日志、首帧 PNG、firmware/session 元数据
- `code/`：被测 YAML 与对照 YAML（仅 `on_boot` 差异）、`on-boot-diff.patch`

## 未覆盖项

- 物理 StickC Plus：冷启动 LDO3 实际时序、面板与背光亮度、按键 GPIO37/39、IR GPIO9、
  红色 LED GPIO10 — `NOT RUN`，本机无实机。
- 暖复位 / OTA 重启后的时序 — `NOT RUN`。
- Wi-Fi 未接入（示例 SSID 不在环境中），与本 PR 的显示供电路径无关。
- 归档的 `code/*.yaml` 把 PR 中的示例 API key / OTA 密码替换为 `!secret` 占位，其余与
  构建时输入一致；该替换不涉及 AXP192 或显示路径。
