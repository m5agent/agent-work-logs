# Burner 自动提交策略与当前阻塞 报告

## 背景

- 用户要求把“本地 dry-run · 未提交 Burner”的规则改为直接提交，后续任务都回传 Burner；
- 同时立即提交刚完成的 SkyCompass 任务；
- 原服务即使打开 `submit_enabled=true`，也只会在详情页出现手动按钮，且网页创建任务时
  `submit_requested` 被写死为 0，不具备自动提交能力。

## 结论

- 状态：`PARTIAL`。提交策略的代码、测试和部署完成；实际 Burner 提交被远端接口拒绝，未生效。
- 根因：当前 agent 提交接口要求 lease/claim token。缺少 lease 时返回
  `REVIEW_REASON_REQUIRED`（“Agent审核结果不能为空”），错误信息与真实原因不一致；
  文档中的 claim 路径返回 404，备用 claim 端点无法确定编号字段。pending 项的
  `allowedActions` 也从历史上的 `VIEW/APPROVE/REJECT` 变为只有 `VIEW`。
- 远端状态：提交前后 pending 数量均为 3，目标仍为 `PENDING`，`agentReviewResult` 为 `null`；
  没有发布、没有状态变更。
- 服务处理：该 400 被记为 `REJECTED`（明确未生效），不是 `SUBMIT_UNKNOWN`；修正请求后可重试。
  服务不会自动重复提交。

## 改动

- 网页新任务发送 `submit=true`；API 尊重请求中的 `submit`，不再写死为 false；
- 新增 `submit_by_default`、`auto_submit`、`auto_submit_statuses` 配置；
- worker 在任务完成后自动提交 `done` / `failed`；`manual_review` / `service_error` 不自动提交；
- 提交失败分类：
  - HTTP 4xx → `REJECTED`，记录状态码和响应体，允许修正后重试；
  - 5xx、超时、连接中断 → `UNKNOWN`，写 `submission-intent.json` 并禁止自动重试；
- 提交结论去掉“未提交 Burner”后缀；成功后在本地结论和 `review-report.json` 记录
  `SUBMITTED` 与 `afterStatus`；
- 详情页显示“已提交 Burner · afterStatus”，未提交任务保留手动按钮；
- 测试新增提交策略、自动提交门控和失败分类，共 76 项通过。

## 提交尝试与对账

```text
versionId = 2121061362412748802
passed = true
conclusion = 167 字符
leaseToken = 未提供
```

响应：

```json
{"code":400,"msg":"Agent审核结果不能为空","data":{"errorCode":"REVIEW_REASON_REQUIRED"}}
```

对账：

```text
提交前 pending = 3，目标 status = PENDING，agentReviewResult = null
提交后 pending = 3，目标 status = PENDING，agentReviewResult = null
服务 intent  = REJECTED / http_status 400 / applied false
```

## 权限与 claim 探测

- 3 条 pending 的 `allowedActions` 均为 `["VIEW"]`；2026-10-22 的实测曾为
  `["VIEW","APPROVE","REJECT"]`。
- 文档路径 `POST /firmware-reviews/{versionId}/claim` 对无效和真实 versionId 都返回
  `404 RESOURCE_NOT_FOUND`。
- 备用 `POST /firmware-reviews/claim` 存在，但对
  `versionId`、`firmwareId`、`firmwareVersionId`、`id`、`reviewId`、`firmwareReviewId`、
  `reviewObjectId`、`revisionId` 及多种 wrapper 都返回
  `400 FIRMWARE_PARAMETER_INVALID`（“审核对象编号不能为空”）。
- 给无效 versionId 加任意 `leaseToken` 后，错误变为 `VERSION_NOT_FOUND`，说明当前接口
  确实要求先取得 lease/claim，才能进入版本校验。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `py_compile` 与 76 项测试通过 |
| delivery | PASS | 提交 `9d32f55` 已推送；服务已部署并健康检查通过 |
| transport | FAIL | 提交请求被 Burner HTTP 400 拒绝 |
| remote_state | PASS | 提交前后 pending 数量、目标状态和 agentReviewResult 均未变 |
| submission | FAIL | 未提交成功；服务记 `REJECTED` |
| claim/lease | NOT RUN | 未能取得有效 lease/claim token |
| publication | NOT RUN | 未发布固件 |

## 验证边界

- 没有 Burner 后端源码或当前 OpenAPI；字段/租约结论来自接口探测，不是文档确认。
- 没有使用生产 token 进行多次真实提交；只有一次真实提交尝试，随后只使用无效版本号探测。
- 未验证 5xx/超时后的真实远端状态，仅验证了分类函数的单元测试。
- 当前自动提交处于开启状态；在接口修复前，后续任务会尝试并得到 4xx，不会发布，但会产生
  `submit_rejected` 记录。

## 下一步

1. 取得当前 Burner agent 提交契约（lease/claim 的获取方式与字段），或具备
   `APPROVE`/claim 权限的新 agent token；
2. 用同一份 payload 提交 SkyCompass，并回读 `beforeStatus/afterStatus`；
3. 成功后确认 pending 数量下降、目标不再为 PENDING；
4. 如果 Burner 侧短期无法恢复，暂时关闭 `auto_submit`，避免每个任务产生一条拒绝记录。

## 风险与回滚

- 当前服务已启用 `submit_enabled=true`、`submit_by_default=true`、`auto_submit=true`；
  4xx 不会改变远端状态，但会留下 `submission-intent.json` 的 `REJECTED` 记录。
- 回滚：关闭 `auto_submit` / `submit_enabled`，恢复服务备份的 `app.py`、`config.json` 和
  `web/index.html`，重启服务；本记录不涉及数据迁移，回滚不影响历史任务。
