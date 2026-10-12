# nuxt-m5-docs 知识库：OSS 临时上传目录收纳改造

- 日期：`2026-10-12`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户反馈 OSS 上每次更新知识库都会新增 `temp_xxxx` 目录，散乱难管理
- 源码版本：`nuxt-m5-docs @ 5a61ce02c`
- 环境：macOS 工作站；仓库根 `.venv`；阿里云 OSS + 火山知识库 + ESP 知识库

## 结论

把知识库增量更新时的 OSS 临时上传从「每次在根目录新建 `temp_<unixts>/`」改为固定父目录下的按次子目录：
`temp/kb/<YYYYMMDD-HHMMSS>/`，并规范化对象键去掉多余的 `./` 前缀。改造后按流程实跑一次完整更新验证。

## 关键证据

- 改造前后对象键对照与实跑结果：`evidence/temp-layout.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的对象键与验证摘要
- `patches/`、`code/`：不适用

## 未覆盖项

- 未迁移/清理改造之前的历史临时对象（用户已自行删除根目录下的历史 `temp_*` 目录）。
- `temp/` 下另有其它流水线的对象（`esphome-docs`、`start` 等），本次未触碰。
- 非结构化 1 个 PDF 仍因内容去重无法登记 doc_id（内容已在库，与本次改造无关）。
