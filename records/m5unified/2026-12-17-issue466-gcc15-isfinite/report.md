# M5Unified #466 报告：GCC 15 下 `Power_Class.inl` 未限定 `isfinite`

## 背景与现象

- 来源：https://github.com/m5stack/M5Unified/issues/466 ，作者 `workFLOw42`，英文条目。
- 环境（作者报告）：ESPHome 2026.12.1，PlatformIO + Arduino framework，`m5stack-cores3`，arduino-esp32 4.0.0，framework-arduinoespressif32-libs 6.1.1 / ESP-IDF 6.1.1，Xtensa GCC 15.2.0，M5Unified 0.3.1（master @ `fb20bf9`），M5GFX 0.3.1（`504242a`）。
- 报错：`src/utility/Power_Class.inl:3165:9: error: 'isfinite' was not declared in this scope; did you mean 'std::isfinite'?`，位于 `Power_Class::getVBUSVoltage()`。
- 条目状态：OPEN，无评论，无 m5stack 组织成员回复；需要正常分诊回复。

## 源码核对

- `M5Unified` 0.3.1 tag 与 master 均为 `fb20bf98cf73416bf15e004cd4b2237972900f7d`；`develop` `b191420` 同一行仍为 `if (isfinite(f))`。
- `src/utility/Power_Class.inl:3165` 调用未限定 `isfinite(f)`；文件顶部仅包含 `../M5Unified.hpp`、`Power_Class.hpp`、`m5unified_i2c_addr.hpp`、`M5IOE1_Class.hpp`，未直接包含 `<cmath>` 或 `<math.h>`。
- 同库 `src/utility/Buzzer_Class.inl:9` 包含 `<cmath>`，`:52` 使用 `std::isfinite(frequency)`；因此作者建议的修复与库内既有写法一致。

## 验证

环境：macOS 主机，`arduino-cli 1.6.0`，临时数据目录装入官方 `esp32-core-4.0.0` 与 `esp32s3-libs-4.0.0`；编译器为 Xtensa GCC `15.2.0`（`esp-15.2.0_20251204`）；M5Unified `fb20bf9`，M5GFX `504242a`。

1. **GCC 最小 TU（复现诊断）**
   - `#include <cmath>` + `bool g(float f){return isfinite(f);}`：GCC 15.2.0 报 `'isfinite' was not declared in this scope; did you mean 'std::isfinite'?`，与 issue 文本一致。
   - 同一 TU 改为 `std::isfinite(f)`：编译通过。
   - GCC 14.4.0 在同一最小 TU 下同样失败，说明该写法依赖额外头文件的全局转发，而非 GCC 15 独有。
2. **完整 sketch 构建（官方 arduino-esp32 4.0.0）**
   - Sketch：`code/s466.ino`（`M5.begin(); M5.update();`），FQBN `esp32:esp32:m5stack_cores3`。
   - 未打补丁的 M5Unified 0.3.1 + M5GFX 0.3.1：构建 **PASS**（524403 bytes flash / 26844 bytes RAM）。
   - 原因：M5GFX 0.3.1 的 `lgfx_filesystem_support.hpp:27` 包含 `<math.h>`，`Arduino.h -> esp32-hal.h:30` 也包含 `<math.h>`；libstdc++ `<math.h>` 在全局命名空间引入 `using std::isfinite;`，所以 `Power_Class.inl:3165` 在该包含链下可用。
   - 因此作者在 ESPHome/PlatformIO 下的精确失败路径**本地未复现**；其包含链必然缺少该传递 `<math.h>` 声明（可能是不同 M5GFX 头文件/PlatformIO 依赖解析/编译参数差异），需要作者提供完整 verbose 编译命令与 ESPHome 配置才能进一步定位。
3. **补丁构建**
   - `patches/0001-power-class-std-isfinite.patch`：在 `Power_Class.inl` 增加 `#include <cmath>`，并将 `:3165` 改为 `std::isfinite(f)`。
   - 对 base `fb20bf9` 执行 `git apply --check`：通过。
   - 打补丁后同一 sketch 在 arduino-esp32 4.0.0 下构建 **PASS**（flash/RAM 字节数不变）。

## 结论与建议

- 源码层面缺陷成立：在仅可见 `<cmath>` 的工具链/包含顺序下会编译失败；建议合入 `std::isfinite` + `#include <cmath>` 的最小修复，使 `Power_Class.inl` 不依赖传递包含。
- 无法从本地构建确认 ESPHome 2026.12.1 的精确包含链差异；已在回复中说明未复现并请求作者提供 verbose 编译参数/完整配置。
- 证据等级：`code-level verification`（含主机侧最小 TU 与完整 sketch 构建）；`hardware validation`、`virtual-device validation` 为 `NOT RUN`（纯编译期问题）。

## 未覆盖项

- ESPHome 2026.12.1 / PlatformIO 实际失败构建：NOT RUN（本地未搭建对应环境）。
- arduino-esp32 3.3.12 回退路径：NOT RUN。
- 实机与虚拟设备运行：NOT RUN（编译失败发生在构建阶段，无可运行的固件产物；未做运行时验证）。

## 后续复核（2026-12-17，作者回传 picolibc 根因）

作者新评论提供了 ESPHome 2026.12.1 / PlatformIO 的 verbose 编译行与 `-H` 包含链：编译带 `-specs=.../picolibc.specs`，其 `*cpp`/`*cc1plus` 用 `-isystem` 把 `picolibc/include` 置于 libstdc++ include 之前；`M5Unified.cpp` 经 `M5GFX -> Arduino.h -> esp32-hal.h -> <math.h>` 命中 picolibc 的 C `math.h`，libstdc++ 的 `<math.h>` 包装从未被包含，故全局无 `std::isfinite` 转发，而 `<cmath>` 会 `#undef isfinite` 宏。

本机复核（GCC 15.2.0 `esp-15.2.0_20251204`，工具链自带 `picolibc.specs`）：

- 作者最小 TU `#include <cmath>` + `#include <math.h>` + 未限定 `isfinite`：不加 specs 通过；加 `-specs=.../picolibc.specs` 报 `'isfinite' was not declared in this scope`，与 issue 一致；`-H` 显示直接包含 picolibc 的 `math.h`。
- 同一 TU 改为 `std::isfinite`：加 specs 也通过。
- 本地 GCC 14.2.0 工具链加 specs 同样失败，说明与 GCC 15 无必然关系，取决于 picolibc specs 与包含顺序。

上轮「本地未复现 ESPHome/PlatformIO 精确失败」的差异已由 picolibc specs 解释（上轮 arduino-cli 构建未使用该 specs）；修复建议不变。证据：`evidence/picolibc-specs-repro.txt`。
