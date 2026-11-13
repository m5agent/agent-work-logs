# 固件审查服务切换到 DSH 无头执行器

- 日期：`2026-11-13`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求把审核执行器从 Codex 直接切换为 DSH，模型使用 DSH 配置，执行要求保持不变
- 源码版本：内部 `firmware-review-service` @ `ad43a54`（base `6104191`）
- 环境：macOS 工作站；DeepSeek Harness `0.2.2-rc.2`；headless profile；`deepseek-official` / `deepseek-flash`；`reasoningEffort=max`；只读沙箱；无审批；Burner 提交关闭

## 结论

固件内容审查子进程已从 `codex exec` 切换为 DSH 的 one-shot `headless` 会话。审核提示词、
PASS/FAIL/MANUAL 契约、只读边界、3 次上限重试、证据保存，以及后续静态与虚拟设备流水线均保持不变；
模型路由、provider、推理强度与 API 凭据由 DSH 的 patch overlay 和凭据库持有，服务本身不传
模型名或密钥。

真实模型执行覆盖 PASS、FAIL、MANUAL 三种判定；一次 CORE2 已保存快照端到端复审判定为
`SIM_VERIFIED`（虚拟烧录 + 启动 + 60.1 秒观察），内容检查由 DSH 完成。没有执行 Burner 提交。

## 关键证据

- 构建与单元测试：`py_compile` 通过，66 项测试通过（其中 DSH 执行器专项 13 项）。
- 真实模型执行：部署配置下三次未 mock 调用，分别得到 PASS / FAIL / MANUAL，均返回合法 JSON。
- 端到端：`job-1b4dc8858754`，CORE2 快照，`SIM_VERIFIED`，耗时 111.5 秒；内容判定
  `PASS`（executor=`dsh`），虚拟观察 60.07 秒、13 次采样、触摸 PASS。
- 部署：服务重启后健康检查通过；25 条历史任务原地迁移到 `agent_*` 字段，历史 token 保留。

## 文件

- [报告](report.md)
- [结构化记录](run.json)
- [单元与静态检查](evidence/unit-and-static-checks.txt)
- [真实模型判定](evidence/dsh-content-review-runs.redacted.json)
- [DSH 会话路由与隔离](evidence/dsh-session-isolation.redacted.json)
- [端到端审查摘要](evidence/end-to-end-review.redacted.json)
- [部署与迁移摘要](evidence/deployment-and-migration.redacted.json)

## 未覆盖项

- 没有对实时待审队列中的固件执行 DSH 审查（端到端使用已保存快照）。
- 没有真机验证；`visual_or_physical` 为 `NOT RUN`，端到端任务中的按键与交互语义也是 `NOT RUN`。
- 没有在浏览器中点击新控制台，仅核对服务返回的页面包含新字段与标签。
- 没有提交 Burner，`submit_enabled=false`。
- 模型判定只采样三次，不能证明所有输入分布下的稳定性。
