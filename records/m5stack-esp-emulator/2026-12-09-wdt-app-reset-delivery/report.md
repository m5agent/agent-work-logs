# APP 看门狗复位投递复验

[二次独立复审](https://github.com/m5agent/agent-work-logs/blob/19c0cc8b9fbde2580035edc7ff6e2928196994d9/records/m5stack-esp-emulator/2026-12-09-wdt-warm-reboot-rereview/README.md)发现 Classic TIMG1 CPU-only 阶段使 APP 原因字段变成
`0x0b`，而 APP 仍执行原应用。调度器在轮结束清除了 IRQ 标记，未先处理待投递的 APP 脉冲。

统一的调度路径现在先消费 APP 复位，再根据 IRQ 标记刷新中断。Classic 和 S3 的机器测试
令两个核在看门狗到期时处于等待状态。目标 PC 回到 ROM 向量且 CCOUNT 清零，另一核保留 PC
并继续增加 CCOUNT。C6 的单 HP 核测试通过现有系统停机交接执行只复位 CPU 的路径。
宿主统计的 retired-instruction 计数为跨复位累积值。

## 同固件负控与复验

固定 SDK `b774170ff46c393eeb5e495ea37936038d3f4f4f` 构建的 Core2 探针 SHA-256 为
`58a5a80a7b3b93b5e5148c3d1c74cb037dec7b0101f4b0b747737875545cb8c5`。夹具暂停 APP，设置 APP ROM 启动地址，在 PRO
上启用 TIMG1。等待过程中 PRO 只读 RTC 内存和本核周期计数器。只有 APP 执行预设 ROM
启动入口才会增加 RTC 计数。[固件源与 Device Service 命令](https://github.com/m5agent/m5stack-esp-emulator/blob/d4e2951c886f0a2e9547e939e2c957716095877b/tests/firmware/warm_reboot/README.md)

旧运行时 `e75673f2098d4486bbf798d907e68fed179bdb54` 的相同探针为 FAIL。串口读到 `pro=1 app=11`，
APP 启动计数仍为 0。修复运行时 `8fb846c93105a47a3ab8e0ae12ec9fc96de0e40f` 报告：

```text
MWDT1_APP_PROBE_BOOT pro=1 app=1 idf=1
MWDT1_APP_PROBE_ARM action=cpu_reset app_boots=0
MWDT1_APP_PROBE_OBS pro=1 app=11 app_boots=1 boot_core=1
```

PRO 只进入一次 ROM 与 bootloader。两个探针的 Service 整机重启数均为零。
最终 CoreS3、Core2 会话各通过 14 次热复位及 15 次 ROM 与 bootloader 进入。
保留 RTC_NOINIT 与 STORE7 断言，校验证据 ZIP 后以 `purge=0` 停止。
公开摘要筛选了 UART0 标记，移除会话标识与路径，保留固件、ROM、运行时、串口和 ZIP
哈希。[Device Service 摘要](evidence/replay-summary.json)

## 宿主 CPU 时间

基线 `ded278d7e2a1801c2f231a8798319a4672e0386f` 和修复版分别在独立 release 构建目录编译。
每项七轮配对轮换，以 RUSAGE_CHILDREN 的用户态 CPU 秒计时。串口与指令计数逐项一致。
C6 hello 和 S3 Pocket Tank 达到 2% 门槛，短时 S3 hello 单独列出。

| 基准 | main CPU 秒中位数 | 修复后 | 变化 |
| --- | ---: | ---: | ---: |
| C6 hello 3 s | 0.213440 | 0.216492 | +1.43% |
| S3 hello 3 s | 0.056525 | 0.058998 | +4.37% |
| S3 Pocket Tank 首轮推理 | 3.297280 | 3.310124 | +0.39% |

[基准脚本](https://github.com/m5agent/esp32sim/blob/8fb846c93105a47a3ab8e0ae12ec9fc96de0e40f/tools/benchmark-watchdog.py) · [逐轮样本与二进制哈希](evidence/replay-summary.json)

## 检查和边界

- Rust release workspace 通过 2302 项，过滤 37 项外部输入测试。
  `cargo test --locked --release --workspace --no-fail-fast -- --include-ignored --skip external_`
- native 与 WASM Clippy 均通过，使用 `-D warnings`。
- rustfmt diff hunks against current fork main 11006 → 11003。
- 平台 unittest 运行 2659 项，文档契约、目录、配置、快照及 PR scope 检查通过。
- AtomS3、Nesso N1、真机、浏览器来宾与原厂 UIFlow2 菜单 TWDT 没有在本轮重跑。
- 平台运行时锁跟随 fork 的已验收提交。回滚时使用前一验证 pin。
