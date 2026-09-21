# StickS3 / StopWatch 启用 UART REPL 固件构建报告

## 背景

- 来源：用户直接要求「阅读相关文档，重新编译一下固件，主要是为 StickS3 构建一个
  `MICROPY_HW_ENABLE_UART_REPL=1` 的固件，另外也给 stopwatch 构建一个，我要通过串口控制设备，
  现在似乎只能通过 usb 控制，编译完先别烧录」。
- 现状：两块板的 `mpconfigboard.h` 都是 `MICROPY_HW_ENABLE_UART_REPL (0)`。ESP32 端口中该宏
  默认值为 `(!MICROPY_HW_USB_CDC && !MICROPY_HW_ESP_USB_SERIAL_JTAG)`，而两块板走原生 USB CDC，
  所以显式关掉后 REPL 只在 USB 上。
- 目标：产出两个启用 UART REPL 的完整可烧录镜像；不烧录。

## 结论

- 状态：`build` = PASS，`transport` / `device_response` / `data_behavior` / `visual_or_physical` = NOT RUN。
- 关键判断：只需把 `MICROPY_HW_ENABLE_UART_REPL` 打开。该宏同时控制 `uart_stdout_init()` 的调用
  （`m5stack/main.c` 的 `mp_task`，与上游 `ports/esp32/main.c` 相同）以及 `uart_stdout_init/tx_strn`
  两个函数体的编译；打开后 REPL 会额外挂到 UART0（115200 8N1，未在板级重定义 `MICROPY_HW_UART_REPL`）。
- 改动范围：两个板级头文件各一行，不改公共代码、不改分区表、不改字体或 LVGL 配置。

两个产物与 UIFlow2 v2.5.3 已发布镜像体积**完全一致**（StickS3 8,384,512 B；StopWatch 16,773,120 B），
这符合「只翻一个宏」的预期。

## 证据

### 代码或配置

```diff
 m5stack/boards/M5STACK_StickS3/mpconfigboard.h
-#define MICROPY_HW_ENABLE_UART_REPL         (0)
+#define MICROPY_HW_ENABLE_UART_REPL         (1)

 m5stack/boards/M5STACK_StopWatch/mpconfigboard.h
-#define MICROPY_HW_ENABLE_UART_REPL         (0)
+#define MICROPY_HW_ENABLE_UART_REPL         (1)
```

产物级证据（`evidence/artifacts-and-symbols.txt`）：

| 板 | 镜像 | 大小 (B) | SHA-256 |
| --- | --- | --- | --- |
| StickS3 | `uiflow-d3277da2-esp32s3-spiram-8mb-sticks3-v2.5.3-20260921.bin` | 8,384,512 | `411305db702887ccc194c9ff1094add87611147bdfc971e6fd69d123766e13fd` |
| StopWatch | `uiflow-d3277da2-esp32s3-spiram-16mb-stopwatch-v2.5.3-20260921.bin` | 16,773,120 | `61c3a52389fb0753a196fed189a2ac7dbae882ca88827106fdaf6317990d6868` |

两个 ELF 中同时存在：

```text
uart_stdout_init      FUNC GLOBAL   （362 B）
uart_stdout_tx_strn   FUNC GLOBAL   （58 B）
uart_irq_handler      FUNC LOCAL    （111 B）
```

`ports/esp32/uart.h` 里的三个定义全部位于 `#if MICROPY_HW_ENABLE_UART_REPL` 内，因此这些符号的存在
即证明该宏在本次构建中为 1。

### 执行

环境：

- 宿主机：Apple Silicon macOS；工作区 `/Users/.../uiflow_micropython`（提交 `d3277da2`）。
- 编译容器：官方 `espressif/idf:v5.5.4`（与仓库 CI/GitHub Actions 指定的 IDF 版本一致；
  容器内 `IDF_PATH=/opt/esp/idf`）。因官方镜像不含 `quilt`，且 Python 环境缺 `future`，
  在其上做了一层本地镜像（`apt-get install quilt` + `pip install future`）。
- 工具链版本由镜像决定；`idf.py` 通过容器内 `export.sh` 注入 PATH。

关键命令（`-C m5stack`，`BOARD=` 指定板型，内网代理 IP 已省略）：

