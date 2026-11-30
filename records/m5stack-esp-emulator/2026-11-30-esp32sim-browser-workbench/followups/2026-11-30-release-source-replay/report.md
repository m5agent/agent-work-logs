# 发布提交的本地浏览器复验

浏览器 WASM 虚拟设备验证。验证提交 `ed2db6c9f12716bc15d3f9f57e869f671588e480`。浏览器使用 esp32sim `4cbb3e94091442386cea09aa2f1287725c1b995e` 和 Chrome。所有完整固件及波形摘要见附表。执行地点为本地静态导出。

- #242。两个跨站 iframe 使用文档中的 esp32sim preset 和固定组合镜像。无 SharedArrayBuffer 的父页与内页均完成来宾串口、屏幕和真实输入。CoreS3 冷启动 3,594 ms、触摸响应 72 ms。ADV 冷启动 3,412 ms、键盘响应 65 ms。两个独立标签页也启动原镜像。
- #245。原 ADV Arduino Display 更新画面。原 Keyboard 用 A、B、C、Delete、Enter 提交 `ab`。Delete 的四个真实矩阵边沿为 Fn 按下、Backspace 按下、Backspace 抬起、Fn 抬起。固定 UIFlow2 镜像上的轮询和回调例程均收到按键输出并完成中断。
- #248。原 Mic 原样运行和中断两轮，实际屏幕每轮显示 `rec...`、`play...`、`done`，两轮均有 119,958 个 733 Hz 非零采样。Arduino WAV 挂接逐字节重建的原始 64 MiB SD 种子，经 SPI 读取 384,044 字节 WAV。串口打印 `Segmented playback completed!`，12 段交替音调均在 I²S 和 WebAudio 缓冲区观察到。较早同提交的 WebAudio 采集比来宾少 960 个样本，复跑有 575,037 个非零来宾和浏览器采样。
- #271。原例程从官方固定源码按需获取 441,538 字节的 WAV。来宾 LittleFS 校验固定资源 SHA-256。主动启动和实际屏幕中心点击各取得至少一个完整播放段。各段包含 120,586 个 I²S PCM 采样，和原 WAV 经原生 512 字节分块重采样的相关系数为 0.99999936。成功采集的 WebAudio PCM 与各自的来宾采集一致。早先一次 8 ms 注入未触发播放，40 ms 触摸并保留整段输出可复现。预览包不收录原 WAV。
- 每次独立运行的 Worker 从 1 回收至 0。录放和 Speaker 都执行了编辑器 Interrupt。实体设备未执行，正式 Pages 结果另行记录。

## 复验

使用 `platform/tools/build_public_site.py` 从上述提交导出，传入锁定 esp32sim、冻结 QEMU/C61、LittleFS 和原始 CoreS3 SD 种子。按照 `docs/pages-deployment.md` 的 URL 参数嵌入两款设备。将摘要匹配的官方 Python 原字节填入编辑器，观察串口、触摸、矩阵事件及 RGB565 画面。独立标签页覆盖相同固件。使用原两个 Arduino 键盘相关固件和 WAV 固件。音频测量同时记录 Worker I²S PCM 与 WebAudio 缓冲区。摘要省略了本地端点和临时路径。

[检查与哈希](run.summary.json) · [生产工作流](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857)
