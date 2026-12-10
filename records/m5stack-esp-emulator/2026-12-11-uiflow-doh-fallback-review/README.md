# Device Service UIFlow2 云端 DoH 解析器回退 独立评审与合并

- 日期：`2026-12-11`
- 结果：`PASS`（虚拟设备验证 + 代码评审）
- 工作类型：`pr_review`
- 问题来源：[PR #456](https://github.com/m5agent/m5stack-esp-emulator/pull/456)
- 源码版本：`m5stack-esp-emulator @ f3c379f6`，合并提交 `d8e29711`
- 环境：macOS arm64、独立本机 Device Service（回环端口未公开）、esp32sim `7dfcf70e`

## 结论

评审通过并合并。云端名称解析现在按配置顺序尝试多个 HTTPS JSON 解析器，在一个
五秒期限的剩余时间内均分候选；首项挂起最多消耗其切片，后续解析器仍能给出可用答案。
四个虚拟设备用例复现了默认列表、首项黑洞、全部黑洞和三项默认顺序，授权状态、
解析器序号和来宾串口均符合预期。未发现需要阻止合并的缺陷；默认顺序按本机测量保持
Google、Cloudflare、Alibaba 不变。

## 关键证据

- 评审对象：`platform/tools/device_service_esp32sim.py`（解析器列表、期限切片、
  校验与证据序号）、`platform/tools/device_service.py`（会话记录与授予/撤销时的字段保全）。
- 期限测量（真实五秒上限）：三个挂起端点合计 `5.005 s` 且无授权；首项挂起时
  `1.877 s` 命中第 2 项；前两项挂起时 `3.437 s` 命中第 3 项。
- 默认顺序：本机五个默认列表运行均 `0.228–0.247 s` 命中第 1 项；单解析器五次的
  服务路径耗时为 Google `0.218–0.286 s`、Cloudflare `0.215–0.232 s`、Alibaba
  `0.100–0.121 s`。
- 虚拟设备（CoreS3 官方 UIFlow2 v2.5.5，原始 BIN `60441fe0…`，导入镜像
  `9867ac7f…`）：默认列表 `granted` 序号 1、`DOH_MQTT_REPLY 20020005`；首项黑洞
  `granted` 序号 2；全部黑洞 `denied/dns_unavailable`、来宾 `DOH_DNS_ERROR -202`。
- 回归：平台套件 2,687 项通过（10 跳过）、Node 契约 38 项、四个仓库校验器、
  `git diff --check`、`check_pr_scope.py` 与 PR 检查全部通过。

## 文件

- `report.md`：完整评审、测量、复测与合并记录
- `run.json`：结构化记录
- `evidence/summary.json`：延迟测量、四个虚拟设备用例和回归结果的有界摘要

## 未覆盖项

- 物理硬件、RF/功耗/时序：未运行；本次改动只影响主机侧 DoH 查询。
- 账号配对与云端下发：未运行；MQTT 探针使用匿名 CONNECT（`0x05` 拒绝回包）。
- 浏览器 WASM 通道：未运行；与主机侧解析无关。
- 线上部署与 cutover：按任务要求未执行。
- 变基：不需要；合并时 `origin/main` 仍等于 PR 基线 `b389de28`。
