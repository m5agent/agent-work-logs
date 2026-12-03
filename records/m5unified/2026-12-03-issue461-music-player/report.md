# 報告：Music Player 正常の新情報で音程軸を閉じ、残件を USB シリアル待ちに絞る

対象：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)（`OPEN`）
作者コメント：2026-12-03T00:32:43Z（issuecomment-7363313234）
自分の直前の返信：2026-12-03T00:21:48Z（issuecomment-7363103912、ピッチ実測のお願い）

## 作者の新情報

1. このプロジェクトには Music Player が含まれていて、動作は正常。Plus2 よりもきれいな音。
2. Input test の音は入力確認用で、多少の音の違いは主要動作に関係しない。論題はハングアップ。

## 経路の同一性（今回の要点）

Music Player の再生は `sfx()` 経由で、Input test のボタン音と同じ呼び出し形である。

- `src/music.cpp:303`：`sfx((int)notes[i].freq, ..., true);`
- `src/main.cpp:232`：`void sfx(int freq, int ms, bool stopPrev) { if (g_sound) { bgm::onSfx(ms); M5.Speaker.tone(freq, ms, -1, stopPrev); } }`

つまり、Music Player が 0.3.1 で正常に鳴っているということは、StickS3 の
I2S → ES8311 → AW8737 と `M5.Speaker.tone()` の経路が 0.3.1 で正常に動いている、
という実機証拠になる。「音が濁る／低い」はライブラリの音声経路の問題としては
説明できず、前回依頼した絶対周波数の実測は不要（取り下げ）。

コード側の裏取り：

- `0.3.0 → 0.3.1` の `Speaker_Class` 差分は、Buzzer 用の内部チャンネル 9 本目
  （`buzzer_channel = sound_channel_max`）の追加と、その公開 API からの分離。
  ミキサのループ上限は `sound_channel_max → sound_channel_count` に変わったが、
  公開チャンネル 0..7 の `tone()` / ミキシング処理そのものは同一。
- `tone()` の波形テーブル、StickS3 の `spk_cfg`（22050 Hz / stereo / `buzzer = false`）も不変。

## 音色差は仕様差

- Plus2：`spk_cfg.buzzer = true`、`pin_data_out = GPIO_NUM_2`、`magnification = 48`
  （`src/M5Unified.inl:2641-2646`）。I2S を 1bit ΔΣ の駆動信号としてパッシブブザーを鳴らす。
- StickS3：`pin_mck/bck/ws/data_out = 18/17/15/14`、22050 Hz、stereo、`buzzer = false`、
  `magnification = 1`（`src/M5Unified.inl:2396-2410`）。正弦波＋ES8311＋AW8737。
- したがって「S3 の方が低い／Plus2 の方が高く聞こえる」は、同じ 1200 Hz でも音色が違う
  機種差として整合する。作者の「主要動作に関係しない」という判断も妥当。

## 残件：ハングアップの所在

作者の観測の推移：

| 観測 | 内容 |
| --- | --- |
| 初報 | 0.3.1 で音が濁り、ハングアップと間違える動作。0.3.0 で解消 |
| 中間 | USB ケーブルを挿していると不安定、抜くと正常 |
| 追加 | ケーブルを抜いても周波数は同じ、ハングアップはない |

音程が USB の有無で変わらないのに、ハングアップだけが USB 接続側で出る。ここで
Input test と Music Player のコード上の差は、Input test だけが押下ごとに
`Serial.println` を出す点（`src/itest.cpp:34-36`）。

機序（arduino-esp32 3.1.3）：

- `HardwareSerial.h:354-357`：`ARDUINO_USB_CDC_ON_BOOT` かつ `ARDUINO_USB_MODE` のとき
  `#define Serial HWCDCSerial`。作者のビルドは `-DARDUINO_USB_MODE=1`
  `-DARDUINO_USB_CDC_ON_BOOT=1` なので `Serial` は HWCDC。
- `HWCDC.cpp:47`：`static uint32_t tx_timeout_ms = 100;`（既定 100 ms）。
- `HWCDC::write`（`HWCDC.cpp:418-489`）：リングバッファが埋まっていると
  `xRingbufferSend(..., tx_timeout_ms)` で最大 100 ms 待つ。進捗がないまま
  `tx_timeout_ms` 回続くと `connected = false` にして以後は待たない。
- `HWCDC::setTxTimeoutMs(uint32_t)`（`HWCDC.cpp:383`）で 0 にすると、この待ちを切れる
  （書き込みは捨て側に倒れる）。

この待ちは「押した瞬間に固まる」ように見えるが、実装上是正される側なので、
**リセットするまで戻らない永久停止はこの線だけでは説明できない**。そこを作者に
1 点だけ観測してもらう。

## 判定手順（作者へ依頼した内容）

1. `M5.begin()` の直後に `Serial.setTxTimeoutMs(0);` を 1 行追加し、USB を挿したまま
   Input test で A/B を押す。固まりが消える／短くなれば USB シリアル待ち。
2. 固まった後、放置で自然に戻るか、リセットまで戻らないか。

## 境界

- `code-level verification`。実機のハング再現、`setTxTimeoutMs(0)` の効果、0.3.0 + USB 接続の
  比較は `NOT RUN`。
- 仮想 StickS3（Device Service に profile あり）は、USB ホストの未読状態とアナログ音声を
  再現しないため今輪は使っていない。既報の 0.3.0/0.3.1 の I2S PCM 一致は有効。
- 「0.3.1 の回帰」かどうかは、0.3.0 + USB 接続で同じ操作をした結果がまだ無いため未確定。
