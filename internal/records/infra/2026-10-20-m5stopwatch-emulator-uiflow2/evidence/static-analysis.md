# 静态实现分析摘要

## M5StopWatch-Emulator

- `web/emu-worker.js`
  - Worker 创建 `WasmEmulator('esp32s3')`，加载默认 ROM，并以 `load_firmware()` 将完整 merged flash 镜像放入仿真 Flash。
  - 运行循环使用 `run_batch()`；串口输出通过 worker 消息回传。
  - 每 50 ms 检查共享结构；帧号变化后通过 `read_memory()` 每块最多 4 KB 读出 framebuffer。
  - 输入通道包括 `gpio_set_input()`、`uart_input()`、`restart()`。
- `web/app.js`
  - Canvas 固定按 466×466 RGB565 解码。
  - 键盘/屏幕输入转换成 GPIO 或 UART `@...` 命令。
  - 已有 `window.__frames`、`window.__key`、`window.__tone`、`window.__audioSamples`、`window.__fwSha` 等测试钩子，但没有正式稳定 API。
- `web/pkg/esp_emu.js`
  - WASM API 包含 `load_firmware`、`run_batch`、`read_memory`、`gpio_set_input`、`gpio_state`、`uart_input`、`restart`、Wi-Fi 注入/抽取等。
  - 不包含 `write_memory`、SPI/QSPI/I2C/I2S 总线回调、USB 下载模式或 esptool 协议入口。
- `firmware-src/userdemo-port/components/m5emu`
  - 固件侧共享结构发布 framebuffer、帧号、PCM 环形缓冲、振动、功放和亮度。
  - 屏幕采用 466×466 RGB565 `M5Canvas`，通过替换 panel 把 M5GFX/LVGL 输出直接落到共享缓冲。
  - IMU、触摸、电池、RTC、电源键、麦克风通过 UART0 文本命令注入。
  - A/B 键走真实 GPIO1/GPIO2。
  - 该方案要求固件源码编译，不能把未修改官方 bin 直接变成可显示状态。

## UIFlow2 固件

- `m5stack/components/M5Unified/M5GFX/src/M5GFX.cpp`
  - StopWatch 自动识别要求 I2C 上存在 RX8130、BMI270、CST820、M5PM1 和 M5IOE1。
  - 只有检测成功后才会建立 Panel_StopWatch 和触摸对象；缺失器件时显示对象为 0×0。
- `m5stack/components/M5Unified/M5GFX/src/lgfx/v1/panel/Panel_AMOLED.cpp`
  - StopWatch 已使用 PSRAM 中的完整 framebuffer。
  - `Panel_AMOLED_Framebuffer::display()` 把 framebuffer 按行通过 QSPI 发给 CO5300。
  - 因此在仿真构建中发布该 framebuffer 地址/帧号即可预览，不必模拟 QSPI 命令流。
- `m5stack/libs/m5ui/port.py`
  - LVGL 通过 `M5.Lcd.lvgl_flush` 刷新到 M5GFX。
- `m5stack/boards/M5STACK_StopWatch/mpconfigboard.h`
  - 当前源码分支的 UART REPL 已启用；官方 v2.5.3 发布配置曾为关闭状态。
- 本地源码构建在仿真器上的行为
  - 能输出 UIFlow2 v2.5.3 banner、`WiFi initialized`。
  - UART0 raw REPL 可用，`import lvgl` / `import m5ui` 成功。
  - `M5.getDisplay(0)` 返回 `0×0`，说明板级显示检测仍未闭环。

## UIFlow2 Web IDE 传输层

公开站点当前 bundle 使用标准 Web Serial 和 esptool：

- `navigator.serial.requestPort()`
- esptool transport / ESP loader
- raw REPL 文件写入与执行
- `downloadCode("/flash/main.py", code)`
- `nvs.set_u8("boot_option", 2)`
- soft reboot

因此协议本身不是私有云端烧录；可以通过虚拟 SerialPort 或本地设备控制器接入模拟器。
