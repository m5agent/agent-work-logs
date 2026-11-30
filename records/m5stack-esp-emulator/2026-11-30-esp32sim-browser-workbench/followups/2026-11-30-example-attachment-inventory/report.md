# #255 附件分组与原源码缺陷

基于正式 [生产运行 46405238255](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46405238255) 完成的 208 项追踪结果，重新核对 133 个待挂接源码的 SHA-256。104 个分组用例按源码引用的 Unit、Module 或外部附件区分。CoreS3 有 93 条 Unit、37 条 Module 和一条 IoT 控制器用例，Cardputer-ADV 有两个 CAP GPS 用例。正负对照已通过的六条 CAP 收发与该 133 条分开。

目录以主库 `d7ef480b1b7de9914f50fc085b446566f025fba4` 为准。Unit runtime profile 登记 158 条 implemented、2 条 planned。Unit 目录自身同时记录 5 simulated、120 partial、35 planned。每组保留具体“可复用组件”和 Unit 目录身份，61 组可以直接对应现有 Unit 条目。Module QRCode 的 PI4IOE5V6408 可复用。Unit QRCode 通过 I²C 寄存器交付数据，Module QRCode 的扫描数据经 M14 UART 交付。 legacy LoRa Module 与 Module QRCode 各四条；legacy 组中的两个 LoRa433 原例程先在构造函数参数处失败。

在原工作台 UIFlow2 v2.5.3 虚拟设备上复现的缺陷按源码锁定版本归档。原 CoreS3 固件 SHA-256 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Cardputer-ADV `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。

| 分类 | 原例程位置 | 实际来宾观察 |
| --- | --- | --- |
| DOCS-DEFECT | `examples/hardware/adc/adc_cores3_example.py` L26 | `ADC` 未从 `machine` 导入。补充导入的对照运行和画面更新通过。 |
| DOCS-DEFECT | `examples/hardware/pin/pin_cores3_example.py` L28–29 | `Pin` 未从 `machine` 导入。补充导入的对照运行和画面更新通过。 |
| DOCS-DEFECT | `examples/hardware/uart/cores3_echo_example.py` L33 | 整数传给 `UART.write()` 触发 buffer protocol 错误。编码为字节的对照使用真实 UART1。 |
| DOCS-DEFECT | `examples/hardware/wdt/wdt_cores3_example.py` L35 | `WDT` 未从 `machine` 导入。补充导入的对照运行通过。 |
| DOCS-DEFECT | `examples/system/wlan_sta/wlan_sta_cores3_example.py` L31、L39 | STA 配置前未激活，并在连接完成前读取 RSSI。真来宾报 `Wifi Not Connected`，在激活对照中捕获关联帧。 |
| UIFlow2 API mismatch | `examples/cap/cc1101/cc1101_cap_nfc_read_id_example.py` L59 | v2.5.3 来宾冻结的 `cap/cc1101.py` L301 构造调用传入 `chip`，目标构造函数报不支持的关键字。 |
| DOCS-DEFECT | `examples/module/lora/cores3_lora433_rx_example.py` L41 | `null` 未定义，参数求值时得到 NameError。 |
| DOCS-DEFECT | `examples/module/lora/cores3_lora433_tx_example.py` L34 | `null` 未定义，参数求值时得到 NameError。 |

本记录对最初六个待判源码/API 问题完成定位。两条 LoRa433 从附件待办移至已分类文档缺陷。以上为虚拟设备回执与源码对照。 [锁定官方源码树](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples) · [分组、固件和逐条证据](evidence.summary.json) · [原矩阵](https://github.com/m5agent/agent-work-logs/blob/8ab4206225a883e0999a26b67af5c68dd968deb2/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-example-matrix/report.md)
