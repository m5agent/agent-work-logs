# M5Unified #461: Arduino IDE ビルドログの比較（「他のライブラリーの差異」の確認）

## 1. 対象と今回の追加点

- リポジトリ / 番号：`m5stack/M5Unified#461`「Arduino IDE 2.3.11 でエラーになる」、状態 `OPEN`
- 作者：Senshu-hiro2
- 今回の新コメント（2026-12-02T23:06:50Z 更新）：
  <https://github.com/m5stack/M5Unified/issues/461>
  - 0.3.1 で M5StickS3 の音が濁る／不安定になる症状は変わらない（0.3.0 では問題なし）
  - 再現手順：Settings -> Input test で A / B ボタンを操作
  - PIO でビルドした場合は問題ない。Arduino IDE で使う他のライブラリーの差異か
  - Arduino IDE（M5Unified v0.3.1）のビルドログを添付
    <https://github.com/user-attachments/files/35770002/Arduino-IDE-log.txt>
  - スクリーンショット：Input test 画面（v1.9.5、PSRAM 8124.1/8192.0 kB free）
    <https://github.com/user-attachments/assets/70bc1a84-60be-4450-82bc-1000a2e60a0c>

前回までのやり取り（リンクエラーの切り分け、仮想 StickS3 での PCM 比較、PIO ビルドログの
確認）は繰り返さず、今回の「他のライブラリーの差異か」という問いと、添付ビルドログから
読める構成差だけを扱う。

## 2. 添付ビルドログの読み取り

ログは全 176 行で、ライブラリ検出・スケッチ 32 ファイルのコンパイル・ライブラリの
コンパイル・リンク・サイズ表示まで含む完全なビルド。主な事実：

- FQBN：`m5stack:esp32:m5stack_sticks3`
- コア：`m5stack` 3.3.10（`C:\Users\user\AppData\Local\Arduino15\packages\m5stack\hardware\esp32\3.3.10`）
- ツールチェーン：`esp-x32` 2601 / `xtensa-esp32s3-elf-g++` 14.2.0、`esp32s3-libs` 3.3.10
- コンパイルフラグ：`-Os`、`-DBOARD_HAS_PSRAM`、`-DARDUINO_USB_CDC_ON_BOOT=1`
- FQBN オプション：`PSRAM=opi`、`FlashMode=qio`、`FlashSize=8M`、`CPUFreq=240`、
  `PartitionScheme=default_8MB`
- 使用ライブラリ（`Alternatives for` と `Compiling library` の両方で確認）：
  - `M5Unified@0.3.1`（`c:\Users\user\Documents\Arduino\libraries\M5Unified`）
  - `M5GFX@0.3.1`（`c:\Users\user\Documents\Arduino\libraries\M5GFX`）
  - `Preferences@3.3.10`（m5stack コア同梱）
- 第三者のライブラリは無し。`WIFI_MUSIC` が未定義のため `WiFi` / `WebServer` /
  `DNSServer` / `LittleFS` は検出されず、`SD` / `SPI` も未使用
- 結果：リンク成功、スケッチ 1,236,083 bytes（36%）、グローバル 87,616 bytes（26%）
- 警告：`zelda.cpp:1047` の `-Wenum-compare` のみ

つまり、最初のリンクエラーは再現しておらず、「他のライブラリーとの差異」という説明を
支持する材料はログに無い。

## 3. PIO ビルドとの比較（公開 `platformio.ini` と PIO ログ）

| 項目 | Arduino IDE（添付ログ） | PIO `m5sticks3`（作者の PIO ログ + 公開 `platformio.ini`） |
| --- | --- | --- |
| ボード | `m5stack:esp32:m5stack_sticks3` | `board = esp32-s3-devkitc-1`（ログでも「8 MB QD, No PSRAM」） |
| コア | m5stack 3.3.10 | framework-arduinoespressif32 3.1.3 |
| ツールチェーン | g++ 14.2.0（esp-x32 2601） | toolchain-xtensa-esp-elf 13.2.0 |
| PSRAM | `PSRAM=opi`（有効） | なし |
| 最適化 | `-Os` | `-O2` |
| Flash | qio / 80 MHz | マージ後のログは dio / 40 MHz |
| 機能フラグ | `WIFI_MUSIC` 無効（WiFi 系をリンクしない） | `WIFI_MUSIC` 有効（WiFi / WebServer / DNSServer / LittleFS / SD をリンク） |
| ライブラリ | M5Unified / M5GFX 0.3.1 | 同じタグ（`fb20bf9` / `504242a`） |
| サイズ | 1,236,083 bytes / RAM 87,616 | 1,223,120 bytes / RAM 85,288 |

ライブラリのコミットは同じで、違うのはビルド構成と機能フラグ。さらに、ログのスケッチ
フォルダは `AD-Arcade-196`、PIO のログは `AD-Arcade-195`、スクリーンショットは v1.9.5 で、
同一ソースの A/B にはなっていない。

