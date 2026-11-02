# Dragon Detector 0.14.0 审查报告

## 背景

用户询问为什么 `Adult Mode (18+)` 被直接判为人工复核，以及内容不确定时能否先跑模拟器。

原始流程存在两个问题：

1. 内容审查只基于 M5Burner 元数据，字段没有解释 Adult Mode 的真实功能；
2. Codex 返回 `MANUAL` 后服务立即结束，跳过了本可执行的静态检查和虚拟设备测试。

## 内容语义复核

公开发布说明：

- `https://valleytech-dragon-detector.pages.dev/guides/RELEASE-0.14.0.html`
- `https://valleytech-dragon-detector.pages.dev/guides/ADULT-MODE.html`

明确说明 Adult Mode 是默认关闭的被动 BLE 候选匹配，不配对、不连接、不控制设备，
也不产生色情媒体或性行为内容。因此内容审查改为 `PASS`，同时在结论中要求发布者补充
M5Burner 描述，避免“Adult”一词造成歧义。

这属于业务描述清晰度问题，不是自动化无法判断的问题；对无法从公开来源确认的歧义，
仍保留 `MANUAL`，但会继续执行安全的模拟器测试。

## 流程修正

- `content=FAIL`：立即停止，不执行；
- `content=MANUAL`：继续静态检查和隔离虚拟设备测试，最终仍不得 `passed=true`；
- `Adult/18+` 等歧义词允许只读公开同源页面确认语义；
- 内容审查输入增加精确相关段落，避免把整站正文全部塞给模型；
- 新增 `DIAL -> dial` 设备映射；
- 模拟器在串口/画面前退出时标为 `E_SIM_BOOT_UNCERTAIN`，不自动归因固件；
- stderr 明确为 `unsupported machine type` 时标为
  `E_EMULATOR_MACHINE_UNAVAILABLE`，固件结论固定 `NOT EVALUATED`。

## 执行结果

| 检查 | 结果 | 依据 |
| --- | --- | --- |
| 内容审查 | PASS | 发布说明确认默认关闭、被动 BLE、无连接控制、无色情媒体 |
| 源文件完整性 | PASS | size `8388608`；SHA-256 与服务端声明一致 |
| 静态镜像 | PASS | ESP32-S3FN8；app0 有效；app1 为空槽 |
| 虚拟设备会话 | FAIL（模拟器） | QEMU machine `m5dial` 不存在 |
| 固件启动/UI/输入 | NOT EVALUATED | 模拟器未启动 |
| Burner 提交 | NOT RUN | dry-run |

## 模拟器优化建议

1. 设备目录的 `backend_ready` 必须同时校验 QEMU `-machine help` 中是否存在该 machine；
2. 或为 Dial/K130 补齐 `m5dial` QEMU machine 后再标记 `creatable=true`；
3. Device Service 创建会话前应快速探测 machine，返回
   `emulator_machine_unavailable`，而不是等待 60 秒 QMP 超时；
4. 会话错误应包含 `failure_domain=emulator|firmware|transport`，避免审查服务误判。

## 验证边界

- 没有物理 Dial；
- 虚拟 Dial machine 不存在，固件未实际执行；
- 静态分析不等于恶意软件检测；
- 没有提交 Burner 状态。

## 风险与回滚

- 本轮仅使用公开来源、静态分析和隔离设备服务；
- 未修改 Burner 数据；
- 服务代码可回滚到 `223e11d` 之前，但这会重新引入 `MANUAL` 提前终止和模拟器误归因。
