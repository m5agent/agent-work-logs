# Tab5 PC 审查：运行资产缺失与 partial 模型归因

- 日期：`2026-11-02`
- 结果：`PARTIAL`
- 工作类型：`service_debug`
- 任务：`job-99cb0807b1c5`
- 固件：`Tab5 PC 1.3.0`
- 源 BIN SHA-256：`54db530a53600ca2a878d1b5bb5611dfdb8c7a7e0eae09d69fafebce098f3f02`
- 源 BIN 大小：`3,219,456` bytes
- 服务修复：内部 `firmware-review-service` commit `56bbe9f`

## 结论

第一次报错不是 Tab5 固件失败，而是当前 Device Service worktree 缺少 Tab5
后端声明的 C6 network-adapter image。补齐
`platform/.cache/firmware/tab5-c6/network_adapter-v2.12.6.bin` 后，设备目录从
`backend_ready=false / creatable=false` 变为 `true / true`。

同一固件随后真实启动，但在应用日志和首帧前持续触发 P4 `Load access fault` 并
`Rebooting...`。Tab5 的 ESP32-P4 后端仍是 `peripheral_status=partial`，缺少
I2S/PCM、USB Host、SDIO、CSI 和控制器级 ST7123 等路径，因此当前证据无法把崩溃
归因给固件。审查服务已改为输出 `SIM_PARTIAL / E_SIM_MODEL_GAP`，不再误报固件
`FAIL`。

## 关键证据

- 缺失 runtime file：`platform/.cache/firmware/tab5-c6/network_adapter-v2.12.6.bin`
- 补齐文件 SHA-256：
  `38669a215f8b290ec53bbbaeda154a77c8ab276c5deeb6beb85248e95986d554`
- C6 image 自检：network-adapter `2.12.6`，ESP-Hosted MCU slave 启动成功
- P4 崩溃：Core 1 `Load access fault`，重复 MEPC `0x401ecc8e`，
  MTVAL `0x38`
- 崩溃发生在应用日志/首帧前；公开源码在 `M5.begin()` 后先调用
  `audio_setup()`，而目录明确缺少 ES8388/ES7210 I2S/PCM
- 最终任务：`manual_review / SIM_PARTIAL / E_SIM_MODEL_GAP`

## 文件

- `report.md`：根因、两次执行和服务修复
- `run.json`：结构化记录
- `evidence/summary.json`：运行资产、固件、session 和崩溃摘要
- `evidence/serial-crash-summary.txt`：崩溃前后关键串口片段
- `patches/`：不适用；服务修复已进入 `56bbe9f`
- `code/`：不适用

## 未覆盖项

- 未完成 Tab5 的 I2S/PCM、USB Host、SDIO、CSI 或控制器级触摸建模。
- 未在物理 Tab5 上执行此固件。
- 未取得与该 BIN 完全匹配的应用 ELF，因此没有源码级 backtrace。
