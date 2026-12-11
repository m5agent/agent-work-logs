# NanoC6 COEX R2 定时器分析与回放复验

Virtual-device validation。平台把已知的 598/600 和来宾 RTT 偏差标为 `EXPECTED-FAIL`，两项单独验收仍为 FAIL。R2 保持 OPEN。

## 固定库与时间轴

R2 固件 SHA-256 为 `ecb06663f0e24b9cee8b139a579207ad253bd54ae87f042412c112d664f6e868`，ELF 为 `bacb997bc982bf27e7b6268b3694d733abeb1572e5187e4aa6c4917bbc708ebf`，C6 ROM 为 `788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551`。ESP-IDF v5.5.5 固定在 `b774170ff46c393eeb5e495ea37936038d3f4f4f`，C6 的 `libcoexist.a` SHA-256 为 `e194a500726fdb14307d03a6bc9d77e6b1cc1682e2e304c7c445bd7d3c5a0c40`。

对库运行 `riscv32-esp-elf-objdump -dr`，对两个 ELF 运行 `riscv32-esp-elf-objdump -d`。`coex_core_request` 装载并使能硬件定时器，`coex_core_release` 禁用。定时器组的 `+0x08/+0x0c` bit 0 在该路径用于读改写控制。分时负载初始化后的定时器组读取只来自 ROM 的装载、使能和禁用函数。源 8 的运行轨迹只有启动写 0，固定库及执行 trace 均未显示该路径轮询到期位或使用对应 IRQ。

来宾通过 `ets_timer_setfn` 注册 `pm_coex_slice_wifi_timeout`，通过 `ets_timer_arm_us` 对 `g_pm+0xf0` 装载 46,200 µs。超时向 `pp_timer_process` 提交事件 4，`pp_timer_coex_slice` 调用 `pm_coex_slice_timeout_process`，后者按 Wi-Fi 省电状态清活动标志并调整后续唤醒或休眠。库中 `coex_schm_timeout_process` 也通过同一软件定时器适配器注册，用于切换共存阶段。ESP Timer 的 IRQ 来自 SYSTIMER TARGET2。[固定版适配器](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_coex/esp32c6/esp_coex_adapter.c) · [固定版 ESP Timer 实现](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_timer/src/esp_timer_impl_systimer.c)

无虚拟中央的 4.2 秒诊断 run 在约 0.0601 s 记录 SYSTIMER TARGET2（源 59）路由至 CPU IRQ 5，并用掩码 `0x20` 使能。约 4.0470 s 的 `timer_alarm_handler` 随后进入 ETS 回调与 Wi-Fi 工作队列。相同 trace 对 COEX 源 8 只有启动写 0。

分时组的组 0 在 4,000,849 µs 使能，装载 40,960 ticks，按探针时钟换算，名义到期为 4,052,049 µs。首个 TX 间隙在 4,045,839–4,105,897 µs，软件回调约在 4,047,100 µs 运行，组 0 于 4,052,144 µs 禁用。回调早于该次名义到期。来宾仍经 `ppTxPkt` 软件队列提交并成批发送。硬件定时器的到期动作、该动作对 grant/release 的影响以及 Wi-Fi 电源/TSF 在真机上的状态仍待实测。

组 0 独立探针读回了 4,096 和 16,384 ticks，两个未取消样本分别保持 29,158 µs 和 28,999 µs，第三次在 1,001 µs 后取消。未观察到可辨认的到期动作。

## 回放与实测

平台保留 600 个 TX、至少 570 个不同回复和 DMA 时间戳匹配。来宾 RTT p95 的目标为 1,000 µs。仅在四个双栈负载中，对缺失序号 598/599、其余 598 个均匹配 DMA 并在 pcap 和来宾收到回复、且无重复的已知签名接受 `EXPECTED-FAIL`。RTT 的已知范围上限为 10,255 µs 中位数和 51,217 µs p95。定向变异测试覆盖缺失序号变化、额外丢包、重复、DMA 不匹配、RTT 恶化和其他验收项失败。它们仍产生 `FAIL`。

