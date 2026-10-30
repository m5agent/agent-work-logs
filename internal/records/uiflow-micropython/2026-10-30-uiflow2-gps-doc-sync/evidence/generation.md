# 文档生成与差异

- 上游分支：`develop_m5things`
- 上游提交：`509a67aadb66b16f6c0e684f87fed178982c4686`
- 相关上游变更：`a163aa28 libs/base: Rename get_corse_over_ground to get_course_over_ground.`
- 生成命令保留仓库 `SKILL.md` 壳并同步到本机 Codex Skill 目录。
- 生成结果：376 篇 Markdown；仓库副本与 Codex 副本逐字节一致。
- 19 项质量检查均为 0；文档目录计数含根目录为 23。

改动文件：

```text
tools/knowledge-base/uiflow2-coder/docs/base/atom_gps.md
tools/knowledge-base/uiflow2-coder/docs/module/gpsv2.md
tools/knowledge-base/uiflow2-coder/docs/unit/gps_v11.md
```

差异摘要：

```text
atom_gps: 3 insertions, 1 deletion
gpsv2:    1 insertion,  1 deletion
gps_v11:  1 insertion,  1 deletion
```

核心变化为 `get_corse_over_ground` 更正为 `get_course_over_ground`；base 页面同时保留兼容
旧名称的章节，并新增正确名称与示例。
