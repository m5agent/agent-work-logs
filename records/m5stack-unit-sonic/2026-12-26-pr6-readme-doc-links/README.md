# m5stack/M5Unit-Sonic#6 README documentation link fix

- 日期：`2026-12-26`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unit-Sonic/pull/6
- 源码版本：`m5stack/M5Unit-Sonic @ 1b313692d62509f7dfc92ae3743bb91061e34fab`（PR head `745136204bfe3fb07a345b8bb654bef8a2152d21`）
- 环境：macOS；`gh` CLI；`curl` HTTP 状态与页面 SKU 标记检查。未接入硬件，未使用虚拟设备（文档链接改动，无运行时行为）。

## 结论

PR 改动正确且必要。原 README 中三条 `docs.m5stack.com/en/unit/sonic*` 链接均返回 HTTP 404，
替换后的三条 `en/unit/Unit_Ultrasonic*` 链接均返回 HTTP 200，页面 SKU 分别为 `U098`、
`U098-B1`、`U098-B2`，与仓库 README 的 SKU 及三个产品标签对应。只改了 README 三行链接，
未触碰代码。证据等级：code-level verification（URL 与页面内容核对）。

## 关键证据

- 原链接：`sonic`、`sonic.i2c`、`sonic.io` 均 HTTP 404
- 新链接：`Unit_Ultrasonic`、`Unit_Ultrasonic-I2C`、`Unit_Ultrasonic-IO` 均 HTTP 200
- 新页面分别包含 `SKU:U098`、`SKU:U098-B1`、`SKU:U098-B2`
- PR diff 仅 `README.md` 三行链接替换

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/url-check.txt`：HTTP 状态、页面 SKU 标记与 diff 原始输出

## 未覆盖项

- 未在真实浏览器中检查文档页面渲染与 datasheet 内容准确性（仅 HTTP 状态与页面 SKU 标记）。
- 未接入硬件或虚拟设备：本 PR 为纯文档链接修改，无运行时行为可比对。
