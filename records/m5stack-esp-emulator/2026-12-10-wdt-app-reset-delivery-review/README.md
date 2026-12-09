# WDT warm reboot PR 第三轮独立评审与合并

- 日期：`2026-12-10`
- 结果：`PASS`（代码、功能、性能）；合并状态见文末「交付」
- 工作类型：`pr_review`
- 对象：esp32sim#50（base `ded278d7`，评审 head `8fb846c9`，叠加 m5/main `dbd246c3` 后 `5f7bdb62`）、平台 #443（base `38546587`，head `d4e2951c`，叠加平台 main `cfa5b33e`）
- 环境：macOS arm64（10 核共享，heavy 锁串行）；ESP-IDF v5.5.5（`b774170f`，`idf5.5_py3.9_env`）；Device Service 本地实例 `127.0.0.1:19170`，独立 state 目录

## 结论

上一轮指出的缺陷已修复：调度轮结束时的复位交付不再依赖 `irq_dirty`。
`Machine::refresh_after_device_work` 在两条路径（轮结束与寄存器写）先消费
`take_app_cpu_reset()`，再判断 IRQ 标记；普通执行每轮只多一次布尔读与分支。
把 `esp-soc/src/machine.rs` 单独回退到 `e75673f2` 后，新增的 ESP32 与 S3
测试在「两核空转、到期后无 MMIO」场景下失败（目标核 PC 停在 IRAM）；
`8fb846c9` 下通过。

功能复验（virtual-device validation，自建服务、自建固件）：

| 设备 | 结果 |
| --- | --- |
| Core2 MWDT1 CPU-only 探针 | `MWDT1_APP_PROBE_BOOT pro=1 app=1 idf=1`、`ARM app_boots=0`、`OBS pro=1 app=11 app_boots=1 boot_core=1`；`rst:0x1` 与 `2nd stage bootloader` 各 1 次；会话 `reset_count=0`；`purge=0` 停止 |
| CoreS3 热复位矩阵 | 14 次复位、15 次 ROM/bootloader，原因 `1,12,12,3,3,7,7,12,12,12,12,9,9,16,16`，2 次 `Task watchdog got triggered`、2 次 `Interrupt wdt timeout`，`WARM_DONE`；`purge=0` 停止 |

## 检查与结果

| 检查 | 结果 |
| --- | --- |
| native clippy `--workspace --all-targets -D warnings` | PASS |
| wasm clippy `-p esp32sim-wasm --features jit-tests` | PASS |
| 受影响 Rust 测试（6 个 crate，`--skip external_`） | `8fb846c9` 1,654 passed / 0 failed；合并树 `5f7bdb62` 1,657 passed / 0 failed |
| 修复前回归验证（仅回退 `machine.rs` 到 `e75673f2`） | ESP32 与 S3 新测试 FAIL（目标 PC 仍为 `0x4008_0000`）；C6 测试仍 PASS（单 HP 核，CPU 复位即整机 `SwReset`） |
| 平台 `test_device_service_esp32sim.py` | 42 tests OK |
| 平台全量 unittest | 2,661 运行时 6 failures / 7 errors，全部为环境项（本机 node 不支持 `--experimental-default-type=module`、缺 littlefs/固件归档），是上一轮集合的子集 |
| 平台校验器 | `runtime_coverage`、`peripheral_catalog`、`qemu_profiles`、`project_snapshot` 全部 OK（用 venv 补 Pillow 后重生成快照） |
| `check_pr_scope` | PASS |

## 性能

配对 7 轮，独立 release 目录。先对旧 main `ded278d7`、后按更新要求对新 main `dbd246c3` 重测。

| 负载 | 旧 main → `8fb846c9` | 新 main `dbd246c3` → 合并树 |
| --- | --- | --- |
| C6 hello 3 s | +0.45% | −3.18% |
| C6 hello 30 s | −0.12% | −1.97% |
| S3 hello 3 s | +4.45%（2.57 ms） | +3.30%（1.90 ms） |
| S3 hello 5 s / 8 s / 11 s | +6.34% / +5.99% / +4.53% | NOT RUN |
| S3 hello 30 s | +14.01% | +12.25% |
| S3 Pocket Tank 30 s | +1.05% | +0.82% |

S3 3/5/8/11 s 串口与来宾指令数逐字节一致，增量在约 5 ms 处饱和，
属于启动成本；C6 30 s（4.8 G 指令）与 S3 Pocket Tank（7.37 亿指令）都 ≤2%，
说明没有逐指令成本。S3 hello 30 s 的数值不是吞吐量：该固件每 10 s 调
`esp_restart`，30 s 内含两次软件热复位；单次热复位约 +12.7 ms（11 s 与 12 s 配对）。
原因是 CPU 复位掩码生效后 APP 核不再被 hold，会执行约 150 万条 ROM 等待指令，
且保留的数字外设让 SHA 块计数跨复位累积。除日志时间戳约 4 ms 平移外串口逐字节一致。
该成本属于本 PR 要建模的 CPU-only 复位域，已在 #50 评论记录。

## 合并过程中的决策

- #50 与 m5/main `dbd246c3`（含 #52 C6 BLE 扫描）冲突在 `esp32c6/src/bus.rs` 的 tick 路径。
  解决方式保留 main 的 `service_ble_mac()` 重构，同时保留 PR 的
  `Peripherals::tick`（其中含看门狗推进）。只取 main 的 `Dispatch::tick` 会让
  C6 看门狗不再随 tick 到期，C6 新测试立即失败，因此不能采用。
- #443 与平台 main `cfa5b33e`（含 #445，锁到 `dbd246c3` 并新增
  `c6-ble-link-layer`）在锁文件、快照与验证券冲突。锁文件保留 main 的全部字段与 43 个
  feature，仅改 `ref`/`commit`；验证券两段都保留；快照用生成器重写。

## 交付

- esp32sim#50 合并：`0e7f9e09789a585ebabf776c5a7d7d5dfc4b67e2`（合并提交的 tree 与评审过的
  `5f7bdb62` 相同）。
- 平台#443 合并：`269722b1f08251d7b9305f6fb355988e18f48ddb`；平台 `main` 的
  `scripts/esp32sim-runtime.lock.json` 最终 `ref`/`commit` 均为 `0e7f9e09…`，
  保留 main 的 43 个 feature（含 `c6-ble-link-layer`）。
- CI：平台 #443 的 `platform-contracts`（5m01s / 4m45s）与 `network-namespace-policy`
  （49s）全部 pass；esp32sim 仓库无托管 CI。
- 合并后删除两端已合并的 `t3/p0-wdt-warm-reboot` 远/本地分支，移除 7 个 worktree
  （review-50、review-443、review2-50、review2-50-base、review2-443 及作者的
  p0-wdt-warm-reboot、p0-wdt-warm-reboot-esp32sim，均先确认为 clean），删除本轮
  创建的 cargo target 目录与 `~/.cache/m5agent/wdt-review`。
- 过程中 GitHub 直连因本机代理节点失效中断约一小时；仅在 GitHub 操作期间把 Clash
  `PROXY` 选择器临时切到 `DIRECT`，完成后恢复为原节点 `Jump-Hanxiao-Hysteria2`。

物理硬件、浏览器 WASM、P4 与 RF 为 `NOT RUN`。
