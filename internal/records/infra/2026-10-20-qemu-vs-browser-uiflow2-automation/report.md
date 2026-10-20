# M5StopWatch-QEMU 与浏览器模拟器对比报告

## 背景

用户希望判断 `zqqf16/M5StopWatch-QEMU` 与当前浏览器模拟平台哪一种更适合做 UIFlow2 自动测试流程。

QEMU 项目是 2026-10-20 首次发布的 `v0.1.0`，声称可以在 QEMU 中运行未经修改的 M5Stack StopWatch 固件；当前平台则是由 Espressif `esp-emulator` WASM、浏览器外设模型和 StopWatch 固件 HAL 移植组成。

## QEMU 实现

### 板级模型

QEMU 项目新增 `-M m5stopwatch` machine，主要补丁包括：

- ESP32-S3R8 八线 PSRAM；
- S3 I2C master；
- GP-SPI2 + GDMA、CO5300 QSPI AMOLED；
- M5PM1、M5IOE1、CST820、BMI270、RX8130、ES8311 ID；
- GPIO 寄存器、按键和触摸；
- QOM 传感器属性。

QSPI 数据被解码为 CO5300 寄存器写和 RGB565 像素写，最终显示到 QEMU 图形控制台。因此可以使用 QEMU 的 `screendump` 获得 466×466 PNG。

### 自动化接口

- `GET /frame.png`：QMP `screendump` + ETag；未变化返回 304；
- `GET /api/state`：固件、进程状态、传感器；
- `GET /api/ping`：QMP 往返延迟；
- `GET /api/serial`：UART0 SSE；
- `POST /api/serial`：写 UART0；
- `POST /input`：按键和触摸；
- `POST /api/sensor`：QMP `qom-set`；
- `POST /api/switch` / `/api/reset` / `/api/upload`：重启、切固件和上传合并镜像。

QMP 层本身还支持：
`shot`、`key`、`keys`、`tap`、`swipe`、`sleep`。

## 当前浏览器模拟器

- CPU/Flash/PSRAM/GPIO/UART 由 Espressif esp-emulator WASM 提供；
- 没有 SPI/QSPI/I2C/I2S 总线回调；
- 屏幕需要固件把 RGB565 framebuffer 写入共享 RAM，并输出 `M5EMU:SHARED`；
- 输入和传感器由 m5emu 固件垫片接收；
- 自动化通过浏览器 `window.m5emu` 或 Playwright；
- 已建立 14 个 M5Stack 设备 profile、统一目录和官方实物外壳。

## 实际运行结果

### QEMU + 官方 UserDemo

结果：通过。

- 466×466 屏幕正常出图；
- M5PM1/M5IOE1/CST820/BMI270/RX8130/ES8311 ID 初始化日志可见；
- A+B 长按可改变画面；
- QMP 传感器注入成功；
- 屏幕帧 PNG 约 23–28 KB。

### QEMU + 官方 UIFlow2 StopWatch v2.5.3

结果：失败。

串口只有：

```text
ESP-ROM:esp32s3-20210327
rst:0x1 (POWERON),boot:0x4 (SPI_FLASH_BOOT)
load:0x3fce2820,len:0xcf8
load:0x403c8700,len:0xb34
load:0x403cb700,len:0x2d24
entry 0x403c8890
```

10 秒内没有二级 bootloader 或应用日志，`/frame.png` 为黑屏，PNG 仅 711 B。

### 当前浏览器模拟器

- UserDemo：有真实帧回传、输入注入和 `window.m5emu`；
- 官方 UIFlow2：I2C/板级失败，frames=0；
- 本地 UIFlow2 源码构建：能到 UIFlow banner 和 UART REPL，但显示仍为 0×0。

## 自动化对比

| 维度 | QEMU | 浏览器 |
| --- | --- | --- |
| 测试 runner | HTTP + QMP，无需浏览器 | Playwright/浏览器 JS |
| 屏幕输出 | QEMU console `screendump` PNG | 固件共享 framebuffer |
| 输入 | QMP 事件 | JS/GPIO/UART |
| 串口 | SSE + POST | Worker UART |
| 传感器 | QOM 属性 | UART 文本命令 |
| 固件要求 | 未修改 merged bin | 需要 m5emu 适配 |
| 多型号 | 每个型号需 QEMU machine | 已有 profile 框架 |
| 许可 | GPL-2.0 QEMU patches/binaries | Apache-2.0 WASM + 自有 MIT |

### QEMU 实测延迟

UserDemo、Headless Web：

- `/frame.png` 5 秒轮询 107 次；
- 静止画面 106 次 304；
- 平均响应 10.73 ms，P95 12.39 ms；
- QMP 往返平均 0.21 ms；
- A+B 长按后 ETag 变化。

## 哪个更方便

### UIFlow2 自动测试后端：QEMU 更有潜力

原因：

1. 不依赖 UIFlow2 固件修改；
2. 板级外设和 QSPI 屏幕完整；
3. HTTP/QMP 接口天然适合 CI 和无头任务；
4. 串口、按键、触摸、IMU、电池均有独立注入入口；
5. 截图和 ETag 可以直接做像素回归。

但必须先把 UIFlow2 在 QEMU 中的 ROM-only 停滞问题解决，否则这条路线目前不能交付。

### 多设备 UI 与设备中心：当前平台更方便

原因：

1. 已有 14 个设备档案；
2. 有官方实物图、结构图和统一页面；
3. 有设备目录/API 和导出工具；
4. 浏览器页面更适合人工查看和未来设备中心嵌入；
5. QEMU 当前只有 StopWatch 一台 machine。

## 推荐架构

```text
设备中心
  ├─ 当前平台：目录、设备外壳、任务/状态、人工预览
  ├─ QEMU backend：StopWatch 高保真固件与屏幕、QMP 输入/传感器
  └─ WASM backend：快速 UIFlow2/固件启动、UART 与轻量 UI 预览
```

短期优先级：

1. 定位 QEMU UIFlow2 ROM-only 停滞；
2. 在 QEMU 上验证 UIFlow2 UI 和 REPL；
3. 把 QEMU 的 `/frame.png`、`/input`、`/api/sensor`、`/api/serial` 接入当前平台；
4. 保留浏览器外壳作为设备中心展示层；
5. 再评估是否将其他型号做成 QEMU machine。

## 验证边界

- QEMU UserDemo 已完整启动并出图；UIFlow2 未启动成功。
- 未测试 QEMU 中 UIFlow2 的 REPL 文件下发。
- 未测试高帧率动画下 `screendump` PNG 编码的稳定性。
- 未做 UIFlow2 Web Serial 虚拟链路。
- 未修改 QEMU 或 UIFlow2 源码。
