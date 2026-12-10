# 评审报告：UIFlow2 云端 DoH 解析器回退（PR #456）

## 背景与目标

官方 UIFlow2 镜像在默认网络档位下，Device Service 用 HTTPS JSON DoH 查询
`uiflow2.m5stack.com` 的 A 记录，再用结果的公共 IPv4 与端口生成来宾出站授权。
旧实现只配置一个解析器：该端点间歇不可达时，整条云授权链失败。PR #456 把解析器
配置扩展为有序列表，在同一个五秒期限内分配剩余时间，并记录命中位置。

本次任务是独立评审、复测并在全部通过后合并，不做线上部署。

## 评审范围与方法

- 评审 diff：`b389de28..f3c379f6`（9 个文件：实现、测试、文档、OpenAPI、
  策略 JSON、API 清单摘要、生成快照、验证台账）。
- 阅读实现与调用链：解析器解析、期限计算、答案校验、会话启动时的一次性固定、
  运行时 `--net-allow` 下发、证据字段。
- 主机侧测量：默认列表与单解析器延迟、黑洞端点下的期限行为。
- 虚拟设备复测：独立 Device Service、官方 CoreS3 UIFlow2 v2.5.5、默认网络档位。

## 实现要点（行号为合并树 f3c379f6）

- `platform/tools/device_service_esp32sim.py:386`：`_cloud_dns_resolvers()` 读取
  `M5_ESP32SIM_UIFLOW_DNS_HTTPS` 或策略文件的 `resolver_https`。逗号列表、单个
  URL、空字符串（主机解析器）保持兼容；空项和首尾空白被忽略；空列表保持失败关闭。
- `platform/tools/device_service_esp32sim.py:400`：每个名称共用
  `CLOUD_DNS_DEADLINE_SECONDS`，每次尝试分得 `剩余时间 / 剩余候选数`，子进程在该
  切片超时被杀死并回收；切片还覆盖父进程的公共地址与网关路由检查。
- `platform/tools/device_service_esp32sim.py:516`：答案先去重，再要求数量上限、
  全部 `is_global`、排除组播和特殊网段；任何一个地址不满足就丢弃整份答案，不做部分固定。
  CNAME 链与 A 记录终态仍由子进程的 `_cloud_a_answers` 强制。
- `platform/tools/device_service_esp32sim.py:535`：每个名称只在第一次可用答案上固定，
  返回 `(grants, resolver_indices)`；序号是有效列表中的一基位置。
- `platform/tools/device_service.py:11594`：授予/撤销时用 `{**cloud, ...}` 保留
  `dns_resolver_indices`；`:11749` 在 `pending` 启动阶段写入序号。
- 文档与契约：`docs/device-service-api.md:207`、`:221`、`:243`；
  `docs/device-service.openapi.yaml:4709`（`Esp32SimCloudEgress` 为
  `additionalProperties: false`，新增可选字段）；API 清单哈希在
  `tests/uiflow2/api_sweep/inventory_api.source.json:6` 同步。

## 逐项检查结论

### 1. 校验语义

- 每个解析器的响应都走同一子进程路径：HTTPS JSON、`Status=0`、非截断、
  只接受查询名唯一 CNAME 链终态的 A 集合。
- 公共地址、特殊/私有/回环/链路本地/元数据地址与网关路由检查在父进程统一执行；
  一份答案中混入私有地址会让整份答案作废，不会只固定公共部分。
- 某个解析器返回不可用答案时，查询继续到下一个解析器。评审认为这是正确的：
  不可用答案从未参与固定，失败关闭发生在“固定结果”而不是“尝试过程”；
  若因单个解析器污染就放弃整个名称，只会把可用性问题放大，且信任模型本就声明
  配置的解析器受信。文档明确写了“不可用答案移到下一个解析器”。
- 固定每个会话一次：`pin_cloud_egress` 只在启动阶段调用一次，结果保存在
  `network_config` 并下发给运行时；来宾 DNS 只按固定结果回答。解析器与查询名
  都不能由来宾选择（来宾给出其他名称时得到 NXDOMAIN）。

### 2. 期限

- 真实五秒上限实测（主机侧，`external_route` 以固定谓词替代以隔离网络噪声）：
  - 三个黑洞端点：`5.005 s`，无授权，三个连接各在约 `1.62 s` 被关闭。
  - 黑洞 + Cloudflare + Alibaba：`1.877 s`，命中第 2 项。
  - 黑洞 ×2 + Alibaba：`3.437 s`，命中第 3 项。
- 解析器主机名解析、连接、TLS、响应读取都在子进程切片内；父进程在切片到期时
  杀死并回收子进程，因此一个挂起端点不能吃掉整个预算。
- 会话创建接口本身不阻塞（实测 0.16–0.30 s 返回），期限发生在启动线程内；
  来宾等待时间仍受五秒上限约束。

