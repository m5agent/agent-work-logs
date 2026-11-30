# CoreS3 Image 与 Image+ 原样例资源对照

浏览器 WASM 虚拟设备验证。固定 CoreS3 UIFlow2 v2.5.3 工作台固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。本地诊断使用未修改的两份官方 Python 和现有资源导入，并为这两份精确源码临时声明官方 `default.png` 的浏览器直取路径。复跑前清除同名来宾文件，之后核对官方 HTTP 200、LittleFS 原文件 SHA-256、来宾帧、Interrupt 和 Worker 回收。

- **Image+ PARTIAL。** 断网运行显示工作台标题和官方 32×32 fallback 图。图像区域与 `default.png` 的白底 alpha 合成相比，RGB 误差均方根为 1.50。来宾确实尝试读取 `m5logo2022.png` 并报告宽高查询失败。来宾 HTTPS 定时更新仍需要可控对端。
- **Image BLOCKED。** 官方源码最终选用 `SCR-20240902-itcy.png`。固定源码 Git 树不包含该文件。该例程的 `.m5f2` 含路径字段和硬件资源声明，未包含图像字节。来宾显示页面标题，最终图像区仅有背景色，同时报告此文件的宽高查询失败。需要例程发布者提供原图，或确认一份同步修改文档和源码的素材。

通用截图变更检查在两例均通过。图像像素和来宾输出将它们分别判为部分完成和素材阻塞。两个结果均未计入 #255 的完整功能通过数。正式托管未执行。

[精确固件、资源、源码和帧证据](evidence.summary.json) · [固定官方项目](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/widgets/image)
