# 证据：MR !563 关闭前后状态

来源：内网 GitLab REST API，项目 `m5stack-uiflow-2.0-project-group/uiflow_micropython`，采集时间 2026-10-15T09:26Z 前后（同一会话内前后各读取一次）。

## 关闭前

```json
{
  "iid": 563,
  "state": "opened",
  "title": "修复 UIFlow2 音频/显示绑定崩溃与文档缺陷（Closes #6 #7 #8 #9 #10）",
  "created_at": "2026-09-22T01:53:17.771Z",
  "updated_at": "2026-09-22T05:39:09.987Z",
  "merge_status": "cannot_be_merged",
  "has_conflicts": true,
  "source_branch": "m5agent/uiflow2-fixes-20260922",
  "target_branch": "develop_m5things",
  "user_notes_count": 2,
  "blocking_discussions_resolved": true,
  "reviewers": [],
  "assignees": []
}
```

流水线（最近三次）：

| pipeline | status | created_at | ref |
| --- | --- | --- | --- |
| 14603 | failed | 2026-09-22T05:38:09.645Z | refs/merge-requests/563/head |
| 14602 | failed | 2026-09-22T03:48:07.285Z | refs/merge-requests/563/head |
| 14600 | canceled | 2026-09-22T03:45:07.922Z | refs/merge-requests/563/head |

## 关闭动作

`PUT /projects/163/merge_requests/563?state_event=close`，返回：

```json
{"iid": 563, "state": "closed", "closed_at": "2026-10-15T09:26:59.232Z", "updated_at": "2026-10-15T09:26:59.205Z"}
```

## 关闭后复读

```json
{"iid": 563, "state": "closed", "closed_at": "2026-10-15T09:26:59.232Z"}
```

## 未触碰项

- 未合并、未关闭 `#6`–`#15`（复读仍全部为 `opened`）。
- 未删除源分支；`origin/m5agent/uiflow2-fixes-20260922` 仍为 `122954de`。
- 未添加评论、未改标题或描述。
