# 多主控 M5Stack 模拟设备平台报告

## 背景

- 来源：用户要求创建一组可按芯片架构分类、可迁移部署的 M5Stack 模拟主控，并具备类似 StopWatch 模拟器的物理外壳与显示界面。
- 目标：
  1. 覆盖 14 个唯一型号；
  2. 为未来设备中心提供稳定设备档案和自动化接口；
  3. 优先服务 UIFlow2 固件启动、串口、UI 预览和问题复现；
  4. 明确当前无法通过 esp-emulator 支持的架构；
  5. 支持按设备或全量导出。

## 结论

平台已建立，状态 `PARTIAL`。

- StopWatch 是唯一 `reference-ready` 设备；
- 11 个 ESP32-S3/C6/P4 设备达到 `boot-capable`；
- Core2、CardputerZero 标记 `backend-required`；
- 所有设备均有独立 `device.json`、`firmware.json`、README、入口和统一物理外壳；
- 设备中心可通过 `/api/devices` 获取目录；
- 页面统一暴露 `window.m5emu` 自动化接口；
- 支持导出单设备或全量 ZIP。

## 设备矩阵

| 分组 | 型号 | UIFlow2 | 状态 | 备注 |
| --- | --- | --- | --- | --- |
| ESP32-S3 | StickS3 | 支持 | boot-capable | 135×240 |
| ESP32-S3 | CoreS3 | 支持 / m5ui | boot-capable | 320×240 触摸 |
| ESP32-S3 | StopWatch | 支持 / m5ui | reference-ready | 466×466 圆屏，UserDemo 参考运行时 |
| ESP32-S3 | Cardputer-ADV | 支持 | boot-capable | 56 键 |
| ESP32-S3 | PaperMono | 支持 | boot-capable | 480×800 单色 EPD |
| ESP32-S3 | PaperColor | 支持 | boot-capable | 400×600 彩色 EPD |
| ESP32-S3 | StackChan | 支持 / m5ui | boot-capable | 屏幕、舵机、音频 |
| ESP32-S3 | AtomS3R | 支持 | boot-capable | 128×128 |
| ESP32-S3 | StamPLC | 支持 | boot-capable | 工业控制、135×240 |
| ESP32-C6 | NanoC6 | 支持 | boot-capable | 无屏，ROM/bootloader 日志已观察到 |
| ESP32-C6 | Arduino Nesso N1 | 支持 | boot-capable | 135×240 触摸、LoRa |
| ESP32-P4 | Tab5 | 支持 / m5ui | boot-capable | 公开 v2.5.3 bootloader panic |
| ESP32 LX6 | Core2 | 支持 / m5ui | backend-required | 当前模拟器无经典 ESP32 |
| Linux ARM64 | CardputerZero | 不支持 | backend-required | BCM2837 Linux |

## 平台结构

```text
devices/
  catalog.source.json
  catalog.json
  <chip-family>/<device>/
    device.json
    firmware.json
    README.md
    index.html
    web/                 # 仅 StopWatch 参考运行时
platform/
  runtime/wasm/          # esp-emu 0.49.0 WASM
  web/                   # 设备目录、通用设备页、外壳、worker
  tools/                 # HTTP、固件下载、目录生成、ZIP 导出
  schema/
  tests/
docs/
```

`catalog.source.json` 是设备档案权威源，`generate_catalog.py` 生成目录和每个设备文件。

## 显示设计

`device-shell.js` 按 `shell.preset` 渲染：

- 圆屏手表；
- 棒状 Stick；
- Core 面板；
- Cardputer 键盘机；
- 电子纸；
- 平板；
- Atom 方块；
- StackChan 机器人；
- StamPLC 工业控制器；
- NanoC6 无屏控制台。

设备页仍以真实固件 framebuffer 为最终目标；无 `m5emu-shared-v1` 适配时明确显示“板级显示适配待接入”，不以静态假画面冒充固件输出。

## UIFlow2 固件

已从公开 M5Burner API获取 v2.5.3 的 firmware ID 和 CDN 地址。下载工具：

```bash
python3 platform/tools/fetch_firmware.py --list
python3 platform/tools/fetch_firmware.py nanoc6
python3 platform/tools/fetch_firmware.py --all
```

浏览器页面也支持直接获取 UIFlow2；实测 NanoC6 可直接下载并装载。

## 设备中心

```http
GET /api/devices
GET /api/devices/<chip-group>/<device>
GET /health
```

设备页发送 `m5emu:ready` / `m5emu:state`，并暴露：

```js
window.m5emu.loadFirmware
window.m5emu.press
window.m5emu.touch
window.m5emu.setImu
window.m5emu.setBattery
window.m5emu.setRtc
window.m5emu.execPython
window.m5emu.getFrame
window.m5emu.getLog
window.m5emu.getState
```

## 执行与证据

```bash
python3 platform/tests/test_catalog.py
node platform/tests/test_ui.mjs
python3 platform/tools/export_bundle.py --all
```

结果：

- 设备目录测试：5/5 PASS；
- 14 个设备页面：全部加载，`pageerror=0`；
- StopWatch：真实固件 SHA 确认、显示帧和自动化接口可用；
- NanoC6：官方 UIFlow2 镜像进入 C6 ROM/bootloader；
- Tab5：官方 UIFlow2 镜像在 P4 bootloader 触发 `Load access fault`；
- 全量 ZIP：结构校验通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Python/JS 静态检查、目录生成、ZIP 导出 |
| flash | PARTIAL | 提供 merged bin 装载；本轮未逐个执行原生 esptool |
| transport | PASS | UART 页面、固件装载、自动测试接口 |
| device_response | PARTIAL | StopWatch/C6/P4 有实测；其余型号未逐个启动 |
| data_behavior | PARTIAL | StopWatch 画面和输入有证据；其余板级显示未完成 |
| visual_or_physical | PARTIAL | 外壳 UI 全部渲染；真实固件画面仅 StopWatch |
| review | PASS | 官方 M5Stack 资料、UIFlow2 源配置和固件清单已核对 |

## 未覆盖项

- 11 个 boot-capable 设备的板级 framebuffer hook 和 I2C/音频/PMIC 垫片。
- Core2 的 LX6 后端与 CardputerZero 的 Linux ARM64 后端。
- Tab5 UIFlow2 bootloader panic 根因。
- 各设备 UIFlow2 应用层启动和 UI 一致性。
- 真机重新对照、声音、电源、射频和总线时序。

## 风险与回滚

- 本轮没有修改 UIFlow2 主线或真机固件。
- 设备平台代码位于本地新项目提交 `5a7c300`，可通过 revert 回滚。
- 固件缓存目录被忽略，不会提交。
- 边界状态已写入设备档案，设备中心调度时应以 `runtime.status` 和 `runtime.validation` 为准。
