# m5stack/M5Unit-ASR#3 README documentation link fix

- 日期：`2026-12-25`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unit-ASR/pull/3
- 源码版本：`m5stack/M5Unit-ASR @ c217908a78eb6f69af337522bd43b9791da5018f`（PR head `47ad2db9b77f820af190397f05a18248b398154b`）
- 环境：macOS；`gh` CLI；`curl` HTTP 状态与页面标记检查。未接入硬件，未使用虚拟设备（文档链接改动，无运行时行为）。

## 结论

PR 改动正确且必要。原 README 链接
`https://docs.m5stack.com/en/unit/Unit-ASR` 返回 HTTP 404，
替换后的 `https://docs.m5stack.com/en/unit/Unit_ASR` 返回 HTTP 200，
页面标题为 `Unit ASR`、SKU 为 `U194`，与仓库产品一致。只改了一行 README，
未触碰代码。证据等级：code-level verification（URL 与页面内容核对）。

附注：PR 正文提到同时把 firmware guide 链接指向当前地址，但 diff 中该行未变；
现有链接 `http://docs.m5stack.com/en/guide/offline_voice/unit_asr/firmware` 经 1 次重定向
到 `http://docs.m5stack.com/en/guide/unit_asr/custom_firmware` 并返回 200，仍可用，非阻塞。

## 关键证据

- 原链接：HTTP 404（无重定向）
- 新链接：HTTP 200，页面出现 `Unit ASR` 与 `SKU:U194`
- 现有 firmware guide 链接：HTTP 200（经重定向）
- PR diff 仅 `README.md` 第 19 行链接替换

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/url-check.txt`：HTTP 状态、页面标记与 diff 原始输出

## 未覆盖项

- 未在真实浏览器中检查文档页面渲染与 datasheet 内容准确性（仅 HTTP 状态与页面标题/SKU 标记）。
- 未接入硬件或虚拟设备：本 PR 为纯文档链接修改，无运行时行为可比对。
