ご提案ありがとうございます。内容を確認し、CoreMatrix の M5GO Bottom 装着時の Port B / Port C は提案どおりのピン対応で正しいと判断しました。現状 `M5.getPin(port_b_in / port_b_out / port_c_rxd / port_c_txd)` が `-1` になる点も再現しています。本修正はまだ upstream へ push していません。

**結論**
- M5Unified `fb20bf9` の [`src/M5Unified.inl` の `_pin_table_port_bc`](https://github.com/m5stack/M5Unified/blob/fb20bf98cf73416bf15e004cd4b2237972900f7d/src/M5Unified.inl#L170-L198) では、`CONFIG_IDF_TARGET_ESP32C61` の欄が空のため CoreMatrix は `board_unknown` の `255`（`int8_t` で `-1`）になります。ご指摘のとおりです。
- 提案された行 `{ board_t::board_M5CoreMatrix, GPIO_NUM_4, GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8 }` の順序は、`_pin_table_port_bc` の列順（`pB p1,p2, pC p1,p2`）と一致しています。既存の ESP32 行では M-Bus pin4/10/15/16 が Port B IN/OUT、Port C RX/TX に対応しており、CoreMatrix の既存 [`_pin_table_mbus`](https://github.com/m5stack/M5Unified/blob/fb20bf98cf73416bf15e004cd4b2237972900f7d/src/M5Unified.inl#L407-L424) でも pin4=G4、pin10=G6、pin15=G7、pin16=G8 となっています。
- 原理図でも同じ対応を確認しました。Base M5GO Bottom（A014）の J4 pin4/10/15/16 は GPIO36 / GPIO26 / GPIO16 (U2_RXD) / GPIO17 (U2_TXD)、CoreMatrix V0.7 の JP3 pin4/10/15/16 は G4 / G6 / G7 / G8 です。したがって Port B IN=G4、Port B OUT=G6、Port C RX=G7、Port C TX=G8 で合っています。
- CoreMatrix（ESP32-C61）に DAC がなく Port B OUT (G6) がデジタル出力限定になるという補足も妥当です。M5Unified のピン表自体は DAC 能力を区別しないため、今回の行追加には影響しません。

**証拠レベル**
virtual-device validation（esp32sim の CoreMatrix profile）＋ code-level verification。hardware validation は NOT RUN です。

**再現手順と確認結果**
- 構成: M5Unified `fb20bf9`、M5GFX `504242a`、FQBN `m5stack:esp32:m5stack_corematrix`（`m5stack:esp32` 3.3.10-a）、16 MiB merged image を仮想 CoreMatrix に起動。sketch は `M5.begin()` 後に `getPin()` と M-Bus ピンを出力します。
- 修正前: `BOARD 152`、`PORTB in=-1 out=-1 PORTC rxd=-1 txd=-1`、`MBUS 4=4 10=6 15=7 16=8`。
- 修正後: `PORTB in=4 out=6 PORTC rxd=7 txd=8`、`MBUS 4=4 10=6 15=7 16=8`（M-Bus 側は変化なし）。
- 詳細・ローカル検証パッチ・ログ: https://github.com/m5agent/agent-work-logs/blob/974c44259f9890f5bc63988b739be4d4381c5df1/records/m5unified/2026-12-22-issue476-corematrix-m5go-portbc/README.md

**未確認**
- 実機 CoreMatrix に M5GO Bottom を装着した状態での Port B / Port C の電気的特性や UART/GPIO 通信は NOT RUN です（仮想デバイスでは M5Unified のピン表の値のみ確認）。
- M5Unified への取り込みはまだ行っていません（ローカル検証のみ、upstream へは未 push）。