```bash
# 1) 取子模块（顶层 + micropython 需要的 berkeley-db/tinyusb/micropython-lib
#    + esp-adf 的 esp-adf-libs/esp-sr + lv_binding_micropython 的 lvgl/pycparser）
git submodule update --init --depth 1
git -C micropython        submodule update --init --depth 1 lib/berkeley-db-1.xx lib/tinyusb lib/micropython-lib
git -C esp-adf            submodule update --init --depth 1 components/esp-adf-libs components/esp-sr
git -C m5stack/cmodules/lv_binding_micropython submodule update --init --depth 1 lvgl pycparser

# 2) 打仓库自带补丁（quilt 分发）
make -C m5stack patch

# 3) 交叉编译器 littlefs 打包器
make -C m5stack mpy-cross
cmake -S tools/littlefs -B tools/littlefs/build && make -C tools/littlefs/build -j4
cp tools/littlefs/build/littlefs2 tools/littlefs/prebuilt/

# 4) 两块板各打一份完整固件
make -C m5stack BOARD=M5STACK_StickS3  PYTHON=<idf-python> pack_all   # STICKS3_EXIT=0
make -C m5stack BOARD=M5STACK_StopWatch PYTHON=<idf-python> pack_all  # STOPWATCH_EXIT=0
```

结果：`evidence/build-transcript-summary.txt.gz` 中两个构建均以退出码 0 结束，耗时约 4 分钟
（StickS3 增量 ~1 min，StopWatch 全量 ~4 min，含 LVGL/M5UI）。

### 与 CI 的差异（构建踩坑）

复现这套构建时遇到四个非显然问题，都记录在此，避免下次重复排查：

1. `make` 默认用宿主 `python3` 跑 `tools/nvs_partition_gen.py`，本机 Python 3.12 已无 `distutils`。
   解决：显式传 `PYTHON=<IDF venv 的 python>`（本次用 `/tmp/py` 包装脚本）。
2. 容器内 PATH 不含 `idf.py`（entrypoint 被 `docker exec` 跳过），必须先 `source /opt/esp/idf/export.sh`。
3. `tools/littlefs/prebuilt/` 被 `.gitignore` 忽略，仓库里没有预编译 `littlefs2`，CI 通过
   `make -C m5stack littlefs` 现场生成；官方镜像不含 `quilt`/`cmake`(默认 PATH) 也没有该目录。
4. `lv_binding_micropython` 需要自己的 `lvgl` 与 `pycparser` 子模块——CI 的 `make -C m5stack submodules`
   会递归初始化这些目录；本记录在第 1 步里按需补齐，否则 StickS3 报 `lvgl/lvgl.h: No such file`，
   StopWatch 报 `Directory '.../lv_binding_micropython/lvgl' does not contain a component`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 两次 `pack_all` 退出码 0；两个 8 MB / 16 MB 完整镜像生成，含 bootloader + 分区表 + NVS + app + 系统/用户文件系统 |
| transport | NOT RUN | 未接串口，未做 REPL 握手或回环 |
| device_response | NOT RUN | 未烧录 |
| data_behavior | NOT RUN | 未烧录 |
| visual_or_physical | NOT RUN | 未烧录；也未核对 StickS3/StopWatch 上 UART0（GPIO43/44）是否被复用 |

## 验证边界

- 本次只证明「开关已编译进固件、镜像完整可生成」，不能推断实机串口可用。
- MicroPython ESP32 端口默认把 REPL 放在 UART0，115200 8N1，引脚未在板级配置里重映射。
  烧录前应确认这两块板的 UART0 是否引出、是否与别的功能复用。仓库文档
  （`docs/source/controllers/sticks3.rst`、`stopwatch.rst`）目前没有 UART 章节，未提供引脚说明。
- 工作区改动未提交，未对抗发布固件做逐字节 diff；结论依据是体积一致 + 符号存在。

## 风险与回滚

- 本次没有任何不可逆操作：**未烧录**、未改分区表、未动 NVS。Docker 容器与本地构建镜像可随时删除。
- 回滚源码：`git checkout -- m5stack/boards/M5STACK_StickS3/mpconfigboard.h m5stack/boards/M5STACK_StopWatch/mpconfigboard.h`
  （或反向应用 `patches/0001-enable-uart-repl-sticks3-stopwatch.patch`）。
- 若后续实机发现 UART0 与板载外设冲突，需要在板级头文件里显式定义
  `MICROPY_HW_UART_REPL` / `MICROPY_HW_UART_REPL_BAUD` 换用其他 UART 或引脚，并重新构建。
