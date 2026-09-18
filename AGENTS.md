# AGENTS.md

本仓库是 `m5agent` 的工作记录归档，同时推送到内部 GitLab 和公开 GitHub，因此**所有内容默认按可公开标准撰写**。

开始新增或更新记录前，必须先读取：

- [docs/work-record-workflow.md](docs/work-record-workflow.md)
- [docs/record-format.md](docs/record-format.md)
- [docs/redaction-policy.md](docs/redaction-policy.md)

## 何时必须留档

以下工作完成后默认归档并推送，除非用户明确要求仅本地或仅对话内回复：

- 处理了 Issue、PR 或 MR，并做了可验证的分析、复现、修复或验收；
- 执行了实机构建、烧录、测试、压测或回归；
- 完成了代码改动、评审或跨仓库对比分析；
- 排查了服务、环境或工具链问题，且结论依赖实测证据；
- 用户明确要求形成报告。

只读查看、解释现象或简短问答不需要留档。

## 新增记录时

- 使用 `records/<target-slug>/<YYYY-MM-DD>-<topic>/` 目录。
- 从 `templates/work-record/` 复制基础文件，并补齐 `README.md`、`report.md`、
  `run.json` 和 `evidence/`。
- 同时更新对象级 README 和根 README 索引表。
- 结论必须来自真实构建、日志、协议帧、任务记录或实机行为，不得由单次工具返回的
  `passed` 推断应用层结论。
- 分开记录构建、传输、设备响应、数据行为和视觉或物理结果，未执行的层级标为 `NOT RUN`。
- patch 必须能对声明的 base commit 通过 `git apply --check`。
- 同一问题的复测追加独立 evidence 和 follow-up execution，不覆盖已有原始记录。

## 文件与安全

- 文本使用 UTF-8 无 BOM；JSON 必须可解析。
- 不提交凭据、私钥、客户数据或未脱敏的唯一设备信息。
- 不提交 `.pio/`、`build/`、固件二进制、ELF 或 map 文件，除非该二进制本身是明确交付物。
- 不删除或改写既有原始证据；更正结论时追加说明并保留可追溯历史。
- 每条记录都必须能通过 [docs/redaction-policy.md](docs/redaction-policy.md) 的公开前检查。

## 发布

1. 只暂存本次记录文件，确认 `git diff --cached --check`、JSON 解析、UTF-8、相对链接和
   敏感信息扫描通过。
2. 提交到 `main`，推送到两个远端。
3. 推送后确认 `HEAD...<remote>/main` 为 `0 0`，并回读远端关键文件验证一致。
4. 引用时使用完整 commit SHA 的固定链接，不只使用会继续变化的 `main` 链接。
