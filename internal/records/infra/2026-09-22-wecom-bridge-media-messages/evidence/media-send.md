# 媒体发送实测输出

先暂停桥接释放长连接，再用与桥接相同的两道 SDK 调用发送，避免两条长连接互相踢下线。

```text
暂停桥接: 已停止
目标群: M5 AI推进小组
图片: runtime-camera-1-build-example.jpg (12K, 640x480 JPEG)

authenticated
uploaded: <media_id 前 8 位>… | create: <时间戳>
send errcode: 0 | errmsg: ok

恢复桥接: 长连接重新认证成功
```

## 说明

- 上传与发送是官方 SDK 的两步调用，与桥接代码中的 `sendMedia()` 完全一致；
- `errcode 0` 是平台的成功响应；消息内容无法回读（读取接口未开通）。
- 测试脚本用后即删。
