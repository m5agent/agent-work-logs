# 实现与浏览器虚拟设备验证

esp32sim 默认工作台原先只有普通串口显示。编辑器现通过二进制透明的 UART 路径运行同一个 MicroPython raw-paste 驱动。UART 会话按 Worker 代次和 console epoch 约束，组合固件的摘要和来宾 ready 标记控制编辑器就绪。普通未验证固件不继承 UIFlow2 就绪。测试导出使用完整 fork 提交 `c2329ebeb1f0a258eedecbab0dac7390aa31987f`、WASM SHA-256 `e9c99a3addf8f57a9c62ed59a89fba932061e1a272ac267c5bebf62101b6991d` 和站点清单 SHA-256 `36cbfb0d54ac7cb919a96c3fd0be7c8f2dbe1381def3e1ae25dabe54736bce2c`。

- #242：CoreS3 和 ADV 分别从不同站点的 iframe 进入固定 SHA-256 工作台。父子页均无 SharedArrayBuffer。原默认编辑源码各运行两次，再运行 UTF-8、无限循环、一次中断及同来宾重跑。每次从工作台停止，实际 DedicatedWorker 由 1 降为 0。独立打开链接在顶层重新进入同一固件。候选 QEMU 隔离 PR #277 与正式文档 Pages 复验仍开放。
- #245：从本地文件启动与 issue 完全匹配的原 Arduino Display、Keyboard 镜像。实际显示帧更新。按 A/B/C，Delete 送入 Fn 按下、Backspace 按下、Backspace 释放、Fn 释放，帧回到 AB 状态。Enter 后截图读出 `ab`。使用 issue 所用 UIFlow2 ADV 镜像执行官方轮询、回调两例。A/B 和 Enter 经矩阵控制器进入原例程，stdout 有 `a`、`b` 和回调码 97、98、10。停止两组设备均回收 Worker。
- #248：原 CoreS3 UIFlow2 Mic Python 在同一 `b9fe8334…2d49` 来宾经 I²S 接收 16 kHz PCM16 WAV 输入。实际来宾帧 OCR 依次读到 `rec...`、`play...`、`done`，WebAudio 记录 119,958 个非零采样，编辑器确认中断，Stop 回收 Worker。Arduino WAV 路径使用精确 `22eb0ffc…1bff5` 固件及另一份 FAT32 SD 种子 `1919da05…7ee6`，经 SoC 的 load kind 8 进入 CoreS3 SPI SD 控制器，屏幕读出 384,044 字节及 16 kHz/单声道/16 位，WebAudio 接到非零音频。原始 `93a9550a…1233` 种子未取得，音频与 SD 完成条件保持 PARTIAL。
- #271：上游文件 `poweron_2_5s.wav` 摘要 `07f0d5ad0bac7bdca38388c52e6daf9042811c7a5cd5c36f1c383be4b236f14c`，文件标有 Sound Ideas 出版者。需该资产的单独授权或维护者确认使用可公开替代资产。未分发原 WAV。[出版者许可](https://sound-ideas.com/pages/sound-ideas-end-user-license-agreement)
- #255：已恢复全部 208 条源文件的固定摘要。在本地 esp32sim 浏览器实际执行 48 条。35 条见帧变化，3 条无帧变化，8 条出现来宾异常，2 条通过官方键盘 stdout 验收。160 条因附件、网络、资源或功能 oracle 缺失未执行。帧变化计数只表示烟测观察。逐例见 [矩阵](evidence/matrix.summary.json)。

## 验证范围

来源对应启用浏览器路径的 `9278cc757d892ff220579b19ad502f2ce443e7fd` 代码。另一个提交补充 console epoch 变化时清理旧输出回调。报告中的音频为数字 WebAudio 回执，范围是虚拟 I²S、SPI SD、UART 与帧。现场声学、RF、硬件、生产静态站属于独立验证。早期两次辅助脚本选择和画布就绪条件错误，修正辅助脚本后才形成对应运行证据。还保留 Node 26 不兼容旧 Python 调用的报告，Node 22 是 CI 使用的版本。

停止或回滚源码时恢复浏览器工作台提交，不涉及 Device Service 配置、正式站点或常驻部署。记录中移除本地启动链接的主机和端口，产物保留摘要。
