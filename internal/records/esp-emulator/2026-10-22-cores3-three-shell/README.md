# CoreS3 three.js 外壳优化

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求参考 `MarsTechHAN/sticks3.js` 的 `BUILD.md`，先优化 CoreS3 并展示前后对比
- 源码版本：`m5agent/m5stack-esp-emulator @ 2368007` + 本次工作区 patch
- 环境：官方公开资料、本地静态模拟器、CoreS3 QEMU 会话、Chrome headless WebGL

## 结论

CoreS3 已从通用 CSS 圆角矩形升级为专用 three.js 外壳：

- 使用官方 `54 × 54 × 15.5 mm` 本体尺寸；
- 按官方主图补齐 DinBase、四个安装耳和约 `62 mm` 总高度；
- 320×240 LCD、黑玻璃、相机、接近传感器、麦克风孔和三个状态灯；
- 侧边电源键、USB-C、红色 M-Bus 和底部 Grove 接口；
- 背面安装环、螺丝和 M5/CoreS3 标识；
- 真实 RGB565 帧和 FT6336U 触摸进入同一模型；
- Live sessions 中也可直接显示 CoreS3 3D 设备和实时屏幕。

![CoreS3 before/after](evidence/cores3-before-after.png)

## 关键证据

- `evidence/cores3-before-stage.png`：修改前通用 CSS 外壳
- `evidence/cores3-after-front-stage.png`：修改后正视
- `evidence/cores3-after-iso-full-page.png`：修改后 3D 斜视
- `evidence/cores3-live-session.png`：真实 CoreS3 QEMU 帧进入 3D LCD
- `evidence/model-checks.json`：尺寸、RGB565、电源键与触摸桥
- `evidence/live-session-check.json`：点击 3D 屏幕产生 `touch:99,70`
- `evidence/webgl-fallback.json`：WebGL 不可用时回退
- `patches/0001-cores3-three-shell.patch`：以 `2368007` 为 base 的完整 patch

## 未覆盖项

- 真机外观、材质和按键行程验证：`NOT RUN`
- 相机、扬声器、麦克风和接口的完整机械公差：未建模
- 其他 12 台设备：本轮未改动
- 全量 67 项矩阵：`NOT RUN`，本次只修改前端视觉与输入桥
