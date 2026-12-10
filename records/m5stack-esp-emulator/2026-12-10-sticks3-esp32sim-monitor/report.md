# StickS3 原版 Probe Sniffing 迁移至 esp32sim

## 现象与修复

平台基线 `762f863c2da9ab41ba0fedeb65a7613443630d23` 上，原版 Wi-Fi 镜像启动，但旧 monitor 夹具返回 HTTP 409。适配 esp32sim 虚拟电台后，首个候选的 RX DMA 从 0 增至 1，原版应用没有输出 SSID。平台固定原版 Flash 与离线会话，runtime 在正常 S3 MAC RX 路径里写入单帧广播 Probe Request。原版的 ESP-IDF 标记为 `v5.5.2-729-g87912cd291`。对应 libpp 的嗅探分支序列在该 Flash 唯一匹配。驱动只有在 RX 头 word 0 第 31 位有效时调用 `wDev_SnifferRxData`。

补长度字段的控制组仍未报告。只补第 31 位的控制组报告 `Found: m5-fixture-07`，寄存器和 DMA 继续走原有路径。多字段诊断对照另存证据，正式提交仅补齐该嗅探标志。虚拟电台的测试帧载荷和 SSID 固定，Device Service 使用 `network: null`。

[运行时实现](https://github.com/m5agent/esp32sim/commit/b12da8aa68ed732416c77e99072db6f3062fb91a) · [平台实现](https://github.com/m5agent/m5stack-esp-emulator/commit/503133f9c161d613a1e2cdf8b7dde517bac7d320) · [脱敏证据](evidence/summary.json)

## 正负对照

| 层级 | 结果 | 证据 |
| --- | --- | --- |
| build | PASS | Rust release 原生 runner，固定 ROM 和平台补丁 |
| flash | PASS | 原件与启动 Flash SHA-256 均为 `84582c9b4179b11a6d7fc1e918731e44b066f24ea7fbbfe6f9516a910c44b653` |
| transport | PASS | 正控 RX DMA 0→1，负控 0→0，两组 TX 均 11→11，RX drop 0 |
| data_behavior | PASS | 正控来宾输出 `Found: m5-fixture-07`，负控未出现该标记 |
| visual_or_physical | PASS（virtual-device validation） | 正控显示该 SSID，负控仍为空。正控最终帧 SHA-256 `4d28f8cc87382b10958b363f83e936ff10e5f86308fafad0f24fd11e3994f02f` |
| cleanup | PASS | 两个会话保留历史，工作 Flash 释放，worker 活跃租约为 0 |

原版未修改。成功候选运行时 commit `b12da8aa68ed732416c77e99072db6f3062fb91a`，原生二进制 SHA-256 `0d6c088e1ec33a935820ca0f0c834f5597ca3f346b2a7a39b7ad0b1bae29dcff`，S3 ROM SHA-256 `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。正控和负控的停止前 ZIP 哈希分别为 `b41dab50a656bb7e53a9cefe2a0ac8f35c0bdf9bedb4d0a051c37480c42a34a0`、`a2cfedc93c33bd1abf8f7c546853b6aa4caef4a2aac0b03f7687408b0f7d43ee`。首次按键间隔过短的试验保留为输入失败。最终用例保持 120 ms BtnB 和 450 ms BtnA，下一次 BtnB 前留出处理时间，核对菜单帧后才进入嗅探。

## 复现与测试

```sh
python3 tests/firmware/sticks3_wifi_monitor/run_esp32sim.py \
  --service "$DEVICE_SERVICE_URL" --token-file "$DEVICE_SERVICE_TOKEN_FILE" \
  --firmware "$STICKS3_MONITOR_BIN" --out-dir "$OUTPUT_DIR"
```

- 平台首轮两处契约检查失败。已同步 workstreams 状态和 OpenAPI 描述的清单哈希，核对 operation 集合保持一致。两项窄测通过后重跑完整套件。
- 平台完整 unittest 共 2683 项，其中跳过 11 项。Node 20.20.2 契约测试、四个生成与目录验证器及 diff 检查通过。
- esp32sim `cargo test --release --workspace -- --include-ignored --skip external_` 共 2324 通过，0 失败，0 ignored，37 filtered。native workspace 与 wasm32 jit-tests Clippy 均以 `-D warnings` 通过。

## 边界

AirMouseS3 v1.0 见到原版启动帧。平台的 esp32sim `ble` 当前绑定 C6。StickS3 BLE 配对、GATT/HID、BtnA 报告和 IMU 待复验。StickS3 原生配网有受 ACL 约束的专用 profile，本轮未执行该会话。PM1 IAP、USB CDC、受保护 RX、高吞吐和发送捕获保留独立验收。真机、RF 和浏览器来宾均为 NOT RUN。

回滚时撤回平台监控入口和其运行时锁，再撤回 runtime 探针实现。原始 ZIP 与设备标识留在本地，公开摘要仅保留哈希、固定测试内容、串口标记与计数。
