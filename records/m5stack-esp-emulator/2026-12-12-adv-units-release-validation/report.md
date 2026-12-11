# Cardputer-ADV CUSTOM Units 与 StopWatch BLE 发布构建复验

## 构建与输入

从干净的合并版本检出，使用 `scripts/bootstrap-esp32sim-runtime.py` 构建原生运行时和 P4 二进制。锁定的 S3、P4、C6、C61 和经典 ESP32 ROM，Tab5 C6 固件与官方镜像注册表均完成逐项校验。使用 `platform/tools/bootstrap_browser_runtime.py` 和 `platform/tools/build_public_site.py` 重新编译、导出相同运行时提交的浏览器 WASM。Node v22.23.5。平台 unittest 2701 项（8 跳过），Node 合同和四项目录校验通过。首轮项目快照检查因 Python 导入路径缺少 Pillow 退出，使用发布依赖复跑通过。

## 来宾结果

- 使用 `tests/units/cardputer_adv/run_service.py --case joystick2`，官方镜像 v2.5.5 经设备服务的来宾 UART 程序路径运行。I²C 地址 `0x63` 读回 `(1234, -2345, true)` 与 `(0, 2048, false)`。错误地址 `0x64` 经真实控制器地址相位产生 NACK，随后驱动成功完成读写。两个 240×135 帧各有独立哈希。停止前导出证据，停止后释放可写 Flash。
- 用同一官方镜像创建原生会话时，`units` 的 Joystick2 指定 `port_id: ext`，收到 `409 units_not_supported`；容量采样确认请求未分配会话或租约。
- 使用 `tests/uiflow2/api_sweep/sdk_v255/ble_probe.py` 及其虚拟中央对端，在 StopWatch 官方 UIFlow2 v2.5.5 隔离会话以 `ble.active_scan=true` 启动。读取同一连接的 ATT 特征值得到 `53444b5f424c455f56414c5545`，断开后读到恢复广播状态。结论覆盖控制器与公开服务准入，原版 SDK 的错误仍按摘要中的 API 行保留。
- 上一版 21 项回归一并执行，包括官方 UIFlow2 默认联网与 MQTT、StopWatch 首次联网、Tab5 PPA/MSC/相机/Hosted BLE、NanoC6 加密与共存、CoreS3 GATT 和 StickS3 HID。最终活动会话和租约为 0 / 0。24 项候选验收在单轮完成。

## 边界

真机和 RF、浏览器 WASM 来宾、全量固件矩阵及候选 RTU 补丁 0027 均为 `NOT RUN`。其余三个 ADV Unit 的准入见目录，来宾功能结论以合并版本原有证据为准。对外摘要只保留版本、行为、证据哈希以及脱敏会话哈希。

[PR #475](https://github.com/m5agent/m5stack-esp-emulator/pull/475) · [PR #472](https://github.com/m5agent/m5stack-esp-emulator/pull/472)
