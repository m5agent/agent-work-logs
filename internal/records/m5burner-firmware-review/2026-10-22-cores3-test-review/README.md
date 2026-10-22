# CoreS3 待审固件模拟烧录审查

- 日期：`2026-10-22`
- 结果：`PASS`（SIM_VERIFIED，启动/UI 范围）
- 工作类型：`hardware_test`（模拟器执行）
- 对象：`cores3 test / 2.5.1`，`deviceCodes=M5STACK_CORES3`
- 环境：esp-emulator Device Service `1.1.0`；隔离虚拟 CoreS3 session
- 服务端结果：`Agent审核通过`；`afterStatus=PUBLISHED`；`currentVersionUpdated=true`

## 结论

CoreS3 镜像与声明一致，模拟器烧录、启动和 UIFlow2 首帧均通过：

- 源 BIN SHA-256 / size 与服务端声明完全一致；
- 静态分析 `valid=true`，device chip `ESP32-S3`；
- app descriptor：`version=V2.5.1`、`project_name=micropython`；
- 模拟器 screen 为 320×240，显示 UIFlow2 页面；
- QOM snapshot、flash hash、events、evidence ZIP 均已采集。

按 `SIM_VERIFIED`（启动/UI）提交通过。服务端随后将该版本发布。

## 关键边界

- **未做真机验证**；
- **网络/MAC 未覆盖**；MAC 在模拟器中显示全 0；
- CoreS3 reference 固件也有相同的顶部条纹和 MAC 全 0，说明这是模拟器模型/截图限制，
  不是该固件独有缺陷；
- `ready.frame_nonblank` 在 CoreS3 上出现 QMP 卡住；本次回退为
  `wait(running) → 等待 8s → frame.png`，成功取证。这是仍需报告的模拟器问题；
- 按键 `key:a` 被接受，但画面未变化，因此没有把输入响应当作功能 PASS；
- 证据 ZIP 含虚拟 flash 二进制，未提交到工作日志。

## 证据

- `evidence/hashes.json`
- `evidence/firmware-analysis.json`
- `evidence/frame-ready.png`
- `evidence/reference-frame.png`
- `evidence/serial.log`
- `evidence/evidence-manifest.json`
- `evidence/submission.redacted.json`
