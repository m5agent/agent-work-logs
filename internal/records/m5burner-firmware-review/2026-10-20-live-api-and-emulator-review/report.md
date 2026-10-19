# 自动化固件审查现网 API 与 esp-emulator 联调报告

## 背景

目标是验证两件事：

1. 现有 M5Burner Agent Review API 是否足以驱动自动审核；
2. esp-emulator 是否能作为自动化固件审核的纯软件执行层。

本次只做只读/非最终动作：未提交 pass/reject，未烧录设备，未修改生产数据。

## API 实测

- OpenAPI：HTTP 200，99 个 path。
- Agent Review：6 个 path。
- 待审固件版本：3 条。
- 待审资料修订：2 条。
- `POST /firmware-reviews/claim` 实测成功，返回：
  - `leaseId`
  - 一次性 `token`
  - `expiresAt`
- 领取后该 version 从 pending 列表消失；pending 从 3 条变为 2 条。
- 提交 schema 已要求 `leaseToken`，并支持 `idempotencyKey`。
- 仍缺：单条详情、审核历史、分阶段结果、证据上传、显式 release/续租接口。

## 当前待审样本

| 属性 | 值 |
| --- | --- |
| firmwareName | `ceshi111111` |
| versionName | `33` / `123` / `99` |
| deviceNames | `Air Quality` |
| deviceCodes | `AIR_QUALITY` |
| BIN 文件名 | `uiflow-...-esp32s3-spiram-8mb-sticks3-v2.4.6-20260623.bin` |
| 大小 | 8,384,512 bytes |
| SHA-256 | `1d79fd1909f591b9a3535da4994bf6a3704cddedc57ceb98494f0af5bb323437` |

三个待审版本的 BIN 完全同哈希，服务端没有可见的去重/重复制品提示。描述字段为 `11`、`12`、`123` 等占位内容。

## 下载与静态检查

- 声明大小与实际大小一致。
- 实际复算 SHA-256 与声明完全一致。
- ESP 镜像合法：ESP32-S3，bootloader 与 app checksum / validation hash 有效。
- 分区表：
  - `factory` app @ `0x10000`，5316K
  - `sys` FAT 1M
  - `vfs` FAT 1784K
- 关键冲突：服务端声明 `AIR_QUALITY`，但制品文件名明确指向 StickS3 UIFlow2。

## esp-emulator 实测

执行：

```text
esp-emu 0.49.0
--chip esp32s3
--psram-size 8M
--firmware <verified bin>
--console uart0
--timeout 60s
```

结果：

- ROM 启动 PASS
- 二级 bootloader 加载 PASS
- app 启动后反复出现：
  `E i2c.master: this port has not been initialized, please initialize it first`
- 60 秒内没有 UIFlow/MicroPython 应用提示符，没有可用功能证据。

结论：esp-emu 能用于预检/早期启动诊断，但当前外设模型不足以完成这个真实产品固件的应用级审核。

## 设备池

- 5 个节点在线且 idle/allocatable。
- 没有 Air Quality profile/display name。
- 存在 StickS3 节点，但待审对象声明的设备不是 StickS3，不能用替代机型直接放行。
- 若要用 StickS3 测试，必须先由审核方确认制品/设备声明矛盾属于数据错误还是上架目标错误。

## 可行的自动化分级

### 可自动执行

- pending 拉取
- claim / lease
- BIN 下载
- SHA-256 与大小校验
- ESP image / partition / chip 解析
- 描述字段解析与占位/违规规则
- 设备声明与制品元数据一致性检查
- 重复 BIN 检测
- 对不需要外部外设的固件做 esp-emu 启动/协议测试
- 产出结构化阻塞报告

### 需要人工或真机

- 当前 Air Quality/StickS3 冲突的最终定性
- 依赖 I2C/SPI/GPIO/屏幕/触摸/PMIC 的固件
- 烧录、启动、业务功能和屏幕/电气证据
- 最终 pass/reject 结论

## 建议

把“自动化固件审核”实现为一个本地窄服务，而不是让审查 Agent 直连 Burner 和设备中心：

```text
M5Burner Agent API
  → Review Broker（token / claim / idempotency / evidence）
  → 内容 + 静态 + 仿真检查
  → 设备池匹配
  → Device Test Center（仅真机阶段）
  → 最终证据与结论
```

当前这一轮证明 API 侧已经可以做发现、领取和制品核验；要完成端到端自动审核，还需要：

1. 服务端补单条详情 / 历史 / 证据 / 释放租约；
2. 设备声明使用 machine-readable model/SKU 并校验；
3. 上游 esp-emulator 提供 I2C/SPI/GPIO 外设桥，或固件提供 HAL sim 模式；
4. 最终硬件结论继续由 Device Test Center 校验。
