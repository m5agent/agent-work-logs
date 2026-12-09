# M5GFX #463 picolibc 下启用 `DataWrapperT<FILE>`

- 日期：`2026-12-09`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/463>
- 源码版本：`m5stack/M5GFX @ 3a1071d0d42bc9351c4d3ff6e2eff4ee38e804bc`（PR head）
  - base：`6d51af9829ec72b7393f604c34ea8b363e81f419`（develop）
  - 分支：`datawrapper_picolibc`，单个提交，1 个文件 +7/-1
  - 运行日状态：OPEN、MERGEABLE / CLEAN；37/37 CI pass（含 IDF 6.0.2）；无评论、无评审
  - 注意：CI 的 IDF 6.0.2 任务只编译库，本缺陷是静默选中空实现，不会让编译失败，因此 CI 通过不构成回归保护
- 环境：macOS arm64；ESP-IDF v6.1（`CONFIG_LIBC_PICOLIBC=y`）；xtensa-esp-elf
  `esp-15.2.0_20251204`（`-specs=<build>/specs/picolibc.specs`）与 `esp-14.2.0_20260121`；
  host g++ 21.0.0（glibc）；本机 Device Service 的 `atom-echo` profile（ESP32-PICO-D4，
  `esp32sim` 运行时）；无实机

## 背景与现象

ESP-IDF 6 起默认 C 库是 picolibc（`components/esp_libc/Kconfig`：`default LIBC_PICOLIBC`）。
picolibc 的 `<stdio.h>` 这样声明 `FILE`：

```c
#ifndef _FILE_DECLARED
typedef __FILE FILE;
#define _FILE_DECLARED
#endif
```

而 `src/lgfx/v1/misc/DataWrapper.hpp` 原本只在 `__FILE_defined`、`_FILE_DEFINED`、`_FSTDIO`
任一存在时才提供 `DataWrapperT<FILE>` 特化。picolibc 一个都不定义，于是
`DataWrapperT<FILE>` 回落到泛型模板（`open()` 继承 `DataWrapper::open()`，恒返回 `true`），
`DataWrapperT<void>` 落到无操作的 `#else` 版本。作者报告的现象因此成立：
`loadFont(path)` 对不存在的文件返回成功，`drawBmpFile` / `drawJpgFile` / `drawPngFile` /
`drawQoiFile` / `createFromBmpFile` 对正常文件失败。

## 改动范围

PR 只改 `DataWrapper.hpp`：

1. `:27-31` 在 `<string.h>` 之后、`pgmspace.h` 之前增加
   `#if __has_include(<stdio.h>)` / `#include <stdio.h>` / `#endif`；
2. `:108-109` 的 marker 判断追加 `|| defined (_FILE_DECLARED)`。

两处是互补的：marker 追加解决“`<stdio.h>` 已被别的头文件包含、但判断不认 picolibc”的情况；
自包含 `#include <stdio.h>` 解决“本头文件被单独包含时根本没有 `FILE`”的情况。

## 代码级核对

### marker 事实（实测，非文档推断）

`xtensa-esp32-elf-g++ -E -dM`，14.2 与 15.2 结果一致：

| 被测头文件 | newlib | picolibc |
| --- | --- | --- |
| `<string.h>` 单独 | 无 marker | 无 marker |
| `<stdio.h>` 单独 | `_FSTDIO`、`__FILE_defined` | `_FILE_DECLARED` |
| 经 `#include "M5GFX.h"` 后 | `_FSTDIO`、`__FILE_defined` | `_FILE_DECLARED` |

最后一行说明：真实库构建里 picolibc 的 `FILE` 其实已经可见（经平台头文件间接包含），
失败原因确实是判断没接受 `_FILE_DECLARED`，而不是 `<stdio.h>` 没被包含。但只包含
`DataWrapper.hpp` 的翻译单元（例如只引 `lgfx/v1/misc/DataWrapper.hpp` 的上层代码）在两种 libc
下都看不到 `FILE`，所以第 1 处改动仍有必要。

### 类型断言矩阵

探针：`code/probe_header_only.cpp`（只含 `DataWrapper.hpp`）与
`code/probe_stdio_first.cpp`（先含 `<stdio.h>`），断言
`std::is_base_of<DataWrapperT<FILE>, DataWrapperT<void>>`。脚本
`code/check_preprocessor.sh`，输出 `evidence/compile-matrix.txt`：

| revision | libc | 仅含头文件 | 预含 stdio.h |
| --- | --- | --- | --- |
| develop | newlib | FAIL（`FILE` 未声明） | PASS |
| develop | picolibc | FAIL（`FILE` 未声明） | FAIL（选中空实现，复现 bug） |
| PR head | newlib | PASS | PASS |
| PR head | picolibc | PASS | PASS |

`gnu++11` / `gnu++14` / `gnu++17` 下 PR head 的 picolibc 组合均通过；`__has_include` 在本仓
已有先例（`M5GFX.cpp:13`、`M5GFX.h` 相关平台头等），未引入新的工具链要求。

### 真实 IDF 6.1 构建与 ELF 符号

探针工程 `code/idf/`：ESP-IDF 6.1、目标 esp32、M5GFX 作为组件，`app_main()` 打印
`is_base_of<DataWrapperT<FILE>, DataWrapperT<void>>` 与
`DataWrapperT<void>::open("/no_such_dir/missing_font.bin")` 的返回值。两版本均以 `-Werror`
构建通过，`CONFIG_LIBC_PICOLIBC=y`，编译参数含
`-specs=<build>/specs/picolibc.specs`。

`nm -C gfx463.elf`（`evidence/symbols.txt`）：

