# WDT warm reboot 复审修复

[独立评审](https://github.com/m5agent/agent-work-logs/blob/e87d8e555b7349b55c624b5695229f9ed51d3913/records/m5stack-esp-emulator/2026-12-09-wdt-warm-reboot-review/report.md)在 Core2 的 MWDT1 CPU-only stage 观测到 PRO 重启和
原因 `0x11`，并在同等来宾工作下测得 C6 hello 用户 CPU 大幅增加。

Classic MWDT0 和 MWDT1 分别路由至 PRO 与 APP，芯片在目标核的
RTC_CNTL_RESET_STATE 字段记 `0x0b`。S3 的两个 MWDT 按配置位选择核，
C6 的 MWDT 与 LP_WDT CPU reset 走独立 HP 核路径。两芯片的 MWDT 在配置、喂狗和
阶段结束时更新截止点。正常运行通过原设备调度比较截止点。APP 复位处理在 pending 时执行。
可重建夹具的[复位域表与命令](https://github.com/m5agent/m5stack-esp-emulator/blob/2e09a2478227e855d26ce961bbb8ff180f4d294d/tests/firmware/warm_reboot/README.md)链接 Espressif TRM 与 ESP-IDF v5.5.5。

## Virtual-device validation

在固定 head `e75673f2098d4486bbf798d907e68fed179bdb54` 及其平台服务控制补丁上，评审同一固件
`ce20ee60d62cc876de8b390e880931e1802bf40e5829685f97c6ea1b11ce8b1c` 与固定 SDK
`b774170ff46c393eeb5e495ea37936038d3f4f4f` 重建的探针 `5c61eb26085e905e4818720779d2c6bca1f9da7602d0d7c3358a3db1757f6872` 均通过。
每次会话只有一次 PRO ROM 和 bootloader 进入。服务观测到零次整机会话复位。

```text
MWDT1_APP_PROBE_BOOT pro=1 app=1 idf=1
MWDT1_APP_PROBE_ARM action=cpu_reset
MWDT1_APP_PROBE_CONFIG config=c01fc000
MWDT1_APP_PROBE_OBS pro=1 app=11
```

| 设备 | 固件 SHA-256 | 复位 | ROM/bootloader 进入次数 |
| --- | --- | ---: | ---: |
| cores3 | `313390c6568eeafaa70a21bf3b05eeaf5fd5a0c8b8e0c44ca98a663404c0b6e5` | 14 | 15 |
| atoms3 | `f89b08df849c56f47998ad8a48f03f4ed1607a07be7faefe20c907df9545053c` | 14 | 15 |
| core2 | `f2fb2df872a6bcd9d648d0de5975d2006f09c90efef7dd29ad68e1fbed69a752` | 14 | 15 |
| nesso-n1 | `7a2295b3d4e23f2591bf20207860275a4269879def774a9299150b3a0d974162` | 14 | 15 |

每板七种触发各两次，RTC_NOINIT 计数连续至 14。RTC 域复位清除 STORE7。
取得并校验每次会话证据 ZIP，随后以 `purge=0` 停止。UART0 单通道有序标记、串口字节
数和哈希、归一化 Flash、ROM、运行时及 ZIP 哈希见[复验摘要](evidence/replay-summary.json)。
原始会话标识、服务端点和日志留在本地归档。夹具只走串口，没有面板绘制断言。

## 宿主 CPU 复测

base 为含 #51 的 fork main `ded278d7e2a1801c2f231a8798319a4672e0386f`。三个独立 release 构建目录，七轮配对轮换。
C6 使用评审相同的 ROM 和 hello 固件、运行参数及 3 s / 30 s 窗口。
S3 hello 每次样本包括四次运行，Pocket Tank 测到首个推理速率标记。
各版本在同一工作负载上串口和指令计数一致。

| 来宾 | main 用户 CPU（秒） | 评审版（秒） | 修正版（秒） | 修正版变化 |
| --- | ---: | ---: | ---: | ---: |
| C6 hello 3 s | 0.214474 | 0.256589 | 0.203905 | -4.93% |
| C6 hello 30 s | 2.013205 | 2.431398 | 1.925662 | -4.35% |
| S3 hello 3 s | 0.057401 | 0.060640 | 0.058457 | +1.84% |
| C3 hello 3 s | 0.347347 | 0.358032 | 0.354298 | +2.00% |
| S3 Pocket Tank 首轮推理 | 3.280427 | 3.371404 | 3.315029 | +1.05% |

[复现脚本](https://github.com/m5agent/esp32sim/blob/e75673f2098d4486bbf798d907e68fed179bdb54/tools/benchmark-watchdog.py)
记录输入和二进制哈希以及逐轮样本。[复验摘要](evidence/replay-summary.json)

## 回归与边界

- Rust release workspace 通过 2299 项，native 和 WASM Clippy 通过。
- 格式审核比较最新 base 与修正分支，对现有 rustfmt 差异按原基线计数。
  `rustfmt hunks base 11006, candidate 11005; no new changed-line-only hunks`
- 平台 unittest 运行 2659 项，目录、配置、快照与 PR scope 检查通过。
- 真机、浏览器-WASM 来宾、原厂 UIFlow2 菜单 TWDT 为 NOT RUN。初次负控和
  VFS 编程模式证据作为独立历史记录保留。
- 平台 PR 跟随 fork 验收。回滚时使用上一份经验证的运行时提交及对应平台锁。
