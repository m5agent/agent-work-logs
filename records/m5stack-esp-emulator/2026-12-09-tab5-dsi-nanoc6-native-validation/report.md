# Tab5 DSI RX 与 NanoC6 802.15.4 合并版原生验证

平台基线为 739d85c02f89dbee3ccd302e69eeb4e394b45709，esp32sim 为 99908ab011ba83f4f18d78b95440dd5b31397437。通过 Device Service 上传 artifact、登记 merged 固件、建立原生会话并读取串口与画面。会话证据绑定 firmware、flash、ROM 与 runtime 哈希。先下载证据 ZIP，再停止会话。附件保留摘要与 SHA-256。

| 板卡 | 虚拟设备观察 | 结果 |
| --- | --- | --- |
| Tab5 | 原版 UIFlow2 v2.5.5，720×1280 主屏，OCR 识别版本与菜单。 | PASS |
| NanoC6 | 原版 Zigbee HA On/Off light v1.0，ROM 冷启动与 Zigbee 栈初始化。 | PASS |
| CoreS3 | 原版 UIFlow2 v2.5.3，320×240 彩色帧。 | PASS |
| Core P4X | Arduino Wire 探针读到 X=1234、Y=-2345、按键按下。 | PASS |

## 复现

检出平台提交，用固定的 ROM 与 Tab5 ESP-Hosted C6 材料运行 bootstrap-esp32sim-runtime.py，开启 classic、C6、C61 与 Core P4X 构建。用 cargo build --locked --release 构建两种原生二进制，按 Device Service API 在隔离实例上运行合并镜像并显式选择 esp32sim。[构建脚本](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/scripts/bootstrap-esp32sim-runtime.py) · [Device Service API](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/docs/device-service-api.md)

- Tab5 检查帧中的 UIFlow2 版本和主屏菜单。[原始 BIN 来源](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/docs/evidence/2026-12-09-tab5-dsi-rx/summary.json)
- NanoC6 使用用例说明中的原版 light BIN，观察 ROM 启动和 Zigbee 栈初始化。[Zigbee 用例](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/tests/firmware/nanoc6_zigbee/README.md)
- CoreS3 使用参考固件配置中的 UIFlow2 v2.5.3，检查原生帧尺寸与颜色。[固件配置](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/platform/web/qemu-browser-profiles.json)
- Core P4X 编译 Arduino 3.3.10-a 探针，创建含 Joystick2 外设、初始轴值与按键输入的会话，核对串口读值。[Port A 用例](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/tests/firmware/corep4x/README.md)

## 产物

| 内容 | SHA-256 |
| --- | --- |
| esp32sim | 6c7d8eed2d4c15a77da792d0ea25610c6501f853c7c169f580fe6df1a8324405 |
| esp32sim-p4 | 99e3a29eb5a7d6f5d975c6574e76c7da3a381c66f542bd4a22d9e036ac6df97a |
| 静态导出清单 | 35920b123cff34055ef5498ecef62a4db66c6d6753695b4cab39cb011083193f |

静态站使用主线导出器与已锁定的 WASM 资源。相比 Pages 的 pages-20261207-80ddf627，NanoC6 设备清单与两份 Unit 目录有变化。浏览器板卡绑定及 WASM 哈希一致，目录更新可随下一次常规发布带上。

## 验证边界

浏览器来宾未复跑，因为浏览器绑定与 WASM 产物相同。实物、射频及 NanoC6 加网和离网均未执行。Pages 发布超出本轮范围。未修改项目源码与固件，无补丁附件。
