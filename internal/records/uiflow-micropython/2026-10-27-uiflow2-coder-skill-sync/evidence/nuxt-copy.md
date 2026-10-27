# nuxt-m5-docs 文档副本刷新

- 目标：`~/Documents/nuxt-m5-docs/static/zh_CN/uiflow2-docs/`（仓库内被 .gitignore 忽略，仅本地维护）
- 备份：`~/Documents/skill-hub-backups/2026-10-27-uiflow2-docs-before-refresh.zip`
  （676133 B，391 个文件）
- 复制：`rsync -a --delete <skill>/docs/ <target>/`
- 回读：`diff -rq <skill>/docs <target>` 无差异；目标目录 373 篇 Markdown
