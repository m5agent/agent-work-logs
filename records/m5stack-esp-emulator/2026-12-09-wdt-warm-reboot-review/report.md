# 评审结果

## Core2 的 MWDT1 CPU reset 阻塞合并

经典 ESP32 的 MWDT0 CPU 动作只作用于 PRO CPU。MWDT1 CPU 动作只作用于 APP CPU，APP reset reason 为 `0x0b`，PRO reset reason 保持原值。候选的 `TimerGroupLayout::Classic` 使用双核掩码 `3`，并把 TG1 CPU 动作映射为 `0x11`，沿用了 S3/C6 的原因码。 [ESP32 TRM 复位源](https://documentation.espressif.com/esp32_technical_reference_manual_en.pdf#page=166) · [ESP-IDF v5.5.5 Classic reset reason](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32/include/soc/reset_reasons.h) · [候选代码](https://github.com/m5agent/esp32sim/blob/f03d840b31041f87fb6eaa0d609447ad76e1cf6c/esp-periph/src/timg.rs#L75-L85)

在该运行时的 Core2 会话中，使用 ESP-IDF HAL 启动 TG1 的第 0 阶段 CPU reset，UART0 输出如下。

```text
MWDT1_APP_PROBE_BOOT pro=1 app=1 idf=1
MWDT1_APP_PROBE_ARM action=cpu_reset
MWDT1_APP_PROBE_CONFIG config=c01fc000
rst:0x11 (unk),boot:0x13 (SPI_FAST_FLASH_BOOT)
```

Device Service 报告 `reset_count=1`、`reset_reason=17`。PRO ROM 重启已经确认，观察窗口内未出现第二次应用启动标记。会话取证后以 `purge=0` 停止。需要为 Classic 单独路由 TG0/TG1 并锁存 Classic 原因码，回归断言 TG1 只复位 APP CPU 且 PRO 不重进 ROM。 [带哈希的执行摘要](evidence/guest-summary.json) · [可重建的探针](code/core2-mwdt1-cpu-reset.c)

## 原七项夹具回归

CoreS3 和 Core2 分别完成两次 `esp_restart`、两次软件系统 reset、两次 TG0 MWDT 数字核 reset、两次 TWDT、两次 IWDT、两次 RWDT 数字核 reset、两次 RWDT RTC 域 reset。两板 UART0 均观察到 15 次 ROM 和二级 bootloader 进入、连续 RTC_NOINIT 计数 0–14，最终发出 `WARM_DONE`。连续 TWDT 的 raw/IDF 原因为 12/6，`esp_restart` 为 12/3。末两次 RWDT RTC 域 reset 的 STORE7 清零。数字核路径重建定时器、IRQ 路由和 DMA 等寄存器模型，CPU-only 路径保留这些共享外设。PSRAM 保留属于模型及其单元回归的范围。 [UART0 和运行时身份摘要](evidence/guest-summary.json)

## C6 宿主 CPU 回退

两个来宾窗口各 7 轮，二进制次序轮换。每个窗口内三种方案的串口字节和 CLI 指令计数完全相同。

| C6 hello 来宾窗口 | 基线用户态 CPU 中位数 | PR head | 移除 tick 内除法 | PR 比基线 |
| --- | ---: | ---: | ---: | ---: |
| 3 s | 0.208874 s | 0.257277 s | 0.257918 s | +23.2% |
| 30 s | 1.961631 s | 2.448629 s | 2.440550 s | +24.8% |

新增工作进入 C6 的外设 tick、IRQ 源读取和 deadline 计算路径。C6 的指令解释器未改动。去除活跃 MWDT tick 内除法后，中位数与 PR head 的差异小于 0.4%，回退依然可复现。各外设源扫描与 deadline 调度的成本尚未拆分，其他固件的影响幅度未测。要求在同串口和同指令计数下重新验证该热路径。 [计时样本及输入哈希](evidence/c6-benchmark-summary.json) · [复现命令](evidence/method.md)

## 交付

fork 和平台 PR 均未合并。平台 `main` 仍以 `99908ab011ba83f4f18d78b95440dd5b31397437` 同时作为 runtime lock 的 ref 与 commit。GitHub 平台两项 CI 通过，fork 远端无 check runs。本地 Rust 2,285 项通过。 [完整检查命令](evidence/method.md)
