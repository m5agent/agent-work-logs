# 基础设施记录

| 日期 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- |
| 2026-11-13 | 本机磁盘回收：98% 满载到 30% | PARTIAL（A/B/C 三档完成，df 净释放 297.4 GiB，服务未中断；D 档与自动化 NOT RUN） | [查看](2026-11-13-host-disk-reclaim/) |
| 2026-11-02 | m5agent 常驻服务恢复与服务状态判定修正 | PASS（8/8 在线；看板 18 tests；未提交真实任务/物理设备操作） | [查看](2026-11-02-resident-service-recovery/) |
| 2026-10-22 | M5Stack Web Design Skill：五个自有 Web 服务统一改版 | PARTIAL（五服务上线与对比完成；Agent 仓库远端 403） | [查看](2026-10-22-m5stack-web-design-all-services/) |
| 2026-10-22 | m5agent 统一只读看板：虚拟设备中心与常驻固件审查接入 | PASS（双服务真实聚合 + 页面/响应式验证；未创建虚拟 session） | [查看](2026-10-22-virtual-device-and-firmware-review-dashboard/) |
| 2026-10-20 | Cardputer-ADV / StamPLC QEMU UIFlow2 显示与输入适配 | PASS（仿真首帧 + 键盘/按键；真机 NOT RUN） | [查看](2026-10-20-qemu-cardputer-stamplc/) |
| 2026-10-20 | QEMU 首批 ESP32-S3 多机型 UIFlow2 显示与输入适配 | PASS（仿真首帧 + 按键/触摸 + StopWatch 回归；真机 NOT RUN） | [查看](2026-10-20-qemu-first-s3-batch/) |
| 2026-10-20 | M5StopWatch-QEMU 与浏览器模拟器 UIFlow2 自动化对比 | PARTIAL（QEMU 自动化接口更强；UIFlow2 仅到 ROM，UserDemo 正常） | [查看](2026-10-20-qemu-vs-browser-uiflow2-automation/) |
| 2026-10-20 | 多主控模拟设备官方实物图与尺寸校准 | PASS（官方透明实物图默认展示、尺寸/重量/屏幕参数补齐；固件屏透视贴合未接） | [查看](2026-10-20-device-photo-shell-calibration/) |
| 2026-10-20 | 多主控模拟设备外壳真实化 | PASS（官方主图校准、14/14 页面回归；像素级工业复刻 PARTIAL） | [查看](2026-10-20-device-shell-realism/) |
| 2026-10-20 | 多主控 M5Stack 模拟设备平台 | PARTIAL（14 设备档案/UI、StopWatch 真实运行、C6/P4 启动实测；11 板显示适配待接入） | [查看](2026-10-20-multi-device-simulator-platform/) |
| 2026-10-20 | M5StopWatch-Emulator UIFlow2 全链路可行性调查 | PARTIAL（预览/REPL/16 MB 烧录通过；UIFlow2 板级 HAL 与 Web Serial 未接） | [查看](2026-10-20-m5stopwatch-emulator-uiflow2/) |
| 2026-10-19 | m5agent 统一只读看板：DOM 增量刷新与闪烁消除 | PASS（真实浏览器节点、滚动与展开状态保持） | [查看](2026-10-19-incremental-dashboard-refresh/) |
| 2026-10-19 | m5agent 统一只读看板：识别 Codex Desktop/TUI 进行中会话 | PASS（生命周期识别 + 实时快照 + 页面验证） | [查看](2026-10-19-active-agent-turn-detection/) |
| 2026-10-19 | OpenViking VLM 切换为 Codex 同款 deepseek-flash（embedding 不变） | PASS（配置切换 + 真实多模态调用；遗留网关端口问题已排障） | [查看](2026-10-19-openviking-vlm-switch-deepseek-flash/) |
| 2026-10-17 | m5agent 统一只读看板 | PASS（本机+局域网，8 tests，真实聚合） | [查看](2026-10-17-m5agent-dashboard/) |
| 2026-10-10 | build-esp-docker 仓库归档到内网 GitLab | PASS（23 tests、doctor、远端推送通过） | [查看](2026-10-10-build-esp-docker-archive/) |
| 2026-09-22 | Remotion 视频工具链就绪 | PASS（工程与渲染管线验证通过） | [查看](2026-09-22-remotion-video-toolchain/) |
| 2026-09-22 | 企业微信桥接媒体双向收发 + 视频工具链 | PASS（实现完成，入站实测待触发） | [查看](2026-09-22-wecom-bridge-media-bidirectional/) |
| 2026-09-22 | 企业微信桥接支持图片/文件消息 | PASS（媒体链路实测通过） | [查看](2026-09-22-wecom-bridge-media-messages/) |
| 2026-09-22 | 企业微信长任务无法送达的修复 | PASS | [查看](2026-09-22-wecom-long-task-delivery/) |
| 2026-09-18 | 企业微信桥接并发提到 10 与权限放开 | PASS | [查看](2026-09-18-wecom-bridge-full-access/) |
| 2026-09-18 | 企业微信桥接会话并发与能力边界 | PASS | [查看](2026-09-18-wecom-bridge-concurrency-and-capability/) |
| 2026-09-18 | 企业微信桥接服务沙箱网络修复 | PASS | [查看](2026-09-18-wecom-bridge-sandbox-network/) |
| 2026-09-18 | 公开首批记录与引用链接修复 | PASS | [查看](2026-09-18-public-record-and-permalink/) |
| 2026-09-18 | 工作记录改为任务流水线内发布 | PASS（端到端实测通过） | [查看](2026-09-18-worklog-publish-in-pipeline/) |
| 2026-09-18 | 工作记录分层与 agent 中心日志采集 | PASS（分层改造、公开仓库清理、采集器上线） | [查看](2026-09-18-worklog-layering-and-agent-center-collector/) |
| 2026-09-18 | 企业微信桥接服务访问控制调整与沙箱修复 | PASS（白名单移除、沙箱可写实测通过） | [查看](2026-09-18-wecom-bridge-access-control/) |
| 2026-09-18 | 企业微信智能机器人长连接接入 | PASS（长连接认证与收消息）；PARTIAL（端到端回复待复测） | [查看](2026-09-18-wecom-aibot-long-connection/) |
| 2026-09-18 | 企业微信机器人 Skill 安装与绑定 | PARTIAL（安装/绑定/出站 PASS；入站 NOT RUN） | [查看](2026-09-18-wecom-bot-binding/) |
| 2026-09-17 | M5Stack 仓库版图与 GitLab 权限基线 | PASS（可见性与权限实测）；PARTIAL（写权限仅抽样验证） | [查看](2026-09-17-repo-landscape-and-permissions/) |

## 说明

本目录记录不影响单一产品的平台级事实：仓库可见性、权限矩阵、服务可达性和工具链基线。
这类记录的价值在于给出一个明确时间点的可复核快照，避免后续协作依赖口头结论。
