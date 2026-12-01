# 剩余人工复核的归因与优化路线

- 日期：`2026-12-01`
- 结果：`REVIEW`（归因与路线；未改变判定策略）
- 工作类型：`service_debug`（review / 规划）
- 问题来源：用户问“剩下这么多需要人工的固件，要怎么优化？模拟器还是审查流程？”
- 数据基线：最近 147 条任务（2026-11-24 至 12-01）
- 环境：macOS arm64；审查服务 esp32sim/review-sta；saved-snapshot；无真机

## 结论

**两边都要改，但优先级不同：**

1. **审查流程先改**：剩余 85 条人工里 **48 条是交互**，其中约 38 条是
   “语义断言/显式 A/B”策略，不是模拟器缺模型；
2. **模拟器并行补**：无档案 10、Tab5 5、模型 gap 4、app-only 3、Fn/chord 2、
   核心网络激活 9，这些是模拟器/机型能力；
3. **应用侧收尾**：8 条应用无可见响应、1 条 Gameboy 崩溃、1 条网络真实失败、
   7 条 failed（target mismatch/内容/静态）不是审查策略能解决的。

## 当前 147 条

| 状态 | 数量 |
| --- | --- |
| done | 53 |
| manual | 85 |
| failed | 7 |
| service_error | 1 |
| running | 1 |

人工构成：

| 类别 | 数量 | 主要归属 | 说明 |
| --- | --- | --- | --- |
| 交互 | **48** | 审查流程为主 | 19 语义断言、19 显式 A/B、8 应用无响应、2 Fn/chord |
| 无档案 | 10 | 模拟器 | Unit C6L ×2、PAPER ×2、TimerCam、Atom Series、PaperColor ×2、Nesso ×2 |
| 核心网络未活动 | 9 | 模拟器 + 审查流程 | CardOS ×2、Bruce、玄机OS、TouchFish、Camillia、SD Security、XuanjiOS EN、CrossPoint |
| Tab5 无 ELF | 5 | 模拟器 | `screenshot_requires_matching_elf` |
| 无首帧 | 2 | 应用/模拟器 | Harmonica、mesh-rs |
| 模型 gap | 4 | 模拟器 | 重复启动/模型未覆盖 |
| app-only 无基底 | 3 | 模拟器 | StickC Plus2/PaperS3 等 |
| 观察未完成 | 2 | 模拟器/服务 | 启动/停止边界 |
| 崩溃 | 1 | 应用/模拟器 | Gameboy Enhanced |
| 网络失败 | 1 | 应用 | 明确数据面失败 |

## 交互 48 的细分

| 子类 | 数量 | 建议 |
| --- | --- | --- |
| 语义断言（hold/chord 画面变化但无功能断言） | 19 | 若描述没有具体状态声明，可把“画面变化”记为输入响应，语义标 `NOT VERIFIED`；设置/安全类保留断言 |
| 显式 A/B 只响应一键 | 19 | 未声明 A/B 翻页/双键功能时，允许任一键响应并注明另一键未验证；真正 A/B 导航仍双键 |
| 应用无可见响应 | 8 | 逐个应用定位（MCCC/MeshCore/CardVault/CrossPoint 等） |
| Cardputer Fn/chord 输入不支持 | 2 | 模拟器补 Fn/chord 输入模型（CardputerScope/空中飞鼠） |

## 优化路线

### P0 审查流程（最快，约可清 20–25 条）

1. 把“输入响应”和“功能语义”拆成两个结果：
   - hold/chord/长按有画面变化 → `input PASS`，`semantic NOT VERIFIED`；
   - 只有描述明确声明“切页/切换模式/保存”等状态时，才要求断言。
2. 显式 A/B 但 `ab_navigation_required=false` 时，允许任一键响应；报告注明另一键未验证。
3. 可选网络分类补充 XuanjiOS EN/SD Security 等，减少不必要的核心网络人工。
4. 所有放宽都必须写入结论备注，不能静默当完整功能验证。

### P0 模拟器（并行，约可清 20–25 条）

1. Tab5 无 ELF 取帧（5 条）；
2. Unit C6L、TimerCam、原版 M5Paper 机型（约 6 条）；
3. Cardputer ADV Fn/chord 输入（2 条）；
4. StickC Plus2/PaperS3 app-only 启动基底（3 条）；
5. 核心网络 saved-network/setup（9 条，与审查流程共同）；
6. EDC Book 启动失败、Harmonica/mesh-rs 无首帧。

### P1 应用侧

- 8 条应用无可见响应需要作者确认 UI/交互；
- Gameboy Enhanced 崩溃、1 条网络真实失败；
- 7 条 failed 是 target mismatch/内容/静态，不应转人工。

## 建议

**先做审查流程的“输入响应 vs 语义断言”分流**，这是最大且不需要等模拟器的收益；
同时让模拟器补 Tab5/机型/Fn/网络激活。只改模拟器，48 条交互仍会人工；只改审查流程，
Tab5/机型/网络仍会人工。

## 文件

- `report.md`：完整归因、数据与分阶段计划
- `run.json`：结构化记录

## 未覆盖项

- 策略改动、模拟器机型/输入、应用修复：`NOT RUN`；
- 物理设备复跑：`NOT RUN`。
