# CoreS3 + StickS3 双板鹈鹕场景服务化测试报告

## 背景

用户要求在最新官方 UIFlow2 固件上，让 CoreS3 与 StickS3 同时绘制鹈鹕骑自行车，并联合测试触摸、IMU、按键、麦克风和扬声器。测试必须在 Device Service 中运行并出现在实时会话页，循环时间不少于 3 分钟。

## 固件

- CoreS3：UIFlow2 `v2.5.3`，version `2102696305989775362`
- StickS3：UIFlow2 `v2.5.3`，version `2113078299069861889`
- 两台均使用 M5Burner 当前发布版本重新下载并计算 SHA-256。

## 服务改造

Device Service 原先只允许固定 profile 环境，无法为两个并行会话提供独立 PCM 输入/输出文件。新增窄范围 `runtime_env`：

- `M5SW_I2S_DMA_IRQ`
- `M5SW_I2S_PCM_FILE`
- `M5SW_I2S_RX_PCM_FILE`
- `M5SW_I2S_TRACE`

其他环境变量拒绝。运行环境写入会话记录并在恢复时校验。这样音频数据面仍通过 Device Service 会话执行。

## 测试流程

1. 下载当前官方 UIFlow2 v2.5.3。
2. 将测试 `main.py` 注入最新固件对应 VFS。
3. 通过 `/api/v1/artifacts` 上传两块镜像。
4. 通过 `/api/v1/firmware` 生成 `cores3`、`sticks3` 固件。
5. 通过 `/api/v1/sessions` 创建两个并行会话，设置独立音频路径。
6. 等待串口和画面 ready。
7. 每 15 秒注入一次 IMU/触摸/按键并触发扬声器，共 12 轮，持续 180 秒。
8. 通过 `/frame.png` 抓取每个循环的画面。
9. 停止会话但保留历史，导出 evidence ZIP。

## 结果

| 项目 | CoreS3 | StickS3 |
| --- | --- | --- |
| 画面 | PASS 320x240 | PASS 135x240 |
| IMU | PASS | PASS |
| 触摸 | PASS | NOT APPLICABLE |
| 按键 | PASS PWR | PASS A/B/PWR |
| 麦克风 | PASS | PASS |
| 扬声器 | PASS，12 次触发 | PASS，13 次触发 |
| 180 秒循环 | PASS | PASS |

CoreS3 串口命中：

- `PELICAN_DUO_TOUCH_OK`: 120
- `PELICAN_DUO_SPEAKER_OK`: 12
- `PELICAN_DUO_BTN_OK`: 12
- IMU、麦克风、首帧各 1 次

StickS3 串口命中：

- `PELICAN_DUO_BTN_OK`: 39
- `PELICAN_DUO_SPEAKER_OK`: 13
- IMU、麦克风、首帧各 1 次

音频：

- CoreS3：435200 bytes，48 kHz，非零样本 63335，峰峰值 4476
- StickS3：65536 bytes，约 44.1 kHz，非零样本 13228，峰峰值 3899

## 验证边界

- 全部为 QEMU 仿真，不是实物验收。
- 麦克风使用 I2S RX PCM 注入，不是声学采集。
- 扬声器使用 I2S TX PCM 捕获，不是声压或音色验证。
- StickS3 没有触摸面板，不能伪造触摸 PASS。
