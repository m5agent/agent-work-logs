# ESP-Emulator 全量 UIFlow2 虚拟主机矩阵报告

## 背景与目标

目标是让此前列出的 ESP32 主控都能按统一方式启动官方 UIFlow2 固件、
回传与物理屏幕方向/尺寸一致的画面、注入按键或触摸，并为后续 UI 自动测试
和实时预览提供稳定的机器可读入口。

本轮要求不是只看串口启动，而是对每台有屏设备同时验证：

1. 目标分辨率首帧；
2. 首帧不是全黑或单色空画面；
3. 注入设备对应输入后画面发生像素变化；
4. 生成可直接人工查看的规范 PNG；
5. 所有设备的参数集中在同一矩阵中，可单独或全量重跑。

## 结论

最终矩阵：

```json
{"PASS": 12, "BLOCKED": 2, "FAIL": 0}
```

PASS：

- ESP32-S3：StopWatch、StickS3、AtomS3R、CoreS3、Cardputer-ADV、
  StamPLC、StackChan、PaperColor、PaperMono；
- ESP32-C6：Nesso N1、NanoC6 console；
- ESP32 LX6：Core2。

BLOCKED：

- Tab5：P4 后端在 board/display 初始化前故障；
- CardputerZero：RP3A0/BCM2837 Linux，不是 ESP32 UIFlow2 目标。

## Nesso N1 根因

现象是 135x240 截图出现斜线/逐行错位，连纯红填屏也有固定偏移的异常像素。
像素 trace 和 CASET/RASET 表明 ST7789 窗口写入正确，Surface 报告
`135x240 stride=540`，因此继续怀疑 framebuffer 模型并没有依据。

实际原因是 QEMU `screendump` 输出 PPM 时每行按 4 字节对齐：

- 135 像素 × 3 字节 = 405 字节；
- 实际行步长为 408 字节，每行增加 3 字节 padding；
- 240 行共增加 720 字节；
- 旧测试工具按 405 字节紧凑行读取，画面每行逐渐偏移。

修复后，读取器同时接受 packed PPM 和 QEMU padded PPM，将像素规范化为紧凑
RGB，并直接生成 PNG。Nesso N1 的规范截图显示完整 135x240 UI，触摸后
`touches` 从 0 变为 1，坐标变为 `66,158`。

## 实现

### 统一矩阵

- `tests/uiflow2/device_matrix.json`
  - 记录后端、QEMU 路径、machine、固件、VFS 区间、分辨率、输入、
    等待时间、eFuse 版本和 NanoC6 串口标记；
- `tests/uiflow2/run_device_matrix.py`
  - 支持单设备、全量、console、blocked smoke 和 backend-required；
  - 输出 `summary.json`、每设备命令输出、截图和串口日志。

### 图像验收

`run_profile_ui_test.py` 现在：

- 解析标准 PPM header/comment；
- 识别 QEMU 的 4 字节行对齐；
- 输出 `.packed.ppm` 和 `.png`；
- 校验首帧/输入后帧尺寸一致；
- 校验非黑像素数和颜色数下限；
- 只有规范像素确实变化时才返回 `PASS`。

### 设备档案

- 9 台 S3 和 Nesso N1 从旧的 `not-run/PARTIAL` 更新为
  `reference-ready/display-*-pass`；
- `runtime.execution = native-qemu` 明确区分本地 QEMU 与浏览器 WASM；
- 浏览器设备页在本地 QEMU 型号上禁用固件 worker，避免把页面档案误当成
  可直接运行的 WASM 主机；
- 设备中心契约明确 `reference-ready + native-qemu` 表示本地 QEMU 已验证。

## 执行

```bash
python3 tests/uiflow2/run_device_matrix.py --allow-blocked \
  --out-dir /tmp/m5-uiflow2-device-matrix
```

单独复测：

```bash
python3 tests/uiflow2/run_device_matrix.py --device nesso-n1
python3 tests/uiflow2/run_device_matrix.py --device core2
```

