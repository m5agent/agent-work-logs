# 本机 Web 服务实际目录对账

- 日期：`2026-11-05`
- 结果：`PASS`（实际HTTP静态资产与只读页面；guest/后端新行为NOT RUN）。
- 工作类型：`service_debug`、`report`。
- 来源：用户复报实际服务的精确页面仍为旧 UI；没有新公开 Issue 或产品代码变更。
- 源码：实际 serving checkout 从 `b41eba70eb61f7ddc5c41e0b981341064f9d1d1f` 快进到已验 `082fffafd124800564d11c82b56cc4ecbb2c503d`。
- 环境：运行中的用户 Web 服务、只读 HTTP 资产回读与新的浏览器页面；无 guest 运行。

## 结论

上次只核对并更新了主源码目录，没有核对运行进程的实际工作目录和原页面 HTTP 字节，完成判定不足。
这次确认服务来自另一份干净的旧版本 checkout，保持原进程不停止、不重启，将真正 serving tree 快进到已验版本。
实际页面的 HTML、主脚本、编程 adapter 与 Unit 装配模块现与已验源码逐字一致。
进程身份、启动时间、命令、日志和子进程连续性均保留。全新浏览器确认新标题/主句、可见编辑器、8个Unit选择器及已有会话区，
page errors/API writes均为空，没有guest启动；浏览器已关闭。

## 文件

- [report.md](report.md)：原因、操作边界与验收限制。
- [run.json](run.json)：结构化状态。
- [reconciliation-summary.json](evidence/reconciliation-summary.json)：脱敏进程/目录连续性、前后HTTP身份与公开措辞审查。
- [browser-readonly-summary.json](evidence/browser-readonly-summary.json)：原服务实际页面的全新只读浏览器结果。
- patches/、code/：不适用；未增加产品代码或改动服务配置文件。

## 未覆盖项

未重跑 native/browser guest、固件或 CI；没有将静态页面回读转授为已加载后端代码的新功能验收。
这是内部服务路径修正，不进入公开子集。
