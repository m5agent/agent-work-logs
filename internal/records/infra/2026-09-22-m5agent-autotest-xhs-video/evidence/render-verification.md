# 渲染与产物校验（2026-09-22）

## 命令

```bash
npx remotion render M5AgentAutoTest out/m5agent-autotest.mp4 --codec=h264 --crf=20
```

渲染输出尾部：`Rendered 1600/1600`、`Encoded 1600/1600`，总耗时约 5 分钟（含打包），
产物 `6.5 MB`。

## ffprobe 校验

```text
index=0
codec_name=h264
codec_type=video
width=1080
height=1920
r_frame_rate=30/1
nb_frames=1600
index=1
codec_name=aac
codec_type=audio
sample_rate=48000
channels=2
nb_frames=2502
duration=53.376000
size=6539785
bit_rate=980183
```

## 音轨电平

```text
mean_volume: -21.8 dB
max_volume: -5.2 dB
```

配音与合成铺底音混合后留有动态余量，未削顶。

## 抽帧复核

`stills/frame-*.png` 取自成片（非工程预览），逐幕确认：

| 帧 | 场景 | 复核结果 |
| --- | --- | --- |
| 80 | 开场钩子 | “一句话需求 / 全程无人值守”两行完整不折行 |
| 620 | 构建矩阵 | 4 行矩阵 + `succeeded` 全部在画面内 |
| 826 | 实机烧录 | 相机实拍卡片、LCD 高亮框、机位标签完整 |
| 1030 | 串口证据 | 终端 5 行日志与两条绿色校验项完整 |
| 1220 | 自检定位 | 告警框、定位说明、隔离结论三块不重叠 |
| 1405 | 收尾还原 | 4 条还原条目 + 归档尾注在画面内 |
| 1595 | 品牌落版 | Logo、`M5AGENT`、副标题居中 |

## 说明

首轮抽帧发现两个版式问题并已修复后重渲：开场主标题 150px 在 1080 宽下折行；
实机场景相机画面推镜过小导致屏幕主体不突出。两处修复均在最终成片中复核通过。
