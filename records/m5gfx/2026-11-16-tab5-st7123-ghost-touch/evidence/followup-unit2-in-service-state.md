# 第二台 Tab5 使用态任务表与运行时窗口核对（2026-12-29）

来源：huntson 在 [m5stack/M5GFX#418](https://github.com/m5stack/M5GFX/issues/418)
2026-12-29T18:07:56Z 评论（issuecomment-8195080736）。同一台第二固件 Tab5（带
`touch_keep`），使用态：camera controller set（回放真实控制器流量的替身）、面板自身
网络客户端运行并保持在线、背光关、无手指；先 Wi‑Fi 后 USB Ethernet。

## 作者给出的新增数据

- Step 1：每网络 4 次任务表读取（窗口起止各两次、间隔 30 s，共 8 次）。
  - Wi‑Fi：28 任务，core/prio 与 setup 表相同；`ccu_stream`(0,3) 0.3–0.5%、
    `ccu_ctl`(0,3) 0.2%、`ccu_status`(0,2) 30 s 读数 0.0%、`tiT`(0,18) 0.2–0.3%、
    `sdio_*` 各 0.0–0.1%、`loopTask`(1,1) 6.8–8.5%、`touch_keep`(0,2) 0.1%、
    `zt`(0,1) 0.4–0.8%；IDLE0 98%，IDLE1 91–93%。
  - USB Ethernet：25 任务（无 `sdio_*`/`rpc_*`；`usbh_cdc`(0,24)、`usb_lib`(0,5)、
    `_usbh_ecm_task`(any,5)）；`ccu_status` 7.1–7.2%、`ccu_stream` 0.3–0.7%、
    `usbh_cdc` 0.5–0.8%、`tiT` 0.4–0.8%、`loopTask` 6.3–7.3%、`zt` 0.4–0.8%；
    IDLE0 90%。
  - 无读数出现优先级高于 base，无任务换核/出现/消失；作者称最重客户端任务
    `ccu_status` 在 prio 2，与 `touch_keep` 同级。
  - 每分钟运行时间行（7 行/窗口）：Wi‑Fi `ccu_status` 1054–1062 ms、`zt` 354–374 ms、
    `ccu_stream` 161–273 ms；Ethernet `ccu_status` 3203–4340 ms、`usbh_cdc` 293–435 ms、
    `zt` 234–359 ms。
- Step 2：~400 s（6.2 个 65 s 周期）内每网络 `getTouchRaw()` >20 ms 计数、keep-alive
  读取数、双轨帧、same-x drops/gated/read failures、每分钟控制调用：
  - Wi‑Fi 401 s：loop/keep-alive >20 ms 均 0；keep-alive 183 次（全 <20 ms）；
    双轨帧 0；0/0/0；控制调用 7 次 232–241 us。
  - Ethernet 400 s：均 0；keep-alive 208 次（全 <20 ms）；双轨帧 0；0/0/0；控制调用
    7 次 232–234 us。
  - 作者未覆盖：单个 `zt` pass 长度不可测；`M5.update()` 自身耗时只在点击时记录而本轮
    无点击；无鬼帧故双轨 0 无正例。

## 代码级核对

1. **Step 1 对使用态排序成立**：`zt` core 0 prio 1 低于 `touch_keep` core 0 prio 2，
   且 `loopTask` 在 core 1；活跃的 `ccu_status` 为 prio 2 与 `touch_keep` 同级。
   但 `ccu_stream`/`ccu_ctl`/`plog` 在 core 0 prio 3，高于 `touch_keep`；Ethernet 下
   `usbh_cdc`(0,24)/`usb_lib`(0,5) 及 Wi‑Fi 下未绑定 prio 23 的 `sdio_*`/`rpc_*` 也高于
   相应读任务。30 s 份额只给平均占用，不约束单次连续运行是否 >100 ms。
2. **Step 2 控制调用时长表明报表读未执行**：
   - 驱动门控：M5GFX 0.3.2（`7b6f7d104c910a924e679af249334c17f8d132c3`）
     `src/lgfx/v1/platforms/esp32p4/Touch_ST7123.inl:132-141`：先读 `0x0010` 取
     `adv_info`，仅当 `adv_info.with_coord` 为真才继续读 `0x0009` 和 70 B `0x0014`。
   - 既有实测口径（同一 issue 第 44 轮评论）：`with_coord=0` 时调用 0.23 ms =
     `0x0010` only；`with_coord=1` 时 2.18–2.20 ms = `0x0010` 0.23 + `0x0009` 0.23 +
     `0x0014` 1.73 ms。
   - `with_coord` 置位后粘滞，直到 LCD_RST 低脉冲才清（第 11 轮及第 44 轮观察；
     后续 #367 上拉态另论）。本轮 7 次控制调用横跨每个 ~400 s 窗口，全部为 232–241 us /
     232–234 us，与 `0x0010` only 一致；作者未说明窗口中有 LCD_RST 脉冲。因此该窗口内
     `with_coord` 应为 0，`0x0009`/`0x0014` 报表读没有执行（或至少 7 个采样点均为门控关闭，
     按粘滞性覆盖整个窗口）。
   - 结论：Step 2 的 0 次 >20 ms、183/208 次 keep-alive 读取与 0 双轨帧，测的是
     `0x0010` 门控读路径；未覆盖 148 ms 停顿位于 70 B 报表读内部产生双轨帧的路径
     （此前按需停顿实验：报表读内 199/200 出双轨，事务外 0/100）。
3. 复测要点：先确认 `with_coord` 状态/日志中 `0x0014` 读取计数；若为 0，在进入无手指
   观测前触发一次坐标（轻触后松开或等首个坐标/自由运行点）使 `with_coord` 锁存，确认
   控制调用回到 ~2.2 ms，再重跑 Step 2；若要约束同核高优先级任务的长占，需补充这些任务
   的最长连续运行或 >20 ms 调用内的任务耗时。400 s 约 6.2 个周期，作为阴性窗口也短于
   第一台 3 h / 168 tick 的确认。

## 证据等级与虚拟设备

- 作者数据：`hardware validation`（任务表 8 次读取、400 s 调用/控制日志）。
- 本核对：`code-level verification`（固定 commit 驱动门控 + 作者既有实测口径与粘滞行为）。
- 我侧物理 Tab5：`NOT RUN`。
- 虚拟设备：`NOT RUN`。现查本机 Device Service `/api/v1/devices`：`tab5_enabled: true`、
  `tab5` `supported: true`/`creatable: true`、`features.qom: true`、`esp32sim` variants
  `auto`/`gt911-ili9881c`/`st7123`；但 warning 仍为 “Tab5 ST7123 touch is currently a
  firmware GDB mailbox rather than an I2C chip model”，且无法复现第二固件的 28 任务集、
  `touch_keep`、`zt`，也未获得该固件镜像。
