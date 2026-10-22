# Core2 experimental WiFi through Device Service

- 日期：`2026-10-22`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求把非 Tab5 热门设备的 WiFi/BLE 移植推进到可重复的 Device Service 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ ade9096280d4c0a07c12974aa630533d69696aa1`
- 环境：macOS Apple Silicon；隔离构建的 QEMU 9.2.2；Core2 UIFlow2 v2.5.3；无真机

## 结论

Core2 的 OpenMAC WiFi 已经从独立 harness 接入 Device Service 的
`runtime=qemu-wifi`。同一个 QEMU 实例完成 stock UIFlow2 WiFi active、
scan、association、DHCP、IP 配置和受控 HTTP，同时保留 UART、framebuffer、
QMP/QOM 和会话证据。服务端不再对该 lane 调用 esptool，而是严格校验完整
16 MiB flash 镜像后直接挂载 QEMU MTD drive。

这次结果是 simulation-only 的端到端 `PASS`。Core2 BLE、DNS、公网、
WiFi 安全握手、真实射频和真机验证均为 `NOT RUN`。

## 关键证据

- 源码提交：`ade9096280d4c0a07c12974aa630533d69696aa1`
- Core2 stock UIFlow2 probe：
  `ac761f3b718afb8dc9754701266040577d97ed5daa8762439dbc2d734111b615`
- probe 大小：`16777216` bytes
- patched QEMU SHA256：
  `6ef757205836f970dde459e9d18f636e073e56870a3f3e340d5650286a1588ac`
- QEMU patch SHA256：
  `2ddf1d17daaae5fe9d2bb6f1851d7303156167d35f7f1b54b99cb068baece70e`
- Device Service session：
  `8f3b838ae2434428aad0bbfb75f61a07`
- 同实例网络证据六项全 PASS：
  `active=True`、`scan=3`、`connected=True`、IP `10.0.2.15`、
  HTTP `200 OK`、terminal `PASSED`
- 串口摘要 SHA256：
  `465d095a6fc66fbbe2533409423d7fa3f0ec1b1aa1400e1ff0ffc54cc658bdce`
- framebuffer：`320x240 PNG`，SHA256
  `57580743a08a3f4ebdf57240cbcc997002ef63b7234531f946127f1495973f43`
- QOM：`/machine` 类型为 `m5core2-machine`
- evidence ZIP SHA256：
  `84393c6188f6aeed9f1aae05fe9c6d39dc17e099d84ca5bb31d8616f97ecddd6`
- 平台测试：`124/124 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：实现、根因、执行过程、边界和回滚
- `run.json`：结构化记录
- `evidence/network-evidence.json`：服务 `/sessions/{id}/network` 返回
- `evidence/session-events.json`：session 生命周期事件
- `evidence/harness-summary.json`：重构建 UIFlow2 probe 的 harness 摘要
- `evidence/serial-summary.log`：网络 marker 与 IP/HTTP 摘要
- `evidence/service-summary.json`：同实例 frame/QOM/证据包摘要
- `evidence/test-results.txt`：完整回归结果

## 未覆盖项

- Core2 BLE controller：`NOT RUN`；
- DNS、公网访问、重连和 WiFi 安全握手：`NOT RUN`；
- UI 画面正确性：`NOT RUN`；网络 probe 不绘制 UI，当前 black frame 只证明
  screendump 链路可用；
- 默认 QEMU checkout 集成：`NOT RUN`；当前仍是
  `M5_CORE2_WIFI_QEMU` 环境变量选择的隔离构建；
- 真机：`NOT RUN`。
