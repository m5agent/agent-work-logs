# 多主控模拟设备官方实物图与尺寸校准

- 日期：`2026-10-20`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户再次指出设备 UI 与真实产品差距过大，要求查询真实机身和屏幕尺寸，提高精细度
- 工程提交：`8b410e31c06000240c134a1c5e4b190d3ea73526`
- 环境：macOS Apple Silicon、Vision foreground segmentation、Playwright headless Chromium

## 结论

模拟设备默认视图已改为 **M5Stack 官方实物图**，并使用 macOS Vision 生成透明前景。原来的 CSS 外壳保留为“结构图”，不再是默认门面。

同时补齐 14 台设备的官方机身尺寸、重量、屏幕分辨率、屏幕对角线和 m5ui 信息：

- CoreS3/Core2：54 × 54 mm 方形；
- StickS3：48 × 24 mm；
- PaperMono：62 × 101 mm；
- PaperColor：70.8 × 103.9 mm；
- Tab5：128 × 80 mm，屏幕 720×1280；
- StamPLC：72 × 80 mm；
- StopWatch：52 × 52 mm。

## 关键证据

- 14/14 设备页面加载，浏览器错误 0
- 13 台设备已使用透明官方实物图；StamPLC 保留官方白底图
- 设备页显示机身尺寸、重量和屏幕对角线
- StopWatch 参考运行时仍正常出帧
- 尺寸矩阵：`evidence/dimensions-matrix.md`
- 透明实物图对照：`evidence/official-cutout-sheet.png`
- 当前页面截图：`evidence/device-gallery.png`、`evidence/sticks3-profile.png`

## 未覆盖项

- 官方实物图与真实固件 framebuffer 的透视贴合尚未逐个完成。
- StamPLC 白底实物图尚未做透明前景分割。
- Nesso N1 的官方页面未提供机身三围。
- 仍不是 CAD/工业设计模型。
