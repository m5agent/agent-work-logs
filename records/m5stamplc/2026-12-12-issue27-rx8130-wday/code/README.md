# wday_probe 复现工程

`wday_probe.ino` 用 M5StamPLC 1.2.1 自带的 `RX8130_Class`（`src/utils/rx8130`）在虚拟
StamPLC 上跑两个阶段：

- A 阶段：完全照 issue 报告，`setRtcTime()` 写 23:59:50 + `tm_wday = 5`，看寄存器值与
  `getRtcTime()` 返回值；
- B 阶段：同样的时钟，直接向 0x13 写数据手册的 one-hot 值 `0x20`（周五），验证解码侧。

## 依赖与构建

- arduino-cli 1.6.0，esp32 core 3.3.13
- M5StamPLC 1.2.1、M5Unified 0.3.1、M5GFX 0.3.1（`arduino-cli lib install`）
- 把 `M5StamPLC/src/utils/rx8130/rx8130.{h,cpp}` 与 `M5StamPLC/src/pin_config.h` 原样复制到
  sketch 的 `src/rx8130/`、`src/` 下，即可绕开 `M5StamPLC.cpp` 在 esp-modbus 新 API 下的编译错误。

```bash
arduino-cli compile -b 'esp32:esp32:esp32s3:FlashSize=8M,PSRAM=disabled,PartitionScheme=default,CDCOnBoot=default' \
  --build-path /tmp/build-wday ./wday_probe
esptool --chip esp32s3 merge-bin -o wday_probe.bin --flash-mode qio --flash-freq 80m --flash-size 8MB \
  0x0 wday_probe.ino.bootloader.bin 0x8000 wday_probe.ino.partitions.bin 0xe000 boot_app0.bin 0x10000 wday_probe.ino.bin
```

## 运行

把 `wday_probe.bin` 作为 `kind=merged` 固件导入本机 Device Service，`device_id=stamplc`，
会话起来后读 `/api/v1/sessions/<id>/serial`。每个阶段最多等 45 s 跨过午夜。
