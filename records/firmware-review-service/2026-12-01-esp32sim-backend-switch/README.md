# 审查服务切到 esp32sim 后端：WDT 崩溃簇消失

- 日期：`2026-12-01`
- 结果：`PASS`（Geoputer/Harmonica 原 QEMU 崩溃在 esp32sim 上不再出现；交互/无首帧仍待应用/模型解决）
- 工作类型：`code_change`
- 问题来源：用户指出“模拟器不是更换 esp32sim 后端了吗，你还是用的 qemu 后端？”
- 源码版本：`firmware-review-service @ 65b2c60`
- 环境：macOS arm64；常驻审查服务；Device Service 同时提供 `qemu` 与 `esp32sim`；
  saved-snapshot 复审 `submit=false`；无真机

## 结论

用户指出的是事实：设备目录里 Cardputer、Cardputer-ADV、StackChan 等已经提供
`runtimes.esp32sim.backend_ready=true`，并且模拟器文档写明这些板默认 `esp32sim`；
但审查服务仍在 `execution_plan` 中显式请求 `qemu` / `qemu-wifi`。

更具体地说，审查服务的 session payload 只在
`runtime in {qemu-unified, qemu-wifi}` 时把 `runtime` 和 `network` 传给 Device Service；
即使计划里写了 `esp32sim`，实际请求也会丢掉 runtime/network，导致 esp32sim 会话
`network=DISABLED`，而 QEMU 路径继续崩溃。

修正后：

- `review_sta.runtimes` 同时有 `esp32sim`/`qemu-wifi` 时优先 `esp32sim`；
- 普通 whole-device 会话在 `esp32sim.backend_ready` 时使用 `esp32sim`；
- session payload 会把 `runtime=esp32sim` 和 `network` 真正传给 Device Service；
- 如果 esp32sim 会话创建被拒，回退到 `qemu`/`qemu-wifi`。

## 验证

同一批 BIN 复跑：

| 任务 | 固件 | 原 QEMU 结果 | esp32sim 结果 |
| --- | --- | --- | --- |
| `job-2e46c6393097` | Geoputer | `qemu-wifi/review-sta`，0.0 s Interrupt WDT | 正常启动/观察，`E_INTERACTION_CLAIM_PARTIAL`，无 WDT |
| `job-b3fc932d236b` | Harmonica Coach (StackChan) | `qemu`，41.2 s Interrupt WDT | 正常启动/观察，`E_NO_FRAME`，无 WDT |

Geoputer 的 review-sta 网络结果为 `NOT_USED`（应用未发起 Wi-Fi），但运行时已正确显示
`esp32sim`，不再出现 0 s WDT。

## 代码改动

- `service/review_sta_network.py`
  - `RUNTIMES = ("esp32sim", "qemu-wifi")`；
  - `preferred_runtime()`：设备 `runtimes.esp32sim` ready 且 service_features 含
    `review-sta` 时选 esp32sim。
- `service/app.py`
  - 新增 `ESP32SIM_RUNTIME`、`preferred_device_runtime()`；
  - 普通离线会话优先 esp32sim；
  - review-sta 计划优先 esp32sim；
  - session payload 对 esp32sim 也传递 `runtime`/`network`；
  - session 创建失败时回退 qemu/qemu-wifi；
  - 运行证据路径把 esp32sim 视为 whole-device/同 guest runtime。
- 测试：`python3 -m unittest discover -s tests -v`，**373 项通过**。

## 关联

- 模拟器 issue #343 已评论 esp32sim 复跑结果：
  <https://github.com/m5agent/m5stack-esp-emulator/issues/343#issuecomment-7302597205>
- 之前的过程诊断：
  `records/firmware-review-service/2026-12-01-latest-batch-triage/`

## 文件

- `report.md`：完整根因、代码位置、复跑证据与剩余项
- `run.json`：结构化记录
- `evidence/esp32sim-switch-summary.json`：脱敏后的复跑摘要

## 未覆盖项

- 其余 WDT 崩溃任务（META RADAR ×3、空中飞鼠、Adversary）尚未逐条在 esp32sim 复跑；
- Harmonica 的 `E_NO_FRAME`、Geoputer 的交互失败仍需应用/模型排查；
- Tab5、StickC Plus2 app-only、Unit C6L/TimerCam、核心网络 setup 仍未改；
- 物理设备复跑：`NOT RUN`。
