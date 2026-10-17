# M5 AI Operations 三套前端统一升级报告

## 背景

用户要求同时升级三个界面：

1. 硬件测试中心：`esp-flasher-by-esp32p4/center_server/web`
2. Agent 任务中心：`device-test-agent/frontend`
3. m5agent 统一看板：`m5agent-dashboard/backend/static`

目标是达到面向老板和访客的展览级观感，加入 M5Stack 元素与官方 Logo；机器人必须是完整实体形象，
并按工作状态切换 UI。`m5agent` 仅作为临时名称，定位是能承担多种工作的 AI 员工。

## 设计实现

### 统一视觉

- 石墨黑工作台、M5 蓝、青色数据信号和橙色告警色
- 官方 M5Stack 标志放在高对比品牌芯片中
- 卡片采用硬件模块接缝、编号、状态灯和仪表式数字
- 以信息层级替代大面积装饰：当前状态、资源、任务和事件优先
- 动效只用于呼吸、扫描、并行动画、数据扫光和入场，不影响信息读取

### 实体机器人

新增可复用的完整机器人 SVG，包含头部、屏幕、躯干、双臂、胸口模块、动力底座和状态灯。
状态机覆盖：

- `idle`：待机呼吸、慢速眨眼
- `thinking`：队列扫描
- `working`：屏幕扫描、双臂协作、底座灯加速
- `multi`：多 Agent 粒子场和更高频头部动作
- `attention`：红色告警脉冲和屏幕警示

统一看板从 snapshot 的 active_agents / active_tasks / warnings 派生状态；任务中心从运行中、
排队和待审批任务派生状态。

### 三套页面

- 看板：新增 command hero、AI employee bay、统一品牌头、硬件模块墙和展览式子页面。
- 硬件中心：保留全部 DOM ID/API/操作逻辑，只替换品牌头与视觉主题；节点卡继续显示状态、可用性、
  任务、串口和相机。
- 任务中心：保留认证、任务、审批、设备和管理逻辑；新增 M5 品牌头、登录视觉区、侧栏 AI 员工舱和
  顶栏状态胶囊。

## 验证

### 构建与测试

- `m5agent-dashboard`: `8 passed`
- `esp-flasher-by-esp32p4/center_server`: `95 passed`
- `device-test-agent/frontend`: `npm run build` PASS；`17 tests passed`

### 浏览器检查

使用 Playwright Chromium 访问以下页面：

- 看板：Overview / Hardware / Tasks / Agents / Services
- 硬件中心：Overview
- 任务中心：登录页和认证后的任务页

结果：

- 所有页面 HTTP/资源加载无 404
- 无浏览器 console error / page error
- 1440px 桌面宽度无横向溢出
- 390px 移动宽度无横向溢出
- 任务中心使用现有工程师 Token 完成真实登录并加载现有任务

### 截图 SHA256

```text
fd967bb067a274e3438d59c55ac4ad27040866aae9f3578c9d51f40c80a5d69b  dashboard-busy.png
eac2b9903c19fa11364652aaea2bcff1008bb24fb867c907749a7cd7023e651a  hardware-center.png
46a5d2d0b9295e00b37982b85951f6b632ebd40d66f84aad1773b7a0ac58537f  task-center-login.png
a68da09bd1922f3f42efcfcc37181e7c67e117a3500737834595d9206dd2059e  task-center-dashboard.png
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 三套前端构建通过；中心测试与前端测试通过 |
| transport | PASS | 浏览器真实请求三套本地服务，无失败资源请求 |
| device_response | NOT RUN | 本次没有发起硬件控制动作 |
| data_behavior | PASS | 页面展示实时 snapshot / overview / tasks 数据；忙碌态 demo 正确进入 ORCHESTRATING |
| visual_or_physical | PASS | 桌面与移动截图、登录后页面和无溢出检查通过 |
| delivery | PASS | 三套源码已提交；统一看板与硬件中心已推送内部 GitLab |

## 验证边界

未对所有表单、审批、OTA、串口、相机等写操作逐项点击，因为本次变更没有修改这些操作的 API 和
业务逻辑，且现有测试覆盖通过。真实硬件行为不属于本次 UI 改版验收范围。

## 风险与回滚

- 风险：视觉覆盖层可能影响极窄屏或旧浏览器；已检查 390px 和 Chromium。
- 风险：任务中心的构建产物需要重新构建容器镜像后生效；本次已重建 web 镜像并恢复现有环境配置。
- 回滚：分别回退三个提交即可恢复原视觉层；不涉及数据库迁移或硬件状态修改。
