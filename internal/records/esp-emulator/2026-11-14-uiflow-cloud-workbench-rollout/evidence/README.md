# 派生证据说明

- [deployment-summary.json](deployment-summary.json)：从固定部署清单、实际应用回执和只读完整性复查派生；记录手动入口更新、独立备份、限定实例变更及原始资料哈希。
- [resident-postdeploy-summary.json](resident-postdeploy-summary.json)：部署后独立审计的原字节副本；这是已脱敏摘要，不是原始设备日志。
- [resident-acceptance-summary.json](resident-acceptance-summary.json)：从严格网页验收结果提取的有界摘要，包括 34 项检查、固定产物身份、协议计数与 ZIP 完整性结果。

原始控制配置、页面、帧、ZIP、网络与会话资料不复制。其哈希和字节数用于授权环境中的私下回查；所有任务及会话只使用脱敏别名。配对成功、网页通过和云端长连接失败分别记录，后续通过不会覆盖已有失败。
