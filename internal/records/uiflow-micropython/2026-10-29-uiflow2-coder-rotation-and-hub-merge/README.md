# uiflow2-coder skill：屏幕方向文档与 Hub 描述合并

- 日期：`2026-10-29`
- 结果：`PASS`（同步、校验、Hub 回读、nuxt 副本均验证；MR 待维护者评审）
- 工作类型：`code_change`（skill 文档同步）
- 问题来源：用户要求拉取最新仓库更新 skill，重点是屏幕方向调整，并合并 Skill Hub 上的描述更新
- 源码版本：内网 `uiflow_micropython` @ `209d6a98`；分支 `m5agent/knowledge-base-sync-20261029` @ `b9e1016f`
- 环境：macOS 工作站 + 内部 Skill Hub + 本地 nuxt-m5-docs

## 结论

1. 重新生成 skill 文档：**373 → 376 篇**（22 → 23 个目录），新增 `controllers/cardputer-adv`、
   `controllers/corep4x`、`controllers/stampp4x`；同步上游 speaker 单位、UWB 时间戳、encoder 构造参数等修正。
2. 上游 `41a4619c display: Align default rotation and examples.` 的 **Screen Rotation** 说明已进入
   `docs/hardware/display.md`（rotation 0 为正常方向、旧示例 1→0、M5UI 需在 init 前设置等）；
   `SKILL.md` 增加对应的前置规则。
3. Skill Hub 上较新的 `SKILL.md` 描述（`M5.Lcd` 驼峰规则、m5ui 蛇形例外）已合并；Hub 在生成文件
   `display.md` 中的两条说明已回写到 `docs/source/hardware/display.rst`，保证后续生成不丢失。
4. 仓库副本与生效 skill 逐字节一致；19 项质量计数全 0；`quick_validate.py` 两侧通过。
5. 已提交内网 **MR !583**（11 个文件，`opened` / `mergeable`，未自行合并）。
6. 已发布 Skill Hub：`HTTP 201`，`fileCount 382 → 385`，回读与仓库副本递归一致。
7. nuxt-m5-docs 副本已刷新为 376 篇（覆盖前备份 `2026-10-29-uiflow2-docs-before-refresh.zip`）。

## 关键证据

- `evidence/skill-sync.md`：文档差异、屏幕方向要点、校验结果
- `evidence/hub-merge.md`：Hub 差异内容与合并方式
- `evidence/mr.md`：MR !583 提交与范围
- `evidence/hub-publish.md`：Hub 前后元数据与回读哈希
- `evidence/nuxt-copy.md`：nuxt 备份与一致性

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：上述 5 份证据

## 未覆盖项

- 未在实机/虚拟设备验证 rotation 默认值；本次只同步上游文档与示例说明，行为由上游 `41a4619c` 引入。
- 本机 skill 需重启 Codex App 才会重新加载。
- 其他已知上游文档缺陷（OP90/OP180 缩进、`Mic.recordWavFile` 章节等）未在本轮处理。
