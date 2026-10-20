# 多主控模拟设备外壳真实化

- 日期：`2026-10-20`
- 结果：`PASS`（视觉外壳重做与 14 台页面回归）
- 工作类型：`code_change`
- 问题来源：用户指出设备 UI 与真实产品差异过大，要求参考实际设备外形重做
- 工程提交：`0b9b2cc2e883c6ea6d869b5abb467566da61016a`
- 环境：macOS Apple Silicon、Playwright headless Chromium

## 结论

已按 M5Stack 官方产品主图重新校准 14 台设备外壳，不再使用统一的黑色渐变模板。设备页同时显示官方参考图，便于人工核对机身、屏幕、按键和键盘布局。

主要修正：

- PaperMono/PaperColor：白色电子纸外壳和近全屏面板；
- Core2：白色底座、黑色屏幕、三枚底部按钮；
- NanoC6：蓝色 USB 小棒、RGB 状态灯和 USB-A 接口；
- StackChan：白色方块头、黑色面屏、灰色舵机底座；
- Tab5：改为真实竖屏形态，720×1280；
- StamPLC：黑色工业模块、绿色端子和状态灯；
- StickS3、CoreS3、Cardputer、AtomS3R、Nesso N1 等按真实颜色和结构重绘；
- 官方产品图作为右侧参考，不再只靠通用形态猜测。

## 关键证据

- 14/14 设备页面加载成功，浏览器错误为 0
- StopWatch 参考运行时仍正常出帧
- 外壳对照图：`evidence/simulated-shells-contact-sheet.png`
- 官方参考来源：`evidence/official-reference-sources.md`
- 截图：`evidence/device-gallery.png`、`evidence/sticks3-profile.png`、`evidence/tab5-profile.png`

## 文件

- `report.md`：视觉差异、改动和边界
- `run.json`：结构化记录
- `evidence/`：截图、页面回归和官方参考来源

## 未覆盖项

- 当前仍是 SVG/CSS 风格化外壳，不是产品照片贴图或 3D CAD 模型。
- 部分背面端口、支架和细微纹理未做像素级还原。
- 真实固件画面仍只在 StopWatch 上完成。
