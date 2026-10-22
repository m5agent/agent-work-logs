# Live Sessions 3D 设备预览与运行态

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户指出 Live sessions 只显示屏幕输出，缺少完整设备状态，并询问是否应直接显示 StickS3 设备效果
- 源码版本：`m5agent/m5stack-esp-emulator @ 2368007` + 本次工作区 patch
- 环境：本地设备服务、真实 QEMU StickS3 会话、Chrome headless WebGL

## 结论

原页面只显示屏幕帧的原因是：

- `GET /sessions` 只提供租约生命周期和会话元数据；
- 页面只调用 `frame.png`，把结果当作一张图片显示；
- QOM 虽然能提供部分硬件状态，但没有面向页面的统一设备态接口。

现在 Live sessions 已改为：

- StickS3 会话直接复用完整 3D 外壳，不显示孤立屏幕图；
- 实时或持久化 `frame.png` 直接贴到模型 LCD；
- 轮询更新时复用同一个 WebGL 场景，不反复销毁重建；
- 页面显示 M5PM1 电池/USB/充电/PA/PMIC 输入位和 BMI270 三轴数据；
- 会话停止后仍显示最后帧、最后设备态和串口；
- 点击模型中的 `BtnA/BtnPWR` 可向运行中的会话注入按键；
- WebGL 不可用时回退为普通 framebuffer 图，设备态和串口仍保留。

## 关键证据

- `evidence/sessions-desktop-active.png`：运行中的 3D 会话与设备态
- `evidence/sessions-desktop-history.png`：停止后保留最后帧与最后设备态
- `evidence/device-state-live.json`：实时 QOM 归一化结果
- `evidence/device-state-persisted.json`：停止后的持久化结果
- `evidence/visual-metrics.json`：桌面/平板/移动端、WebGL 复用和按键注入检查
- `evidence/webgl-fallback.json`：禁用 WebGL 后的图片回退
- `evidence/platform-tests-summary.txt`：平台测试 75/75 PASS
- `patches/0001-live-session-3d-device-state.patch`：以 `2368007` 为 base 的完整 patch

## 未覆盖项

- 其他设备尚未配置归一化 `device-state` 探针；
- StickS3 A/B 按键的实时物理输入电平没有统一 QOM 接口，当前只展示 PMIC
  `gpio-input-bits`；
- HAT/Grove 动态插拔状态、完整外设寄存器状态和网络状态未纳入此面板；
- 真机外观、按键和设备态同步验收：`NOT RUN`；
- 全量 67 项矩阵：`NOT RUN`，本次未修改共享 SoC、QEMU 控制器或外设模型。
