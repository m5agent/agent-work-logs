# 合并版本原生 WDT、NanoC6 BLE 与 CoreS3 浏览器复测

平台源码 `4fb930cf9614e41cf50d5263f2f01099e595c0a9`，esp32sim `6647ee1b0f923af638447b461299b08086451a7a`。原生版本使用平台锁定的 Device Service 补丁和 43 项功能。浏览器使用相同的 fork 提交，WASM 由 Rust 1.99.1 构建，部署候选静态导出单独验证。两条运行路径均为 virtual-device validation。

| 检查 | 来宾结果 |
| --- | --- |
| NanoC6 BLE | `server: connect status=0` → `server: characteristic read` → `server: disconnected reason=531` → `server: advertising`。ATT 返回 `Hello World says Neil`。主动扫描在信道 37/38/39 上观察到 150 µs T_IFS。 |
| Core2 MWDT1 | `MWDT1_APP_PROBE_OBS pro=1 app=11 app_boots=1 boot_core=1`，整机复位 0 次。 |
| CoreS3 reset matrix | 14 次复位，15 次 ROM 和 bootloader 入口。包含两次 task WDT 和两次 interrupt WDT，RTC STORE7 行为符合用例。 |
| 原生回归 | Core2 与 CoreS3 返回 320×240 画面，Tab5 的 UIFlow2 v2.5.5 启动器返回 720×1280 画面。NanoC6 原始 Zigbee 固件进入初始化，NanoC6 板型没有屏幕。Core P4X 在断开 Joystick2 时读到 NACK，连接后读到 `x=1234 y=-2345 button=0`。 |
| Chrome WASM | Chrome 158.0.8127.108，`crossOriginIsolated=true`。CoreS3 产生 ROM 串口和 320×240 彩色画面，画面持续更新。Stop 后专用 Worker 从 1 个降到 0。 |

原生会话先采集并验证 ZIP，再用 `purge=0` 停止。设备、板型、固件、ROM、二进制、串口和 ZIP 的 SHA-256 记录在[验证摘要](evidence/runtime-validation-summary.json)中。摘要移除了端点、设备地址、机器路径和会话标识，保留原始记录的 SHA-256。Core P4X 使用同一 Joystick2 源码重新构建，摘要记录了本轮实际镜像。

## 复现

针对合并版本使用固定的 [BLE 用例](https://github.com/m5agent/m5stack-esp-emulator/tree/4fb930cf9614e41cf50d5263f2f01099e595c0a9/tests/firmware/nanoc6_ble_link)、[WDT 用例](https://github.com/m5agent/m5stack-esp-emulator/tree/4fb930cf9614e41cf50d5263f2f01099e595c0a9/tests/firmware/warm_reboot)和 [Core P4X 用例](https://github.com/m5agent/m5stack-esp-emulator/tree/4fb930cf9614e41cf50d5263f2f01099e595c0a9/tests/firmware/corep4x)。以下命令中的路径和服务连接信息由运行者提供。

```sh
CARGO_BUILD_JOBS=4 python3 scripts/bootstrap-esp32sim-runtime.py \
  --source "$ESP32SIM_CHECKOUT" --rom-dir "$ROM_DIR" --tab5-c6-build "$TAB5_C6_BUILD" \
  --with-classic --with-c6 --with-c61 --with-corep4x --output-dir "$NATIVE_RUNTIME"
python3 tests/firmware/nanoc6_ble_link/run_service.py \
  --base-url "$DEVICE_SERVICE_URL" --token-file "$SERVICE_AUTH_FILE" \
  --image "$NANOC6_BLE_IMAGE" --output "$BLE_EVIDENCE" --connect --require-connection
python3 tests/firmware/warm_reboot/run_service.py \
  --service "$DEVICE_SERVICE_URL" --token-file "$SERVICE_AUTH_FILE" \
  --device core2 --probe mwdt1-app --image "$CORE2_WDT_IMAGE" --out "$CORE2_EVIDENCE"
python3 tests/firmware/warm_reboot/run_service.py \
  --service "$DEVICE_SERVICE_URL" --token-file "$SERVICE_AUTH_FILE" \
  --device cores3 --image "$CORES3_WDT_IMAGE" --out "$CORES3_EVIDENCE"
```

浏览器导出使用平台构建工具。在平台源码的临时导出副本中，将构建器、浏览器入口及其两份 vendor 来源记录中的 esp32sim 固定提交更新为 `6647ee1b0f923af638447b461299b08086451a7a`。通过来源记录复核每个 vendor glue 文件与该提交的 SHA-256，沿用 ROM 和浏览器板型检查。以 COOP `same-origin` 和 COEP `require-corp` 提供导出页面，导入同一 CoreS3 Arduino Display 合并镜像，用 Chrome 观察串口、彩色画面和停止后的 CDP Worker 目标。

真机、物理 RF、加密 ATT 和公开 Pages 发布为 NOT RUN。
