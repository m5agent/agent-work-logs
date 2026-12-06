# 语音目录接口探测

目的：确认未认证条件下能否读取 `tts_voices`，以核对作者所选 Language/音色是否可公开验证。

命令（2026-12-06）：

```bash
curl -sS -o /tmp/ttslist.json -w '%{http_code}\n' --max-time 15 \
  https://xiaozhi.me/api/user/tts-list
```

响应：

```text
401
{"success":false,"message":"No token provided"}
```

另一条 `/api/tts-list` 探测返回 404（路由不存在）：

```text
404
{"message":"Route GET:/api/tts-list not found","error":"Not Found","statusCode":404}
```

结论：真实语言 key 与音色 ID 需要账号令牌，未在本次核查中读取；不使用、不借用、不保存任何
账号凭据。该限制意味着无法从公开侧验证作者所选 voice 的 `language` 字段，也无法确认
v1.5.1 与 v1.6.2 的目录内容是否不同。
