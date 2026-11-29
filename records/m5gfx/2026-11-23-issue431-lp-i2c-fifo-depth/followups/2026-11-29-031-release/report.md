# M5GFX #431 后续报告：0.3.1 发布核实

## 1. 背景

`2026-11-29T04:03:51Z`，ainyan03 在 #431 评论：包含 #432 修正的 M5GFX 0.3.1 已发布，
ESP-IDF 6.0 以后 LP I2C 端口按 16 处理，LovyanGFX 1.3.1 也有同样修正；确认无问题可关闭。

此前 `2026-11-23` 的分诊结论是：develop 已修正，但修正不在任何 tag 中，0.3.0 + ESP-IDF 6.x
仍会复现。本轮只核实新发布的 tag 是否真正带上该修正，以及发布渠道状态。

## 2. 发布事实

| 项目 | 值 |
| --- | --- |
| tag | `0.3.1` |
| commit | `504242a08f9f0518455596316cd83e92c66aeb10`（merge PR #455，位于 `master`） |
| commit 时间 | `2026-11-29 12:42:30 +0900` |
| GitHub Release | `2026-11-29T03:43:19Z`，非草稿 |
| `library.properties` / `library.json` | `0.3.1` |
| `gitTagVersion.h` | LGFX `1.3.1` |
| ESP Component Registry | `0.3.1` 已可获取 |
| Arduino Library Index | 仍为 `0.3.0`（检查时点） |
| PlatformIO Registry | 仍为 `0.3.0`（检查时点） |

## 3. 代码核实

`src/lgfx/v1/platforms/esp32/common.inl` 的 `getFifoLen()`：

- `0.3.0` 只有 `SOC_LP_I2C_FIFO_LEN` / `SOC_I2C_FIFO_LEN`，6.x 上 LP 端口落到 `return 32`。
- `0.3.1` 增加 `I2C_LL_LP_FIFO_LEN` 与 `I2C_LL_FIFO_LEN` 分支，并对“LP 存在但两个深度宏
  都未定义”的情况 `#error`。
- 与 #432 merge（`e88846e`）相比，0.3.1 的函数只多 #433 的 `#error` 守卫，分支逻辑未变。
- `writeBytes()` 仍用 `((length - 1) % txfifo_limit) + 1` 切首块（`:2802`）；
  `getFifoLen()` 在 `:2799` 取深度。

LovyanGFX `1.3.1`（`6b09d5c3bec906ad1b4b736ef5bb0060f097cdf9`）的同函数与 0.3.1 相同。

## 4. 执行验证

从 tag 原文抽出 `isLpPort()` / `getFifoLen()`，用 Apple clang 21、
`-std=c++17 -Wall -Wextra -Werror -O1` 编译，宏值取本机 ESP-IDF v6.1 头文件：

| 场景 | 0.3.0 | 0.3.1 | 期望 |
| --- | --- | --- | --- |
| C6，6.x（HP 32 / LP 16） | `32 32` | `32 16` | `32 16` |
| P4，6.x（2 HP + LP） | `32 32 32` | `32 32 16` | `32 32 16` |
| C2，6.x（HP 16） | `32` | `16` | `16` |
| C6，5.x（`SOC_*`） | `32 16` | `32 16` | 不变 |
| ESP32，5.x | `32` | `32` | 不变 |

切块模拟：6.x 的 0.3.0 在 LP 上 9..97 字节有 81 个长度出现超过硬件 16 的首块；0.3.1
全部不超过 16，且各块求和等于原长度。

完整输出见 `evidence/host-fifo.txt`。

## 5. 虚拟设备与实机

- `hardware validation: NOT RUN`：本机无 C5/C6/P4 实机。
- `virtual-device validation: NOT RUN`：Device Service 36 个 profile 无 ESP32-C5；C6
  (`nesso-n1` / `nanoc6`) 与 P4 (`tab5`) 的 I2C 模型是面向板级探测的寄存器级 slave
  （PI4IOE / FT5x06 / BMI270 / BQ27220 / AW32001），不模拟 LP I2C 控制器 FIFO 深度，
  也无法让 16 字节以上 write 在总线上静默损坏。因此该症状在现有虚拟设备上不可观测。
- 该修正只在 ESP-IDF 6.x 构建时改变行为；5.x 构建前后二进制一致，虚拟复测也没有区分度。

## 6. 结论与边界

0.3.1 的 tag 内容与已评审的 develop 一致，发布包含 #432 + #433；未发现新的代码问题。
“0.3.1 上 16 字节以上 write 在真实 C5/C6/P4 上成功”这一结论仍来自 #432 的作者实机数据，
不是本轮重测。建议关闭 Issue。

Arduino Library Index 与 PlatformIO 在检查时点仍分发 0.3.0，因此经这两个渠道“更新后复测”
尚未发生；ESP Component Registry 已是 0.3.1。
