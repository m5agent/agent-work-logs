# nuxt-m5-docs 知识库更新（火山 + ESP）

- 日期：`2026-10-10`
- 结果：`PARTIAL`（结构化知识库 PASS；ESP PASS；非结构化 1 个 PDF 待登记）
- 工作类型：`service_debug`
- 问题来源：用户要求更新 M5Stack 文档知识库
- 源码版本：`nuxt-m5-docs @ 7c0bfc3e5`（知识库状态文件已直接推送 master，无 PR）
- 环境：macOS 工作站；Python 3.13（仓库根 `.venv`）；火山知识库与 ESP 知识库维护脚本

## 结论

按仓库既定流程完成两套知识库的增量更新：

- **ESP 知识库**：首次同步上传 896 个文档（348 修改 + 472 新增 + 76 大小写重命名），第二次运行
  上传 0、远端删除 0；远端根目录 `index.json` 与本地生成物逐字节一致（1874 条目）。
- **火山知识库**：结构化部分本地 1944 篇 CSV 全部覆盖，连续运行收敛到 0 变更；非结构化部分
  466 个 PDF 链接中 465 个已登记，剩余 1 个因内容去重（KB 已存在同内容文档）无法登记 doc_id。

两套更新都真实写入了远端知识库，不是预演。

## 关键证据

- ESP 同步与幂等复测：`evidence/esp-sync.md`
- 火山结构化/非结构化统计：`evidence/huoshan-sync.md`
- 验证命令与回读结果：`evidence/verification-commands.md`
- 完整报告：`report.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的统计与验证摘要
- `patches/`：不适用（未修改上游脚本）
- `code/`：不适用

## 未覆盖项

- 1 个 PDF（IP5306 相关）未登记：KB 返回 `code=0` 且 `doc_id` 为空，属内容去重命中，内容已在库；
  去重另一侧文档已被其它本地名占用，未强行复用 doc_id，避免后续误删共享文档。
- ESP 远端历史孤儿文档按既定安全默认**保留**（`--delete-orphans` 未开启），未做清理。
- 火山 KB 中遗留 Windows 反斜杠形式的历史 doc_name 未清理（约千条量级），属既有技术债。
- `nuxt-m5-docs` 的知识库状态文件（哈希缓存、注册表）已直接提交并推送到仓库 `master`，commit `7c0bfc3e506caa35b048eaf45f24f1c201706a30`（无 PR）。
