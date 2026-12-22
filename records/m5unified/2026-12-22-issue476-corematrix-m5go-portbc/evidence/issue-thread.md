# m5stack/M5Unified#476 条目元数据（抓取于 2026-12-22 UTC）

- 标题：CoreMatrix: M5GO Bottom 装着時の Port B / Port C を `_pin_table_port_bc` に追加してほしい
- URL：https://github.com/m5stack/M5Unified/issues/476
- 作者：GOB52（外部用户）
- 状态：OPEN
- 创建时间：2026-12-22T02:25:08Z
- 评论数：0
- 正文语言：日文

## 作者诉求

M5GO Bottom の公式ドキュメントで CoreMatrix が互換製品になっているため、
CoreMatrix に M5GO Bottom を装着したときの Port B / Port C を `M5.getPin()` で
取得できるよう、`src/M5Unified.inl` の `_pin_table_port_bc` に CoreMatrix の行を追加したい。

作者が提示した対応表：

| M5GO Bottom | M-Bus | Core (Basic) | CoreMatrix |
| --- | --- | --- | --- |
| Port B IN | 4 | G36 | G4 (ADC) |
| Port B OUT | 10 | G26 | G6 |
| Port C RX | 15 | G16 | G7 |
| Port C TX | 16 | G17 | G8 |

作者の提案：`_pin_table_port_bc` の `CONFIG_IDF_TARGET_ESP32C61` 欄に
`{ board_t::board_M5CoreMatrix , GPIO_NUM_4 ,GPIO_NUM_6 , GPIO_NUM_7 ,GPIO_NUM_8 }` を追加。

補足：CoreMatrix に DAC はないため Port B OUT (G6) はデジタル出力のみ。
