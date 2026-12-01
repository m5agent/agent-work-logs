# #238 外部依赖判定与复审

[问题 #238](https://github.com/m5agent/m5stack-esp-emulator/issues/238)。这是 **virtual-device validation**，模拟器固定为
`f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea`，Device Service 源码固定为
`3e5d5122149da186362b557f4325e8bc2f95f9dd`。原版网络失败任务的镜像和描述快照均保持原样。
本记录以网络取证和不可提交终态为范围，完整 #238 验收为 PARTIAL。

原逻辑把明确无 review-sta 模型的机型和真正的数据面缺证都归到 `E_NETWORK_PARTIAL`。
Tab5 实测来宾的原始网络响应是 `DISABLED`。增加独立终态 `EXTERNAL_DEPENDENCY`，
保存具体能力和来源，已运行的网络夹具继续保存真实数据面和 pcap。
该终态 `passed=0`，自动和手动提交均被拒绝。

| 对照 | 修复前 | 修复后 |
| --- | --- | --- |
| Tab5 Overpass 能力对照（独立声明要求 Wi-Fi，原版镜像未改） | `DISABLED` / `E_NETWORK_PARTIAL` | `network_unsupported` / `EXTERNAL_DEPENDENCY` / `NOT_USED` |
| 原版玄机OS，真实手机配网 | `NOT_USED` / `E_INTERACTION_INPUT_UNSUPPORTED` | `phone_provisioning` / `EXTERNAL_DEPENDENCY` / `NOT_USED` |
| 原版 Monster，正向网络对照 | 同一来宾数据面、pcap 隔离 PASS | 同一来宾数据面、pcap 隔离 PASS |
| 数据面证据缺失（回归测试） | `E_NETWORK_PARTIAL` | `E_NETWORK_PARTIAL` |

Tab5 的原版源镜像 SHA-256 为 `22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe`。第一次隔离执行使用缺少缓存的开发目录，未启动来宾；
恢复已校验的原生运行包后复现并修正 `DISABLED` 映射。修复后的独立运行完成了有效观察，保留原始网络响应。
两次普通原版样本通过相同虚拟设备服务和保存快照接口复审。应用输入与声明覆盖仍按原证据判定。
系统 Python 3.9 与 Python 3.12 各通过 581 项测试。覆盖五种能力键、真正的网络 PARTIAL、自动提交和手动提交拒绝。

## 原任务逐项网络结果

| 序号 | 固件 | 原版复审，网络 / 审查错误码 | 判定修复后重跑，网络 / 审查错误码 |
| --- | --- | --- | --- |
| 1 | Monster for Cyberspace.online | PASS / `E_INTERACTION_INPUT_UNSUPPORTED` | PASS / `E_INTERACTION_INPUT_UNSUPPORTED` |
| 2 | 玄机OS | NOT_USED / `E_INTERACTION_INPUT_UNSUPPORTED` | NOT_USED / `E_EXTERNAL_DEPENDENCY` |
| 3 | SecTrustKey | NOT_USED / `E_INTERACTION_INPUT_UNSUPPORTED` | NOT RUN |
| 4 | SecTrustKey | NOT_USED / `E_INTERACTION_INPUT_UNSUPPORTED` | NOT RUN |
| 5 | Bruce CN | PASS / `E_CLAIM_COVERAGE_PARTIAL` | NOT RUN |
| 6 | CardOS-zh —— Cardputer ADV 中文小系统 | PASS / `E_INTERACTION_INPUT_UNSUPPORTED` | NOT RUN |
| 7 | CardOS-zh -中文操作系统（重发） | PASS / `E_INTERACTION_CLAIM_PARTIAL` | NOT RUN |
| 8 | StopWatch Demo Plus | NOT RUN / `E_LINUX_SNAPSHOT_UNAVAILABLE` | NOT RUN |
| 9 | META TV IR: Pocket TV Decoder & Universal Remote (Cardputer ADV) | PARTIAL / `E_INTERACTION_CLAIM_PARTIAL` | NOT RUN |
| 10 | FlipHack | NOT_USED / `E_NETWORK_PARTIAL` | NOT RUN |
| 11 | NucleoOS: desktop + offline AI for Cardputer & ADV | PASS / `E_INTERACTION_CLAIM_PARTIAL` | NOT RUN |

11 次原版复审均禁用提交，未出现 `worker_namespace_unavailable` 或 `board_not_advertised`。
StopWatch 专用工作节点仍有单独的审查代码接线缺口，隔离复审复现同一失败，未给其原版分配网络通过。
证据文件保留完整镜像哈希、运行时身份、实际网络状态、隔离和断言摘要，去除了端点、任务标识、声明原文及内部配置。
实际无线电、物理手机和 BadUSB 主机未执行。
