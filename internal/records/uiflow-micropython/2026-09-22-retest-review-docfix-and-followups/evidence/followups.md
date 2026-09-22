# Follow-up issues opened for the 2026-09-22 two-board retest (internal tracker)

Project: `m5stack-uiflow-2.0-project-group/uiflow_micropython` (internal).
Numbers only; no internal URLs are stored in this record.

| # | Title | Category | Device evidence |
| --- | --- | --- | --- |
| 11 | 未初始化 m5ui/LVGL 就使用 lv.* 会静默挂死设备（无异常、需复位恢复） | behaviour / docs precondition | StopWatch |
| 12 | m5ui 控件文档承诺的方法在真机不存在或未实现（M5Msgbox/M5Win/M5Button/M5Scale） | docs vs implementation | StopWatch |
| 13 | M5.Power 返回值异常（getType 返回 bool、getExtCurrent==getExtVoltage、getPortVbus/Current 恒 None）且多方法缺文档 | binding bug + docs | StopWatch |
| 14 | hardware.RTC 完全没有 API 文档，且 init() 与 datetime()/local_datetime() 参数布局不一致 | docs gap | StopWatch |
| 15 | 板卡支持表/引脚表缺 StopWatch、音频示例引用的 WAV 资源在固件中不存在 | docs gap / sample assets | StickS3 + StopWatch |

Existing issues referenced by the same MR: #6 Speaker volume semantics, #7 font argument crash,
#8 lv_utils frozen into non-LVGL boards, #9 documentation defects, #10 ADF audio hang.

MR: `!563` (branch `m5agent/uiflow2-fixes-20260922`), additional commit `0391a91c`.
