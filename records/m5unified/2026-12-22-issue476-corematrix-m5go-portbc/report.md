# M5Unified #476 CoreMatrix + M5GO Bottom Port B/C 引脚表报告

## 背景

- 来源：[m5stack/M5Unified#476](https://github.com/m5stack/M5Unified/issues/476)，
  作者 `GOB52`，2026-12-22T02:25:08Z 创建，状态 `OPEN`，无评论，日文正文。
- 诉求：CoreMatrix 上安装 M5GO Bottom 后，希望 `M5.getPin()` 能取得 Port B / Port C
  引脚，因此在 `src/M5Unified.inl` 的 `_pin_table_port_bc` 中新增 CoreMatrix 行。
- 目标：核对缺口和提议的引脚顺序，在可用的虚拟 CoreMatrix 上验证修正前后
  `M5.getPin()` 的返回值。

## 结论

- 状态：`PASS`（virtual-device validation + code-level verification）；实机 `NOT RUN`。
- 关键判断：
  1. `fb20bf9` 的 `src/M5Unified.inl:170-198` 中，`_pin_table_port_bc` 的
     `CONFIG_IDF_TARGET_ESP32C61` 分支为空（第 184 行），CoreMatrix 落到
     `board_unknown {255,255,255,255}`，写入 `int8_t` 后为 `-1`。因此
     `port_b_in/port_b_out/port_c_rxd/port_c_txd` 当前确实都是 `-1`。
  2. 该表列顺序为 `pB p1,p2, pC p1,p2`，`p1` 靠近 5V；既有 ESP32 行把
     M-Bus pin4/10/15/16 依次映射到 Port B IN/OUT、Port C RX/TX。提议的
     `{GPIO_NUM_4, GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8}` 顺序正确。
  3. M5GO Bottom A014 原理图：J4 pin4=GPIO36、pin10=GPIO26、pin15=GPIO16(U2_RXD)、
     pin16=GPIO17(U2_TXD)。CoreMatrix V0.7 原理图 JP3：pin4=G4、pin10=G6、
     pin15=G7、pin16=G8。两者组合得到 Port B IN=G4、OUT=G6、Port C RX=G7、TX=G8，
     与作者表格及 M5Unified 已有的 CoreMatrix `_pin_table_mbus` 行一致。
  4. CoreMatrix 的 ESP32-C61 没有 DAC，Port B OUT（G6）只能作数字输出；M5Unified
     引脚表本身不区分 DAC 能力，因此不影响本行添加。
- 改动范围：本地只读建立补丁 `patches/0001-corematrix-m5go-portbc.patch` 用于验证，
  未 push 上游、未关闭 Issue。

## 证据

### 代码位置

- M5Unified `fb20bf98cf73416bf15e004cd4b2237972900f7d`
  - `src/M5Unified.inl:170-198`：`_pin_table_port_bc` 定义与 C61 空分支。
  - `src/M5Unified.inl:407`：CoreMatrix `_pin_table_mbus`，pin4=4、pin10=6、
    pin15=7、pin16=8。
  - `src/M5Unified.hpp:32-35`：`port_b_in/out`、`port_c_rxd/txd` 枚举。

### 构建与虚拟设备执行

- 工具链：arduino-cli 1.6.0，`m5stack:esp32@3.3.10-a`，FQBN
  `m5stack:esp32:m5stack_corematrix`。
- 库：M5Unified `fb20bf9`；M5GFX `504242a`；探针 `code/pinprobe.ino`。
- 虚拟设备：本机 Device Service（内部测试端点，未公开），`device_id=corematrix`，
  `runtime=esp32sim`，board `m5stack-corematrix`，runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，16 MiB Flash / 8 MiB PSRAM。
- 探针流程：`M5.begin()` 后打印 BOARD 与四个 Port B/C 引脚值，以及 M-Bus pin4/10/15/16。

### 修正前（M5Unified fb20bf9 原样）

- `BOARD 152`
- `PORTB in=-1 out=-1 PORTC rxd=-1 txd=-1`
- `MBUS 4=4 10=6 15=7 16=8`
- 16 MiB merged 镜像 SHA-256
  `e58a97ce4530a8ada3b8a470856690a8e354f170901de723f9e7e6d5ad0cf73a`；
  session `5c14fd2e94094167a2193a29366b647d`。

### 修正后（本地应用补丁）

- `BOARD 152`
- `PORTB in=4 out=6 PORTC rxd=7 txd=8`
- `MBUS 4=4 10=6 15=7 16=8`
- 16 MiB merged 镜像 SHA-256
  `e44dfb406995e1422c3895e430bbea840db4c3eb11b95e730c95802a826dc833`；
  session `38df45ea21ac4cd9bf087416c480f938`。

## 未覆盖项与风险

- 实机 CoreMatrix 装 M5GO Bottom 后的 Port B/C 电气与通信行为 `NOT RUN`；
  虚拟测试只覆盖 M5Unified 引脚表路径，不等同于实机 GPIO/UART 验证。
- 启动串口出现平台/ROM 侧的 MSPI PSRAM dummy cacheline 分配报错，但不影响本探针
  打印 BOARD 与引脚值。
- 上游是否合并、是否需要同步文档：`NOT RUN`，本轮不修改上游仓库。
- 回滚方式：本记录仅含本地验证补丁与证据，不涉及部署或上游状态变更。
