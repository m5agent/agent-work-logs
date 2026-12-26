# m5stack/M5Cardputer PR #19：README 增加 CardDeck 社区项目链接

- 日期：`2026-12-26`
- 结果：`PASS`（code-level verification；仅 README 文档链接变更，运行时验证不适用）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Cardputer/pull/19（作者 jcx396905-gif，FIRST_TIME_CONTRIBUTOR，open，此前无评论）
- 源码版本：base `master` @ `3723771759bd9f329b12aa5a889cba6d36917683`；PR head `deec7e44f6de485a91b2c001eb8a5a6c3ba07427`
- 环境：macOS；GitHub API；只读检查 PR diff 与外部仓库 `jcx396905-gif/CardDeck` @ `3ea51e6c9c08332e7d5aa0f95d0ee48aeb483e2a`

## 结论

PR 仅在 `README.md` 增加 `## Community projects` 段落和一条 CardDeck 链接（+4/-0，1 个 commit，1 个文件），未添加二进制、未改库代码。链接目标仓库公开、MIT 许可，HTTP 200 可访问；其 `platformio.ini` 使用 `board = m5stack-stamps3` 与 `m5stack/M5Cardputer@1.1.1`，代码 `fallback_board = board_M5Cardputer`，目标为普通版 Cardputer / v1.1 而非 ADV，与 README 描述一致。代码中确有键盘（`M5Cardputer.Keyboard`）、LCD（`M5Cardputer.Display`）、板载麦克风（`M5Cardputer.Mic`）以及 USB Audio 1.0 + CDC 实现。PR 的 GitHub `forward` 检查通过。

限制：链接是否放入官方 README、放在何处属于维护者决定；本次未构建或实机运行 CardDeck 固件。CardDeck 发布说明自述该构建尚未完成新版实机发送/审批验证，本 PR 描述未声称已实机验证。

## 关键证据

- PR 变更：仅 `README.md` +4/-0，单 commit `deec7e44f6de485a91b2c001eb8a5a6c3ba07427`。
- 外部仓库：`jcx396905-gif/CardDeck` 公开，MIT，默认分支 `main` @ `3ea51e6c9c08332e7d5aa0f95d0ee48aeb483e2a`，HTTP 200。
- 硬件/功能对应：`platformio.ini` `board = m5stack-stamps3`、`M5Cardputer@1.1.1`、`M5Unified@0.3.1`、`M5GFX@0.3.1`；`src/main.cpp` 使用 Keyboard/Display 与 `board_M5Cardputer` fallback；`src/usb_mic.h` 注册 USB Audio 1.0（16 kHz）与 `USBCDC`，麦克风数据来自 `M5Cardputer.Mic`。
- 发布产物：`v0.1.0` release 含 `CardDeck.bin`、`CardDeck-Windows.zip`、`CardDeck-Showcase.html`、`CardDeck.sha256`。
- 详见 `evidence/verification.txt`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/verification.txt`：API 查询结果与源码位置摘要
- `patches/`：不适用（仅评审）
- `code/`：不适用（仅评审）

## 未覆盖项

- 构建、烧录与实机/虚拟设备运行 CardDeck 固件：`NOT RUN`，本 PR 仅改 README 链接，不涉及本仓库运行时行为。
- USB Audio/CDC 枚举与 Windows 桥接程序行为：`NOT RUN`，不在本 PR 变更范围内。
- 是否采纳该社区链接及链接位置的维护者决策：不属于技术核验结论。
