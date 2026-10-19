# m5agent 统一看板：DOM 增量刷新

- 日期：`2026-10-19`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户现场反馈（5 秒轮询时整页闪动）
- 源码版本：`m5agent-dashboard @ f4bb0a86196695cf6de105f078d02a576fc30b3e`
- 环境：Apple Silicon 工程工作站、已安装 LaunchAgent、Chrome 实机页面

## 结论

看板不再在每次快照刷新时重写整块 `innerHTML`。设备、Agent、服务、任务、事件、指标和脉冲条现在
按稳定 key 做 DOM reconciliation，仅更新变化的属性和文本；机器人 SVG 只挂载一次。真实浏览器
连续刷新验证中，采样节点身份、滚动位置和展开状态均保持不变。

## 关键证据

- 单元与冒烟测试：`12 passed`。
- JavaScript 语法检查：通过。
- Overview：Agent、设备、服务、指标、ticker、机器人 SVG 节点均未重建。
- Agents：活动/最近会话节点未重建，`details` 保持展开。
- Hardware / Tasks / Services：采样节点未重建，滚动位置保持。
- 控制台错误：无。
- 截图：`evidence/dashboard-incremental-refresh.png`。

## 文件

- `report.md`：根因、实现和验证边界
- `run.json`：结构化记录
- `evidence/`：浏览器刷新对比、测试、截图和 commit 信息
- `patches/`：基于声明 base commit 的修复 patch

## 未覆盖项

- 未操作 M5Stack 硬件；本次只修改本机看板展示层。
- 未覆盖极旧浏览器；实现使用现代 DOM API，与当前看板既有运行环境一致。
