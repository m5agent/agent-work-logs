# 根因、修复与复验

## 现象与归因

[#426](https://github.com/m5agent/m5stack-esp-emulator/issues/426) 的索引向量加载
在早先的运行时修复中已经通过。历史复验仍为白帧，UART0 正常加载了 app0，
固件随后启用 LCD_CAM RGB，并经 GDMA trigger 5 输出 241×544 个 8 位采样。
旧 LCD_CAM 只按平均帧速率提供整帧回调。PaperDIY 和 PaperS3 的 ET047TC1
此前消费 i80 行数据。

同一原版 BIN 的 MMIO 对照得到 LCD_CLOCK `0xc1000a01`、
LCD_CTRL `0xc450f806`、LCD_CTRL1 `0x1070f001`、LCD_CTRL2 `0x01020180`。
模型时钟为 24 MHz，每行 264 个总采样、每帧 547 个总行。
RMT TX1 给 GPIO18 提供 11 µs 门周期，其中高 6 µs、低 5 µs。
GPIO17 由软件驱动 SPV。GPIO15、13、16 分别接收 HSYNC/XLE、DE/XSTL、PCLK/XCL。

第一次实现已经生成 RGB 完成中断和 241 字节 DE 路径，但面板仍锁存 0 行。
隔离诊断确认对应引脚是 LCD_DATA_OUT8–15，矩阵选择值 141–148。对应 GPIO
为 8、10、9、11、7、12、6、14。ET047TC1 的 DB0–DB7 接到 GPIO
6、14、7、12、9、11、8、10。布线与电源核对见
[PaperDIY 原理图](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1288/K159-B_PaperDIY_sche.pdf)
及 [PaperS3 原理图](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/517/sch_papers3_V1.0.pdf)。

## 实现

[LCD_CAM RGB 扫描](https://github.com/m5agent/esp32sim/commit/b81cac4c0c7087f739fce52a180fecb6c636fe77)
按像素时钟、水平与垂直消隐消耗 GDMA 数据，并提供按行的 GPIO 矩阵事件以及
同步、有限传输完成状态。[上半组数据线修复](https://github.com/m5agent/esp32sim/commit/99c04c05bb95b81b8b7dbfb73f9dbd5ccb097a30)
恢复物理数据线次序。合规的电源、SPV 和 CKV 门信号允许有效 DE 数据进入
既有 ET047TC1 源移位与锁存逻辑。HSYNC 锁存上一个 DE 区间，首个 dummy
采样和第 540 行之后的填充不占可见像素。LCD 默认的 i80 调用路径继续工作。
时序参考 [ESP32-S3 TRM v1.8 第 29 章](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=1077)。

## 重放与证据

1. 检出固定的 host 提交，用 `scripts/bootstrap-esp32sim-runtime.py --rom-dir <roms>`
   构建和安装锁定的原生运行时。在独立 loopback Device Service 使用
   `--max-program-revisions 4096`。
2. 校验 [会话摘要](evidence/session-summary.json) 中的原版固件 SHA。通过
   `POST /api/v1/artifacts` 上传并以 `kind=merged` 注册。EDC Book 会话挂载
   同一 64 MiB FAT32 SD 镜像。UIFlow2 原文件由服务在末尾补 4,096 字节 `0xff`。
3. 用 `GET /sessions/{id}/frame.png?max_age_ms=0` 取新鲜帧，读取 UART0 和
   `/machine/et047tc1` 的扫描和锁存计数。导出同会话证据 ZIP 后执行
   `DELETE /sessions/{id}?purge=0`。PaperDIY 观察 40 秒，PaperS3 的 EDC Book
   观察 16 秒，PaperS3 的 UIFlow2 观察 15 秒。
4. 使用内容帧和控制器观测判定显示功能。文档保留最早的白帧记录、首次实现
   的白帧和最终复验。UIFlow2 基线停在启动标识采样期，候选帧已到 CODE
   INFORMATION。两次采样的客体运行时间不同。

原始帧、UART、MMIO 记录与 ZIP 保存在本地证据目录。公开摘要保留完整文件哈希，
会话标识以 SHA-256 表示。回滚时将 host runtime lock 恢复到此前固定版本。
物理电气、波形采集、光学一致性、后续阅读操作及联网未执行。
