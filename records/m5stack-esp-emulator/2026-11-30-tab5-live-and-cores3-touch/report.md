# 复现与边界

## Tab5 #188

Device Service 源码为 [72b384d3233c37f9c236b5d1cea9808cdd16be36](https://github.com/m5agent/m5stack-esp-emulator/commit/72b384d3233c37f9c236b5d1cea9808cdd16be36)。使用锁定 esp32sim 运行物和 独立 Tab5 GT911/ILI9881C 板型会话。旧编程入口只认 UART0，显式基底检查也假定 bootloader 位于 offset 0。官方 v2.5.4 的 P4 REPL 经 USB Serial/JTAG 输出。原生修订的 MicroPython 返回有符号对象 ID，探针用非零类型和前后等值检查 REPL 所有者。

1. 取得 M5Burner v2.5.4，校验原始 SHA，再经 `POST /api/v1/artifacts` 和 `POST /api/v1/firmware/import` 取得规范化基底。
2. 以 `device_id=tab5`、`runtime=esp32sim`、`program_mode=uiflow-live` 和来自导入的显式基底 ID/规范化 SHA 创建会话。引导只替换 VFS 内两个文件。
3. 等待 running，经 `/program` 提交未经编辑的 [Tab5 UI 测试](https://github.com/m5agent/m5stack-esp-emulator/blob/07171370aeaf49c2e96bf12b666a7a626830cf13/tests/uiflow2/tab5_ui_test/main.py) 与 `expected_execution_id=null`。在面板坐标 `(199,640)` 注入 `touch/tap`，核对来宾坐标 `(640,520)`、计数 1、重绘及取证 ZIP。使用 `purge=0` 停止。
4. 用仓库原 `run_tab5_ui_test.py`、esp-emu 0.50.0 与旧固件的配套 ELF 对照。GDB mailbox 和 framebuffer 来自旧来宾。原始旧 VFS 经实时组合器挂载失败的结果保留。

原版 `main.mpy` 语义仍不满足运行入口探针，Python 源码通过。数字触摸、串口和像素为虚拟设备证据。浏览器、真机和线上部署未执行。

## CoreS3 #273

同一原 [M5Switch Python](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/m5ui/switch/cores3_switch_event_example.py) 跑在 v2.5.3 原版应用。相同 API 启动 esp32sim live 会话，使用 CoreS3 的 VFS UART0 引导。原生 framebuffer 中开关覆盖图像像素 `x=91..120,y=52..111`。逻辑位置 `(158,106)` 的直接原始输入未触发。随后用该面板空间的可见中心 `(106,81)` 连续触发 checked 和 unchecked，色块由灰变绿并恢复。

v2.5.3 子模块 M5GFX `9bcedf4e19d4cab7a0793de0598ae5390b4689fe` 的 [CoreS3 panel 与 touch](https://github.com/m5stack/M5GFX/blob/9bcedf4e19d4cab7a0793de0598ae5390b4689fe/src/M5GFX.cpp#L590) 配置给 panel rotation offset 3，FT5x06 raw range 320×240。[`Panel_Device::convertRawXY`](https://github.com/m5stack/M5GFX/blob/9bcedf4e19d4cab7a0793de0598ae5390b4689fe/src/lgfx/v1/panel/Panel_Device.cpp) 与 [MADCTL 表](https://github.com/m5stack/M5GFX/blob/9bcedf4e19d4cab7a0793de0598ae5390b4689fe/src/lgfx/v1/panel/Panel_LCD.hpp#L85) 给出相反方向的变换。CoreS3 esp32sim DcsPanel 在写入时应用 MADCTL，FT5x06 保持固定面板原始坐标。本轮仅核实原生可见像素和触点一致。旧浏览器复现使用不同 QEMU 显示模型，仍需在浏览器同路径复测，未执行真机。

归档仅留摘要。保留二进制和原始 ZIP 的哈希以及观察值。移除了运行会话标识、本地文件路径与进程信息。
