# #238 两个原版应用的网络范围

从启用 shadow 且禁用提交的审查服务读取已保存的原版结果，并验证固件 SHA-256、网络回执、此前完成的全流抓包审计及已保存帧。复核未创建新运行任务。本文引用的动态观测来自原版 virtual-device validation，源码和镜像字符串用于界定功能范围。两份保留回执的隔离结果均为 PASS，且没有夹具外流量。空抓包只用于隔离核对。 [前轮 11 份原版任务](https://github.com/m5agent/agent-work-logs/blob/373f3b98fe78152844286649be76b5cd1880d5d9/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-reviewer-external-dependencies/report.md)

## META TV IR 1.1.11

原镜像 SHA-256 为 `a4c465609d09150b5b77f1be52b1e91679bd73842672c8f2cf037b4a6eaa2c4d`。作者仓库提交 `c39ee6ecba6bd291b7a71226ac9fe92318039837` 提供了独立的扫描、显式 STA 入网和入网后电视发现流程。原镜像中匹配三个相关界面标记。作者仓库提供的镜像没有与这份保存镜像精确匹配，因此源码仅作交叉核对。

同一保留会话记录 11 个扫描 Probe Request，没有关联事件，DHCP 断言为 NOT_OBSERVED。OCR 核对三个不同帧确认 Wi-Fi 界面已出现，保留样本中未识别到结果列表或夹具 SSID。源码包含将扫描结果呈现给用户的逻辑。结果列表在该次会话中是否实际呈现仍未确认。STA 和数据面保留 PARTIAL。电视控制与红外功能为 EXTERNAL_DEPENDENCY，范围分别为 `tv_control_peer` 和 `infrared_target`。

## FlipHack 0.1.0

原镜像 SHA-256 为 `16fef3c3d7463d02c8db7d5f1b74f6be95b227a18952c1c071b646645a56e7d0`。作者仓库提交 `62ca043ca618b717bdd2491ccd03e10a1fc2166c` 的 Wi-Fi 模块包含 SoftAP 和收集登录凭据的门户。原镜像匹配门户界面标记和两个相关表单字段标记。该模块含 SoftAP 创建调用，STA 加入调用为零。对应源码变更为 `7d6c0206134c25659f9302e4b1367961842fd550`。驱动中的通用字符串和旧源码版本不足以把这个原版路径归为 `rf_attack`。

原会话没有观察到 STA 活动，网络窗口和数据面均为 NOT_USED。保留审查任务的总错误码是 `E_NETWORK_PARTIAL`。本次按功能范围标记门户为 EXTERNAL_DEPENDENCY（`credential_collection_portal`），该标记来自证据复核。门户行为未执行。

## 验收余项

当前复核只做在线读取、源码交叉核对及已有虚拟验证的证据检查。新的主动回放为 NOT RUN。META 的入网从属于随后自动发现目标的控制流程，FlipHack 的 Wi-Fi 功能是凭据收集门户。两个功能的主动路径未编排或执行。#238 保持开放，META 的 STA 仍缺少关联、租约和同来宾数据面。FlipHack 的范围标签未写入审查数据库。34 个机型的四组控制与完整抓包仍以此前的独立验收为据。 [逐板证据](https://github.com/m5agent/agent-work-logs/blob/3cf99c95f600ebe2e842107c8e39a759a8345047/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-board-controls/report.md)

审查服务、运行时与配置无改动，无需回滚。证据摘要移除了任务标识、实际输入、画面识别原文及服务配置，保留镜像、帧、网络回执和抓包的 SHA-256。
