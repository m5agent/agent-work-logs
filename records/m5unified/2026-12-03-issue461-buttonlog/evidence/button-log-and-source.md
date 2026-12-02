# ボタンログと v1.9.6 の出力箇所

対象：`ADdevx/AD-Arcade-M5StickCPlus2` @ `3fde956`（v1.9.6、2026-12-02）

| ログ行 | 出力箇所 |
| --- | --- |
| `[AD Arcade] v1.9.6 board=26 (M5StickS3) imu=1 pwrIsC=0` | `src/main.cpp:526` |
| `[AD Arcade] nvs used=283/630 boots=16 sd=-1 restored=0` | `src/sdbak.cpp:142` |
| `[AD Arcade] input test v1.9.6 board=26 (M5StickS3)` | `src/itest.cpp:18` |
| `[AD Arcade] A pressed` | `src/itest.cpp:34` |
| `[AD Arcade] B pressed` | `src/itest.cpp:35` |

## ソース抜粋

`src/main.cpp:526`：

```cpp
Serial.printf("[AD Arcade] v%s board=%d (%s) imu=%d pwrIsC=%d\n", AD_VERSION, (int)M5.getBoard(), boardName(), (int)M5.Imu.isEnabled(), (int)g_pwrIsC);
```

`src/main.cpp:212-230`（`boardName()`）は `board_t::board_M5StickS3` のとき `"M5StickS3"` を
返す。ログの `board=26 (M5StickS3)` はこの組。

`src/itest.cpp:34-35`：

```cpp
if (M5.BtnA.wasPressed()) { nA++; Serial.println("[AD Arcade] A pressed"); sfx(1200, 15); }
if (M5.BtnB.wasPressed()) { nB++; Serial.println("[AD Arcade] B pressed"); sfx(1000, 15); }
```

`src/main.cpp:232`：

```cpp
void sfx(int freq, int ms, bool stopPrev) { if (g_sound) { bgm::onSfx(ms); M5.Speaker.tone(freq, ms, -1, stopPrev); } }
```

`src/itest.cpp:30`（StickS3 では PWR セルを出さない）：

```cpp
static bool pwrShown() { return M5.getBoard() != m5::board_t::board_M5StickS3; }
```

## 読み取り

- `A/B pressed` は `wasPressed()` のエッジで出ており、直後に 15 ms のトーンが鳴る。
  入力が届いていない・板を誤判定している、という説明は成立しない。
- `pwrIsC=0` は StickS3（PWR を PM1 側で読む）として整合。`PWR pressed` 行が出ないのも
  `pwrShown()` が StickS3 で false のため。
- ログに `setup()` バナーが含まれるため、アプリ起動ログは取得できている。取得できて
  いないのは ROM ブートローダ直後の出力だけ。
- 押下 1 回あたりの行数は、この列だけでは確定できない（A が 4 行連続する箇所がある）。
