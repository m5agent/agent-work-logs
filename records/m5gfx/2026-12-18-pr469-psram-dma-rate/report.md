# M5GFX #469 评审报告：四线 PSRAM 高写时钟下的 Bus_SPI CPU 回退

## 1. 背景与目标

PR 标题：`Bus_SPI: send PSRAM through the CPU when quad PSRAM cannot keep up`，作者 `ainyan03`，
base `develop d16677c`，head `8d92587`。作者报告：ESP32-S3 上 80 MHz 四线 PSRAM 作为 SPI DMA 源、
SPI 写时钟为 80 MHz 单线时，DMA 读 PSRAM 速度跟不上，TX FIFO 欠载导致数据损坏；CoreS3 实测 600 次
push 出现 7 次 `OUTFIFO_EMPTY_ERR`，40 MHz 为 0 次。PR 在 `CONFIG_SPIRAM_MODE_QUAD` 下按实际分频后的
写时钟判断外部 RAM 是否可走 DMA，并在不可走 DMA 时把 `writeBytes`、`addDMAQueue`、`execDMAQueue`
改为按寄存器分块由 CPU 发送。

本记录只做只读评审，不修改上游代码、不 push、不关闭 PR。

## 2. 改动与代码核对

改动两个文件：

- `src/lgfx/v1/platforms/esp32/Bus_SPI.hpp:274-283`：新增 `_psram_dma_rate_ok`、
  `use_psram_dma()` 与 `write_bytes_by_register()`。
- `src/lgfx/v1/platforms/esp32/Bus_SPI.inl:632-648`：在 `beginTransaction()` 计算写分频处，
  仅当 `LGFX_PSRAM_DMA_CAPABLE` 且 `CONFIG_SPIRAM_MODE_QUAD` 时计算实际输出时钟
  `write_hz = freq_apb / (pre+1) / (n+1)`（`SPI_CLK_EQU_SYSCLK` 时取 `freq_apb`），并与
  `psram_mhz * 500000 / (_is_quad_spi ? 4 : 1)` 比较。`CONFIG_SPIRAM_SPEED` 未定义时按 40 MHz。
- `Bus_SPI.inl:1099`：`writeBytes()` 的外部 RAM 对齐分支改用 `use_psram_dma()`；不可走 DMA 时
  递归 `writeBytes(..., use_dma=false)`，长度 ≥1024 时直接 CPU 分块输出，<1024 时经内部 flip buffer
  后对内部 RAM 走 DMA。
- `Bus_SPI.inl:1293-1303`：`write_bytes_by_register()` 以 ≤64 B 分片调用 `writeBytes(piece, n, true, false)`，
  避免长 `writeBytes` 使用 flip buffer，从而不覆盖调用方即将入队的 `getDMABuffer()` 缓冲区。
- `Bus_SPI.inl:1310-1330`：`addDMAQueue()` 遇到外部 RAM 且当前不可走 DMA 时，先排空已有队列并 `wait()`，
  再经 `write_bytes_by_register()` 发送。
- `Bus_SPI.inl:1386-1425`：`execDMAQueue()` 在当前不可走 DMA 且任一描述符位于外部 RAM 时，整个队列
  按描述符顺序由 CPU 发送（`_dma_queue_bytes = 0` 后返回）；否则沿用原首描述符对齐/裁剪与 DMA 路径。

核对要点：

- `setClock()` 会清 `_last_freq_apb = 0`（`Bus_SPI.hpp:175`），下一次 `beginTransaction()` 会重新计算
  `clkdiv_write` 与 `_psram_dma_rate_ok`，因此时钟切换会在下一次事务生效。
- 阈值单位与作者说明一致：80 MHz 四线 PSRAM 对应单线 40 Mbit/s 上限（80 MHz 写时钟走 CPU，40 MHz 走
  DMA）；四线 QSPI 输出按 4 条数据线缩放为 10 MHz 时钟上限，作者已注明该缩放未实测。
- 混合队列若含外部 RAM，整队由 CPU 按顺序发送；内部描述符也走 `write_bytes_by_register()`，顺序不变
  且不使用 flip buffer。
- 非四线 PSRAM（八线/十六线）与非 `LGFX_PSRAM_DMA_CAPABLE` 目标不进入新判断，行为不变。
- 板型默认值核对：`bus_freq_write = 80000000` 仅出现在 Dial 与 StopWatch（`src/board_detect/m5/generated/esp32s3_board_data.hpp:793,1083`）；
  Dial 无 PSRAM、StopWatch 为八线 PSRAM；CoreS3 实测默认写时钟 40 MHz，与“默认不受影响”一致。
- PR CI 37/37 全部通过（含 Arduino-ESP32 2.0.17/3.1.3/3.3.13/4.0.0 与 IDF 5.x/6.0.2 构建）。

## 3. 环境

- 主机：macOS arm64；arduino-cli；Arduino-ESP32 `3.3.13`（ESP-IDF 5.5）。
- 目标板型：`esp32:esp32:m5stack_cores3`；生成的 `sdkconfig.h` 中
  `CONFIG_SPIRAM_MODE_QUAD=1`、`CONFIG_SPIRAM_SPEED_80M=1`、`CONFIG_SPIRAM_SPEED=80`。
- 库：M5GFX base `d16677c` 与 PR head `8d92587` 各一棵工作树；M5Unified `0.3.1`（`92eb60f`）。
- 虚拟设备：本机 Device Service `cores3` profile（`esp32sim`，机器 `m5stack-cores3`，ESP32-S3，
  16 MiB flash，8 MiB PSRAM，320x240 ILI9342C/E）。无实机。

## 4. 构建与运行时证据

