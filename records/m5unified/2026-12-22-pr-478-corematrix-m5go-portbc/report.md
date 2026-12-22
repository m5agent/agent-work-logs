# M5Unified PR #478 CoreMatrix M5GO Bottom Port B/C 引脚表复核报告

## 背景

- 来源：[m5stack/M5Unified#478](https://github.com/m5stack/M5Unified/pull/478)，
  作者 `ainyan03`，2026-12-22T06:37:40Z 创建，状态 `OPEN`，无评论/无 review，英文正文。
- 关联 Issue：[#476](https://github.com/m5stack/M5Unified/issues/476)（GOB52，日文），
  诉求为 CoreMatrix 安装 M5GO Bottom 后 `M5.getPin()` 能取得 Port B / Port C 引脚。
- 本 PR 在 `src/M5Unified.inl` 的 `_pin_table_port_bc` 中新增 CoreMatrix 行，
  在 `CONFIG_IDF_TARGET_ESP32C61` 分支下映射
  Port B IN=GPIO4、Port B OUT=GPIO6、Port C RX=GPIO7、Port C TX=GPIO8。

## 结论

- 状态：`PASS`（virtual-device validation + code-level verification）；实机 `NOT RUN`。
- 关键判断：
  1. **修复目标正确**：base commit `f4a00e4` 的 C61 分支为空，CoreMatrix 落入
     `board_unknown {255,255,255,255}`，写入 `int8_t` 后为 `-1`；相关 #476 记录的
     基线虚拟串口也显示 `PORTB in=-1 out=-1 PORTC rxd=-1 txd=-1`。
  2. **引脚顺序正确**：表列顺序 `pB p1,p2, pC p1,p2`，既有 ESP32 行将 M-Bus
     pin4/10/15/16 映射到 Port B IN/OUT、Port C RX/TX；CoreMatrix 的 `_pin_table_mbus`
     为 pin4=G4、pin10=G6、pin15=G7、pin16=G8。
  3. **原理图一致**：M5GO Bottom A014 J4 pin4/10/15/16 = G36/G26/G16/G17；
     CoreMatrix V0.7 JP3 pin4/10/15/16 = G4/G6/G7/G8；组合得 G4/G6/G7/G8。
  4. **影响面最小**：只在 C61 分支新增一行，不改动其它目标或表结构；ESP32-C61 无 DAC，
     G6 作为 Port B OUT 仅数字输出，M5Unified 引脚表不编码 DAC 能力，无额外影响。
- 改动范围：只读复核 PR；未 push、未修改上游仓库、未关闭 PR。

## 证据

### 代码位置

- M5Unified PR head `f15d3670b88351117c3f9149c1a26d812e7321eb`
  - `src/M5Unified.inl` `_pin_table_port_bc` 的 `CONFIG_IDF_TARGET_ESP32C61` 分支新增
    CoreMatrix 行。
  - `src/M5Unified.inl` 既有 `_pin_table_mbus` CoreMatrix 行确认 M-Bus pin4/10/15/16。
- base `f4a00e465f6e5f8db8609721159107ef08c2a68b` 同位置无该表项。

### 构建与虚拟设备执行

- 工具链：arduino-cli 1.6.0，`m5stack:esp32` 3.3.10-a，FQBN
  `m5stack:esp32:m5stack_corematrix`。
- 库：M5Unified `f15d367`（PR #478 head）；M5GFX `504242a`；探针 `code/pinprobe.ino`。
- 虚拟设备：本机 Device Service（内部测试端点，未公开），`device_id=corematrix`，
  `runtime=esp32sim`，board `m5stack-corematrix`，runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，16 MiB Flash / 8 MiB PSRAM。
- 镜像：16 MiB merged SHA-256
  `cd1388d7ce16b5dbd4de7f6e61c1ff7ec6f168fe95518a5f7bb901431c2ba021`；
  session `b57908bac10341f1a1623b5b2f733584`。
- 串口（693 bytes）：
  ```
  BOARD 152
  PORTB in=4 out=6 PORTC rxd=7 txd=8
  MBUS 4=4 10=6 15=7 16=8
  ```
- 基线与修复前对照：见 #476 记录（同一路径的 pre-patch 虚拟运行输出 `-1`）。
- PR head GitHub checks：36 项全部 success（`evidence/ci-checks.txt`）。

## 未覆盖项与风险

- 实机 CoreMatrix 装 M5GO Bottom 后的 Port B/C 电气特性与 GPIO/UART 通信 `NOT RUN`；
  虚拟运行只验证 M5Unified 引脚表返回值。
- 启动串口仍有平台/ROM 侧 MSPI PSRAM dummy cacheline 分配提示，不影响探针输出。
- 上游合并、文档同步、PR 关闭：`NOT RUN`（只读复核；仅回复一条英文评论）。
