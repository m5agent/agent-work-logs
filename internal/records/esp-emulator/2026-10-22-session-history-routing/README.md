# 虚拟设备会话历史与功能测试路由修复

- 日期：`2026-10-22`
- 结果：`PASS`（本次服务行为）；真机 `NOT RUN`
- 工作类型：`service_debug`
- 问题来源：内部用户反馈
- 源码版本：`m5stack-esp-emulator @ 10ad2198b735ff640cfa9d31aa525d3b55a5e63f`
- 关联源码：`firmware-review-service @ 8038f6687fecb7a1e5658ae6f4190ddc59821799`
- 环境：macOS 工作站、Device Service、StickS3 QEMU、参考 UIFlow2 镜像

## 结论

功能测试未出现在 Live Sessions，不是烧录或固件运行失败。实际原因是调用方直接运行了
低层 QEMU runner，没有创建 Device Service session；同时 Device Service 的会话索引原先只
存在于内存，服务重启后即使会话证据仍在磁盘上也不会重新出现。

本次修复增加原子化会话元数据与事件持久化，启动时恢复停止/失败历史；重启前仍在运行的
孤儿会话被明确标记为 `interrupted` 的失败历史。普通固件和 UIFlow 功能测试被明确路由到
Device Service，M5Burner 审查 Skill 不再承担通用功能测试。

## 关键证据

- 停止后的 StickS3 session 在服务重启后仍显示 `stopped`、`restored=true`；
- 最后一帧重启后仍可读取，为 `135 x 240` RGB PNG；
- 历史恢复不占活跃容量，容量保持 `0/12`；
- 平台测试 `77/77 PASS`，UI smoke PASS，目录与运行时覆盖检查 PASS；
- 企微桥接重启后加载“功能测试走 Device Service、不得直跑 QEMU”的路由约束。

## 文件

- `report.md`：根因、修复、验证与边界
- `run.json`：结构化记录
- `evidence/session-summary.json`：脱敏会话摘要
- `evidence/events.json`：恢复后的生命周期事件
- `evidence/restored-frame.png`：重启后读取的末帧
- `evidence/verification.txt`：测试与 UI 验证摘要

## 未覆盖项

- 未做真实硬件验证；本次结论仅覆盖本机 Device Service 与 QEMU 仿真链路。
- 不恢复活动 QEMU 进程本身；重启前仍在运行的会话只恢复为中断历史。
- 已发生的低层 direct-run 测试没有 session 身份，不能被无歧义地追溯为历史会话；后续调用
  统一走 Device Service。
