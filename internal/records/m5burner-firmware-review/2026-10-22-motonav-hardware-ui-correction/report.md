# MotoNav 真机 UI 与模拟器黑屏差异报告

## 1. 更正说明

上一份记录把真机摄像头截图误判为 assert/backtrace。重新旋转、裁剪和放大后，可以确认：

**真机画面是 MotoNav UI，不是崩溃文本。**

真机串口的 `nvs_open failed` 并没有阻止 MotoNav UI 渲染；不能再把这条串口日志单独当成应用未启动的证明。

## 2. 对比结果

### 真机 StopWatch

- MotoNav UI 可见；
- 串口有 NVS 日志；
- 应用 UI 已进入；
- 完整业务功能尚未逐项验证。

### 模拟器 StopWatch

- 持续 711 B 黑帧；
- 串口重复：
  ```text
  nvs_open failed
  assert failed: 0x42047c4f ...
  Core dump ...
  Rebooting...
  ```
- 60 秒长跑仍然没有首帧，不是单纯抓帧过早。

### 模拟器 reference StopWatch

- 正常启动并产生 framebuffer；
- 说明 StopWatch 的显示模型整体可用。

## 3. 结论

模拟器黑屏不是“MotoNav 没有 UI”，而是 MotoNav 在模拟器环境中进入了与真机不同的启动/崩溃路径。

目前还不能确定根因，需要：

1. MotoNav 的 ELF/MAP，将 `0x42047c4f` 符号化；
2. 对比 NVS、PSRAM、电源/PMIC 和显示驱动初始化；
3. 如有条件，在模拟器中注入真机 NVS 或对照 QOM/寄存器状态；
4. 检查该 assert 是否来自 MotoNav 自身库初始化，还是来自 StopWatch 板级模型差异。

## 4. 证据边界

- 真机 UI：PASS；
- 真机完整业务功能：NOT RUN；
- 模拟器 UI：FAIL（黑屏/重启循环）；
- 具体 assert 根因：未定位；
- 未提交 Burner 审核结论。
