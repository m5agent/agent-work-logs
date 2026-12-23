# 報告：M5Unified #476 0.3.2 リリース後の CoreMatrix Port B/C 確認

## 問題と背景

`m5stack/M5Unified#476` は CoreMatrix に M5GO Bottom を装着した際の Port B / Port C が
`_pin_table_port_bc` に未登録で `-1` になる問題。2026-12-22 の当方返信で仮想 CoreMatrix 上で
修正値 `4 / 6 / 7 / 8` を確認し、その後 ainyan03 が `#478` を取り込んだ M5Unified 0.3.2 を
リリースし、当方に更新後の `M5.getPin(port_b_* / port_c_*)` の確認と Issue クローズを依頼した。

## 確認結果

- `M5Unified 0.3.2` タグ（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）の
  `src/M5Unified.inl:187` に CoreMatrix の行が存在する。
- タグ版の M5Unified と M5GFX 0.3.2 でプローブをビルドし、仮想 CoreMatrix で実行。
- シリアル出力：

```text
BOARD 152
PORTB in=4 out=6 PORTC rxd=7 txd=8
MBUS 4=4 10=6 15=7 16=8
```

## 環境と実行

- macOS arm64、arduino-cli 1.6.0、FQBN `m5stack:esp32:m5stack_corematrix`、
  platform `m5stack:esp32 3.3.10-a`
- M5Unified `0.3.2` / M5GFX `0.3.2`
- 16 MiB merged image を Device Service の corematrix esp32sim プロファイルへ投入し、
  session `30c75e11f0e64f9b98ea5cf79029da5f` で起動、serial 取得後に `purge=0` で停止。

## 証拠レベル

virtual-device validation（esp32sim CoreMatrix profile）＋ code-level verification。
hardware validation は NOT RUN。実機の電気的特性や UART/GPIO 通信は当方では測定していない。

## 未実行・境界

- 実機 CoreMatrix + M5GO Bottom の検証：`NOT RUN`。
- Issue のクローズ：実施せず（`OPEN` 維持）。
- M5Unified 0.3.2 の仮想結果はピン表の戻り値のみを対象とし、実機の外設挙動は含まない。
