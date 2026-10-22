# M5Stack Web Design Skill 全服务改版报告

- 日期：2026-10-22（Asia/Shanghai）
- 设计基线：`m5stack-web-design` skill，官网快照 `f63985c`，核对于 2026-10-22
- 工作类型：跨仓库前端视觉迁移与宣传材料生成

## 1. 范围与目标

目标是用同一套 M5Stack 官方 Web 语言覆盖本机 M5Stack 自有服务，在不改变业务接口、操作流程和安全边界的前提下，
改善品牌一致性、信息层级、响应式和可访问性，并保留真实 Before / After 证据用于宣传。

覆盖服务：

1. M5 AI Operations 统一看板；
2. Hardware Test Center；
3. Virtual Device Center；
4. Firmware Review；
5. Agent Task Center。

OpenViking Studio 是上游第三方产品，不纳入品牌化改写。WeCom Bridge、Host Broker 等没有独立 Web UI。

## 2. 设计系统落地

按 skill 的迁移顺序执行：

1. 引入官方 token：颜色、字体、圆角、动效、容器和间距；
2. 替换页面主表面和组件：白色卡片、浅灰分区、蓝色标题、胶囊按钮；
3. 调整页面布局：产品密度 1280–1320px、56/64px 顶栏、黑色页脚；
4. 统一状态颜色和可访问性：绿色正常、黄色等待、红色错误、focus-visible；
5. 对 3D/串口/设备画面等机器内容保留必要的深色视区，不把黑色扩散为页面主题。

## 3. 各服务改动

### M5 AI Operations

- 重写页面外壳为白底 M5 产品系统；
- 导航改为蓝色下划线当前态；
- 机器人保留为 AI 员工状态实体，置于浅灰设备舞台；
- KPI、设备、虚拟容量、Agent、服务和 Review Lane 使用统一卡片层级；
- 新增 `/web-design/` 案例页入口，展示五组真实 Before / After。

### Hardware Test Center

- 保留 PoE 状态矩阵、DTA/OTA/治理视图和全部控制逻辑；
- 将原玻璃拟态替换为白色面板、蓝色标题、胶囊操作；
- 串口和相机保留深色机器视区；
- 增加黑色品牌页脚。

### Virtual Device Center

- 增加官方 logo 与 M5 token 层；
- 设备目录、3D 舞台、Inspector、Session 页面统一为白底产品界面；
- 设备内部 3D 外壳与渲染层保持原有实现；
- 修复品牌层与设备页脚本加载顺序，保留 14 设备目录与 3D 交互。

### Firmware Review

- 原深色 header + 通用表格改为 M5 品质门界面；
- 六项 KPI、待审表、任务表、批次表和详情弹窗统一视觉；
- 保留 `SIM_VERIFIED ≠ hardware PASS` 安全文案；
- 增加 token 和 logo 的只读静态资源路由。

### Agent Task Center

- 登录页改为白底、左侧 AI 员工舞台、右侧安全登录卡；
- 登录后工作台改为白色侧栏与内容区、蓝色当前导航和胶囊操作；
- 保留 Token 登录、任务创建、审批、对话、设备和访问控制逻辑；
- Docker Compose 实际重新构建并部署 web 容器。

  构建过程中首次未加载 `.env.local`，API 容器短暂启动失败；随后使用项目原环境文件恢复全部依赖，API/DB/Worker/Web
  均恢复 healthy，未发现数据丢失。

## 4. 验证

```text
Dashboard tests:             15 passed
Hardware Center tests:       95 passed
Virtual Python tests:        75 passed
Virtual UI integration:      passed
Agent TypeScript:            passed
Agent tests:                 17 passed
Firmware syntax/static:      passed
Responsive checks:           20 / 20 passed
Browser console errors:      none
```

响应式覆盖：

- 1440 × 900
- 1024 × 900
- 768 × 900
- 390 × 844

所有服务均无横向滚动。

## 5. Before / After 材料

- 原始截图：`docs/web-optimization/before/`
- 改后截图：`docs/web-optimization/after/`
- 对比页：`docs/web-optimization/index.html`
- 对比长图：`docs/web-optimization/comparison.png`
- Dashboard 在线浏览：`/web-design/`

审计数字见 `evidence/audit-summary.md`。Dashboard 的 token findings 从 201 降至 64，Hardware 从 242 降至 143，
Firmware 从 27 降至 12，Agent 从 290 降至 178。Virtual 的原始扫描包含未改写的 3D/WebGL 设备内部着色器与共享
token 文件，因此总数不代表页面外壳的品牌一致性；该页面以真实 UI 与功能测试验收。

## 6. 交付限制

- `device-test-agent` 当前 GitHub 仓库不属于 m5agent，推送 `m5agent/web-design` 返回 403；源码分支
  `60d8b07` 已保存在本机，补丁见 `patches/`。
- 没有执行硬件烧录、复位或供电操作；Hardware Center 的验证层级是 Web 前端、既有测试和实际运行页面。
- OpenViking Studio 未改写。

## 7. 回滚

- Dashboard：回退 `dc55f5c` 并重启 LaunchAgent。
- Hardware Center：回退 `6919f85` 并重启 LaunchAgent。
- Virtual Device Center：回退 `2f3b501` 所在两个提交并重启虚拟设备服务。
- Firmware Review：回退 `7f2473c` 并重启 LaunchAgent。
- Agent Task Center：从 `m5agent/web-design` 撤销 `60d8b07`，或使用原镜像重建 web 容器。
