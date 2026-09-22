# 渲染验证输出

## composition 列表

```
MyComp    30      1280x720       60 (2.00 sec)
```

## 渲染

| 步骤 | 输出 |
| --- | --- |
| 静帧 | `Rendered 1/1` → 20KB PNG |
| 视频 | `Rendered 60/60`、`Encoded 60/60` |

## ffprobe 校验

```
codec_name=h264
width=1280
height=720
r_frame_rate=30/1
nb_frames=60
duration=2.000000
size=5357
```

## 说明

画面内容为空白，因为脚手架模板本身没有内容；本步骤只验证渲染管线。
产物已在验证后清理。
