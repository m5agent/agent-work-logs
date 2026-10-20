# ESP-Emulator C6/Core2 虚拟主机适配报告

## 背景与目标

内部多主控虚拟设备任务要求尽可能复用 QEMU 后端，让 M5Stack 主控加载
官方 UIFlow2 merged flash，回传实际显示画面，注入触摸/按键，并为后续
设备中心 UI 自动测试和实时预览提供稳定接口。

本 follow-up 聚焦两个此前未闭环的后端：

1. ESP32 LX6 的 Core2：完整首帧和 FT5x06 触摸；
2. ESP32-C6 的 NanoC6/Nesso N1：启动链、USB-Serial-JTAG、SPI2 显示和
   I2C 触摸/板级探测。

## 实际结果

### Core2

- 官方 UIFlow2 v2.5.3 进入 `main.py`；
- `M5.getBoard() == 2`，显示 `320x240`；
- ILI9342 完整画面可抓取；
- QMP `touch:160,183` 后 UI 计数变化；
- 仍需 `-m 0`，PSRAM/cache 稳定性是后续工作。

根因工作：

- 修复 ESP32 flash QIOR/SPI 传输中的地址和缓冲区处理；
- 修正 C6 GPIO 外部中断线模型在 Core2 上的驱动语义：FT5x06 拉低
  GPIO39 时，外部输入不能被 ESP32 输出高电平覆盖；
- 增加 FT5x06 触摸寄存器读取和 `M5.Touch` 重绘链路。

### NanoC6

- 官方 UIFlow2 v2.5.3 在 QEMU C6 中走 ROM/bootloader；
- 原固件默认使用 USB-Serial-JTAG，而不是 UART0，必须读取第三个 serial；
- 替换 vfs 后执行 `boot.py`/`main.py`；
- `M5.begin()` 返回板型 `140`，UIFlow2 runtime 可循环运行；
- 无显示屏，验收边界为 console/运行时，不是 UI。

C6 启动链根因：

- APB SARADC 一次性采样完成位未建模，bootloader 停在轮询；
- C6 SPI flash 需要 4-byte address/DIOR-QIOR mode byte 处理；
- C6 SPI2 使用独立的 plain SPI `W0`/`USER`/`MS_DLEN` window；
- C6 I2C opcode 编码与 C3 不同（RSTART=6、STOP=2、READ=3）。

### Nesso N1

- M5GFX 通过 GPIO18/8/10 板型探测选择 `ArduinoNessoN1`；
- M5GFX 识别 ST7789 135x240，`M5.getBoard() == 23`；
- PI4IOE、FT5x06 和软件 I2C 探针能完成；
- QMP 触摸令 `touches` 从 0 变为 1，`last` 坐标可读；
- `screendump` 的 135x240 图像仍存在逐行对齐伪影，因此整体保持
  `PARTIAL`。

## 改动范围

- `qemu-esp32c6-uiflow2-adapters`：C6 GPIO、SARADC、SPI flash/SPI2、
  I2C、Nesso panel、QMP 触摸；
- `qemu-multi-board-uiflow2`：Core2 触摸/GPIO 修复和已有 S3 多机型模型；
- `platform/qemu/profiles.json`：C6/Core2 状态和验证边界；
- `tests/uiflow2/core2_ui_test`、`nesso_n1_ui_test`、
  `nanoc6_console_test`：可复现测试 harness。

## 执行与证据

### Core2

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base platform/.cache/firmware/core2/uiflow2.bin --machine m5core2 \
  --files-dir tests/uiflow2/core2_ui_test \
  --vfs-offset 0x820000 --vfs-size 0x7DF000 --flash-size 0x1000000 \
  --expected-size 320x240 --input touch:160,183 \
  --efuse-driver none --memory 0
```

结果：`PASS machine=m5core2 size=320x240 input=touch:160,183`。

### NanoC6

使用 `tests/uiflow2/nanoc6_console_test/make_image.py` 替换 vfs，再用
C6 QEMU 的第三个 serial（USB-Serial-JTAG）采集日志。结果包含：

```text
NANOC6_BOOT_FLAG
NANOC6_MAIN_START
NANOC6_BOARD 140
NANOC6_LOOP
NANOC6_ALIVE
```

### Nesso N1

使用 `tests/uiflow2/nesso_n1_ui_test` 的 vfs 偏移 `0x820000`、大小
`0x7DF000`，QMP 输入 `touch:67,160`。runner 返回：

```text
PASS machine=esp32c6 size=135x240 input=touch:67,160
```

但截图仍显示行对齐伪影，不能按完整视觉验收处理。

## 验证层级

| 层级 | Core2 | NanoC6 | Nesso N1 |
| --- | --- | --- | --- |
| build/patch | PASS | PASS | PASS |
| 启动/UIFlow runtime | PASS | PASS | PASS |
| 虚拟屏幕 | PASS | 不适用（无屏） | PARTIAL |
| 输入重绘 | PASS | 不适用 | PASS（状态变化） |
| 真机 | NOT RUN | NOT RUN | NOT RUN |

### S3 回归

为避免 Core2/C6 共用的 GPIO/SPI 改动影响已有设备，本轮重新执行了 8 台
ESP32-S3 的完整首帧+输入断言：

```text
PASS machine=m5sticks3 size=135x240 input=key:a
PASS machine=m5atoms3r size=128x128 input=key:a
PASS machine=m5cores3 size=320x240 input=touch:160,183
PASS machine=m5cardputeradv size=240x135 input=key:a
PASS machine=m5stamplc size=240x135 input=key:a
PASS machine=m5stackchan size=320x240 input=touch:160,183
PASS machine=m5papercolor size=400x600 input=key:a
PASS machine=m5papermono size=480x800 input=touch:240,650
```

StopWatch 没有在本轮缓存固件的 runner 中重跑，沿用前序记录的
`PASS` 证据；本轮未产生新的 StopWatch 证据。

## 风险与回滚

- Core2 暂依赖 `-m 0`，PSRAM/cache 仍需单独修复；
- Nesso 的显示模型是功能模型，不是完整 ST7789 时序/电气模型；
- 补丁以固定 QEMU base commit 为前提，上游变化后需要 rebase；
- 回退时撤销对应工作仓库 commit，并移除 C6/Core2 QEMU 补丁。

## 未覆盖

- Nesso 行对齐伪影和真实颜色/亮度；
- Core2 PSRAM/cache 稳定性和全外设；
- Tab5 P4/MIPI-DSI/C6 协处理器；
- 设备中心实时预览 API；
- 任何真实硬件验收或对外发布。
