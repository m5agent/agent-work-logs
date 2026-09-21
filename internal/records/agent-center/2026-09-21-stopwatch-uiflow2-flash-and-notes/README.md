# StopWatch 刷入 UIFlow2 v2.5.3，并把固件标记写进设备备注

- 日期：`2026-09-21`
- 结果：`PASS`（镜像来源、离线改配、烧录、回读、启动与备注写入均有证据）；相机画面过曝属 `PARTIAL` 子项
- 工作类型：`hardware_test`
- 问题来源：用户要求给 stopwatch 测试节点刷 UIFlow 固件，并在设备备注里写明固件类型，避免其它 agent 重复烧录（UIFlow 刷机很慢）
- 环境：Apple Silicon macOS + 内部设备控制面（P4 治具，标识已脱敏）；DUT 为 M5Stack StopWatch
- 涉及任务：`task-3becf45ac7ed4f12`（烧录）、`task-4c1fc93189464e3c`（回读）、`task-d77577f555c54576`（复位取 boot）

## 结论

1. 刷入 **UIFlow2.0 StopWatch v2.5.3**（M5Burner 官方条目 `firmwareId 1897200000000002172`，2026-09-11 发布）。
2. 烧录前先离线写入 NVS：`ssid0/pswd0` = 实验室 Wi-Fi，`boot_option=1`。**只改 38 字节**（`0x9224..0x928b`，全在 nvs 分区内），
   19 个条目 CRC 与页头 CRC 全部复核通过。改配镜像 sha256 `973f843a…a780`（原厂镜像 `99d6482b…7f8d`，同为 16,773,120 B）。
3. 治具烧录 `address=0, reboot=true`，P4 回报的 sha256 就是该改配镜像；写入耗时 `1,646,707 ms`（≈27.4 min，≈9.9 KB/s，与同批治具一致）。
4. 三点回读（`0x0` bootloader / `0x10000` app 头 / `0x9000` nvs 页 0）与本地镜像**逐字节一致**。
5. 复位后 DUT 在 uptime ≈2.1 s 打出应用层日志，证明新镜像启动到应用阶段。
6. **设备备注已写入固件标记**：stopwatch 节点在原有“通过5v供电”基础上追加；同时给同日刷过的 sticks3 节点补写，
   标记包含固件名+版本、firmwareId、artifact id、烧录日期、镜像 sha256、NVS 预置说明 —— 其它 agent 据此即可判断无需重刷。

## 关键证据

- `evidence/flash-and-verification-summary.txt`：来源/改配/上传/烧录/回读/启动/备注写入的完整摘要（含两次编排失败的避坑记录）
- `evidence/camera-frame-01.jpg` + 摘要中的 sha256：圆形屏幕点亮，但画面过曝、文字不可读

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：证据摘要与相机帧
- 改配脚本复用 `../2026-09-21-sticks3-uiflow2-wifi-flash/code/patch_nvs.py`（同一 NVS schema）

## 未覆盖项

- 未验证是否真的关联实验室 AP 并拿到 IP（治具 UART 无 Wi-Fi 日志、REPL 不在该 UART 上）；
- 未读取启动菜单文字（相机过曝）；
- 未做 UIFlow2 Web IDE 端到端推送；
- 未验证 StopWatch 的 LVGL/M5UI 在新固件里可 `import`（本记录只覆盖烧录与标记；LVGL 结论见源码与镜像静态证据）。
