# ESP Emulator 常驻审核切换

- 日期：`2026-11-16`
- 结果：`PASS`
- 工作类型：`service_debug`
- 问题来源：[切换前版本核查](../../report.md)
- 源码版本：`m5stack-esp-emulator @ 98bd8ea359b1003f71919d7ba17e8a3c8a8b72be`；`firmware-review-service @ 46529f185b3ba7e4e86c3f5632ca2b40860b3fe9`
- 环境：macOS 本机工作台、审核 Device Service 和审核控制面

## 结论

三项常驻服务完成切换，正式 API、文档和历史回读通过。同一版本在禁用提交的隔离环境重放四个原版快照，分类回归通过。

## 关键证据

- 构建或运行：两套 Device Service 均使用固定的 Xtensa 和 C6 运行时。
- 产物或部署：正式入口已匹配部署版本，浏览器清单与已验证旧版字节一致。
- 实机或服务执行：会话历史 41 和 92 条，审核任务 75 条，数据库备份均通过完整性检查。
- 日志、测量或协议：实际 HTTP 回读匹配 OpenAPI 和文档；隔离原版复验四例均返回预期分类，三个原生会话保留，测试服务退出。

## 文件

- [完整报告](report.md)
- [结构化记录](run.json)
- [脱敏部署证据](evidence/deployment-summary.json)
- 补丁与复现工程不适用，本次复用已合并的源码和已验证的运行时。

## 未覆盖项

联网声明与 CarPlay 匹配 ELF 缺口仍保留部分验证。浏览器 WASM 仅静态回读，浏览器 guest、物理设备和 Burner 提交未运行。