### 3. 默认顺序与本机延迟

- 单解析器 5 次（服务自身代码路径）：Google `0.218–0.286 s`、Cloudflare
  `0.215–0.232 s`、Alibaba `0.100–0.121 s`，均返回 `104.208.113.224`。
- 默认三项列表 5 次：`0.228`、`0.231`、`0.231`、`0.243`、`0.247 s`，均为序号 1。
- 另外用 `curl` 对 `dns.google` 连续 40 次探测全部成功（`0.13–0.28 s`），未复现
  早间的间歇 TLS 超时；历史记录中的不可达现象仍以黑洞用例覆盖。
- 结论：不调整默认顺序。顺序只影响一次会话启动的数百毫秒到约 1.6 秒（首项挂起时），
  切片保证后续候选仍能在五秒内完成；线上两台常驻服务本就把环境变量覆盖为
  单个 `https://dns.alidns.com/resolve`，单 URL 兼容性已由实现与单测确认。

### 4. 默认顺序与兼容性

- 策略文件接受数组；`M5_ESP32SIM_UIFLOW_DNS_HTTPS` 单 URL 仍解析为一项，
  证据序号为 1；空字符串仍是主机解析器且不写序号。
- 运行时不接收解析器地址，只接收固定的 `name,address,protocol,port` 与未解析名称。

## 虚拟设备复测

环境：独立 Device Service、CoreS3 官方 UIFlow2 v2.5.5。原始 BIN
`60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833`，导入后的
规范镜像 `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`；
esp32sim 提交 `7dfcf70e49b823fc0df33ba2ea5f3861b94b54bf`、二进制
`5c3d56f00fbde26c839a71464c3677d187e1b8bb610809a4085f8dac7081008e`、ROM
`c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。

| 用例 | 解析器输入 | 云端授权 | 来宾串口（脱敏） | 证据 ZIP |
| --- | --- | --- | --- | --- |
| 默认列表 | 策略文件三项 | `granted`，序号 1 | `DOH_WIFI True`、`DOH_DNS_A 1`、`DOH_MQTT_REPLY 20020005` | 17,314 B |
| 首项黑洞 | 黑洞 + Alibaba | `granted`，序号 2；黑洞连接 `2.449 s` 关闭 | 同上 | 17,300 B |
| 全部黑洞 | 黑洞 + 黑洞 | `denied/dns_unavailable`，0 授权；连接 `2.448/2.444 s` 关闭 | `DOH_WIFI True`、`DOH_DNS_ERROR -202` | 17,230 B |
| 三项默认顺序 | 黑洞 + Cloudflare + Alibaba | `granted`，序号 2；黑洞连接 `1.612 s` 关闭 | 同默认 | 17,312 B |

四个用例的 `network` 均为 `mode=allowlist`、`status=CONFIGURED`，授权为
`uiflow2.m5stack.com:80` 与 `:1883`；证据 ZIP 的 `manifest.session.cloud_egress`
与会话 API 一致。ZIP 只保留在本机缓存，不随记录发布。

## 回归

- `PYTHONPATH=platform/tools:<runtime python> python3 -m unittest discover -s platform/tests -p 'test_*.py'`：
  2,687 项，`OK`，10 跳过，234.9 秒（Python 3.13.15；本机带齐可选依赖，
  与实现者环境的 11 个跳过相差一项环境相关跳过）。
- 受影响模块 `test_device_service_esp32sim.py`：57 项通过。
- `npm run --prefix platform/tests test:contracts`（Node 22.23.5）：38 项通过。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、
  `qemu_profiles.py --check`、`project_snapshot.py --check`：全部 OK。
- `git diff --check`：干净；`check_pr_scope.py --base origin/main --head HEAD`：
  PASS（9 个 blob）；`gh pr checks 456`：`platform-contracts` 与
  `network-namespace-policy` 两次运行均通过。

## 合并与清理

- 合并前 `origin/main` 仍为基线 `b389de28`，无需变基。
- 合并提交：`d8e29711aeb35050152cd6969711191523a6c081`（merge commit）。
- 清理：删除实现者与评审者工作树，删除已合并的本地分支；无遗留服务或来宾进程。

## 风险与回滚

- 未配置覆盖的部署从“一个受信解析器”变为“三个受信解析器”，信任集合变大；
  文档已声明配置的解析器受信，线上服务仍用单解析器覆盖。
- 有效答案若在网关检查阶段越过自身切片、但仍在总期限内，会被判为不可用并继续
  下一个候选；只在极端调度抖动下影响可用性，且失败关闭。本次测量未观察到。
- 回滚：整体回退该合并提交即可恢复单解析器行为；策略文件的数组与单 URL
  在新旧实现间不交叉部署。
