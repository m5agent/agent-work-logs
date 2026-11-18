# Device Service 1.97.0 具名网关恢复常驻回读

工作台与审核用 Device Service 均切换到 `8fea7bb182afc0094b8c42461673459bb8f1d965`，OpenAPI SHA-256 为 `045a0b29b7b6c3983493b9a59fb3f4b6851f00854239e43740df2137efb745de`。两套角色分别保留 55 条和 92 条历史，均可接受租约、列出 36 个型号并支持创建其中 33 个，接口与文档回读字节一致，验收时活跃会话及租约均为零。

Reviewer 保持源码 `a295e0173a0e3157c120de8ba6fcec128aa665c1`、版本 0.26.0 及相同应用文件，保留 121 条历史，worker 就绪并连接到验收后的设备角色。Device Service 仍公开 `review-v1` 创建恢复能力，未提交 Burner。

独立重复常驻读回通过，具名网关中断恢复的固件执行来自另行隔离的 Linux VM 实验。[有界回执](evidence/resident-named-gateway.summary.json)
