# StickS3 刷入 UIFlow2 v2.5.3 并预置 Wi-Fi 配置

- 日期：`2026-09-21`
- 结果：`PARTIAL`（镜像来源、离线改配、烧录与回读 PASS；联网行为未取得直接证据）
- 工作类型：`hardware_test`
- 问题来源：用户要求给 StickS3 测试节点刷 UIFlow2 固件，并写入实验室 Wi-Fi 配置
- 源码版本：`m5stack/uiflow-micropython @ tag 2.5.3`（2026-09-11 发布）
- 环境：Apple Silicon macOS 工作站 + 内部设备控制面（P4 治具，标识已脱敏）；DUT 为 M5Stack StickS3
- 相关任务：`task-07bde1788ea04c7d`（烧录）、`task-51ac60ccb4bb45c5`（复位取 boot）、`task-09699492516941b8`（回读校验）

## 结论

1. UIFlow2.0 StickS3 当前公开版本为 **v2.5.3**（2026-09-11）。M5Burner 目录（官方条目）与
   GitHub `uiflow-micropython` release `2.5.3` 各提供一份合并镜像；两者版本、构建日期相同，
   但**不是同一份字节**（构建源不同，见 `evidence/source-firmware-verification.txt`）。
2. 本次烧录用的是 M5Burner 目录那一份，并**只改动 nvs 分区 38 字节**，写入
   `ssid0/pswd0` 与 `boot_option=1`。改动后逐条复核了 NVS 条目 CRC 与页头 CRC，全部通过
   （`code/patch_nvs.py` 可复现）。
3. 烧录在内部治具上完成：P4 回报的 `sha256` 与本地改配镜像一致，`address=0`，`rebooted=true`，
   `flash_ms=834825`（约 13.9 min，实测约 10 KB/s，属该治具的串口速率水平）。
4. 三点回读校验（`0x0` bootloader、`0x10000` app、`0x9000` nvs 前 512 字节）与本地镜像**逐字节一致**，
   即设备 flash 中确实是我们改配后的镜像，包含写入的 Wi-Fi 配置。
5. 复位后 DUT 在 uptime ≈2.0 s 打出应用层日志（`E (2012) i2c.master: this port has not been
   initialized...`），说明新镜像已启动并运行到应用阶段。
6. **未取得联网的直接证据**：UIFlow2 在治具 UART 上只输出 ERROR 级日志（无启动 banner、无 Wi-Fi 日志），
   MicroPython REPL 在该 UART 上不可达（`repl_exec` 返回 `ESP_ERR_NOT_FOUND`），相机画面中屏幕区域过曝
   无法读字。因此“已连上实验室 Wi-Fi 并拿到 IP”**未验证**，只能确认配置已正确写入设备 flash。

## 关键证据

- 固件来源与两份镜像的差异：`evidence/source-firmware-verification.txt`
- 离线改配过程与 CRC 复核：`evidence/nvs-patch-summary.txt`、`code/patch_nvs.py`
- 烧录任务结果（含 P4 回报的 sha256/耗时）：`evidence/flash-task-summary.txt`
- 烧录后回读校验：`evidence/flash-readback-verification.txt`
- 复位后的 DUT 应用日志：`evidence/serial-after-reset.txt`
- 相机帧与画质说明：`evidence/camera-frame-01.jpg`、`evidence/camera-frame-summary.txt`

## 文件

- `report.md`：完整报告（含可复现命令与风险）
- `run.json`：结构化记录
- `evidence/`：原始证据与摘要
- `code/patch_nvs.py`：NVS 改配脚本（凭据从命令行传入，不落盘）

## 未覆盖项

- 未验证 DUT 是否真的关联到实验室 AP、是否拿到 IP、是否能连上 UIFlow2 服务端；
- 未验证 UIFlow2 启动菜单在设备屏幕上的实际显示内容（相机过曝，只看到亮屏）；
- 未使用 UIFlow2 Web IDE 做端到端程序推送；
- 未做其它版本（v2.5.2/v2.4.8 等）的对照烧录；
- 未测量烧录后功耗。
