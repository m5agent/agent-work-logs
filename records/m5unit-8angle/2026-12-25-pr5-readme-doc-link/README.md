# m5stack/M5Unit-8Angle#5 README documentation link fix

- 日期：`2026-12-25`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unit-8Angle/pull/5
- 源码版本：`m5stack/M5Unit-8Angle @ 4ebe8d1b4af06286b73ba62b9aa5d25fef97c532`（PR head `a406ed2202eb5d522dc011eaf5bb602c13fa0892`）
- 环境：macOS；`gh` CLI；`curl` HTTP 状态与页面标记检查。未接入硬件，未使用虚拟设备（文档链接改动，无运行时行为）。

## 结论

PR 改动正确且必要。原 README 链接
`https://docs.m5stack.com/en/unit/UNIT%208Angle` 返回 HTTP 404，
替换后的 `https://docs.m5stack.com/en/unit/Unit_8Angle` 返回 HTTP 200，
页面正文标题为 `Unit 8Angle`、SKU 为 `U154`，与仓库产品一致。只改了一行 README，
未触碰代码。证据等级：code-level verification（URL 与页面内容核对）。

## 关键证据

- 原链接：HTTP 404（无重定向）
- 新链接：HTTP 200，页面出现 `Unit 8Angle` 与 `SKU:U154`
- 相邻 I2C Protocol 链接：HTTP 200
- PR diff 仅 `README.md` 第 110 行链接替换

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/url-check.txt`：HTTP 状态、页面标记与 diff 原始输出

## 未覆盖项

- 未在真实浏览器中检查文档页面渲染与 datasheet 内容准确性（仅 HTTP 状态与页面标题/SKU 标记）。
- 未接入硬件或虚拟设备：本 PR 为纯文档链接修改，无运行时行为可比对。
