# RX8130 weekday 寄存器编解码错误：复现、修复与虚拟设备验证

## 1. 问题来源与现象

m5stack/M5StamPLC#27（tmschutter，2026-12-12，英文，OPEN，0 评论）报告：`src/utils/rx8130/
rx8130.cpp` 把 RX8130CE 的 weekday 寄存器当 BCD 处理。报告的现象是：用
`M5StamPLC.setRtcTime()` 写入 `23:59:50`、`tm_wday = 5`，立刻 `getRtcTime()` 读回 5；
跨过午夜后读回 10，而正确值应为 6。

RX8130CE 应用手册把 `WDAY`（0x13）定义为 7 位 one-hot（bit0=Sunday … bit6=Saturday），
硬件在日期进位时把该位左移；其余日历寄存器（秒/分/时/日/月/年）才是 BCD。

## 2. 代码事实（v1.2.1）

`src/utils/rx8130/rx8130.cpp`：

- `setTime()` 第 103–105 行把 7 个字段统一 `dec2bcd()`，其中 `dec2bcd(tm_wday=5) = 0x05`，
  在 one-hot 语义下等于同时置了周日与周二两位；
- `getTime()` 第 125 行 `bcd2dec(raw & 0x7f)`，把 `0x0A` 解成 10；
- 月末/年末修正回写（第 170 行）同样用 `dec2bcd(time->tm_wday)`。

这解释了两段式现象：写入与读取用同一套错误编码，所以跨日前自洽；跨日时硬件对 `0x05`
做移位得 `0x0A`，解码就变成 10。`0x20`（周五）跨日应得 `0x40`（周六），正确解码为 6。

## 3. 环境与执行

- 本机 Device Service（`http://127.0.0.1:8787`），`device_id=stamplc`，runtime `esp32sim`，
  板级模型 `m5stack-stamplc`（ESP32-S3FN8、8 MiB flash、无 PSRAM、240×135 ST7789V2，
  `peripheral_status=simulated`）。板级模型按 M5StamPLC 1.2.1 `pin_config.h` 接线，
  RX8130 挂在内部 I2C（SDA 13 / SCL 15）地址 0x32。
- 固件：arduino-cli 1.6.0 + esp32 core 3.3.13，库 M5StamPLC 1.2.1 / M5Unified 0.3.1 /
  M5GFX 0.3.1。探针把 `src/utils/rx8130/rx8130.{h,cpp}` 与 `pin_config.h` 原样复制进 sketch，
  直接用库自带 `RX8130_Class`；`M5StamPLC.cpp` 因 esp-modbus 新 API 无法在 3.3.13 下编译，
  与本 bug 无关，未纳入探针。
- 探针 A 阶段：`setTime()` 写 `2026-01-01 23:59:50`、`tm_wday=5`，立即读寄存器与
  `getTime()`；等寄存器变化（≤45 s）再读一次。B 阶段：同样的时钟，直接向 0x13 写数据手册
  的 one-hot 值 `0x20`，验证解码侧。

命令与产物：

```bash
arduino-cli compile -b 'esp32:esp32:esp32s3:FlashSize=8M,PSRAM=disabled,PartitionScheme=default,CDCOnBoot=default'
esptool --chip esp32s3 merge-bin -o wday_probe.bin ... 0x0 bootloader 0x8000 partitions 0xe000 boot_app0 0x10000 app
# POST /api/v1/artifacts -> POST /api/v1/firmware(kind=merged) -> POST /api/v1/sessions(device_id=stamplc)
```

## 4. 证据

未修改库（artifact `6f8406d3…`）：

```
i2c_begin=1 rtc_present=1
[A after set(wday=5)] WDAY_REG=0x05 tm_wday=5 clock=2026-01-01 23:59:50
[A after midnight]    WDAY_REG=0x0A tm_wday=10 clock=2026-01-02 00:00:00
[B after one-hot write(0x20)] WDAY_REG=0x20 tm_wday=20 clock=2026-01-01 23:59:50
[B after midnight]    WDAY_REG=0x40 tm_wday=40 clock=2026-01-02 00:00:00
```

打补丁后（artifact `3d2049fd…`）：

```
i2c_begin=1 rtc_present=1
[A after set(wday=5)] WDAY_REG=0x20 tm_wday=5 clock=2026-01-01 23:59:50
[A after midnight]    WDAY_REG=0x40 tm_wday=6 clock=2026-01-02 00:00:00
[B after one-hot write(0x20)] WDAY_REG=0x20 tm_wday=5
[B after midnight]    WDAY_REG=0x40 tm_wday=6
```

两份串口全文见 `evidence/serial-before-fix.txt`、`evidence/serial-after-fix.txt`。

## 5. 修复

`patches/0001-fix-rx8130-wday-onehot.patch`：

- `setTime()`：`(uint8_t)(1U << (time->tm_wday & 7))`；
- `getTime()`：新增 `wdayToIndex()`，对 `raw & 0x7f` 取最低置位的位号（无置位时回 0）；
- 月末/年末回写：与 `setTime()` 相同的 one-hot 编码。

只改 weekday 三处，不触碰其他 BCD 字段与日期修正逻辑；在 v1.2.1 原文上
`git apply --check` 通过。行为变化：`getTime()` 的 `tm_wday` 由「误编码值」变为标准
`struct tm` 语义（0=周日），与修复前在前若干取值上可能巧合相同，下游若依赖错误编码需自查。

## 6. 未覆盖与风险

- 没有实机，VBAT 备份域、断电保持、真实晶振跨日 `NOT RUN`；跨日由模拟 RTC 虚拟时钟推进。
- 未验证 STOP 位、闹钟 `WADA` 比较路径；模拟器 `WADA` 比较按位与，同样假定 one-hot。
- 修复只在模拟器上跑过；正式发布前建议在 StamPLC 实机上做一次
  `setRtcTime(23:59:50, wday=5)` + 跨日读数。
- 环境边界：`M5StamPLC.cpp` 在 arduino-esp32 3.3.13 下编译失败（esp-modbus API 变更），
  属于独立的兼容性问题，未在本次处理范围内。
