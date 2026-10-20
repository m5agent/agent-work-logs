# Cardputer-ADV / StamPLC QEMU UIFlow2 适配

- 日期：`2026-10-20`
- 结果：`PASS`
- 工作类型：`code_change`
- 源码版本：本地模拟器项目 `e1148df`；QEMU base `da100c9` + StopWatch UIFlow2 补丁
- 环境：macOS arm64、QEMU `9.2.2`、UIFlow2 v2.5.3、QMP、LittleFS

## 结论

新增 `m5cardputeradv` 和 `m5stamplc` 两个 QEMU machine，并完成官方/本地 UIFlow2 镜像首帧与输入验收：

- Cardputer-ADV：240x135 UI，TCA8418 键盘事件使计数 `0 -> 1`；
- StamPLC：240x135 UI，PI4IOE 前面板 A 键使计数 `0 -> 1`。

## 关键证据

- Cardputer-ADV 使用 TCA8418 I2C 键盘事件队列，显示方向与 240x135 物理屏一致；
- StamPLC 使用 PI4IOE 寄存器 `0x0F` 的三键输入，显示方向与 240x135 屏幕一致；
- 两台均通过通用 runner 的输入前后截图差异断言；
- 测试代码只替换 LittleFS 用户文件，不修改 UIFlow2 应用主体。

## 未覆盖项

- 仅完成仿真验证，未做实机复测。
- Cardputer-ADV 的 GPIO 键盘中断路径尚未建模，测试通过同一 TCA8418 事件队列的轮询入口完成。
- StamPLC 的继电器、数字输入、RS485、蜂鸣器等功能尚未做协议级断言。
