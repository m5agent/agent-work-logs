# Tab5 ESP32-P4 UIFlow2 虚拟主机报告

## 背景

- 来源：设备中心计划接入多台 M5Stack 虚拟主机，优先测试 UIFlow2 固件和 UI。
- 需求：ESP32 主控要支持固件烧录、实际屏幕尺寸显示、触摸/按键交互、自动截图断言，并按主控分类便于迁移。
- 目标：完成 Tab5 的 P4 后端，并确认全量 ESP32 矩阵没有回归；CardputerZero 明确排除。

## 结论

Tab5 虚拟主机已经闭环：

1. 构建 UIFlow2 P4 固件和同一构建的 `micropython.elf`。
2. 使用 `esp-emu 0.50.0`、`esp32p4_rev0_rom.elf` 和 Tab5 eFuse 越过原 bootloader 故障。
3. P4 主机连接 C6 ESP-Hosted slave，协处理器运行 `network_adapter 2.12.6`。
4. 仿真构建保留官方 M5GFX/M5Unified 绘制路径，Panel DSI 改用 PSRAM framebuffer，ST7123 触摸读取 GDB 可见邮箱。
5. 测试工具把原始 `720x1280` framebuffer 按 rotation 1 转成物理横向 `1280x720` PNG。
6. 触摸逻辑坐标经逆旋转写入原始面板坐标，真实验证 `640,520 -> 199,640`，UI 计数 `0 -> 1`。
7. 使用真实 `esptool` 分块写入 16 MiB 虚拟 Flash，写后逐字节一致，再从同一份 Flash 启动。

全量矩阵结果：`13 PASS / 0 FAIL / 1 EXCLUDED`。

归档中的串口和 esptool 文件是脱敏摘要：移除了本机回环端口和虚拟 MAC，
折叠了逐块进度行，但保留所有 `Wrote` 和 `Hash of data verified.` 行。
原始文件的大小和 SHA256 记录在 `evidence/REDACTION.md`。

## 根因与实现

### P4 启动故障

`esp-emu 0.49.0` 的 P4 ROM/eFuse 组合不匹配，官方 Tab5 固件在 bootloader 阶段触发 `Load access fault`。升级到 `0.50.0` 并使用 rev0 ROM 与 Tab5 `1.0` eFuse 后启动进入应用。

### 显示与触摸

公开 `esp-emu` 没有 ST7121 MIPI-DSI 设备模型。本次没有伪造 UI：

- `M5STACK_EMULATOR=1` 时，`Bus_DSI::init()` 返回成功；
- `Panel_DSI::init()` 分配真实尺寸 PSRAM framebuffer；
- 暴露 `m5_emu_framebuffer`、宽高和触摸邮箱；
- UIFlow2/M5GFX 继续执行原有绘制和触摸代码；
- GDB 只负责读取 framebuffer、写入触摸状态。

### P4 下载地址限制

`esp-emu` P4 下载模式当前只接受 8 MiB 地址空间，高位地址会回卷。例如写 `0xAA0000` 实际落到了 `0x2A0000`。

处理方式：

- 仅仿真构建使用专用分区表，把 `factory/sys/vfs/storage` 全部放到 8 MiB 以下；
- 生产 Tab5 分区布局不变；
- 应用与 VFS 按 1 MiB 分块，通过真实 `esptool` 写入；
- 每块可使用重启后的下载会话，最终对完整 16 MiB 虚拟 Flash 做逐字节校验。

### 文件系统与启动脚本

Tab5 的 `sys` 分区在测试镜像中为空，早期 `_boot.py` 在 sys 挂载失败后直接跳过 VFS 初始化。改为分别捕获 sys/vfs 挂载错误后，`/flash` 能正常挂载测试脚本。仿真构建还显式启用 UART REPL，并冻结最小 `boot.py`，保证串口标记和 `main.py` 自动执行。

## 构建与执行

构建：

```bash
python3 tests/uiflow2/build_tab5_emulator.py --clean
```

单设备全链路：

```bash
python3 tests/uiflow2/run_device_matrix.py \
  --device tab5 \
  --flash-transport esp-emu \
  --out-dir /tmp/m5-tab5-matrix
```

全量矩阵：

```bash
python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-full-matrix
```

关键串口：

```text
TAB5_BOARD 22
TAB5_DISPLAY 1280 720
TAB5_UI_DRAWN 1280 720
TAB5_TOUCH 640 520 1
TAB5_DRAW_AFTER_TOUCH 1
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | IDF 构建产出 `micropython.elf`、`micropython.bin` 和 16 MiB merged image |
| flash | PASS | 真实 `esptool` 分块写入后，完整 virtual flash 与期望镜像逐字节一致 |
| transport | PASS | P4 与 C6 ESP-Hosted bridge 建立，C6 输出 slave init 标记 |
| device_response | PASS | UIFlow2 `M5.begin()`、板型 `22`、显示 `1280x720` |
| data_behavior | PASS | 触摸计数 `0 -> 1`，串口输出触摸逻辑坐标 `640,520` |
| visual_or_physical | PASS | 非空 `1280x720` 首帧，触摸后 `7900` 个颜色通道变化 |
| full matrix | PASS | StopWatch、StickS3、AtomS3R、CoreS3、Cardputer-ADV、StamPLC、StackChan、PaperColor、PaperMono、Core2、Nesso N1、NanoC6、Tab5 |
| browser UI | PASS | Playwright 加载 14 张设备卡，验证 StickS3 profile，并从 StopWatch 浏览器运行时抓取两帧 |

## 验证边界

- 所有验证均为仿真，不是真机 PASS。
- Tab5 仿真构建关闭 LVGL Python 绑定；当前覆盖官方 M5GFX/UIFlow2 原生 UI 路径。生产配置不变。
- Core2 仍有低概率 PSRAM/cache 不稳，矩阵配置最多自动重试两次；本次全量回归首轮通过。

## 风险与回滚

- 仿真专用分区表和 `M5STACK_EMULATOR` 分支只在测试构建启用，不影响生产固件。
- 回滚可撤销主项目提交 `57c102f`，并在 `uiflow_micropython` 和两个 submodule 反向应用记录中的 patch。
- 真机发布或对外声明仍需在真实 Tab5 上执行同一固件路径验证。
