# Tab5 默认运行时、I2S 和 SDMMC 复验

范围为隔离 Device Service 的 virtual-device validation。Tab5 缺省选择 esp32sim，遇到不支持的旧选项时在分配租约前返回带参数名的 4xx。受支持的 SD 媒体、录音、双麦和编程请求由原生后端校验。

## 执行身份

- 平台提交 `bc5fe6a8cf9f129c42ace0cd89df368f88de51ca`，起点 `b389de28bfd143d421a01e081a4f787a4fd2322b`。
- esp32sim 提交 `f3e90f02cb9c9f04989ec5f9f17e983b044443b3`，P4 二进制 SHA-256 `99ff798c2cd14606504a3f7bf38396c2eb5adffedfa3e9a2eba4b8573fdee98b`。
- 设备 Tab5，面板自动识别，虚拟网络关闭。请求前先验证固定 ROM、P4 和 C6 伴随资产。

## 同固件数据面

| 用例 | 结果 | 执行 Flash SHA-256 | 观测 |
| --- | --- | --- | --- |
| speaker-1-corrected | PASS | `2db431bf3ebd65d0cdbf015c008e23aad475aa5c14aeae73514c8e97b67f153f` | 48000 Hz、2 声道。每声道主频 [10000, 8000, 6000, 4000, 2000] / [] |
| mic-1-tone | PASS | `89d1f4fd16cb0420e019d75fcc815a750605969a583752ba48d2e5646f322aa4` | 48000 Hz、2 声道。四槽注入后触摸从 REC 切换到 PLAY，19 个输出窗口中位频率 730 Hz |
| mic-1-silence | PASS | `89d1f4fd16cb0420e019d75fcc815a750605969a583752ba48d2e5646f322aa4` | 48000 Hz、2 声道。双声道播放均为零 |
| userdemo | PASS | `62a86dd0ec80b98f443e1e43aea28e3517ef6877b5c339d111f897a8cc55e9c9` | 48000 Hz、2 声道。I2S1 开机 PCM，最强一秒 RMS 1762 / 1761。`Project name:     m5stack_tab5`、`Enable TDM mode` |
| sd-spi-write | PASS | `28711afa2c44378e1e604bd479544da4bd61ba5c074fab4be88ff7d5bbb95fba` | SPI 59 条命令，写入 6 个区块。WriteTest.txt 的精确 39 字节 |
| sdmmc-probe | PASS | `7ce698877e94f437a482d8b6b36b9f8d6c9352a7594d019156597ca200adff54` | slot 0 CMD17 ×5，读取 2768 B。`TAB5_SDMMC_SPI_FILE_OK` |
| sdmmc-idf | PASS | `eda85a589e466044369dfa2b3ecccf5296ff638ac7d57a9ef364dc00c7f5e394` | slot 0 CMD17 ×8，读取 4304 B。`Project name:     sd_cardI (46) app_init: Project name:     sd_card`、`TAB5_SLOT0_WIRING slot=0 width=4 max_freq_khz=40000 clk=43 cmd=44 d0=39 d1=40 d2=41 d3=42 ldo=4` |
| sdmmc-idf-replay | PASS | `eda85a589e466044369dfa2b3ecccf5296ff638ac7d57a9ef364dc00c7f5e394` | slot 0 CMD17 ×12，读取 6352 B。`Project name:     sd_cardI (46) app_init: Project name:     sd_card`、`TAB5_SLOT0_WIRING slot=0 width=4 max_freq_khz=40000 clk=43 cmd=44 d0=39 d1=40 d2=41 d3=42 ldo=4` |
| userdemo-music-replay | PASS | `62a86dd0ec80b98f443e1e43aea28e3517ef6877b5c339d111f897a8cc55e9c9` | 48000 Hz、2 声道。同会话 PLAY 前 RMS 0 / 0，触摸后出现 STOP，最强一秒 RMS 4440 / 4963 |

## 门禁与复现

- 平台全量与 Node 结果见 [检查摘要](evidence/checks-summary.txt)。
- HTTP 调用、音频窗口和 SD 卡互换步骤见 [平台复现记录](https://github.com/m5agent/m5stack-esp-emulator/blob/bc5fe6a8cf9f129c42ace0cd89df368f88de51ca/docs/evidence/2026-12-11-tab5-audio-sd/README.md)。
- 同会话 ZIP 在停止前采集，音频在停止后按录制 ID 导出。所有测试租约完成释放。
- 原始 ZIP、固件与磁盘镜像保存在维护方本地证据归档。公开摘要保留产物哈希、范围和行为记录。
- 真机、声学、电气和浏览器 WASM 来宾均为 NOT RUN。

## 失败与恢复

- 首次观察器遇到首帧 404 时停止。等待首帧后，基线显示两份 Arduino 固件使用 I2S0，服务立体声出口只取 I2S1。
- 基线 SD 的来宾读写通过。观察器改为使用 POST 导出，并由第二个会话读取同一 SPI 输出镜像。
- 扬声器回滚与平台 pin 绑定。回滚这组提交将恢复上一版录音准入和默认选择。
