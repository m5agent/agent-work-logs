## 結論

M5GFX 0.3.2（タグ `0.3.2`、`7b6f7d1`）に `Light_M5Dial` の `GPIO_DRIVE_CAP_1` 設定が含まれていることを確認しました。M5GFX 0.3.2 単体と M5Unified 0.3.2 + M5GFX 0.3.2 の両方で最小スケッチを仮想 Dial 上でビルド・実行し、`GPIO9` のドライブ強度が `GPIO_DRIVE_CAP_1`（`drive_cap=1`）で適用され、表示初期化・240x240 描画も正常なことを確認しました。

ただし当方には M5Dial 実機がなく、仮想 `dial` profile は電気的結合や BM8563 の NACK をモデル化していないため、実機で NACK が解消したかは確認できません。クローズ判断は、実機で再測定できる GOB52 さん側の結果を待つのが確実です（当方は Issue をクローズしていません）。

## 証拠レベル

- `virtual-device validation`: 本機 Device Service の `dial` profile（esp32sim、m5stack-dial、240x240 GC9A01）で、0.3.2 の公開タグからビルドした 2 本のスケッチを実行しました。
  - M5Unified 0.3.2 + M5GFX 0.3.2: シリアル `m5.begin=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`、240x240 描画成功。
  - M5GFX 0.3.2 単体: シリアル `display.init=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`。フレーム SHA-256 は PR #474 head 検証時（`588710d9…f884d`）と同一です。
- `code-level verification`: M5GFX 0.3.2 `src/board_detect/m5/esp32s3_construct.inl:281-296` の `Light_M5Dial::init()` が `Light_PWM::init()` 成功後に `gpio_set_drive_capability(config().pin_bl, GPIO_DRIVE_CAP_1)` を呼びます。
- `hardware validation`: NOT RUN（当方に M5Dial 実機なし）。

## 必要な手順

1. 実機をお持ちの GOB52 さんに、M5GFX / M5Unified 0.3.2 へ更新のうえ、明るさ 128・PWM 44.1 kHz での NACK 回数、輝度、`setBrightness(1)` の点灯を再測定していただくよう依頼してください。
2. 問題がなければ、その実機結果をもって本 Issue をクローズしてください。

## 未カバー

- 実機での NACK 抑制、輝度低下の有無、`setBrightness(1)` の点灯維持、個体差: NOT RUN。
- 仮想 `dial` profile は LEDC のスイッチングエッジ結合、パッド駆動強度のアナログ効果、BM8563 の NACK をモデル化していません。

詳細: https://github.com/m5agent/agent-work-logs/blob/96ef412780fc9f91d2d416f5c9080af53d9b3e37/records/m5unified/2026-12-23-issue473-032-verify/README.md
