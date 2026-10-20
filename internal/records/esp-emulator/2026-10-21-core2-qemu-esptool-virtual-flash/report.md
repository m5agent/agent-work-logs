# Core2 QEMU ROM esptool 虚拟烧录报告

## 背景与目标

此前 Core2 已能运行官方 UIFlow2、渲染 320x240 画面并接受 FT5x06 触摸，
但统一矩阵仍是把镜像直接复制进 QEMU drive（`host-image`）。这能验证启动和
UI，却不能证明设备中心后续使用的烧录链路。本轮目标是让 Core2 也通过真实
esptool 协议写入虚拟 flash，再从同一份写后 flash 启动。

## 根因与实现

### ROM 下载模式

`M5StopWatch-QEMU` 的 `m5core2` machine 基于 ESP32 LX6 QEMU SoC，并包含
`esp32-v3-rom.bin`。启动时设置：

```text
-global driver=esp32.gpio,property=strap_mode,value=0x0f
```

即可进入 ROM UART 下载模式。QEMU 串口通过本地 TCP socket 暴露给
`esptool --before no-reset --after no-reset --no-stub`。

### 下载性能

QEMU ESP32 UART 为 ROM 下载加入了 receive throttling。默认 115200 模型下
写入完整 16 MiB 镜像过慢。首次尝试的高倍率参数在约 4 MiB 处出现串口帧错误；
最终实现加入可配置的 UART `baud-scale` 属性，只在 Core2 虚拟烧录 QEMU 进程
中设置为 `16`。5 MiB 随机数据压力测试和最终 12 MiB 有效镜像均通过。

QEMU 正常启动不设置该属性，仍使用默认值 `1`，不改变普通运行行为。

### 写后校验与启动

`tests/uiflow2/esp_flash.py` 新增 `flash_with_qemu()`：

1. 创建 16 MiB 全 `0xff` 虚拟 flash；
2. 移除镜像尾部连续 `0xff` 后交给 esptool；
3. 通过 QEMU ROM UART 执行 `write-flash`；
4. 停止下载 QEMU；
5. 将虚拟 flash 补回 `0xff` 后与完整构建镜像逐字节比较；
6. 把同一份虚拟 flash 交给正常 `m5core2` 启动测试。

## 执行

环境：macOS ARM64、QEMU m5core2、esptool `5.6.0`、UIFlow2 `v2.5.3`。

单设备：

```bash
python3 tests/uiflow2/run_device_matrix.py \
  --device core2 \
  --out-dir /tmp/m5-core2-qemu-esptool-final-v3
```

全量：

```bash
python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-full-esptool-final
```

全量结果：

```text
{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}
```

Core2 esptool：

```text
Connected to ESP32 on socket://[local emulator]:
Chip type:          ESP32-D0WDQ6 (revision v0.0)
Wrote 12043684 bytes at 0x00000000 in 169.6 seconds (568.2 kbit/s).
Verifying written data...
Hash of data verified.
```

Core2 启动与输入：

```text
CORE2_BOOT_FLAG
CORE2_MAIN_START
CORE2_BOARD 2
CORE2_DISPLAY 320 240
CORE2_DRAW
CORE2_LOOP
CORE2_TOUCH 57 159 1
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 生成 16 MiB Core2 UIFlow2 UI 测试镜像，SHA256 `3c9c3298...` |
| flash | PASS | QEMU ROM UART + esptool `--no-stub` 写入，`Hash of data verified.` |
| transport | PASS | esptool 识别 ESP32-D0WDQ6；QEMU drive 写入后与构建镜像逐字节一致 |
| device_response | PASS | UIFlow2 启动，板型 `2`，显示 `320x240` |
| data_behavior | PASS | QMP 触摸后输出 `CORE2_TOUCH 57 159 1` 并重绘 |
| visual_or_physical | PASS | 规范 `before.png`/`after.png` 为 320x240，输入后像素变化 |
| full matrix | PASS | `13 PASS / 0 FAIL / 1 EXCLUDED`，CardputerZero 排除 |

## 边界、风险与回滚

- 所有结论来自 QEMU 仿真，不是 Core2 真机 PASS。
- Core2 仍以 `-m 0` 运行，PSRAM/cache 稳定性是既有风险。
- esptool stub flasher 在该 QEMU ESP32 模型中仍不稳定，因此使用 ROM
  `--no-stub` 路径。
- UART `baud-scale=16` 只由虚拟烧录进程设置；正常启动不设置。
- 回滚主项目提交 `3b4425c`，并撤销 QEMU 补丁后重新构建
  `qemu-system-xtensa`。
