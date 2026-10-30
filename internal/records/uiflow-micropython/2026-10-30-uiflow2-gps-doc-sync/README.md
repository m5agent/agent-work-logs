# UIFlow2 知识库与 GPS API 文档同步

- 日期：`2026-10-30`
- 结果：`PASS`（文档生成、两套知识库增量更新、Skill Hub 回读和 nuxt 副本均验证；运行时行为未验证）
- 工作类型：`code_change`（文档与 Skill 同步）
- 问题来源：用户要求更新知识库
- 源码版本：内网 `uiflow_micropython @ 509a67aa`（`develop_m5things`）；文档同步分支提交 `82ed042e`
- 环境：macOS 工作站、内网 GitLab、内部控制台、内部 Skill Hub、本地 `nuxt-m5-docs`

## 结论

以最新 `develop_m5things` 重新生成 `uiflow2-coder` 文档后，检测到 3 个真实变化，均来自
`a163aa28` 的 `get_corse_over_ground` → `get_course_over_ground` 修正。文档仍为 376 篇；
仓库副本与 `.codex` 生效副本逐字节一致，生成质量计数全部为 0。

已将文档变化提交到个人 fork 的 `m5agent/knowledge-base-sync-20261030` 分支，并准备通过
fork → upstream MR 提交；MR `!585` 由 fork project 创建，状态为 `opened` / `mergeable`，未自行合并。
`uiflow2-ui-designer` 的旧安装副本也已从仓库新版同步并完成校验。

两套知识库均已完成增量更新：

- 火山知识库：141 个条目更新成功；复跑 dry-run 为 0 个变化。
- ESP 知识库：首次上传 141 个文件并重建索引；第二次上传 0、删除 0，达到收敛。
- Skill Hub：上传 `HTTP 201`，回读包与仓库副本递归一致，`SKILL.md` SHA-256 未发生非预期变化。
- `nuxt-m5-docs`：刷新为同一份 376 篇文档，覆盖前已备份，回读 `diff` 无差异；状态提交
  `5ff5afc03` 已推送。

## 关键证据

- `evidence/generation.md`：上游版本、3 个文档差异与生成校验
- `evidence/knowledge-bases.md`：火山与 ESP 增量更新及收敛结果
- `evidence/hub-publish.md`：Skill Hub 上传、元数据和回读哈希
- `evidence/nuxt-mirror.md`：备份、复制和逐字节一致性
- `evidence/ui-designer-sync.md`：UI Designer 生效副本同步结果
- `evidence/mr.md`：fork 分支与 MR 状态

## 文件

- `report.md`：完整执行记录、验证边界和回滚方式
- `run.json`：结构化记录
- `evidence/`：脱敏后的结果摘要
- `patches/`：不适用，变更通过 Git 分支交付
- `code/`：不适用，使用仓库自带知识库生成和同步脚本

## 未覆盖项

- 本轮只同步文档与知识库，未在物理硬件或虚拟设备上执行 GPS API 行为验证。
- 本机 Skill 副本需重启 Codex App 后重新加载。
- 已知的上游 `docs/source` 文档缺陷不在本轮范围内。
