# M5StopWatch-Emulator UIFlow2 全链路烧录与模拟可行性报告

## 背景

- 来源：用户提供了桌面项目 `M5StopWatch-Emulator`，希望评估其模拟器实现、模拟范围，以及能否支持 UIFlow2 的完整烧录、运行、UI 优化、自动测试和实时预览。
- 现象或需求：现有项目已经能把 StopWatch UserDemo 跑进浏览器，但还需要判断这条路线能否扩展到 UIFlow2 StopWatch 固件和 UIFlow2 IDE。
- 目标：
  1. 拆清项目实现和实际模拟范围；
  2. 用真实 UIFlow2 StopWatch 固件验证启动；
  3. 验证完整 Flash 写入、UART REPL 和用户代码执行；
  4. 判断 UI 实时预览和自动测试接口能否实现；
  5. 给出可落地的分阶段方案，不把仿真结果当作真机验收。

## 结论

- 状态：`PARTIAL`
- 关键判断：
  1. **现有项目不是纯 UI 假模拟。** 它运行真实 ESP32-S3 固件，WASM 内模拟 CPU、ROM、Flash、PSRAM、GPIO、UART 和定时器；屏幕、按键、IMU、触摸、电池、RTC、音频由固件 HAL 垫片和浏览器模型共同实现。
  2. **现有移植版已具备实时预览和自动测试基础。** UserDemo 首帧约 `0.565 s`，headless Chromium 可注入 A+B、触摸、IMU、电池和音频；交互期间 6 秒产生 95 个新帧，页面无错误。
  3. **官方 UIFlow2 StopWatch v2.5.3 不能直接运行。** 未修改 bin 在 WASM 和原生 S3 仿真器里都在 I2C/板级初始化阶段失败；浏览器 30 秒内 `frames=0`，画面全黑。
  4. **UIFlow2 源码构建已经可以进入 MicroPython。** 本地源码构建输出 UIFlow2 v2.5.3 banner 和 `WiFi initialized`；UART0 raw REPL 可以执行代码，`lvgl` 与 `m5ui` 均可导入。
  5. **显示仍未闭环。** 因为仿真器没有 M5PM1、M5IOE1、CST820、BMI270、RX8130 等 I2C 器件，M5GFX 的 StopWatch 自动识别失败，`M5.getDisplay(0)` 返回 `0×0`。
  6. **协议级烧录可行，但不是当前浏览器 API。** 原生 `esp-emu 0.49.0` 已验证可由 `esptool 5.6.0` 通过 socket 写入并校验 16,773,120 字节完整镜像；公开 WASM API 没有下载模式、写 Flash 或总线回调。
  7. **UIFlow2 全链路需要适配层，不是重写 UIFlow2。** 官方 IDE 使用标准 Web Serial、esptool 和 raw REPL；实现虚拟 SerialPort/设备控制器，再把 UIFlow2 固件做成仿真专用构建，即可完成闭环。

## 现有模拟器实现方式

### 运行架构

```text
浏览器页面 / Web Worker
  ├─ Canvas 预览、按键、触摸、IMU、电池、RTC、麦克风、WebAudio
  ├─ 外设命令：GPIO 输入、UART0 "@..." 文本行
  ├─ 共享 RAM：RGB565 framebuffer、PCM ring、vibration/brightness
  └─ Espressif esp-emulator 0.49.0 WASM
       ├─ ESP32-S3 CPU / ROM / Flash / PSRAM / GPIO / UART / timers
       └─ 未修改的 ESP-IDF 固件
```

### 为什么需要固件侧垫片

WASM API 只提供：

- `load_firmware`
- `run_batch`
- `read_memory`（每次最多 4 KB）
- `gpio_set_input` / `gpio_state`
- `uart_input`
- `restart`
- Wi-Fi 收发和寄存器/周期读取

它没有 SPI/QSPI、I2C、I2S 总线回调，也不能在 JS 侧直接挂 CO5300、CST820、BMI270、M5PM1 等模型。因此项目采用：

- M5GFX/LVGL 输出写入共享 PSRAM framebuffer；
- worker 定期读帧；
- A/B 键使用真实 GPIO1/GPIO2；
- 其他传感器通过 UART0 协议注入；
- 音频使用共享 PCM 环形缓冲与 WebAudio。

这是一个合理的“固件可测试性改造”，但代价是：**目标固件必须重新编译并接入 m5emu，不能把任意官方 bin 当作可直接显示的固件。**

## 现有模拟范围

