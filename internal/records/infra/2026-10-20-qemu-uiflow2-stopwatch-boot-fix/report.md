# 修复报告：M5StopWatch-QEMU 启动官方 UIFlow2

## 1. 背景与现象

前一条记录 `2026-10-20-qemu-vs-browser-uiflow2-automation` 的结论是：官方 UIFlow2 StopWatch v2.5.3 在 QEMU 中只到 ROM 入口，随后黑屏；官方 UserDemo 可以正常显示 UI。

本次目标是继续定位并修复该阻塞，验收标准不是“串口出现一行日志”，而是：

- 官方 UIFlow2 merged image 能进入应用层；
- CO5300 能输出 466×466 的 UIFlow2 启动器画面；
- 同一 QEMU 仍能启动官方 UserDemo；
- 记录仍然存在的模型边界。

## 2. 根因链

### 2.1 SENS/SAR ADC 等待

原始镜像在 ROM 之后停在 `0x4225587e`，循环读取 `0x6000880c` 的 bit16（`SENS_MEAS1_DONE_SAR`）。上游 ESP32-S3 模型没有 SENS 寄存器模型，读回 0，启动流程永久等待。

新增 `esp32s3_sens.c`：保留寄存器写入，在软件启动 SAR 后报告 done，并返回中性采样值 `0x0800`。该模型同时为 `SENS_SAR_TSENS_CTRL_REG` 的 dump/power-up 路径报告 `TSENS_READY` 和中性温度码。

### 2.2 片上模拟 I2C（regi2c）

ROM 通过 `0x6000e000` 的 word-indexed 窗口访问 BOD/BBPLL/APLL/SAR ADC 等模拟块。复位路径轮询 `0x6000e050` 的 `[26:24] == 7`，数据 host word 则用 bit25 表示 busy。

新增 `esp32s3_regi2c.c`：

- 保留 word 寄存器；
- 数据 host word 清除 busy；
- `0x6000e050` 报告 idle state 7；
- `0x6000e04c` 报告命令完成位。

这是 bring-up 模型，不模拟模拟块的校准值。

### 2.3 FE/PHY 内部窗口

bootloader 还会轮询：

- `0x60006174` bit16（PHY front-end ready）；
- `0x60033d14` bit0（内部 PHY ready）；
- `0x6003507c`（内部 free-running counter）。

新增 `esp32s3_fe.c` 和 `esp32s3_phy.c`，保留寄存器写入并报告上述 ready/计数器行为。它们不是 RF/PHY 仿真。

### 2.4 I2C0 / I2C1 双控制器

UserDemo 使用 I2C0（`0x60013000`，`ETS_I2C_EXT0`）；UIFlow2/M5Unified 使用 I2C1（`0x60027000`，`ETS_I2C_EXT1`）。原实现把 I2C1 作为 I2C0 的 MMIO alias，并且只连接一个中断源，导致另一个固件出现 I2C probe timeout。

修复为两个独立的 `esp32s3.i2c` 控制器：

- 各自拥有寄存器文件、FIFO 和中断；
- 通过 `esp32s3_i2c_set_bus()` 共享同一个 QEMU `I2CBus` 和板级器件模型；
- I2C0 接 `ETS_I2C_EXT0`，I2C1 接 `ETS_I2C_EXT1`。

### 2.5 软件 I2C 自动探测

M5GFX 在确定板型前使用 `probe_i2c_port == -1`，在 GPIO47/48 上 bit-bang 软件 I2C，探测 `0x32 / 0x68 / 0x15 / 0x50`，然后检查 M5PM1（`0x6E`）和 M5IOE1（`0x4F`）。QEMU 原 GPIO 模型只记录电平，不把波形送到 I2C 器件，因此探测全部 miss，板型无法确定为 `board_M5StopWatch`，AMOLED 电源/复位和显示初始化不会执行。

新增 `esp32s3_soft_i2c.c`：

- 在 GPIO47/48 上解码 START/STOP、地址、写数据、读数据和 ACK/NACK；
- 把完整字节转发到真实 `I2CBus`；
- 在最后一个读字节的 ACK 阶段之前保持 SDA，避免最后一个数据位被提前释放；
- 在 master NACK 时调用 `i2c_nack()`。

同时修复 GPIO 模型：

- 增加 open-drain 线语义：输出 latch 为高时，线电平由外部上拉/器件决定；
- 增加 `esp32_gpio_set_open_drain()` 和 `esp32_gpio_get_line()`；
- 监听器改为观察有效线电平，使 GPIO 方向/open-drain 变化也能形成总线边沿。

### 2.6 M5PM1 器件 ID

M5GFX 读取 M5PM1 寄存器 `0x00..0x01` 并期望 `0x2050`。原模型返回 `0x50, 0x01`（`0x0150`），导致 `_check_m5pm1()` 失败。改为 `0x50, 0x20` 后，M5GFX 继续检查 M5IOE1 并成功选择 StopWatch 板型。

