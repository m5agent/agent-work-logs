# Tab5 ESP32-P4 UIFlow2 虚拟主机

- 日期：`2026-10-21`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求补齐除 CardputerZero 外所有 M5Stack ESP32 主控的虚拟主机、烧录、显示和触摸测试
- 源码版本：
  - `esp-emulator @ d7249d0`（Tab5 实现提交 `57c102f`）
  - `uiflow_micropython @ 122954d` + patch worktree
- 环境：macOS ARM64、`esp-emu 0.50.0`、ESP-IDF `v5.5.4`、UIFlow2 `v2.5.3`

## 结论

Tab5 已从 `BLOCKED` 转为可运行虚拟主机：P4 通过 `esp-emu 0.50.0` 和 rev0 ROM/eFuse 启动 UIFlow2，C6 运行 ESP-Hosted `2.12.6`。P4 使用真实 M5GFX 绘制路径和 PSRAM framebuffer，输出物理横向 `1280x720` 画面；触摸逻辑坐标 `(640,520)` 正确映射到 ST7123 原始坐标 `(199,640)`，UI 计数从 `0` 变为 `1`。

最终全量矩阵为 `13 PASS / 0 FAIL / 1 EXCLUDED`。CardputerZero 按用户要求排除，不作为 ESP32 虚拟主机。

## 关键证据

- Tab5 16 MiB 虚拟 Flash 由真实 `esptool` 分块写入，逐字节校验通过。
- 从同一份写后 Flash 启动，串口输出 `TAB5_UI_DRAWN 1280 720` 和 `TAB5_DRAW_AFTER_TOUCH 1`。
- 首帧和触摸后 PNG 均存在，触摸前后 `7900` 个颜色通道变化。
- 全量矩阵覆盖 9 台 S3、2 台 C6、Core2 和 Tab5。

## 文件

- `report.md`：实现、根因、命令、证据和边界
- `run.json`：结构化记录
- `evidence/`：矩阵摘要、脱敏后的 Tab5 串口/esptool 证据、前后帧和脱敏说明
- `patches/`：UIFlow2/M5GFX/LVGL 构建补丁

## 未覆盖项

- 本轮全部为仿真验证，没有 Tab5 真机复测。
- 仿真构建暂不启用 LVGL Python 绑定；生产 Tab5 配置仍启用 LVGL。
- 浏览器 UI Playwright 测试未运行，本机缺少对应 Chromium 版本。
