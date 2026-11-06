# 证据回填清单

本目录在实际复审结束后添加公开安全的派生证据。当前仅为清单，不代表结果已验证。

- `baseline-summary.json`：原审核根因、原始日志摘要与文件 SHA-256/字节数。
- `regression-summary.json`：定向回归命令、用例数和结果。
- `review-summary.json`：复审源快照、固件哈希、AI、执行和逐项门槛。
- `input-summary.json`：触摸、A、B 分别接受与画面/语义断言结果。
- framebuffer PNG：仅选择证明相关断言的图像，并记录 SHA-256。

不保存固件二进制、凭据、内网地址、服务器路径和唯一任务/会话标识。脱敏文件不得标记 raw。
