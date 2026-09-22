# UIFlow2 音频/显示绑定崩溃与文档缺陷修复（内网 MR !563）

- 日期：`2026-09-22`
- 结果：`PASS`（修复 + 两台实机复现/验证）；文档项 `PARTIAL`（`hardware.RTC` 文档仍缺失，未在本 MR 处理）
- 工作类型：`code_change` + `hardware_test`
- 问题来源：用户要求把 2026-09-21 实机测试发现的问题修复、编译新固件并实机验证，验证通过后向内网 GitLab 提交 MR
- 源码版本：`uiflow_micropython @ d3277da2`（`develop_m5things`）+ 本分支 3 个提交（tip `5c1066501`）
- 环境：Apple Silicon macOS + 内部硬件测试中台 + 设备 StickS3 / StopWatch（标识与端点已脱敏）

## 结论

1. 内网 issue #6–#10 记录的问题中，**#6 / #7 / #8 / #10 已修复并实机验证**，#9 的 9 个无法编译代码块与类名/路径/参数错误已修复（重新生成文档 2543 个代码块 0 语法错误）。
2. **#10 的根因已定位**：`board_codec_init()` 在把 I2S 通道交给 esp_codec_dev 前就 enable，导致
   `i2s_channel_reconfig_std_slot()` 失败，组件主动写地址 0 触发 `StoreProhibited` 重启（ELF 反查证据见
   `evidence/crash-root-cause.txt`）；另一处 `vfs_stream` 只接受 `file:/` URI 导致流水线阻塞。修复后
   StickS3 与 StopWatch 都能完成录制+回放。
3. **一处自我纠正**：issue #9 中关于 StopWatch `rtc.init()` 参数顺序的怀疑经实机核对**不成立**，
   `init()` 的布局是 (year, month, day, hour, minute, second, 忽略, usec)，原示例正确；已在 issue 上更正并
   回退该示例改动（`5c106650`）。
4. 已提交内网 MR `!563`（Closes #6 #7 #8 #9 #10），分支 `m5agent/uiflow2-fixes-20260922`；
   实机验证用的固件带**本地台架改动** `MICROPY_HW_ENABLE_UART_REPL=1`，该改动不在 MR 内。

## 关键证据

- `evidence/crash-root-cause.txt`：修复前崩溃串口日志 + ELF 反查调用栈
- `evidence/verify-sticks3.txt`：StickS3 新固件的 #6/#7/#8/#10 验证输出
- `evidence/verify-stopwatch.txt`：StopWatch 新固件的 #6/#7/#8/#10 验证输出 + RTC 布局复核
- `evidence/issues-and-mr.md`：issue 与 MR 清单、提交号
- `evidence/wecom-summary-2026-09-22.md`：向群聊「M5 AI推进小组」汇总推送的记录与通讯录权限现状
- `evidence/uiflow2-coder-skill-fusion.md`：uiflow2-coder skill 双副本融合、仓库提交与 Skill Hub 发布回读

## 文件

- `report.md`：完整报告（根因、修复、构建、验证、边界）
- `run.json`：结构化记录
- `evidence/`：上述 4 份脱敏证据
- `patches/`：不适用（改动以分支/MR 形式交付）
- `code/`：不适用（复现脚本为一次性 `repl_exec` 片段，见 evidence）

## 后续（同日追加）

- `uiflow2-coder` skill 已完成双副本融合（生效 skill 的流程说明 ↔ 仓库的文档/示例），仓库提交 `44e3786b`
  已推送并更新 MR !563，融合后的 skill 已发布到内部 Skill Hub 并回读一致（详见
  `evidence/uiflow2-coder-skill-fusion.md`）；两侧归属规则写入了 `tools/knowledge-base/AGENTS.md`。

## 未覆盖项

- 其他板卡（CoreS3 / AtomS3 / Tab5 等）未实机复测；绑定层与 manifest 改动是通用的，建议按板抽测。
- ADF 音频仅验证 StickS3 / StopWatch 的 AMR 录制 + 回放组合，其他格式与板卡未覆盖。
- `hardware.RTC` 仍无 API 文档；`init()` 与 `datetime()/local_datetime()` 参数布局不一致未处理。
- MR 未合并、issue 未关闭；最终由维护者评审。
