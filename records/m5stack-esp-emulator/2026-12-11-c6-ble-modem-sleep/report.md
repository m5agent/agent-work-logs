# Tab5 官方 C6 从机的 BLE 收窗时序

## 基线和根因

同一 P4 NimBLE 探针与同一官方 2.12.6 C6 从机经独立 Device Service 运行。
基线 `8ddc8860e7532a93eb1564809084cd59e281ca47` 记录 67 次收窗错过，
错过窗口起点间隔中位数 29,657 µs，虚拟中央设备连接事件间隔 30,000 µs。
P4 连接失败并重新广播，GATT 读取超时。基线临时资产锁仅替换从机来源和摘要，
使边界与候选使用的原版从机一致。

C6 原版配置 `MODEM_LPCON_LP_TIMER_CONF_REG=0x44`，ECO1 的 500 kHz
XTAL 路径除以 5，得到 100 kHz。1024 周期系统 TIMG0 RC_SLOW 校准读回
273066 个 XTAL 周期。ESP-IDF 的 136 kHz 标称换算约为 301176 个周期。
Bluetooth 使用其独立的主晶振路径。

基线漏接 MODEM ETM MAC 捕获任务。休眠前驱动先记录下一个 RTC 边沿，
随后运行关闭 PHY 的回调。驱动读 MAC 寄存器时，模型返回约 0.33 ms 后的
计数。恢复时，驱动将这段多计时间加入下一轮锚点。27.00–29.00 ms 的 49
个样本中偏差为 322–331 µs。55.36–65.39 ms 的 122 个样本中偏差为
321–335 µs。两组中位数均为 328 µs。基线的 RTC 到期比较到来宾清
中断为 0.8 µs，首个连接事件的到期比较到 MAC 恢复为 120 µs，
两者均为虚拟时间。
[ESP-IDF 时钟配置](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/bt/controller/esp32c6/bt.c#L650)
· [系统 RTC 校准](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_hw_support/port/esp32c6/rtc_time.c)
· [ESP32-C6 TRM](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf#page=425)

## 修复与检查

esp32sim 将 BLE RTC 的 tick 与同步比较事件送到来宾配置的 MODEM ETM
通道。MAC 从触发边沿锁存计数，唤醒时从同步边沿应用来宾预置值；RTC
中断的定时与清除仍遵循来宾寄存器。平台切换到原版 2.12.6，校验 SHA-256
后再创建 BLE 会话。同一连接在 2.366871 秒和 62.666871 秒读回 `00`。
观察到 6 次错窗，随后收到实际数据且 P4 无断开日志。NanoC6 Wi-Fi/BLE
共存复验获得 DHCP 和 4/4 ICMP 应答，期间连上 BLE 并读回 ATT。

原版从机 SHA-256
`38669a215f8b290ec53bbbaeda154a77c8ab276c5deeb6beb85248e95986d554`。
P4 探针导入前 SHA-256
`011e18e8b3a34d887d87c9d47357fc451c9ebc4e3d038912db7d5785801ecc20`。
候选 P4 运行时 SHA-256
`f206c7bf9fc4c9569f92663759ddb3480fdf0445f8a6840dd1e39c4db275fcd4`。
同会话证据采集在释放租约前完成。
[脱敏摘要](evidence/modem-sleep-summary.json)

NanoC6 固定 LTK 读回 `Hello World says Neil`，请求与响应均通过 MIC 检查。
错误 LTK 在计数器 0 拒绝认证，来宾断开原因 573（0x3D），没有 ATT 数据。
98TAB5 1.3.0 配原版 1.4.1 的 HCI Reset 和 LE Scan Enable 应答均为 0。
其 HID 连接与输入为 NOT RUN，整体为 PARTIAL。各会话最终均已释放租约。

## 复现

使用仓库固定 ROM 和从机，由 `scripts/bootstrap-esp32sim-runtime.py --with-tab5`
构建、核验并安装。启动独立 Device Service，按下列路径执行。命令中的
`$SERVICE_URL`、`$AUTH_FILE`、`$P4_PROBE` 由执行者提供。

```sh
python3 tests/firmware/tab5_hosted_ble/run_service.py \\
  --url "$SERVICE_URL" --token-file "$AUTH_FILE" \\
  --image "$P4_PROBE" --out tab5-run --hold-seconds 60
```

[运行时 CLI 复现及芯片信号](https://github.com/m5agent/esp32sim/blob/7ce3034a48c4a5b9237101fe6269338cbd218398/docs/evidence/c6-ble-rtc-etm/README.md)
· [历史对照](../2026-12-11-tab5-hosted-ble/independent-review.md)

## 构建与回归检查

| 命令 | 结果 |
| --- | --- |
| `cargo test --release --workspace -- --include-ignored --skip external_` | 2,346 通过，38 项外部夹具由 CI 筛选；包含 C6 定时器唤醒 WFI。 |
| `cargo clippy --workspace --all-targets -- -D warnings` | PASS |
| `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` | PASS |
| `tools/wasm-build.sh` 和 `tools/wasm-test.mjs` | 13 个 demo 和 JIT handoff 通过。 |
| `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` | 2,697 项，跳过 11 项，无失败。 |
| `npm run --prefix platform/tests test:contracts` | Node 22，38 项通过。 |
| `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、`project_snapshot.py` 的 `--check` | PASS |
| `git diff --check`、平台 `check_pr_scope.py --base origin/main --head HEAD`、fork 证据脱敏检查 | PASS |

关闭 BLE 后，30 秒来宾窗口做五轮交替测量，三组的指令数和串口摘要完全相同。
S3、C3、C6 的 user CPU 中位数分别为 0.33、3.40、1.97 秒，基线与候选相同。
首次 C3 命令因传入该芯片不支持的 PSRAM 参数退出，修正参数后完成五轮测量。

## 执行边界

首次 CLI 诊断使用了 P4 rev300 ROM，探针要求 rev0，因此该次在进入
ESP-Hosted 之前停止。改用与会话身份一致的 rev0 后采得寄存器读回及 67 次
错过。首次加密调用把互斥的连接标记与加密模式一同提交，参数解析在创建
会话前退出。它不计入来宾结果。

脱敏摘要保留公开固件来源和产物摘要，省略地址、会话标识和原始日志。
完整会话 ZIP 的哈希和字节数可用于对照。未运行 C6 专用 light/deep sleep、
实体硬件和浏览器 Tab5 Hosted BLE。回滚方式为恢复旧平台与运行时配套版本，
此轮未改变常驻服务。
