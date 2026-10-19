# M5Burner 自动化固件审查：现网 API 与 esp-emulator 联调探测

- 日期：`2026-10-20`
- 结果：`PASS`（API pending / claim / 下载校验链路已验证）；`BLOCKED`（当前待审固件无法通过本次软件仿真完成最终审核）
- 工作类型：`service_debug`
- 问题来源：用户要求只做自动化固件审核，并验证现有 Agent Review API 与 esp-emulator 是否可承担
- 环境：macOS Apple Silicon、现有 Agent Review token、`esp-emu 0.49.0`、ESP-IDF v5.5.5、Device Test Center 只读接口

## 结论

自动化固件审核可以做成一个**独立、窄范围服务**。现网 API 已补齐 claim 和 idempotency 基础能力，pending、claim、下载和 SHA-256 校验均可工作。

但当前不能把 esp-emulator 当成最终审核 oracle：

- 当前 3 个待审版本使用同一个 8 MB ESP32-S3 UIFlow BIN；
- 服务端声明设备为 `Air Quality / AIR_QUALITY`，BIN 文件名却明确是 StickS3；
- 测试中心没有 Air Quality 设备；
- esp-emu 能完成 ROM 和二级 bootloader，但应用在 I2C 初始化阶段反复报错，60 秒内没有进入 UIFlow 应用层。

因此当前能自动完成的是**发现、领取、下载、哈希校验、镜像/分区识别、设备一致性检查、仿真启动探测和阻塞结论生成**；不能在这个用例上给最终 `passed=true`。

## 关键证据

- `evidence/api-current.md`
- `evidence/probe-summary.json`
- `evidence/dry-run-review.json`
- `evidence/emulator-boot.log`
- `evidence/partition-table.csv`
- `evidence/app-image-info.txt`
- `evidence/device-pool-summary.json`

## 未覆盖项

没有提交最终 `passed` 或 `rejected`；没有烧录、复位、上电、REPL 或相机取证。领取任务只用于验证接口，未保存租赁 token，服务端会在租约到期后恢复。
