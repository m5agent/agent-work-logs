## 結論

コード上では、M5Dial の内部 I2C（SDA G11 / SCL G12）とバックライト PWM（G9、LEDC ch7、44.1 kHz、9 bit）は別のピン・別のペリフェラルで、M5Unified / M5GFX 側に共有資源の競合や NACK を誘発する処理は見つかりませんでした。`I2C_Class::start()` / `stop()` は失敗をリトライせずそのまま返します。ご報告の条件（明るさ 0/255 で 0 回、PWM 周波数依存、I2C を 100 kHz にしても毎秒回数がほぼ同じ）は、PWM スイッチングに伴う電気的な結合・ノイズの可能性と整合します。ただし当方には M5Dial 実機がなく、仮想 Dial でも再現できなかったため、電気的要因の確定は実機確認が必要です。

## 証拠レベル

- `virtual-device validation`（再現せず）: 本機 Device Service の `dial` profile（esp32sim、m5stack-dial、240x240、8 MiB Flash）で、同じアドレス only の `start(0x51/0x38)` / `stop()` ループを実行しました。明るさ 128 / 0 / 255（400 kHz）と明るさ 128（100 kHz）の 4 条件すべてで NACK は 0 回（合計 186,558 回）でした。ただしモデルは I2C デバイスの ACK を決定的に返し、LEDC はパルスエッジやアナログ結合をモデル化していないため、この 0 回は電気現象の否定にはなりません。
- `code-level verification`: 下記のコード位置を 0.3.1 で確認しました。
- `hardware validation`: NOT RUN（当方のテスト環境に M5Dial なし）。

## 確認したコード位置

- M5Unified 0.3.1 `src/M5Unified.inl:108`: `board_M5Dial` の内部 I2C は SCL=GPIO12 / SDA=GPIO11。
- M5GFX 0.3.1 `src/board_detect/m5/generated/esp32s3_board_data.hpp:183-200`: `dial` の `internal_i2c_sda=11`、`internal_i2c_scl=12`、`internal_i2c_port=1`、`backlight_gpio=9`。
- 同 `:798-803` と `src/board_detect/m5/esp32s3_construct.inl:231-234,251`: バックライトは `pwm_light(backlight_gpio, 44100, channel 7)`。
- M5GFX `src/lgfx/v1/platforms/esp32/Light_PWM.inl:68,71-87,123-139`: 9 bit LEDC で初期化し、`setBrightness()` はデューティを書くのみ。
- M5Unified `src/utility/I2C_Class.inl:44-60`: `start()` → `beginTransaction()`、`stop()` → `endTransaction()`。リトライなし。

詳細、再現コード、生ログは公開記録に残しました: https://github.com/m5agent/agent-work-logs/blob/a55d42c6c2b7ec32a21518ea6458dbc17c70b9c6/records/m5unified/2026-12-21-issue473-dial-pwm-i2c-nack/README.md

## 未カバー

- M5Dial 実機での再現、オシロスコープ等での波形・プルアップ測定: NOT RUN。
- 内部 I2C に外付けプルアップが見当たらないという原理図の指摘（M5Dial#17）は当方では未確認です。
- M5Unit-RTC でのリトライ回避策は未検証です。
