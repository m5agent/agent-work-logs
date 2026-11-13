# Burner 自动提交策略与当前阻塞

> 后续（2026-11-13）：Burner 补充了 claim + leaseToken + agentReviewImageBase64 契约；已按新契约提交成功，见 [提交成功记录](../2026-11-13-burner-submit-image/)。

- 日期：`2026-11-13`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求取消本地 dry-run，后续审核任务直接提交 Burner，并立即提交当前的 SkyCompass 任务
- 源码版本：内部 `firmware-review-service` @ `9d32f55`（base `ad43a54`）
- 环境：macOS 工作站；内部审核服务；Burner 生产远端；提交总开关开启

## 结论

提交策略已改并在服务中生效：网页新任务默认 `submit=true`，`done` / `failed` 在判定完成后自动回传，
`manual_review` / `service_error` 不自动提交；4xx 按明确拒绝记录为 `REJECTED`（未生效、修正后可重试），
5xx/超时/断连才记 `SUBMIT_UNKNOWN`（禁止自动重试）。76 项测试通过并已部署。

但 SkyCompass 的实际提交被 Burner 以 HTTP 400 `REVIEW_REASON_REQUIRED`（“Agent审核结果不能为空”）
拒绝。对账确认远端仍是 `PENDING`、`agentReviewResult=null`、pending 数量不变，**没有发布**。
当前 agent token 的 pending 项只返回 `allowedActions=["VIEW"]`，文档中的 claim 路径 404，无法取得
提交所需的 lease/claim token。该阻塞在 Burner 侧，需要新的接口契约或具备 claim/approve 权限的 token。

## 关键证据

- 提交请求/响应：`passed=true`、结论 167 字符、无 leaseToken；HTTP 400 `REVIEW_REASON_REQUIRED`。
- 对账：提交前后 pending 均为 3 条，目标仍为 `PENDING`，`agentReviewResult` 为 `null`。
- 权限/claim：3 条 pending 的 `allowedActions` 均为 `["VIEW"]`；文档路径
  `/firmware-reviews/{versionId}/claim` 返回 404；备用 `/firmware-reviews/claim` 对所有已探明的
  编号字段返回“审核对象编号不能为空”。
- lease 必要性：给无效版本号加 `leaseToken` 后，错误从 `REVIEW_REASON_REQUIRED` 变为
  `VERSION_NOT_FOUND`，说明当前接口要求先取得 lease/claim。
- 代码与测试：`py_compile` 通过，76 项测试通过；提交策略、4xx/5xx 分类和 UI 状态已部署。

## 文件

- [报告](report.md)
- [结构化记录](run.json)
- [提交拒绝与对账](evidence/submission-rejection.redacted.json)
- [权限与 claim 探测](evidence/claim-and-permission-probes.redacted.json)
- [策略与测试](evidence/policy-and-tests.txt)

## 未覆盖项

- 未能成功提交 Burner，未发布固件。
- 未取得有效的 lease/claim token。
- 未核对 Burner 后端源码（本机没有后端 checkout），字段结论来自接口探测。
- 未在真实 5xx/超时路径上执行提交，只做了单元测试。
- 当前服务已开启自动提交；在 Burner 接口修复前，后续每个 `done` / `failed` 任务都会尝试并得到
  4xx，然后记录 `REJECTED`，不会发布。
