# UIFlow2 esptool 虚拟烧录链路报告

## 背景

上一轮已经证明所有非 Tab5 的 ESP32 设备可以通过 QEMU MTD 加载 merged
flash，并完成显示/输入回归，但镜像仍由宿主直接拼装后交给 QEMU。目标要求
“可以烧录 UIFlow 固件”，因此本轮补齐真实 esptool 写入路径。

## 实现

新增 `tests/uiflow2/esp_flash.py`：

- 为设备创建指定大小的全 `0xff` 虚拟 flash；
- 启动 `esp-emu --chip <chip> --strap-mode 0x02 --uart-tcp ... --save-state`；
- 等待 UART socket；
- 执行 esptool：

```text
--before no-reset --after no-reset write-flash 0x0 <image>
```

- 通过 SIGINT 让 esp-emu 优雅退出并保存 flash；
- 将保存后的 flash 与期望镜像逐字节比较；
- 只有 esptool 返回成功且逐字节一致才报告 `verified=true`。

新增 `tests/uiflow2/flash_device.py`，可直接烧录任意指定固件：

```bash
python3 tests/uiflow2/flash_device.py \
  --device sticks3 \
  --firmware platform/.cache/firmware/sticks3/uiflow2.bin \
  --out-dir /tmp/m5-flash-sticks3
```

`run_device_matrix.py` 默认使用 `esp-emu` 传输。有屏设备的流程变为：

```text
build test image -> esptool write-flash -> byte verify
-> QEMU boot same flash -> frame size -> frame nonblank
-> input injection -> frame change -> PNG
```

## 结果

```json
{"PASS": 12, "FAIL": 0, "BLOCKED": 2}
```

| 设备 | 结果 | flash transport | 显示/输入 |
| --- | --- | --- | --- |
| StopWatch | PASS | esp-emu-esptool | 466x466 触摸 |
| StickS3 | PASS | esp-emu-esptool | 135x240 A 键 |
| AtomS3R | PASS | esp-emu-esptool | 128x128 A 键 |
| CoreS3 | PASS | esp-emu-esptool | 320x240 触摸 |
| Cardputer-ADV | PASS | esp-emu-esptool | 240x135 键盘 |
| StamPLC | PASS | esp-emu-esptool | 240x135 前面板键 |
| StackChan | PASS | esp-emu-esptool | 320x240 触摸 |
| PaperColor | PASS | esp-emu-esptool | 400x600 按键刷新 |
| PaperMono | PASS | esp-emu-esptool | 480x800 触摸刷新 |
| Nesso N1 | PASS | esp-emu-esptool | 135x240 触摸 |
| NanoC6 | PASS | esp-emu-esptool | 无屏，USB-Serial-JTAG |
| Core2 | PASS | host-image | 320x240 触摸 |
| Tab5 | BLOCKED | 未执行可靠写入 | P4/DSI/触摸未闭环 |
| CardputerZero | BLOCKED | 不适用 | 非 ESP32 |

esptool 日志中的关键成功标记：

```text
Wrote ... bytes ...
Verifying written data...
Hash of data verified.
```

矩阵在 esptool 之外再进行一次逐字节比较，避免只相信工具返回值。

## P4 / Tab5 新增结论

尝试使用同一 esp-emu UART 下载链路烧录 16 MiB Tab5 官方镜像时：

- stub 模式写入完成，但 `Flash MD5` 与 `Input MD5` 不一致；
- `--no-stub` 可以开始按 4 KiB 写入，但速度很慢，本轮中止；
- 即使将镜像直接交给 P4 启动，仍在早期访问 `0x19` 触发
  `Load access fault`；
- 因没有 P4 DSI/ST7121 触摸模型，不能将任何 Tab5 结果记为 PASS。

## 验证层级

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 测试镜像与 QEMU 运行产物 |
| flash | PASS（S3/C6） | esptool 写入、工具校验、宿主逐字节校验 |
| transport | PASS | esp-emu UART socket + QMP |
| device_response | PASS | UIFlow2 runtime、板型、尺寸 |
| data_behavior | PASS | 输入后画面变化、NanoC6 串口标记 |
| visual_or_physical | PASS（仿真） | 11 台有屏设备 PNG 总览 |
| 真机 | NOT RUN | 本轮无硬件 |

## 风险与回滚

- `esp-emu` 与 QEMU 是两个进程，但通过同一份虚拟 flash 文件串联；
- Core2 仍是 `host-image`，不应当表述为 esptool 协议烧录；
- P4 写入和启动均未闭环；
- 回滚源码可撤销 `8304e38`，不会影响已存在的工作记录。

## 未覆盖

- 真实 USB/串口烧录；
- Tab5 P4 esptool 稳定性和 DSI/触摸；
- 设备中心实时执行器；
- 音频、摄像头、射频和电气层验证。