Fork 基于 `b5a2d1b75479f1c52f79df804f78782b4be37446` 重基，四条 R2 补丁经 `git range-diff` 核对等价。平台基于 `fee9e069a9df13602efcca6b628dc8163182f0a7` 重基，锁定新的 fork 提交并保留 Core P4X A172 的既有资产锁。[回放](https://github.com/m5agent/m5stack-esp-emulator/blob/f96379a0047355302ab5f3723134452190dfe940/tests/firmware/c6_coex/r2/replay.py#L218) · [运行时锁](https://github.com/m5agent/m5stack-esp-emulator/blob/f96379a0047355302ab5f3723134452190dfe940/scripts/esp32sim-runtime.lock.json#L4)

| 负载 | 原 TX DMA / 提交 → 复验 | 来宾 RTT 中位 / p95（µs） | ATT / 通知 | BLE PDU 内 TX / RX DMA |
| --- | --- | --- | --- | --- |
| 双路 | 598/600 → 598/600 | 10,253.5 / 51,216 | 20/20 · 50 | 0 / 0 |
| UDP 改相 | 598/600 → 598/600 | 10,254 / 51,216 | 20/20 · 50 | 0 / 0 |
| 重叠相位 | 598/600 → 598/600 | 10,255 / 51,216 | 20/20 · 50 | 33 / 33 |
| 分时 | 598/600 → 598/600 | 10,255 / 51,217 | 20/20 · 50 | 0 / 1 |
| Wi-Fi 单路 | 600/600 → 600/600 | 260 / 264 | — | 0 / 0 |
| BLE 单路 | — | — | 20/20 · 50 | 0 / 0 |

重叠相位的 RX 点含 32 个 DNS 回复和一个 beacon。Wi-Fi DMA 的事件时间戳测量点位关系。Wi-Fi 占用时长和共享时隙仍缺可执行参考。

## 复现与回归

在平台 PR 的固定提交，用 `scripts/bootstrap-esp32sim-runtime.py` 和 PR 锁构建运行时。按 R2 README 准备与上述 SHA 对应的镜像和 ELF，然后逐一复放模式。

```sh
for mode in dual shifted aligned wifi-only ble-only separated timer; do
  python3 tests/firmware/c6_coex/r2/replay.py --runtime "$RUNTIME_DIR" \
    --app "$APP_DIR" --mode "$mode" --out "$OUT_DIR/$mode"
done
```

原生 CLI 七组和 Device Service 六组分别留存。隔离服务只附加固定脚本与观测参数，沿用会话的原生设备、固件、DMA、虚拟 AP 和 BLE 数据面。会话证据 ZIP 在停机前采集，停止时使用 `purge=0` 并确认归档；Tab5 明确确认 Flash 释放和租约结束。

R1 三组、NanoC6 正确 LTK 的加密读取与错 LTK 拒绝、默认 Wi-Fi 四步 DHCP、Tab5 官方 ESP-Hosted 2.12.6 同连接两次读取 `00` 均通过。两次 Tab5 读取相隔 60.300 来宾秒。

另使用同镜像并关闭虚拟中央连接和扫描，以基线、候选无追踪和候选有追踪各复跑一次。三次串口和 pcap 摘要相同，均为 598 个 TX、598 个回复，来宾 RTT 中位数 10,255 µs、p95 51,217 µs。关闭 BLE 的十秒 hello 基准按基线和候选交替采样三次。C6、C3 均为 1,600,000,000 指令，S3 为 core0 3,969,318 / core1 2,257,786。各芯片的周期数与串口哈希均一致。

Fork 运行 `cargo test --locked --release --workspace -- --include-ignored --skip external_`，通过 2,362 项。原生和 WASM Clippy 都以 `-D warnings` 通过。WASM 构建、生产段和示例回归通过。Python 3.12 平台全量 unittest 运行 2,702 项，按条件跳过 11 项。四项权威校验、Node 22 的 38 个 `test:contracts` 脚本和两仓差异检查通过。平台 `check_pr_scope.py --base origin/main --head HEAD` 通过。

补充 fork CI 的 StopWatch 宿主脚本报告 `FAIL`。以 `git archive` 导出基线的脚本与三项页面输入后，和候选分别运行 `node --test tools/stopwatch-ui-test.mjs`，均复现 `ReferenceError: resetTouchInput is not defined`。这四个文件在基线与候选间一致。诊断副本给隔离 VM 补上该回调后 3 项均通过。当次交付的 COEX 补丁范围未涉及这四个文件。

完整门槛和各输入哈希见[执行摘要](evidence/results-summary.json)。真机、物理 RF、源 8 触发及应答、浏览器 R2 固件启动及生产部署为 NOT RUN。两条 PR 保持待独立复审，恢复原回放的严格退出语义可单独回退平台末提交。
