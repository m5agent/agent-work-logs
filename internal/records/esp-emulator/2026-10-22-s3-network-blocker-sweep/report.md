# ESP32-S3 官方 UIFlow2 网络前置阻塞实测报告

## 背景

- 来源：当前目标是继续完成非 Tab5 热门设备的 WiFi/BLE 链路；
- 现象或需求：StickS3 已通过，但其他 S3 设备没有同等级证据；
- 目标：确认下一批设备能否直接运行同一套 UIFlow2 WiFi probe。

## 结论

- 状态：分类任务 `PASS`，网络数据面 `NOT RUN`，总体 `PARTIAL`；
- 关键判断：5 台设备都在应用进入 Python probe 前触发 I2C master
  初始化错误；
- 改动范围：设备矩阵和 Device Service 测试把这 5 台设备标记为
  `board-init-blocked`，并在网络 lane 文档中说明能力边界。

## 证据

### 执行

- 使用设备矩阵中的官方 UIFlow2 `v2.5.3` 基础镜像；
- 仅替换测试镜像中的用户脚本为现有 WiFi probe；
- `esp-emu 0.50.0`，ESP32-S3，`psram-size=8M`，`net=user`，
  `console=auto`，每台观察 15 秒；
- 未注入 fake board/profile，也没有用 `--i2c-dev` 寄存器文件伪装 PASS。

命令模式：

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/network_probe/run_test.py \
  --device <device-id> --timeout 15 --out-dir <temporary-directory>
```

### 结果

| 设备 | 测试镜像大小 | 串口 SHA256 | 结果 |
| --- | ---: | --- | --- |
| Cardputer ADV | 8 MiB | `4ccbd1883b43586c7fac917a945c512dabc198636c74d2787142e01a46092e8c` | `board-init-blocked` |
| StackChan | 16 MiB | `5b2b7186f023205329657dc9426c7e097e1979f05a72087aa71d34e6dcb3c59a` | `board-init-blocked` |
| PaperColor | 16 MiB | `d8c0657d37b331c5f0d491420536032dfff1d65856aed0b17445e5de9e221562` | `board-init-blocked` |
| PaperMono | 16 MiB | `66e1673cd2ea0fb8fbc35f0d10f8e040c666cde24c935cb9990ba42657cc7958` | `board-init-blocked` |
| StamPLC | 8 MiB | `0acd00a736f69d5b6f964364d9281e744549512f08cbae3f4c95224639ce6016` | `board-init-blocked` |

所有 5 台设备的 probe markers 均为 `false`，结构化诊断均为
`peripheral_init_error`。Cardputer ADV、StackChan、PaperMono 和 StamPLC
随后还有 WebSocket transport 重连错误；这些错误发生在 I2C 初始化之后，
没有被当作网络成功或 network probe PASS。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 5 个 probe 测试镜像均生成并记录 SHA256 |
| flash | `PASS` | 镜像由 `esp-emu` 直接加载并执行 |
| transport | `NOT RUN` | Python WiFi probe 未执行 |
| device_response | `NOT RUN` | 没有 WiFi 或 BLE marker |
| data_behavior | `NOT RUN` | 没有可断言的网络数据面 |
| visual_or_physical | `NOT RUN` | 本轮不运行 UI 捕获 |
| real hardware | `NOT RUN` | 无真机操作 |

## 根因边界

`esp-emu 0.50.0` 只提供通用 HP I2C 控制器和可选静态 register-file
设备。官方说明也明确：register-file 设备的输入、状态机和动态数据行为
不存在。M5Stack 板级初始化需要 PMIC、IO expander、touch、IMU、RTC、
codec 等真实设备语义；用 ACK/chip-ID 让启动继续，只能作为诊断，不能证明
板级外设已经模拟。

当前两条可行路线：

1. 在 `esp-emu` 运行时内实现完整 M5Stack board peripherals；
2. 在 QEMU 板级模型中实现 ESP32-S3 WiFi/BLE controller。

第一条与现有网络后端共用同一 guest 实例，范围更集中，但需要可扩展的
esp-emu 后端或上游设备接口；第二条需要重做 radio/MAC/PHY，成本明显更高。

## 风险与回滚

- 风险：状态矩阵是静态声明，后续设备必须用实际 probe 证据升级；
- 无不可逆操作；
- 回滚：撤销 `fcdbca7` 会恢复这 5 台设备的 `unverified` 状态。
