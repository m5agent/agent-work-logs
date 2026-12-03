# M5Unified #461 追補：「S3 の音が低い」のピッチ軸切り分け

- 日付：`2026-12-03`
- 結果：`REVIEW`（code-level verification：0.3.0→0.3.1 差分、`tone()`、I2S/ES8311 設定の読取り。
  実機の周波数測定は `NOT RUN`、回帰か機種差かは未確定）
- 工作类型：`issue`
- 問題來源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)
  作者 Senshu-hiro2 の新コメント（2026-12-03T00:17:40Z）
- 対象ソース：`m5stack/M5Unified` `0.3.0` / `0.3.1`
- 環境：macOS arm64。実機 StickS3 / Plus2 なし。ソースと差分の読取りのみ。

## 結論

- 作者の追加情報で軸が 3 つに整理できた。ピッチ（音量ではない）、モニターを閉じても同じ・
  ハングアップなし、M5GFX も 0.3.0 に戻していた。
- StickS3 の音程は「16 サンプル正弦波」「22050 Hz」「ES8311 の MCLK=BCLK（`0x01=0xB5`）」
  で決まる。ライブラリ内に音程を一定比でずらす要素はない。
- `0.3.0→0.3.1` で StickS3 の音声経路に入った差分は M5PM1 `0x16` のマスクと ES8311 有効化の
  順序だけで、周波数には効かない。波形テーブル・`tone()`・I2S 設定・ES8311 クロック値は同一。
- 作者の「低い」は M5StickC Plus2 との聴感比較。Plus2 は 1bit ΔΣ の矩形波をパッシブブザーで
  鳴らす別実装で、共振より低い 1200 Hz では基本波より共振・高調波が目立つ。S3 は正弦波＋
  コーデック＋スピーカー。**回帰か機種差かは現データでは決まらない**。
- 依頼は 2 点に絞った。3 秒のトーンをチューナーで実測すること、`sample_rate` と ES8311
  `0x01/0x02` を 0.3.0 / 0.3.1 の両方で読み出すこと。

## 証拠レベル

`code-level verification`。実機の周波数測定、Plus2 ブザーの実測、0.3.1 × core 3.3.10 の
実 BCLK/MCLK は `NOT RUN`。仮想 StickS3 は今回もピッチ判定に使っていない（PCM までで、
クロック段と音響をモデル化していない）。既報の PCM 一致はデジタル段の証拠として有効。

## ファイル

- `report.md`：ピッチを決める層、Plus2 との構成差、判定手順、境界
- `run.json`：構造化記録
- `evidence/issue-comment-00-17.md`：今回のコメント原文
- `evidence/code-facts.md`：0.3.1 の該当行と 0.3.0 との差分確認
- `evidence/reply.md`：公開した返信原文と URL（[issuecomment-7363103912](https://github.com/m5stack/M5Unified/issues/461#issuecomment-7363103912)）

## 未覆盖项

- 実機 StickS3 の実測周波数・録音：`NOT RUN`（実機なし）。
- Plus2 ブザーの実測周波数：`NOT RUN`。
- 0.3.1 × m5stack core 3.3.10 の I2S 実クロック：`NOT RUN`。
- 「0.3.0 のときも Plus2 より低かったか」は作者の回答待ち。
