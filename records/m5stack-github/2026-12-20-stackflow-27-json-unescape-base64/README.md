# m5stack/StackFlow issue #27 JSON string extraction / unescape / base64 复核

- 日期：`2026-12-20`
- 结果：`PARTIAL`（host-level test 复现报告中的四项缺陷；physical hardware 与 virtual-device `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/StackFlow/issues/27>
- 已发布回复：<https://github.com/m5stack/StackFlow/issues/27#issuecomment-7871015949>
- 源码版本：`m5stack/StackFlow @ 6d71fc70f7c2ff2587c73ded06407d01c4cd20f1`
- 环境：macOS arm64 主机；Apple clang/libc++；Homebrew zeromq 4.3.5_2；ASan 编译上游 `StackFlowUtil.cpp` 未改动

## 结论

外部报告 `sample_json_str_get` / `sample_unescapeString` / `encode_base64` 的缺陷属实。
在本地主机上原样编译 `ext_components/StackFlow/stackflow/StackFlowUtil.cpp` 并运行报告中的
最小复现，确认：

1. `delta` 含 `}` 时 `data` 被提前截断；含 `{` 时越界吞入后续字段；结尾为转义反斜杠时字符串
   判定错误（`StackFlowUtil.cpp` L59–85）。
2. 最后一帧 `finish: true` 因此丢失。
3. `\uD83D\uDE00` 输出 `5C 75 44 38 33 44 ED B8 80`（字面 `\uD83D` + 孤立低代理项），不是
   合法 UTF-8（L199–228）。
4. `encode_base64("")` 因 `i -= 1` 无符号回绕触发越界崩溃（L296/L299）；本机 libc++ 表现为
   `std::out_of_range` abort，而非报告环境的 ASan SEGV，但同样崩溃。`encode_base64("abc")`
   返回 `YWJj`，`\u3042` 解码为 `E3 81 82`，与报告一致。

报告中引用的调用点（`StackFlow.cpp` L51、`main_sys/src/event_loop.cpp` L201–202、
`main_melotts`、`main_tts`、`main_llm` 以及 `sys_pull` 的 `encode_base64` 调用）在源码中
存在；未在设备或服务进程中做端到端运行。

## 关键证据

- 构建或运行：以 g++/clang++ `-std=gnu++17 -fsanitize=address` 编译上游 `StackFlowUtil.cpp`
  与复现文件。
- 日志、测量或协议：`evidence/repro-output.log`（原报告 5 项检查）、
  `evidence/extended-output.log`（BMP 转义、`encode_base64("abc")`、`" {"` delta 等额外检查）。
- 代码位置：`code/t.cpp`、`code/t2.cpp`、`code/run_repro.sh`。

## 文件

- `report.md`：完整复核报告
- `run.json`：结构化记录
- `evidence/`：原始运行输出
- `code/`：复现代码与编译脚本

## 未覆盖项

- **physical hardware `NOT RUN`**：没有 AX630C 或其他 M5Stack 实机。
- **virtual-device validation 未使用**：StackFlow 是 Linux/AX630C 主机端组件，不是 ESP32 固件；
  本机 Device Service 的 45 个设备 profile 均为 ESP32 设备，无 AX630C/StackFlow profile。
- **端到端服务 `NOT RUN`**：未启动 `main_llm`/`main_tts`/`main_sys` 等进程验证流式链路。
- **Linux x86_64/libstdc++**：未重跑报告原始环境；本机为 macOS arm64/libc++，崩溃形态略有差异。
- 仅确认问题，未修改上游代码。
