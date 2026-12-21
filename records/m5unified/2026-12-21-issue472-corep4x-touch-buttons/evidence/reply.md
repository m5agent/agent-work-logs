ご報告ありがとうございます。記載の内容は M5Unified develop `f1a571f` と M5GFX develop `08ccbbc7` で確認でき、提案どおり CoreP4X を `update()` と `setTouchButtonHeightByRatio()` の両方に追加すればよいと判断しました。ローカルで同修正を適用し、仮想 CoreP4X（esp32sim、480x480 ST7102 + CST3530）で BtnA/B/C が画面下部のタッチに反応することを確認しました（修正はまだ upstream に push していません）。

**結論**
- ご指摘のとおり、[`src/M5Unified.inl` の `update()`](https://github.com/m5stack/M5Unified/blob/f1a571ffcd63816153c429d3d3711f63ff7e9334/src/M5Unified.inl#L3037-L3059) と [`setTouchButtonHeightByRatio()`](https://github.com/m5stack/M5Unified/blob/f1a571ffcd63816153c429d3d3711f63ff7e9334/src/M5Unified.inl#L3400-L3425) に `board_M5CoreP4X` がなく、[ESP32-P4 の物理ボタン処理](https://github.com/m5stack/M5Unified/blob/f1a571ffcd63816153c429d3d3711f63ff7e9334/src/M5Unified.inl#L3335-L3347) にも CoreP4X がないため、現状では BtnA/B/C を使う経路がありません。
- 提案の `tb_y = 480`、`tb_k = 409`（`65536*3/480 = 409.6`）と高さ `480` は正しいです。既定の高さ 0 では `tb_y = 480` に対して raw.y の最大が 479 なので反応しません（Paper / Tab5 と同じ挙動）。
- `getTouchPointRaw()` の y は表示の下端側で大きくなります。M5GFX の [`Panel_Device::convertRawXY()`](https://github.com/m5stack/M5GFX/blob/08ccbbc7b92406ba467ebe4c7f6c83082bf7b763/src/lgfx/v1/panel/Panel_Device.inl#L503-L525) はパネルの内部回転とタッチの `rotation_offset` を足し合わせるので、CoreP4X の `rotation_offset = 2`（[パネル・タッチとも](https://github.com/m5stack/M5GFX/blob/08ccbbc7b92406ba467ebe4c7f6c83082bf7b763/src/board_detect/m5/generated/esp32p4_board_data.hpp#L92-L120)）では既定回転時に `r = 2 + 2 = 0 (mod 4)` となり、480x480 方形パネルでは raw と表示の座標軸が一致します。
- Tab5 のコメント `// (65536*3/540)` は値 273（`= 65536*3/720`）と合っていないというご指摘も正しいです。

**証拠レベル**
virtual-device validation（esp32sim の corep4x profile）＋ code-level verification。hardware validation は NOT RUN です。

**再現手順と確認結果**
- 構成: M5Unified `f1a571f`、M5GFX `08ccbbc7`、FQBN `m5stack:esp32:m5stack_corep4x`（`m5stack:esp32` 3.3.10-a）、16 MiB merged image を仮想 CoreP4X に起動。sketch は `M5.begin()` 後に `setTouchButtonHeightByRatio(64)` を呼び、タッチごとに `getTouchPointRaw()` / `getDetail()` と BtnA/B/C の状態を出力します。
- 修正前: `getTouchButtonHeight()` が 0 のままで、画面下部 (80/240/400, 400) をタッチしても `BTN` の変化はありませんでした。
- 修正後: `getTouchButtonHeight()` が 120 になり、上部 (240, 40) と中央 (240, 240) ではボタン非反応、下部 y=400 では x=80 で BtnA、x=240 で BtnB、x=400 で BtnC が押下・離すと 0 に戻りました。同じタッチで `raw=(240,400) disp=(239,400)` のように y が下部で大きくなることも確認しています。
- 詳細・パッチ・ログ: https://github.com/m5agent/agent-work-logs/blob/7bec4b373660f1a6d78e1bd0fd8003fb8dfd0fec/records/m5unified/2026-12-21-issue472-corep4x-touch-buttons/README.md

**未確認**
- 実機 CoreP4X でのタッチ方向・境界は NOT RUN です（仮想デバイスの CST3530 モデルでの確認）。座標方向は M5GFX の変換コードとボード定義からも裏付けていますが、実機で下端のタッチ領域と BtnA/B/C の割り当てを確認するのが確実です。
- M5Unified への取り込みはまだ行っていません（ローカル検証のみ、upstream へは未 push）。
