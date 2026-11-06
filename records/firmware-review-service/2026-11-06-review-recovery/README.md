# 固件审核服务自动恢复与功能声明修复

- 日期：`2026-11-06`
- 结果：`NOT RUN`（归档草稿；最终复审证据待回填）
- 工作类型：`code_change`、`service_debug`、`report`
- 问题来源：用户要求修复 AI 调用失败、离线固件网络误判和 A/B 按键漏测，并复审同一固件。
- 源码版本：审核服务 base `56bbe9f02efc38fe132bd844adae0199ac18dbc9`；修复 commit 待回填。
- 环境：Python 审核控制面、独立 Codex CLI 内容审查、ESP32-S3 StopWatch QEMU 虚拟设备。

## 结论

本记录区分审核服务执行异常、AI 实际内容判断和固件运行证据。修复目标是让配置与调用故障进入有限自动恢复，恢复耗尽后标记服务异常；离线声明与参考链接不触发网络验收；触摸、A 键、B 键独立执行并分别验收。本文为复审完成前的草稿，不能据此宣称已通过全部验收。

复审对象为 Grok Bot MultiFace · StopWatch 0.3.0，源 BIN SHA-256 为 `0b207ba2d2ba11907bb4a3bc58fb6cd2ecc0a8f0db8e847ac50969fded0d720a`。由于当前上游待审队列已无该版本，复审采用已有内容快照和同一已校验 BIN；这不代表重新取得当前待审版本，也不触发提交或发布。

## 关键证据

- 构建或运行：定向回归与语法检查结果待回填。
- 产物或部署：部署代码 SHA-256 与修复 commit 待回填。
- 虚拟设备执行：同一 BIN 的 `virtual-device validation` 结果待回填。
- 日志、画面或协议：AI 执行摘要、功能声明、逐输入结果和 framebuffer 摘要待回填；唯一任务和会话标识脱敏。

## 文件

- [report.md](report.md)：根因、修复范围、验证方法和边界。
- [run.json](run.json)：结构化记录与逐层状态。
- [evidence/README.md](evidence/README.md)：证据回填要求。
- `patches/`：修复 patch 待生成，不包含第三方固件二进制。
- `code/`：本次不额外复制工程；修复源码和回归用例随审核服务提交。

## 未覆盖项

- `hardware validation`：`NOT RUN`；本轮只执行虚拟设备路径。
- 物理 IMU 轴向、手感、射频、电气和真实设备帧率：`NOT RUN`。
- 恶意软件或木马检测：`NOT RUN`；静态字符串扫描仅作 `REVIEW`。
- 输入被接受及整帧变化不等于功能语义通过；A/B 的具体功能须由独立断言支撑。
- 当前复审、部署和交付结果待回填，草稿不应直接发布。
