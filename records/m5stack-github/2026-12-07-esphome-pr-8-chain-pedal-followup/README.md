# m5stack/esphome #8: Chain Pedal follow-up review

- 日期：`2026-12-07`
- 结果：`PARTIAL`（host-level follow-up；无虚拟 Chain Pedal、无实机）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/8
- 源码版本：`m5stack/esphome` PR head `8cbb1db0843d09cf7d1977c9e7697c03ffbb7e71`（复验目标；当前 head `f3b9e829a8a8b20a0284c0bb7885d876e423b284` 仅回退 `m5_chain_base` 的 NOLINT 注释），上一轮 head `2ab4731040efca7b73aa336330ba94b9e1da0ebd`，base `feat-m5-chain` `02edef3c35d7431d0ced8b8f6932f929bb47a5d8`
- 环境：macOS arm64；ESPHome 2026.11.0-dev；ESPHome host target + mock UART；未跑目标构建

## 结论

作者在 `8cbb1db` 中修复了上一轮报告的按键轮询饿死：`PEDAL_JOB_READ_BUTTON` 已排到
`PEDAL_JOB_BRIGHTNESS`/`PEDAL_JOB_LEDS` 之前，并由 `send_next_job_()` 在到期时自行入队。
用作者新增的 `LightEffectDoesNotStopButtonReads` 在上一轮 head 上复现为 `button_reads=0`，
在 `8cbb1db` 上通过（11/11 PR 测试通过）。

同时发现这次重排引入一个小回归：`on_request_timeout()` 仍用
`job < PEDAL_JOB_READ_BUTTON` 判断“设置类任务要重发”，重排后 brightness/LED 任务不再满足
该条件，最终超时后会被丢弃而不是按注释所说重新入队。host 复现：同一测试在上一轮 head
发送 4 帧 brightness，在 `8cbb1db` 只发送 3 帧后停止。

## 关键证据

- PR 自带 host 测试：`8cbb1db` 11/11 通过；新增灯效测试在上一轮 head 上 0 次按钮读、
  `pressed` 不更新。见 `evidence/host-tests-head.txt`、`evidence/host-tests-old-head.txt`。
- 新增超时重发测试：上一轮 head 通过（≥4 帧），`8cbb1db` 失败（3 帧）。见
  `evidence/host-timeout-retry-head.txt`、`evidence/host-tests-old-head.txt`。
- CODEOWNERS 已加入 `esphome/components/m5_chain_pedal/* @Jasionf`（`CODEOWNERS:377`）。
- 灯组件旧 AddressableLight API 的迁移仍按作者方案留到 chain 分支整体迁移，本轮不再重复。

## 文件

- `report.md`：完整方法、逐项结论和证据边界
- `run.json`：结构化记录
- `evidence/`：host 测试输出（含 host 时钟 workaround 说明）
- `code/timeout_retry_test.cpp`：超时重发复现测试
- `code/host-test-clock.patch`：仅为本机 host 时钟问题加的测试专用初始化

## 未覆盖项

- `NOT RUN` virtual-device validation：本机 Device Service 的 `chain-captain` profile 没有
  Chain 总线或 Chain Pedal 外设模型，不能注入按键或读取 LED 帧。
- `NOT RUN` hardware validation：本机无 Chain Captain/Chain Pedal；作者的实机结果为作者自测。
- `NOT RUN` 目标构建：本轮只验证 host 测试和源码；上一轮 `2ab4731` 的 esp32dev/ESP-IDF
  构建已通过，但不能替代 `8cbb1db` 的目标构建。
- 灯效饿死与超时重发都只在 host harness 上验证，未在真实 Chain 总线时序下测量。
