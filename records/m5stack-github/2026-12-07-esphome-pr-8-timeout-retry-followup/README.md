# m5stack/esphome #8: Chain Pedal 超时重发修复复核（d62eb1f）

- 日期：`2026-12-07`
- 结果：`PARTIAL`（host-level 通过；virtual-device / hardware / target build 未执行）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/8
- 源码版本：`m5stack/esphome` PR head `d62eb1f`，上一轮 head `8cbb1db`，base `feat-m5-chain` `02edef3`
- 环境：macOS arm64；ESPHome 2026.11.0-dev；ESPHome host target + mock UART

## 结论

作者在 `d62eb1f` 中修复了上一轮指出的超时重发回归。`on_request_timeout()` 不再用
`job < PEDAL_JOB_READ_BUTTON` 比较枚举位置，而是显式列出三个读取任务
（`READ_BUTTON` / `READ_SWITCH` / `READ_WORK_MODE`），其余非 `PEDAL_JOB_COUNT` 任务在
base 完成两次重试后重新入队。brightness 与 LED 值帧都能在最终超时后重发。

host 复验与作者声明一致：新增测试 `UnansweredBrightnessIsSentAgain` 在 `8cbb1db` 上只有
3 帧（失败），在 `d62eb1f` 上为 4 帧（通过），PR 自带测试 12/12。独立超时测试（上一轮
用例，本轮扩展到 LED 值帧）在 `8cbb1db` 上 brightness 与 LED 都停在 3 帧，在 `d62eb1f`
上都达到 4 帧；连同 PR 测试共 14/14 通过。组件内已无其它依赖 `PedalJob` 顺序的比较。

## 关键证据

- `evidence/host-tests-d62-suite12.txt`：`d62eb1f` PR 自带 host 测试 12/12。
- `evidence/host-tests-d62-independent.txt`：`d62eb1f` 的 12 个 PR 测试 + 2 个独立超时测试
  共 14/14 通过。
- `evidence/host-tests-8cbb-repro.txt`：同一组测试在 `8cbb1db` 上 3 个失败，brightness 与
  LED 均只有 3 帧。
- `evidence/timeout-handler-d62.txt`：修复后的判断与 `PedalJob` 枚举，`job <`/`job >`
  搜索为空。
- `evidence/code-diff-8cbb-d62.txt`：`8cbb1db..d62eb1f` 的完整 diff。
- `evidence/device-service-chain-captain-profile.txt`：本机 Device Service 的 `chain-captain`
  profile 没有 Chain 总线 / Pedal 外设模型。

## 文件

- `report.md`：完整背景、方法、结论与边界
- `run.json`：结构化记录
- `evidence/`：测试输出、源码片段、diff、设备 profile 摘要
- `code/timeout_retry_test.cpp`：独立超时重发测试（brightness + LED）
- `code/host-test-clock.patch`：仅为本机 host 时钟问题加的测试专用初始化

## 未覆盖项

- `NOT RUN` virtual-device validation：`chain-captain` profile 无 Chain 总线或 Chain Pedal
  模型，无法注入按键/读取 LED 帧。
- `NOT RUN` hardware validation：本机无 Chain Captain/Chain Pedal；作者实机结果为作者自测。
- `NOT RUN` 目标构建：本轮只做 host 测试与源码复核。
- host 测试使用 mock UART，不能替代真实 Chain 总线时序下的重发观察。
