# UIFlow2 esptool 虚拟烧录链路

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：内部虚拟主机目标要求“可烧录 UIFlow、看到实际显示并测试触摸”
- 源码版本：`esp-emulator @ 8304e38`（基于 `f6faee8`）
- 环境：macOS ARM64、esp-emu 0.49.0、esptool 5.6.0、QEMU 9.2.2、官方 UIFlow2 v2.5.3

## 结论

现在 ESP32-S3 和 ESP32-C6 的 UI 回归不再只是主机侧拼装镜像：

1. 生成含测试 `boot.py/main.py` 的 merged flash；
2. 启动 `esp-emu --strap-mode 0x02` 暴露 UART socket；
3. 使用真实 `esptool write-flash` 写入虚拟 flash；
4. esptool 自身 `Hash of data verified`；
5. 宿主再逐字节比较虚拟 flash 与期望镜像；
6. QEMU 从同一份 flash 启动；
7. 检查目标屏幕尺寸、非空首帧、输入后像素变化和 PNG。

最终矩阵仍为 `12 PASS / 0 FAIL / 2 BLOCKED`。其中 11 台使用
`esp-emu-esptool`：

- 9 台 ESP32-S3；
- Nesso N1；
- NanoC6。

Core2 因 esp-emu 不支持 ESP32 LX6，暂用 `host-image` 虚拟 flash 写入。
Tab5 仍受 P4 后端阻塞；另外 P4 stub 模式写入 16 MiB 官方镜像时出现
esptool MD5 不一致，不能标记为可靠烧录。

## 关键证据

- 汇总：`evidence/matrix-summary-redacted.json`
- 总览图：`evidence/device-matrix-contact-sheet.png`
- 每设备 esptool/串口：`evidence/devices/<device>/`
- 命令输出：`evidence/*.stdout`、`*.stderr`

StickS3 和 NanoC6 的 esptool 日志都包含完整的写入与
`Hash of data verified`；矩阵汇总中的 `flash.verified = true` 仅在这些
校验和后续显示测试都通过后出现。

## 文件

- `report.md`：链路、设备矩阵、P4/ Core2 边界和回滚
- `run.json`：结构化记录
- `evidence/`：写入日志、截图、串口和汇总

## 未覆盖项

- 所有结果仍是仿真，不是实机烧录；
- Core2 没有协议级 esptool 链路；
- Tab5 的 P4 启动、DSI 显示、触摸和可靠 esptool 写入未完成；
- 设备中心实时 WebSocket 执行器尚未接入；
- 音频、摄像头、射频和电气时序未覆盖。
