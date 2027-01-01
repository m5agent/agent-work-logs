# M5GFX #490：缺少 esp_driver_ledc 时保护 Light_PWM 对 driver/ledc.h 的包含

- 日期：`2027-01-02`
- 结果：`PASS`（code-level verification + 本地构建级验证；hardware / virtual-device validation `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#490](https://github.com/m5stack/M5GFX/pull/490)
  「esp32: guard driver/ledc.h in Light_PWM when esp_driver_ledc is absent」，
  作者 `ainyan03`，英文，OPEN；抓取时 0 comments / 0 reviews
- 源码版本：PR head `8a43db54e3ef86098e35ddaaee65875abeb631f9`，base `develop`
  `08868a9a75825f53008cfcdb12bc2032683fb12c`；改动仅
  `src/lgfx/v1/platforms/esp32/Light_PWM.inl`（+26/−2）
- 环境：macOS arm64；ESP-IDF v6.1（esp32，xtensa-esp-elf g++ 15.2.0）与 ESP-IDF 5.5.5
  （xtensa-esp-elf g++ 14.2.0）；Arduino core `m5stack:esp32` 3.3.10-a 与 `esp32:esp32` 2.0.17

## 结论

PR 的编译期防护按描述生效，未发现阻塞问题。在 ESP-IDF v6.1、esp32 目标下，把
`esp_driver_ledc` / `esp_hal_ledc` / `esp_driver_i2s` / `esp_hal_i2s` 的头文件搜索路径移除后，
base 的 `lgfx_v1_platforms.cpp` 恰在 `Light_PWM.inl:43` 报
`fatal error: driver/ledc.h: No such file or directory`；PR head 的 8 个 M5GFX C++ 翻译单元
全部编译通过且 0 warning。正常 ESP-IDF 6.1 与 5.5.5 构建、以及 Arduino-ESP32 3.3.10-a
（3.x LEDC 路径）和 2.0.17（旧 LEDC 路径）的 M5GFX 构建也全部通过、0 warning。

非阻塞提醒：`CMakeLists.txt:36-38` 在 IDF ≥ 6 仍把 `esp_driver_ledc` 写进
`COMPONENT_REQUIRES`，所以标准 ESP-IDF 组件构建仍会带入该头文件，新增的 no-header 分支只在
绕过/prune 该组件依赖的构建里才会进入；建议作者补一句实际触发场景的构建方式。

## 关键证据

- PRUNE 编译对照：`evidence/pruned-include-compile-base.txt`（base 在 `Light_PWM.inl:43`
  失败）、`evidence/pruned-include-compile-head.txt`（head 8/8 TU 通过、0 warning）。
- 正常 IDF 构建：`evidence/idf-builds.txt`（IDF 6.1 与 5.5.5 均 `Project build complete`，
  全日志 0 warning）。
- Arduino 构建：`evidence/arduino-builds.txt`（core 3.3.10-a 与 2.0.17 均通过、0 warning）。
- 代码位置与宏作用域：`evidence/code-facts.txt`。
- 上游 CI 快照：`evidence/pr-checks.txt`（38 项全部 pass）。
- 虚拟设备 profile 实时列表：`evidence/device-profiles-summary.txt`（45 个 profile，均不能
  复现 ESP-IDF 组件裁剪编译）。
- 已发布回复：<https://github.com/m5stack/M5GFX/pull/490#issuecomment-8293301001>
  （1 条英文评论；PR 保持 OPEN，代码未改）

## 文件

- `report.md`：完整报告（根因、验证过程、边界与风险）
- `run.json`：结构化记录
- `evidence/`：PR 元数据、CI 快照、构建与编译对照输出、设备 profile 摘要
- `code/`：最小 IDF 工程、Arduino sketch 与可重建的裁剪 include 编译脚本

## 未覆盖项

- hardware validation：`NOT RUN`。改动是 ESP-IDF 编译期头文件可用性防护，没有需要实机观察的
  运行时行为变化。
- virtual-device validation：`NOT RUN`。该失败发生在缺少组件头文件的编译阶段，虚拟设备运行
  的是已构建固件/Arduino 路径，无法表示该 IDF 组件裁剪组合；实时列表 45 个 profile 无对应
  构建链。
- 新 fallback 运行路径（`init()` 打 `ESP_LOGE` 返回 `false`、`setBrightness()` 空操作）：
  `NOT RUN`，只做编译和源码核对，未在无 LEDC 的固件上运行观察日志。
