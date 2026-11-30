# CoreS3 UIFlow2 #255 示例导入复验

浏览器 WASM 虚拟设备验证。将 #255 矩阵中的 26 份原例程逐个送入 CoreS3 工作台。每条都从原始 SHA-256 核对源码后启动新来宾。26 条均在首个 `I2C` 调用抛出 `NameError`，程序文件只通过通配符导入 `hardware`。第二轮独立启动仅将该语句改为 `from hardware import I2C, Pin`，26 条均越过原导入故障。23 条随后到达附件检查或 I²C 缺设备诊断，ADC 例程到达 `ValueError: invalid pin`，另外两条进入循环。52 个 Worker 均在各自运行结束后关闭。

固定 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，工作台 `4b0c2cf3898812d6aedc97f8e27f4a87acfd6795`，fork `b32657331610c8d91e20f4fa8504fdba5ecd8152`，WASM `4f2779eb79a887df0bc4dc75d13ef34e5de47a6d6c1efeab9d0fa015db87f41c`。本地静态站由工作台导出工具生成。逐条摘要列出原码与诊断的 SHA-256、实际串口结果和两个来宾帧的摘要。

| 原例程 | 通配符导入 | 失败行 |
| --- | ---: | ---: |
| [acmeasure_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/ac_meausre/acmeasure_cores3_example.py#L30) | 8 | 30 |
| [adc_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/adc/adc_cores3_example.py#L24) | 8 | 24 |
| [angle8_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/angle8/angle8_cores3_example.py#L39) | 8 | 39 |
| [unit-bps-demo](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/bps/unit-bps-demo.py#L30) | 9 | 30 |
| [bytebutton_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/bytebutton/bytebutton_cores3_example.py#L34) | 7 | 34 |
| [cores3_cardkb_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/cardkb/cores3_cardkb_example.py#L29) | 9 | 29 |
| [co2_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/co2/co2_cores3_example.py#L32) | 8 | 32 |
| [co2l_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/co2l/co2l_cores3_example.py#L34) | 8 | 34 |
| [cores3_dac2_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/dac2/cores3_dac2_example.py#L22) | 8 | 22 |
| [cores3_dds_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/dds/cores3_dds_example.py#L22) | 8 | 22 |
| [cores3_digi_clock_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/digi_clock/cores3_digi_clock_example.py#L28) | 8 | 28 |
| [encoder8_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/encoder8/encoder8_cores3_example.py#L32) | 8 | 32 |
| [cores3_extencoder_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/extencoder/cores3_extencoder_example.py#L24) | 8 | 24 |
| [cores3_id_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/id/cores3_id_example.py#L21) | 8 | 21 |
| [cores3_joystick_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/joystick2/cores3_joystick_example.py#L61) | 8 | 61 |
| [cores3_kmeter_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/kmeter/cores3_kmeter_example.py#L24) | 9 | 24 |
| [cores3_kmeteriso_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/kmeteriso/cores3_kmeteriso_example.py#L24) | 9 | 24 |
| [neco_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/neco/neco_cores3_example.py#L26) | 8 | 26 |
| [unit-qrcode-demo](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/qrcode/unit-qrcode-demo.py#L34) | 10 | 34 |
| [cores3_relay4_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/relay4/cores3_relay4_example.py#L23) | 8 | 23 |
| [rfid_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/rfid/rfid_cores3_example.py#L27) | 8 | 27 |
| [scales_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/scales/scales_cores3_example.py#L30) | 8 | 30 |
| [cores3_scroll_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/scroll/cores3_scroll_example.py#L30) | 8 | 30 |
| [tmos_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/tmos/tmos_cores3_example.py#L62) | 9 | 62 |
| [tvoc_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/tvoc/tvoc_cores3_example.py#L35) | 8 | 35 |
| [ultrasonicio_cores3_example](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/ultrasonicio/ultrasonicio_cores3_example.py#L28) | 8 | 28 |

26 条各归类一次，每条在原矩阵中均标为待附件控制器。控制组的附件、GPIO 与最终例程行为另依实际装配验证。实机未执行。

[逐条摘要](evidence.summary.json) · [原矩阵](../2026-11-30-example-matrix/report.md)
