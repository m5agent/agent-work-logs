# #238 原生目录能力与 StopWatch 托管复审

## CoreMatrix 网络能力

[PR #354](https://github.com/m5agent/m5stack-esp-emulator/pull/354) 在
`e4e612359989792031e8ccb9eee1cdeb6f12f1f6` 进入主分支，原生运行时为 `f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea`。此前目录允许 CoreMatrix
进入便携 STA 计划，但实际会话明确拒绝该机型。服务现在使用相同的芯片网络模型条件
计算能力和校验会话。原版 UIFlow2 源 SHA-256 `0bfbe5a4acb467d93a7ded2186a4f73adea37511869328b563c15ab73163a018`。

隔离候选、主服务和审查工作服务均返回 CoreMatrix、Tab5 和 Cardputer Zero 的
`network: unsupported`，Cardputer ADV 和 StickS3 仍提供 esp32sim review-sta。
同一 CoreMatrix 原版请求收到 HTTP 409 `network_not_supported`，无活动租约。
主服务普通 CoreMatrix 运行时仍为 esp32sim。StackChan watcher 省略 runtime 后
完成虚拟烧录、串口、帧、设备状态、快照差分、证据返回、停止及历史可读。
合并发布后，原版 Monster 复审的同来宾数据面及抓包隔离再次 PASS，零提交事件。

## StopWatch 原版与隔离

在审查包中恢复既有专用 StopWatch 绑定。另一个问题是通用审查租约 810 秒超出
两个受管工作节点的 600 秒上限，已认证的请求因此得到 `403 scope_denied`。
审查控制面遵守既有上限，原工作节点及其权限配置保持原样。非 StopWatch 的 Core2
原版控制在原 QEMU 节点完成四个方向滑移和运行观察。完整应用声明覆盖为独立结论。

已保存 StopWatch 源 `606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac`，NVS
`6e1f5296e41a7f2a3ed94e2898d030e10d259cb6d9e2f0fbef90d6f6c87974fd`。准确的专用 ARM64 解释器版本
是 `8ab86940e20a3c87e00faafc6e09aa1812146431`。同来宾按保存的画面检查与输入步骤进入设置，
记录 `Got IP`。原始抓包完整校验 SHA-256 后检测到 DISCOVER → OFFER → REQUEST → ACK，
外部地址数为零。设置联网 **PASS**。没有后续应用 TCP 或非 DHCP UDP 数据，后续应用协议 **NOT_USED**。
整体应用声明覆盖仍为 `E_CLAIM_COVERAGE_PARTIAL`。已保存会话正常停止且无租约。

其余 10 个原版复审批次抓包也完整解析。未检测到夹具之外的流量。该批次的 StopWatch
在修复绑定前未启动，补充结果见本报告。源镜像与保存描述均未修改，审查使用 shadow，
提交总开关、默认提交和自动提交全关。

本报告均为 **virtual-device validation**。真实 RF、外部应用对端和物理手机未执行。
[#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) 的全部板卡与应用结论另行核对。
