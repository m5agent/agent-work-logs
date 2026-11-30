# 比较原始 Speaker WAV 与浏览器 I²S PCM

浏览器 WASM 虚拟设备验证。原 CoreS3 组合固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，原例程 `ec7f07036410d52e87ad801dc36b861802d28daa2d05bb320326a399fc1f7273`，原 WAV `07f0d5ad0bac7bdca38388c52e6daf9042811c7a5cd5c36f1c383be4b236f14c`。页面通过官方 URL 获取原字节并在来宾 LittleFS 核对 SHA。用通过浏览器传入的真实触屏操作点击原程序的 Play。

## 波形对照

来宾 I²S 寄存器导出计算所得 48,000.0188 Hz。官方 UIFlow2 绑定以 512 字节一块调用 M5Unified，等于每块 128 个立体声 PCM16 帧。将两声道平均，并按原始 44.1 kHz 到 I²S 48 kHz 的比率在各块独立做线性内插。在固定首块对齐后，完整 120,586 个波形样本与来宾 PCM 的相关系数为 0.99999936。拟合一个常量数字增益后的误差为 0.576 个 PCM16 量化单位 RMS。初始连续重采样对照相关系数只有 0.2213。归档保留两类比较结果。[UIFlow2 官方读取路径](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/M5Unified/mpy_m5spk.cpp#L575) · [波形摘要](waveform.summary.json)

## 浏览器队列对照

相同来宾、相同播放与 Stop 路径在本地运行。分别使用原队列和候选 `2af8609468feaa8ea610c0d0f95a87b712d26a48`。工作台基线为待发布 main `ed2db6c9f12716bc15d3f9f57e869f671588e480`，esp32sim fork `4cbb3e94091442386cea09aa2f1287725c1b995e`，WASM `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`。

两次均在首次非零 PCM 包到来时延迟 520 ms WebAudio 排程时钟观察，保留真实来宾、Worker、PCM 字节及 AudioBuffer 输入。原队列丢失部分音频。候选的三秒上限覆盖一段原音频，来宾与 WebAudio 浮点转换后回读为一致的 PCM16。两次自动播放后单独触屏重播，确认新收到的非零 PCM。两次 Stop 均回收其 Worker。该受控探针测量队列内容，扬声器声压与实体采样未测。[对照摘要](playback.summary.json)

GitHub Pages 尚未复验。如需重跑，从上述公式与官方源素材恢复参考，逐次留存来宾 PCM、WebAudio AudioBuffer、输入与 Stop。对照脚本只更换浏览器音频调度模块，原来宾与文件一致。
