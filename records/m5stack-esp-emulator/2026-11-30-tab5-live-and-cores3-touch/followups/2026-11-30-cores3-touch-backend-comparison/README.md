# CoreS3 原 M5Switch 的浏览器触点对照

2026-11-30 · virtual-device validation

在同一份静态工作台，通过文件选择运行原 M5Switch Python，三次都由鼠标
点击画布，采集实际控制器坐标、串口和像素。QEMU-WASM 使用可用的后续
`8067a6b8…c1e` 运行物。原 Issue 的两份组合镜像与原例程的 SHA-256
均匹配，早期冻结的 `210db550…e211` 运行物本次未重跑。
[早期 QEMU-WASM 记录](https://github.com/m5agent/agent-work-logs/tree/7cccf78b81f264ee922cff1789b2eae9fe613498/records/m5stack-esp-emulator/2026-11-25-docs-wasm-embed/followups/2026-11-25-cores3-stock-m5ui)

- **QEMU-WASM v2.5.3，复现。** 画面所见中心 `(158,106)` 的按下/松开到达
  QEMU，帧和串口未出现切换。诊断点 `(106,81)` 两次分别 checked、
  unchecked，绿色区域出现后消失。Stop 回收 6 个 Worker。
- **QEMU-WASM v2.5.5，对照通过。** 组合镜像 `565f1de9…0927`。
  可见中心 `(158,106)` 两次点击，串口顺序正确，灰绿灰像素复原。
  负对照 `(25,58)` 未改变帧。Stop 回收 6 个 Worker。
- **默认 esp32sim v2.5.3，通过。** 使用相同组合镜像 `b9fe8334…2d49` 和
  原例程。按可见中心 `(106,81)` 命中，串口有 checked、unchecked；
  切换后重新取得原区域像素哈希。`(158,106)` 为负对照，原区域不变。
  三次点击都读取两条实际运行时输入回执，Stop 回收唯一的 Worker。

对于 v2.5.3，旧 M5GFX 将 FT6336 原始坐标 `(106,81)` 换算成逻辑
`(158,106)`。QEMU 固定 SPI 显示窗口忽略 CoreS3 面板的 MADCTL 旋转，
导致帧按逻辑方向展示，触摸仍按物理面板坐标送入。默认 esp32sim 工作台
呈现旋转后的原生面板帧，真实指针输入和触摸使用同一坐标基准。
复测归因于 QEMU 显示路径；源代码路线没有要求额外的前端轴变换。
显式 QEMU 选择仍保留其 v2.5.3 限制，真机未测。
[默认浏览器后端变更](https://github.com/m5agent/m5stack-esp-emulator/pull/298) ·
[两条路径的帧、实际输入、串口和清场回执](evidence/touch-routing.summary.json)
