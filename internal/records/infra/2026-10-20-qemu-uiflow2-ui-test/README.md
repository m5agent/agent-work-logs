# M5StopWatch-QEMU：本地 UIFlow2 UI 交互测试

- 日期：`2026-10-20`
- 结果：`PASS`（本地 `main.py` 显示 + 触摸交互）
- 工作类型：`test`
- 前置记录：[`../2026-10-20-qemu-uiflow2-stopwatch-boot-fix/`](../2026-10-20-qemu-uiflow2-stopwatch-boot-fix/)
- 固件：官方 `UIFlow2-StopWatch-v2.5.3`，补零到 16 MiB
- 测试方式：只替换 `vfs` LittleFS 分区中的 `boot.py` / `main.py`

## 结论

官方 UIFlow2 运行时可以直接执行用户 `main.py`。测试脚本用 `M5.Display` 绘制标题、计数器和蓝色按钮，并用 `M5.Touch` 读取 QEMU 注入的触摸。一次触摸后：

- `touches: 0` → `touches: 1`
- 状态行变为 `BUTTON OK count=1`
- 触摸坐标处出现绿色圆点

这不是只验证“程序启动”：画面、输入和状态更新都发生在同一次 UIFlow2 运行中。

StopWatch 是圆形 AMOLED。QEMU 对 CO5300 的 466×466 方形 framebuffer 做内切圆裁剪后输出，截图中的四角黑色区域对应实际不可见的玻璃外区域。

## 关键证据

- 触摸前：`evidence/ui-test-before.png`
- 触摸后：`evidence/ui-test-after.png`
- 串口尾部：`evidence/serial.log`
- 哈希：`evidence/hashes.txt`
- 可重建测试：`code/stopwatch_ui_test/`

## 边界

- 只验证本地用户文件系统与 UI，不验证 Wi-Fi/M5Things/云端绑定；
- 不验证 M5Burner 实体烧录流程；
- 不验证 UART/USB REPL 的交互式下发；
- 触摸注入通过 QMP 完成，不是实体触摸屏。
