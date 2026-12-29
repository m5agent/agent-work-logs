# 第二台 Tab5 单元任务表核对（2026-12-29）

来源：huntson 在 [m5stack/M5GFX#418](https://github.com/m5stack/M5GFX/issues/418)
2026-12-29T12:24:30Z 评论中给出第二台 Tab5（带 `touch_keep` 的第二固件）的
FreeRTOS 任务表。`uxTaskGetSystemState()` 采样两次、间隔 30 s，两次均为 28 个任务，
核心与优先级相同；份额是两次采样之间各任务运行时间占单核的比例。

## 环境

- arduino-esp32 3.3.11 / ESP-IDF 5.5.5，tick 1000 Hz；M5GFX 0.3.2（`7b6f7d1`）加作者
  自己的鬼点过滤，M5Unified 0.3.1（`fb20bf9`）。
- 屏幕亮着、Wi-Fi 在线；停在 setup 屏。作者注明没有设置 camera controller，其自身
  网络客户端任务保持空闲。
- 无 I2C 任务；芯片读取在发起任务内执行（`loopTask` 或 `touch_keep`），两任务共用一个
  FreeRTOS mutex；两次采样都未看到优先级被互斥量提升（`loopTask` 1/1、`touch_keep` 2/2）。
- USB Ethernet 对照：六个 SDIO/RPC 任务不在，出现 `usbh_cdc`（core 0，24）、
  `usb_lib`（core 0，5）、`_usbh_ecm_task`（未绑定，5）；三个目标任务的位置不变。

## 三任务与相关任务

| 任务 | 核心 | 优先级（base） | 份额 | 备注 |
| --- | --- | --- | --- | --- |
| `loopTask` | 1 | 1（1） | 17.2% core 1 | 调 `M5.update()` / `getTouchRaw()` |
| `touch_keep` | 0 | 2（2） | 0.1% core 0 | 每 20 ms 醒，loop 60 ms 未读时读 |
| `zt` | 0 | 1（1） | 0.4% core 0 | ZeroTier |
| `zttcp` | 0 | 2（2） | 0.0% core 0 | TCP helper |
| `ipc1` / `arduino_events` / `spk_task` | 1 | 24 / 19 / 2 | 0.0% | `spk_task` 处于 suspended |
| `ipc0` / `esp_timer` / `sys_evt` / `tiT` | 0 | 24 / 22 / 20 / 18 | 0.0-0.1% | |
| `ccu_ctl` / `ccu_stream` / `plog` | 0 | 3 | 0.0% | 自家任务 |
| `ccu_status` / `linkwatch` | 0 | 2 | 0.0% | 自家任务 |
| `sdio_read` 等六个 Wi-Fi 链路任务 | 未绑定 | 23 | 0.0% | esp_hosted over SDIO |
| `Tmr Svc` | 未绑定 | 1 | 0.0% | |
| `IDLE1` / `IDLE0` | 1 / 0 | 0 | 82.7% / 99.2% | |

## 代码级判定

1. `zt` 与 `loopTask` 不同核且都绑定核心（core 0 / core 1），`zt` 不能抢占 `loopTask` 的
   触摸事务。
2. `touch_keep` 与 `zt` 同在 core 0，但 `touch_keep` 优先级 2 高于 `zt` 的 1，`zt`
   也不能抢占 keep-alive 读。此处两个读任务分别由核心隔离（`loopTask`）与优先级
   （`touch_keep`）保护，不是同一属性同时覆盖两者。
3. 共用 mutex 不改变排序：`loopTask` 持锁、`touch_keep` 等待时优先级继承只会把
   `loopTask` 提到 2；`zt` 不取该锁。两次 30 s 快照未捕获提升属正常（触摸事务只持续
   数毫秒），不影响结论。
4. 份额算术：`zt` 0.4% × 30 s ≈ 120 ms，小于第一台单元 ~146 ms 的 65 s pass，故该
   30 s 窗口不包含一次 146 ms 运行。该 pass 在第二台单元是否仍出现未测；按当前布局，
   即使出现也只能在 core 0 优先级 1 运行，不能进入任一读任务的触摸事务。
5. 尚未收口：
   - 快照为 setup 屏状态（无 camera controller、自身网络客户端空闲）。core 0 优先级 3 的
     `ccu_ctl` / `ccu_stream` / `plog` 高于 `touch_keep`；core 1 的 `arduino_events`（19）
     高于 `loopTask`，`spk_task`（2，suspended）若恢复也高于 `loopTask`。正常运行若这些
     任务活跃，同核长占仍可能复现同一抢占机制。
   - 六个未绑定的优先级 23 Wi-Fi 任务可落到任一核；USB Ethernet 下 `usbh_cdc`（core 0，
     24）、`usb_lib`（core 0，5）和未绑定的 `_usbh_ecm_task`（5）也高于相应读任务。
     0.0% 份额只说明该 30 s 窗口没有可见的长运行（<约 15 ms），不给最坏运行时长的上界。
   - 列形自由运行 burst 属芯片侧，与任务布局无关。
   - 无运行期 >20 ms 慢调用计数、双轨帧计数或 tick 数；面板 ST7123 / 触摸固件 FW 01
     的既有假设不变。

## 证据等级与状态

- 作者任务表：`hardware validation`（单台两次采样，30 s 窗口，setup 屏状态）。
- 本条分析：`code-level verification`（FreeRTOS 优先级/亲和性与份额算术）。
- 我侧物理 Tab5：`NOT RUN`。
- 虚拟设备：`NOT RUN`。本机 Device Service 的 Tab5 profile 已为 `tab5_enabled: true`、
  `features.qom: true` 并提供原生 ST7123 模型，但无法复现该固件的 28 任务集、keep-alive
  与 ZeroTier 任务，且未获得该固件镜像，故不能虚拟验证任务表结论。
- issue 保持 OPEN，未关闭、未 push 上游、未改他人仓库。
