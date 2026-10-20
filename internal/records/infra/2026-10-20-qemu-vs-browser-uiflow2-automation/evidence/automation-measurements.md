# QEMU 自动化实测

测试对象：QEMU v0.1.0 + StopWatch 官方 UserDemo V0.5

- 屏幕：466×466 RGB PNG
- `/frame.png` 轮询：5 秒 107 次
- 静止画面：106 次 304，仅 1 次 200
- 平均响应：10.73 ms
- P95 响应：12.39 ms
- QMP 往返：平均 0.21 ms，最大 0.29 ms
- A+B 长按后 ETag 变化：是
- 传感器 QOM 注入：成功

## 结果

QEMU 的 HTTP/QMP 接口可以直接由测试 runner 调用，不需要浏览器 DOM，也不需要固件侧共享内存协议。

屏幕是 PNG 轮询，不是持续推流；动画场景下每一帧都要执行 `screendump` + PNG 编码，因此高帧率动画的上限仍需单独压测。
