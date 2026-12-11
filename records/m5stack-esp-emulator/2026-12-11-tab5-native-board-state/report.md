# Tab5 动态 I²C 设备验证

目录仍用冻结后端的缺失项描述当前 Tab5。此次把目录状态绑定到实际的 esp32sim
来宾用例。原有 Device Service 控制 API 与仿真器代码无需更改。

## 结果

| 组件 | 更新与证据 |
| --- | --- |
| INA226 | partial → simulated。QOM 设 7800 mV 和 420 mA；来宾的 Power 驱动输出 `7799/419`。I²C 电压 `1860` 和电流 `e51f` 与注入一致。 |
| RX8130 | partial → simulated。原 `rtc-1` 由 2021-12-31 切换为 `2026/10/22 01:02:03`，随后走到 `01:02:04`。 |
| BMI270 | partial → simulated。来宾读回 `0.50,-0.25,0.75` g 与 `125.00,-62.50,31.25` °/s。 |
| PI4IOE 0x43 和 0x44 | 两者由 partial → simulated。来宾写入并分别读回 `7c`、`8b`，宿主独立状态匹配。 |
| IP2326 | partial。数字 `CHG_STAT=0→1` 热切换通过。充电调节和终止开放。 |
| ES8388、ES7210、NS4150B | planned/partial → simulated，引用已验证的 P4 I2S0/1 数字音频、四槽 PCM 与功放启用路径。 |
| SD 卡、SC2356、USB Host | 保持 simulated，分别限定于同卡 SPI/SDMMC、CSI RAW8 旁路以及 HID/只读 MSC。 |
| ST7123、GT911、待机关机锁存、Port A | 保留 ST7123、锁存、Joystick2、NCIR2、4Relay 的已验证范围，补登原版已验 GT911 变体。 |
| ESP-Hosted、RS-485 | Tab5 组件由 simulated → partial。P4/C6 SDIO Wi-Fi 已验，Hosted HCI 未实现。RS-485 的历史半双工证据保留，当前 esp32sim P4 UART1 缺已验证的 SIT3088 对端。 |

## 执行

用匹配平台 pin 的 P4 可执行文件、ROM 和 C6 sidecar。Arduino
`power-1`、`imu-1` 保留归档示例并加串口观测，`rtc-1` 使用原归档镜像。
两份重建使用 `m5stack:esp32@3.3.10-a`、M5Unified `0.2.22`、
M5GFX `0.2.29` 和 FQBN `m5stack:esp32:m5stack_tab5`。

每个夹具通过 Device Service 上传和导入合并镜像、创建默认 Tab5 离线会话，
等到来宾初值后写入 QOM。核对串口、板级状态与 HP I²C1 控制器。每例先请求
证据 ZIP，再以 `purge=0` 停机，并核对历史、租约和 Flash。完整输入与哈希见
[结构化证据](evidence/summary.json)。

## 边界与回滚

物理 Tab5、浏览器来宾、完整外设矩阵及独立面板变体 NOT RUN。验收仅覆盖
声明的数字路径。M5TabOS Camera 的 ISP IRQ/AE/AWB、PPA 的更广组合、
IP2326 模拟充电以及 Hosted Bluetooth 继续跟踪。回滚平台目录提交即可恢复
旧元数据，无运行时二进制或服务部署变动。

## 检查命令

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm --prefix platform/tests run test:contracts
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

Node 使用 22.23.5。首轮 Node 契约缺 Playwright 依赖，按锁文件安装后完整重跑通过。
新 Python 契约首轮 mock 漏写快照根字段，补齐后 3/3 通过。两次问题均发生在主机测试配置。

首轮 Python 3.13.15 全量运行 2695 项，跳过 11 项。网关交接测试的
`spawn_error` 子例在收回守卫锁时返回 `gateway handoff has not drained`。
候选与固定基线的该测试各定向重跑 8 次，均通过。此次变更的差异不含该测试或
其实现。全量复跑使用与 CI 一致的 Python 3.12。

平台全量运行 2695 项，跳过 11 项，耗时 243.173 秒。Node 契约 38 个命令通过。4 个生成器/注册表检查、差异及 PR 范围检查均通过。两轮各三份来宾通过，I²C 字节逐项一致。

[平台提交](https://github.com/m5agent/m5stack-esp-emulator/commit/11b2b629ecb3bc4131385da13f4a4ca87acc4c5f) · [复现说明](https://github.com/m5agent/m5stack-esp-emulator/blob/11b2b629ecb3bc4131385da13f4a4ca87acc4c5f/tests/firmware/tab5_native_board_state/README.md)。
