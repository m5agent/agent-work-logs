# m5stack/esphome-yaml #141 相机上电时序与 GC0308 默认值复核

- 日期：`2026-12-15`
- 结果：`PARTIAL`（virtual-device validation：AtomS3R-CAM / AtomS3R-M12 启动与相机探测 `PASS`；host-level build/config：三款固件 `PASS`；Unit PoE CAM 运行时与实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/141>
- 源码版本：`m5stack/esphome-yaml` @ `d31213bd763cfd12e660b9fed2e5445b9152e822`（base），`parker-int64/esphome-yaml` @ `7e786decec9a77869f02bd11b9a5d30c4ab8aa51`（PR head）
- 环境：macOS arm64 主机；ESPHome `2026.11.3` 本地 venv（ESP-IDF `5.5.6`）；本机 Device Service esp32sim profile（`atoms3r-cam`、`atoms3r-m12`；实时列表无 `unit-poe-cam` profile）

## 结论

PR 将 AtomS3R-CAM 与 AtomS3R-M12 的相机电源上电从 `on_boot` priority 700 提前到
priority 1001，直接拉低 GPIO18 并等待 1000 ms，使相机 3.3 V 轨在 I2C/SCCB 总线初始化前
建立；同时把 GC0308 默认设置为 320x240 / 10 fps，并删除剩余的相机诊断包与
`common/.gitignore`。三款 factory 配置在 ESPHome 2026.11.3 下均可配置和完整编译，CI
target discovery 通过。

虚拟设备验证中，两台已建模相机板均正常启动到 `setup() finished successfully!`，
生成的项目顺序确认 priority 1001 触发先于 I2C BUS 1000、GPIO switch 800 和
ESP32Camera 600；AtomS3R-CAM 识别 GC0308（0x21）并报告 320x240 QVGA，78 秒空闲会话
输出 `Received 7 images in last 60s` 且无 JPEG 转换错误；AtomS3R-M12 识别 OV3660（0x3C）
并报告 640x480 VGA。未发现阻塞性代码缺陷。

一个需要作者确认的非阻塞项：删除 `common/cameras/diagnostics.yaml` 和
`common/cameras/ethernet-diagnostics.yaml` 后，Unit PoE CAM 会失去
`Restart`、`Safe Mode`、`Uptime`、`IP Address`、`MAC Address` 五个 HA 实体以及
`safe_mode: storage: rtc` 设置；若是有意清理，可合并，但建议在 PR 描述中说明。

## 关键证据

- 构建与配置：`evidence/build-summary.txt`、`evidence/config-key-facts.txt`
- CI 发现检查：`evidence/ci-discovery.txt`
- 启动顺序：`evidence/setup-order-key.txt`
- 虚拟设备摘要：`evidence/virtual-device-summary.txt`、`evidence/device-state-summary.json`
- 脱敏串口：`evidence/serial-atoms3r-cam-redacted.txt`、
  `evidence/serial-atoms3r-cam-long-redacted.txt`、
  `evidence/serial-atoms3r-m12-redacted.txt`、
  `evidence/serial-atoms3r-m12-baseline-redacted.txt`

## 未覆盖项

- **hardware `NOT RUN`**：无 AtomS3R-CAM、AtomS3R-M12、Unit PoE CAM 实机；上电轨建立时间、
  1000 ms 延时是否足够/必要、GC0308 软件 JPEG 在 320x240 下持续 10 fps 的主循环占用、
  与 BLE/Wi-Fi/API 并发延迟均未实测。
- **HA / API 相机流 `NOT RUN`**：虚拟设备只验证了启动与 0.1 fps 空闲抓帧，未连接 Home
  Assistant 验证 10/20 fps 推流、分辨率切换重启和图像质量。
- **OV3660 图像帧 `NOT RUN`**：esp32sim 的 OV3660 模型在 ESPHome `pixel_format: JPEG`
  路径返回无 JPEG EOI 的空帧，PR 与 upstream main 基线出现相同 `Got invalid frame from camera!`
  警告，因此归因为模拟器模型限制，不归因于本 PR。
- **Unit PoE CAM 运行时 `NOT RUN`**：实时 Device Service 设备列表只有
  `atoms3r-cam`、`atoms3r-m12`、`timercamera` 相机 profile，没有 `unit-poe-cam` profile；
  仅做了配置与编译验证。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、CI 检查、生成顺序、脱敏串口与设备状态摘要
- `patches/`：不适用（只读复核，未修改 PR）
- `code/`：不适用（复现脚本仅在本地工作区，未提交上游）
