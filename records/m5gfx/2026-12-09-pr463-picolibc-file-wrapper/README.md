# M5GFX #463 picolibc 下启用 `DataWrapperT<FILE>`

- 日期：`2026-12-09`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/463>
- 源码版本：`m5stack/M5GFX @ 3a1071d0d42bc9351c4d3ff6e2eff4ee38e804bc`（PR head，base `6d51af9829ec72b7393f604c34ea8b363e81f419` / develop）
- 环境：macOS arm64；ESP-IDF v6.1（`CONFIG_LIBC_PICOLIBC=y`）；xtensa-esp-elf 15.2（`-specs=picolibc.specs`）与 14.2；本机 Device Service 的 `atom-echo` profile（`esp32sim` 运行时）；无实机

## 结论

ESP-IDF 6.1 默认 C 库 picolibc 的 `<stdio.h>` 用 `_FILE_DECLARED`
（以及 `___FILE_DECLARED`）声明 `FILE`，而原判断只看 `__FILE_defined` /
`_FILE_DEFINED` / `_FSTDIO`。因此 `DataWrapperT<FILE>` 特化从未编译，`DataWrapperT<void>`
落到无操作的泛型实现，路径类文件 API 静默失效。本 PR 同时做两件事：补上 `_FILE_DECLARED`，
并让头文件自己包含 `<stdio.h>`（`__has_include` 保护）。

在 IDF 6.1/picolibc 下用同一份探针分别链接 develop 与 PR head，虚拟设备串口显示：
develop `file_wrapper=0` / `open(缺失路径)=1`，PR head `file_wrapper=1` / `open(缺失路径)=0`；
ELF 符号也相应从“只有空实现、不链接 stdio”变为“`DataWrapperT<__file>` 全套 + fopen/fread/fclose/fseek/ftell”。
两部分改动都是必要的：仅补 marker 而不包含 `<stdio.h>` 时，只包含本头文件的翻译单元仍然看不到 `FILE`；
只包含 `<stdio.h>` 而不补 marker 时，picolibc 下依旧选中空实现。

证据等级：virtual-device validation（运行时选择与 `open()` 行为）＋ code-level verification
（预处理 marker、类型断言矩阵、ELF 符号）。未发现阻塞问题；仅有一处注释措辞与实测不符（非阻塞）。
实机、真实文件系统上的 `loadFont()` / `drawBmpFile()`、其他 SoC 与 Arduino 路径未验证。

## 关键证据

- 运行时（同一 app、同一 profile，仅换库版本）：develop `M5GFX463 file_wrapper=0` /
  `M5GFX463 open_missing=1`；PR head `file_wrapper=1` / `open_missing=0`。
  `file_wrapper` 即 `std::is_base_of<DataWrapperT<FILE>, DataWrapperT<void>>`。
- ELF 符号：develop 只有 `DataWrapperT<void>::close/read/seek/skip/tell` 空实现，
  且未链接 `fopen`/`fread`；PR head 有 `DataWrapperT<__file>::*` 全套并链接
  `fopen/fread/fclose/fseek/ftell`。
- marker 实测（14.2 与 15.2 一致）：picolibc `<stdio.h>` → `_FILE_DECLARED`；
  newlib `<stdio.h>` → `_FSTDIO`、`__FILE_defined`；两者 `<string.h>` 单独均不定义任何 marker。
- 类型断言矩阵：仅含 `DataWrapper.hpp` 的 TU 在 develop 下两种 libc 都无法命名 `FILE`，
  PR head 下均通过；预先包含 `<stdio.h>` 时 develop 仅 picolibc 失败、newlib 通过。
- 主机侧回归：g++/glibc 下两版本的 `DataWrapperT<void>` 行为一致（open/read/tell/seek、
  缺失路径返回 false）。
- 构建：IDF 6.1、esp32 目标，两版本均 `-Werror` 通过，规格与产物 SHA256 见 `evidence/build.txt`。

## 文件

- `report.md`：完整报告、代码路径与逐项结果
- `run.json`：结构化记录
- `evidence/`：构建身份、串口日志、ELF 符号、marker/断言矩阵、主机回归、会话元数据、两版头文件
- `code/`：IDF 探针工程与构建脚本、预处理断言探针、主机回归探针

## 未覆盖项

- 实机：`NOT RUN`（无 ESP32 实机；运行在 `esp32sim` 虚拟设备上）。
- 真实文件系统上的 `loadFont()` / `drawBmpFile()` / `createFromBmpFile()`：`NOT RUN`
  （探针直接调用 `DataWrapperT<void>::open()`；镜像未挂载文件系统）。
- ESP-IDF 6.x 的 S3/P4/C6 等目标、Arduino-ESP32 及其他平台：`NOT RUN`
  （仅做了 xtensa-esp32 的编译矩阵）。
- 小屏目标（SAMD21/AVR 等）在包含 `<stdio.h>` 后新启用 FILE 包装带来的代码体积增量：`NOT RUN`。
