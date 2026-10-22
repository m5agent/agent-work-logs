# ESP 虚拟设备热门固件烧录验证

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`
- 问题来源：用户要求验证 M5Burner 热门固件能否烧录到虚拟设备，并在启动异常时保留寄存器/QOM 证据。
- 源码版本：`esp-emulator @ bb0c5b3`
- 环境：本机 Device Service `/api/v1`、QEMU 板级后端、`esp-emu 0.50.0` 虚拟烧录辅助。

## 结论

抽样 7 个热点固件，覆盖 StickS3、CoreS3、StopWatch、Cardputer ADV、Nesso N1 和 NanoC6。7 个镜像均成功写入独立虚拟 Flash，会话历史均保留。

烧录层为 `PASS`，启动和视觉层为 `PARTIAL`：CoreS3 UserDemo 与 StopWatch User Demo 出现了有效首帧；其余部分固件出现启动断言、只走到 bootloader，或没有可用画面。该结果证明“能烧录”不能自动等同于“能在模拟器中完整运行”。

## 关键证据

- 7/7 会话的 `flash.verified=true`，且每个会话使用独立 Flash 副本。
- 7/7 会话生成 QOM 快照；StickS3 同时取得 M5PM1 与 BMI270 运行时状态。
- CoreS3 UserDemo 与 StopWatch User Demo 的首帧已保存。
- 静态分析发现 2 个 OTA 布局镜像因未写入的备用 OTA 分区被误判为整体无效，但主应用分区和启动日志均有效。

## 文件

- `report.md`：完整执行、逐固件结果和问题分类
- `run.json`：结构化结果与会话索引
- `evidence/results.json`：全部会话、串口摘要、截图指标和 QOM 信息
- `evidence/*-evidence.zip`：Device Service 导出的独立会话证据
- `evidence/*-qom.json`：每个会话的 QOM 快照
- `evidence/*-state.json`：Device Service 标准化运行状态响应
- `evidence/cores3-userdemo.png`、`evidence/stopwatch-userdemo.png`：有效首帧

## 未覆盖项

- 未做真机验证。
- 未验证固件的云端账号、SD 卡素材、无线射频、显示驱动全组合和长期稳定性。
- 除 StickS3 外，其他设备尚未提供标准化 `device-state` 模型，目前用 QOM 快照补证。
- 本次是抽样，不代表 M5Burner 全部热门固件或全部版本。
