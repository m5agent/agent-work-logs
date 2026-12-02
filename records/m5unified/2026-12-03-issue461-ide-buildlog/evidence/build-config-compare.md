# IDE / PIO ビルド構成の比較

出典：

- Arduino IDE 側：作者添付のビルドログ（2026-12-02、公開添付）
  <https://github.com/user-attachments/files/35770002/Arduino-IDE-log.txt>
- PIO 側：作者の PIO ビルドログ（同 Issue 内）と公開 `platformio.ini`
  <https://github.com/ADdevx/AD-Arcade-M5StickCPlus2/blob/d3e47ac/platformio.ini>
- ライブラリのコミットは PIO ログの `M5GFX @ 0.3.1+sha.504242a` /
  `M5Unified @ 0.3.1+sha.fb20bf9` と、M5GFX / M5Unified の 0.3.1 タグで一致。

| 項目 | Arduino IDE（添付ログ） | PIO `m5sticks3` |
| --- | --- | --- |
| FQBN / board | `m5stack:esp32:m5stack_sticks3` | `esp32-s3-devkitc-1` |
| コア | m5stack 3.3.10 | framework-arduinoespressif32 3.1.3 |
| ツールチェーン | `esp-x32` 2601 / g++ 14.2.0 | toolchain-xtensa-esp-elf 13.2.0 |
| PSRAM | `PSRAM=opi`（有効）、`-DBOARD_HAS_PSRAM` | なし（ログ「8 MB QD, No PSRAM」） |
| 最適化 | `-Os` | `-O2`（`[env] build_flags`） |
| Flash | qio / 80 MHz / 8 MB | qio 指定だがマージ後ログは dio / 40 MHz |
| 機能フラグ | `WIFI_MUSIC` 未定義（WiFi 系をリンクしない） | `WIFI_MUSIC` 有効（WiFi / WebServer / DNSServer / LittleFS / SD をリンク） |
| 使用ライブラリ | M5Unified 0.3.1、M5GFX 0.3.1、Preferences 3.3.10 | 同じ 0.3.1 タグ + WiFi 系 + SD |
| スケッチ | `AD-Arcade-196`（ログ内パス） | `AD-Arcade-195`（ログ内パス）、スクリーンショットは v1.9.5 |
| サイズ | 1,236,083 bytes（36%）/ RAM 87,616（26%） | 1,223,120 bytes（36.6%）/ RAM 85,288（26.0%） |

## 読み取り上の注意

- IDE ログは 176 行で、ライブラリ検出・スケッチ 32 ファイルのコンパイル・ライブラリの
  コンパイル・リンク・サイズ表示まで含む完全なビルド。`Compiling library` は
  M5Unified / M5GFX / Preferences の 3 つだけ。
- `WIFI_MUSIC` は `src/music.cpp` の `#ifdef WIFI_MUSIC` で WiFi / WebServer / DNSServer /
  LittleFS を取り込む。PIO のログではこれらがリンクされているため、PIO 側は
  `WIFI_MUSIC` 有効（または同等のコード）でビルドされている。
- したがって 2 つのビルドは、コア・PSRAM・最適化・Flash モード・機能フラグ・スケッチ
  リビジョンが同時に異なり、同一条件の A/B ではない。
