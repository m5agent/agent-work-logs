# M5Unified #472 0.3.2 リリース後の CoreP4X 画面内タッチボタン確認

- 日付：`2026-12-23`
- 結果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`issue` follow-up
- 問題来源：[m5stack/M5Unified#472](https://github.com/m5stack/M5Unified/issues/472)
- 対象リリース：`M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）、
  `M5GFX 0.3.2`（`7b6f7d104c910a924e679af249334c17f8d132c3`）
- 環境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a`；esp32sim 仮想 CoreP4X
  （16 MiB Flash / 32 MiB PSRAM、480x480 ST7102 + CST3530）

## 結論

ainyan03 の新コメントは、`#475` を含む M5Unified 0.3.2 での CoreP4X 画面内タッチボタンの
再確認と、問題なければ Issue をクローズしてほしいという依頼。0.3.2 の公開タグをソースから
ビルドし、仮想 CoreP4X で実行して次を確認した。

- `M5Unified 0.3.2` の `src/M5Unified.inl:3065-3069` に `board_M5CoreP4X` の
  `tb_w = 480` / `tb_y = 480` / `tb_k = 409` が入り、`:3453-3455` の
  `setTouchButtonHeightByRatio()` に高さ `480` が入っている。
- 仮想 CoreP4X のシリアル出力：`BOARD 31`、`DISP 480 x 480`、`TOUCH 1`、
  `setTouchButtonHeightByRatio(64)` 後に `BTNH 120`。
- 上部 y=40 と中央 y=240 のタッチではボタン非反応。下部 y=400 で x=80 → BtnA、
  x=240 → BtnB、x=400 → BtnC が押下され、離すと A/B/C とも 0 に戻った。
- `getTouchPointRaw()` は下端で y が大きく、`raw=(240,400) disp=(239,400)` を確認。

## 証拠の要約

- ビルド：`m5stack:esp32:m5stack_corep4x` で PASS。16 MiB merged image の SHA-256 は
  `4c26533732164b71065da4c2c9bf1ba4a1185f404f69a1266c5882277e70de85`。
- 仮想デバイス：session `9ceaff51be7c4319b0e379fc169b35b3`、`runtime=esp32sim`、
  `board=m5stack-corep4x`、runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`。
- 脱敏：記録は公開可能な情報のみ。内部エンドポイント、ローカルパス、装置固有識別子は含まない。

## 未確認

- 実機 CoreP4X でのタッチ方向・境界：`NOT RUN`（実機動作は ainyan03 の確認結果に依拠）。
- Issue のクローズ操作：実施していない（当方は外部 Issue をクローズしない。`OPEN` のまま）。
- `setTouchButtonHeight()` の直接指定：`NOT RUN`（`setTouchButtonHeightByRatio()` 経路で確認）。

## ファイル

- `report.md`：詳細報告
- `run.json`：構造化記録
- `code/touchbtn.ino`：最小タッチボタンプローブ
- `evidence/builds.txt`：ビルド条件と成果物ハッシュ
- `evidence/source-facts.txt`：0.3.2 の関連ソース位置
- `evidence/serial-ready.txt`：起動直後のシリアル
- `evidence/touch-results.json`：タッチ注入点とシリアル応答
- `evidence/session-summary-redacted.json`：実行環境とセッション概要

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/472#issuecomment-7987446414>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `ccd9a2c70124b57fe4df1ceb2791b120c0a9705d`；原文见 `evidence/reply.md`
