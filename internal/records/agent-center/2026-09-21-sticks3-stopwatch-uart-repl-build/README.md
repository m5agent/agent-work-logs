# StickS3 / StopWatch 启用 UART REPL 固件构建

- 日期：`2026-09-21`
- 结果：`PASS`（编译与产物级）；`NOT RUN`（实机烧录与串口回环）
- 工作类型：`code_change`
- 问题来源：用户要求为 StickS3 与 StopWatch 各构建一个 `MICROPY_HW_ENABLE_UART_REPL=1` 的固件，用于通过串口（而非仅 USB）控制设备，并明确先不烧录
- 源码版本：`uiflow_micropython @ d3277da229b914aa6a3707ab68730719fa1b75f0`（branch `develop_m5things`，`m5stack/version.txt` = `V2.5.3`）
- 环境：Apple Silicon macOS + 本地 Docker（ESP-IDF 官方镜像 `espressif/idf:v5.5.4`，digest `sha256:b9f2d6ea…`；在其上加装 quilt/future 得到本地构建镜像）；内网代理与路径已脱敏

## 结论

1. 两块板各构建出一个启用 UART REPL 的完整可烧录镜像，**未烧录**：
   - StickS3：`uiflow-d3277da2-esp32s3-spiram-8mb-sticks3-v2.5.3-20260921.bin`，8,384,512 B，`sha256 411305db…e13fd`
   - StopWatch：`uiflow-d3277da2-esp32s3-spiram-16mb-stopwatch-v2.5.3-20260921.bin`，16,773,120 B，`sha256 61c3a523…d6868`
2. 改动仅两行：两个板级 `mpconfigboard.h` 的 `MICROPY_HW_ENABLE_UART_REPL` 由 `(0)` 改为 `(1)`。两块板的镜像体积与 UIFlow2 v2.5.3 已发布镜像一致，说明除该开关外没有引入其他差异。
3. 产物级证据表明开关真的生效：两个 ELF 里都存在 `uart_stdout_init` / `uart_stdout_tx_strn` / `uart_irq_handler`；这三段代码只在 `MICROPY_HW_ENABLE_UART_REPL` 打开时才编译。
4. **未验证**：实机烧录、串口 REPL 握手、UART0 引脚是否与板载外设冲突、UART 侧日志/交互带宽。这些需要设备在手且用户授权烧录后才能确认。

## 关键证据

- `evidence/artifacts-and-symbols.txt`：两个镜像的大小、SHA-256、UF2 体积，以及 ELF 中的 UART REPL 符号
- `evidence/build-transcript-summary.txt.gz`：完整构建日志（含两次构建的起止时间与 `*_EXIT=0`）
- `patches/0001-enable-uart-repl-sticks3-stopwatch.patch`：唯一源码改动
- `evidence/mpconfigboard.h.StickS3` / `evidence/mpconfigboard.h.StopWatch`：改动后的板级配置快照

## 文件

- `report.md`：完整报告（含可复现构建命令与踩坑记录）
- `run.json`：结构化记录
- `evidence/`：构建日志、产物信息、配置快照
- `patches/`：源码改动

## 未覆盖项

- 未烧录、未接串口，因此没有任何设备行为证据；
- 未确认 UART REPL 使用的物理引脚（MicroPython ESP32 端口默认 `MICROPY_HW_UART_REPL=0` 即 UART0，115200 8N1，未在板级配置里重定义）；
- 未提交上游：改动停留在工作区，未创建分支或 MR（用户未要求）。

## Follow-up（2026-09-21 晚）

两枚产物随后已烧录到硬件区 StickS3 / StopWatch 并完成串口 REPL 编程验证（含刷前 `not_micropython`
对照、刷后 `repl_exec` 执行 MicroPython），见
`../2026-09-21-sticks3-stopwatch-uart-repl-flash-and-repl-test/`。本记录中「未烧录」的结论仅对该记录的
时点成立。
