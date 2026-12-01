# 完整报告：最近 145 条审查复盘

## 1. 数据

窗口：2026-11-24 至 2026-12-01 13:50 +08:00，共 145 条。

| 状态 | 数量 |
| --- | --- |
| done | 45 |
| manual_review | 88 |
| failed | 6 |
| service_error | 6 |

按天：

| 日期 | 总数 | done | manual | failed |
| --- | --- | --- | --- | --- |
| 11-24 | 21 | 7 | 14 | 0 |
| 11-25 | 13 | 5 | 7 | 0 |
| 11-26 | 24 | 10 | 12 | 1 |
| 11-27 | 14 | 4 | 9 | 0 |
| 11-28 | 25 | 11 | 14 | 0 |
| 11-29 | 13 | 4 | 8 | 1 |
| 11-30 | 34 | 4 | 23 | 4 |
| 12-01 | 1 | 0 | 1 | 0 |

11-30 是最异常的一天：34 条里只有 4 条自动通过，23 条人工、4 条失败、3 条服务错误。

## 2. 人工构成

| 错误码 | 数量 | 性质 |
| --- | --- | --- |
| `E_INTERACTION_CLAIM_PARTIAL` | 37 | 输入计划/语义断言/显式 A/B |
| `E_SIM_APP_CRASH` | 11 | Interrupt WDT / core dump |
| `E_NO_SIM_PROFILE` | 10 | 新设备码/机型未映射 |
| `E_NETWORK_NO_ACTIVITY` | 9 | 核心网络未发起 Wi-Fi |
| `E_NO_FRAME` | 6 | 应用无首帧 |
| `E_EVIDENCE_UNAVAILABLE` | 5 | Tab5 无 ELF |
| `E_SIM_MODEL_GAP` | 4 | 模型缺口 |
| `E_APP_ONLY_UNSUPPORTED_DEVICE` | 3 | StickC Plus2 app-only 等 |
| `E_SIM_OBSERVATION_INCOMPLETE` | 2 | 会话未满 60 秒 |
| `E_NETWORK_FAILED` | 1 | 明确网络失败 |

failed 6：`E_APP_ONLY_TARGET_MISMATCH` 3、`E_CONTENT` 2、`E_STATIC` 1。

service_error 6：`E_SIM_STARTUP_TIMEOUT` 4、`E_SIM_STARTUP_FAILED` 2。

结论：网络人工只剩 10 条左右；**交互 37 + 模拟器崩溃 11 + 无档案 10 + 无首帧/模型 gap 10**
构成主要人工量。

## 3. 11-30 崩溃簇

7 条 `E_SIM_APP_CRASH`：

| 任务 | 固件 | 设备 | runtime | 崩溃 |
| --- | --- | --- | --- | --- |
| `job-2e46c6393097` | Geoputer | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-30630f87cd9b` | 空中飞鼠翻页笔 | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-af944e55cbc5` | META RADAR | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-df782119a492` | META RADAR | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-d333dea1f301` | META RADAR | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-56b424dd21e5` | Adversary (ADV) | Cardputer ADV | qemu-wifi/review-sta | 0.0 s |
| `job-b3fc932d236b` | Harmonica Coach | StackChan | qemu | 41.2 s |

共同串口：

```text
Guru Meditation Error: Core 0/1 panic'ed (Interrupt wdt timeout on CPU0/CPU1).
Re-entered core dump! Exception happened during core dump!
Rebooting...
```

多数 `elapsed_seconds=0.0`、`frame_bytes=174`。BIN 是 8 MB merged 镜像，
bootloader/分区表 valid，`source_format=merged`，不是 app-only 启动基底问题。

已提模拟器 issue #343，请模拟器侧先用同一批 BIN 复现并比较
`qemu-wifi/review-sta` 与无 Wi-Fi 的 `qemu` runtime。

## 4. 交互 37 条

典型：

- **CardputerScope**：Fn+1..4 semantic chord，`accepted=0`；Cardputer ADV 的 Fn/chord
  输入模型缺口，框架无法验证；
- **MidMod**：A/B/hold_a 都 changed，但 hold_a 没有 semantic assertion，按当前策略仍
  PARTIAL；这是刻意保留的“语义断言”要求，不是单纯的帧变化漏测；
- **META RADAR**：显式 A/B，A changed、B 无变化；exploratory 任意键判定只适用于
  **未声明** A/B 的探索输入，不覆盖显式声明；
- **PocketChat/ADVCapmod**：键盘输入 PASS，但 semantic/hold 或 B 未满足。

说明交互人工不是单一的解析 bug；一部分是输入模型缺口，一部分是语义验证策略，一部分是
应用自身在该屏幕不响应 B/hold。

## 5. 其他问题

- **无档案 10**：PaperColor ×2、PAPER ×2、TimerCam、Unit C6L ×2、Atom Series、
  ARDUINO_NESSO_N1 ×2。PaperColor/PaperMono/Nesso 映射已补；TimerCam、Unit C6L、
  原版 M5Paper 需模拟器机型；ATOM_SERIES 是泛化设备码，不能盲目映射。
- **Tab5 5**：`screenshot_requires_matching_elf`，需要模拟器无 ELF 取帧。
- **启动超时/失败 6**：StopWatch motonav、StackChan Community Suite、EDC Book 等；
  需要模拟器启动性能/模型排查。
- **无首帧 6**：mesh-rs、fotometro 等；已有 mesh-rs issue #324。
- **app-only target mismatch 3**：Idle_Stick Cardputer ADV、Eliza Neural OS 等，可能是
  16 MB 目标/8 MB 机型不匹配，需固件侧确认。

## 6. 本轮代码改动

- `DEVICE_MAP` 增加 `PAPER_MONO`、`PAPER_COLOR`、`M5STACK_PAPER_COLOR`、
  `ARDUINO_NESSO_N1`。
- `interaction_summary` 对未声明 A/B 的探索按键改为“任意响应即 PASS”，显式 A/B 仍要求
  全部响应。
- 测试：369 项通过。

这些改动只能减少少量人工；11-30 的主因是模拟器崩溃簇和输入/机型覆盖，不是审查框架单点。

## 7. 下一步

1. 模拟器 issue #343：优先修 Cardputer-ADV review-sta 启动 WDT；
2. Cardputer ADV Fn/chord 输入模型（CardputerScope）；
3. Tab5 无 ELF 取帧（5 条）；
4. Unit C6L / TimerCam / 原版 M5Paper 机型；
5. 核心网络 saved-network/setup（9 条）；
6. StackChan/StopWatch 启动超时。

## 8. 证据与限制

- 虚拟设备验证（saved-snapshot，`submit=false`）；无物理硬件复跑。
- 崩溃原因尚未由模拟器侧确认；issue #343 中明确写的是“请排查”，不是已定性的模拟器
  bug。
- 物理设备复跑、崩溃修复、Fn/chord/Tab5/机型均 `NOT RUN`。
