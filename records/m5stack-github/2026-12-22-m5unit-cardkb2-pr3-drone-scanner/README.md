# m5stack/M5Unit-CardKB2-UserDemo PR #3 Drone scanner 评审

- 日期：`2026-12-22`
- 结果：`FAIL`（code-level verification + build：esp32c61 固件构建通过；发现 1 个应合并前修复的功能缺陷；实机/虚拟设备 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5Unit-CardKB2-UserDemo/pull/3>
- 源码版本：`m5stack/M5Unit-CardKB2-UserDemo` base `282e4bc283635b501596221aec4d7fad2f19a361`，PR head `fef054383fa36ad710dea585ec0487cfdb36a876`
- 环境：macOS arm64 主机；ESP-IDF v6.1，target `esp32c61`；设备服务实时设备列表与硬件测试台均为空/无对应机型
- 回复：https://github.com/m5stack/M5Unit-CardKB2-UserDemo/pull/3#issuecomment-7938952561

## 结论

PR 为 Unit CardKB2 固件新增 Fn+Space 蓝牙 Remote ID 无人机扫描播报，并把 BLE HID 广播改为扩展广播以与 BLE 5 扩展扫描共存；同时包含 PR #2 的 I2C 方向键/Enter 码改动。

构建验证通过（`idf.py build`，`esp32c61`，改动文件无新增编译告警，main.bin 0x1a1030 字节，分区剩余 16%）。代码复核发现 1 个功能缺陷：控制器的地址去重过滤在每次控制器初始化时都会重新开启，但 `controller_allow_repeat_advs()` 用 `s_dup_opened` 只执行一次且 `stack_down()` 不复位，因此在默认 I2C 等自建 BLE 栈模式下第二次及之后的 Fn+Space 扫描（以及任何模式切换/控制器重新初始化后的扫描）会重新启用去重，稳定地址无人机只上报一次。另有一处低概率并发风险：BLE HID 正在输入播报时切换模式会 deinit HID，而 worker 循环仍在使用 HID 设备指针。

## 关键证据

- 构建：ESP-IDF v6.1 `idf.py build`（target `esp32c61`）成功，产物 `main.bin` 0x1a1030 字节；`evidence/build.log`、`evidence/build-summary.txt`（构建过程重新生成了 `src/sdkconfig`，说明提交的 sdkconfig 带有较新 6.1-dev 条目，非阻塞）。
- 代码事实：`evidence/source-facts.txt`（`bsp_drone_scan.c:1186` 的单次去重关闭、`stack_down()` 未复位、ESP-IDF `esp_bt_controller_init()` 调用 `ble_controller_scan_duplicate_config()` 重新开启去重）。
- 取证路径：`evidence/device-list.txt`（实时设备列表 45 项无 cardkb2；ESP32-C61 仅 corematrix 且非同一产品；无 Unit CardKB2 实机）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：源码事实、取证路径、构建日志与摘要
- `code/repro.md`：复现/构建步骤
- `patches/`：不适用（只读评审，未修改上游）

## 未覆盖项

- **physical hardware `NOT RUN`**：没有可用的 Unit CardKB2 实机。
- **virtual-device validation `NOT RUN`**：设备服务实时列表没有 Unit CardKB2 profile；ESP32-C61 仅有 corematrix，不是同一板级/外设模型。
- **runtime `NOT RUN`**：BLE 扩展广播/扩展扫描共存、HID 配对输入、I2C 方向键/Enter 码、真实 Remote ID 广播解码均未在设备上运行。
- **PR #2 关系**：PR #3 自述包含 PR #2，但评审只按 #3 当前 diff 核对；未对 #2 单独给出合并建议。
