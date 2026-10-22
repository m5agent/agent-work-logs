# Live Sessions 动画、按键与拖拽修复报告

## 问题

1. 用户测试 UIFlow 动画时，Live Sessions 画面数秒才变化一次，明显比固件实际动画卡。
2. 用户点击 3D 模型按键后，认为设备没有检测到输入。
3. 用户拖动 3D 模型旋转时，页面反复回到顶部。

## 根因

### 动画卡顿

- 前端只有在 2.5 秒一轮的会话元数据刷新中才抓 framebuffer。
- 同一个函数又对已有帧额外设置了 5 秒缓存，因此实际帧间隔约 5.7-6.8 秒。
- 会话 readiness 在有串口标记时仍立即抓屏；早期 screendump 可能尚未就绪。
- QMP 使用 `socket.makefile().readline()`，socket timeout 没有可靠中断阻塞读取，首次卡住后
  会阻塞会话锁与查询链路。

### 模型按键

- 模型按键事件和 QMP 映射本身存在，服务端旧记录也证明输入曾到达。
- 但前端在模型按下时一次发送完整的模拟 tap，没有真实 down/up 生命周期。
- 旧链路的 5 秒画面反馈让已经生效的按键看起来像“没有反应”。

### 拖拽回顶

- 每轮会话刷新都会对全部卡片执行 `append`。即使卡片顺序没变，移动 DOM 节点也会分离正在
  接收 pointer capture 的 canvas。
- 3D 画布只设置了部分内联 `touch-action`，仍允许浏览器处理默认选择或滚动行为。

## 修复

- 将 framebuffer 从会话轮询中拆出，使用约 125 ms 的独立循环，目标约 8 FPS。
- 活跃帧请求串行化，使用 `X-Frame-SHA256` 跳过未变化纹理。
- 只在串口 readiness 条件满足后开始抓屏，避免过早 screendump。
- QMP 改为直接 socket 缓冲读取，并设置 2 秒硬超时；超时关闭连接并在下一轮重建。
- 暂停 live frame 的逐帧指标扫描，末帧持久化节流到 1 秒；停止时强制保存最终帧。
- 3D 按键改为 `action=down` / `action=up` 两段 API，前端按每个按键串行发送。
- 指针抬起、会话停止、组件销毁和 5 秒兜底都会发送 key-up，避免按键卡住。
- 卡片渲染只在顺序真正改变时移动节点，位置相同的卡片保持原位。
- 3D 根节点、舞台和 canvas 增加 `touch-action:none`、`overscroll-behavior:contain` 和
  `user-select:none`，pointer 处理主动阻止默认行为。
- 更新前端模块版本号，避免旧缓存继续使用 5 秒节流代码。

## 验证

### 动画

修复前：

- 12.5 秒窗口只有 3 次 framebuffer 请求；
- 请求间隔约 6.8 秒和 5.7 秒；
- 静态截图最终变化，但视觉上接近幻灯片。

修复后：

- 6 秒窗口收到 49 次请求；
- 中位请求间隔 126 ms；
- 59 个不同 framebuffer 哈希；
- 250 ms 间隔的两张 3D 卡片截图显示轮子、云层和骑行姿态发生变化。

### 按键

- 通过浏览器实际点击模型前方 A 键。
- HTTP 输入事件新增 `keydown:a`、`keyup:a`，均返回 200。
- 串口新增 `PELICAN_DUO_BTN_OK A`。
- 独立 down/up 序列再次触发 `BTN_OK B`、`BTN_OK PWR` 和扬声器 B 触发标记。

### 拖拽

- 390×844 移动视口，真实 pointer/touch 事件拖动 canvas；
- 拖拽前、拖拽后、等待 3.3 秒后的 `window.scrollY` 均为 `756`；
- 桌面 UI smoke 中也加入拖动后等待 2.3 秒的滚动位置断言。

### 资源

单会话动画并开启约 8 FPS 预览时：

| 进程 | CPU |
| --- | --- |
| QEMU StickS3 | 约 67.3% 单核 |
| Device Service | 约 3.1% 单核 |

服务侧新增帧采集成本较小，之前的主要问题是刷新频率被前端节流，不是主机 CPU。

### 回归

- 平台测试：`80/80 PASS`
- UI smoke：PASS
- runtime coverage：PASS
- peripheral catalog：PASS
- `sticks3-peripherals` 定向矩阵：PASS
- JavaScript 语法检查：PASS

## 验证等级

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Python/JS 语法与平台测试 |
| transport | PASS | HTTP framebuffer、QMP down/up |
| device_response | PASS | A/B/PWR 串口标记 |
| data_behavior | PASS | 帧哈希变化、framebuffer 请求间隔 |
| visual_or_physical | PARTIAL | 浏览器动画与拖拽验证；非真机 |
| real hardware | NOT RUN | 本轮仅 QEMU |

## 边界与风险

- 8 FPS 是当前 HTTP PNG 预览链路的工程目标，不是 60 FPS 视频。
- 同时预览大量活跃设备时的总吞吐量仍需按设备数单独压测。
- 本次证明的是 QEMU 固件输入和显示数据面；不能替代真机触摸、按键和显示刷新验证。

## 回滚

回滚源码 commit 即可恢复旧链路。旧客户端省略 `action` 时仍按完整 tap 处理，API 保持向后兼容。
