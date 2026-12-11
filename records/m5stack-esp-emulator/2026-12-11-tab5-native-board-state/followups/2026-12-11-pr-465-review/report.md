# 复跑与合并记录

[平台 PR #465](https://github.com/m5agent/m5stack-esp-emulator/pull/465)，基线 `0ab124466f72790279c77dfe6862bb9bc4d85b37`，审核头 `56f3dc5adc22b21d4c2044087a8a31266ced400e`，
合并提交 `8c9f15335b6a8c2d8b9d04a16319e3aa029dca46`。

## 独立评审

- 原始候选 `11b2b629ecb3bc4131385da13f4a4ca87acc4c5f` 基于平台 `70b8f574`。在 #463 合入后重放候选，重新生成项目快照。
- INA226、RX8130、BMI270、PI4IOE 双实例各具 Tab5 本地 case、`case_models`、`tested_devices` 和对应注入或来宾写入入口。Device Service 的 QOM 写入经原生 `state-set` 转交 Tab5 模型。运行时将相同设备实例挂在 HP I²C1 上，由来宾固件用实际寄存器事务读回。
- ES8388 与 NS4150B 的既有 Tab5 PCM 证据覆盖数字输出。运行时用 PI4IOE `0x43` P1、ES8388 DAC 供电、静音和 I²S 引脚路由共同门控输出。ES7210 的注入经四槽 48 kHz TDM 到 P4 I²S RX DMA，有声和静音对照已在来宾回放。
- 同卡 SPI/SDMMC、DWC2 HID/只读 MSC 和 SC2356 CSI 旁路保留各自的原生证据。GT911 原版来宾确认按下、释放和 ADC 页切换。补登记 ST7123 的原生触控回执和 `wakeup-2` 经 RX8130 闹钟触发的待机锁存证据。
- Tab5 的 Hosted Wi-Fi 已验证 SDIO STA 和 IP 数据面，Hosted HCI 待实现。原生 UART1/SIT3088 半双工对端待验证。IP2326 保留数字 CHG_STAT；充电调节、终止和 CHG_EN 反馈待验证。三项均为 `partial`，Tab5 的例外复核日期为 `2026-12-31`。原版 Camera 的 ISP 路径仍开放。

## INA226 换算

Tab5 原理图中 R39 为 5 mΩ。M5Unified 用 2 A 上限计算 Current_LSB，
得到 61.03515625 µA/bit，再将 CAL 写为 16777（`4189`）。
TI 规定总线电压 LSB 为 1.25 mV，`1860` 等于 6240 个 LSB，即 7800 mV。
420 mA 经板上反向分流为 −2.1 mV，按 2.5 µV/bit 得到 −840。按
`Shunt × CAL / 2048` 截断至 −6881（`e51f`），反转极性得约 419.983 mA。
固件的单精度电压换算为 7799.9995 mV，电压和电流转整型后显示 `7799/419`。
这组原始读数符合标定公式。真机 ADC 偏置、增益、分流电阻容差仍属独立测量。

[TI INA226 数据手册 §6.5 与 §7.1](https://www.ti.com/lit/ds/symlink/ina226.pdf) ·
[Tab5 原理图第 5 页](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1132/Tab5_Schematics_PDF.pdf#page=5) ·
[M5Unified 0.2.22 标定和 API](https://github.com/m5stack/M5Unified/blob/e79eb6e3137a41e50b0ec23c8c38738bdb3a11e2/src/utility/Power_Class.cpp) ·
[驱动寄存器换算](https://github.com/m5stack/M5Unified/blob/e79eb6e3137a41e50b0ec23c8c38738bdb3a11e2/src/utility/power/INA226_Class.cpp)

## 独立来宾复跑

平台实际启动时为 `a706819ba641eae3e3a77a8995cb881b854f2bef`。
最终提交只补齐能力 API 测试断言。运行时为 `67156ebf7c54f71d004cda109c0f76cfa68565bd`，
P4 二进制 `d83eef091b9650b91a1b98694ab29266b2a793060a6e45e829237928e217cc08`，ROM `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`。
三个会话走普通 Tab5 原生入口，使用 `network: null`、`m5stack-tab5-auto`
和 `--debug i2c1`。

| 夹具 | 固件 SHA-256 | 来宾和总线结果 |
| --- | --- | --- |
| power-1 | `e916651ef31f9b05c6f90c961b7fe9bded267d5fdce6339d861a151adb55980a` | `7399/-119 → 7799/419`，INA226 I²C 回 `1860/e51f`、校准写 `05 41 89`。PI4IOE `0x43` 写读 `7c`，`0x44` 写读 `8b`，宿主实时读数一致。CHG_STAT `0→1`，输入寄存器 `89→c9`。 |
| rtc-1 | `15b6a61f455400154e3849d8b1e69cbc6196e54ee60ca912fae5223ec0498a93` | 注入 Unix 秒 1792630923。来宾从 2021-12-31 切到 2026-10-22 01:02:03，再到 01:02:04。寄存器 `0x10` 分别回 `03020110221026` 和 `04020110221026`。 |
| imu-1 | `62297e1b9d8ff3b7d9fb6555a208acf6af0badc2d11365d50243b1aa08a1765b` | 芯片 ID `24`；注入并观察 `0.50,-0.25,0.75` g 和 `125.00,-62.50,31.25` °/s，六轴寄存器与来宾串口匹配。 |

`power-1` 和 `imu-1` 用归档示例和 PR 补丁独立重建，SHA 随此次构建记录。
`rtc-1` 与实施记录是同一归档镜像。Arduino CLI 1.6.0、板卡包
`m5stack:esp32@3.3.10-a`、M5Unified `0.2.22`
（`e79eb6e3137a41e50b0ec23c8c38738bdb3a11e2`）和 M5GFX `0.2.29`
（`641944bd5b123e42b6f4379ff16768e292e203d1`）均固定。
所有观察使用 [PR 夹具和运行说明](https://github.com/m5agent/m5stack-esp-emulator/blob/56f3dc5adc22b21d4c2044087a8a31266ced400e/tests/firmware/tab5_native_board_state/README.md)。
同会话先保存 ZIP，再以 `purge=0` 停止。ZIP、串口和总线散列见
[摘要](evidence/replay-summary.json)。公开摘要用会话散列关联，底层 ZIP 保存在本地归档。

## 合并门禁

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm --prefix platform/tests run test:contracts
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
gh pr checks 465
```

Python 3.12.14 全量运行 2695 项，跳过 11 项，耗时 239.883 秒。Node 22.23.5
合约、四项校验、差异及 PR 范围检查均通过。用临时注册表逐组移除 I²C、音频和 GT911
的 case 映射，覆盖校验分别报告相应 Tab5 模型缺本机证据。

中间头 `a706819b` 的 GitHub `platform-contracts` 失败。旧 ST7123 HTTP 契约
只接受历史 case，当前响应已正确追加原生 case。修正精确断言后，定向测试、全量套件及
最终头 CI 通过。[保留的失败日志](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48700195885/job/149697553406)。

## 验收边界

实体、浏览器来宾、电气或模拟测量、完整外设矩阵、这轮的 RTC 唤醒和外设 IRQ 为
NOT RUN。音频、触控、SD、CSI、USB 和待机锁存采用已发布的各自设备本地证据，
验收范围沿用这些记录。未部署常驻服务。回滚可反转平台合并提交。
