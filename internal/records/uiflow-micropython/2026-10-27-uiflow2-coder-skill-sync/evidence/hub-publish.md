# 内部 Skill Hub 发布（uiflow2-coder）

```
before: fileCount 377, size 2406237, updateCount 8, updatedAt 2026-10-15T09:30:53Z
upload: POST /api/skills/upload -> HTTP 201
after : fileCount 382, size 2454762, updatedAt 2026-10-27T09:12:15Z (updateCount 未在响应中返回)
readback: GET /api/skills/uiflow2-coder/download -> HTTP 200, 699366 B
diff -rq <readback>/uiflow2-coder <repo>/tools/knowledge-base/uiflow2-coder
-> 无差异
SKILL.md sha256 两侧同为 76b8249f536f0ba3c5fd6e07464fe51ed1a23625bf4d56a9ecccb0fce4ed7ceb
```

发布包结构：单顶层目录 `uiflow2-coder/`，`fileCount=382`（373 篇 Markdown + 其他资源）。
