# 本机实际 serving tree 修正报告

## 事故与确认错误

用户在已知实际服务页面仍看到旧界面。前次交付已核主源码 checkout 的 commit、clean状态和资产哈希，
但未沿实际 HTTP 服务反查进程工作目录，也未用原页面资产回读闭环。
将“主源码目录已更新”当成了本机运行服务已交付的充分条件，这是本次完成确认错误。

HTTP 先验记录仍为旧 HTML 15,139字节、摘要前缀3a5433，旧主脚本55,713字节、摘要前缀0d4fd；
主目录已是082，而实际进程的工作目录来自另一份 detached b41 checkout。
该目录 tracked 内容干净，仅有未跟踪终端日志，不能覆盖或删除用户日志。

## 修正动作与保护

先确认旧提交是目标提交的祖先，tracked 内容无修改，并审查服务接口差异，再仅对实际 serving checkout执行快进。
不结束、不重启或替换原服务进程，不改认证配置，不删除日志或子进程。
实际进程身份、启动时间、命令、日志 inode及子进程均保持；所有唯一标识仅留在未归档的操作证据中。
本记录不保存端点、端口、宿主绝对路径、原始进程号或认证值。

随后用原用户页面重新 GET四个实际资产：新HTML 16,958字节，主脚本71,711字节，
adapter与Unit装配模块均逐字匹配已验源码。文件更新后，静态处理器读回了新字节；
这不意味着旧进程已经重新加载Python后端模块，不替代后端功能或guest验收。

## 浏览器验收

新的浏览器fresh context打开原服务实际页面，标题为“M5Stack Simulator · 设备编程工作台”，
主句为“连接、编程、运行，在一个工作台。”；编辑器可见，Unit选择器8个，会话区1个。
page_errors与api_writes均为空，guest_started=false，浏览器最终关闭。
没有携带控制认证值、写入API或创建guest，仅证明原服务页面的实际渲染和入口已更新。

## 先前公开记录措辞审查

[已发布交付记录](https://github.com/m5agent/agent-work-logs/blob/8354642199194f6cecf3fe815342bbc1ff7129ac/records/esp-emulator/2026-11-05-unified-web-workbench/followups/2026-11-05-pr168-delivery/report.md)
仅在第38–39行描述“本机原主目录”的快进、clean和源码摘要；结构化字段名为 `local_source_update`。
公开HTTP和guest通过项明确指生产HTTPS资产回读与CoreS3线上运行，没有声称用户活动服务已完成HTTP验证。
因此当前不需公开事实纠正；本次仅在内部补充未完成的服务入口验收和操作误判，不修改公开子集或发外部评论。

## 状态与边界

| 层级 | 状态 | 范围 |
| --- | --- | --- |
| 原URL旧资产复现 | PASS | 旧HTML/JS身份与主checkout不一致 |
| serving checkout修正 | PASS | 祖先/clean检查后快进；无新产品代码 |
| 原URL四资产读回 | PASS | 与qualified新源码逐字匹配 |
| 只读新页面 | PASS | 原页面新标题、编辑器、Unit选择器和会话区；无错误或写入 |
| guest/后端新行为 | NOT RUN | 未运行固件或写入API |

这是部署来源对账修正；既有PR、CI、Pages或guest结果保持各自原来的范围。

浏览器结果333字节/SHA `2292763173af8115e9a7abb3acfe1c25dd6dfbc8ef1f5095b6e2d7fbe7c075f3`逐字归档；
原操作before/after JSON与截图仅保留字节数/SHA，不复制环境标识或原始日志。
此前独立专用服务上的native guest PASS不被移用于这个原用户进程。
