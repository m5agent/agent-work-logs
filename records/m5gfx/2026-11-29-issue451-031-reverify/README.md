# M5GFX #451 follow-up: 0.3.1 で C6 の Arduino SPI クロックを再確認

- 日期：`2026-11-29`
- 結果：`PASS`（virtual-device validation。hardware validation / SCLK 波形は `NOT RUN`）
- 工作类型：`issue`
- 問題来源：[m5stack/M5GFX#451](https://github.com/m5stack/M5GFX/issues/451)、
  maintainer `ainyan03` の 2026-11-29T04:03:56Z のコメント（0.3.1 リリース、更新後の確認依頼）
- 対象リリース：M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`
  （`master` と同一 commit を指す lightweight tag）
- レビュー済み修正：PR [#452](https://github.com/m5stack/M5GFX/pull/452) head
  `e1666e9c175725b426a7aef9e4b17622f1d9813a`（0.3.1 の祖先、ahead 4 / behind 0）
- 環境：macOS arm64；`arduino-cli 1.6.0` + `esp32:esp32 3.3.13`（ESP-IDF 5.5.5）；
  本機 Device Service の `nesso-n1` / `runtime=esp32sim`（Arduino Nesso N1、ESP32-C6、
  ST7789 135×240、SPI2、16 MB flash）

## 結論

- 0.3.1 でも、M5GFX の SPI バス初期化後に `PCR.spi2_clkm_sel` は 0（XTAL 40 MHz）のまま。
  Arduino `SPI` の 8 MHz / 2 MHz はそれぞれ 8 MHz / 2 MHz で、要求どおり。
  修正前（`603092a`）は同じ手順で sel=1（PLL 80 MHz）となり 16 MHz / 4 MHz だった。
- 表示経路も維持：ST7789 の初期化後は `clk_equ_sysclk=1`（40 MHz 書き込み）で、
  8 MHz / 2 MHz も上と同じ。画面 PNG の SHA-256 は #452 レビュー時の head と一致
  （`b9db9630…0ff258`）。
- 0.3.1 の `common.inl` に #452 の保存・復元が入っている（`:1086-1112`）。
  LovyanGFX `1.3.1` の同ファイルはバイト一致
  （SHA-256 `f366ff4c…c2860a`）で、「同じ修正が入っている」という説明と一致する。
- したがって、依頼された「更新後の確認」は C6 の報告経路について完了。残る問題は見つからない。
  Issue のクローズは依頼どおりこちらでは行わず、判断を maintainer に残す。

## 証拠レベル

`virtual-device validation`（Nesso N1 / ESP32-C6 / `esp32sim`、M5GFX 0.3.1、
Arduino-ESP32 3.3.13）。レジスタの読み戻しと画面取得による確認で、SCLK のピン波形と実機は
`NOT RUN`。実測周波数は mux と分周レジスタからの換算値。

## 关键证据

SPI 再現（`nesso_spi_repro`、merged sha256 `6ba5f33a…9b28b4`、`flash.verified=true`）：

| 段階 | `PCR_SPI2_CLKM_CONF` | sel | 分周 | 実効 SCLK |
| --- | --- | --- | --- | --- |
| boot | `0x00000000` | 0 (XTAL) | 1 | 40 MHz |
| Arduino 単独 8 MHz | `0x00000000` | 0 | 5 | 8 MHz |
| M5GFX バス初期化直後 | `0x00400000` | 0 | 5 | 8 MHz |
| その後 Arduino 8 MHz | `0x00400000` | 0 | 5 | 8 MHz |
| その後 Arduino 2 MHz | `0x00400000` | 0 | 20 | 2 MHz |

表示経路（`nesso_display_repro`、merged sha256 `1d00ec09…c581e2`）：
`display_init=1 width=135 height=240`、`after_display_init` は sel=0 /
`clk_equ_sysclk=1`（40 MHz）、`after_display_push` も同じ。Arduino 8 MHz → 8 MHz、
2 MHz → 2 MHz。`readRect` は `ffff` のままだが、仮想 ST7789 が RAMRD を実装していない
既知の境界で、回帰判定には使っていない。

- タグ・系譜・ファイル一致：`evidence/tag-facts.txt`
- ビルド、実行、セッション、フレーム：`evidence/build-info.txt`
- 生のシリアル：`evidence/serial-spi.txt`、`evidence/serial-display.txt`
- 画面：`evidence/frame-display.png`

## ファイル

- `report.md`：手順、レジスタ値、#452 レビューとの対照、境界
- `run.json`：構造化記録
- `evidence/tag-facts.txt`：タグ、系譜、`common.inl` の SHA-256 と修正位置
- `evidence/build-info.txt`：ツールチェーン、コマンド、イメージ SHA-256、runtime 同一性
- `evidence/serial-spi.txt`、`evidence/serial-display.txt`：仮想デバイスの生出力
- `evidence/frame-display.png`：表示後の画面
- `code/nesso_spi_repro/`、`code/nesso_display_repro/`：再現 sketch

## 已发布回复

- <https://github.com/m5stack/M5GFX/issues/451#issuecomment-7250483090>
  （1 条，日语；Issue 仍 `OPEN`，未关闭、未 push、未改他人仓库）

## 未覆盖项

- `hardware validation`：`NOT RUN`。本機に C6 実機（Unit C6L / Nesso N1）がなく、
  SCLK のピン波形も測っていない。
- `readRect` の読み戻し：`NOT RUN`（仮想 ST7789 は RDDID のみ）。
- ESP32-C2：作者の説明どおり未対応のまま。今回の確認対象外。
- C5 / C61 / H2 / P4 の実行確認：`NOT RUN`（#452 レビュー時の build-only / ソース対照のまま）。
- LovyanGFX 1.3.1：`common.inl` のバイト一致のみ。ビルド・実行は `NOT RUN`。
- 打刻後の Arduino Library Manager / PlatformIO / ESP コンポーネントレジストリ摄入：`NOT RUN`。
