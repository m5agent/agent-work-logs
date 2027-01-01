# M5GFX #490：缺少 esp_driver_ledc 时保护 Light_PWM 对 driver/ledc.h 的包含 报告

## 背景

- 来源：[m5stack/M5GFX#490](https://github.com/m5stack/M5GFX/pull/490)，作者 `ainyan03`，
  英文，OPEN；抓取时 0 comments / 0 reviews。
- 现象或需求：ESP-IDF 6+ 的 `driver` 组件不再强制带 `esp_driver_ledc`。作者称在裁剪掉
  `esp_driver_ledc` 的构建中，`lgfx_v1_platforms.cpp` 因
  `src/lgfx/v1/platforms/esp32/Light_PWM.inl` 无条件 `#include <driver/ledc.h>` 而编译失败，
  即使没有使用 `Light_PWM`。
- 目标：核对 PR 的头文件保护、无 LEDC 时的降级实现、以及 ARDUINO / 有 LEDC 路径是否保持
  不变。

## 结论

- 状态：`PASS`（code-level verification + 本地构建级验证；hardware / virtual-device
  validation `NOT RUN`）。
- 根因或关键判断：PR head `8a43db54e3ef86098e35ddaaee65875abeb631f9` 在非 ARDUINO 分支用
  `#elif __has_include(<driver/ledc.h>)` 选择是否包含 LEDC 头并定义
  `LGFX_HAS_DRIVER_LEDC`；无该头时包含 `<esp_log.h>`，`init()` 通过 `ESP_LOGE` 报错并返回
  `false`，`setBrightness()` 为空操作；文件的开始与结尾都 `#undef` 该宏。
- 改动范围：仅 `src/lgfx/v1/platforms/esp32/Light_PWM.inl`（+26/−2）。`src/` 内没有其它
  `driver/ledc.h` / LEDC API / `LGFX_HAS_DRIVER_LEDC` 引用。
- 兼容性：ARDUINO 分支（含 3.x periman 重挂载与旧版 `ledcSetup` 路径）未改动；有
  `<driver/ledc.h>` 的 ESP-IDF 构建仍走原有实现。

## 证据

### 代码或配置

```text
Light_PWM.inl:30-42  ARDUINO 分支不变
Light_PWM.inl:43-45  #elif __has_include(<driver/ledc.h>) / define LGFX_HAS_DRIVER_LEDC
Light_PWM.inl:46-50  无头时 #include <esp_log.h>
Light_PWM.inl:87     ESP-IDF LEDC 路径仅在 LGFX_HAS_DRIVER_LEDC 存在时启用
Light_PWM.inl:104    实现主体条件：ARDUINO || LGFX_HAS_DRIVER_LEDC
Light_PWM.inl:187-199 降级实现：init() ESP_LOGE + return false；setBrightness() 空操作
Light_PWM.inl:206    文件末尾 #undef LGFX_HAS_DRIVER_LEDC
CMakeLists.txt:36-38 IDF >= 6 仍保留 COMPONENT_REQUIRES ... esp_driver_ledc
```

### 执行

- 环境：
  - ESP-IDF v6.1（version.txt 6.1.0），esp32，xtensa-esp-elf g++ 15.2.0，`-std=gnu++26`
  - ESP-IDF 5.5.5，esp32，xtensa-esp-elf g++ 14.2.0
  - Arduino core `m5stack:esp32` 3.3.10-a（`m5stack:esp32:m5stack_core`）
   与 `esp32:esp32` 2.0.17（`esp32:esp32:esp32`）
- 正常 IDF 构建：最小工程 `code/idf_test`（组件 `M5GFX` 指向 PR head）分别用
  `idf.py -DIDF_TARGET=esp32 build` 构建 IDF 6.1 与 5.5.5；两次均
  `Project build complete`，完整日志 0 warning，IDF 6.1 构建出 18 个 M5GFX 目标文件并链接
  `libM5GFX.a`。
- 裁剪 include 编译对照（IDF 6.1）：从正常构建的 `compile_commands.json` 取 M5GFX 的
  8 个 C++ 翻译单元，移除包含 `esp_driver_ledc`、`esp_hal_ledc`、`esp_driver_i2s`、
  `esp_hal_i2s` 的 include 目录，保持 `-Werror` 等原标志编译。
  - base `08868a9a75825f53008cfcdb12bc2032683fb12c`：7/8 通过；
    `lgfx_v1_platforms.cpp` 失败：
    `Light_PWM.inl:43:11: fatal error: driver/ledc.h: No such file or directory`。
  - PR head：8/8 通过（`M5GFX.cpp`、`lgfx_v1.cpp`、`lgfx_v1_panel.cpp`、
    `lgfx_v1_touch.cpp`、`lgfx_v1_platforms.cpp`、`LGFXBase.cpp`、`lgfx_fonts.cpp`、
    `Panel_M5HDMI.cpp`），全部 0 warning。
  - 脚本与最小工程：`code/compile_pruned.py`、`code/idf_test`。
- Arduino 构建：`code/arduino_test/light_pwm_check` 分别用 core 3.3.10-a 与 2.0.17 编译，
  均通过、0 warning（flash 332111 / 288505 bytes，RAM 22928 / 21824 bytes）。
- 上游 CI：抓取时 38 项检查全部 pass（IDF、Arduino 多目标矩阵、SourceCheck 等），
  见 `evidence/pr-checks.txt`。
- 虚拟设备：实时查询本机 Device Service 得到 45 个 profile，列表见
  `evidence/device-profiles-summary.txt`；本次是 ESP-IDF 组件裁剪编译问题，虚拟设备运行
  已构建固件，无法表示缺少 `esp_driver_ledc` 头文件的编译组合。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | IDF 6.1 裁剪 include 前后 base/head 对照；IDF 6.1、5.5.5 正常构建；Arduino 3.3.10-a、2.0.17 构建均 0 warning |
| code review | PASS | 防护分支、宏作用域与降级实现符合描述；无其它 LEDC 引用 |
| transport | NOT RUN | 本改动不涉及通信路径 |
| device_response | NOT RUN | 本改动不涉及设备协议 |
| data_behavior | NOT RUN | 本改动不涉及数据行为 |
| visual_or_physical | NOT RUN | 本改动不涉及显示或外设输出 |
| hardware validation | NOT RUN | 编译期防护，无实机运行时行为需要观察 |
| virtual-device validation | NOT RUN | 虚拟设备不能复现 ESP-IDF 组件裁剪后的头文件缺失构建 |

## 验证边界

- 未在真实“裁剪后缺 `esp_driver_ledc`”的完整 IDF 工程中跑 `idf.py build`，而是用正常构建的
  编译命令移除对应组件 include 路径来复现作者描述的编译失败；组件的 linker 依赖与 Kconfig
  组合未覆盖。
- 新 fallback 的运行时行为（`ESP_LOGE` 输出、`init()` 返回 `false`、`setBrightness()` 空操作）
  只做了编译与源码核对，`NOT RUN`。
- 非阻塞观察：`CMakeLists.txt:36-38` 在 IDF ≥ 6 仍要求 `esp_driver_ledc`，因此标准组件构建
  不会进入无头分支；若作者能补充触发该分支的具体构建方式（例如裁剪了该组件依赖的工程配置），
  有助于记录该兼容路径的适用范围。

## 风险与回滚

- 本次仅只读评审，未修改上游仓库、未 push、未关闭 PR；PR 保持 OPEN。
- 唯一对外动作是发送一条英文评论
  <https://github.com/m5stack/M5GFX/pull/490#issuecomment-8293301001>；
  若需撤回可删除评论，无其它副作用。
