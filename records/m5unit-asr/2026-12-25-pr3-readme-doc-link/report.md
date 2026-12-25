# m5stack/M5Unit-ASR#3 README documentation link fix 报告

## 背景

- 来源：https://github.com/m5stack/M5Unit-ASR/pull/3（作者 bobr-tools）
- 现象或需求：README 的 Unit ASR 文档链接因文档站路径由 `Unit-ASR` 改为 `Unit_ASR` 而返回 404，作者提议更新链接。
- 目标：验证旧链接失效、新链接指向同一产品页面，并确认改动范围。

## 结论

- 状态：PASS（code-level verification）
- 关键判断：旧 URL 确实 404；新 URL 200 且页面标题为 `Unit ASR`、SKU 为 `U194`；PR 仅替换 README 一行链接。
- 改动范围：`README.md` 单行链接；无代码、无构建配置变更。
- 描述差异：PR 正文称同时更新了 firmware guide 链接，实际 diff 未改该行；该链接仍经重定向返回 200，非阻塞。

## 证据

### 代码或配置

```diff
-- [Unit ASR - Document & Datasheet](https://docs.m5stack.com/en/unit/Unit-ASR)
+- [Unit ASR - Document & Datasheet](https://docs.m5stack.com/en/unit/Unit_ASR)
```

### 执行

- 环境：macOS；`gh` CLI；`curl -L --max-time 25`；日期 2026-12-25T10:22:00Z
- 命令：`gh pr view 3 --repo m5stack/M5Unit-ASR --json ...`、`gh pr diff 3`、`curl` 状态码与页面标记检查
- 结果：
  - `https://docs.m5stack.com/en/unit/Unit-ASR` → HTTP 404
  - `https://docs.m5stack.com/en/unit/Unit_ASR` → HTTP 200，页面含 `Unit ASR` 与 `SKU:U194`
  - `http://docs.m5stack.com/en/guide/offline_voice/unit_asr/firmware` → HTTP 200（1 次重定向到 `http://docs.m5stack.com/en/guide/unit_asr/custom_firmware`）

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | 不适用 | 仅文档修改 |
| transport | PASS | 三个 URL 的 HTTP 状态码与最终 URL |
| device_response | NOT RUN | 文档链接改动，无运行时行为 |
| data_behavior | PASS | 新页面标题与 SKU 标识为 Unit ASR / U194 |
| visual_or_physical | NOT RUN | 未做浏览器渲染或硬件验证 |

## 验证边界

未验证 datasheet PDF 与文档正文内容准确性，未检查文档站其他语言页面。本 PR 不涉及固件或外设，无硬件/虚拟设备验证需求。
