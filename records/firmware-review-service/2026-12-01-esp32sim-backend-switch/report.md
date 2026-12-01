# 完整报告：审查服务切到 esp32sim 后端

## 1. 用户指出的问题

“模拟器不是更换 esp32sim 后端了吗，你还是用的 qemu 后端？”

核实结果是**确实用错了**：

- Device Service 设备目录中，Cardputer、Cardputer-ADV、StackChan、PaperS3、StickS3、
  StopWatch 等都提供 `runtimes.esp32sim.backend_ready=true`；
- 模拟器文档写明这些板默认 `runtime=esp32sim`，显式 `runtime=qemu` 才走 legacy QEMU；
- 审查服务 `execution_plan` 仍显式返回 `qemu` / `qemu-wifi`；
- 更严重的是 session payload 只在 `qemu-unified`/`qemu-wifi` 时传递
  `runtime` 和 `network`，所以即使计划写了 `esp32sim`，实际 Device Service 会话也会
  丢掉 runtime/network，sp32sim 会话报告 `network=DISABLED`，同时 QEMU 路径继续 WDT。

这解释了为什么 11-30 的 Cardputer ADV 应用会在 0.0 s
`Interrupt wdt timeout`：它们走的是 legacy QEMU，而不是已经默认启用的 esp32sim。

## 2. 代码改动

### review-sta

`service/review_sta_network.py`：

```python
RUNTIMES = ("esp32sim", "qemu-wifi")

def preferred_runtime(capability, device):
    runtimes = capability.get("runtimes") or [capability.get("runtime")]
    native = ((device.get("runtimes") or {}).get("esp32sim") or {})
    if ("esp32sim" in runtimes
            and native.get("backend_ready") is True
            and "review-sta" in (native.get("service_features") or [])):
        return "esp32sim"
    return "qemu-wifi"
```

`execution_plan()` 的 review-sta 分支使用该 runtime，并把它写入
`review_sta.runtime`。

### 普通 whole-device 会话

`service/app.py`：

- 新增 `ESP32SIM_RUNTIME = "esp32sim"`；
- 新增 `preferred_device_runtime(device)`：设备 esp32sim ready 且有
  `flash-snapshot`/`state-snapshot` 时返回 esp32sim，否则 qemu；
- offline 返回使用 `board_runtime`；
- `session_payload` 对 esp32sim 也传递 `runtime`/`network`；
- 运行证据路径把 esp32sim 视为 whole-device/同 guest runtime；
- esp32sim session 创建失败时回退 `qemu`/`qemu-wifi`。

### 验证

```text
python3 -m unittest discover -s tests -v
Ran 373 tests
OK
```

## 3. 复跑证据

### Geoputer

- 原：`qemu-wifi/review-sta`，0.0 s `Interrupt wdt timeout on CPU0`，174 B 黑帧；
- 新：`esp32sim/review-sta`，正常启动/观察，无 WDT；
- 最终 `E_INTERACTION_CLAIM_PARTIAL`（A/B 输入未改变画面），网络 `NOT_USED`。

### Harmonica Coach（StackChan）

- 原：`qemu`，41.2 s `Interrupt wdt timeout on CPU1`；
- 新：`esp32sim`，正常启动/观察，无 WDT；
- 最终 `E_NO_FRAME`（应用未产出可证明就绪的非黑帧），属于另一个显示/模型问题。

这说明这批 WDT 至少是 **QEMU legacy runtime 路径**的问题；esp32sim 不再触发。

## 4. 关联

- 模拟器 issue #343 已评论复跑结论：
  <https://github.com/m5agent/m5stack-esp-emulator/issues/343#issuecomment-7302597205>
- 审查服务提交：`65b2c60`
- 之前复盘：`records/firmware-review-service/2026-12-01-latest-batch-triage/`

## 5. 剩余项

- 其余 WDT 任务（META RADAR ×3、空中飞鼠、Adversary）尚未逐条在 esp32sim 复跑；
- Harmonica 的 `E_NO_FRAME`、Geoputer 的交互失败需要应用/模型排查；
- Tab5 无 ELF 取帧、StickC Plus2 app-only、Unit C6L/TimerCam、核心网络 setup 尚未改；
- 物理设备复跑：`NOT RUN`。
