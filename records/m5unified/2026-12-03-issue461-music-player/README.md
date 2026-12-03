# M5Unified #461 追補：Music Player 正常の報告で音程軸を閉じ、残件を USB シリアル待ちへ絞る

- 日付：`2026-12-03`
- 結果：`REVIEW`（code-level verification：公開アプリ v1.9.6 の音声/入力経路、0.3.0→0.3.1 差分、
  arduino-esp32 3.1.3 の `HWCDC`。実機のハング挙動は `NOT RUN`）
- 工作类型：`issue`
- 問題來源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)
  作者 Senshu-hiro2 の新コメント（2026-12-03T00:32:43Z、issuecomment-7363313234）
- 対象ソース：`ADdevx/AD-Arcade-M5StickCPlus2` `3fde956`（v1.9.6）、
  `m5stack/M5Unified` `0.3.0` / `0.3.1`、`espressif/arduino-esp32` `3.1.3`
- 環境：macOS arm64。実機 StickS3 / Plus2 なし。ソース読取りのみ。

## 結論

- 作者の新報告は「Music Player は 0.3.1 で正常、Plus2 よりきれい」「Input test の音の差は
  主要動作に関係しない、論題はハングアップ」の 2 点。
- Music Player は Input test と同じ `sfx()` → `M5.Speaker.tone(freq, ms, -1, true)` を通る
  （`src/music.cpp:303` → `src/main.cpp:232`）。したがって StickS3 の I2S → ES8311 → AW8737 と
  `tone()` の経路は 0.3.1 で正常に鳴っている。**ピッチ軸はこれで閉じる**（前回依頼の
  チューナー実測は取り下げ）。
- Plus2 の音色差は仕様差（`spk_cfg.buzzer = true`、GPIO2、magnification 48 の矩形波）。
  S3 は正弦波＋コーデック＋スピーカー。作者の「Input test の音は入力確認用」も妥当。
- 残るハングアップは音声ではなく USB 接続側。Input test だけが押下ごとに `Serial.println` を
  出す（`src/itest.cpp:34-36`）。このビルドの `Serial` は HWCDC（`ARDUINO_USB_MODE=1` /
  `ARDUINO_USB_CDC_ON_BOOT=1`）で、ホスト未読時は 1 回の書き込みが最大 100 ms 待つ
  （`HWCDC.cpp`、既定 `tx_timeout_ms = 100`）。「ケーブルを抜くと正常」と整合する。
- ただし `HWCDC::write` は 100 ms 進まないと `connected = false` にして以後は待たないため、
  **リセットまで永久に固まるなら別要因**。ここは作者の観測が要る。
- 依頼は 1 か所に絞った：`M5.begin()` 直後の `Serial.setTxTimeoutMs(0);` と、
  固まった後「自然に戻るか／リセットまで戻らないか」の観測 1 点。

## 証拠レベル

`code-level verification`。実機 StickS3 のハング再現、`setTxTimeoutMs(0)` の効果、
0.3.0 + USB 接続での同一操作は `NOT RUN`。仮想 StickS3 の profile は Device Service にあるが、
USB ホストの未読状態とアナログ音声を再現しないため今輪は使っていない（既報の 0.3.0/0.3.1 の
I2S PCM 一致はデジタル段の証拠として有効）。

## ファイル

- `report.md`：経路の同一性、USB CDC 待ちの機序、判定手順、境界
- `run.json`：構造化記録
- `evidence/issue-comment-00-32.md`：今回のコメント原文
- `evidence/code-facts.md`：アプリと M5Unified・arduino-esp32 の該当行
- `evidence/reply.md`：公開した返信原文と URL

## 未覆盖项

- 実機 StickS3 のハング挙動と `setTxTimeoutMs(0)` の効果：`NOT RUN`（実機なし）。
- 0.3.0 に USB を挿したまま同じ操作をした場合の比較：未取得。
- Music Player を USB 接続のまま鳴らしたときに固まらないか：未取得。
- ハングが「見かけの停止（最大 100 ms 級）」か「永久停止」か：作者の観測待ち。
