# 公開した返信（2026-12-03T00:36:59Z、issuecomment-7363393526）

https://github.com/m5stack/M5Unified/issues/461#issuecomment-7363393526

音楽プレーヤーのご報告、ありがとうございます。これで音程の軸は閉じられます。

**結論**
- 音楽プレーヤーは Input test と同じ `sfx()` → `M5.Speaker.tone(freq, ms, -1, true)` を通っています（`src/music.cpp:303` → `src/main.cpp:232`）。それが 0.3.1 で正常に、Plus2 よりきれいに鳴っているなら、StickS3 の I2S → ES8311 → AW8737 と `tone()` の経路は 0.3.1 で正常です。前回お願いしたチューナーでの実測は取り下げます。0.3.1 の差分でも、公開チャンネル 0..7 の `tone()` とミキシングは 0.3.0 と同じです。
- Plus2 は `buzzer = true`（1bit ΔΣ の矩形波、GPIO2、magnification 48）、S3 は正弦波＋コーデック＋スピーカーなので、音色が違うのは仕様差です。Input test の音を「主要動作に関係しない」とされた判断に同意します。
- 残るハングアップは音声側ではなく USB 接続側です。両者のコード上の差は、Input test だけが押下ごとに `Serial.println` を出す点（`src/itest.cpp:34-36`）です。このビルドの `Serial` は HWCDC（`ARDUINO_USB_MODE=1` / `ARDUINO_USB_CDC_ON_BOOT=1`）で、ホストが読んでいないと 1 回の書き込みが最大 100 ms 待ちます（arduino-esp32 3.1.3 `HWCDC.cpp`、既定 `tx_timeout_ms = 100`）。「ケーブルを抜くと正常」という報告と一致します。ただし 100 ms 進まないと `connected = false` にして以後は待たない実装なので、リセットするまで永久に固まるなら別の要因です。

**証拠レベル**
code-level verification（公開 v1.9.6 `3fde956` の `music.cpp` / `main.cpp` / `itest.cpp`、M5Unified 0.3.0→0.3.1 の差分、arduino-esp32 3.1.3 の `HWCDC.cpp` / `HardwareSerial.h`）。実機 StickS3 のハング挙動は NOT RUN です。仮想 StickS3 の profile はありますが（Device Service）、USB ホストの未読状態とアナログ音声を再現しないため今回は使っていません（既報の 0.3.0/0.3.1 の I2S PCM 一致は有効なままです）。

**お願い（1 分・1 か所）**
`M5.begin()` の直後に `Serial.setTxTimeoutMs(0);` を 1 行足して、USB を挿したまま Input test で A/B を押してみてください。固まりが消える、または短くなれば、原因は音声ではなく USB シリアルの待ちです。
あわせて観測を 1 点だけ。固まったあと放っておくと自然に戻りますか、リセットするまで戻りませんか。

**未カバー**
- 0.3.0 に USB を挿したまま同じ操作をした場合の比較（同じなら 0.3.1 の回帰ではありません）。
- 音楽プレーヤーを USB 接続のまま鳴らしたときに固まらないか。
