# Device Service 1.92.0 的 Tab5 UserDemo 常驻回读

常驻协调切换采用源码 `1c2eb72d3b7e517e2ceb487c408708a5b800a8c8`。工作台与审核用 Device Service 都返回 1.92.0，接口 SHA-256 为 `87f44a1b3180ccc9cc6e8d77e39e260f4734890a848b4fc9840908fe20181ccd`，实际服务文档逐字节回读一致。两个角色各返回 36 个目录项、33 个可创建项，并已恢复接收租约。工作台保留 55 条历史，审核用 Device Service 保留 91 条历史，记录逐项一致。两套均无活动会话或租约。

Reviewer 0.22.0 并入协调回读。应用文件与 OpenAPI 合同摘要匹配，worker 就绪，114 条已有审核记录保留且一致。已比较 2,178 项安装后的浏览器静态资产。浏览器来宾验证为 NOT RUN。[脱敏回读](evidence/rollout-redacted.summary.json)

精确冻结包在隔离原生设备通过同一原版的播放和空闲对照。安装后的验证覆盖身份、合同、文档和服务就绪。最终平台套件共检查 2,445 项，8 跳过，余项通过。两份已被替代且无占用的暂存包移除，共释放 2,410,344 KiB 已分配空间；保留回退版本、精确证据及试验记录。Burner 未提交。[源码固定提交](https://github.com/m5agent/m5stack-esp-emulator/tree/1c2eb72d3b7e517e2ceb487c408708a5b800a8c8)
