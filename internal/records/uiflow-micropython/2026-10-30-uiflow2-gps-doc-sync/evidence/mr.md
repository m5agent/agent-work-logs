# Fork 分支和 MR

- Source fork：`dev.bot/uiflow_micropython`
- Source branch：`m5agent/knowledge-base-sync-20261030`
- Change commit：`82ed042e docs: Sync UIFlow2 GPS API documentation.`
- Target branch：upstream `develop_m5things`
- 分支已显式推送到 fork，不以裸 `git push` 指向 upstream。
- MR：`!585`
- Source project：个人 fork（ID `1624`）
- Target project：upstream（ID `163`）
- 状态：`opened`、`draft=false`、`has_conflicts=false`、`detailed_merge_status=mergeable`
- 变更文件数：3
- 未自行合并。

第一次通过 target project API 创建时，GitLab 将 source project 解析为 upstream，生成错误 MR `!584`。
该 MR 已立即关闭、未合并，随后从 fork project 重新创建正确的 `!585`。
