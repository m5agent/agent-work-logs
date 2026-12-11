# NanoC6 COEX R2 独立复核

**Virtual-device validation。** [esp32sim #74](https://github.com/m5agent/esp32sim/pull/74) 和
[平台 #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477) 的固定负载，
在 `replay.py` 的 UDP 门槛中要求全部 600 个请求到达 TX DMA。来宾提交返回成功
600 次，双路、重叠相位及分时对照均只见 598 笔 TX DMA 和回复。复核结论为
门槛 FAIL，保留两条 PR 和 R2 的 OPEN 状态。

## 源码复核与小修

- COEX trace 记录一次既有 MMIO 读写的值。Wi-Fi trace 复用 TX/RX 已有的
  来宾微秒时钟，原描述符及调度逻辑的顺序保持一致。
  [periph.rs](https://github.com/m5agent/esp32sim/blob/64da7b96b7391d624fbf8e124cf9115179173104/esp32c6/src/periph.rs#L720) ·
  [bus.rs](https://github.com/m5agent/esp32sim/blob/64da7b96b7391d624fbf8e124cf9115179173104/esp32c6/src/bus.rs#L436)
- ATT 按句柄读写是原生 CLI 的中央节点脚本输入。现有单请求串行化测试新增
  写入在途和确认后的待处理计数断言，结束时的计数现包含 ATT Write Request。
  [ble_air.rs](https://github.com/m5agent/esp32sim/blob/64da7b96b7391d624fbf8e124cf9115179173104/esp32c6/src/ble_air.rs#L324) ·
  [ble_mac.rs](https://github.com/m5agent/esp32sim/blob/64da7b96b7391d624fbf8e124cf9115179173104/esp32c6/src/ble_mac.rs#L282)
- 平台锁随候选更新，登记软件共存发送积压。把 Wi-Fi 的 DMA 点和 BLE PDU
  区间对齐只用于测量交叠。保留到期参考和 PHY grant/release 的未决验证。
  [缺口登记](https://github.com/m5agent/m5stack-esp-emulator/blob/ebecb8a25a566475f71f6f23826065c6bdd68437/docs/runtime-model-gap-register.md#runtime-02c6-zigbee802154-身份与生命周期)

## 598/600 与 RTT

第一个分时 TX 间隙在来宾 4,045,839 至 4,105,897 µs。来宾在间隙内继续执行
`ppTxPkt`。固定 ELF 在 `0x420e17d2` 对应的分支把提交的帧存入软件队列，
随后的硬件描述符呈成批补发。间隙前段观察到
`pm_coex_slice_timeout_process`，分时的首次 BLE 数据 PDU 晚于这一窗口。
来宾周期性排队发生在 TX DMA 前。598 笔已进入 Ethernet pcap 的请求全部收到回复，
两个未进入 TX DMA 的事务从零起算为 598、599。分时 pcap RTT p95 为 336 µs，
来宾 RTT p95 为 51,217 µs。

使用同一 R2 镜像、虚拟 AP 和来宾 BLE 广播，关闭虚拟中央的连接及主动扫描。
在基线 `34b906aac13746f58440e2ad27d3a2b67a12da5c`、候选关闭追踪和候选开启
追踪的三次 12 来宾秒运行中，串口哈希和 pcap 哈希分别完全一致。各轮都出现
相同 598/600 和 RTT 分布。这个对照把延迟定位在既有来宾 Wi-Fi 软件共存
发送路径，范围早于虚拟中央连接事件及受限 AP 收包。

ESP-IDF v5.5.5 描述了百毫秒级的已连接共存周期。现有虚拟结果仅量化
该固件和模型的排队。用同镜像对照真机 STA 单路、BLE 广播和 BLE 已连接，
核对 Wi-Fi 电源／TSF 块 `0x600AD000` 在软件时片计算期间的回读及尾包出队。
[ESP-IDF v5.5.5 C6 COEX](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32c6/api-guides/coexist.html)

## 执行和复现

- NanoC6 R2 镜像 `ecb06663f0e24b9cee8b139a579207ad253bd54ae87f042412c112d664f6e868`，
  ELF `bacb997bc982bf27e7b6268b3694d733abeb1572e5187e4aa6c4917bbc708ebf`，
  C6 ROM `788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551`。
- 从锁提交构建原生运行时，C6 CLI SHA-256
  `4e0a7b39929cbbc008c9a350fd8bf322d97ffc51952bed20275b79f0cf680d29`，P4 CLI
  `e8ad097e4407a0c2e4225699dea46f4af65e084f9401532a99dd5943737ca469`。
- 用 [固定负载](https://github.com/m5agent/m5stack-esp-emulator/tree/ebecb8a25a566475f71f6f23826065c6bdd68437/tests/firmware/c6_coex/r2)
  的 `replay.py` 依次执行 `dual`、`aligned`、`wifi-only`、`separated`
  和 `timer`。隔离服务复用 `actions(mode)`，仅在测试启动钩中给同一原生运行时
  添加 `--elf`、`--script`、`--debug coex,wifi-frames` 及函数追踪。HTTP 轮询使用
  USB 串口和 BLE QOM。ZIP 中的 UART0、运行时 trace 和 pcap 绑定同一租约，
  随后以 `purge=0` 停止。
- 首轮 R2 观察器将 ZIP 内的 UART0 文件名误用为 HTTP 串口通道名。API 返回 400，
  因此首轮保留为采集 FAIL，原租约日志和 pcap 保留，数据复跑使用正确通道。
  隔离验证脚本的首轮更新还中断了后续 NanoC6 加密和 Tab5 分支，须以新租约补跑。
- BLE 关闭的 10 秒 hello 基准按基线／候选交替采样三次。C6、C3 和 S3 的
  指令数、周期数和串口输出相同。

Rust 执行 `cargo test --locked --release --workspace -- --include-ignored --skip external_`、
workspace native Clippy 和 wasm32 Clippy，均按项目共享重载锁执行。平台以
Python 3.12 和 Node 22 执行全量 unittest、`npm run --prefix platform/tests test:contracts`、
四项校验、`git diff --check` 和 `check_pr_scope.py`。
[执行状态](run.json) · [各用例证据](evidence/results-summary.json)

## 独立服务结果

| 负载 | TX DMA／来宾提交 | UDP 回包 | 来宾 RTT 中位／p95（µs） | BLE PDU 内的 TX／RX DMA 点 |
| --- | ---: | ---: | ---: | ---: |
| 双路 | 598/600 | 598 | 10,253.5 / 51,216 | 0 / 0 |
| 重叠相位 | 598/600 | 598 | 10,255 / 51,216 | 33 / 33 |
| Wi-Fi 单路 | 600/600 | 600 | 260 / 264 | 0 / 0 |
| 分时 | 598/600 | 598 | 10,255 / 51,217 | 0 / 1 |

有 BLE 连接的三组各取得 20/20 ATT 读取及 50 条通知。重叠相位的
33 个 RX 点由 32 个 DNS 回包和一个 beacon 组成。分时首次 BLE 数据
PDU 为 7,330,489 µs，晚于 UDP 测量窗口。定时器 5,120 / 20,480 µs
装载读回 4,096 / 16,384 ticks。两次未取消试验分别保持 29,158 和
28,999 µs，未见到期动作。第三次实测 1,001 µs 后取消，读回 `+08/+0C = 0/1`。
INTMTX 源 8 仅见启动清零。

- R1 共存及两组单路对照 PASS，固件
  `eefdd3d44e238f3c95d776a7a4b4af94ac6cf573cc041184e0c99fc811d705ff`。
- NanoC6 加密 ATT 读取和错 LTK 拒绝各 PASS，固件
  `f862f4a370b9a71d9e329ca64efc568aef9ea075908a0e9137cae44d259cdeb5`。
- Tab5 官方 ESP-Hosted 2.12.6 从机与 NimBLE 主机探针 PASS，
  主机固件 `011e18e8b3a34d887d87c9d47357fc451c9ebc4e3d038912db7d5785801ecc20`，
  两次 ATT 均读取 `00`，连接保持 60.270 来宾秒。
- 在已连接的 NanoC6 上从 CLI 发出 CCCD 写入并在确认前结束，
  实测输出 `[ble] 1 command(s) still pending at end of run`。
- Fork release 全量 2,362 项通过，原生和 WASM Clippy 通过。
  平台全量 2,701 项中 11 项跳过，38 个 Node 22 契约及四项校验通过。
  审查提交的文档定向测试、差异与 PR 范围检查也通过。

## 边界

真机和物理 RF、浏览器 R2 来宾、源 8 的 pending/投递/应答及线上部署为 NOT RUN。
COEX 定时器到期动作、Wi-Fi 占用时长和 TX 排队的真机时序尚缺可执行参考。
候选分支的小修可独立回退。合并和 milestone 标签保持待定。
