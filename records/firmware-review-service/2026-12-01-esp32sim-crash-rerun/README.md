# 9 条 WDT 崩溃任务在 esp32sim 全量复跑：5 条转 VERIFIED，0 条再崩溃

- 日期：`2026-12-01`
- 结果：`PASS`（崩溃簇消失；但交互/内容/启动失败仍在）
- 工作类型：`service_debug`
- 问题来源：用户指出审查服务仍用 QEMU，要求继续复跑，不等确认
- 源码版本：`firmware-review-service @ 65b2c60`；模拟器 issue
  [#343](https://github.com/m5agent/m5stack-esp-emulator/issues/343)
- 环境：macOS arm64；常驻审查服务；Device Service `esp32sim`；saved-snapshot
  `submit=false`；无真机

## 结论

切到 esp32sim 后，把之前 9 条 `E_SIM_APP_CRASH` 全部重跑：

| 结果 | 数量 |
| --- | --- |
| `done/SIM_VERIFIED` | **5** |
| `manual_review/E_INTERACTION_CLAIM_PARTIAL` | 3 |
| `failed/E_CONTENT_AGENT` | 1 |
| **再次 WDT 崩溃** | **0** |

其中 StickADV ×2、Focus Forest 直接 done；META RADAR ×2 还完成了
**同 guest Wi-Fi 数据面 PASS**；DeskFolio、空中飞鼠、META RADAR 一条剩交互；
Adversary 转内容失败。

再复跑 6 条启动超时/失败：

- Stopwatch motonav 转 **done**；
- CardVault、StackChan Community Suite ×2、MCCC 转交互；
- EDC Book 仍 `E_SIM_STARTUP_FAILED`（PaperS3/PaperMono）。

最近 146 条任务现在：

| 状态 | 数量 |
| --- | --- |
| done | **52** |
| manual | **86** |
| failed | 7 |
| service_error | **1** |

`E_SIM_APP_CRASH` 从 11 条降到 **0 条**；`E_SIM_STARTUP_TIMEOUT/FAILED` 从 6 条降到
1 条。说明用户指出的 esp32sim 后端切换是这批崩溃的关键修复。

## 最新人工构成

| 错误码 | 数量 |
| --- | --- |
| `E_INTERACTION_CLAIM_PARTIAL` | **45** |
| `E_NO_SIM_PROFILE` | 10 |
| `E_NETWORK_NO_ACTIVITY` | 9 |
| `E_NO_FRAME` | 7 |
| `E_EVIDENCE_UNAVAILABLE` | 5 |
| `E_SIM_MODEL_GAP` | 4 |
| `E_APP_ONLY_UNSUPPORTED_DEVICE` | 3 |
| `E_SIM_OBSERVATION_INCOMPLETE` | 2 |
| `E_NETWORK_FAILED` | 1 |

现在最大的人工来源是**交互 45 条**，不是网络、也不是崩溃。交互里包含：

- hold/长按/chord 需要 semantic assertion（策略要求，不只看帧变化）；
- CardputerScope 的 Fn+1..4 chord 在模拟器输入模型里 accepted=0；
- 显式 A/B 应用只响 A、不响 B；
- PaperS3 E-Ink 触摸/刷新时序；
- 应用自身在该屏幕不响应。

## 文件

- `report.md`：完整复跑表、统计和剩余项
- `run.json`：结构化记录
- `evidence/esp32sim-rerun-summary.json`：脱敏后的逐条结果

## 未覆盖项

- 交互 45 条的语义/输入模型修复：`NOT RUN`；
- 无档案 10（Unit C6L/TimerCam/Paper 等）：`NOT RUN`；
- Tab5 5 条无 ELF：`NOT RUN`；
- 核心网络 9 条 setup：`NOT RUN`；
- EDC Book 启动失败：`NOT RUN`；
- 物理设备复跑：`NOT RUN`。
