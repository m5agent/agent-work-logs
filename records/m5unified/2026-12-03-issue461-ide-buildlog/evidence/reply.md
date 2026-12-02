ビルドログを確認しました。最初のリンクエラーは解消していて、リンクも通っています（スケッチ 1,236,083 bytes / 36%）。

**結論**
「Arduino IDE 側の他のライブラリーとの差異」ではありません。このログで実際に使われているのは M5Unified 0.3.1、M5GFX 0.3.1、コア同梱の Preferences 3.3.10 の 3 つだけで、第三者のライブラリーは 1 つも入っていません（`WIFI_MUSIC` が無効なので WiFi / WebServer も未使用）。PIO のログでは逆に WiFi / WebServer / DNSServer / LittleFS / SD がリンクされているので、ライブラリー構成はむしろ PIO 側のほうが多いくらいです。

| | Arduino IDE（添付ログ） | PIO `m5sticks3` |
| --- | --- | --- |
| コア / コンパイラ | m5stack 3.3.10 / g++ 14.2.0 | framework 3.1.3 / g++ 13.2.0 |
| PSRAM | `PSRAM=opi`（有効） | なし（`esp32-s3-devkitc-1`） |
| 最適化 | `-Os` | `-O2` |
| Flash | qio / 80 MHz | dio / 40 MHz（マージ後） |
| ライブラリ | M5Unified・M5GFX・Preferences のみ | + WiFi / WebServer / SD など |

0.3.1 で StickS3 の音声経路に入った実質的な変更は M5PM1 `0x16` の GPIO3 ビットクリア 1 か所だけで、これはビルド構成に依存しません。公開チャンネル 0..7 の `tone()` とミキシングは 0.3.0 と同じで、以前お伝えした仮想 StickS3 の PCM も一致していました。したがって「IDE だけで濁る」は 0.3.1 のコード差だけでは説明できません。0.3.0 と 0.3.1 の差と、IDE と PIO の差は別の軸なので、まず後者を 1 変数で切り分けたいです。

いま一番疑わしいのは PSRAM です。このスケッチは `M5Canvas canvas(&M5.Display)` で `_psram = true` になり、PSRAM がある IDE ビルドでは 240×135 の canvas（64,800 bytes）が PSRAM に置かれます。PIO は PSRAM なしなので内部 RAM です。Input test は毎フレーム全画面を描き直して転送するので、この差が一番効く経路です。

**証拠レベル**
code-level verification（添付ビルドログ、公開 `platformio.ini`、0.3.0→0.3.1 の差分、M5GFX の canvas 確保経路）。実機 StickS3 の音、Windows / Arduino IDE 2.3.11 での実行は NOT RUN です。仮想 StickS3 は今回使っていません（実機の音響・アナログ段と、PSRAM 上の canvas 転送の実時間特性を再現するモデルではないため）。

**次にお願いしたいこと**
1. Arduino IDE の Tools > PSRAM を **Disabled** にして、0.3.1 のまま再ビルド → 音がきれいになるか。
2. 変わらなければ、PIO の `[env:m5sticks3]` に `board_build.arduino.memory_type = qio_opi` を足し、`[env]` の `-O2` を `-Os` にして再ビルド → ここで濁れば、原因は IDE ではなくビルド構成と確定できます。
3. 比較は同じリビジョンでお願いします。ログは `AD-Arcade-196`、PIO のログは `AD-Arcade-195`、スクリーンショットは v1.9.5 で、同一ソースの A/B になっていません。

**未確認**
- 実機の音質、アナログ PA、電源（USB / 電池）は未確認です。
- PSRAM を切った 0.3.1 が実機でどうなるかは未確認です（こちらに StickS3 実機がありません）。

検証ログ: https://github.com/m5agent/agent-work-logs/blob/b5c21001e0f09e1dc501a602375344c10d6a15b2/records/m5unified/2026-12-03-issue461-ide-buildlog/report.md
