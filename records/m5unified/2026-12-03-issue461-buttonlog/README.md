# M5Unified #461 追補：A/B ボタンログと PIO 側の PSRAM モード

- 日付：`2026-12-03`
- 結果：`REVIEW`（code-level verification：ログ・ソース・ビルド構成・公式資料の読取り。
  実機の音とアナログ段は `NOT RUN`、根因は未確定）
- 工作类型：`issue`
- 問題來源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)
  作者 Senshu-hiro2 の新コメント（2026-12-02T23:48:02Z、ボタン押下ログを提示）
- 対象ソース：`ADdevx/AD-Arcade-M5StickCPlus2` @ `3fde956`（v1.9.6）
- 環境：macOS arm64。実機・Windows / Arduino IDE 2.3.11 は無し。ログとソースの読取りのみ。

## 結論

- 提示されたログは v1.9.6 のソースが出力する文字列と一致する。`board=26` は
  `board_M5StickS3`（`boardName()` も "M5StickS3"）、`imu=1`、`pwrIsC=0` は StickS3 として
  期待どおり。基板の誤判定ではない。
- `A pressed` / `B pressed` は `src/itest.cpp:34-35` の `wasPressed()` から 1 回ずつ出て、
  その直後に `sfx()` が `tone(1200,15)` / `tone(1000,15)` を呼ぶ。入力イベントは取れている。
- `setup()` のバナー 2 行がログに含まれているため、アプリの起動ログ自体は取得できている。
  欠けているのは ROM ブートローダ直後の出力だけ。
- 作者の PIO 設定は `board_build.arduino.memory_type = qio_qspi` だが、StickS3 の PSRAM は
  8 MB **Octal** で、M5Stack 公式の PlatformIO 例は `qio_opi`。qio_qspi のままだと PSRAM が
  初期化されていない可能性が高い。その場合「PIO は正常」は PSRAM 無効側の結果であり、
  IDE（`PSRAM=opi`）との A/B は PSRAM の軸が揃っていない。
- 次の 1 変数は Arduino IDE の `PSRAM=Disabled` での再ビルド。前回依頼したが未実施。

## 証拠レベル

`code-level verification`。ログ、v1.9.6 のソース、添付 IDE ビルドログの FQBN、作者の
`platformio.ini`、M5Stack 公式の StickS3 仕様・PlatformIO 例、PlatformIO の SDK variant の
比較まで。実機 StickS3 の音・アナログ PA・電源は `NOT RUN`。音そのものは仮想デバイスでも
再現できない（アナログ段・スピーカー・実時間負荷をモデル化していない）。

## ファイル

- `report.md`：ログの読み取り、ソースとの突き合わせ、PSRAM モードの確認、次の実験、境界
- `run.json`：構造化記録
- `evidence/issue-comment-23-48.md`：今回のコメント原文
- `evidence/button-log-and-source.md`：ログと対応するソース行
- `evidence/psram-mode.md`：IDE / PIO の PSRAM 設定と公式資料、SDK variant の比較
- `evidence/reply.md`：公開した返信原文（投稿後に URL を追記）

## 未覆盖项

- 実機 StickS3 の音質、アナログ PA、電源（USB / 電池）：`NOT RUN`（実機なし）。
- PSRAM 無効時の 0.3.1、PIO を `qio_opi` にした場合の音：`NOT RUN`（作者への依頼）。
- Windows / Arduino IDE 2.3.11 の実行：`NOT RUN`（ログの読取りのみ）。
- バイト列の再比較は今回行っていない。デジタル PCM の一致は
  `records/m5unified/2026-12-02-issue461-sticks3-sound/` の結果をそのまま参照する。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7362591396>（1 条、日本語）
- 结论顺序：ログで板型・入力は正常 → 残るのは音声側かビルド構成 → PIO の `qio_qspi` は
  StickS3 の Octal PSRAM と不一致 → `psramFound()` の確認と、IDE の PSRAM=Disabled を
  1 変数で再試験。
- Issue は `OPEN` のまま。close / push / 他リポジトリ変更なし。
- 返信原文：`evidence/reply.md`（検証ログの URL を反映済み）。
