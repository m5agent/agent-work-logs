# StackFlow #27 复核报告

## 来源

- Issue: <https://github.com/m5stack/StackFlow/issues/27>
- 作者: bunyayuya-sketch（外部用户，无 comments，open）
- 源码: `m5stack/StackFlow` `main` @ `6d71fc70f7c2ff2587c73ded06407d01c4cd20f1`（2026-11-18）
- 文件: `ext_components/StackFlow/stackflow/StackFlowUtil.cpp`

## 现场状态

Issue 为英文，外部用户发起，截至复核时 0 条评论、状态 open。无相关 open PR。
本工作为只读复核，只发一条英文回复。

## 证据路径

1. 该缺陷位于主机端 C++ 工具函数，非 ESP32 固件；本机 Device Service
   `GET /api/v1/devices` 返回 45 个设备，均为 ESP32 系列，无 AX630C/StackFlow Linux profile，
   故 virtual-device validation 不适用。
2. 无 AX630C 实机，hardware validation `NOT RUN`。
3. 以 host-level test 原样编译上游 `StackFlowUtil.cpp`，运行报告的最小复现。

## 复现结果

环境：macOS arm64，Apple clang（libc++），zeromq 4.3.5_2（Homebrew），AddressSanitizer。

编译命令（与报告等价，仅调整本机库路径）：

```sh
D=ext_components/StackFlow/stackflow
g++ -std=gnu++17 -g -fsanitize=address -include cstdint -include cstring -include cerrno -include stdexcept \
  -I"$D" -I/opt/homebrew/include t.cpp "$D/StackFlowUtil.cpp" -L/opt/homebrew/lib -lzmq -lpthread -o t
ASAN_OPTIONS=detect_leaks=0 ./t
```

输出（`evidence/repro-output.log`）：

```
1 delta "}"      : data=[{"delta":"}] delta=[]
2 last chunk    : finish=[]
3 delta C:\\    : delta=[C:\\",]
4 \uD83D\uDE00  : 5C 75 44 38 33 44 ED B8 80
5 encode_base64(""):
libc++abi: terminating due to uncaught exception of type std::out_of_range: basic_string
... Abort trap: 6
```

- 第 1、2、3、4 项与报告一致。
- 第 5 项：报告环境为 ASan SEGV（`StackFlowUtil.cpp:299`）；本机 libc++ 在空字符串
  `operator[]` 上抛 `std::out_of_range` 并 abort。两种表现均证明 `encode_base64("")` 越界/崩溃。
  根因仍为 `base64_encode` 在 `inlen == 0` 时 `i -= 1` 无符号回绕（L296/L299）。
- 额外检查（`evidence/extended-output.log`）：
  - `\u3042` → `E3 81 82`
  - `encode_base64("abc")` ret=4，out=`YWJj`
  - delta 为 `" {"` 时 `data` 吞入 `error`/`object`/`work_id`（报告第 1 点后段）
  - 孤立高代理项 `\uD83Dx` 原样输出 `\uD83Dx`

## 代码核对

- `sample_json_str_get`：状态 10（对象/数组）只计数 `{`/`}`，不跟踪字符串与转义（L59–72）；
  状态 100 只用 `last_c != '\\'` 判断引号闭合（L74–85），无法识别 `\\"` 这样的偶数反斜杠。
- `sample_unescapeString`：高代理项分支 `do { ... } while (codepoint >= 0xD800 && codepoint <= 0xDBFF);`
  立即尝试读下 4 个十六进制字符，遇到下一个 `\u` 的 `\` 失败后回退输出字面 `\u`（L199–228）；
  随后低代理项 0xDE00 被单独送去 `unicode_to_utf8`，得到 3 字节 `ED B8 80`。
- `encode_base64` 空输入路径：`out.resize(0)`，`base64_encode` 循环不执行，`i -= 1` 回绕，
  `(i % 3) == 0` 成立并读取 `in[i]`（L296–299）。
- 调用点核对：`StackFlow.cpp` L51 的 `call(sample_json_str_get(_raw,"object"), sample_json_str_get(_raw,"data"))`、
  `projects/llm_framework/main_sys/src/event_loop.cpp` L201–202、`sys_pull` L496–498 与 L749、
  `main_tts` L577–590、`main_melotts` L567–590、`main_llm` L618 与 L631–633 均存在。

## 结论边界

- 已确认缺陷与报告一致；报告提出的修复方向与代码结构相符，但本次未修改或验证补丁。
- 未在 AX630C / M5Stack 设备或 `main_llm` 等服务进程中端到端复现。
- 未测试 Linux x86_64/libstdc++ 环境；崩溃形态差异已在回复中注明。
