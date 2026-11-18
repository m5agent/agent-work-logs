# Tab5 SDMMC Device Service 1.90.0 常驻切换报告

[最终源码](https://github.com/m5agent/m5stack-esp-emulator/tree/57d397462e661e608e7c3ae2a878e80527d08e84) · [主线 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44264392999)

## 切换前后

切换前遇到活动任务，空闲检查阻止继续。等待任务结束后再切换，未中断使用中的任务。复核回读如下。

| 对象 | 结果 | 回读 |
| --- | --- | --- |
| 工作台 Device Service 1.90.0 | PASS | 55 个历史会话一致，文档字节一致，接受租约，活动租约及会话为零。 |
| 审核设备 Device Service 1.90.0 | PASS | 91 个历史会话一致，文档字节一致，接受租约，活动租约及会话为零。 |
| Firmware Reviewer 0.21.0 | PASS | 112 个任务历史一致，工件文件回读一致，worker 就绪，审核设备服务角色匹配。 |
| Tab5 原生能力回读 | PASS | slot 0 能力就绪，原版准入配置及板级部件绑定保持一致。Cardputer SPI SD 能力保持一致。 |
| 浏览器静态资源 | PASS | 冻结时核对 2,178 个资源哈希。清单和代表性入口共核对八项。 |

两套 Device Service 回读 OpenAPI SHA-256 `28e57b04345a9bf6b5e65b1cb8e0a44d11bdb734d15a69581ebd6e60ad78cb55`。Reviewer 回读 OpenAPI SHA-256 `60e185f8936c0ae46520c034592aad682f387c321e993dcdebb6c6cfff0a7e90`。两套设备服务合计六项文档回读与源工件一致。独立的第二轮回读再次确认就绪。[脱敏回执](evidence/rollout-redacted.summary.json)

## 验收边界

常驻回读验证服务切换、迁移完整性及能力发布。隔离虚拟设备通过标准 API 验证 Tab5 SDMMC 挂载、读写、复位和导出。常驻验收未运行新的来宾或物理测试。回滚备份已准备，未触发回滚。未提交 Burner。脱敏回执使用服务角色，不含内部端点、路径、进程、会话及设备标识。
