# 多主控 M5Stack 模拟设备平台

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求为 StickS3、CoreS3、StopWatch、Cardputer-ADV、CardputerZero、PaperMono、Core2、PaperColor、NanoC6、StackChan、Tab5、AtomS3R、Arduino Nesso N1、StamPLC 建立可分类迁移的模拟设备，并优先服务 UIFlow2 测试与人工 UI 预览
- 工程提交：`5a7c30098decab0333be064934d2367eddf97dfc`
- 运行环境：macOS Apple Silicon、Playwright headless Chromium、`esp-emulator 0.49.0` WASM、Python 3

## 结论

已建立统一设备平台，按芯片架构保存 14 个唯一设备（NanoC6 在需求中重复一次，已合并）：

- `reference-ready`：StopWatch，真实固件启动、显示帧回传、A/B 输入和 `window.m5emu` 自动化接口通过；
- `boot-capable`：11 个 S3/C6/P4 型号可加载固件并查看串口，板级 framebuffer/外设适配待实现；
- `backend-required`：Core2 为经典 ESP32 LX6，CardputerZero 为 ARM64 Linux，当前 esp-emulator 不能直接执行。

已完成分类目录、设备档案、统一外壳渲染、UIFlow2 固件抓取、设备中心 API、自动化接口、可移植 ZIP 导出和测试。

## 关键证据

- 14 个设备页面全部浏览器加载成功，`pageerror=0`
- StopWatch 参考运行时：真实 firmware SHA `6dd22d54…defb2a`，出帧并暴露自动化接口
- NanoC6：官方 UIFlow2 v2.5.3 在 ESP32-C6 WASM 中进入 ROM/bootloader
- Tab5：官方 UIFlow2 v2.5.3 在 P4 bootloader 触发 `Load access fault`
- 5 个设备目录单测全部通过
- 全量导出 ZIP 校验通过
- 截图：`evidence/device-gallery.png`、`evidence/sticks3-profile.png`、`evidence/tab5-profile.png`

## 文件

- `report.md`：架构、设备状态、验证和边界
- `run.json`：结构化记录
- `evidence/`：设备加载、启动、panic、截图和导出校验

## 未覆盖项

- 11 个 `boot-capable` 设备尚未接入真实板级 framebuffer 回传。
- 未完成各板 `M5EMU_PORT` 条件编译固件。
- Core2 与 CardputerZero 尚无 CPU/系统级后端。
- 未执行 UIFlow2 UI 在除 StopWatch UserDemo 外的视觉一致性验证。
- 未做真机重验、音频、电源、总线时序和长期稳定性测试。
