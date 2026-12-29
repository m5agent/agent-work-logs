# 第二台 Tab5 强制全报表读与最长单次运行核对（2026-12-29）

来源：huntson 在 [m5stack/M5GFX#418](https://github.com/m5stack/M5GFX/issues/418)
2026-12-29T22:27:35Z 评论（issuecomment-8201929743）。同一台第二固件 Tab5（带
`touch_keep`），使用态：相机控制器客户端在线（替身重放真实控制器流量）、背光关、
无手指；先 Wi‑Fi 后 USB Ethernet，每种网络 6 个 65 s 周期。

## 作者给出的新增数据

- **台架专用构建**：绕过 `with_coord` 门控，使每次 `getTouchRaw()` 都做三次传输
  （`0x0010`、`0x0009`、`0x0014`）；并在每个 core 的 FreeRTOS tick 上加 1 ms 分辨率
  采样器，记录每个任务最长单次连续运行。两者均不在任何发布镜像中。
- **全报表读确实发生**：开关关闭时控制调用 0.23 ms（`0x0009 -`）；打开后 12 次窗口
  控制调用（每网络 6 次）为 2.19–2.21 ms，其中 `0x0009` ~229 us、`0x0014` ~1733 us；
  强制读取数每周期增加约 2,700 次。采样器自身开销每 tick 至多 ~30 us、每 65 s 周期
  约 107 ms。
- **Step 1（>20 ms 调用，均包含报表读）**：

  | | Wi‑Fi | USB Ethernet |
  |---|---|---|
  | `loopTask`（core 1） | 0 | 0 |
  | `touch_keep`（core 0） | 0 | 4：28.6、66.4、71.1、75.1 ms |
  | 双轨帧 | 0 | 0 |
  | same-x drops / read failures | 0 / 0 | 0 / 0 |

  四次慢 keep-alive 调用内，`0x0014` 部分 17.4–62.9 ms，对照 `0x0010` 5.0–7.0 ms、
  `0x0009` 4.8–6.0 ms。每次调用期间 `ccu_status` 运行 22.9–67.4 ms（core 0、prio 2，
  与 `touch_keep` 同级）；`loopTask`（core 1）运行 23.1–79.4 ms。四次均未产生双轨帧。
- **Step 2（最长单次连续运行，每网络 6 个周期）**：

  | 任务（core 0, prio） | Wi‑Fi | USB Ethernet |
  |---|---|---|
  | `ccu_stream` (3) | 8 ms | 3 ms |
  | `ccu_ctl` (3) | 7 ms | 4 ms |
  | `plog` (3) | 18 ms | 18 ms |
  | `usbh_cdc` (24) | - | 6 ms |
  | `usb_lib` (5), `_usbh_ecm_task` (5) | - | 均不到 1 ms |
  | `ccu_status` (2) | 158 ms | 191 ms |
  | `zt` (1) | 156 ms | 150 ms |
  | `ipc0` (24) | 47 ms | 58 ms |

  `zt` 与 `ccu_status` 的最长单次运行均未与慢调用重叠。
- **作者未覆盖**：采样器只看到 ≥1 ms 的运行；单单元、背光 0；强制全报表读不是发布路径，
  发布引脚状态下空闲单元在 9,000+ 次读取中从未置位 `with_coord`，只在芯片上有坐标点时
  才读 `0x0014`。

## 代码级核对

1. **上一轮的门控缺口已关闭**：12 次控制调用全部回到 2.19–2.21 ms（`0x0014` ~1733 us），
   且强制读取数每周期增加约 2,700 次，证明本轮每次 `getTouchRaw()` 都实际走
   `0x0009` + 70 B `0x0014` 报表读。因此 Step 1 的 0 次 >20 ms、0 双轨帧是对报表读
   路径的测量，不再是仅 `0x0010` 门控读。
2. **`zt` 仍被布局排除**：`zt` 在 core 0、prio 1，低于同核 `touch_keep`（prio 2），且
   不能抢占 core 1 的 `loopTask`。其最长连续运行 150–156 ms 未与慢调用重叠，与本轮
   0 次 `loopTask` 慢调用、4 次 keep-alive 慢调用全部伴随 `ccu_status` 的观察一致。
3. **高于读任务的其余任务未出现 >20 ms 长占**：core 0 prio 3 的 `ccu_stream`/
   `ccu_ctl`/`plog` 最长 3–18 ms；`usbh_cdc` 最长 6 ms；`usb_lib`/`_usbh_ecm_task`
   不到 1 ms；`ipc0` 47/58 ms 也未与慢调用重叠。六周期内这些任务没有达到 ~100 ms 级
   单次连续运行。
4. **剩余以太网 keep-alive 慢调用的来源是同级 `ccu_status`**：`ccu_status` 在 core 0、
   prio 2，与 `touch_keep` 同级；四次慢调用期间它运行 22.9–67.4 ms，且 `0x0010`/
   `0x0009`/`0x0014` 三段分别被拉长到 5–7 / 4.8–6 / 17.4–62.9 ms。这是同核同级共享
   造成的等待，不是 `zt` 抢占，也不是高于读任务优先级的任务。四次调用均未产生双轨帧，
   same-x drops 与读失败均为 0。
5. **样本强度**：每网络仅 6.2 个周期，慢 keep-alive 调用仅 4 次且总时长 28.6–75.1 ms，
   没有覆盖 148 ms 级单次停顿，也无手指/背光 0 且无鬼帧正例；因此只能说明在该单元
   当前任务布局与样本内，报表读路径没有复现 `loopTask` 慢调用或双轨帧，不能作为对
   148 ms 停顿/双轨现象的全局阴性证明。400 s 窗口也明显短于第一台 3 h / 168 tick 的确认。

## 证据等级与虚拟设备

- 作者数据：`hardware validation`（第二台 Tab5 台架构建，使用态调用日志 + tick 采样）。
- 本核对：`code-level verification`（FreeRTOS core/优先级排序与作者测量数据的一致性）。
- 我侧物理 Tab5：`NOT RUN`。
- 虚拟设备：`NOT RUN`。现查本机 Device Service `/api/v1/devices`：`tab5_enabled: true`、
  `tab5` `supported: true`/`creatable: true`、`features.qom: true`、`esp32sim` variants
  `auto`/`gt911-ili9881c`/`st7123`；但 warning 仍为 “Tab5 ST7123 touch is currently a
  firmware GDB mailbox rather than an I2C chip model”，且无法复现第二固件的 28 任务集、
  `touch_keep`/`zt` 与强制报表读构建，也未获得该固件镜像。