| 对象 | 状态 | 说明 |
| --- | --- | --- |
| ESP32-S3 CPU/ROM/Flash/PSRAM | 已验证 | 真实 ROM、二级 bootloader、app_main |
| GPIO 按键 | 已验证 | A=GPIO2，B=GPIO1 |
| 466×466 RGB565 画面 | 已验证 | 共享 framebuffer + canvas |
| 触摸 | 部分 | 坐标经 UART 注入，无 I2C 寄存器/中断 |
| IMU | 部分 | 加速度/陀螺数值注入，无 FIFO/中断 |
| 电池/充电 | 部分 | 数值注入，无电源树 |
| RTC | 部分 | 宿主 epoch 注入，无掉电保持/闹钟 |
| 麦克风/喇叭 | 部分 | 8 kHz 麦克风、16 kHz 扬声器模型 |
| 振动/功放 | 部分 | 共享状态和页面效果 |
| QSPI CO5300 面板命令 | 未模拟 | 只读固件 framebuffer |
| I2C 外设总线 | 未模拟 | 只有上游内置 EEPROM 从机 |
| I2S/ES8311 | 未模拟 | 改走共享 PCM/UART |
| Wi-Fi | 部分 | WASM 软 AP；浏览器外网需额外代理 |
| BLE | 当前页面未接 | 原生 esp-emu 有 BLE 能力 |
| 深睡/关机/电源轨 | 未模拟 | 不能做电源验收 |

## UIFlow2 全链路拆解

| 环节 | 当前结论 | 证据边界 |
| --- | --- | --- |
| 下载官方 merged Flash | 可行 | M5Burner 公开 v2.5.3，16,773,120 B |
| 写仿真 Flash | 原生可行 | 原生 S3 + esptool 完整写入/校验 |
| 写仿真 Flash | WASM 需旁路 | 当前 WASM 无写 Flash/下载模式 API |
| 未修改官方 bin 启动 | 失败 | I2C/板级初始化失败，显示黑屏 |
| UIFlow2 源码构建启动 | 部分通过 | banner + WiFi initialized |
| UART0 raw REPL | 已通过 | 可执行 MicroPython，导入 lvgl/m5ui |
| 用户代码写入 `/flash/main.py` | 协议已具备 | UIFlow2 Web IDE 使用 raw REPL 写文件 |
| UI framebuffer 预览 | 条件可行 | M5GFX 已有 PSRAM framebuffer，需仿真构建发布地址 |
| 触摸/IMU/PMIC 级联 | 条件可行 | 需复用/扩展 m5emu HAL 垫片 |
| 官方 IDE 一键烧录 | 未实现 | 需虚拟 Web Serial 或本地设备控制器 |
| 真机等价性 | 未验证 | 仿真不能替代屏幕、电源、时序验收 |

### 1. 固件烧录

原生 `esp-emu` 已支持：

- `--strap-mode 0x02`
- `--uart-tcp`
- `esptool` socket transport
- 16 MB S3 Flash
- stub flasher
- `write-flash`、`verify-flash`

本次实测：

- 检测 Flash：16 MB
- 写入：16,773,120 B
- 写入耗时：约 13.2 s
- 写入后哈希校验：通过
- 独立 `verify-flash`：digest matched

WASM 侧没有同等接口，因此有两条实现路线：

- **高保真路线**：本地原生 emu 负责下载模式和 UART，WASM/浏览器只负责画面和交互。
- **纯浏览器路线**：截获固件 blob 后直接调用 `load_firmware`，跳过 esptool 协议；用户结果等价，但协议不等价。

### 2. UIFlow2 代码下载

官方 Web IDE 的主路径已经确认：

1. 打开 Web Serial 端口；
2. esptool 烧录/识别；
3. raw REPL 写入 `/flash/main.py`；
4. 设置 `boot_option=2`；
5. 软复位并运行。

本地 UIFlow2 源码构建在仿真器中可通过 UART0 raw REPL 执行 MicroPython，说明第 3～5 步的固件侧机制本身可用。缺的是浏览器与 UART0 之间的虚拟 SerialPort 适配。

### 3. UI 实时预览

StopWatch 版 M5GFX 已经使用完整 PSRAM framebuffer：

- `Panel_AMOLED_Framebuffer` 持有整屏 RGB565；
- `display()` 将 framebuffer 推给 CO5300。

因此在仿真构建中可以：

- 在 `display()` 或 panel 的 `endWrite()` 更新一个 frame sequence；
- 把 framebuffer 地址发布到 m5emu 共享结构；
- worker 按帧号读取内存并绘制到 canvas。

不需要模拟 QSPI 命令流。相比之下，触摸/PMIC/IMU 仍需补件。

### 4. 自动测试接口

现有页面已有非正式测试钩子：

- `window.__frames`
- `window.__key`
- `window.__tone`
- `window.__audioSamples`
- `window.__fwSha`

它们能支撑现有 Playwright 测试，但不适合作为长期 API。建议抽象为：

```js
window.m5emu = {
  loadFirmware(buffer),
  reset(),
  press(button, durationMs),
  touch(x, y, down),
  setImu(ax, ay, az, gx, gy, gz),
  setBattery(percent, millivolts, charging, vbus),
  setRtc(epochSeconds),
  execPython(code),
  getFrame(),
  waitForFrame(sequence, timeoutMs),
  screenshot(),
  getLog(),
  getUart(),
  injectAudio(samples, rate)
};
```

再提供 Playwright fixture，就能做：

- 启动时间/首帧时间；
- 页面截图与像素基线；
- 控件点击/触摸命中；
- 动画帧率和卡顿；
- 传感器到 UI 的响应；
- 麦克风频谱与音频峰值；
- 异常/重启/日志断言。

## 推荐的实现路线

