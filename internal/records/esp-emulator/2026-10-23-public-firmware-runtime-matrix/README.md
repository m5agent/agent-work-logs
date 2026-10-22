# 热门公开固件 Device Service 运行矩阵

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求在公开固件下载/静态分析后继续验证实际模拟器运行
- 源码版本：`m5agent/m5stack-esp-emulator @ 2048f085af8dca2c851978755676d153acb57c38`
- 环境：macOS Apple Silicon；Device Service `/api/v1`；QEMU 9.2.2；无真机

## 结论

五个实际启动样本的分层结果：

| 设备 | 固件 | 结果 | 依据 |
| --- | --- | --- | --- |
| Core2 | Bruce for Core2 1.16 | UI PASS | 320x240 Bruce/Predatory 启动画面 |
| CoreS3 | SecuriSuite 1.0.0 | UI PASS | 320x240 Firmware Launcher |
| StickS3 | Bruce 1.15 | PARTIAL | 启动并配置 app；LittleFS/分区失败，帧黑 |
| NanoC6 | Evil-NanoC6 v1.0 | FAIL boot | QIO/QIE loop + flash init assert |
| Arduino Nesso N1 | Nesso_base 1.1.0 | FAIL boot | flash init assert/reboot loop，帧黑 |
| Cardputer | Bruce for Cardputer & ADV 1.16 | NOT RUN | 静态分析已 PASS，未启动 |

因此公开固件已经不只做到“下载成功”：两款热门设备已经实际进入非黑
UI。C6 的两个失败集中在 QEMU flash 初始化，不是 WiFi/BLE 业务阶段。

## 关键证据

- Core2 Bruce frame SHA256：
  `87f58abdfea0e41266b17e97357c5cdd584551155b241fbb87dc768e9f1cdb5b`
- CoreS3 SecuriSuite frame SHA256：
  `136ca245835ab3e80664beb9623fe874256d3cda4583054904a8a5065f57adea`
- StickS3 Bruce：进入 `esp_littlefs` / SD 初始化，后续 app 帧仍为黑。
- NanoC6：`qio_mode: Failed to set QIE bit` 与
  `startup_funcs.c:95` 断言循环。
- Nesso N1：`startup_funcs.c:118` flash init 断言循环。

## 文件

- `report.md`：每个固件的启动过程、截图、serial 摘要和后续问题
- `run.json`：结构化运行矩阵
- `evidence/results.json`：session/firmware/frame/serial 摘要
- `evidence/serial-summary.log`：关键 serial marker
- `evidence/core2-bruce.png`
- `evidence/cores3-securisuite.png`

## 未覆盖项

- UI PASS 固件中的 WiFi/BLE 菜单功能：`NOT RUN`
- Bruce/SecuriSuite 的射频、连接、协议和并发：`NOT RUN`
- Cardputer Bruce 运行：`NOT RUN`
- C6 flash/QIO 修复：`NOT RUN`
- 真机：`NOT RUN`
