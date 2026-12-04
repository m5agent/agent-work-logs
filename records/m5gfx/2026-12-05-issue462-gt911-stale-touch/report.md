# 报告：M5GFX #462 Touch_GT911 抬起后残留按下点

## 1. 条目信息

- Issue：[m5stack/M5GFX#462](https://github.com/m5stack/M5GFX/issues/462)，OPEN，0 条评论，
  2026-12-04T22:03:33Z 创建，作者 nunocasteleira（外部用户，英文）。
- 标题：Touch_GT911: `_readdata[0]` stays stuck pressed when finger lifts during a >=128ms
  busy period (M5PaperS3)。
- 报告环境：M5PaperS3、`m5stack:esp32` 3.3.10、M5GFX 0.3.1、M5Unified 0.3.1。

## 2. 源码核对

核对对象：`m5stack/M5GFX` master `504242a08f9f0518455596316cd83e92c66aeb10`，
`library.properties` 为 `version=0.3.1`；与报告使用的 0.3.1 一致。

关键代码（`src/lgfx/v1/touch/Touch_GT911.inl`）：

- `_update_data()` 先读 `0x814E`；`res = (buf & 0x80)`。只有在 `res` 为真时才执行
  `_readdata[0] = buf` 并向 `0x814E` 写 0（`:152-166`）。状态字节为 `0x00` 时不会刷新
  `_readdata[0]`。
- `getTouchRaw()` 在 `pin_int < 0 || !gpio_in(pin_int)` 时进入读取（`:177`）。也就是说
  INT 为高时整段跳过，不会重试读取或清零上次的点。
- `diff_msec >= 128` 分支先写 `{0x81, 0x4E, 0x00}` 清 `0x814E`（`:188`），再以 1 ms 间隔
  轮询 `_update_data()`，截止时间为 `millis() - msec < _refresh_rate * 2`（`:189-192`）。
  `_refresh_rate` 在 `init()` 中由 `0x8056` 低 4 位加 5 得到（`:77-82`），上限通常为 20，
  即轮询窗口约 10-40 ms。
- 轮询结束后，`:200` 用 `_readdata[0] & 0x0F` 计算点数。

## 3. 时序

1. 触摸按下，`_update_data()` 读到 `0x81`，写入 `_readdata[0]` 并清 `0x814E`。
2. 主循环进入 >=128 ms 的阻塞（电子纸刷新、HTTPS 等）。
3. 阻塞期间抬起；GT911 将 `0x814E` 置为 `0x80`（0 点）并拉低 INT。
4. 返回后 `diff_msec >= 128`，驱动先向 `0x814E` 写 0，丢弃尚未读取的抬起报告，然后轮询。
5. 若控制器在清除后没有新的 report（报告作者称 `0x814E` 保持 `0x00`），
   `_update_data()` 一直返回 false；轮询窗口结束，`_readdata[0]` 仍为 `0x81`。
6. `:200` 仍算出 1 点；抬起后的 INT 为高，后续调用在 `:177` 直接跳过读取，陈旧点保留到
   下一次触摸覆盖 `_readdata[0]`。因此 `M5.Touch` 持续处于按下/`hold`，`wasPressed()` 不再触发。

结论：报告中的驱动侧路径与代码一致。建议的 `_readdata[0] = 0;`（放在写 `0x814E` 之前）
能在“清除后无新报告”时返回 0 点；如果控制器确实补发当前按住的点，`_update_data()` 会正常
覆盖该值。未发现该保护引入其他状态机问题。

## 4. 虚拟设备运行验证

目的：按优先级先尝试虚拟设备复现运行时行为。

- 镜像：M5Unified 0.3.1 + M5GFX 0.3.1，FQBN `m5stack:esp32:m5stack_papers3`，
  merged 16,777,216 B，SHA256
  `1c014ecaa647642899c0da1658d071f3d20337abb0b010b0873dbaece5cc6137`。
- Sketch：`code/gt911_stuck.ino`。检测 `wasPressed()` 后打印并 `delay(8000)`，之后
  1.2 s 内每 50 ms 打印一次 `M5.Touch` 状态。
- 输入：在虚拟 PaperS3 的 540x960 面板注入 `down` (270,480)，等待 `wasPressed`，0.5 s 后
  注入 `up`；`up` 返回 200 且串口尚未出现 `busy_end`，确认抬起发生在阻塞窗口内。
- 采集：`code/run_virtual_papers3.py` 通过本机 Device Service 创建会话、注入输入、读取串口。

串口关键序列（`evidence/virtual-papers3-serial.log`）：

```
EV wasPressed x=270 y=480 ms=2196
EV busy_end ms=10196
AFTER ms=10197 count=1 pressed=0 holding=0 x=270 y=480
AFTER ms=10297 count=0 pressed=0 holding=0 x=270 y=480
...
EV wasPressed x=300 y=500 ms=12198
```

即：8 s 阻塞后第一次 update，`getDetail().isPressed()` 已为 false；下一次采样
`getCount()` 回到 0；第二次点击正常触发 `wasPressed`。没有出现永久按住。

原因：该虚拟 GT911 模型在宿主向 `0x814E` 写 0 后，如果此前有触点，会补发一次 0 点
（`0x80`）报告；驱动在轮询窗口内读到它，把 `_readdata[0]` 覆盖为 `0x80`。真机在
“清除即消费”后保持空闲，才是本 issue 的触发条件。模型在这里比真机更宽容，因此不能作为
复现证据，也不能据此否定 issue。

## 5. 硬件检查

查询本机硬件测试中心：在线 slot 为 matrix、CoreP4、StickS3、Stopwatch，没有 PaperS3，
因此无法进行硬件验证。

## 6. 结论与边界

- 结论：驱动侧根因成立；`_readdata[0] = 0;` 是针对该路径的最小、正确保护。
- 证据等级：code-level verification。
- 虚拟设备：跑通了最小示例和输入注入，但模型补发 0 点报告，未复现永久卡住。
- 未覆盖：真机 GT911 的 `0x814E` 空闲行为；打补丁后的真机/模型运行；中断波形与低功耗扫描。
