# 审查器前置 DSH 部署与交接门禁演练

## 合并与部署

功能分支 `51e12e108e03bf6c1c9ff8e41c9d538a231907a8` 通过合并提交进入 GitLab main，远端回读为 `66dcf570db1caefec5e481921e846618fad58b0b`。第一父提交是 `29685be6518deec9e8ab60803974b7db05a2570f`。在隔离检出中使用 `/usr/bin/python3`（3.9.6）及 Python 3.13.15 分别执行 `-m unittest discover -s tests -v`，各通过 659 项。分支差异通过 `git diff --check`。

待审查器空闲后执行 SQLite `.backup` 和 `integrity_check`，经 `git archive` 与 `rsync -a` 部署服务文件。现有配置已包含所需的 DSH 超时和提交状态限制。新进程通过健康和就绪探测。482 条任务、423 条批次、10,206 条已有事件逐行 SHA-256 一致。启动只新增 20 条 `session_recovery` 事件，原因均为 `session_binding_unconfirmed`，没有提交事件。部署通过，无回退。

## 同一待审版本的关联复审

两项依次通过审查服务 API 以 `submit=false`、`useAgentReview=true` 发起。审查前的一分钟负载分别为 5.35 和 6.30。两条新任务分别关联上一次任务，旧行 SHA-256 在复审前后相同。两份预览返回 HTTP 200，`passed=false`，待审固件摘要匹配。完整预览保存于本机，归档保留摘要及字符数。

| 版本 | 新任务 / 前次任务 | DSH | 预览 | 门禁 |
| --- | --- | --- | --- | --- |
| Wifi_Rig_CTRL 4.20，M5Tough | `job-33cb528081bc` / `job-dfeb5ca5a659` | 真实提供方四块，360 条声明，29,948 输入 / 17,884 输出，65.26 秒，无 DSH 错误 | lint 通过，274 字符 | FAIL。唯一引文 `「Wi-Fi」` 是扫描分类标签 |
| idkOS 1.3.2，Cardputer | `job-e0758beab852` / `job-e7c259bf7229` | 一段缓存，30 条声明，0 输入 / 0 输出，记录时间 0 秒，无 DSH 错误 | lint 通过，581 字符 | PASS |

M5Tough 提取成功后以 `E_NO_SIM_PROFILE` 进入人工审核。预览把 `scanner_item=true` 的 Wi-Fi 分类标签放在引文位置。审查器在同一条真实预览中漏报了门禁列出的孤立关键词缺陷。

Cardputer 虚拟设备验证使用 `esp32sim` 和 `review-sta`，观测 74.81 秒，串口 990 字节。已接收 `Fn+S`，画面未变，未观察到 STA 活动，结果为 `E_NETWORK_PARTIAL`。会话已停止，证据 ZIP 完整性及 SHA-256 回读通过。此观测覆盖启动、输入与网络数据面状态。两项均未进行物理设备验证，M5Tough 无虚拟固件执行。

## 启动安全与交付界限

只读扫描 484 条任务。327 条为 `manual_review`，其中 163 条未请求提交，其余 164 条在截止时间前结束。无任务进入 lint 门禁。启动和启动恢复均无自动交接调用点，启动前无活跃任务或租约，20 条恢复记录归属主测试后端。

保留 `submit_enabled=false`、`submit_by_default=false`、`auto_submit=false`，范围仍为 `["manual_review"]`，截止时间及 48 小时上限未变。M5Tough 的门禁结果阻止启用。Burner 交接和启用后的 30 分钟监控均为 NOT RUN。部署前备份水位之后没有提交或领取失败事件。
