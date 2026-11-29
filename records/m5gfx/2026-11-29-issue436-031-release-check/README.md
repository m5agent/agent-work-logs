# M5GFX #436 follow-up: 0.3.1 に #439 の修正が入っていることの確認

- 日期：`2026-11-29`
- 结果：`REVIEW`（code-level verification のみ。hardware validation / virtual-device validation は `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5GFX#436](https://github.com/m5stack/M5GFX/issues/436)、maintainer `ainyan03` の
  2026-11-29T04:03:52Z のコメント
- 対象リリース：M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`
  （タグは master と同じ commit を指す lightweight tag）
- 比較対象：PR [#439](https://github.com/m5stack/M5GFX/pull/439) head
  `4b012d6e691b9d6281c244e7bb212169dd97e7f6`（レビュー時の head、マージ済み）
- 環境：macOS arm64。ESP32-C5 の実機なし。本機 Device Service の 36 profile に C5 なし

## 結論

- `0.3.1` タグの `src/lgfx/v1/platforms/esp32/common.inl` に、レビューした #439 の実装
  （`last_read_acked` と、LP / `state_read` / ACK 終端のときだけ STOP 前に `READ 1 byte + NACK`）
  がそのまま入っている。
- マージ済み head `4b012d6` と `0.3.1` の同ファイルの差分は、同じファイル内の別件
  （ESP32-C6 / C61 の Arduino SPI クロック源, #452）だけで、#439 の部分は変わっていない。
- LovyanGFX `1.3.1` の同ファイルは M5GFX `0.3.1` のものとバイト一致
  （SHA-256 `f366ff4c563a345ed16e11b1e4665cbf4d1fdaf563b0a1e487f97dca48c2860a`）。
  maintainer の「LovyanGFX 1.3.1 にも同じ修正」という説明と一致する。
- リリースノートにも #439 の項目がある（`## ESP32-C5 / C6 / P4 LP I2C` の最終項）。

したがって「リリースに修正が入っているか」は code-level で確認できた。ただし更新後の
ToughC5 での所要時間は当方では測れていない（C5 の実機も仮想デバイス profile もない）。

## 关键证据

- タグ：`refs/tags/0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`、`refs/heads/master` と同一。
  `library.properties` は `version=0.3.1`、`gitTagVersion.h` は LGFX 1.3.1。
- 系譜：`compare/4b012d6...0.3.1` → `status=ahead`、`ahead_by=33`、`behind_by=0`、
  `merge_base=4b012d6`（#439 の head がタグの祖先）。
- ファイル同一性：M5GFX `0.3.1` と LovyanGFX `1.3.1` の `common.inl` は `cmp` で identical。
- 実装位置（`0.3.1`、行番号）：`:1731` メンバ、`:2116-2118` 条件、`:2120` ダミー READ、
  `:2144` FIFO 破棄、`:2150` / `:2644` / `:2840` クリア、`:2918` 記録。
- 端末環境：Device Service `/api/v1/devices` は 36 profile、SoC 一覧に ESP32-C5 なし
  （C6 と P4 はあるが C5 の代替にならない）。

## 文件

- `report.md`：確認手順と境界
- `run.json`：構造化記録
- `evidence/tag-facts.txt`：タグ、系譜、sha256、PR head との差分
- `evidence/release-031.txt`：リリースメタデータと #439 の項目
- `evidence/device-profiles.txt`：C5 profile 不在の確認

## 未覆盖项

- hardware validation：`NOT RUN`（ESP32-C5 実機なし）。試作時の 51〜54 µs / 929 µs は
  リリース版の実測ではない。
- virtual-device validation：`NOT RUN`（C5 profile なし、esp-emulator に LP I2C コントローラの
  モデルなし）。host 単体テストはこの症状を行使しない。
- C6 / P4 の LP ポート回帰：`NOT RUN`（maintainer 側の計画）。
- 打刻後のレジストリ（Arduino Library Manager / PlatformIO / ESP コンポーネント）摄入：`NOT RUN`。

## 已发布回复

- <https://github.com/m5stack/M5GFX/issues/436#issuecomment-7250469748>
  （1 条，日语；issue 仍 OPEN、未 close、未 push、未改他人仓库）
