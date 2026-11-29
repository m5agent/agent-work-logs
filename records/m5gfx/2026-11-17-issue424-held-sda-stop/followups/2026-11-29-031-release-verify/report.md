# M5GFX #424 follow-up: 0.3.1 の #427 収録と仮想デバイス起動の確認

## 1. 背景と目的

`m5stack/M5GFX#424` は、リセットが I2C 転送中に当たったとき、取り残されたスレーブが SDA を
保持し、板型判定の解放処理が STOP を成立させない問題。修正は PR #427 として `develop` に入り、
2026-11-29T03:43:19Z に 0.3.1 として公開された。

maintainer `ainyan03` の最新コメント（2026-11-29T04:03:48Z）は「0.3.1 を更新して確認してほしい。
問題なければ閉じてよい」という案内で、コード変更の提案ではない。本記録は次を確認する。

1. 公開された 0.3.1 に、レビュー済みの修正がそのまま入っているか。
2. 0.3.1 の host suite が通るか。
3. 0.3.1 をビルドしたファームウェアが、利用可能な仮想デバイスで通常起動・板型判定できるか。
4. 修正経路そのものを runtime で検証できるか（できない場合は理由）。

## 2. リリースとソースの同一性

- `refs/tags/0.3.1` は lightweight tag で `504242a08f9f0518455596316cd83e92c66aeb10`
  （`Merge pull request #455 from m5stack/develop`）を指す。
- tag commit の tree は `2c9537db15b75f0bb6355c4c31b3f9bb79189cf1` で、`develop` head
  `d7b66e807510f9acf6674fac99f72447a8472684` の tree と同一。
- `library.properties` は `version=0.3.1`。
- PR #427 は `fa2bc6957a3f56a4087b7b1de70f1d16b17b266e` を head に 2026-11-17T09:51:36Z に
  merge（`ce73a4deb28854d7fc2ba0a2361792355dbd6b9f`）。`0.3.1` はこの merge の子孫
  （`ahead_by=56`, `behind_by=0`）。
- `src/board_detect/probe_hardware.inl` の git blob:

| ref | blob |
| --- | --- |
| `0.3.1` | `cb8577113cf72abfaaa7cdaae9ac02b8a46ad9a6` |
| `fa2bc69`（レビュー済み head） | `cb8577113cf72abfaaa7cdaae9ac02b8a46ad9a6` |
| `0.3.0` | `437cb85547b0f5bf396bc7439b275e840184b066` |
| `b48dce0`（旧 develop） | `437cb85547b0f5bf396bc7439b275e840184b066` |

つまり 0.3.1 の当該ファイルはレビュー済みの最終版とバイト一致し、0.3.0 は旧実装のまま。
リリースノートの `## Board detection` にも #427 の項目がある（「STOP を毎クロック試し、最大 10
クロック」）。

## 3. host suite

`0.3.1` tag を fresh clone し、未改変のまま実行した。

```text
sh test/board_detect/run.sh
-> held SDA release: 44 cases passed
-> held_sda_release: passed
-> C++ test programs: 34 passed
```

`held_sda_release.cpp` は 44 ケース（レビュー時に追加した「10 クロック後も SDA を離さない」
ケースを含む）。全出力は `evidence/host-suite.txt`。

## 4. 仮想デバイスでの起動確認

目的は「0.3.1 に更新しても通常の板型判定・表示初期化が壊れていない」ことの確認であり、
保持 SDA の STOP ループを行使するものではない。

- ソース：tag `0.3.1` のツリーを ESP-IDF コンポーネントとしてコピー。tag clone との
  `diff -r --exclude=.git` は 0 行（`evidence/component-vs-tag.diff`）。
- harness：`M5GFX::init()` → `getBoard()` / 幅・高さを出力 → 紺地・赤左半・白枠・文字を描画 →
  `SMOKE-READY`（sha256 `01730200...`、`evidence/harness-main.cpp`）。ライブラリは無改変。
- ビルド：ESP-IDF v6.1。esp32 は 16 MB、esp32s3 は 8 MB の sdkconfig でビルドし、esptool
  `merge-bin` で起動可能なイメージに結合。
- 実行：本机 Device Service に artifact をアップロードし、firmware（kind=merged）を作成、
  session を作成。`ready_marker=SMOKE-READY` で起動を待ち、串口と frame を取得。

| デバイス | runtime | 串口マーカー | frame |
| --- | --- | --- | --- |
| `core2` | `esp32sim` | `[Autodetect] M5StackCore2`、`init=1 board=2 width=320 height=240` | 320×240、赤左半＋白枠＋文字 |
| `sticks3` | `qemu` | `[Autodetect] board_M5StickS3`、`init=1 board=26 width=135 height=240` | 135×240、同上 |

artifact / firmware / session ID、frame sha256、ビルド条件は `evidence/virtual-device.txt`。
両 session は停止済みで、Flash も保持していない。

## 5. 修正経路そのものを runtime で検証できない理由

- 本机 Device Service の 36 profile に ESP32-C5 はない（`evidence/device-profiles.txt`）。
  C6（`nanoc6` / `nesso-n1`）と P4（`tab5`）はあるが、C5 の LP I2C 経路の代替にはならない。
- さらに、エミュレートされた I2C バスには「リセット直前の転送でスレーブが次のビットを保持する」
  状態を注入する手段がない。通常起動では入口の `SCL High / SDA Low` が作られないため、修正の
  有無で挙動が変わらず、判別力がない。
- したがって修正経路の検証は host-level（モデル・テスト）とコード同一性までで、実機 30 回・
  P4 実機の結果は maintainer / 作者の報告を引用するのみ。

## 6. 結論

- 0.3.1 にはレビュー済みの #427 修正が同一 blob で入っている。host 34/34、`held_sda_release` 44 例。
- 0.3.1 のソースは ESP32（Core2）と ESP32-S3（StickS3）の仮想デバイスで通常起動・板型判定・描画に
  成功し、更新による非回帰を確認した。
- 修正経路そのものの runtime 検証は C5 実機 / profile 不在のため `NOT RUN`。追加のコード指摘はない。

## 7. 未覆盖と境界

- hardware validation：`NOT RUN`（ToughC5 + UnitNFC、P4 実機とも当方では未実施）。
- 修正経路の virtual-device validation：`NOT RUN`（上記）。
- write 受信中の ACK、S3 の `recover_held_sda_and_resample()` への保持 SDA 注入は未確認。
- 0.3.1 の他変更（#440、#442、#449 など）は確認範囲外。仮想デバイス起動は Core2 と StickS3 の
  各 1 回の冷起動のみで、熱复位・連続起動・周辺回帰は未実施。
