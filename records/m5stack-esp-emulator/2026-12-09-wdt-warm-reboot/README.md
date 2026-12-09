# esp32sim WDT warm reboot

- 日期 `2026-12-09`
- 结果 `PARTIAL`。四款设备的 ESP-IDF 复位探针通过。官方 CoreS3 UIFlow2 v2.5.5 的 VFS 编程模式通过两个 TWDT 复位和连续三色出帧。VFS 分区外的字节逐一比对一致。
- 工作类型 `code_change`
- 问题来源为 ESP Emulator 的 P0 API-01 运行时缺口。
- 源码版本与二进制、固件和 ROM 的哈希见 [run.json](run.json) 和[执行摘要](evidence/warm-reboot-summary.json)。
- 环境为 macOS arm64、原生 esp32sim 和接入虚拟板型的 Device Service。

## 结论

CoreS3、AtomS3、Core2 和 Nesso N1 均完成七种复位各两次。每次经 ROM 和 bootloader 返回应用。RTC_NOINIT 计数从 0 增至 14。在同一会话中，UART0 持续接收输出，服务在归档证据后结束会话。

## 关键证据

- 用 ESP-IDF v5.5.5 构建源代码探针，保存每块板型使用的合并镜像 SHA-256。
- 前一版平台运行时和候选版使用相同的 CoreS3 镜像。前一版停在第一个 TIMG0 watchdog stage reset，候选版越过该触发点并走完全程。
- 任务和中断 watchdog panic 的硬件复位原因为 SW_CPU，应用通过 RTC STORE6 panic hint 区分 TASK_WDT 和 INT_WDT。仅 RTC WDT 的全 RTC 域复位清除 STORE7，其余复位保留该值。
- 每个会话的 UART0 和证据 ZIP 的哈希记录在执行摘要。

## 文件

- [完整报告](report.md)
- [机器可读结果](run.json)
- [运行及证据哈希](evidence/warm-reboot-summary.json)

## 未覆盖项

原厂启动菜单的 Raw REPL 未准备，原版镜像的 TWDT 为 NOT RUN。 P4、浏览器 WASM 客户端和实机复位为 NOT RUN。物理 PSRAM 保持能力、复位时序和电气行为需要实机测量。

[平台源代码和复现配方](https://github.com/m5agent/m5stack-esp-emulator/tree/1fbfbfc8e2a651b226a2339ccc3301b673482d78) · [运行时源代码](https://github.com/m5agent/esp32sim/tree/f03d840b31041f87fb6eaa0d609447ad76e1cf6c)
