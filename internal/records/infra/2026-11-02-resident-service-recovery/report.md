# m5agent 常驻服务恢复与服务状态判定修正报告

## 背景

- 来源：用户要求检查“常驻服务都启动了吗”，随后明确要求“都拉起来”。
- 现象：实时检查只得到 4/8 个业务服务在线；Agent 任务中心、虚拟设备中心、Host Broker
  和 Agent 日志采集器不可用。
- 目标：恢复缺失服务，保持其原有生命周期与权限边界，并以真实健康接口验证。

## 结论

- 状态：`PASS`
- 根因：
  1. Docker Desktop daemon 未运行，导致 Agent 任务中心 Compose 栈和 Host Broker 同时不可用。
  2. 虚拟设备中心的 detached screen 会话不存在。
  3. Agent 日志采集器在 Agent 任务中心不可用时持续以 exit 3 退出；API 恢复后执行成功。
  4. 看板把“周期性执行、成功后退出”的 LaunchAgent 误判为 down。
  5. `bridge-idle-restart` 是历史临时看护任务，其临时脚本已丢失，持续以 exit 127
     空转，不属于当前常驻服务。
- 改动范围：启动 Docker、项目 Compose 栈、Host Broker 与虚拟设备服务；修正看板周期任务状态判定；
  停用并备份失效的临时看护任务。

## 证据

### 服务恢复

- 使用项目自带服务生命周期入口启动 Agent 任务中心，API、Postgres、Redis、Worker、
  Model Gateway 和 Web 容器均进入运行态。
- Host Broker 以项目定义的 detached screen 生命周期启动，健康接口通过。
- 虚拟设备中心以 detached screen 生命周期启动，health 返回 `ok=true`，worker 为 `ready`。
- Agent 日志采集器在 API 恢复后以 exit 0 完成一次采集；其 900 秒周期计划保持加载。
- 历史临时 `bridge-idle-restart` LaunchAgent 已 bootout，plist 备份到本机停用目录。

### 代码修正

`m5agent-dashboard` 的 support-process adapter 现在区分：

- 常驻进程且存在 PID：`up`；
- 周期任务当前未运行但上次 exit 0：`up`，显示“等待下次运行”；
- 非零退出：`down`。

修正提交：`47f27cc`。新增确定性测试覆盖上述三种状态。

### 执行

- 环境：本机用户 GUI domain、Docker 29.8.0。
- 验证：项目健康入口、Dashboard 聚合快照、Compose 状态、LaunchAgent 状态、screen 会话。
- 回归：看板完整测试 `18 passed`；仅有现有 Starlette `httpx2` 弃用提示。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Dashboard Python 编译与完整测试通过 |
| transport | PASS | 七个业务 HTTP 健康入口均返回 200 |
| device_response | NOT RUN | 未创建虚拟设备 session，未执行 DUT 操作 |
| data_behavior | PASS | Compose 数据库/Redis health、Host Broker host 模式与虚拟 worker readiness 通过 |
| visual_or_physical | PASS | 看板实时快照显示 8/8 在线、0 warning |

## 验证边界

- 没有提交真实 Agent 任务，因此不证明任务执行、构建、设备控制和 Git 交付的完整业务链路。
- 没有执行物理设备烧录、复位、串口写入或应用级测试。
- 企业微信桥接仅验证进程与认证长连接，没有触发新的入站消息和回复。
- 硬件测试中心保持 4/5 节点在线；服务本身健康，缺 1 个在线节点。

## 风险与回滚

- 服务启动未修改业务凭据、权限策略或数据库结构。
- 看板代码回滚：回退提交 `47f27cc` 并重启看板 LaunchAgent。
- 虚拟设备中心与 Host Broker 可通过各自 detached screen 会话停止。
- 临时看护任务 plist 已保留为可恢复备份，未执行不可逆删除。
