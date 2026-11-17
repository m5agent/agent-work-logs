# Device Service 1.84 与 Reviewer 0.16 常驻切换

本次范围为工作台和审核后端两套 Device Service，以及 Firmware Reviewer。切换前两个后端均返回 API `1.82.0` 并接受租约，活动会话和租约均为 0。Reviewer 健康，100 条任务均已终止。 [切换前有界摘要](evidence/pre-cutover.summary.json)

- 候选 Device Service API 为 `1.84.0`，源码 `929dbf749e4a8ecd6c469fce8aea44120febd03f`。候选 Reviewer 合约为 `0.16.0`，源码 `5807a7890aca0a6a0cdb2dcc399e96599114786a`。
- 切换前冻结可回滚版本和状态，以同一服务角色的旧进程与监听同时退出为启动条件。验收需回读工作台、审核后端版本和资产，以及审核 worker、会话和任务历史。
- 本次切换通过。工作台、审核后端会话历史逐项一致，分别保留 52、89 条；Reviewer 保留 100 条任务，历史内容和安装文件回读一致。两个 worker 均重新接受租约，活动会话和租约为 0。浏览器静态清单与前一版字节相同，包含 2,178 项。本次未触发回滚，也未提交 Burner。未执行 Pages 更新。 [切换后有界摘要](evidence/resident-live-readback.summary.json)

隔离虚拟设备结果随 [发布包证据](../../../../../../records/esp-emulator/2026-11-18-tab5-identity-dial-media-review/followups/2026-11-18-tab5-release-package-readback/README.md) 留档。