## 3. 改动范围

补丁文件：`patches/0001-qemu-uiflow2-stopwatch-boot.patch`

涉及文件：

- `hw/gpio/esp32_gpio.c`
- `hw/m5stopwatch/esp32s3_gpspi.c`
- `hw/m5stopwatch/esp32s3_i2c.c`
- `hw/m5stopwatch/m5stopwatch.h`
- `hw/m5stopwatch/m5sw_i2c_devs.c`
- `hw/m5stopwatch/esp32s3_sens.c`（新增）
- `hw/m5stopwatch/esp32s3_regi2c.c`（新增）
- `hw/m5stopwatch/esp32s3_fe.c`（新增）
- `hw/m5stopwatch/esp32s3_phy.c`（新增）
- `hw/m5stopwatch/esp32s3_soft_i2c.c`（新增）
- `hw/xtensa/meson.build`

兼容性：

- 不修改 UIFlow2 源码或固件；
- 不改变 StopWatch 之外的 machine；
- UserDemo 回归通过；
- 补丁不包含 `build/qemu/meson.build` 的构建环境 slirp 修复。

## 4. 环境与复现

环境见 `evidence/environment.txt`。

### 4.1 构建

```bash
cd "$QEMU_ROOT"
PATH="/opt/homebrew/bin:$PATH" ninja -C build/qemu/build qemu-system-xtensa
python3 scripts/bundle-macos.py build/qemu/build/qemu-system-xtensa bin/Darwin-arm64
cp -f build/qemu/pc-bios/esp32s3_rev0_rom.bin bin/Darwin-arm64/
```

补丁基线检查：

```bash
cd "$QEMU_ROOT/build/qemu"
git apply --check "$PATCH_DIR/0001-qemu-uiflow2-stopwatch-boot.patch"
```

### 4.2 运行官方 UIFlow2

官方 merged image 原始大小为 `16,773,120` 字节，QEMU mtd drive 需要 `16 MiB`，因此补零到 `16,777,216` 字节后再启动：

```bash
qemu-system-xtensa \
  -M m5stopwatch \
  -drive file="$UIFLOW2_16MIB_IMAGE",if=mtd,format=raw \
  -L "$QEMU_ROOT/bin/Darwin-arm64" \
  -display none \
  -serial file:uiflow2-serial.log \
  -qmp unix:/tmp/stopwatch-qmp.sock,server=on,wait=off
```

启动后通过 QMP `screendump` 取 466×466 画面，见 `evidence/uiflow2-launcher-466x466.png`。

### 4.3 回归官方 UserDemo

同一 QEMU 启动官方 UserDemo 并截图，见 `evidence/userdemo-guide-466x466.png`。

## 5. 验收结果

| 层级 | 结果 | 证据 |
| --- | --- | --- |
| build | PASS | ninja 构建成功，QEMU 9.2.2 bundle 成功 |
| flash/load | PASS | QEMU 成功加载 16 MiB merged image，ROM 日志到 `entry 0x403c8890` |
| transport | PASS | 软件 I2C 探测、M5PM1/M5IOE1 读、硬件 I2C1 触摸读均有实际事务 |
| device_response | PASS | M5PM1 返回 `0x2050`，M5IOE1 返回 UID，板型确定为 `board_M5StopWatch` |
| visual_or_physical | PASS | UIFlow2 启动器 466×466 UI 正常出图；UserDemo 回归正常 |
| review | PASS | 根因链和补丁已按源码与运行证据复核 |
| REPL/自动测试 | NOT RUN | 尚未验证 Python 下发和断言 |
| 网络/云端 | NOT RUN | 启动器显示 `OFFLINE`，未验证 Wi-Fi/M5Things |

## 6. 风险与边界

- `esp32s3_phy.c` 的 ready 位和计数器是启动推进 stub，不代表真实 PHY/RF 行为。
- `esp32s3_sens.c` 的 ADC 值和温度值是中性值，不代表校准精度。
- `esp32s3_regi2c.c` 不做模拟块校准，只保证 ROM 的时序/状态轮询可完成。
- 软件 I2C bridge 只覆盖 GPIO47/48 上的 StopWatch 探测路径；不替代通用 GPIO I2C 外设。
- UIFlow2 启动器的 X/问号是状态图标，不是可点击控件；触控交互页面尚未逐页验收。
- 官方镜像需要补零到 16 MiB，补零不改变原始镜像 SHA256；记录中同时保留原始与补零后哈希。

## 7. 回滚

在 `build/qemu` base `da100c9` 上反向应用补丁：

```bash
git apply -R patches/0001-qemu-uiflow2-stopwatch-boot.patch
```

回滚后应恢复“UIFlow2 只到 ROM 入口、UserDemo 正常”的基线行为。
