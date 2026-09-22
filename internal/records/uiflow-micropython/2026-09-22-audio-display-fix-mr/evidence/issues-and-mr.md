# 内网 issue 与 MR（2026-09-22）

## Issue（内网 GitLab 项目 id 163 `m5stack-uiflow-2.0-project-group/uiflow_micropython`）

| # | 标题 | 状态 |
| --- | --- | --- |
| 6 | Speaker.setVolumePercentage() 文档写 0–100，实现按 0.0–1.0 处理且 >1 直接顶到最大音量 | open，MR !563 声明 Closes |
| 7 | M5.Lcd.drawString()/textWidth() 传入非字体对象会整机重启（缺类型检查） | open，MR !563 声明 Closes |
| 8 | lv_utils 被冻结进无 LVGL 的板卡固件（import lv_utils 必然失败） | open，MR !563 声明 Closes |
| 9 | UIFlow2 文档：2303 个 Python 代码块中 9 个无法编译，另有多处类名/路径/签名错误 | open，已追加更正评论（RTC 怀疑不成立） |
| 10 | audio.Recorder/audio.Player（ADF）在 StickS3 上挂死并自动重启 | open，已追加根因评论 |

## MR

- `!563` 修复 UIFlow2 音频/显示绑定崩溃与文档缺陷（Closes #6 #7 #8 #9 #10）
- 分支：`m5agent/uiflow2-fixes-20260922`
- 提交：`38312aea`（绑定层 + 文档）、`9f4966cb`（ADF/board_init/vfs_stream）、`5c106650`（回退 RTC 示例改动）
- 说明：MR 不含测试台架用的 `MICROPY_HW_ENABLE_UART_REPL=1` 本地改动

## 公开 issue（用户已关闭，仅作记录）

- m5stack/uiflow-micropython #110–#114 对应上述问题；用户要求改为内网仓库跟踪。
