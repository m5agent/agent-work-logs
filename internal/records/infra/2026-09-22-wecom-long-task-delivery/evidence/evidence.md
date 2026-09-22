# 证据

## 1. 原始报错

```text
2026-09-22T03:37:55.205Z recv text | conv= group:... | len 82 | running 0
2026-09-22T03:48:38.016Z [sdk:warn] Reply ack error: errcode=846608,
    errmsg=stream message update expired (>10 minutes), cannot update
2026-09-22T03:48:38.367Z handler failed [object Object]
2026-09-22T03:48:38.592Z [sdk:warn] Reply ack error: errcode=846608, ...
```

## 2. 任务会话

- 会话记录：`rollout-2026-09-22T11-37-55-<session>.jsonl`（约 2.2 MB）
- 沙箱策略：完整权限；`originator` 标记为桥接
- 任务原文长度 82 字，产出报告长度 3433 字

## 3. 交付前的独立核验

| 声明 | 核验方式 | 结果 |
| --- | --- | --- |
| MR 状态与提交号 | 查询内网 GitLab MR | 与报告一致（opened，head 提交号一致） |
| 5 个 issue | 逐个查询 issue | 5 个全部 opened，标题一致 |
| 归档提交号 | 查询归档仓库提交 | 存在且标题一致 |

## 4. 投递确认

主动发送接口返回成功。**无法回读**（消息读取接口未开通 853006），会话列表最后活跃时间只反映入站消息。
