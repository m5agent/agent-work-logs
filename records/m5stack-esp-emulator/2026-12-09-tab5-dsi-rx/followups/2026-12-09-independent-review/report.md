# Tab5 DSI RX 独立验收方法

审查对象为 [esp32sim #48](https://github.com/m5agent/esp32sim/pull/48) 与
[平台 #441](https://github.com/m5agent/m5stack-esp-emulator/pull/441)。
P4 主机解析 `GEN_HDR`，在 BTA 启用且回复 VC 匹配时把面板回复放入 RX FIFO。
来宾轮询 `CMD_PKT_STATUS`，通过 `GEN_PLD_DATA` 逐字弹出响应。
接收时限按 Tab5 名义字节时钟计算，物理 FIFO 深度和电气时序未建模。
见 [ESP32-P4 TRM 第 44 章](https://documentation.espressif.com/esp32-p4_technical_reference_manual_en.pdf)
与 [ESP-IDF v5.5.5 MIPI DSI HAL](https://github.com/espressif/esp-idf/blob/v5.5.5/components/hal/mipi_dsi_hal.c)。

## 复现

1. 检出结构化记录中的原始候选或最终平台提交。用平台
   `python3 scripts/bootstrap-esp32sim-runtime.py --source <runtime-git> --rom-dir <pinned-roms> --with-tab5 --output-dir <runtime>`
   构建平台锁指定的 fork 源码。使用 ROM 和 C6 sidecar 的锁内哈希。
2. 设置 `M5_ESP32SIM_RUNTIME_DIR=<runtime>` 和 `ESP_EMU_DEBUG=dsi`，
   用独立状态目录、控制凭据和 agent 端口运行 Device Service。
   在运行 `serve.main()` 前注册 fork 已有的断触摸诊断板型。

   ```python
   from dataclasses import replace
   import device_service_esp32sim as runtime

   runtime.TAB5_PANELS["dsi-only"] = replace(
       runtime.TAB5_PANELS["gt911-ili9881c"],
       name="m5stack-tab5-dsi-only",
       touch=False,
   )
   ```

3. 上传原版 Tab5 UIFlow2 v2.5.5 BIN，使用 `POST /api/v1/artifacts`、
   `POST /api/v1/firmware`（`kind=merged`）和 `POST /api/v1/sessions`
   （`device_id=tab5`、`runtime=esp32sim`、`runtime_variant=dsi-only`）。
4. 在同一会话读 `/serial?channel=console`、`/logs`、`/frame.png?max_age_ms=0`
   和 `/machine/board/panel/controller` 的 `scans`、`reads`。
   检查来宾复位计数和离线主页，下载 `/evidence` 后以 `purge=0` 停止会话。
5. 用以下命令检查只读 `INT_ST1` 的子字写操作。测试先产生接收超时，
   写入 8 位与 16 位后检查主机 IRQ。候选的通用读改写会读清挂起位。
   该回归还检查显式读清和掩码对 IRQ 输出的控制。

   ```sh
   cargo test --release -p esp32p4 --lib dsi_generic_read_bta_fifo_and_lp_rx_timeout
   cargo test --release -p esp32p4 --lib
   cargo fmt --check
   cargo clippy --workspace --all-targets -- -D warnings
   cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
   ESP32SIM_ROM_DIR=<ci-roms> cargo test --release --workspace -- --include-ignored --skip external_
   ```

复测为 virtual-device validation。物理 Tab5、原版固件浏览器运行、D-PHY
电气行为及云端配对为 `NOT RUN`。原作者八组会话的记录保留原始提交身份。