探针源码见 `code/probe469.ino`，运行脚本见 `code/run_device.py`，构建脚本见 `code/build.sh`。
探针通过仅存在于探针 TU 的模板友元访问读取 head 新增的私有内联 `use_psram_dma()`（未修改 M5GFX
源码）；base 无该函数，串口打印 `psram_dma=-1`。

构建：

```
arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 --libraries ./libs \
  --build-path build_head --output-dir out_head probe469
arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 --libraries ./libs \
  --build-property "compiler.cpp.extra_flags=-DPROBE_BASE=1" \
  --build-path build_base --output-dir out_base probe469
```

产物 SHA256：

| 库版本 | app bin | merged bin |
| --- | --- | --- |
| head `8d92587` | `fa2786b47456df20a07a4b9bc29a8cb9c6126c2f8e8512e71e8a351f5f522373` | `71752e164b005544009a55471de42c6c4b13d2d462a92b56e5a435aff6376190` |
| base `d16677c` | `71278459dd93ff0d2ac6f96716e79d468e6589a1d120de0d65cde19dc125e03a` | `584bc3ea941d1399712076f9418bab733fd302995fcf2a6ca694d5b1194e3559` |

运行（两个镜像分别导入 `cores3` 会话，串口采集见 `evidence/serial-head.txt` / `serial-base.txt`）：

- 启动：`PROBE469 start reset=1`、`CFG mode_quad=1 speed=80`、`DISPLAY board=10 w=320 h=240 depth=16 clock=40000000`。
- PSRAM 分配：`SPRITE ptr=0x3c070b30 ext=1 size=28800 psram_total=8388608`；混合队列缓冲区
  `ps=0x3c077d34 ps_ext=1 dma=0x3fced1ac dma_ext=0`。
- head 路径选择：
  - `PATH A_80 clk=80000000 psram_dma=0`（走 CPU）
  - `PATH B_40 clk=40000000 psram_dma=1`（走 DMA）
  - `PATH C_80 clk=80000000 psram_dma=0`、`PATH D_40 clk=40000000 psram_dma=1`
  - `PATH E_80 psram_dma=0`、`PATH F_40 psram_dma=1`
  - `PATH G_BUILD clk=40000000 psram_dma=1` → `PATH G_RUN clk=80000000 psram_dma=0`
- base 串口路径行均为 `psram_dma=-1`（无新增判断），其余启动与缓冲区信息相同。

逐用例画面（所有用例 head 与 base 的 PNG 字节相同，解码像素完全一致；详见 `evidence/frame-checks.txt`）：

| 用例 | 时钟 | 路径 | 结果（320x240 帧采样） |
| --- | --- | --- | --- |
| A 全幅 120x120 PSRAM sprite `pushSprite` | 80 MHz | 每行整块 `writeBytes` CPU 回退 | 四象限红/绿/蓝/黄 + 黑底，14400 非黑像素 |
| B 同 A | 40 MHz | 对齐后 DMA | 与 A 帧完全相同 |
| C sprite 左移 10 px 出屏（逐行 `addDMAQueue`） | 80 MHz | `addDMAQueue` 外部 RAM CPU 回退 | 裁切后颜色正确，13200 非黑像素 |
| D 同 C | 40 MHz | DMA 队列 | 与 C 帧完全相同 |
| E PSRAM 400 B + 内部 `getDMABuffer()` 400 B 混合队列 | 80 MHz | PSRAM 部分 CPU、内部部分 DMA | 窗口上方红、下方绿，顺序正确 |
| F 同 E | 40 MHz | 整队 DMA | 与 E 帧完全相同 |
| G 40 MHz 建队，`setClock(80)` 后执行 | 40→80 MHz | `execDMAQueue` 检测到外部描述符，整队 CPU | 上方蓝、下方黄，顺序正确 |

以上覆盖了 PR 新增的三个回退点：`writeBytes` 外部 RAM 分支、`addDMAQueue` 外部 RAM 分支、
`execDMAQueue` 含外部描述符的整队回退；混合队列用例同时验证了 `getDMABuffer()` 内容不在
`addDMAQueue` 回退过程中被 flip buffer 覆盖。

## 5. 结论与影响面

未发现阻塞问题。默认配置下 40 MHz 写时钟维持原 DMA 路径；只有应用把四线 PSRAM 设备的写时钟提高到
阈值以上时才切换到 CPU 输出，属于保守修复。八线/十六线 PSRAM 与没有 PSRAM DMA 能力的目标不受影响。

回滚方式：revert 单个提交 `8d92587` 即恢复原行为。

## 6. 未覆盖项

- 实机：`NOT RUN`（无 ESP32-S3 实机；运行在 `esp32sim` 虚拟设备上）。
- PSRAM 带宽与 SPI DMA underflow 复现：`NOT RUN`。esp32sim 的 SPI DMA 从映射后的 PSRAM 取完整快照
  （`esp32s3/src/bus/dma.rs` 的 `append_mapped_bytes`），不模拟 PSRAM 带宽竞争、FIFO 欠载或逐字节
  timing，因此 base 在虚拟机上也能输出正确帧；7/600 次 `OUTFIFO_EMPTY_ERR` 与 3.60/4.07 ms 耗时对比
  只能引用作者实机数据，未在本环境复现。
- 四线 QSPI 输出（4 条数据线）阈值：`NOT RUN`（作者说明按字节率缩放、未实测）。
- 八线/十六线 PSRAM（如 StopWatch）、其他芯片与 ESP-IDF/Arduino 版本运行时：`NOT RUN`（CI 仅构建）。
- 面板 `readRect` 回读、电气/信号质量：`NOT RUN`；画面证据来自虚拟面板帧。
- 上游是否有同名修复/后续讨论不在本记录范围。
