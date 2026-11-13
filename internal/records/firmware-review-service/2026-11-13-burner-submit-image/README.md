# Burner 审核提交成功（claim + lease + 审查图片）

- 日期：`2026-11-13`
- 结果：`PASS`（提交并发布成功；图片 OSS 回读 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：用户要求对照 2026-11-13 的 Burner 新对接文档，补充审查图片并提交
- 源码版本：内部 `firmware-review-service` @ `25ae228`（base `9d32f55`）
- 环境：macOS 工作站；Burner 生产远端；提交总开关开启

## 结论

按新契约完成了 **claim(`subjectId`, `owner`) → leaseToken → 提交** 的完整链路。SkyCompass 提交成功：

```text
beforeStatus = PENDING
afterStatus  = PUBLISHED
currentVersionUpdated = true
replayed = false
pending 3 → 2，目标已从 Agent 待审列表移除
```

提交体带上了稳定的 `idempotencyKey` 和 `agentReviewImageBase64`。图片选用运行观察后的
`interaction-key_b.png`（PNG，3621 字节，SHA-256 `fb5191cc…`）；Burner 每次提交只接受一张
图片，不提供独立的图片上传/回读接口，因此 OSS 文件 ID 和管理后台实际展示为 `NOT RUN`。

## 关键证据

- 提交回执：HTTP 200，`Agent审核通过`，`afterStatus=PUBLISHED`。
- 待审列表：提交前 3 条、目标存在；提交后 2 条、目标不存在。
- 图片：`interaction-key_b.png`，image/png，3621 字节，SHA-256
  `fb5191ccd1d92dc176ebf1eb169b6df787a30548b8c22b7724369690579a8bde`。
- 幂等键：`1c05bdcd-e6eb-548a-b492-ba161d788dd9`；租约 ID 与到期时间记录在意图文件中，
  明文 lease token 未写入磁盘/日志。
- 代码与测试：81 项测试通过；提交 `25ae228` 已推送并部署。

## 文件

- [报告](report.md)
- [结构化记录](run.json)
- [提交成功回执](evidence/submission-success.redacted.json)
- [图片选择与约束](evidence/image-selection.redacted.json)
- [提交与测试](evidence/tests-and-deploy.txt)

## 未覆盖项

- 图片 OSS 文件 ID、管理后台展示和公网 URL 未能回读（Agent 接口没有该能力）；
- 没有真机验证，仍是虚拟设备 `SIM_VERIFIED`；
- 只提交了 SkyCompass 一个对象，其余 pending 未提交；
- 图片只上传一张，其它 15 张观察/交互帧保留在本地证据中；
- 提交发生在结论标点修正之前，Burner 保存的 `agentReviewResult` 仍是 167 字符的原文，
  本地任务结论额外记录了提交状态。
