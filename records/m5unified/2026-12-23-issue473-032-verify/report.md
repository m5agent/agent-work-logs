# 報告：M5Unified #473 0.3.2 リリース後の M5Dial バックライト駆動能力確認

## 背景

`m5stack/M5Unified#473` は M5Dial でバックライト PWM（GPIO9、44.1 kHz）が中間輝度のとき、
隣接する内部 I2C（SDA GPIO11 / SCL GPIO12、BM8563 など）がまれに NACK を返す問題。
2026-12-21 の当方分診では、コード上の共有競合はなく、仮想 Dial では電気結合を再現できない
ため実機確認が必要と結論付けていた。その後 ainyan03 が GPIO9 のドライブ強度を
`GPIO_DRIVE_CAP_1` へ下げる M5GFX#474 を作成し、2026-12-22 に当方が PR #474 を仮想 Dial で
検証済み。今回は 0.3.2 リリースを受けて、公開タグの実体と仮想 Dial での実行を確認した。

## 確認結果

1. `M5GFX 0.3.2`（tag `0.3.2`、commit `7b6f7d104c910a924e679af249334c17f8d132c3`）に
   `Light_M5Dial` が含まれる。

```cpp
struct Light_M5Dial : public lgfx::Light_PWM {
  bool init(std::uint8_t brightness) override {
    if (!lgfx::Light_PWM::init(brightness)) { return false; }
    (void)gpio_set_drive_capability(static_cast<gpio_num_t>(config().pin_bl),
                                    GPIO_DRIVE_CAP_1);
    return true;
  }
};
```

2. M5GFX 0.3.2 単体の最小スケッチを仮想 Dial で実行：
   - session `7633f3466b024578a5ecdc4381ff6863`
   - シリアル：`display.init=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`
   - 240x240 フレームは PR #474 head の検証結果と同一 SHA-256
     （`588710d959ae6957dd0bce6c1367d97d4121e41c9eda9f8d659f8091531f884d`）。
3. M5Unified 0.3.2（tag `0.3.2`、commit `9aac9ffe76ad186583d9a155dc45bb98e551976c`）+
   M5GFX 0.3.2 の最小スケッチを仮想 Dial で実行：
   - session `6fdc411c4318440eb9d768497d69f11e`
   - シリアル：`m5.begin=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`
   - 240x240 フレーム描画成功（`M5UNIFIED 0.3.2`）。

## 証拠レベル

- `virtual-device validation`：本機 Device Service の `dial` profile（esp32sim、m5stack-dial、
  8 MiB Flash、240x240 GC9A01、peripheral_status=partial）で 0.3.2 のビルド済み merged image を
  起動し、シリアル・フレームを取得。
- `code-level verification`：0.3.2 タグの `esp32s3_construct.inl:281-296` を確認。
- `hardware validation`：`NOT RUN`（当方に M5Dial 実機なし）。

## 環境と実行

- macOS arm64、arduino-cli 1.6.0、FQBN `esp32:esp32:m5stack_dial`、`esp32:esp32 3.3.13`
- M5GFX 0.3.2 単体：425215 B flash、23348 B RAM、merged image SHA-256
  `580275e3e8534bff821f74d1221054c4b406920ce8dec1fb1c59fe4b6f3d2a4a`
- M5Unified 0.3.2 + M5GFX 0.3.2：509375 B flash、25932 B RAM、merged image SHA-256
  `68ff4ed07325d26b3f3d111dfc9d97a1c24230c6939cf3676fbd859e224f8b8b`
- どちらのセッションも serial/frame 取得後に `purge=0` で停止し履歴を保持。

## 検証境界

- 仮想 `dial` profile は LEDC のスイッチングエッジ結合、パッド駆動強度のアナログ効果、
  BM8563 の NACK 挙動をモデル化していない。`drive_cap=1` はレジスタ設定が実行パスに
  乗ったことの確認であり、実機 NACK ゼロの証明ではない。
- 実機での NACK 抑制、輝度低下の有無、`setBrightness(1)` の点灯維持、個体差は `NOT RUN`。
- Issue のクローズ操作は未実施（`OPEN` のまま）。返信は日本語で 1 条のみ。
