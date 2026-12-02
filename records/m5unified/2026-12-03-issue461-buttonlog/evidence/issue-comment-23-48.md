# 新コメント（2026-12-02T23:48:02Z、Senshu-hiro2）

出典：<https://github.com/m5stack/M5Unified/issues/461>
コメント ID：`IC_kwDOGL8F788AAAABttXsvg`

````text
まだ起動時のシリアルモニタのログは確認できませんが、
A, Bボタンを押した時のログは得られました。

ボタンを押す都度、以下のように表示されます。
```
[AD Arcade] v1.9.6 board=26 (M5StickS3) imu=1 pwrIsC=0
[AD Arcade] nvs used=283/630 boots=16 sd=-1 restored=0
[AD Arcade] input test v1.9.6 board=26 (M5StickS3)
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] B pressed
[AD Arcade] B pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
```
````

補足：直前のコメント（2026-12-02T23:01:06Z）には `platformio.ini` の `[env:m5sticks3]`
（`board_build.arduino.memory_type = qio_qspi`、`-DBOARD_HAS_PSRAM`、`-O2`）と、
Arduino IDE のビルドログ添付（`Arduino-IDE-log.txt`）がある。
