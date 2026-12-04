# M5GFX #462: Touch_GT911 stale `_readdata[0]` after a finger lift inside a >=128 ms busy loop

- 日期：`2026-12-05`
- 结果：`PARTIAL`（源码层确认；虚拟 PaperS3 未复现永久卡住；实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5GFX#462](https://github.com/m5stack/M5GFX/issues/462)（英文，作者 nunocasteleira）
- 源码版本：`m5stack/M5GFX` master `504242a08f9f0518455596316cd83e92c66aeb10`（`version=0.3.1`）
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32` 3.3.10-a；M5Unified 0.3.1
  (`92eb60f`)；本机 Device Service 的虚拟 `papers3` profile（esp32sim，540x960，GT911）；
  无 PaperS3 实机

## 结论

报告中的驱动侧时序成立，建议的一行保护也成立：在 `Touch_GT911.inl` 的
`diff_msec >= 128` 分支里，代码先向 `0x814E` 写 0，再轮询新报告；如果控制器在清除后
没有新的 report，`_update_data()` 返回 false，`_readdata[0]` 保留上一次的 `0x81`，
`getTouchRaw()` 继续返回 1 点。之后 INT 为高，整个读取分支被跳过，陈旧点会一直保留到
下一次触摸，因此表现为 `touch_hold` 不释放、`wasPressed()` 不再触发，而不只是轮询窗口
内的一帧。

用 16 MiB PaperS3 最小示例在虚拟设备上做了运行验证：按下后进入 8 s 阻塞，在阻塞窗口内
抬起（`wasPressed` 2196 ms，`busy_end` 10196 ms），虚拟 GT911 模型在驱动清除 `0x814E`
后又补发了一次 0 点报告，因此 `M5.Touch` 在 `busy_end` 后的第一个 update 就释放了，
没有复现永久卡住。该模型行为掩盖了本 issue 依赖的真机行为（清除即消费、随后保持空闲），
所以最终结论仍是 code-level verification，真机 PaperS3 复验未执行。

## 关键证据

- 源码：`src/lgfx/v1/touch/Touch_GT911.inl:152-166`（仅在 bit7 置位时刷新
  `_readdata[0]`）、`:177`（INT 高时跳过读取）、`:186-192`（写 0 后轮询）、`:200`
  （用 `_readdata[0]` 计算点数）。
- 构建：16,777,216 B merged 镜像，SHA256
  `1c014ecaa647642899c0da1658d071f3d20337abb0b010b0873dbaece5cc6137`；FQBN
  `m5stack:esp32:m5stack_papers3`。
- 虚拟运行：`evidence/virtual-papers3-serial.log`；`AFTER ms=10197 count=1 pressed=0`，
  `AFTER ms=10297 count=0`，第二次点击在 `12198 ms` 正常触发 `wasPressed`。
- 硬件中心检查：现有 slot 只有 matrix / CoreP4 / StickS3 / Stopwatch，没有 PaperS3。

## 文件

- `report.md`：完整分析、虚拟运行时间线与边界
- `run.json`：结构化记录
- `evidence/`：虚拟 PaperS3 串口日志
- `code/`：最小 sketch 与 Device Service 采集脚本（需通过 `DEVICE_SERVICE_API` 指定服务）

## 未覆盖项

- 真机 PaperS3：无该机型 DUT。
- 打补丁后的运行验证：未在虚拟设备上修改 GT911 模型，未构造“清除后无新报告”的模型分支。
- 真机 GT911 在 `0x814E` 被清除且无触点时是否保持 `0x00`：由报告作者描述，本次未能独立测量。
- `Touch_GT911` 中断波形、低功耗扫描模式。
