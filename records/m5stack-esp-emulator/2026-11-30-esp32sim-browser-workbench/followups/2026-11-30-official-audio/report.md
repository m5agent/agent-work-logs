# 官方 Speaker WAV 与原始 FAT32 种子复验

本地浏览器 WASM 虚拟设备验证。CoreS3 原版 Speaker 通过固定提交的官方素材 URL 发出跨域请求，并取得 441,538 字节。浏览器核验其 SHA-256，经实际 MicroPython UART raw-paste 写于来宾 LittleFS，来宾回读摘要匹配后替换目标路径。原脚本运行无 ENOENT，WebAudio 收到 112,810 个非零样本。Worker PCM 和实际送给 WebAudio 的 PCM SHA-256 一致。

原素材为 44.1 kHz 立体声。浏览器拿到的虚拟 I²S 流标为 48 kHz 单声道。以 48.234 kHz 对原素材立体声均值统一重采样并固定对齐时，整段 Pearson 相关为 0.9775。按流标的 48 kHz 对齐时相关为 0.2213。这个 0.49% 时间比例差异保留在证据中，精确时钟或波形一致性未通过。公开证据仅包含哈希和路径，官方 WAV 未复制到站点或证据仓库。

恢复旧工具记录中的 FAT 目录时间 2026-11-25 17:19:54。使用原同序的两份 320×240 PNG、各自的副本、16 kHz 交替音调 WAV、FAT32-MBR 及锁定 PyFatFS 重建完整 64 MiB 镜像，SHA-256 为原始 `93a9550a6d325ec8be0d9710eb7c079af24ba7d5ffb8c5c2db423c26e6fb1233`。用精确 CoreS3 Arduino WAV 固件装入浏览器虚拟 SD 后，I²S 生产 575,037 个非零样本，WebAudio 接收 571,203 个。停止后 Worker 降至 0。正式托管未执行。

[输入、帧、音频对齐及清理摘要](audio.summary.json)