## 4. 0.3.1 のコード差との突き合わせ

`M5Unified` 0.3.0 (`96576a14…`) → 0.3.1 (`fb20bf98…`) で M5StickS3 の音声経路に入った
実質的な変更は、`src/M5Unified.inl` の M5PM1 `0x16` GPIO3 機能ビットのクリア
（`1 << 3` → `0x03 << 6`）1 か所だけ。`Speaker_Class` の変更は `M5.Buzzer` 用の内部
9 チャンネル追加が中心で、公開チャンネル 0..7 の `tone()` / ミキシングは 0.3.0 と同じ。
前回の仮想 StickS3 でも 0.3.0 / 0.3.1 の I2S PCM は 524,288 bytes 一致していた
（`records/m5unified/2026-12-02-issue461-sticks3-sound/`）。

この M5PM1 の書き込みはビルド構成に依存しないため、「Arduino IDE だけで濁る」ことを
0.3.1 のコード差だけでは説明できない。

## 5. IDE ビルドだけに効く構成差：canvas の PSRAM 配置

このスケッチは `src/main.cpp:12` で `M5Canvas canvas(&M5.Display);` を作り、
`src/main.cpp:545` で `canvas.createSprite(SCR_W, SCR_H)`（240 × 135、16 bpp =
64,800 bytes）する。M5GFX の `M5Canvas(LovyanGFX*)` コンストラクタは `_psram = true` を
設定する（`src/M5GFX.h:319`）ため：

- PSRAM 有効の Arduino IDE ビルド：canvas は PSRAM に確保される
  （`SpriteBuffer::reset` の `AllocationSource::Psram`、`src/lgfx/v1/misc/SpriteBuffer.inl:133`）。
  スクリーンショットの「PSRAM 8124.1/8192.0 kB free」＝約 68 kB 使用はこれと整合する。
- PSRAM なしの PIO ビルド：`heap_alloc_psram` が失敗して `AllocationSource::Dma`
  （内部 RAM）にフォールバックする（同 135-138 行）。

Input test は `present(0, 0); delay(10);` で毎フレーム全画面を描き直して転送するため、
canvas が PSRAM にあるか内部 RAM にあるかの差が最も出やすい経路。ここが IDE ビルドだけの
変数であり、PSRAM を切れば PIO 側と同じ配置になる。

## 6. 結論

- 「Arduino IDE 側の他のライブラリーとの差異」ではない。ログのライブラリは
  M5Unified 0.3.1 / M5GFX 0.3.1 / Preferences 3.3.10 の 3 つだけ。
- IDE と PIO の差は、PSRAM 有効/無効、`-Os`/`-O2`、コア 3.3.10/3.1.3、g++ 14.2/13.2、
  qio 80 MHz/dio 40 MHz、`WIFI_MUSIC` の有無、そしてスケッチのリビジョン。
- 0.3.1 の StickS3 音声経路の変更はビルド非依存の 1 か所だけなので、IDE 限定の症状は
  ビルド構成側（まず PSRAM 上の canvas 経路）で説明するのが自然。
- 根因は未確定。実機での切り分け（PSRAM を切る、PIO を IDE 構成に寄せる）を依頼する。

## 7. 証拠レベルと未確認

- `code-level verification`：添付ビルドログ、公開 `platformio.ini`、0.3.0 → 0.3.1 の差分、
  M5GFX の canvas 確保経路のソース確認。
- `NOT RUN`：実機 M5StickS3 の音質・アナログ PA・電源、Windows / Arduino IDE 2.3.11 での
  実行、PSRAM を切った 0.3.1 の実機動作。
- 仮想 StickS3 は今回使っていない。理由：仮想環境のコアは `esp32:esp32` 3.3.13 で、
  今回の差分要因（m5stack 3.3.10 + PSRAM 上の canvas 経路、実機の音響・アナログ段）を
  再現するモデルではないため。デジタル PCM の比較は前回記録で実施済み。

## 8. 返信で依頼した切り分け

1. Arduino IDE の Tools > PSRAM を Disabled にして 0.3.1 のまま再ビルドし、音が変わるか。
2. 変わらなければ PIO の `[env:m5sticks3]` に `board_build.arduino.memory_type = qio_opi` を
   足し、`-O2` を `-Os` にして再ビルドし、再現するか。
3. 比較を同一リビジョンで行う（`AD-Arcade-196` / `AD-Arcade-195` / v1.9.5 が混在している）。

## 9. リスクとロールバック

- こちら側の変更は無し（読み取りと記録のみ）。Issue は `OPEN` のまま、上游への push や
  他リポジトリの変更は行っていない。
- 記録の訂正が必要な場合は、この記録に follow-up を追記し、返信内容との差分を明示する。
