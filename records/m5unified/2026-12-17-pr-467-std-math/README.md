# M5Unified #467 评审：Power_Class.inl 显式包含 `<cmath>` 并改用 `std::isfinite` / `std::isnan`

- 日期：`2026-12-17`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/467 （作者 `ainyan03`）
- 源码版本：`m5stack/M5Unified` base `develop` @ `b1914204f5294045c8285f199ed30155374514a9`，PR head `44351482f4eff31968c15ce86695505d4c7b1196`
- 环境：macOS 主机；`xtensa-esp-elf-g++ (crosstool-NG esp-15.2.0_20251204) 15.2.0` 与该工具链自带 `picolibc.specs`

## 结论

PR 改动正确且范围最小，未发现阻塞问题。`src/utility/Power_Class.inl` 补上 `#include <cmath>`，并将两处未限定调用改为 `std::isfinite(f)`（`getVBUSVoltage()` 路径）和 `std::isnan(mv)`（`CONFIG_IDF_TARGET_ESP32C6` 的 `getBatteryLevel()` 路径），修复了 #466 在 picolibc 包含顺序下全局 `isfinite` 不可见的问题。结论覆盖到 `code-level verification`（源码核对 + 本机 GCC 15.2.0 最小 TU 语法编译），完整 M5Unified 在 picolibc 下的构建由作者报告与 PR CI 覆盖，本机未复跑；`hardware validation` 与 `virtual-device validation` 为 NOT RUN（纯编译期问题，无运行时可验证行为）。

## 关键证据

- 源码核对：head `4435148` 仅修改 `src/utility/Power_Class.inl`（+4/-2）；`#include <cmath>` 位于第 12 行，第 3167 行 `std::isfinite(f)`，第 3443 行 `std::isnan(mv)`；`src/` 下无其它未限定 `isfinite`/`isnan`/`isinf` 调用。
- 最小复现（Xtensa GCC 15.2.0，见 `evidence/picolibc-math-minimal.txt`）：`#include <cmath>` 下未限定 `isfinite(f)` / `isnan(f)` 加 `-specs=picolibc.specs -std=gnu++20` 复现 `'isfinite' was not declared in this scope`；`std::isfinite` / `std::isnan` 在无 specs、picolibc specs、C++11 与 C++20 下均通过。
- PR CI（审查时点）：30 项 pass，6 项 pending（含 `esp32c6 (IDF 6.1)`、`esp32 (IDF 6.1)`、`esp32p4 (IDF 6.1)`、`esp32s3 (IDF 5.2.6)`、`m5stack:esp32:m5stack_core (3.2.5)`、`m5stack:esp32:m5stack_cores3 (3.2.5)`），无失败项；详见 `evidence/pr-checks.txt`。
- Patch 对 base `b1914204` `git apply --check` 通过。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/467#issuecomment-7805707267
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：源码核对、最小编译复现、PR 检查状态
- `patches/0001-pr467.diff`：PR 完整 diff
- `code/`：最小复现 TU（`unqualified.cpp`、`qualified.cpp`）

## 未覆盖项

- `hardware validation` / `virtual-device validation`：NOT RUN。纯编译期修复，无运行时行为可验证；未在虚拟设备上运行。
- 完整 `M5Unified.cpp` 在 `picolibc.specs` 下的库级构建：NOT RUN（作者正文说明该组合仍有工具链头文件无关错误；本机只做最小 TU 语法编译，并以 PR CI 构建结果作参考）。
- ESPHome 2026.12.1 / PlatformIO 实际失败构建的复跑：NOT RUN。
