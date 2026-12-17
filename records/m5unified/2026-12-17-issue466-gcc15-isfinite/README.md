# M5Unified #466 分诊：GCC 15 下 Power_Class.inl 未限定 `isfinite`

- 日期：`2026-12-17`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5Unified/issues/466 （作者 `workFLOw42`，英文条目，OPEN，无评论）
- 源码版本：`m5stack/M5Unified` `0.3.1` / `master` @ `fb20bf98cf73416bf15e004cd4b2237972900f7d`；`develop` @ `b1914204f5294045c8285f199ed30155374514a9`；`m5stack/M5GFX` `0.3.1` @ `504242a08f9f0518455596316cd83e92c66aeb10`
- 环境：macOS 主机，`arduino-cli 1.6.0`，官方 `esp32-core-4.0.0` 与 `esp32s3-libs-4.0.0` 发布包，Xtensa GCC `15.2.0`（`esp-15.2.0_20251204`）

## 结论

`src/utility/Power_Class.inl:3165` 调用未限定的 `isfinite(f)`，且 `Power_Class.inl` 本身没有包含 `<cmath>`；在 GCC 15.2.0 下仅可见 `<cmath>` 时会复现原报错（`isfinite was not declared; did you mean std::isfinite`）。作者建议的 `std::isfinite` 加 `#include <cmath>` 正确，且与 `Buzzer_Class.inl` 既有写法一致；本地打补丁后 arduino-esp32 4.0.0（CoreS3）最小 sketch 构建通过。

需要说明：用官方 arduino-esp32 4.0.0 + M5Unified 0.3.1 + M5GFX 0.3.1 在 `arduino-cli` 下构建未打补丁的最小 sketch 也通过，因为 M5GFX 头文件会间接引入 `<math.h>`（`lgfx_filesystem_support.hpp:27` 及 `Arduino.h -> esp32-hal.h:30`），从而提供全局 `std::isfinite` 转发。因此 **精确的 ESPHome 2026.12.1 / PlatformIO 失败构建本地未复现**；回复中已如实说明并请求作者提供 verbose 编译参数。

## 关键证据

- 源码位置：`Power_Class.inl:3165`（未限定 `isfinite`，文件无 `<cmath>`/`<math.h>`）；`Buzzer_Class.inl:9,52` 已使用 `#include <cmath>` + `std::isfinite`。
- GCC 15.2.0 最小 TU：`#include <cmath>` + `isfinite(f)` 复现原报错；`std::isfinite(f)` 通过。
- 构建：未打补丁 0.3.1 与打补丁副本均在 `esp32:esp32:m5stack_cores3` 下构建成功（524403 bytes flash / 26844 bytes RAM）。
- 日志：`evidence/gcc-isfinite-minimal.txt`、`evidence/source-and-environment.txt`、`evidence/build-*.log`。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/issues/466#issuecomment-7799675290
- Issue 保持 `OPEN`，未关闭、未 push 上游、未改动他人仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：源码与工具链核对、GCC 最小复现、构建日志
- `patches/0001-power-class-std-isfinite.patch`：最小修复（base `fb20bf9` `git apply --check` 通过）
- `code/s466.ino`、`code/isfinite_gcc15_test.cpp`：最小构建 sketch 与复现 TU

## 未覆盖项

- ESPHome 2026.12.1 / PlatformIO 实际失败构建：NOT RUN（未在本机搭建对应 ESPHome 环境；官方 arduino-esp32 4.0.0 + arduino-cli 下未复现）。
- `hardware validation` / `virtual-device validation`：NOT RUN（纯编译期问题，无运行时可验证行为；也未做运行时验证）。
- 3.3.12 回退路径：NOT RUN。
