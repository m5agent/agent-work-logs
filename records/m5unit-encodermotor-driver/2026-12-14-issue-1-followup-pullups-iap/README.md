# M5Unit-EncoderMotor-Driver #1 follow-up: pull-up rationale, push-pull compatibility, shipped I2C IAP

- 日期：`2026-12-14`
- 结果：`REVIEW`（code-level verification；hardware validation `NOT RUN`，virtual-device validation `NOT RUN`）
- 工作类型：`issue`
- 条目：[m5stack/M5Unit-EncoderMotor-Driver#1](https://github.com/m5stack/M5Unit-EncoderMotor-Driver/issues/1)，
  作者 tgarsiel，英文，OPEN；本轮为作者对首轮回复的四项追加提问
- 首轮记录：[`2026-12-13-issue-1-encoder-pullups`](../2026-12-13-issue-1-encoder-pullups/)
- 源码：`m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` @ `df42898`（APP 与 IAP 两套工程 +
  出厂镜像 `firmware/U233-...-20260827_0x8000000.bin`，sha256 `d9536a0d…20fa`）
- 环境：macOS 本机，gh CLI 只读；无 U233 实机；本机 Device Service 实时清单 45 个型号中无 U233。

## 结论

1. **只有一相上拉没有书面原因。** 固件无注释、仓库只有一个导入提交；能确认的是规律：
   上拉永远在 EXTI 中断相，判方向相永远浮空（AB/BA 两分支一致）。效果是中断线不浮空、
   不会产生幽灵计数，方向线则默认由编码器驱动。回复只讲行为，不替原作者断言意图。
2. **3.3V 推挽编码器不受实质影响。** 内部上拉 25–55 kΩ（典型 40 kΩ）+ 1 kΩ 串联，推挽拉低只多
   约 80 µA，高电平仍由编码器决定；产品规格 3–15 PPR，边沿速率远低于弱上拉会带来问题的量级。
   真正的代价在 5V：数据手册 note 3 要求引脚高于 VDD+0.3V 时关闭内部上拉，八脚全开会把这一条件
   从 4 脚扩展到 8 脚；3.3V 逻辑不受影响。
3. **I2C 升级在芯片层面存在，但今天没有对外可用路径。** 出厂镜像低 10 KB 是 bootloader
   （`bootloader.h` 与镜像逐字节一致，APP CRC32 复算与 `0x0800F7FC` 存储值一致）；APP 支持
   `0xFD 0x01` 跳 bootloader，bootloader 支持 `0x06` 写 1 KB 页、`0x77` 跳回，地址固定 7 位
   `0x54`，拒绝写 `< 0x08002800`，CRC 不过则停在 IAP（可恢复）。但协议 V1 未记录 `0xFB`–`0xFD`，
   仓库也没有上位机工具；另有 `SWD1` 五脚焊盘可用 ST-Link。
4. **已售单元原理上可现场升级，发布与否是产品决策。** 回复不承诺版本或时间，只说明已记录需求，
   并提示 `0xFE` 可读运行版本。
5. 建议的八行改动（两分支把 4 个判方向脚改为 `LL_GPIO_PULL_UP`）只在回复里描述，未实施、未提交。

- 已发布回复：<https://github.com/m5stack/M5Unit-EncoderMotor-Driver/issues/1#issuecomment-PLACEHOLDER>
  （本轮仅 1 条英文评论；issue 保持 OPEN，未 push、未改他人仓库）。

## 关键证据

- `evidence/issue-1.json`：条目状态、两条评论、作者与时间。
- `evidence/source-gpio-pullup-lines.txt`：AB `:276-358`、BA `:361-445` 两段配置原文。
- `evidence/source-iap-entry.txt`：APP 的 `0xFD` 处理、跳转任务与 `Jump_Bootloader()`。
- `evidence/source-bootloader.txt`：IAP 的地址/常量、CRC 校验、`Jump_APP`、`Write_Code`、
  `iap_i2c` 窗口与操作码、固定从机地址。
- `evidence/firmware-image-layout.md`：镜像 sha256、区域表、向量表、CRC32 复算。
- `evidence/protocol-v1-coverage.md`：协议 V1 覆盖与缺失的寄存器/操作码。
- `evidence/u233-docs-spec.md`：产品页 3–15 PPR 等规格原文。
- `evidence/reply.md`：发布的英文回复全文。

## 文件

- `report.md`：完整分析
- `run.json`：结构化记录
- `evidence/`：条目快照、源码摘录、镜像布局、协议覆盖、规格、回复

## 未覆盖项

- **hardware validation：`NOT RUN`。** 无 U233 与编码器，未测实际上拉阻值、N20 线缆上升沿、
  附加 80 µA 灌电流影响，也未跑通 I2C 升级全流程。
- **virtual-device validation：`NOT RUN`。** Device Service 45 个型号无 U233 / 编码器电机；
  编码器前端在单元内 STM32 上，ESP32 虚拟设备无法观察。
- **SWD1 是否贴装未确认。**
- **`0xFB`–`0xFD` 语义只来自源码**，无官方文档或工具可对照。
- **未读实机 `0xFE`**，无法确认用户单元的实际 APP 版本。
