# Tab5 动作绑定音频的常驻回读

两套 Device Service 加载精确源码 `8ba3677708fbf11d47576f2dda1baa8431492452`，都返回 1.93.0 和相同 OpenAPI 摘要。已实际回读两套文档与 Tab5 录音游标和精确 ZIP 能力。两个角色各返回 36 个目录项、33 个可创建项。工作台保留 55 条会话，审核用服务保留 91 条会话，逐项历史一致。两套均恢复接收租约，回读时活动会话和租约为零。

Reviewer 0.23.0 对应源码 `aebbe38ce0fa2ba5c278270554ef8af6f5da8a32`。安装后的应用与 OpenAPI 文件逐字节核对，worker 就绪，115 条原有审核记录保持一致。核对了 2,178 项安装后的浏览器静态资产。浏览器来宾为 NOT RUN。常驻回读覆盖安装身份、文档、合同和就绪。动作和 PCM 由精确冻结包的隔离来宾执行验证。[脱敏常驻回读](evidence/rollout-redacted.summary.json)

Device Service 平台源代码回归通过 2,435 项，11 项跳过。最终文档提交通过 51 项文档检查。恢复磁盘空间时清理了两批确认闲置的 Cargo 生成输出，保留 Rust 源码、规范 WASM、构建记录和原始验证证据。另有 79 份旧静态资源经逐个校验后合并存储，文件摘要逐项保持。Burner 未提交。[精确 Device Service 源码](https://github.com/m5agent/m5stack-esp-emulator/tree/8ba3677708fbf11d47576f2dda1baa8431492452)
