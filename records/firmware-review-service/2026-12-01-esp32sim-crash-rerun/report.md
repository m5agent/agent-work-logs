# 完整报告：esp32sim 崩溃任务全量复跑

## 1. 背景

上一轮发现审查服务仍在显式请求 QEMU，而设备已默认 esp32sim。修正后端选择后
（`65b2c60`），把 9 条 `E_SIM_APP_CRASH` 和 6 条启动失败任务全部重跑。

## 2. 9 条崩溃任务结果

| 任务 | 固件 | 原结果 | esp32sim 结果 |
| --- | --- | --- | --- |
| `job-99861d0efaad` | StickADV | E_SIM_APP_CRASH | **done/SIM_VERIFIED** |
| `job-280d20633f28` | StickADV | E_SIM_APP_CRASH | **done/SIM_VERIFIED** |
| `job-5df7dd69b3ad` | Focus Forest | E_SIM_APP_CRASH | **done/SIM_VERIFIED** |
| `job-df782119a492` | META RADAR | E_SIM_APP_CRASH | **done/SIM_VERIFIED**，网络 `PASS（同 guest 夹具数据面）` |
| `job-d333dea1f301` | META RADAR | E_SIM_APP_CRASH | **done/SIM_VERIFIED**，网络 `PASS（同 guest 夹具数据面）` |
| `job-280accbcc980` | DeskFolio | E_SIM_APP_CRASH | E_INTERACTION_CLAIM_PARTIAL，无 WDT |
| `job-30630f87cd9b` | 空中飞鼠翻页笔 | E_SIM_APP_CRASH | E_INTERACTION_CLAIM_PARTIAL，无 WDT |
| `job-af944e55cbc5` | META RADAR | E_SIM_APP_CRASH | E_INTERACTION_CLAIM_PARTIAL，无 WDT |
| `job-56b424dd21e5` | Adversary (ADV) | E_SIM_APP_CRASH | E_CONTENT_AGENT，无 WDT |

统计：**5 done、3 interaction、1 content fail、0 WDT**。

其中 META RADAR 的两条不仅不再崩溃，还在 esp32sim 上跑通了
review-sta 的同 guest Wi-Fi 夹具数据面（DHCP/HTTP 等断言 PASS）。

## 3. 6 条启动失败任务

| 任务 | 固件 | 原结果 | 复跑结果 |
| --- | --- | --- | --- |
| `job-5f29f463c711` | Stopwatch motonav | E_SIM_STARTUP_TIMEOUT | **done** |
| `job-afe73d165de2` | CardVault | E_SIM_STARTUP_FAILED | E_INTERACTION_CLAIM_PARTIAL |
| `job-7dff764c9a90` | MCCC | E_SIM_STARTUP_TIMEOUT | E_INTERACTION_CLAIM_PARTIAL |
| `job-c9832b6afd62` | StackChan Community Suite | E_SIM_STARTUP_TIMEOUT | E_INTERACTION_CLAIM_PARTIAL |
| `job-e8e6f743092a` | StackChan Community Suite | E_SIM_STARTUP_TIMEOUT | E_INTERACTION_CLAIM_PARTIAL |
| `job-8fe432ca3b00` | EDC Book | E_SIM_STARTUP_FAILED | E_SIM_STARTUP_FAILED |

启动超时/失败从 6 条降到 1 条；EDC Book（PaperS3/PaperMono）仍需模型侧排查。

## 4. 最新统计

窗口 2026-11-24 至 12-01，共 146 条：

| 状态 | 数量 |
| --- | --- |
| done | 52 |
| manual | 86 |
| failed | 7 |
| service_error | 1 |

错误码：

| 错误码 | 数量 |
| --- | --- |
| `E_INTERACTION_CLAIM_PARTIAL` | 45 |
| `E_NO_SIM_PROFILE` | 10 |
| `E_NETWORK_NO_ACTIVITY` | 9 |
| `E_NO_FRAME` | 7 |
| `E_EVIDENCE_UNAVAILABLE` | 5 |
| `E_SIM_MODEL_GAP` | 4 |
| `E_APP_ONLY_UNSUPPORTED_DEVICE` | 3 |
| `E_SIM_OBSERVATION_INCOMPLETE` | 2 |
| `E_NETWORK_FAILED` | 1 |

`E_SIM_APP_CRASH` 已从 11 降到 **0**。

## 5. 现在的主因

**交互 45 条**是最大人工来源，包含：

1. 声明的 hold/长按/chord 需要 semantic assertion，帧变化不足以 PASS（策略）；
2. CardputerScope 的 Fn+1..4 chord 在模拟器输入模型里 `accepted=0`；
3. 显式 A/B 应用只响应 A，B 无画面变化；
4. PaperS3 E-Ink 触摸/刷新时序；
5. 应用自身在当前屏幕不响应。

这不是单一框架 bug；一部分需要模拟器输入模型（Fn/chord），一部分需要应用级断言，
一部分是应用行为。

## 6. 关联

- 后端切换记录：
  `records/firmware-review-service/2026-12-01-esp32sim-backend-switch/`
- 模拟器 issue #343：
  <https://github.com/m5agent/m5stack-esp-emulator/issues/343#issuecomment-7302847926>

## 7. 剩余项

- 交互 45 条：`NOT RUN`；
- 无档案 10、Tab5 5、无首帧 7、核心网络 9、EDC Book 启动失败：`NOT RUN`；
- 物理设备复跑：`NOT RUN`。

## 8. 继续复跑：7 条无首帧任务

| 任务 | 固件 | esp32sim 结果 |
| --- | --- | --- |
| `job-656fbeafd125` | StackChan 川剧变脸 | **done/SIM_VERIFIED** |
| `job-a709b2ca44b7` | Star Touchpad | E_INTERACTION_CLAIM_PARTIAL |
| `job-58f87aaff47d` | Star Touchpad | E_INTERACTION_CLAIM_PARTIAL |
| `job-8caa9a1606c2` | fotometro-m5 | E_INTERACTION_CLAIM_PARTIAL |
| `job-b3fc932d236b` | Harmonica Coach | E_NO_FRAME |
| `job-681e09cb97f5` | mesh-rs | E_NO_FRAME（已知 #324） |
| `job-de5df553db65` | Gameboy Enhanced | E_SIM_APP_CRASH |

无首帧从 7 降到 2；新增 1 条 done。Gameboy Enhanced 在 esp32sim 上仍崩溃，
需要按应用单独定位，不能继续归因于 QEMU 后端。

当前最近 147 条：done 53、manual 85、failed 7、service_error 1、running 1；
最大人工来源是 `E_INTERACTION_CLAIM_PARTIAL` 48 条。
