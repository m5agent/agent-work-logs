# UIFlow2 Web IDE 传输协议摘要

- 查询日期：2026-10-20
- 公开入口：`https://uiflow2.m5stack.com/`
- 当前 bundle：`main.b0b727896b9d5f52.js`
- Bundle SHA256：`064a9e8b851d597d3beb61df701df766f9ea5d7abdded87bbe557ebdc4a2796f`

从公开 bundle 可确认以下行为：

1. 固件烧录选择标准 Web Serial 端口：`navigator.serial.requestPort()`。
2. 使用 esptool/ESP loader 传输层。
3. 调试/运行终端使用 raw REPL 事务。
4. 下载程序时写入 `/flash/main.py`，随后设置 `boot_option=2` 并软复位。
5. 文件管理、读取、删除也通过 raw REPL 执行 MicroPython 片段。

结论：要达到真正的 UIFlow2 IDE 全链路兼容，核心是实现一个符合 Web Serial 语义的虚拟端口，
而不是实现私有 UIFlow2 协议。
