# Tab5 BMI270 常驻部署回读报告

## 背景

本次切换将已验证的 Tab5 BMI270 Part 修复应用到常驻工作台和审核设备服务。独立虚拟设备复验用原版 UIFlow2 v2.5.4 在 ST7123 上完成 8 KiB BMI270 初始化，并通过一次触摸从离线主页打开 I²C Scan。[独立复验源码](https://github.com/m5agent/m5stack-esp-emulator/tree/f7f6b53eed43257b21d9bec291088c8c5e2648f6)

## 部署范围

两套 Device Service 均使用 1.89.0 API，Reviewer 使用 0.21.0。切换后检查了 Reviewer worker、运行文件和 Device Service 角色匹配。[部署源码](https://github.com/m5agent/m5stack-esp-emulator/tree/13df3b8a7ab197df14f57d2ca8bc58919a7eb666)

| Part | 合格产物 SHA-256 |
| --- | --- |
| GT911 | `f80d7bbb35fdbd9a260832846b96b64e8bb04d88c9f548cdb2354218852e1286` |
| ST7123 | `6ecac188e0ebd7659b6af627c3f1fcf9c5143e2f36b5f9a4b8cb187468de14f3` |

两种 Part 均使用原有 1.1.0 P4 原生运行时。原版 UIFlow2 v2.5.4 的精确准入只绑定 ST7123，规范化镜像 SHA-256 为 `507f2aeeddfdd71357c019122cc76785b710ba24a4dc3adeb840d61c9ee8b1a7`。GT911 的 Part 已部署，原版 UIFlow2 的 DSI 面板识别缺口仍在。

## 执行与证据

切换后回读两个设备服务角色的版本、OpenAPI、文档、完整历史、可创建设备数和租约状态，再核对 Reviewer 的既有任务、worker 健康、冻结 API 工件和角色匹配。脱敏回执保留原始回执的字节数和哈希，并将服务连接信息替换为角色名。[脱敏部署回执](evidence/final-live-readback.summary.json)

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 最终源码的两个 CI 工作均成功。 [GitHub Actions](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44249549298) |
| transport | PASS | 两套 Device Service 的 OpenAPI 和文档字节匹配，均接受租约。Reviewer worker 就绪。 |
| device_response | PASS | 两种 Part 精确绑定和 ST7123 原版准入已回读。每套 Device Service 有 36 个目录设备，33 个可创建。 |
| data_behavior | PASS | 52 个工作台会话、90 个审核设备会话和 109 个 Reviewer 任务的历史均保持一致。 |
| delivery | PASS | 切换回执为 `LIVE_VERIFIED`，活动会话及租约均为零。2,178 个浏览器静态资源已回读。 |
| visual_or_physical | NOT RUN | 固件渲染和触摸由独立虚拟设备复验验证。 |

## 验证边界与回滚

本次验收没有在常驻服务发起额外来宾、联网、云端配对或 Burner 提交。如需回滚，按常驻切换流程，先排空活动租约，再恢复上一版本并核对角色、API、文档和历史。本轮未执行恢复试验。
