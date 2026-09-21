# StickS3 / StopWatch 刷入 UART-REPL 固件并验证串口 REPL 可编程

- 日期：`2026-09-21`
- 结果：`PASS`（烧录 + 串口 REPL 写入并执行 MicroPython 程序）；屏幕类子项 `PARTIAL`（StopWatch 相机画面过暗）
- 工作类型：`hardware_test`
- 问题来源：用户要求把 `MICROPY_HW_ENABLE_UART_REPL=1` 的 UIFlow2 v2.5.3 固件烧到硬件区两台设备（StickS3、StopWatch），并确认能否通过串口写入程序做测试
- 源码版本：`uiflow_micropython @ d3277da229b914aa6a3707ab68730719fa1b75f0`（本地改动：两块板 `MICROPY_HW_ENABLE_UART_REPL=1`）
- 环境：Apple Silicon macOS + 内部硬件测试中台；两台被测设备与治具标识已脱敏

## 结论

1. **两台设备都完成烧录**（地址 0、115200、烧录后自动复位），设备回报的 SHA-256 与本地产物逐字节一致。
   - StickS3：artifact `fw-d17892d9235a409f`，`sha256 411305db…e13fd`，`flash_ms 126896`
   - StopWatch：artifact `fw-1b04a056a6a44d80`，`sha256 61c3a523…d6868`，`flash_ms 241361`
2. **关键发现：该治具的串口接的就是 DUT 的 UART0。** 刷机前在出厂 UIFlow2 v2.5.3 上做 REPL 探测，两台都返回
   `not_micropython / ESP_ERR_NOT_FOUND`（因为原生镜像默认只在 USB 上开 REPL）；刷入 UART-REPL 固件后，
   同一台设备、同一条链路 `repl_exec` 直接通过。这也正好解释了用户遇到的「只能通过 USB 控制」。
3. **刷完之后可以正常写入并执行程序。** 通过测试中台把多段 MicroPython 源码写进设备并取回 stdout：
   `M5.begin()`、`M5.Display` 尺寸、IMU、电池/VBUS 电压、LVGL/M5UI 导入、UART 占用情况都能读到真实值。
   - 两块板的 `machine.UART(0)` 都被 REPL 占用（只剩 UART1 可打开）→ UART0 REPL 确实生效。
   - 固件指纹：`MicroPython 78ff170de9-dirty on 2026-09-21`，与本地构建一致。
   - StopWatch 侧 `lvgl` / `m5ui` 可导入，`M5.Display` 为 468×468；StickS3 侧无 `lvgl`/`m5ui`，`M5.Display` 为 135×240 —— 与两块板不同的图形栈配置吻合。
4. **设备备注已更新**为 UART-REPL 构建信息（含 artifact、SHA-256、REPL 说明），避免其它 agent 重复烧录。

## 关键证据

- `evidence/task-records.json`：11 个中台任务（2 次刷机、1 组刷机前失败探测、3 组 REPL 执行、2 次节点配置、串口会话）的完整任务/命令/事件原始响应
- `evidence/sticks3-display-after-repl.jpg`：StickS3 圆形屏点亮并显示 REPL 阶段写入的文字（`sha256 de669ba3…ed6`）
- `evidence/stopwatch-display-after-repl.jpg`：StopWatch 治具画面（过暗，仅证明设备上电，不作为屏幕证据，`sha256 8121f642…35b5`）
- `evidence/lease-release.json`：两条 Lease 已释放、节点回到 `idle`/`allocatable`

## 文件

- `report.md`：完整报告（含任务 ID、命令结果与失败探测时间线）
- `run.json`：结构化记录
- `evidence/`：任务原始响应、相机帧、Lease 释放回执
- 固件构建与产物哈希见同日记录 `../2026-09-21-sticks3-stopwatch-uart-repl-build/`

## 未覆盖项

- 未验证断电后重启仍能进 UART0 REPL（本次都走烧录后自动复位）；
- 未做 UART0 引脚级电气验证（逻辑分析仪/示波器）；
- StopWatch 屏幕内容没有可读的相机证据，只凭 `M5.Display` 尺寸与 REPL 执行成功判断图形栈可用；
- 没有做长时间稳定性/压力测试。