其它验证：

```bash
python3 platform/tests/test_catalog.py
python3 platform/tests/test_qemu_profiles.py
python3 platform/tools/qemu_profiles.py --check
node --check platform/web/device.js
node --check platform/web/device-shell.js
```

浏览器回归使用系统 Chrome 执行 Playwright：

```bash
PLAYWRIGHT_CHROMIUM_EXECUTABLE='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' \
M5_SIM_BASE=<local-test-endpoint> npm test
```

结果：14 个设备卡片加载、StickS3 页面无错误、StopWatch 参考运行时输出
2 帧并返回固件 SHA256。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build/patch | PASS | 现有 S3/C6 补丁未新增改动；Python/JS/JSON 检查通过 |
| transport | PASS | QMP 串口/输入可用；NanoC6 USB-Serial-JTAG 标记通过 |
| device_response | PASS | UIFlow2 runtime、板型和分辨率进入测试代码 |
| data_behavior | PASS | 11 台有屏设备输入后规范像素变化；NanoC6 串口循环运行 |
| visual_or_physical | PASS（仿真） | 11 台有屏设备的 before/after PNG 与总览图 |
| 真机 | NOT RUN | 本轮没有硬件执行 |

设备矩阵：

| 设备 | 结果 | 分辨率/验收 |
| --- | --- | --- |
| StopWatch | PASS | 466x466 圆屏触摸 |
| StickS3 | PASS | 135x240 A 键 |
| AtomS3R | PASS | 128x128 A 键 |
| CoreS3 | PASS | 320x240 触摸 |
| Cardputer-ADV | PASS | 240x135 键盘 |
| StamPLC | PASS | 240x135 前面板键 |
| StackChan | PASS | 320x240 触摸 |
| PaperColor | PASS | 400x600 按键刷新 |
| PaperMono | PASS | 480x800 触摸刷新 |
| Core2 | PASS | 320x240 FT5x06；`-m 0` |
| Nesso N1 | PASS | 135x240 ST7789 触摸 |
| NanoC6 | PASS | USB-Serial-JTAG console；无屏 |
| Tab5 | BLOCKED | P4 `Load access fault`；DSI/触摸缺失 |
| CardputerZero | BLOCKED | 非 ESP32，独立 Linux ARM64 |

## Tab5 复核

已分别执行：

1. esp-emu 0.49.0 默认 ROM -> bootloader；
2. `--skip-rom --skip-bootloader` 直达应用；
3. P4 eFuse `1.0`、`1.1`、`3.0`。

三种方式均在早期访问 `0x19` 触发总线/加载错误。因此不能把 Tab5 的
bootloader 崩溃宣称为 UIFlow2 UI 验证，也不能靠简单换 eFuse 修复。
后续需要可修改的 P4 仿真后端以及 MIPI-DSI/触摸模型。

## Core2 稳定性观察

有一次全量运行中 Core2 首帧为黑，并出现
`Cache disabled but cached memory region accessed`。检查发现本机残留了
多个数小时前的 QEMU/lldb 测试进程。终止残留进程后，Core2 单测和完整矩阵
均稳定通过。该现象说明后台并发/资源压力仍是测试环境风险，不能据此认定
Core2 代码回归。

## 风险与回滚

- 所有显示模型是功能模型，不是面板时序/电气级模型；
- Core2 仍需 `-m 0`，PSRAM/cache 稳定性未彻底修复；
- 当前自动化替换 VFS 用户文件，不是 USB/esptool 协议级烧录；
- 回滚源码可撤销 `f6faee8`；回滚后设备档案恢复为上一版状态。

## 未覆盖

- 真实屏幕色彩、亮度、触摸校准和机械结构；
- 音频、摄像头、射频、完整 GPIO/外设与总线时序；
- Tab5 P4/DSI/触摸/C6 协处理器；
- 设备中心进程级执行器和实时帧/串口 WebSocket；
- USB/esptool 协议级虚拟烧录。
