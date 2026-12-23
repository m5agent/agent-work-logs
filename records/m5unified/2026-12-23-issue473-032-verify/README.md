# M5Unified #473 0.3.2 リリース後の M5Dial バックライト駆動能力確認

- 日期：`2026-12-23`
- 结果：`PARTIAL`（virtual-device validation で 0.3.2 の `GPIO_DRIVE_CAP_1` 適用と表示正常を確認；hardware validation `NOT RUN`）
- 工作类型：`issue` follow-up
- 问题来源：[m5stack/M5Unified#473](https://github.com/m5stack/M5Unified/issues/473)
- 新评论：ainyan03 が M5GFX / M5Unified 0.3.2 のリリースを通知し、更新後の解消確認と問題なければクローズを依頼
- 対象リリース：`M5GFX 0.3.2`（`7b6f7d104c910a924e679af249334c17f8d132c3`）、
  `M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）
- 環境：macOS arm64；arduino-cli 1.6.0；`esp32:esp32 3.3.13`；本機 Device Service の `dial`
  profile（esp32sim、m5stack-dial、8 MiB Flash、240x240 GC9A01）

## 結論

M5GFX 0.3.2 のタグソースに、M5Dial のバックライト PWM ピン（GPIO9）の駆動強度を
`GPIO_DRIVE_CAP_1` へ下げる `Light_M5Dial` 実装が含まれていることを確認した。さらに
M5GFX 0.3.2 単体、および M5Unified 0.3.2 + M5GFX 0.3.2 の最小スケッチをそれぞれ仮想 Dial
（esp32sim）でビルド・実行し、両方で `display.init=1`（M5Unified 側は `m5.begin=1`）、
`drive_cap_err=0 drive_cap=1`、240x240 の描画成功を確認した。

一方、当方には M5Dial 実機がなく、仮想 `dial` profile は LEDC のスイッチングエッジ結合、
パッド駆動強度のアナログ効果、BM8563 の I2C NACK をモデル化していない。そのため実機で
NACK が解消したか、輝度低下や `setBrightness(1)` の点灯が問題ないかは確認できない。
クローズ判断は実機で再測定できる GOB52 さん側の結果を待つのが確実で、当方は Issue を
クローズしていない。

## 証拠の要約

- `code-level verification`: M5GFX 0.3.2
  `src/board_detect/m5/esp32s3_construct.inl:281-296` の `Light_M5Dial::init()` が
  `Light_PWM::init()` 成功後に `gpio_set_drive_capability(config().pin_bl, GPIO_DRIVE_CAP_1)`
  を呼び、`construct_dial` が `make_pwm_light<Light_M5Dial>` を使う。
- `virtual-device validation`（M5GFX 0.3.2）: session `7633f3466b024578a5ecdc4381ff6863`、
  シリアル `display.init=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`。
  フレーム SHA-256 は PR #474 検証時のものと同一
  （`588710d959ae6957dd0bce6c1367d97d4121e41c9eda9f8d659f8091531f884d`）。
- `virtual-device validation`（M5Unified 0.3.2 + M5GFX 0.3.2）: session
  `6fdc411c4318440eb9d768497d69f11e`、シリアル `m5.begin=1 board=12` /
  `drive_cap_err=0 drive_cap=1 (expected 1)`、描画フレーム 240x240。
- `hardware validation`: `NOT RUN`（当方に M5Dial 実機なし）。

## 未カバー

- 実機での NACK 抑制、輝度低下の有無、`setBrightness(1)` の点灯維持、個体差：`NOT RUN`。
- 仮想 `dial` profile は電気結合・パッド駆動強度のアナログ効果・BM8563 の NACK を再現しない。
- Issue のクローズ操作：実施していない（`OPEN` のまま）。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/473#issuecomment-7987522690>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `96ef412780fc9f91d2d416f5c9080af53d9b3e37`；回复原文见 `evidence/reply.md`

## ファイル

- `report.md`：詳細報告
- `run.json`：構造化記録
- `code/dial_m5gfx.ino`：M5GFX 0.3.2 最小プローブ
- `code/dial_m5unified.ino`：M5Unified 0.3.2 + M5GFX 0.3.2 最小プローブ
- `evidence/builds.txt`：ビルド条件、ハッシュ、シリアル要点
- `evidence/serial-m5gfx-032.log`、`evidence/serial-m5unified-032.log`：仮想 Dial のシリアル
- `evidence/frame-m5gfx-032.png`、`evidence/frame-m5unified-032.png`：240x240 描画フレーム
- `evidence/session-m5gfx-032-summary.json`、`evidence/session-m5unified-032-summary.json`：脱敏セッション摘要
- `evidence/reply.md`：已发布的日文回复原文
