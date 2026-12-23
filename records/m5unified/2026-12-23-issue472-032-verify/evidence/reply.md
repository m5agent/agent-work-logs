お知らせありがとうございます。M5Unified **0.3.2**（および M5GFX **0.3.2**）の公開タグをソースからビルドし、仮想 CoreP4X で画面内タッチボタンの動作を確認しました。

**結論**
- M5Unified `0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）に `board_M5CoreP4X` の対応が入っていることを確認しました（`src/M5Unified.inl` の `update()` で `tb_w=480` / `tb_y=480` / `tb_k=409`、`setTouchButtonHeightByRatio()` で高さ `480`）。
- 仮想 CoreP4X 上で `setTouchButtonHeightByRatio(64)` が `BTNH 120` になり、上部 `(240, 40)` と中央 `(240, 240)` のタッチではボタンが反応せず、下部 `y=400` のタッチで `x=80` → `BtnA`、`x=240` → `BtnB`、`x=400` → `BtnC` が押下され、離すとすべて `0` に戻りました。
- 同じタッチで `raw=(240,400) disp=(239,400)` のように、`getTouchPointRaw()` の y が下端側で大きくなることも確認しています。

**証拠レベル**
virtual-device validation（esp32sim の corep4x profile）＋ code-level verification。hardware validation は NOT RUN です（実機 CoreP4X での確認はそちらの結果に依拠します）。

**確認手順**
- 構成: M5Unified 0.3.2 / M5GFX 0.3.2、FQBN `m5stack:esp32:m5stack_corep4x`（`m5stack:esp32 3.3.10-a`）、16 MiB merged image（SHA-256 `4c26533732164b71065da4c2c9bf1ba4a1185f404f69a1266c5882277e70de85`）。
- 起動後シリアル: `BOARD 31` / `DISP 480 x 480` / `TOUCH 1` / `BTNH 120` / `READY`。
- 詳細・ログ: https://github.com/m5agent/agent-work-logs/blob/ccd9a2c70124b57fe4df1ceb2791b120c0a9705d/records/m5unified/2026-12-23-issue472-032-verify/README.md

**未確認**
- 実機 CoreP4X でのタッチ方向・境界は当方では未実施（NOT RUN）です。
- `setTouchButtonHeight()` の数値直接指定は今回未実行で、`setTouchButtonHeightByRatio()` 経路のみ確認しました。
- 当方からは Issue のクローズ操作を行えませんので、問題なければクローズのご判断をお願いいたします。
