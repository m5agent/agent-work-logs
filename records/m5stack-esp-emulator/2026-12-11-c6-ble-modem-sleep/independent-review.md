# Tab5 官方 ESP-Hosted 2.12.6 BLE modem sleep 独立复核

日期 `2026-12-11`。使用独立原生 Device Service，验证层级为
virtual-device validation。

## 代码与时序

ESP32-C6 TRM 第 11 章描述可配置的事件到任务映射。该章的 SOC_ETM 与此次
建模的 MODEM ETM 位于不同寄存器块。ESP-IDF v5.5.5 的
`ieee802154_reg.h` 定义 MODEM ETM 基址、使能寄存器和通道步长。
同版本 `libble_app` 的 `r_ble_phy_sleep_related_etm_set` 把通道 4
配置为事件 50 到任务 17，把通道 5 配置为事件 48 或 50 到任务 18。
`bt.c` 注册 controller modem-sleep 的休眠和唤醒回调。系统
`esp_hw_support` 的 light-sleep 计时与唤醒准备属于另一条验证路径。
[芯片 TRM](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf#page=401)
· [ESP-IDF v5.5.5 寄存器](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32c6/register/soc/ieee802154_reg.h#L505)
· [控制器休眠配置](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/bt/controller/esp32c6/bt.c#L825)

`ble_rtc.rs` 依据来宾使能的 MODEM ETM 通道、事件和任务路由 RTC 边沿。
`ble_mac.rs` 锁存边沿上的 MAC 计数，并按来宾请求在同步边沿加载预置值。
代码路径由来宾寄存器触发。测试分别覆盖未开启 RTC IRQ 和禁用 ETM 通道时的行为。
[路由](https://github.com/m5agent/esp32sim/blob/0117a782376a7e91905c79df710de3fc90282528/esp32c6/src/ble_rtc.rs#L67-L102)
· [MAC 锁存和加载](https://github.com/m5agent/esp32sim/blob/0117a782376a7e91905c79df710de3fc90282528/esp32c6/src/ble_mac.rs#L308-L323)

同会话六次错窗分为两组。根据实际接收的 ATT Find By Type Value 请求，按
30,000 µs 的事件间隔和 CSA #1 跳频反推尝试起点。窗口中心均晚 83.5 µs，
中心间隔恒定。296 µs 的 LE 1M 请求在窗内起包，包尾分别越窗 45、28、11 µs。
虚拟中央设备要求包尾也在窗内，第四次扩大后的窗口接收成功。
该固定偏差和整包入窗条件未阻断本轮持续连接验收。收窗缺口仍开放。
[虚拟空口判定](https://github.com/m5agent/esp32sim/blob/0117a782376a7e91905c79df710de3fc90282528/esp32c6/src/ble_air.rs#L236-L267)
· [平台缺口登记](https://github.com/m5agent/m5stack-esp-emulator/blob/daba1b3d1943734fb2a05c1dbfa50601916bd538/docs/runtime-model-gap-register.md#tab5esp-hosted-bluetooth)

## 会话复验

| 路径 | 独立结果 |
| --- | --- |
| Tab5 + 官方 2.12.6 | P4 同一 NimBLE 连接读回两次 GATT `00`，时间为 2.366871 秒和 62.636871 秒，间隔 60.270 秒。会话与证据报告 `image_origin=m5stack-official` 和 `ble_modem_sleep=true`。 |
| 98TAB5 1.3.0 + 官方 1.4.1 | HCI Reset 和 LE Scan Enable 状态均为 0。HID 部分为 NOT RUN。 |
| Tab5 官方 UIFlow2 v2.5.5 默认 Wi-Fi | 省略 `network` 和 `ble`，2.0.13 从机正常关联，云出站权限 `granted`，来宾收到 MQTT CONNACK `20020005`。首次探针因缺少 `expected_execution_id` 返回 HTTP 400，重试使用新会话和完整请求。 |
| NanoC6 BLE 加密 | 匹配 LTK 完成双向 MIC 验证及加密 ATT 读取。错误 LTK 在计数器 0 被拒绝，来宾断开原因 573，没有 ATT 响应。 |
| NanoC6 Wi-Fi/BLE 共存 | WPA2、DHCP、4/4 ICMP 应答与 BLE ATT 按顺序通过，来宾单次启动且无崩溃。 |

复核使用 PR 原始 head 重建。P4 运行时 SHA-256 为
`6291905f33ba922b1f75165825ed1d273b9efcb39304747dbda71937a8c47c8f`。
官方 2.12.6 SHA-256 为
`38669a215f8b290ec53bbbaeda154a77c8ab276c5deeb6beb85248e95986d554`。
部署脚本按锁校验来源。关闭 modem sleep 的构建配方仍可用于历史复验，
服务当前只接纳锁定的官方 BLE 镜像。会话 ZIP 在释放租约前采集。
[固件、ROM、运行时、收窗计算和清理回执](evidence/independent-review-summary.json)

最终平台 head `fad796d2eab470b0bbcb49298359138324dd9dbb` 重新构建该合并运行时。P4 运行时 SHA-256 为 `2e9d46c8408ac4a4add93bb13dc6e0b496e331ed370b03fe1da99790b68e061e`。
官方从机再次在同一连接读回两个 `00`，间隔 60.300 秒。UIFlow2 默认 Wi-Fi 获 `granted`，
来宾收到 `20020005`。两次最终会话均释放租约。

## 检查与合并

- Rust `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2,346 项，过滤 38 项外部夹具。Native 和 WASM Clippy 均通过。
- Python 3.12 平台全量收集 2,697 项，无失败，跳过 11 项。Node 22 合同通过 38 项。四个项目验证器、`git diff --check`、`check_pr_scope.py` 和改钉后的平台远端 CI 均通过。
- 运行时 PR #67 合并提交为 `0117a782376a7e91905c79df710de3fc90282528`，里程碑标签 `m5-milestone-c6-modem-sleep-20261211` 已回读。合并提交树与复核 head 相同。
- 平台 PR #467 将 `ref` 和 `commit` 同时改钉到运行时合并提交。平台合并提交为 `daba1b3d1943734fb2a05c1dbfa50601916bd538`。
  [运行时 PR](https://github.com/m5agent/esp32sim/pull/67) · [平台 PR](https://github.com/m5agent/m5stack-esp-emulator/pull/467)

BLE 关闭时对 S3/C3/C6 hello 各做五轮交替测量。指令数和串口摘要一致，
用户态 CPU 秒数中位数为 hello 0.34 → 0.33、c3-hello 3.43 → 3.42、c6-hello 1.95 → 1.97。

## 复现与边界

用平台 `scripts/bootstrap-esp32sim-runtime.py --with-tab5` 安装锁定资源，
在独立状态目录和控制凭据下运行 Device Service。
对 P4 NimBLE 合并镜像执行 `tests/firmware/tab5_hosted_ble/run_service.py`，
指定 `--hold-seconds 60`。同一脚本的 `--stock` 覆盖 98TAB5。
NanoC6 分别用 `tests/firmware/nanoc6_ble_link/run_service.py` 的
`--encryption test-bond`、`--encryption mismatch` 和
`tests/firmware/c6_coex/run_service.py --mode coex`。Wi-Fi 检查在默认网络
会话内用 `network.WLAN(network.STA_IF)` 读关联状态并发送匿名 MQTT CONNECT。
本报告省略会话标识、端点及原始协议日志，保留原始 ZIP 的哈希和长度。

C6 专用 ESP-IDF light/deep-sleep 夹具、98TAB5 HID、M5TabOS 和 UIFlow2
蓝牙功能、浏览器 WASM 来宾、物理硬件和 RF 为 NOT RUN。此次没有部署常驻服务。
