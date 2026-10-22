# Live Sessions 帧率、实体按键与拖拽稳定性修复

- 日期：`2026-10-22`
- 结果：`PASS`（服务与仿真链路）；真机 `NOT RUN`
- 工作类型：`code_change`
- 问题来源：内部用户反馈
- 源码版本：`m5stack-esp-emulator @ fd433d6384b2a2b304d70408846755c99278e9a7`
- 基线版本：`228ae100d987a4fdc2dc5d39b27ca869c5ef01db`
- 环境：Apple M4、Device Service、StickS3 QEMU、Pelican UIFlow 动画镜像

## 结论

动画并不是 CPU 不足。原页面受 5 秒帧节流和 2.5 秒元数据轮询共同限制，实际约 5.7-6.8 秒
才取得一帧；首次 `screendump` 还可能在 QMP 读取层无限等待，进一步卡住 readiness。

修复后，活跃 framebuffer 使用独立帧循环，实测约 8 FPS，连续帧哈希持续变化。3D 模型按键
改为真实的 key-down/key-up 两段注入，StickS3 A、B、PWR 均被固件检测并输出串口标记。
卡片轮询不再移动已有 DOM 节点，3D 画布也阻止浏览器默认触摸滚动，拖拽后等待多轮刷新仍保持
原滚动位置。

## 关键证据

- 修复前：12.5 秒只收到 3 次 framebuffer 请求，间隔约 6.8 / 5.7 秒；
- 修复后：6 秒收到 49 次 framebuffer 请求，中位间隔 126 ms，帧哈希持续变化；
- 单会话动画 + 8 FPS 预览：QEMU 约 `67.3%` 单核，Device Service 约 `3.1%` 单核；
- 模型 A 键真实 UI 点击产生 `keydown:a` / `keyup:a`，固件新增 `PELICAN_DUO_BTN_OK A`；
- B、PWR 也分别新增 `BTN_OK B`、`BTN_OK PWR`；
- 移动端 390×844 拖拽前后和多轮轮询后的页面滚动位置均为 `756`；
- 平台测试 `80/80 PASS`，UI smoke PASS，StickS3 外设定向矩阵 PASS。

## 文件

- `report.md`：根因、实现、验证和边界
- `run.json`：结构化记录
- `evidence/frame-compare.png`：250 ms 间隔的两帧对比
- `evidence/live-card.png`：运行中的 3D 卡片
- `evidence/frame-metrics.json`：修复前后帧请求统计
- `evidence/scroll-check.json`：移动端拖拽滚动位置
- `evidence/serial-markers.txt`：A/B/PWR 与动画启动串口标记
- `evidence/input-events-redacted.json`：输入 down/up 事件摘要

## 未覆盖项

- 未做真实硬件拖动、按键和显示刷新验证；本轮证据全部来自 QEMU 仿真。
- 当前目标是约 8 FPS 的低带宽预览，不是完整 60 FPS 视频流。
- 多设备满载下同时以 8 FPS 预览四个以上 3D 卡片的资源边界仍需单独压测。
