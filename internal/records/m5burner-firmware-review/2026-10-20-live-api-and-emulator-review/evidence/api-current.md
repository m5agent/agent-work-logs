# Agent Review API 当前核对（2026-10-20）

- `/v3/api-docs`：HTTP 200，99 个 path。
- Agent Review 相关：6 个 path。
- 待审固件版本：3 条。
- 待审资料修订：2 条。
- 固件审查新增 `POST /firmware-reviews/claim`；实测 HTTP 200，返回 `leaseId`、一次性 `token`、`expiresAt`。
- 领取后该对象从 pending 列表消失；测试从 3 条变为 2 条。
- 提交 schema 现在要求 `leaseToken`，并支持 `idempotencyKey`。
- 仍没有单条详情、审核历史、分阶段结果、证据上传或显式 release 接口。
- 领取记录在本次探测中只用于验证，没有提交 passed/rejected 结论。
