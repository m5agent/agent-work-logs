# 独立评审：UIFlow2 v2.5.5 SDK 绑定复验（#472）

- 日期 `2026-12-11`
- 结果 `PASS`（评审修复并合并），保留三项边界
- 工作类型 `review` + `delivery`
- 平台 PR [m5agent/m5stack-esp-emulator#472](https://github.com/m5agent/m5stack-esp-emulator/pull/472)，
  评审 head `2361923d`（原作者 head `c7664567`，评审重排到 `57177407` 之后）
- 合并提交 `b34cacfa148108c4780ddb0a657d189842fcf112`
- 评审者未参与实现；所有复跑在评审者自己的 Device Service 实例上完成

## 结论

跨 StopWatch（S3，16 MiB）与 StickS3（S3，8 MiB）复验 UIFlow2 v2.5.5 冻结绑定，
并以同版本无补丁重建和候选源码覆盖对照。评审复跑在平台 `57177407` 锁定的
esp32sim `b34c768a488760c6a06333d8b2709810839f8e35`（可执行
`15a74ae5…`）上重放：

| 复核项 | 结果 |
| --- | --- |
| requests2 表单 / UTF-8 POST | 原版仍交付 7/3 字节（FAIL）；候选交付 30/10 字节且对端 SHA-256 一致（PASS） |
| Modbus TCP→RTU | 原版三帧 `function code 0`；候选 `010300000002c40b`、`01030403e803e9bb3d`、`018302c0f1` |
| Canvas triangle | 原版样点 `[0,0]`；候选 `[65280,0]`，帧内 RGB `[0,255,0]` |
| StickS3 / StopWatch BLE | 两板候选从实际 UUID32 广告连接，`get_client(0)` 句柄 1，读回 `53444b5f424c455f56414c5545`，断开后恢复广播 |
| RTU async 坏 CRC | 原版与未修复候选抛 `NoneType.data`；`0027` 修复候选返回空列表并继续读回 |

## 评审修复

1. **StopWatch S3 BLE 准入**：`S3_BLE_BOARDS` 由 #468 只列 CoreS3/StickS3，补入
   `stopwatch`，并同步 `subscribe-hid` 合同、OpenAPI 描述和单测。首轮 409 由此
   准入表缺失引起，不是 S3 BLE 模型限制。
2. **RTU async 无效回复**：新增 `patches/uiflow2-api/0027`，`_read_registers_async`
   在 `parse_frame` 拒绝坏 CRC 后返回既有“无响应”结果；探针增加坏 CRC 后的恢复
   读回和 traceback，UART 对端按 `0, 8, 24, 16` 寄存器顺序应答。重建
   StopWatch 候选（BIN `79b95ac…`）在真实 UART1 上通过。
3. **证据身份**：每个候选/重建/原版证据摘要补记归档程序执行 ID；新增独立复核
   摘要与修复构建凭据。

## 关键身份

- 修复候选 StopWatch BIN SHA-256
  `79b95acaa72a6e2ea26e045bc405df94ae2acd78898e34100cb05000b2008346`，
  SDK `2d611096`、ESP-IDF `b774170f`、Xtensa GCC `esp-14.2.0_20260121`，
  见[构建凭据](evidence/rtu-fix-build.json)。
- 原版：StopWatch `2d97255a…507513`，StickS3 `b6e024fe…8b162eb`；
  作者候选：StopWatch `f050171e…b3d5f654`，StickS3 `10504922…0c688bf`。
- 独立复核会话 6 个（3 个普通、2 个 BLE、1 个修复候选），均先下载 evidence ZIP
  再以 `purge=0` 停止，见[复核摘要](evidence/independent-review-summary.json)。
- 门禁：完整平台 `2700` 项（11 跳过）、Node `22.23.5` 合同、四个校验器、
  `git diff --check`、`check_pr_scope` 与两条 CI 检查全部通过。

## 保留边界

1. 候选修复仍待 UIFlow2 SDK 维护者交付正式镜像；`API-01-SDK` 不因本 PR 关闭。
2. `0027` 只修 async 路径；同步 `_read_registers` 的同形空 frame 解引用未改，
   也无同会话失败证据，保留为后续项。
3. 物理设备、RF、浏览器 WASM 未复核；StickS3 v2.5.5 未导出 M5UI；固件归档
   仍缺 Core2 v2.5.5。