- develop：只有 `DataWrapperT<void>::close/read/seek/skip/tell`（空实现），
  没有 `DataWrapperT<__file>`，也没有 `fopen`/`fread`/`fclose`/`fseek`/`ftell`；
- PR head：`DataWrapperT<__file>::close/open/read/seek/skip/tell` 全套，
  并链接 `fopen`、`fread`、`fclose`、`fseek`、`ftell`。

路径类 API 的调用链：`LGFXBase::loadFont(const char*)`（`LGFXBase.hpp:824`）、
`draw*File` 宏（`LGFXBase.hpp:960`）、`LGFX_Sprite::createFromBmpFile`
（`LGFX_Sprite.hpp:206`）→ `_create_data_wrapper()`（`LGFXBase.hpp:1064`）→
`DataWrapperTFactoryT<void>::create()`（`DataWrapper.hpp:328-330`）→ `new DataWrapperT<void>`。
所以上述符号差异就是这些 API 是否真正读文件的分界。

## 虚拟设备运行

同一份探针源码、同一设备 profile、同一运行时，只替换 M5GFX 版本：

| 版本 | firmware SHA256 | 会话 | 串口标记 |
| --- | --- | --- | --- |
| develop `6d51af9` | `2a603fda…a6c29` | `fb9f99eeed884a6e91dc13c1b0d9ef9a` | `file_wrapper=0`、`open_missing=1` |
| PR head `3a1071d` | `5e4fc720…5312e` | `37091ae1f01a45b999ea5a3203cbeabb` | `file_wrapper=1`、`open_missing=0` |

完整串口见 `evidence/serial-base.txt`、`evidence/serial-pr.txt`；两镜像均正常启动到
`app_main` 并打印 `M5GFX463 done`。`open_missing=1` 正是作者描述
“`loadFont(path)` 对缺失文件报告成功”的直接原因；补丁后同一调用返回 0。

镜像与设备信息见 `evidence/build.txt`、`evidence/device-atom-echo.json`、
`evidence/sessions.json`；会话结束后已停止，未保留占用。

## 主机侧回归（newlib/glibc 路径）

`code/host_runtime.cpp` 在 g++/glibc（`__FILE_defined`）下分别链接两版本，输出完全一致：
`open_existing=1`、`read1=4 ABCD`、`tell=4`、`seek2=0`、`read2=2 CD`、`open_missing=0`
（`evidence/host-runtime.txt`）。说明新增的 `#include <stdio.h>` 与 marker 判断没有改变
原本已工作的路径。

## 非阻塞问题

新增注释（`DataWrapper.hpp:27-29`）写的是：

> with newlib `<string.h>` happened to bring one in. picolibc's does not.

实测 newlib 的 `<string.h>` 单独不定义四个 marker 中的任何一个（见上表）。真正让 newlib
构建“碰巧”可用的，是别的头文件先包含了 `<stdio.h>`；本 PR 的行为与结论不受影响，但注释把
偶然路径说得过于具体，建议改为“以前依赖别的头文件先包含 `<stdio.h>`，没有任何保证”。

## 逐项结果

| 检查 | 结果 | 观察 |
| --- | --- | --- |
| `base-picolibc-noop` | PASS | develop + picolibc 选中空实现，缺失路径 `open()` 返回 1，复现作者现象 |
| `head-picolibc-selected` | PASS | PR head + picolibc 选中 FILE 包装，缺失路径 `open()` 返回 0 |
| `marker-picolibc` | PASS | picolibc `<stdio.h>` 只定义 `_FILE_DECLARED`（+`___FILE_DECLARED`） |
| `marker-newlib` | PASS | newlib `<stdio.h>` 定义 `_FSTDIO`、`__FILE_defined` |
| `header-self-contained` | PASS | 仅含 `DataWrapper.hpp` 的 TU 在 PR head 两 libc 下均可编译 |
| `newlib-selection-unchanged` | PASS | develop/PR head 在 newlib 下都选中 FILE 包装 |
| `elf-symbols` | PASS | 空实现 → `DataWrapperT<__file>` + stdio 函数；见 `evidence/symbols.txt` |
| `idf6-build` | PASS | 两版本 esp32 目标 `-Werror` 构建通过，`CONFIG_LIBC_PICOLIBC=y` |
| `host-regression` | PASS | glibc 下 open/read/tell/seek/缺失路径两版本一致 |
| `comment-wording` | REVIEW | 注释把 newlib 的偶然包含归因给 `<string.h>`，实测不成立；仅措辞问题 |
| `realfs-loadfont` | NOT RUN | 探针未挂文件系统，未用真实字体/BMP 走 `loadFont`/`draw*File` |
| `physical-hardware` | NOT RUN | 无 ESP32 实机，运行在 `esp32sim` |
| `other-socs-arduino` | NOT RUN | 仅 xtensa-esp32 + IDF 6.1 编译矩阵 |
| `small-target-size` | NOT RUN | 新启用 FILE 包装对小屏目标（SAMD21/AVR）的代码体积增量未测 |

## 未覆盖项与风险

- 未在实机与真实文件系统上验证 `loadFont()` / `drawBmpFile()`；本次运行的是
  `DataWrapperT<void>::open()` 这一共同下层，串口与符号证据足以定位选择逻辑，但不等于
  端到端文件读取已跑通。
- ESP-IDF 6.x 在 S3/P4/C6 等目标的 picolibc 组合、Arduino-ESP32 及其他平台未构建。
- 补丁会让此前“`<stdio.h>` 存在但从未被包含”的平台（例如部分 Arduino 小屏目标）开始编译
  FILE 包装；行为会从“静默成功”变为真实文件 I/O，代码体积可能增加。本次未测其体积影响。
- 回滚方式：还原 `DataWrapper.hpp` 的 7 行即可，无其他文件与运行时状态依赖。
