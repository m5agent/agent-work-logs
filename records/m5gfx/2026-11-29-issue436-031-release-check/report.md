# M5GFX #436 / 0.3.1 リリース確認レポート

## 背景

`m5stack/M5GFX#436` は「LP I2C ポートで ACK 終端の read の後、`endTransaction()` が
`TRANS_COMPLETE` を待ち切って 25 ms で `connection_lost` になる（ToughC5 のタッチで
`M5.update()` が毎回 37〜80 ms 止まる）」という issue。原因分析と案 B（STOP 前に
`READ 1 byte + NACK`）は当方と報告者 `GOB52` で合意し、PR #439 として実装・レビュー・
マージ済み（head `4b012d6`, 2026-11-23）。

2026-11-29T03:43Z に M5GFX `0.3.1` が公開され、maintainer `ainyan03` が
2026-11-29T04:03:52Z に #436 へ「#439 を含む 0.3.1 をリリースした。更新して確認してほしい。
LP I2C では ACK 終端 read の後に STOP 前に 1 バイト NACK で読むので `endTransaction()` は
待ち切らなくなっている。LovyanGFX 1.3.1 にも同じ修正。問題なければ閉じてよい」とコメントした。

本記録は、そのコメントに対して「リリースに修正が入っているか」を当方の環境で確認できる
範囲で確かめたもの。実行時の所要時間は C5 実機がないため確認していない。

## 確認した事実

1. タグの実体
   - `git ls-remote` で `refs/tags/0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`。
     `refs/heads/master` も同じ commit。GitHub API では `object.type=commit`（lightweight tag）。
   - `library.properties` は `version=0.3.1`、`src/lgfx/v1/gitTagVersion.h` は
     `LGFX_VERSION_MAJOR/MINOR/PATCH = 1/3/1`（LovyanGFX 側の版数と一致）。
2. #439 の系譜
   - `repos/m5stack/M5GFX/compare/4b012d6e691b9d6281c244e7bb212169dd97e7f6...0.3.1` は
     `status=ahead`, `ahead_by=33`, `behind_by=0`, `merge_base=4b012d6`。
     レビューした head はタグの祖先で、巻き戻しはない。
3. リリース中の実装
   - `src/lgfx/v1/platforms/esp32/common.inl`（`0.3.1`）に `last_read_acked` があり、
     `:2116-2118` の `isLpPort && state_read && last_read_acked` の条件で `:2120` に
     `i2c_cmd_read, 1, true`（NACK）を STOP の前に積む。`:2144` で RX FIFO の残りを破棄し、
     `:2150` でフラグを落とす。`:2644`（`restart`）と `:2840`（read 開始）でもクリア、
     `:2918` で `!last_nack` を記録する。レビュー時の指摘（失敗時に古い値を残さない、
     HP / NACK 終端を変えない、ダミー read の意図）はコードとコメントに反映されている。
4. レビュー時 head との差
   - 同ファイルの差分は 20 行のみで、内容は ESP32-C6 / C61 の Arduino SPI クロック源を
     復元する #452 のガード。I2C の STOP 経路には触れていない。
5. LovyanGFX 1.3.1
   - `lovyan03/LovyanGFX` の `1.3.1` タグの同ファイルは M5GFX `0.3.1` と `cmp` で identical。
     SHA-256 は両方 `f366ff4c563a345ed16e11b1e4665cbf4d1fdaf563b0a1e487f97dca48c2860a`。
6. リリースノート
   - `## ESP32-C5 / C6 / P4 LP I2C` の最終項に #439 の説明がある（ACK 終端 read の後に
     1 バイト NACK を読んで STOP する、HP と NACK 終端は不変）。
7. 端末側の検証可否
   - 本機 Device Service `/api/v1/devices` は 36 profile。SoC に ESP32-C5 はなく、
     `esp32-c5 / toughc5` に一致する profile は 0。C6 と P4 はあるが C5 の代替にはならない。
   - esp-emulator にも LP I2C コントローラのモデルがないため、この症状は仮想デバイスで
     再現できない（既存の #439 レビュー時と同じ制約）。

## 判定

- 「0.3.1 に #439 の修正が入っている」: 確認できた（code-level verification）。
- 「0.3.1 で `endTransaction()` が待ち切らない」: 当方では未実行。実測は ToughC5 を持つ
  報告者側の確認に依存する。
- issue のクローズ: 報告者/maintainer の実行確認を待つのが妥当。当方からは close しない
  （外部 issue を勝手に閉じない運用）。

## 実行環境とコマンド

- macOS arm64。
- `git ls-remote https://github.com/m5stack/M5GFX.git 'refs/tags/0.3.1*' 'refs/heads/master' 'refs/heads/develop'`
- `gh api repos/m5stack/M5GFX/git/ref/tags/0.3.1`
- `gh api "repos/m5stack/M5GFX/compare/4b012d6e691b9d6281c244e7bb212169dd97e7f6...0.3.1"`
- `curl -fsSL https://raw.githubusercontent.com/m5stack/M5GFX/0.3.1/src/lgfx/v1/platforms/esp32/common.inl`
- `curl -fsSL https://raw.githubusercontent.com/lovyan03/LovyanGFX/1.3.1/src/lgfx/v1/platforms/esp32/common.inl`
- `sha256sum`, `cmp`, `diff`
- ローカル Device Service `GET /api/v1/devices`（loopback。エンドポイントとトークンは記録しない）

## 未覆盖项とリスク

- hardware validation: `NOT RUN`。C5 実機がない。リリース版での 51〜54 µs / 929 µs は
  試作時の値で、当方の再測ではない。
- virtual-device validation: `NOT RUN`。C5 profile 不在、LP I2C モデル不在。
- host 側の単体テストやビルドはこの症状（実機の SDA 保持）を行使しないため、代替にならない。
- C6 / P4 の LP ポート回帰、長時間・他スレーブとの共存: `NOT RUN`（maintainer 側の計画）。
- タグ公開後の各レジストリ摄入: `NOT RUN`。
- ロールバック: 記録のみで、リポジトリやサービスへの変更はしていない。
