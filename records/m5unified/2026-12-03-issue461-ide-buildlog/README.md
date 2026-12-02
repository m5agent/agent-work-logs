# M5Unified #461 追補：Arduino IDE ビルドログから見た「他のライブラリーの差異」

- 日付：`2026-12-03`
- 結果：`REVIEW`（code-level verification：添付ビルドログ・公開 `platformio.ini`・
  0.3.0→0.3.1 差分の比較。実機と IDE 実行は `NOT RUN`、根因は未確定）
- 工作类型：`issue`
- 問題來源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)
  作者 Senshu-hiro2 の新コメント（Input test で再現、PIO では問題なし、他ライブラリの差異か）
- 添付：Arduino IDE ビルドログ
  <https://github.com/user-attachments/files/35770002/Arduino-IDE-log.txt>
- 環境：Windows / Arduino IDE 2.3.11 / `m5stack:esp32` 3.3.10（作者側、ログ由来）。
  こちら側は macOS でログ・ソース・差分の読取りのみ。

## 結論

- 添付ログで使われているのは **M5Unified 0.3.1 / M5GFX 0.3.1 / Preferences 3.3.10** の
  3 つだけ。第三者のライブラリは無く、「他のライブラリーとの差異」ではない。
- PIO との差はライブラリ構成ではなく、**PSRAM 有効/無効、`-Os`/`-O2`、コア 3.3.10/3.1.3、
  g++ 14.2/13.2、qio 80 MHz/dio 40 MHz、`WIFI_MUSIC` の有無**、そしてスケッチのリビジョン。
- 0.3.1 で StickS3 の音声経路に入った変更は M5PM1 `0x16` の GPIO3 クリア 1 か所だけで、
  ビルド構成に依存しない。IDE 限定の症状はビルド構成側で説明するのが自然。
- このスケッチは `M5Canvas canvas(&M5.Display)` により `_psram = true` になり、PSRAM がある
  IDE ビルドでは 240×135 の canvas が PSRAM に置かれる（PIO は内部 RAM）。Input test は
  毎フレーム全画面を転送するため、ここが最も効く差分。根因は未確定。

## 証拠レベル

`code-level verification`。実機 M5StickS3 の音質・アナログ PA・電源、Windows / Arduino IDE
2.3.11 での実行、PSRAM を切った 0.3.1 の実機動作は `NOT RUN`。

## ファイル

- `report.md`：ビルドログの読み取り、PIO との比較、0.3.1 差分との突き合わせ、canvas の
  PSRAM 配置、結論と未確認
- `run.json`：構造化記録
- `evidence/arduino-ide-log-key-lines.txt`：添付ログから抽出した構成・ライブラリ・サイズの行
- `evidence/build-config-compare.md`：IDE / PIO の構成比較と出典
- `evidence/canvas-psram-notes.md`：canvas の PSRAM 確保経路のソース参照
- `evidence/issue-thread-latest.md`：今回のコメント原文
- `evidence/reply.md`：公開した返信原文

## 未覆盖项

- 実機 StickS3 の音、アナログ PA、電源（USB / 電池）：`NOT RUN`。
- Windows / Arduino IDE 2.3.11 のビルド・実行：`NOT RUN`（ログの読取りのみ）。
- PSRAM を切った 0.3.1 の実機動作：`NOT RUN`（作者への依頼）。
- PIO を IDE 構成（PSRAM + `-Os`）に寄せた再現：`NOT RUN`（作者への依頼）。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7361669836>（1 条、日本語）
- 返信は「他のライブラリの差異ではない → 構成差（まず PSRAM）→ PSRAM を切る／PIO を
  IDE 構成に寄せる」の順。Issue は `OPEN` のまま、close / push / 他リポジトリ変更なし。
- 返信原文：`evidence/reply.md`
