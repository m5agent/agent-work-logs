# 高难度设备拟真建模 Backlog

- 日期：`2026-10-22`
- 结果：`REVIEW`
- 工作类型：`report`
- 问题来源：用户指出除 StopWatch 外，现有虚拟设备外观与真实产品差距明显，要求记录并交由后续更强 Agent 实现
- 源码版本：`m5agent/m5stack-esp-emulator @ 9e9e57a19386fc812f47c7bd51c6bf9a346a1541`
- 环境：代码和视觉资产审查；未进行新的 UI 建模实现

## 结论

当前视觉模拟状态：

- StopWatch 有专门 SVG 外壳、466×466 圆屏开口、实体按键位置、屏幕反光和真实
  framebuffer 映射，是当前参考质量；
- 其他 13 台设备主要使用 `M5DeviceShell` 的通用像素布局、CSS 装饰和官方抠图；
- 多数尺寸是显示像素而非真实毫米尺寸，不能称为高保真产品模型。

已新增独立高难度待办，记录每台设备所需的真实尺寸、屏幕开口、按键/键盘、
端口、材质、图层、输入热区、截图回归和 V0–V4 验收等级。当前不建议继续用
通用外壳小修小补来冒充完成。

后续又按用户要求把 README 从 480 行压缩为 180 行，并将“剩余工作”提升到
项目状态之后；高保真设备建模现在直接出现在 README 顶部的剩余工作表中，
不再藏在长篇测试说明之后。

## 关键证据

- `evidence/model-gap-summary.json`：设备差距和未来工作摘要
- `evidence/platform-tests.txt`：平台测试 56/56 PASS
- `evidence/verification-summary.txt`：验证边界

## 未覆盖项

- 新的高保真设备模型：`NOT RUN`，等待专门视觉/3D Agent
- 视觉回归基线：`NOT RUN`
- 真机外观校准：`NOT RUN`
