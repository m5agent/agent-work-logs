# ESP Emulator 常驻审核切换报告

## 背景

工作台、审核 Device Service 和审核控制面在切换前各自运行旧版本。用户已授权三项服务切换，并要求使用关闭 Burner 提交的环境复验。部署目标是更新源码和原生运行时，保留原有状态、审核配置和浏览器资源，确认正式入口与预期版本一致。此前观察见[切换前版本核查](../../report.md)。

## 执行

1. 切换前确认审核任务队列、两个 worker 的会话和租约空闲。执行四份 SQLite 在线备份，均通过完整性检查。
2. 先切换审核 Device Service 和审核控制面。对控制面仅更换已变化的应用入口。正式审核的配置没有改变。然后切换工作台。
3. 从正式入口核对健康、worker 状态、OpenAPI、文档和工作台浏览器清单。工作台同源配置及主页匹配，九项静态资源的 HTTP 摘要和类型核对通过，其中三项为 WASM。审核 Device Service 对无凭据的历史访问返回 HTTP 401。对比切换前后的审核任务、事件、批次完整行和原生会话标识、状态。通过正式接口抽查三条旧审核的证据清单与状态；两套 Device Service 各抽查两条历史会话，均可读取串口、有效 PNG 和通过 CRC 检查的证据 ZIP。
4. 复用正式部署的固定源码、QEMU、ROM、P4 诊断后端和审核解释器，在独立审核与 Device Service 上禁用提交。核对保存快照的 BIN SHA 和大小，通过审核的 HTTP retry 入口用保存快照模式重跑四例。任务终态、已有网络声明、实际串口、按键帧和截图响应记录在脱敏证据中。三个创建的会话均为停止状态，两个隔离测试进程已退出。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| transport | PASS | 两套正式 Device Service 的 OpenAPI 与候选源码一致，文档和浏览器静态资源回读匹配。 |
| device_response | PASS | 两个 worker 就绪，目录各有 36 款，33 款可创建。审核控制面健康。 |
| data_behavior | PASS | 工作台保留 41 条会话，审核 Device Service 保留 92 条会话；75 条审核任务、所有事件和批次完整行一致；三条历史证据清单各返回 23、5、5 项。 |
| delivery | PASS | 三个正式入口使用固定源码和运行时，原配置哈希不变。 |
| data_behavior | PASS | 四个原版快照按预期分类。错位镜像报 `E_STATIC`，创建零会话。 |
| visual_or_physical（原生虚拟设备） | PARTIAL | M5Apps 按键帧有 31,931 非黑像素，最终闲置帧全黑；Tiny Journal 最终帧 4,545 非黑像素，按键功能仍 PARTIAL。两例保留 `E_NETWORK_PARTIAL`。 |
| device_response（原生虚拟设备） | PARTIAL | CarPlay 约 60 秒串口观察，截图 15 次 HTTP 409，要求匹配 ELF。报告 `E_EVIDENCE_UNAVAILABLE`，仅有空帧占位。 |

切换使用的时点、运行时摘要和历史数量见[脱敏证据](evidence/deployment-summary.json)。摘要省略本机端点、凭据、进程及会话标识。

## 验证边界

联网声明与 CarPlay 匹配 ELF 缺口仍保留部分验证。浏览器 WASM 仅静态回读，浏览器 guest、物理设备和 Burner 提交未运行。

## 回滚依据

旧发布与控制面入口均已保留。需要回滚时，先核对队列及会话空闲，再按依赖顺序恢复旧版本并重查服务健康、API 和历史。常规版本回滚沿用现有状态；SQLite 备份用于状态损坏恢复。
