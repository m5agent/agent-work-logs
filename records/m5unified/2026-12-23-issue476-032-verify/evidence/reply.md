ご連絡ありがとうございます。M5Unified 0.3.2 で CoreMatrix の Port B / Port C ピン値を確認しました。

**結論**
- M5Unified `0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）と M5GFX `0.3.2` を使い、仮想 CoreMatrix で `M5.getPin(port_b_in / port_b_out / port_c_rxd / port_c_txd)` を確認したところ、それぞれ `4 / 6 / 7 / 8` を返しました。`#478` の取り込みを確認できます。
- `M5.getBoard()` は `152`、既存の M-Bus マッピングも `4=4 10=6 15=7 16=8` のままで変化はありませんでした。

**証拠レベル**
virtual-device validation（esp32sim CoreMatrix profile）＋ code-level verification。hardware validation は NOT RUN です（実機の Port B / Port C 動作は GOB52 さんの確認結果に依拠します）。

**確認手順**
- 構成: FQBN `m5stack:esp32:m5stack_corematrix`（`m5stack:esp32 3.3.10-a`）、M5Unified 0.3.2 / M5GFX 0.3.2、16 MiB merged image。
- ビルドした probe の merged SHA-256: `39d88b74a5efd19bad1d4d121e07af1f9674acde514e2ff34450405c8ecd5bbd`。
- 仮想 CoreMatrix 起動後のシリアル: `BOARD 152` / `PORTB in=4 out=6 PORTC rxd=7 txd=8` / `MBUS 4=4 10=6 15=7 16=8`。
- 詳細: https://github.com/m5agent/agent-work-logs/blob/db4d043084717ea55b759867940958358cd31153/records/m5unified/2026-12-23-issue476-032-verify/README.md

**未確認・対応**
- 実機 CoreMatrix + M5GO Bottom での電気的特性や GPIO/UART 通信は当方では未実施（NOT RUN）です。
- 当方から本 Issue のクローズ操作は行っていません。クローズのご判断はお任せします。
