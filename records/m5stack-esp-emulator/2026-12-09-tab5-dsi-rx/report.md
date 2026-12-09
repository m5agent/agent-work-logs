# Tab5 DSI 主机读回验证

[#188](https://github.com/m5agent/m5stack-esp-emulator/issues/188) 需要原版来宾从 ESP32-P4 DSI 主机取得面板 ID。
fork 已能把板级回复放进 `GEN_PLD_DATA`。原模型立即替换 RX 队列，即使 BTA
禁用也可以补入数据。此次实现 BTA 与接收 VC、独立的读忙标志和定时完成、
按包保存 RX 数据、LP 接收超时以及可读清的主机错误。板级模型提供
ILI9881C 页 1 ID、ST7123 的 `0xf4` ID 和 DCS 电源模式。

## 复现

1. 检出 [fork 提交](https://github.com/m5agent/esp32sim/commit/9be2851c700679105026f2bae35e87ce482ed449) 和 [平台提交](https://github.com/m5agent/m5stack-esp-emulator/commit/1430acafa5f24ca3b46c70ec40b4f1a3a3bdf9a7)。
   使用平台 `scripts/bootstrap-esp32sim-runtime.py --with-tab5 --rom-dir <rom-dir>`
   构建并核对固定运行时和 ROM。镜像 URL 和 SHA-256 见 [摘要](evidence/summary.json)。
2. 以 `ESP_EMU_DEBUG=dsi` 启动独立 Device Service。将原 BIN 通过
   `POST /api/v1/artifacts` 和 `POST /api/v1/firmware` 注册为 Tab5
   `kind=merged`，用 `runtime=esp32sim` 和 `runtime_variant` 创建会话。
   常规选择为 `gt911-ili9881c`、`st7123`、`auto`。诊断服务进程在
   `serve.main()` 之前执行以下代码，让现有 fork 夹具可选。

   ```python
   from dataclasses import replace
   import device_service_esp32sim as runtime

   runtime.TAB5_PANELS["dsi-only"] = replace(
       runtime.TAB5_PANELS["gt911-ili9881c"], name="m5stack-tab5-dsi-only", touch=False
   )
   ```

3. 在每次冷启动经过约 10 秒虚拟时间后取状态、`/logs`、`/serial` 和
   `/frame.png?max_age_ms=0`。在 v2.5.4 GT911 会话点按原始坐标
   `(83,755)` 后再取帧。采集 `/evidence` 后以 `purge=false` 停止并检查无活跃会话。
4. 运行 `cargo test --release -p esp32p4 --lib dsi_generic_read_bta_fifo_and_lp_rx_timeout`。
   回归覆盖 ST7123 ID 与电源状态、命令 FIFO 满、RX 读空、VC 不匹配超时及恢复。

## 原版结果

| 版本 | 运行时变体 | 来宾初始化的面板 | DSI 读数 | DSI 扫描数 | RGB 色数 | 清理 |
| --- | --- | --- | --- | --- | --- | --- |
| 2.5.4 | dsi-only | ILI9881C | 3 | 564 | 628 | stopped |
| 2.5.4 | gt911-ili9881c | ILI9881C | 0 | 601 | 628 | stopped |
| 2.5.4 | st7123 | ST7123 | 0 | 585 | 628 | stopped |
| 2.5.4 | auto | ST7123 | 0 | 583 | 628 | stopped |
| 2.5.5 | dsi-only | ILI9881C | 3 | 560 | 628 | stopped |
| 2.5.5 | gt911-ili9881c | ILI9881C | 0 | 601 | 628 | stopped |
| 2.5.5 | st7123 | ST7123 | 0 | 583 | 628 | stopped |
| 2.5.5 | auto | ST7123 | 0 | 594 | 628 | stopped |

两个诊断会话都按顺序写入 `GEN_HDR` 的 `0x00000006`、`0x00000106`、
`0x00000206`。读忙期间 RX 为空，数据到达后来宾消费三个字，再观察到 FIFO 为空。
触摸接通时，来宾经 I²C 选择面板。ST7123 初始化长包以及 ILI9881C 分页长包
区分两条路径。原版的这两条常规路径没有面板 ID 回读。

基线在 v2.5.5 断触摸诊断夹具的 5 秒取样时读出了 ID，画面仍为纯白。
第一轮候选采集遇到串口 API 参数错误。上述完整执行重跑了证据采集并在停止前取得 ZIP。

## 边界与回滚

数字时序使用 Tab5 名义字节时钟。发送和接收 FIFO 的物理深度、真实电气 PHY、
真机、Tab5 原版浏览器运行和云端配对为 `NOT RUN`。如需回滚，撤回平台 pin
并重建其上一固定版本。
