# Core2 QEMU ROM esptool 虚拟烧录

- 日期：`2026-10-21`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求除 CardputerZero 外所有 ESP32 主控都具备真实固件烧录、显示和输入自动测试能力
- 源码版本：
  - `esp-emulator @ 3b4425c`
  - `M5StopWatch-QEMU/build/qemu @ da100c9` + QEMU UART 补丁
  - `uiflow_micropython @ 122954d` + 既有 Tab5 patch worktree

## 结论

Core2 已从主机侧镜像复制升级为 emulator-backed `esptool` 烧录：

- QEMU `m5core2` 以 `esp32.gpio.strap_mode=0x0f` 进入 ROM UART 下载模式；
- `esptool 5.6.0 --no-stub` 写入 12,043,684 字节；
- esptool 输出 `Hash of data verified.`；
- 测试端确认写后的 16 MiB 虚拟 flash 与构建镜像逐字节一致；
- 从同一份写后 flash 启动，UIFlow2 v2.5.3 输出 `CORE2_DISPLAY 320 240`、完整首帧和触摸重绘。

最终统一矩阵为 `13 PASS / 0 FAIL / 1 EXCLUDED`。13 台 ESP32 主机全部使用
emulator-backed `esptool` 写入；CardputerZero 按用户要求排除。

## 关键证据

- Core2 镜像与写后虚拟 flash SHA256：`3c9c32980b639146b64179d39bc800dafd2b222891665b470464871844b62b45`
- esptool：`Wrote 12043684 bytes ...`、`Hash of data verified.`
- 串口：`CORE2_BOARD 2`、`CORE2_DISPLAY 320 240`、`CORE2_TOUCH 57 159 1`
- 前后帧均存在，QMP 输入后画面变化。

## 文件

- `report.md`：实现、实验、证据、边界和回滚
- `run.json`：结构化记录
- `evidence/`：矩阵摘要、脱敏 esptool/串口、前后帧和脱敏说明
- `patches/`：QEMU UART `baud-scale` 补丁

## 未覆盖项

- 本轮为仿真验证，不是 Core2 真机验收。
- Core2 仍使用 `-m 0` 规避 PSRAM/cache 稳定性问题。
- QEMU ROM 下载路径使用 `--no-stub`；flasher stub 在该 QEMU 模型中仍不稳定。
