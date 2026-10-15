# 证据：内部 Skill Hub 发布与回读

服务：内部 Skill Share（LAN，端点未公开），`apiVersion 1.1`，健康检查 `ok=true`。采集时间 2026-10-15T09:30Z 前后。

## 1. 上传前元数据

```json
{
  "id": "uiflow2-coder",
  "fileCount": 376,
  "size": 2401172,
  "updatedAt": "2026-09-22T02:53:22Z",
  "updateCount": 7,
  "latestUpdate": {"action": "updated", "at": "2026-09-22T02:53:22Z", "fileCount": 376, "size": 2401172}
}
```

## 2. 打包

- 从已验证的仓库副本复制到临时暂存目录，再打包为单顶层目录 zip。
- 顶层条目唯一：`uiflow2-coder`；zip 条目共 407；zip 大小 712592 字节。
- 根部存在 `SKILL.md`（符合 Hub 要求）。

## 3. 上传

```
POST /api/skills/upload          (multipart/form-data, field: archive)
HTTP_STATUS=201
```

响应中的更新记录新增一条：

```json
{"id": "39d7ce71c2d4455986e37085afc77656", "action": "updated", "at": "2026-10-15T09:30:53Z", "fileCount": 377, "size": 2406237}
```

## 4. 上传后目录元数据

```json
{
  "fileCount": 377,
  "size": 2406237,
  "updatedAt": "2026-10-15T09:30:53Z",
  "updateCount": 8,
  "latestUpdate": {"action": "updated", "at": "2026-10-15T09:30:53Z", "fileCount": 377, "size": 2406237}
}
```

对比：`fileCount 376 → 377`、`size 2401172 → 2406237`、`updateCount 7 → 8`。

## 5. 回读比对

- `GET /api/skills/uiflow2-coder/download` 下载包 687534 字节，解压得单一顶层目录 `uiflow2-coder`。
- `diff -r <repo copy> <解压目录>/uiflow2-coder`：**无差异（递归一致）**。
- `SKILL.md` SHA-256：

```
c6ec71c7e33b085bda74bd53f9b172b81bc04827f62102fa0aec5dc75244fb8f  <repo copy>/SKILL.md
c6ec71c7e33b085bda74bd53f9b172b81bc04827f62102fa0aec5dc75244fb8f  <解压目录>/uiflow2-coder/SKILL.md
```

- 关键标记抽查：`docs/chain/pedal.md` 含 `Chain Pedal` 标题；`docs/stamp/uwb.md` 含 "They are not milliseconds and are not Unix or wall-clock timestamps."；`file_tree.txt` 含 `bmm350`。

## 6. 发布前备份

`~/Documents/skill-hub-backups/2026-10-15-uiflow2-coder-before-sync.zip`（711194 字节），内容为发布前的生效副本，可用于回滚。
