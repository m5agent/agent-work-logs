# m5stack/M5Unit-Sonic#6 README documentation link fix 报告

## 背景

- 来源：https://github.com/m5stack/M5Unit-Sonic/pull/6（作者 bobr-tools）
- 现象或需求：README 中 Unit Sonic 系列的三条文档链接因文档站路径调整返回 404，作者提议更新链接。
- 目标：验证旧链接失效、新链接指向对应产品页面，并确认改动范围。

## 结论

- 状态：PASS（code-level verification）
- 关键判断：旧 URL 均 404；新 URL 均 200，且页面 SKU 与 U098（Ultrasonic）、U098-B1（Ultrasonic-I2C）、U098-B2（Ultrasonic-IO）对应；PR 仅替换 README 三行链接。
- 改动范围：`README.md` 三行链接；无代码、无构建配置变更。

## 证据

### 代码或配置

```diff
-- [Document & Datasheet - Ultrasonic](https://docs.m5stack.com/en/unit/sonic)
-- [Document & Datasheet - UNIT SONIC I2C](https://docs.m5stack.com/en/unit/sonic.i2c)
-- [Document & Datasheet - UNIT SONIC IO](https://docs.m5stack.com/en/unit/sonic.io)
+- [Document & Datasheet - Ultrasonic](https://docs.m5stack.com/en/unit/Unit_Ultrasonic)
+- [Document & Datasheet - UNIT SONIC I2C](https://docs.m5stack.com/en/unit/Unit_Ultrasonic-I2C)
+- [Document & Datasheet - UNIT SONIC IO](https://docs.m5stack.com/en/unit/Unit_Ultrasonic-IO)
```

### 执行

- 环境：macOS；`gh` CLI；`curl -L`；日期 2026-12-26T10:17:45Z
- 命令：`gh pr view 6 --repo m5stack/M5Unit-Sonic --json ...`、`gh pr diff 6`、`curl` 状态码检查、页面 SKU 标记检查
- 结果：
  - `https://docs.m5stack.com/en/unit/sonic` → HTTP 404
  - `https://docs.m5stack.com/en/unit/sonic.i2c` → HTTP 404
  - `https://docs.m5stack.com/en/unit/sonic.io` → HTTP 404
  - `https://docs.m5stack.com/en/unit/Unit_Ultrasonic` → HTTP 200，含 `SKU:U098`
  - `https://docs.m5stack.com/en/unit/Unit_Ultrasonic-I2C` → HTTP 200，含 `SKU:U098-B1`
  - `https://docs.m5stack.com/en/unit/Unit_Ultrasonic-IO` → HTTP 200，含 `SKU:U098-B2`

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | 不适用 | 仅文档修改 |
| transport | PASS | 六个 URL 的 HTTP 状态码 |
| device_response | NOT RUN | 文档链接改动，无运行时行为 |
| data_behavior | PASS | 新页面 SKU 标记与三个产品标签对应 |
| visual_or_physical | NOT RUN | 未做浏览器渲染或硬件验证 |

## 验证边界

未验证 datasheet 内容准确性，未检查文档站其他语言页面。本 PR 不涉及固件或外设，无硬件/虚拟设备验证需求。

## 风险与回滚

仅 README 链接文本变化，风险极低；回滚即还原该三行链接。
