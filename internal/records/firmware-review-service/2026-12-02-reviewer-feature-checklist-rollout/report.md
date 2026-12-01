# 审查器功能清单部署与自动交接门禁

## 合并与部署

功能分支 `5c155bbc88d8c704b995d03e7da0d8fc453de80a` 通过合并提交进入主分支，非强制推送后回读为 `477b1444b82c50a2660b689c64c5258f298a282b`，第一父提交为 `66dcf570db1caefec5e481921e846618fad58b0b`。在隔离检出中以 Python 3.9.6 和 3.13.15 执行 `python3 -m unittest discover -s tests`，各通过 664 项。合并差异通过 `git diff --check`。

等审查器空闲后执行 SQLite `.backup` 和 `integrity_check`，使用 `git archive` 和 `rsync -a` 安装服务文件。新进程通过健康与就绪检查，未新增配置项。486 条任务、426 条批次、10,293 条已有事件的逐行哈希全部吻合。启动新增 20 条 `session_recovery` 事件，均为 `session_binding_unconfirmed`。提交事件新增 0。部署通过，无回退。

## 待审版本关联复审

通过现有审查 API 依次以 `submit=false` 和 `useAgentReview=true` 发起两次复审。一分钟负载分别为 5.50 和 5.54。每一次都新建任务并关联前次任务，前次行哈希未变。两份预览返回 HTTP 200，`passed=false`，且匹配当前待审 BIN 摘要。完整预览在本机保留，归档有字符数和文本 SHA-256。

| 固件与设备 | 新任务 / 前次任务 | DSH | 预览与门禁 |
| --- | --- | --- | --- |
| Wifi_Rig_CTRL 4.20，M5Tough | `job-0f68ecb8d1df` / `job-33cb528081bc` | 四块均命中缓存，360 条声明，0 输入和 0 输出，0.201 秒，无 DSH 错误 | 716 字符，lint 通过，门禁 PASS |
| idkOS 1.3.2，Cardputer | `job-7e58c9a77bd9` / `job-e0758beab852` | 单块命中缓存，30 条声明，0 输入和 0 输出，记录时间 0 秒，无 DSH 错误 | 470 字符，lint 通过，门禁 FAIL |

M5Tough 预览明确写出 `E_NO_SIM_PROFILE` 对应的模拟器未运行说明，并列出九项包含完整引文的具体检查。本次未在 M5Tough 上运行固件。Cardputer 第 3 项把单词 `Weather` 当作引文，第 2 项把短语 `SSH client` 当作引文。两项都有可执行检查，但自动 lint 放过了门禁列出的缺陷。`public_quote()` 对预算内的文本过滤扫描词和截断标记，但没有要求引文为完整表述，随后 lint 仍返回空列表。该复现阻止启用自动交接。

Cardputer 虚拟设备验证使用 `esp32sim` 和 `review-sta`。观测 74.93 秒，采集串口 990 字节，接收 `Fn+S` 后画面未变。未观察到 STA 活动，最终状态为 `E_NETWORK_PARTIAL`，会话已停止。证据 ZIP 的 CRC 及摘要校验通过。物理设备验证未执行。

## 启动安全与最终状态

复审完毕后只读检查 488 条任务。331 条为 `manual_review`，其中 167 条未请求提交，其余 164 条在截止时间前完成。无候选进入 lint 门禁，无活跃任务或租约。启动恢复没有调用自动交接。部署备份水位以来，只有这两条演练任务，没有提交或领取失败事件。

`submit_enabled`、`submit_by_default`、`auto_submit` 均为 `false`。自动交接范围为 `manual_review`，截止时间和 48 小时上限未变。Burner 提交与启用后的 30 分钟观察均为 NOT RUN，未批准或发布固件。
