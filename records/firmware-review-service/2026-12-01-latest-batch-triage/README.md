# 最近 145 条审查复盘：人工主因已从网络转为模拟器崩溃与交互覆盖

- 日期：`2026-12-01`
- 结果：`PARTIAL`（补了 3 个映射 + 探索按键判定；崩溃簇已提模拟器 issue #343）
- 工作类型：`service_debug`
- 问题来源：用户反馈“最近几乎都需要人工审核”
- 源码版本：`firmware-review-service @ 180f373`；模拟器 issue
  [#343](https://github.com/m5agent/m5stack-esp-emulator/issues/343)
- 环境：macOS arm64；常驻审查服务；本机 Device Service 原生 QEMU；saved-snapshot
  复审 `submit=false`；无真机

## 结论

2026-11-24 至 12-01 共 **145 条**任务：

| 状态 | 数量 |
| --- | --- |
| `done/SIM_VERIFIED` | 45 |
| `manual_review/SIM_PARTIAL` | 88 |
| `failed` | 6 |
| `service_error` | 6 |

最近一天（11-30）34 条：**4 done / 23 manual / 4 failed / 3 service_error**，所以用户
看到“几乎都需要人工”是符合数据的。

但主因已经不是网络：

| 原因 | 数量 | 性质 |
| --- | --- | --- |
| `E_INTERACTION_CLAIM_PARTIAL` | 37 | 交互输入/语义断言/默认 A/B；框架策略 + 应用行为 |
| `E_SIM_APP_CRASH` | 11 | 启动阶段 Interrupt WDT / core dump；模拟器或应用 |
| `E_NO_SIM_PROFILE` | 10 | 新设备码/机型未映射：Nesso N1、Atom Series、Paper Mono/Color、Unit C6L、TimerCam 等 |
| `E_NETWORK_NO_ACTIVITY` | 9 | 核心网络应用未发起 Wi-Fi，需要配网/setup |
| `E_NO_FRAME` | 6 | 应用无首帧 |
| `E_EVIDENCE_UNAVAILABLE` | 5 | Tab5 无 ELF |
| `E_SIM_MODEL_GAP` | 4 | 模拟器模型缺口 |
| 启动超时/失败 | 6 | service_error：StopWatch/StackChan/EDC Book 等 |
| app-only / 内容 / 静态 | 6 | target mismatch、unsupported、内容/静态失败 |
| 观察未完成 / 其他 | 2+1 | 会话未满 60 秒、网络失败 |

网络人工只剩 9 条 no-activity + 1 条 failed，约 11% 的人工；说明上一轮的
`review-sta` + 可选网络策略已经生效。

## 最新批次的突出问题

11-30 有 **7 条 `E_SIM_APP_CRASH`**：

- Geoputer、空中飞鼠翻页笔、META RADAR ×3、Adversary (Cardputer ADV)：
  `qemu-wifi/review-sta`，多数 **0.0 s** 就记录到
  `Interrupt wdt timeout on CPU0/CPU1`、`Re-entered core dump`、174 B 黑帧；
- Harmonica Coach（StackChan）：`qemu`，41.2 s 崩溃。

这些 BIN 都是 8 MB merged 镜像，bootloader/分区表 valid，不是 app-only 启动基底问题。
多个不同作者的 Cardputer ADV 应用在同一窗口出现相同 WDT signature，已提请模拟器侧
排查（issue #343），不能直接归因于固件。

另外：

- CardputerScope 的 Fn+1..4 semantic chord **accepted=0**，是 Cardputer ADV Fn/chord
  输入模型缺口；框架无法验证。
- MidMod hold_a 有画面变化但无 semantic assertion，按当前策略仍 PARTIAL；这是刻意保留的
  语义验证要求，不是单纯漏测。
- META RADAR 声明了 A/B，B 无画面变化；exploratory 任意键判定只对“未声明 A/B”的探索
  输入生效，不覆盖显式 A/B 声明。

## 已修改

- `DEVICE_MAP` 增加：
  - `PAPER_MONO` → `papermono`；
  - `PAPER_COLOR` / `M5STACK_PAPER_COLOR` → `papercolor`；
  - `ARDUINO_NESSO_N1` → `nesso-n1`。
- `interaction_summary`：未声明 A/B、仅探索性按键时，任意一个按键响应即可 PASS；显式
  声明的 A/B 仍要求全部响应。
- 测试：`python3 -m unittest discover -s tests -v`，**369 项通过**。
- 模拟器 issue #343：Cardputer-ADV review-sta 启动 0s WDT/core dump 簇。

## 文件

- `report.md`：完整分布、崩溃证据、代码位置与下一步
- `run.json`：结构化记录
- `evidence/latest-batch-summary.json`：脱敏后的统计与任务列表

## 未覆盖项

- WDT 崩溃簇修复：`NOT RUN`（模拟器 issue #343）。
- CardputerScope Fn/chord 输入：`NOT RUN`（模拟器输入模型）。
- Tab5 无 ELF 取帧、Unit C6L/TimerCam/原版 M5Paper 机型：`NOT RUN`。
- 核心网络 saved-network/setup：`NOT RUN`。
- 物理设备复跑：`NOT RUN`。
