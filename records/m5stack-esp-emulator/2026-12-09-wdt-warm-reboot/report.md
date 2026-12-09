# esp32sim WDT warm reboot 验证报告

## 现象与修复

CoreS3 在旧运行时能从软件复位回到应用。设置 TIMG0 watchdog stage reset 后，镜像仍处于运行会话，UART0 留在首次 watchdog 触发标记。旧 TIMG 模型缺少 stage action 和到期事件，RTC 域寄存器与 PSRAM 的暖重启保留路径也有缺口。

esp32sim 按虚拟时钟推进 MWDT 和 RTC watchdog，处理 stage interrupt、feed 和复位事件。S3 和 Classic 的数字域复位保留 RTC SRAM、可保留的 RTC 寄存器和 PSRAM backing。RTC 域复位单独初始化 RTC 寄存器。C6 走其 PCR 时钟和 LP_AON/LP_WDT 寄存器。ESP-IDF 通过原有复位原因寄存器和 STORE6 识别 panic。Device Service 继续使用原有会话。

## 复现

在平台提交中使用 `tests/firmware/warm_reboot/README.md` 的命令。构建源为 ESP-IDF v5.5.5 `b774170ff46c393eeb5e495ea37936038d3f4f4f`，工具链为 `esp-14.2.0_20260121`。把锁定的原生运行时和 ROM 安装到单独的 Device Service 实例，对每个板型运行 `tests/firmware/warm_reboot/run_service.py`。脚本用单路 UART0 验证 ROM 原因、应用原因、RTC_NOINIT 和 STORE7，下载并校验 ZIP，再保留会话记录。

## 结果

| 触发 | ROM 原因 | ESP-IDF 原因 | STORE7 |
| --- | --- | --- | --- |
| esp_restart() | 12 | SW | 保留 |
| 软件 system reset | 3 | SW | 保留 |
| TIMG0 MWDT stage system reset | 7 | TASK_WDT | 保留 |
| 任务 watchdog panic | 12 | TASK_WDT | 保留 |
| 中断 watchdog panic | 12 | INT_WDT | 保留 |
| RTC WDT digital core reset | 9 | WDT | 保留 |
| RTC WDT digital + RTC reset | 16 | WDT | 清零 |

同一固件的 CoreS3 对照在旧版停在 `WARM_TRIGGER kind=mwdt0 count=5`。候选在四块板均得到 `WARM_BOOT count=14 raw=16 idf=7 store=00000000` 和 `WARM_DONE`。每块板均经过 15 次 ROM 和 bootloader，归档时仍为 running，随后 stopped。

## 限制与回退

官方 CoreS3 UIFlow2 v2.5.5 的 VFS 编程模式通过两个 TWDT 复位和连续三色出帧。VFS 分区外的字节逐一比对一致。原厂启动菜单的 Raw REPL 未准备，原版镜像的 TWDT 为 NOT RUN。P4、浏览器 WASM 客户端和实机为 NOT RUN。PSRAM 内容保持由模型回归测试验证。若需回退，恢复平台运行时锁定并撤回这四个设备对本补丁的验证归属。

## 配对运行时间

合入上游 Tab5 和 C6 变更前，以 fork `6ff904cdb51f5f3efc6420944af3e03d10480fd9` 为基线，对 `21b27e5488a9859e6f400dab2453cac1a649033f` 每个工作负载交替跑三组。三个 hello 探针各执行 3 秒虚拟时间，pocket-tank 执行 30 秒虚拟时间。各自的串口字节和指令数在基线与候选间一致。中位宿主用户 CPU 时间如下。

| 工作负载 | 基线（秒） | 候选（秒） |
| --- | ---: | ---: |
| S3 hello | 0.05 | 0.06 |
| C3 hello | 0.34 | 0.36 |
| C6 hello | 0.20 | 0.25 |
| pocket-tank | 46.00 | 47.32 |

C6 hello 的短程样本增加 0.05 秒。S3 的独立 warm-reboot golden 出现预期的启动日志时间与指令总数变化，从 10,260,321 到 11,773,590。移除 ESP-IDF 日志时间前缀后，串口正文逐字节一致。该 golden 使用固定 12 秒虚拟时间。

Rust release workspace 运行 2,285 项通过。平台 unittest 在 Node 22 上运行 2,659 项，11 项跳过，零失败。原生与 WASM Clippy 均在拒绝 warnings 的条件下通过。