### 阶段 A：先把现有 UserDemo 变成稳定测试内核

- 正式化 `window.m5emu` API；
- 增加帧序号、截图和等待条件；
- 固定测试固件版本和 SHA256；
- 用 Playwright 做启动、交互、音频和视觉回归。

风险最低，现有能力已经足够，约 1～2 天可完成工程化。

### 阶段 B：构建 UIFlow2 `M5EMU_PORT`

需要用户明确授权修改 UIFlow2 源码或建立独立分支。建议只加条件编译，不改变真机默认构建：

- `M5GFX`：StopWatch 仿真面板或 framebuffer hook；
- `M5PM1`：电量/充电状态注入；
- `M5IOE1`：屏幕复位、功放、马达；
- `CST820`：触摸坐标注入；
- `BMI270`：IMU 注入；
- `RX8130`：RTC 注入；
- `ES8311/I2S`：共享 PCM/UART；
- `MICROPY_HW_ENABLE_UART_REPL=1`。

目标是让真机构建保持原样，仿真构建通过 `M5EMU_PORT` 打开。完成后可先在原生 emu 验证，再接入 WASM 预览。

### 阶段 C：Web Serial 适配

两种选择：

1. **推荐：本地设备控制器 + 虚拟 SerialPort**
   - 原生 emu 提供 esptool/raw REPL；
   - 浏览器扩展或本地包装页面提供 Web Serial 兼容端口；
   - 官方 UIFlow2 IDE 可保持原有烧录/运行逻辑；
   - 协议保真度最高，但工程复杂度最高。

2. **纯浏览器：直接加载 + raw REPL 旁路**
   - 固件 blob 直接 `load_firmware`；
   - 用户代码仍通过 UART raw REPL；
   - 不需要模拟下载模式；
   - 体验最快，但不能声称与 esptool 协议等价。

### 阶段 D：真机对照与验收

仿真只能覆盖 UI、业务逻辑、协议和交互；仍必须真机覆盖：

- AMOLED 色彩/亮度/刷新/撕裂；
- 触摸、IMU、PMIC、RTC 的电气和时序；
- 音频编解码与声学；
- 电源轨、充电、深睡、关机；
- Wi-Fi/BLE 射频、功耗和温度；
- 烧录、掉电恢复和产线流程。

### 工程估算

以下是单人或小团队基于现有代码的粗略工作量，不含 UIFlow2 上游评审和产品级稳定性：

- 阶段 A：1～2 天；
- 阶段 B：3～5 天，取决于 I2C/音频/触摸模型复用程度；
- 阶段 C：2～4 天；高保真虚拟 SerialPort 比直接 `load_firmware` 旁路多一倍左右；
- 最短可用 MVP：先完成阶段 A + B + 纯浏览器旁路，可做 UIFlow2 UI 预览和自动测试，但暂不宣称官方 IDE 的 esptool 全链路等价。


## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PARTIAL` | 现有 UserDemo 和本地 UIFlow2 固件可运行；未构建仿真专用 UIFlow2 |
| flash | `PASS` | 原生 S3 完整 16 MB 写入、哈希和独立校验通过 |
| transport | `PASS` | UART0 raw REPL；GPIO/触摸/传感器注入；Web IDE 使用 Web Serial |
| device_response | `PARTIAL` | MicroPython 返回 OK、banner、导入成功；M5 显示为 0×0 |
| data_behavior | `PARTIAL` | 帧号/音频/交互有可观测变化；UIFlow2 UI 未产生帧 |
| visual_or_physical | `PARTIAL` | UserDemo 有真实画面；UIFlow2 无画面；未做真机本次复验 |
| review | `PASS` | 已核对 WASM API、m5emu、M5GFX、UIFlow2 启动与 Web IDE 传输 |

## 验证边界

- 官方 UIFlow2 bin 的失败结论只适用于本次下载的 v2.5.3 artifact 和当前仿真版本。
- 本地 UIFlow2 构建的 `0×0` 显示状态说明板级 HAL 尚未接入，不代表 UIFlow2 Python/UI API 本身不可用。
- 16 MB 烧录验证使用原生 emu，不等同于浏览器 WASM 已验证。
- UIFlow2 Web IDE 的代码结论来自公开 bundle 的静态检查；未实际完成虚拟端口端到端测试。
- 未验证屏幕颜色、亮度、字体渲染、触摸采样率、IMU 精度、音频延迟和电源行为。
- 未修改 UIFlow2 源码，不能把“需要改源码”隐藏成“现成支持”。

## 风险与回滚

- 不可逆操作：无。调查期间只读取项目、运行本地模拟器、下载公开固件和执行本地测试。
- 修改风险：若后续做 `M5EMU_PORT`，应使用独立分支和条件编译，默认真机构建保持不变。
- 产品风险：不能把仿真通过直接写成真机或产品验收通过。
- 回滚方式：放弃仿真构建即可；真机固件、发布 bin 和 UIFlow2 主线均不受影响。
- 发布边界：本记录为内部调研，不包含内网端点、设备标识或凭据；官方 UIFlow2 全链路仍为 `NOT RUN`。
