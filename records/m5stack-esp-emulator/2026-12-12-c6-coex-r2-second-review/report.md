# NanoC6 COEX R2 第二次独立复核

**Virtual-device validation。** [esp32sim #74](https://github.com/m5agent/esp32sim/pull/74) 与 [平台 #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477)。复核覆盖固定压力和原有回归，R2 硬件仲裁的总状态为 OPEN。

首次复核的 600 TX DMA 门槛 FAIL 以及随后修正的定时器解释继续保留。
[首次复核](https://github.com/m5agent/agent-work-logs/blob/f315c8b9d3802426abef92644c5354b7285ef50d/records/m5stack-esp-emulator/2026-12-12-c6-coex-r2-independent-review/report.md) ·
[定时器复验](https://github.com/m5agent/agent-work-logs/blob/da0cb7d3015f2b4032c1d27e46feeb89bfc2fca2/records/m5stack-esp-emulator/2026-12-12-c6-coex-r2-timer-recheck/report.md)

## 时片与 IRQ

来宾通过 ETS 使用 SYSTIMER TARGET2 单次告警。16 MHz 模型提供比较器期限及电平中断，源 59 路由到 CPU IRQ 5。分时组覆盖 29 个时片告警，编程目标到 ISR 的来宾时间为 0.750–0.750 µs。首例目标为 4,047,043 µs，Wi-Fi 回调为 4,047,047.294 µs。每个窗口的 ETS 装载为 46,200 µs，相邻开启点约 105 ms，回调到下一次装载中位 58.796 ms。超时清除 Wi-Fi 活动标志，此后的 `ppTxPkt` 在 DMA 前排队。首段 DMA 间隙出现在首个 BLE 连接数据 PDU 之前。

分时组与 Wi-Fi 单路的同序号 TX 时间差 p95 为 50.123 ms，分时组已进入以太网抓包的 RTT p95 为 0.336 ms。关闭虚拟中央连接和扫描后，基线、候选关闭追踪及候选开启追踪仍有相同的串口与 pcap 哈希。观测支持来宾软件时片造成的 TX 等待，SYSTIMER 未见毫秒级晚到或漏投。模型中的 `0x600AD000` 为通用寄存器回读，真实 TBTT/TSF 与 RF 授权仍待同镜像对照。

无中央对照关联后的 `coex_schm_interval_set` 为 `0x400`，`coex_schm_env` 指向固定库 `coex_schm_ble_default_bt_idle_wifi_conn`，权重 50/50，`g_pm+0x1b0` 读回 51,200 µs。名义周期 102.4 ms、单相 51.2 ms，告警装载比名义 Wi-Fi 相位短 5.0 ms。官方 ESP-IDF v5.5.5 的已连接 STA 共存周期从 TBTT 开始，超过 100 ms，双连接示例各占 50%。观测延迟与该量级相符，广播态与已连接态的板上 RTT 分布仍缺实测。[ESP-IDF 共存指南](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32c6/api-guides/coexist.html#coexistence-period-and-time-slice)

## 固定负载与回归

| 负载 | TX DMA / 提交 | 来宾 RTT 中位 / p95 ms | ATT 读取 / 通知 | 回放 |
| --- | ---: | ---: | ---: | --- |
| dual | 598/600 | 10.254 / 51.216 | 20 / 50 | EXPECTED-FAIL |
| shifted | 598/600 | 10.254 / 51.216 | 20 / 50 | EXPECTED-FAIL |
| aligned | 598/600 | 10.255 / 51.216 | 20 / 50 | EXPECTED-FAIL |
| separated | 598/600 | 10.255 / 51.217 | 20 / 50 | EXPECTED-FAIL |
| wifi-only | 600/600 | 0.260 / 0.264 | — | PASS |

双栈仍保留 600 TX DMA 和来宾 RTT p95 ≤ 1 ms 两条严格 FAIL。只有精确缺失序号 598/599、其余 598 个全部由 DMA、pcap 和来宾对应且无重复、RTT 分布符合已知上界时，回放接受 `EXPECTED-FAIL`。RTT 来自已返回的请求。错误序号、额外丢包、重复、DMA 不匹配、RTT 变差、ATT 或来宾失败的变异均判 FAIL。

R1 三组、NanoC6 正确加密和错 LTK 拒绝、NanoC6 默认 Wi-Fi 与 Tab5 官方 ESP-Hosted 2.12.6 回归均通过。Tab5 在同连接两次读取 `00`，在候选与合并运行时分别相隔 60.300 和 60.270 来宾秒。每轮在停止前抓取 ZIP，停止保留可追溯记录。两条锁定的运行时分别重建并执行同组用例。最终 fork 合并提交的 C6、P4
构建 SHA-256 和相同的 21 项行为结果见[合并运行时执行摘要](evidence/merged-service-summary.json)。
候选的固件、ROM、运行时及证据哈希见[执行摘要](evidence/service-summary.json)。

COEX 日志复用单次 MMIO 返回值和现有 DMA 时间戳。BLE 关闭的 C6、C3、S3 hello 交替运行中，指令数、周期数及串口哈希一致，具体数值见[基准摘要](evidence/bench-summary.json)。

## 测试与交付

Fork 主线 `b5a2d1b75479f1c52f79df804f78782b4be37446` 的 `tools/stopwatch-ui-test.mjs:39` 复现 `ReferenceError: resetTouchInput is not defined`。候选测试 VM 增加页面已有的回调占位，StopWatch 与触摸合计 13 项通过。小修提交为 `f5f8f84fbffa2a1655a1816740081949a58a025a`。

Fork Rust release 2,362 项、原生与 WASM Clippy、48 项原生 VQ、16 项 WASM 示例、111,126 项 WASM 差分及 24 项 GPIO 波形检查通过。平台 Python 3.12 全量执行 2,702 项，11 项按条件跳过。Node 22 的 38 个契约、四项校验、差异检查及最终 PR 范围检查通过。初次快照检查的宿主 Python 缺少 Pillow，按要求使用含依赖的 Python 3.12 复跑通过。 最终平台头再次通过 2,702 项全量（11 项跳过）和 38 个 Node 22 契约，GitHub 的平台契约与网络命名空间 CI 在 push 和 PR 四项均通过。

Fork 合并提交 `97e7279cff7cd802bd469f2a207a80d252a8adba`，标签 `m5-milestone-c6-coex-trace-20261212`。平台合并提交 `8625f05da9f773eee2b310dafb075a540f759b0c`，运行时锁指向该 fork 合并提交。

对照使用同一个 ESP-IDF v5.5.5 来宾合并镜像和匹配 ELF。每轮保留
固件、ROM、CPU 运行时和证据 ZIP 的 SHA-256。Device Service 新建租约，
通过原生启动钩为 NanoC6 加入固定的脚本输入及日志参数，驱动、控制器、
DMA、虚拟 AP 和 BLE 路径与正常会话一致。网络使用受限 AP。
加载序号为 0–599 的 600 个 UDP 请求，以 5 ms 为节拍，通过
虚拟中央的 CCCD 写入订阅，按句柄读取 ATT。停止前下载证据 ZIP，
使用 `purge=0` 停止并确认会话保留。原生 CLI 的对照另存。

SYSTIMER 复现时增加 `--trace-fn` 观测点
`systimer_hal_select_alarm_mode$`、`systimer_hal_set_alarm_target$`、
`systimer_hal_set_alarm_period$`、`intr_matrix_set$`、
`timer_alarm_handler$` 和 `ets_timer_arm_us$`。使用 IDF v5.5.5
阶段中的 TARGET2 绝对微秒参数与 ISR、Wi-Fi 回调时间对齐。
对当前 C6 来宾同时核对函数轨迹的 160 MHz 指令计数换算与四位小数时间戳。
来宾 RTT 统计只包含收到的 UDP 回复。TX 位移以单路对照中同序号的 TX
时间为参考，反映两轮的可见差值。

在按平台锁执行 `scripts/bootstrap-esp32sim-runtime.py` 并准备对应镜像及
ELF 后，可复用固定负载的七种 `--mode` 做原生对照。

```sh
python3 tests/firmware/c6_coex/r2/replay.py --runtime "$RUNTIME_DIR" \
  --app "$APP_DIR" --mode separated --out "$OUT_DIR/separated"
cargo test --locked --release --workspace -- --include-ignored --skip external_
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown \
  -p esp32sim-wasm --features jit-tests -- -D warnings
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
```
