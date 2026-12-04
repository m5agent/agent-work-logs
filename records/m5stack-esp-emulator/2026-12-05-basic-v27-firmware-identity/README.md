# ESP Emulator #422 Basic v2.7 会话固件身份

- 日期：`2026-12-05`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：[m5agent/m5stack-esp-emulator#422](https://github.com/m5agent/m5stack-esp-emulator/issues/422)
- 源码版本：[m5stack-esp-emulator @ 61ff6e05d](https://github.com/m5agent/m5stack-esp-emulator/commit/61ff6e05d)
- 环境：native esp32sim Device Service，`m5stack-basic-v27`（ESP32-D0WDQ6-V3）；无物理设备

## 结论

启动没有失败：同一 BIN 在虚拟 Core Basic 上完成 ROM 启动、60.237 s 持续运行、13 次采样帧变化、0 复位 0 panic。`E_SIM_EVIDENCE_INCOMPLETE` 的触发点是 **Device Service 会话固件身份被改写**：`basic-v27` 的 legacy profile flash 为 4 MiB、原生 board 为 16 MiB，`native_board.flash != spec.flash_size` 分支（注释只声明覆盖更小的 board）把会话 `firmware_sha256` 换成上传 artifact 的 SHA，与 `/firmware` 记录的合成镜像 SHA 不一致，审查侧证据 ZIP 身份校验因此失败。

结论覆盖 virtual-device validation（启动与 60 s 运行）和 code-level verification（分支条件与三种 SHA 的复算）；修复与修复后重跑为 NOT RUN，已在 issue 中给出期望行为。

## 关键证据

- 运行：`rst:0x1 (POWERON_RESET)` → `[AD Arcade] v1.10.1 board=1 (M5Stack) imu=0 pwrIsC=1`；60.237 s、13 次采样、帧哈希逐次变化、`reset_count=0`、`panic_count=0`。
- 产物：BIN `d3072172…`（1,323,696 B）；`/firmware` 合成镜像 `f64cf197…`（4 MiB）；实际 16 MiB 虚拟 flash `ed294a1a…`。
- 服务执行：会话 `firmware_id=f64cf197…` 但 `firmware_sha256=d3072172…`；证据 manifest 的 `session.firmware_sha256` 同为 `d3072172…`。
- 日志/测量：证据 ZIP 用 `f64cf197…` 校验返回 `NOT VERIFIED`，改用 `d3072172…` 返回 `PASS`（10 个成员，成员大小与摘要全部吻合）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/summary.json`：脱敏后的证据摘要（无原始日志与主机路径）
- `patches/`：不适用（未修改模拟器代码）
- `code/`：不适用（复现代码内联在报告中）

## 未覆盖项

- 未在物理 Core Basic 上复现（NOT RUN）。
- 未修改 Device Service，也未重跑修复后的新会话（NOT RUN）。
- 未执行输入/声明探针：本轮 `inputs_sent=0`，功能声明覆盖仍为 PARTIAL。
- 未涉及 QEMU 模型断言（本轮无断言）；不声称任何外设电气或 RF 行为。
