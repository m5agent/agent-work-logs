# Tab5 SDMMC 写入时间戳常驻回读

Device Service 主线使用 `15724035425f9d64cb69d752ebb359e4e2458022`，
Reviewer 主线使用 `2246e07ea10b6963e2c0096d1d2ba6e4187e3f47`。
服务在切换前对自有会话和任务历史建立回读基线，切换后复查两个 Device
Service 角色、Reviewer 运行文件和配套接口。原生运行时、Tab5 Part 和
固件准入列表沿用已验证的配置。

两个 Device Service 角色的 API 和已核验文档与冻结发布包逐字节一致。
Tab5 报告 `interface=sdmmc` 和 `write_stamp=true`，Cardputer SPI
保持既有能力。两个角色可接受租约，当前无活动租约。Reviewer 的安装文件
与候选一致，worker 就绪，关联的 Device Service 角色身份匹配。已保留的
设备会话和 Reviewer 任务逐项回读一致。

独立正例与原版对照使用同一冻结发布源。实际触摸后的写入时间戳由已准入的
原生会话观察，停机后的 FAT 文件另行验证。常驻回读确认部署状态、接口、
历史保留和能力发布。该步骤没有新增常驻来宾运行，未执行实机验证或 Burner
提交。镜像内容、会话 ID、进程信息和服务配置保存在原始回读环境。
[脱敏回读摘要](evidence/final-live-readback.summary.json)
