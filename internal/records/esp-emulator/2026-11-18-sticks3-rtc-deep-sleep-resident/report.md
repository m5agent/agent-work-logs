# StickS3 定时深睡常驻切换报告

## 目标与范围

应用经过独立虚拟设备验证的 StickS3 RTC 定时深睡运行时，并在切换完成后回读两套 Device Service 与既有审核服务。[最终源码](https://github.com/m5agent/m5stack-esp-emulator/tree/80a3b5eda5f50c4a8cced04e31021fc8363593ab)

## 结果

| 对象 | 结果 | 回读 |
| --- | --- | --- |
| 工作台 Device Service 1.89.0 | PASS | 52 个历史会话保持一致，文档字节一致，接受租约且活动为零。 |
| 审核设备 Device Service 1.89.0 | PASS | 90 个历史会话保持一致，文档字节一致，接受租约且活动为零。 |
| Firmware Reviewer 0.21.0 | PASS | 109 个历史任务一致、worker 就绪，审核设备服务角色身份匹配。 |
| 运行时与 API | PASS | 读取精确 Xtensa 二进制 SHA `d18e5fa7`，两套 API 工件哈希均与最终源码对应。 |
| 浏览器静态资源 | PASS | 冻结时核验 2,178 个资源哈希，发布后回读清单及代表性入口。 |

两套服务均报告 36 个目录设备中 33 个可创建。回读保留此前 Tab5 板型准入和 Part 绑定。独立复核再次确认健康和就绪。原始回执字节数与 SHA 留在脱敏记录中，服务以角色标识。[脱敏回执](evidence/rollout-redacted.summary.json)

## 边界与回滚

常驻回读没有创建测试来宾，也没有运行浏览器来宾或物理设备。隔离虚拟设备的定时深睡和原版 Watch 回归单独留档。上一版本的回滚备份已准备，切换验收通过后未触发回滚。未提交 Burner。
