# PR #479 第六轮独立复核

复核对象为 [PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479) 的 `f9e106636103fafbd334844c94767b4425ff1aaf`。本轮改动以 `1f90fe6b003b8cee1dc93677b79484f2ac7c473b` 为基线。结论为阻止合并。普通 Session API 的授权边界由 [#480](https://github.com/m5agent/m5stack-esp-emulator/issues/480) 跟进。

## 发现

1. **P2 · 阻断**。发现原生服务别名时，启动保护使用稳定实例 ID，恢复请求却继续使用记录里的旧 URL。让旧地址失联后连接同实例别名，候选保持单租约并输出 WASM 帧。租约终止后，从别名直接得到 `200 released` 且活动租约为零。界面重新连接别名仍报旧地址连接失败，保留一条记录并处于 `stop_pending`。当当前连接通过设备目录确认实例 ID 相同，使用该连接执行恢复和后续停止。保留收据实例匹配和所有权检查。[源码](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/platform/web/public.js#L1963-L1968)
2. **P2 · 阻断**。首次启动时实例 ID 文件直接独占打开。故障注入在创建正式文件后、写入前触发 SIGKILL，留下零字节文件。使用同一临时状态目录重启，服务报 `workbench instance identity unavailable` 并退出。应在状态目录锁内先写同目录临时文件，同步后原子发布完整 UUID，再同步目录。为迁移首次写入边界补充故障注入测试。[源码](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/platform/tools/device_service_create_recovery.py#L59-L75)
3. **P3 · 跟进**。准备和恢复接口对数组型实例 ID 返回 409。OpenAPI 声明该字段为 32 位小写十六进制字符串，409 用于实例不匹配。应先校验类型及格式，畸形字段返回 400，将 409 留给格式正确的其他实例 ID。[实现](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/platform/tools/device_service.py#L13371-L13378) · [OpenAPI](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/docs/device-service.openapi.yaml#L2114-L2150)
4. **P3 · 跟进**。OpenAPI 对工作台操作继承全局 Bearer 声明。无凭据配置下，文档描述的 capability 模式实测准备接口返回 201、恢复返回 200。显式描述该模式、配置凭据时的 401 行为，以及共用恢复操作里的 Reviewer 分支要求。[OpenAPI](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/docs/device-service.openapi.yaml#L70) · [处理器](https://github.com/m5agent/m5stack-esp-emulator/blob/f9e106636103fafbd334844c94767b4425ff1aaf/platform/tools/serve.py#L1296-L1312)

## Virtual-device validation

使用独立状态目录、凭据和 Chromium 上下文。通过同源测试网关制造同实例双地址、首个创建响应延迟、HTML 502。用浏览器初始化脚本仅改变页面的 `Date.now()`，用候选服务的信号重载功能轮换凭据。服务迁移使用自己启动、停止的上一轮状态副本。

| 场景 | 基线 | 候选 |
| --- | --- | --- |
| 首次启动，时钟 +1 小时 | POST 400，校时后记录仍保留 | 一次 POST 202，原生租约成立 |
| 首次启动，时钟 −1 小时 | POST 410，恢复后清除记录 | 一次 POST 202，原生租约成立 |
| 旧地址离线，同实例别名在线 | 两个活动原生租约 | 一个原生租约，别名没有原生创建请求，WASM 正常出帧。释放后仍滞留记录 |
| 凭据轮换 | 旧凭据 401，归零后记录仍保留 | 新凭据查询活跃绑定得到 `pending`，无 Session ID。原租约仍活跃且新凭据不能以该 ticket 创建。停止后得到 `released`，工作台清除记录 |
| 干净迁移 | 旧状态无实例 ID | 首次生成 UUIDv4，重启 ID 和文件 mtime 不变，独立目录 ID 不同 |

Chain Captain 官方 UIFlow2 v2.5.5 的原生 Auto 路径实测 DHCP ACK 为 1、DNS 响应为 2、NTP 响应为 1，屏幕显示 `Wi-Fi Connected` 和 `Service Online`。串口出现 `ESP-ROM:esp32s3-20210327`。原生与 WASM 各自的运行时、固件和证据哈希见[脱敏摘要](evidence/summary.json)。停止前导出同会话证据 ZIP，按 `purge=0` 释放租约。

Opener 子页带着复制的待恢复记录得到 `pending`，原标签页继续持有同一条活动租约。并发上限返回 HTTP 429。显式浏览器模式、HTML 502、SIGSTOP 和 SIGKILL 四项均产生 WASM 帧、没有请求原生创建，停止后对应 Dedicated Worker 数量由 1 变为 0。

Bearer 模式对缺失凭据的 prepare、reconcile、create 均返回 401。跨凭据查询活跃绑定返回空 Session ID，未移除租约。重复 JSON 字段、非对象请求、额外字段、错误 ticket 和非布尔恢复开关均得到 400。

## 集成与合同

`git merge-tree --write-tree` 对比 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478) 的 `6673beba5fdd83d7a53880c90b8387a2589e3896` 返回 1，共两处冲突。合并 `public.js` 的 Unit 目录错误分支时保留服务不可达后的降级和 picker 错误提示。合并源文件后重生成 `docs/project-snapshot.md` 的统计。合并树未落盘到工作区。

Node 22.23.5 的 39 项浏览器合同通过。受影响的 Python 模块运行 266 项，265 通过，1 跳过。四个生成验证器、OpenAPI 指纹、分支范围及差异检查通过。[候选 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48936058426) 两项通过。

物理硬件、全量 guest 矩阵和常驻服务部署均为 **NOT RUN**。测试结束关闭浏览器和候选服务、回收临时工作树与文件。本轮复核只交付发现和验证记录。
