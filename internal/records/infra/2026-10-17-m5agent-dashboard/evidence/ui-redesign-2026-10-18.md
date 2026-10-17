# 看板 UI 改版（展览向）— 2026-10-18

- 触发：用户反馈"界面干净但有点丑，希望更现代、有展览性质，细节不必全部显示"
- 代码提交：`645356c`
- 范围：仅前端样式与渲染层（+ 设备事件标签增强），数据模型与后端接口不变

## 改版方向

| 维度 | 旧版 | 新版 |
| --- | --- | --- |
| 视觉 | 深色控制台、密集列表 | 电影感深色底 + 光晕 + 玻璃卡片 + 大字号 |
| 信息密度 | 表格/行内细粒度字段 | 首屏只保留结论级指标；细节留在各子页面 |
| 硬件 | 列表 + 多字段 | 设备墙：大名称 + 状态灯 + Idle/In use + target |
| Agent | 行式列表（含 pid/cwd） | 卡片 + 来源标签 + 运行时长；移除 pid/cwd |
| 服务 | 含版本/延迟/详情 | ONLINE/STANDBY 极简列表 |
| 事件 | 原始事件流（含串口分片） | 高信号单行 ticker + 去重后的最近信号 |

## 具体改动

- 重写 `styles.css`：径向光晕、玻璃拟态面板、52px 指标数字、胶囊导航、状态呼吸灯、悬浮位移
- 重写五个页面骨架：Overview / Hardware Fleet / Task Stream / Agent Activity / Service Fleet
- `app.js`：移除细粒度字段渲染；新增设备墙、agent 卡片、recent sessions 迷你列表、ticker
- 事件去重：同一 message 只保留最新一条，避免重复 `node.registered`
- 事件增强：相机事件显示帧大小（如 `20380 B frame`）
- 版本化静态资源（`?v=20261018e`）避免浏览器缓存旧样式

## 验证

- 页面：Overview / Hardware / Agents 截图见同目录
- 服务：LaunchAgent 重启后 running，`/api/snapshot` 正常
- 数据：5/5 设备在线、1 个企微 agent、7 个服务条目（5 up + 2 standby）

## 第二版（同日）：动效 + 忙碌态

代码提交：`21e89d5`

- 动效层：背景光晕缓慢漂移、12 小时活动脉冲条、指标数字滚动、Agents 卡片 sparkline、
  忙碌设备 conic-gradient 旋转环、LIVE 三点打字动画、ticker 扫光、卡片错峰入场。
- **忙碌态预览**：页面右上角 `preview busy` → `?demo=1`，加载 `demo-snapshot.json`
  （4 agents / 3 台设备忙碌 / 4 个活跃任务），带 `DEMO DATA` 徽标，可一键回 live。
- **真实忙碌态截图**：临时启动 3 个真实 `codex exec` 会话（`sleep 300`）+
  当前企微会话，共 4 个 agent 同时出现在看板上；截取后已清理临时会话。
- 顺带修复 agent 识别：忽略仅在命令行里包含 "codex exec" 的 shell 进程，
  并对 node wrapper / vendored binary 去重（之前会重复计数）。

截图：
- `ui-busy-live-2026-10-18.png`：真实 4 agent 忙碌态
- `ui-busy-demo-2026-10-18.png`：演示忙碌态（3 台设备占用、4 个任务）
