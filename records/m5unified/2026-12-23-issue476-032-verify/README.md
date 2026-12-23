# M5Unified #476 0.3.2 リリース後の CoreMatrix Port B/C 確認

- 日付：`2026-12-23`
- 結果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`issue` follow-up
- 問題来源：[m5stack/M5Unified#476](https://github.com/m5stack/M5Unified/issues/476)
- 対象リリース：`M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）、
  `M5GFX 0.3.2`（`7b6f7d104c910a924e679af249334c17f8d132c3`）
- 環境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a`；esp32sim 仮想 CoreMatrix
  （16 MiB Flash / 8 MiB PSRAM）

## 結論

ainyan03 の新コメントは、`#478` を含む M5Unified 0.3.2 での
`M5.getPin(port_b_in / port_b_out / port_c_rxd / port_c_txd)` の再確認と、
問題なければ Issue をクローズしてほしいという依頼。0.3.2 の公開タグをソースからビルドし、
仮想 CoreMatrix で実行して以下を確認した。

- `M5Unified 0.3.2` の `src/M5Unified.inl:187` に
  `{ board_M5CoreMatrix, GPIO_NUM_4, GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8 }` が入っている。
- 仮想 CoreMatrix のシリアル出力：`BOARD 152`、
  `PORTB in=4 out=6 PORTC rxd=7 txd=8`、`MBUS 4=4 10=6 15=7 16=8`。
- 前回のローカルパッチと同じ値で、M-Bus マッピングにも変化はない。

## 証拠の要約

- ビルド：`m5stack:esp32:m5stack_corematrix` で PASS。16 MiB merged image の SHA-256 は
  `39d88b74a5efd19bad1d4d121e07af1f9674acde514e2ff34450405c8ecd5bbd`。
- 仮想デバイス：session `30c75e11f0e64f9b98ea5cf79029da5f`、`runtime=esp32sim`、
  `board=m5stack-corematrix`、runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`。serial 693 bytes。
- 脱敏：記録は公開可能な情報のみ。内部エンドポイント、ローカルパス、装置固有識別子は含まない。

## 未確認

- 実機 CoreMatrix + M5GO Bottom での電気的特性・GPIO/UART 通信：`NOT RUN`
  （実機動作は GOB52 の確認結果に依拠）。
- Issue のクローズ操作：実施していない（`OPEN` のまま）。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/476#issuecomment-7987382976>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复引用的公开记录：public commit `db4d043084717ea55b759867940958358cd31153`；原文见 `evidence/reply.md`

## ファイル

- `report.md`：詳細報告
- `run.json`：構造化記録
- `code/pinprobe.ino`：最小ピン表プローブ
- `evidence/builds.txt`：ビルド条件と成果物ハッシュ
- `evidence/serial.log`、`evidence/serial-response.json`：仮想 CoreMatrix のシリアル
- `evidence/runtime-identity.json`、`evidence/session-summary.json`：実行環境とセッション
- `evidence/reply.md`：公開した返信
