# 完整报告：剩余人工复核归因与优化路线

## 1. 数据

最近 147 条（2026-11-24 至 12-01）：

| 状态 | 数量 |
| --- | --- |
| done | 53 |
| manual | 85 |
| failed | 7 |
| service_error | 1 |
| running | 1 |

## 2. 85 条人工构成

| 类别 | 数量 | 主要归属 |
| --- | --- | --- |
| 交互 | 48 | 审查流程为主 |
| 无档案 | 10 | 模拟器为主 |
| 核心网络未活动 | 9 | 模拟器 + 审查流程 |
| Tab5 无 ELF | 5 | 模拟器 |
| 无首帧 | 2 | 应用/模拟器 |
| 模型 gap | 4 | 模拟器 |
| app-only 无基底 | 3 | 模拟器 |
| 观察未完成 | 2 | 模拟器/服务 |
| 崩溃 | 1 | 应用/模拟器 |
| 网络失败 | 1 | 应用 |

## 3. 交互 48 的细分

用当前 review-report 的 `input_and_function`：

| 子类 | 数量 | 判定依据 |
| --- | --- | --- |
| 语义断言 | 19 | `semantic_input_status=PARTIAL`，有 hold/chord 画面变化但无 assertion |
| 显式 A/B 只一键响应 | 19 | `button_status=PARTIAL`，`required_buttons=[a,b]`，changed 只有 A 或部分 |
| 应用无可见响应 | 8 | accepted 有值但 changed=0，且无明确的 A/B/语义分类 |
| Fn/chord 输入不支持 | 2 | semantic input `accepted=0`，unsupported |

典型：

- AD Arcade ×4、MidMod、RC Throw Meter、PocketChat 等：hold/chord 已经改变画面，
  但缺少 semantic assertion；
- META RADAR、Geoputer、DeskFolio、StackChan 等：显式 A/B，B 无画面变化；
- MCCC/MeshCore/CardVault/CrossPoint：应用首屏没有可见响应；
- CardputerScope、空中飞鼠：Fn/chord 在模拟器输入模型里 accepted=0。

## 4. 无档案 10

| 设备码 | 数量 | 处理 |
| --- | --- | --- |
| PAPER | 2 | 原版 M5Paper 无模型；模拟器机型 |
| UNIT_C6L | 2 | 无 Unit C6L 模型；模拟器机型 |
| PAPER_COLOR | 2 | 映射已补，历史任务无缓存 BIN；未来可跑 |
| ARDUINO_NESSO_N1 | 2 | 映射已补，历史任务无缓存 BIN；未来可跑 |
| TIMERCAM | 1 | Unit CamS3-5MP 无模型；模拟器机型 |
| ATOM_SERIES | 1 | 泛化设备码；需具体机型或模拟器映射 |

结论：10 条里约 6 条是模拟器机型，4 条是映射/历史 BIN。

## 5. 核心网络 9

- CardOS-zh ×2、Bruce CN：核心网络，应用未发起 Wi-Fi；
- 玄机OS、XuanjiOS EN、SD Security：可能属于可选网络，分类需复核；
- TouchFish News、CrossPoint PaperDIY：核心网络阅读/同步；
- Camillia（Meshtastic）：LoRa 对端/外部依赖。

需要模拟器 saved-network/setup，以及审查流程把外部依赖/可选网络分流。

## 6. 优化优先级

### P0 审查流程（约 20–25 条）

1. **输入响应与语义断言分离**：
   - hold/chord 有画面变化 → `input PASS`，`semantic NOT VERIFIED`；
   - 只有描述明确声明状态变化时才要求 assertion。
2. **显式 A/B**：
   - `ab_navigation_required=false` 时允许任一键响应，结论注明另一键未验证；
   - 真正的 A/B 翻页/双键功能仍要求双键。
3. **可选网络分类**：补齐 XuanjiOS EN、SD Security 等。
4. 所有放宽都写结论备注，不能静默当完整功能验证。

### P0 模拟器（约 20–25 条）

1. Tab5 无 ELF 取帧（5）；
2. Unit C6L、TimerCam、M5Paper 机型（6）；
3. Cardputer ADV Fn/chord（2）；
4. StickC Plus2/PaperS3 app-only 基底（3）；
5. 核心网络 saved-network/setup（9，联合）；
6. EDC Book 启动、Harmonica/mesh-rs 无首帧。

### P1 应用侧

- 8 条无可见响应；
- Gameboy Enhanced 崩溃；
- 1 条网络真实失败；
- 7 条 failed（target mismatch/内容/静态）。

## 7. 只改一边会怎样

- **只改审查流程**：交互 48 里约 20–25 条可转，但 Tab5/机型/网络仍人工；
- **只改模拟器**：Tab5/机型/Fn/网络约 20–25 条可转，但交互语义/A-B 的 38 条仍人工；
- **两边都改**：预计剩余人工降到 20–30 条，主要是应用自身无响应/外部依赖/内容失败。

## 8. 建议

先落审查流程的“输入响应 vs 语义断言”分流（不需要等模拟器），同时让模拟器补
Tab5/机型/Fn/网络激活。不要把所有交互都简单放行——设置/安全类仍应保留断言。

## 9. 限制

- 本记录是归因和路线，不是已实施变更；
- 未做策略改动、模拟器机型/输入、应用修复；
- 物理设备复跑：`NOT RUN`。
