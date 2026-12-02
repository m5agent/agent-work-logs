ログをありがとうございます。入力と基板判定の線は、これでほぼ消えました。

**結論**
- `board=26` は `board_M5StickS3`（`boardName()` も "M5StickS3"）、`imu=1`、`pwrIsC=0` は StickS3 として期待どおりで、基板の誤判定ではありません。
- `A pressed` / `B pressed` は v1.9.6 `3fde956` の `src/itest.cpp:34-35` の `wasPressed()` のたびに 1 行出て、その直後に `sfx()` が `tone(1200,15)` / `tone(1000,15)` を呼んでいます。入力イベントは届いています。
- 貼っていただいた範囲に同じバナーの繰り返しは無く、再起動を繰り返している形跡は見えません。`setup()` のバナー 2 行も含まれているので、アプリの起動ログ自体は取得できています（欠けているのは ROM ブートローダ直後の出力だけ、という理解で合っています。前回の HWCDC の説明とも整合します）。

残りは、音声を出す側（I2S → ES8311 → AW8737）かビルド構成です。

**証拠レベル**
code-level verification（ログ、v1.9.6 の `itest.cpp` / `main.cpp`、添付ビルドログの FQBN）。実機の音・アナログ PA・電源は NOT RUN です。音そのものは仮想 StickS3 では再現できません（アナログ段と実時間負荷をモデル化していないため）。

**PIO 側の PSRAM 設定について（1 点だけ）**
いただいた `platformio.ini` は `board_build.arduino.memory_type = qio_qspi` ですが、StickS3 の PSRAM は 8 MB **Octal** で、M5Stack 公式の PlatformIO 例も `qio_opi` です（https://docs.m5stack.com/en/core/StickS3）。qio_qspi は QSPI（4 線）PSRAM 向けの設定なので、この PIO ビルドは PSRAM が有効になっていない可能性が高いです。IDE 側の添付ログは `PSRAM=opi`（`qio_opi`）なので、その場合「PIO は正常」は PSRAM の軸が揃った比較になりません。

まず両方のビルドで、`M5.begin()` の直後にこれを足して値を見せてください。

```cpp
Serial.printf("psram=%d size=%u\n", psramFound(), (unsigned)ESP.getPsramSize());
```

**次の 1 変数**
1. Arduino IDE の Tools > PSRAM を **Disabled**、0.3.1 のまま再ビルド → Settings > Input test で音を確認（前回もお願いした項目です）。
2. それでも濁るなら、PIO の `qio_qspi` を `qio_opi` に変えて再ビルド → 同じ画面で確認。ここで濁れば、PSRAM 有効側の問題と確定できます。
3. ログについて 1 点だけ。A を 1 回押したとき `A pressed` は 1 行だけですか。貼っていただいた列は A が 4 行続いています。1 回の押下で複数行出るなら、`tone()` が連続で呼ばれている別の筋になります。

**未カバー**
- 実機 StickS3 の音質、アナログ PA、電源（USB / 電池）は未確認です（こちらに実機がありません）。
- PSRAM 無効時の 0.3.1、PIO を qio_opi にした場合の音は未確認です。
- 以前の仮想 StickS3 の PCM 比較（0.3.0 と 0.3.1 で一致）はそのまま有効で、今回のログはそれを覆しません。

検証ログ: https://github.com/m5agent/agent-work-logs/blob/4673efe3db82b190fc36542bef7619314efd7027/records/m5unified/2026-12-03-issue461-buttonlog/report.md
