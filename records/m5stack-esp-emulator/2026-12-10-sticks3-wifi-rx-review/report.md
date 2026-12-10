# 评审报告：StickS3 原版 Probe Sniffing 接收路径

## 评审范围

- fork [m5agent/esp32sim#59](https://github.com/m5agent/esp32sim/pull/59)，base `m5/main` `7d29ed94`，原始 head `b12da8aa`；评审中先 rebase 到 `380d20b2`（#57 合并）与 `7c361c21`（#58 合并），修复后 head `9bb59173`。
- 平台 [m5agent/m5stack-esp-emulator#453](https://github.com/m5agent/m5stack-esp-emulator/pull/453)，base `main` `762f863c`；评审中 rebase 到 `b3799f02`（#451、#452 合并后）。
- 任务：确认原版 Evil-StickS3 v1.5.1-beta 的 Probe Sniffing 在 esp32sim 虚拟电台注入一帧广播 Probe Request 后能进入固件的 promiscuous 回调；控制器（RX DMA）与应用（串口、画面）证据一致；检查接收头建模、平台入口边界、回归与文档。

## 1. 接收头 bit 31 的真实语义

原始实现（`esp-soc/src/wifi.rs` `StationLink::rx_match`，head `b12da8aa`）在“仅有 probe-only 虚拟 station”时直接返回 `(1 << 31) | (1 << 28)`。它能让该夹具通过，但把 MAC 头的一个通用位绑到了一个夹具状态。

用固件自报的 IDF 版本 `v5.5.2-729-g87912cd291` 找到对应的 `esp32-wifi-lib` 子模块（`66a31b2e1161e20fb3cede2255b7e84586f47f63`）并解码 `esp32s3/libpp.a` 的 `wdev.o`：

```text
wDev_ProcessRxSucData:
 119: l8ui a5, a15, 48     ; wDevCtrl + 48: promiscuous reception enabled
 121: bnei a5, 1, 13c
 124: l32i.n a5, a4, 0     ; rx_ctrl word 0
 126: bgez a5, 13c         ; bit 31 clear -> skip
 132: callx8 wDev_SnifferRxData
```

同一对象中 `wdev_set_promis` 将 `1` 写入 `wDevCtrl+48` 并调用 `hal_sniffer_enable`；`hal_sniffer.o` 的 `hal_sniffer_enable` 置位寄存器 `0x600330e4` 的 bit 15，`hal_sniffer_disable` 清零它。也就是说 bit 31 是 sniffer 接口的匹配位（C6 的 `esp_wifi_rxctrl_t` 把 bits 28–31 命名为 `rxmatch0`–`rxmatch3`），只在混杂接收开启时置位；关闭时为零（无混杂接收的 S3 beacon 实测 `0x111b20ad`）。四芯片 AP+STA 的报文计数（classic/S3/C3/C6）在混杂接收开启时 bit 31 全覆盖。

**结论：** 原实现只覆盖“本夹具”，其它开启 promiscuous 的 S3 来宾仍看不到帧；非混杂接收又必须保持 bit 31 为零，不能无条件置位。正确做法是从 MAC 寄存器读出 sniffer 状态，并在每帧上按状态置位。

## 2. 修复

Fork 修复提交（并入评审后的 PR head）：

- `esp-soc/src/wifi/mac.rs`：新增 `WifiMac::sniffer()`，读 `WDEV+0xe4` bit 15。
- `esp32s3/src/bus.rs::wifi_rx_deliver`：交付每一帧时，若 `sniffer()` 为真则加 `1 << 31`。
- `esp-soc/src/wifi.rs::rx_match`：删除 probe-only 特判，仅保留地址匹配位；文档注释改为说明 bit 31 由芯片 bus 按混杂状态添加。
- 测试：`sniffer_enable_sets_the_registers_bit_15`、`wifi_rx_ctrl_bit_31_follows_promiscuous_reception`（三种状态切换）、原 monitor 帧测试改为 `1 << 28`。
- `docs/wifi-plan.md`：记录 bit 31 的语义、寄存器与证据，并注明 C3/C6/S31 bus 仍未建模。

未改 C3/C6/S31：它们的 promiscuous 路径没有来宾证据，保持原样并在文档中登记为缺口。

## 3. 平台入口边界

- `platform/tools/device_service.py` 的 `qom_set` 仅接受 `sticks3` + 无 network 配置 + 精确固件 SHA `84582c9b…` + runtime 声明 `sticks3-monitor-probe`，值必须为布尔 `true`；随后 `_set_state_property` 要求 `input.write`。
- runtime 端 `esp-soc/src/machine/service.rs` 只对 `m5stack-sticks3` 处理该属性，且 `StationLink::queue_monitor_probe` 在 `air`/`net`/`relay`/`radio_disabled` 任一为真时拒绝。
- 合成帧是会话本地、离线的：不建立真实电台或宿主网络，也不改变其它会话的网络策略。文档在 `docs/device-service-api.md` 与 `docs/device-service.openapi.yaml` 中。
- 平台测试覆盖了固件 SHA、设备、网络配置和 feature 的拒绝路径。

## 4. 复跑证据

独立 Device Service（本机回环、独立 state/token），运行时 `cf572f7f…` / 二进制 `f0a6a48b…`，ROM `c0ce0f33…`，服务补丁 `61b52cbb…`。

| 用例 | 结果 | 关键观察 |
| --- | --- | --- |
| 注入 A / B | PASS ×2 | `rx_frames` 0→1、`tx_frames` 11→11、`rx_dropped` 0、USB Serial/JTAG `Found: m5-fixture-07`、画面由 `8760fb93…` 变为 `4d28f8cc…` |
| 无注入 A / B | PASS ×2 | `rx_frames` 0→0、无 marker、画面不变 |
| CoreS3 官方 UIFlow2 默认会话 | PASS | `CLOUD_WIFI True`、DNS 解析 `uiflow2.m5stack.com`、`:1883` TCP 连接、真实 broker `20020005`、`cloud_egress granted` |
| 清理 | PASS | 4 个 monitor 会话 + CoreS3 会话 `purge=0` 停止、工作 Flash 释放、活跃租约 0 |

串口摘录（正控，USB Serial/JTAG）：

```text
Probe Sniffing Started...
Found: m5-fixture-07
```

## 5. 测试与门禁

Fork（`9bb59173`，base `7c361c21`）：

- `cargo test --release --workspace -- --include-ignored --skip external_`：2,331 passed，0 failed，0 ignored。
- `cargo clippy --workspace --all-targets -- -D warnings`：通过。
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings`：通过。
- 关键回归：S3 地址匹配与混杂头位、`c6 reset`/`usb cdc` 基础变更后的全量套件。
- 说明：`--include-ignored` 需要 S31 ROM 与 P4/MicroPython 资产，按仓库脚本准备后运行；缺资产的两轮失败不计为代码结论。

平台（rebase 后）：

- `python -m unittest discover -s platform/tests -p 'test_*.py'`：见 run.json。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`：通过。
- Node 20.20.2 `npm run --prefix platform/tests test:contracts`：通过。
- `git diff --check`、`check_pr_scope.py`：通过。

## 6. 合并

- fork #59：merge commit `cf572f7f`，标签 `m5-milestone-sticks3-wifi-rx-20261210`。
- 平台 #453：重钉到 fork merge SHA 后合并，merge commit `6857cd75`。CI `platform-contracts` 与 `network-namespace-policy` 均通过。
- 合并顺序：#57（C6 reset）、#58（CoreS3 USB CDC）先合并；本 PR rebase 两次并重跑受影响检查。

## 7. 边界与 NOT RUN

- 真机、RF、浏览器来宾：NOT RUN。
- StopWatch 保存重启：PASS。原版 Demo Plus V0.6-OPT、空 NVS、六步导航与门户 JSON 提交；一次 `POST /reset` 后首启 `POWERON` 与保存 STA 地址，`verify_reconnect.py` PASS，无来宾故障。
- C3/C6/S31 的 promiscuous 接收：未运行，模型未改，文档保留缺口。
- RUNTIME-10 保持 PARTIAL：AirMouseS3 BLE HID 配对/订阅/BtnA 报告因 `parse_ble_execution` 仅准入 C6 而仍无执行路径；IMU、PM1 IAP、USB CDC、受保护 RX 与高吞吐捕获各自待验。
