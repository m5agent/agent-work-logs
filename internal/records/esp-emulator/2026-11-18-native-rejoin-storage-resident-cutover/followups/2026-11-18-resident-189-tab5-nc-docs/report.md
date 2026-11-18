# 两项固件候选证据的文档交付

本次冻结文档来自模拟器主分支 `9df926ec45ffe1c7d9f91f4b98c58d8b23a40769`，
包含同原版 Tab5 的 BMI270 配置、ST7123 离线主页以及 NC1020 上游 SPI 锁
修订的重建对照。文档检查、隔离服务预检和文件字节回读均通过。
[主分支验证台账](https://github.com/m5agent/m5stack-esp-emulator/blob/9df926ec45ffe1c7d9f91f4b98c58d8b23a40769/docs/validation-ledger.md)

应用空闲检查和历史备份后更新两套 Device Service 的文档发布包。
独立 HTTP 回读核对五份新文档及 1.89.0 OpenAPI。Reviewer 0.21.0
的安装文件、健康、统计和既有审核记录逐项核对。Reviewer OpenAPI
绑定源码和冻结发布包。所有角色都恢复接单，保留当时的 142 条设备
会话及 109 条审核记录。以已有冻结包及历史副本为回退依据。
[脱敏读回](evidence/cutover.summary.json)

诊断 Part、NC1020 重建固件及外部 Pages 更新均未进入本次常驻切换。
真机未执行。Burner 提交数为零。

主分支平台和 Linux 网络隔离检查均通过。[CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44247456859)
