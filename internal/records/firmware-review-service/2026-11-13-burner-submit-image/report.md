# Burner 审核提交成功（claim + lease + 审查图片） 报告

## 背景

上一轮提交被 Burner 以 HTTP 400 `REVIEW_REASON_REQUIRED` 拒绝。2026-11-13 的新对接文档补充了：

- 提交前必须 `claim(subjectId, owner)`，使用返回的一次性 `leaseToken`；
- 提交体支持 `idempotencyKey`；
- 新增 `agentReviewImageBase64`：实机运行截图直接随提交体发送，支持 PNG/JPEG/WebP，
  解码后最大 5MB，服务端上传 OSS；
- `passed=true` 的固件版本通常从 `PENDING` 变为 `PUBLISHED`。

本记录完成该契约的接入，并实际提交 SkyCompass。

## 改动

- `claim_review`：调用 `POST /agent-review/firmware-reviews/claim`，请求体
  `{subjectId, owner}`；只把 token 保存在内存，不写日志、意图文件或数据库；
- `submit_job`：在提交前即时 claim，取 5 分钟租约；claim 失败或 409 不提交，记
  `claim_failed`；
- 提交体加入 `leaseToken` 和稳定的 `idempotencyKey`（由 job/version/SHA-256 派生）；
- `agent_review_image`：优先选最后一张输入后的 `interaction-*.png`（排除 `-first`），
  否则 `frame.png`；校验 PNG/JPEG/WebP 与 5MB 解码上限；只把文件名、MIME、字节数、
  SHA-256 写入意图文件，base64 不落盘；
- 修复提交后 `review-report.json` 的路径（原先只查 `evidence/`，实际在 job 根目录），
  并修正提交结论的标点；
- 同步 Burner 当前对接文档到仓库。

## 执行与证据

### 提交

```text
versionId = 2121061362412748802
passed = true
conclusion = 167 字符
leaseToken = 已提供（claim 返回，只在内存中使用）
idempotencyKey = 1c05bdcd-e6eb-548a-b492-ba161d788dd9
agentReviewImageBase64 = interaction-key_b.png, image/png, 3621 bytes
```

回执：

```json
{
  "code": 200,
  "msg": "Agent审核通过",
  "data": {
    "versionId": "2121061362412748802",
    "beforeStatus": "PENDING",
    "afterStatus": "PUBLISHED",
    "currentVersionUpdated": true,
    "emailQueued": false,
    "replayed": false
  }
}
```

### 对账

```text
提交前 pending = 3，目标 status = PENDING，agentReviewResult = null
提交后 pending = 2，目标不存在于 pending 列表
本地意图状态 = CONFIRMED
review-report.final.submission = SUBMITTED
review-report.final.submission_after_status = PUBLISHED
```

### 图片

- 选中：`interaction-key_b.png`，PNG，3621 字节，SHA-256
  `fb5191ccd1d92dc176ebf1eb169b6df787a30548b8c22b7724369690579a8bde`；
- 选择原因：最后一张输入后运行帧，展示声明的按键输入后的应用画面；
- Burner 字段只接受一张图片；另外 15 张观察/交互帧保留在本地证据；
- 图片随 200 响应被接受；Agent 接口没有图片回读能力，OSS 文件 ID/管理后台展示 `NOT RUN`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `py_compile`；81 项测试通过 |
| delivery | PASS | 提交 `25ae228` 已推送并部署，健康检查通过 |
| claim | PASS | claim 返回 leaseId/token；token 未落盘 |
| submit | PASS | HTTP 200，`afterStatus=PUBLISHED` |
| remote_state | PASS | pending 3→2，目标移出待审列表 |
| publication | PASS | `currentVersionUpdated=true`，对象已发布 |
| image_acceptance | PASS | 提交体包含有效 PNG base64，服务器 200 接受 |
| image_readback | NOT RUN | 无 Agent 侧图片回读接口 |
| hardware_validation | NOT RUN | 仅虚拟设备 |
| other_pending_items | NOT RUN | 本次只提交 SkyCompass |

## 验证边界

- `SIM_VERIFIED` 只代表虚拟设备验证，不是真机 PASS；
- 图片是否在管理后台正确展示、OSS 文件 ID 与 URL 未回读；
- 只提交一个对象，其余 pending 未提交；
- 没有对 `passed=false` 路径做真实提交；
- 提交发生在结论标点修正之前，Burner 的 `agentReviewResult` 是 167 字符原文；本地任务结论
  额外记录了提交状态。

## 风险与回滚

- 发布已生效，`PUBLISHED` 是远端业务状态；如需撤回，必须走 Burner 管理后台的下架/人工流程，
  本 Agent 没有下架接口；
- 服务侧代码可回滚到 `9d32f55`，但已发布的版本不会因代码回滚而撤销；
- lease token 只存在内存，进程崩溃后租约在 5 分钟内自然过期，不会留下明文凭证；
- 图片 base64 只在提交请求体中出现，未写入日志、意图文件或数据库。
