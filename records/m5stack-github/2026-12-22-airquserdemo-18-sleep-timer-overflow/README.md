# AirQUserDemo #18 USB deep-sleep 定时器 32 位整数溢出核对

- 日期：`2026-12-22`
- 结果：`PARTIAL`（code-level verification + host-level arithmetic check；虚拟设备与实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/AirQUserDemo/issues/18（作者 hsw，open，此前无评论）
- 源码版本：`m5stack/AirQUserDemo` tag `0.2.0` @ `a2abd67f852b552949a02a40bb8711f2977f8a67`；`main` @ `a76f76a72fa107519c81606b77048754a91b7ce6` 相对 `0.2.0` 仅新增 CI workflow
- 环境：macOS；GitHub CLI；只读 clone 源码检查；host `clang++ -O2 -fsanitize=undefined` 算术复现；Device Service 设备列表查询

## 结论

Issue 描述成立：`shutdown()` 的 USB 路径（`AirQUserDemo.ino:1300`）把
`db.rtc.sleepInterval * 1000000` 传给 `esp_sleep_enable_timer_wakeup(uint64_t time_in_us)`。
`sleepInterval` 是 `int`（`DataBase.hpp:22`），两个操作数都是 `int`，所以乘法先按 32 位有符号
`int` 计算，再转换成 `uint64_t`。`sleepInterval > 2147` 时发生有符号溢出：

- `2147 * 1000000 = 2,147,000,000`，仍在 `INT_MAX`（2,147,483,647）以内；
- `3600 * 1000000`（Web UI 的 `60min` 预设，`airQConfig/src/views/WifiConfigView.vue:42`）
  UBSan 报告 `signed integer overflow`，结果为 `-694,967,296`，转换为 `uint64_t` 后是
  `18,446,744,073,014,584,320` us（约 584,542 年）。

Web UI 还接受自定义值到 86400 s（`WifiConfigView.vue:269`），服务端 `AppWeb.cpp:426-427`
直接写入 `int`，没有范围校验。因此 USB 供电时使用 `60min` 预设或任何大于 2147 s 的间隔，
deep-sleep 定时唤醒实际不会触发。Issue 提出的修复
`(uint64_t)db.rtc.sleepInterval * 1000000ULL` 在类型上正确，强制转换与 `ULL` 后缀缺一不可。

## 关键证据

- `evidence/verification.txt`：Issue 状态、源码行号、ESP-IDF/Arduino-ESP32 函数签名与设备列表核对。
- `evidence/host_overflow_check.txt`：host 编译运行结果与 UBSan 输出。
- `code/overflow_check.cpp`：可重建的最小算术复现程序。
- Device Service 当前 45 个 device_id 中没有 AirQ；无法导入固件或最小示例做虚拟设备验证。

## 文件

- `report.md`：完整核对报告
- `run.json`：结构化记录
- `evidence/verification.txt`：源码与设备列表核对记录
- `evidence/host_overflow_check.txt`：host 算术复现输出
- `code/overflow_check.cpp`：host 复现源码
- `patches/`：不适用（未修改目标仓库）

## 未覆盖项

- 硬件验证：`NOT RUN`，本机无 AirQ 实机，未测量真实 deep-sleep 唤醒时间。
- 虚拟设备验证：`NOT RUN`，Device Service 无 AirQ 设备 profile（且 AirQ 的 BM8563、SEN5X、
  SCD4x 与 USB 供电/deep-sleep 路径不在现有模型中）。
- host 算术复现不是固件运行；ESP32-S3 上 32 位 `int` 的溢出行为依据 C++ 语义与 UBSan 确认，
  未在目标芯片上执行。

## 已发布回复

- <https://github.com/m5stack/AirQUserDemo/issues/18#issuecomment-7964115443>（1 条，英文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `70ee2a5b5d5aa3673cb0a309a97c59041e9cfccf`；回复原文见 `evidence/reply.md`
