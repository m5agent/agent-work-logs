# StackChan Issue #151：电池冷启动点屏即灭

- 日期：`2026-12-30`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/151
- 作者：`JP1RAP`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/151#issuecomment-8205670167
- 公开记录快照：https://github.com/m5agent/agent-work-logs/blob/1e4a02d90bcd2db8c6aad2dfe3883cc450f5d6a0/records/stackchan/2026-12-30-issue-151-battery-cold-boot/README.md
- 源码版本：`m5stack/StackChan` main @ `0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5`；v1.6.2 提交 @ `0808a479697b2ad8ce4d5edc3eba243ada8d39bc`
- 环境：macOS；只读 GitHub API / raw 文件检视；本机 Device Service `stackchan` profile 仅做能力查询，未建会话；硬件测试中心无 StackChan/K151 节点

## 结论

现象与公开固件 `m5stack/StackChan` 的启动时序一致：外壳 v1.6.2 era 的 `firmware/main/hal/board/stackchan.cc`
里，`Aw9523` 构造函数先把 `P1` 写成 `0b10001111`（bit7 = `BOOST_EN`，即 SY7088 升压使能），
再写方向寄存器 `0x04/0x05`；写 `CONFIG_P1` 的瞬间所有高电平输出同时驱动，升压电路对放空的输出电容
产生突入电流，电源轨被拉低，整机在固件完成初始化前掉电。屏幕那一下白光是 AXP2101 上电默认的
DLDO1 状态，不代表固件启动完成。插 USB 时 5 V 输入顶住电源轨所以能启动，启动后稳态负载又能由电池
维持，正好对应作者描述。

关联的 Zenn 调查用 NVS 面包屑把失败点缩到 `P1_7`（`BOOST_EN`）拉高瞬间，并用 I2C 脉冲预充电
实现电池冷启动成功 3/3。当前公开 `main` 与 `v1.6.2` 源码均仍保留同一处 `Aw9523` 单边沿写法，
尚无升压软启动；`M5Unified#381` 处理的是 `BUS_OUT_EN`（P0_1）与 AXP2101 DCDC 欠压关断，
且 StackChan 固件不使用 M5Unified，因此不能直接覆盖 `BOOST_EN`（P1_7）这一步。

## 关键证据

- 官方固件当前 `Aw9523` 初始化顺序与 `Pmic` 初始化：`evidence/02-firmware-main.txt`
- v1.6.2 提交同样代码：`evidence/03-firmware-v162.txt`
- `M5Unified#381` 合并内容与作用范围：`evidence/04-m5unified-pr381.md`
- Zenn 调查的根因定位与预充电修复：`evidence/05-zenn-investigation.md`
- 本机虚拟设备能力与电源模型边界：`evidence/06-virtual-profile.md`
- 硬件测试中心节点盘点：`evidence/07-hardware-center.md`
- GitHub 英文回复原文：`evidence/08-reply.md`

## 文件

- `report.md`：完整分析、证据与边界
- `run.json`：结构化记录
- `evidence/`：原始证据与回复原文

## 未覆盖项

- 实机 `NOT RUN`：本环境没有 StackChan K151 实机，无法复现电池冷启动、示波器测 VBAT/VSYS 跌落或做预充电实机验证。
- 虚拟设备 `NOT RUN` 且不可表达：本机 `stackchan` esp32sim profile 存在，但其电源模型固定 AXP2101
  `vbat=4000 mV`、`vin=5000 mV`、`charging=true`，未建模 SY7088 升压突入电流、电池内阻跌落与
  PMIC 欠压锁存，无法复现该电源路径故障。
- 未修改或重新构建 StackChan 固件，未在实机验证任何具体发布版本。
- 无法确认 M5Stack 内部是否已排期修复，也未提供官方替换电池料号或更换流程。
