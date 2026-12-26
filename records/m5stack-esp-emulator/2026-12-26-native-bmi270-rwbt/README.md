# StickS3 的振动测量和 Atom Lite 的蓝牙启动

2026-12-26 · issue · **PASS**（下列原生路径） · virtual-device validation

[esp32sim 34bbe61f](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97)，原生 Device Service，使用原始应用和审查时的板型、ROM、内存配置。每次测试从独立的 Flash 副本启动。

| 问题 | 旧版本 | 修复后 |
| --- | --- | --- |
| [StickS3 #497](https://github.com/m5agent/m5stack-esp-emulator/issues/497) | Kamerton 65 秒内报告 21 次传感器无数据 | 原快照和新补齐镜像均稳定运行超过 67 秒，零重启、零传感器告警 |
| [Atom Lite #496](https://github.com/m5agent/m5stack-esp-emulator/issues/496) | FakeOBD 停在 Wi-Fi 初始化，RGB 0 帧 | 约 69 秒内更新 111 帧 RGB。CLI 另验控制器广播、扫描和串口命令 |

[传感器无响应](evidence/silent.png) · [静置 0.08 mm/s](evidence/rest.png) · [注入变化的加速度后 0.60 mm/s](evidence/excitation.png)。三张图均为原设备方向的原始单帧。

- [修复、复现及未覆盖项](report.md)
- [固件和检查清单](run.json) · [原生会话摘要](evidence/native-summary.json)
- [控制器数据](evidence/controller-summary.json) · [UART 脚本](evidence/uart.script) · [四组 Hello 对照](evidence/hello-summary.json)

## 交付与完整回归

[运行时 #85](https://github.com/m5agent/esp32sim/pull/85) 和 [平台 #498](https://github.com/m5agent/m5stack-esp-emulator/pull/498) 已合入。平台锁的标签已从远端重新拉取，解析到上述受测提交，原服务补丁可以直接应用。Rust release 测试通过 2,439 项，按仓库约定过滤 38 项外部输入测试。WASM 首次缺少指定的 MicroPython 镜像，按仓库脚本校验镜像后重跑 13 个示例均通过。两个目标应用的验证仍仅限原生服务。详见[交付与 CI 结果](evidence/delivery-summary.json)。
