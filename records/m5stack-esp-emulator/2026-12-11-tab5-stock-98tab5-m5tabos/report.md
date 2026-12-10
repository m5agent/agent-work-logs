# TAB5-01 原版冷启动记录

2026-12-11 · virtual-device validation

Tab5 的独立原生 Device Service 会话使用平台 `b389de28bfd143d421a01e081a4f787a4fd2322b`、
`m5stack-tab5-auto`、esp32sim `7dfcf70e49b823fc0df33ba2ea5f3861b94b54bf`
及 P4 可执行文件 `970e9ec49e1595ee7d80b9d429451de6d4d888f3d76a3a5f8b0b7f8195d1ffd8`。
覆盖的原版来自 M5Burner 公开版本，导入校验为 16 MiB 完整镜像。
网络关闭，C6 保留固定的 ESP-Hosted 2.0.13 sidecar。

## 结果

- 98TAB5 1.3.0 显示 BIOS 缺盘提示（18.747 秒），State Save 显示 `No SD card.`（39.582 秒）。独立 FAT16 会话经 USB F11
  打开 98TAB5 菜单（32.593 秒），HDD 栏显示 `HDD.NHD`。使用同一固件的
  合成 NHD 探针（18.750 秒）显示 `IDE MASTER OK`。标记来自经开发者兼容 BIOS
  读取的 IDE 引导块，并以 IDE master 状态位为条件。
- M5TabOS 0.9.2 离线主页和状态栏在复跑 15.001 秒可见，34.401 秒进入设置，
  46.616 秒返回主页。串口给出启动完成、ST 触摸识别及设置打开/关闭。
  固件的 PPA 填充检查告警后切换到 CPU 清屏，仍得到完整帧。
  首次手动向导在 74.422 秒进入主页，复跑单独覆盖 60 秒门槛。
- 设备会话均完成 1 次 P4 应用加载，0 次后续 P4 复位、0 次 panic。
  取证 API 在停机前返回 ZIP，内部清单逐项校验，随后以 `purge=0` 保留历史，
  Flash 已释放。帧、固件、运行时、串口及 ZIP 的完整哈希见
  [会话摘要](evidence/session-summary.json)。

## 复现与边界

使用 `POST /api/v1/artifacts` 上传公开合并 BIN，调用 `POST /api/v1/firmware/import`
核对 Flash 哈希，以 `runtime:esp32sim` 和 `runtime_variant:auto` 创建独立会话。
有卡会话通过 `storage.sd_image_artifact_id` 附加 FAT16。通过同一会话的
`/input`、`/serial`、`/frame.png`、`/device-state` 和 `/evidence` 读取实际
来宾输出及控制器观测。合成 FAT16、NHD 几何和引导块的完整重建步骤见 [平台证据页](https://github.com/m5agent/m5stack-esp-emulator/blob/ba8e57c9b54f1e8619a04a5a2a1157abd419f00a/docs/evidence/2026-12-11-tab5-stock-98tab5-m5tabos/README.md)。

Camera 等待 CSI，BLE 等待启用 C6 Hosted Bluetooth 及其 P4 HCI 数据面；
ESP-NOW、其他面板、浏览器 WASM、物理 Tab5 和真实 PC-98 系统盘为 `NOT RUN`。
本轮是证据和文档更新，无运行时改动。历史冻结后端诊断保持原日期及结果。
