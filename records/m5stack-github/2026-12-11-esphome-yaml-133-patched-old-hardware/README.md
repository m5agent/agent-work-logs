# m5stack/esphome-yaml #133 — 旧批次硬件补丁仍无帧：YAML SCCB 过滤不等于厂商驱动

- 日期：`2026-12-11`
- 结果：`REVIEW`（作者实机日志 + 补丁 YAML/二进制与驱动源码级核对；hardware / virtual-device 均 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第九轮评论
  （`2026-12-11T11:54:34Z`，comment id `7619572879`：刷 `@parker-int64` 提供的 pre-built
  patched 固件仍 `Got invalid frame`；HA 里实体正常、只有图像没有；自建与 pre-built 表现一致）
- 源码/固件版本：ESPHome `2026.11.0`；`espressif/esp32-camera` `v2.1.7`；
  patched 资产 `unit-cams3-5mp-patch.factory.bin` sha256
  `2d0a694f91f4f686bceda90fcf3ad1ac15e3ebfc1acc3a89e2b534b5e2985d55`；
  patched zip sha256 `9de3f39a7188c4eb8fc6e69c83ed3de1bc5eb598b00a32bd9d165553b46866c7`
- 环境：macOS 主机只读核对；本机 Device Service `/api/v1/devices` 45 个 profile，
  相机板只有 `AtomS3R-CAM`、`TimerCamera`，无 `unit-cams3-5mp`

## 结论

1. **新增日志确认这是旧批次硬件。** `cam_ver: PY260 0x0200 = 0xFF (old hardware)`
   与 M5Stack 官方 Arduino 文档的判定一致（`0x01` = new，`0xFF` = old）。因此
   `@parker-int64` 的版本探测逻辑生效，本次运行走的是旧批次路径。
2. **补丁固件仍然没有帧，且不是 HA 显示问题。** 日志只覆盖启动后约 18 秒，
   60 秒统计行本来就不会出现；判据是启动后每约 4 秒一次的
   `Got invalid frame from camera!`，且没有任何一帧成功；
   相机组件 `setup()` 成功、I2C `0x1F` 可访问、8 MB PSRAM 正常。HA 端“只有图像没有”
   是结果，不是原因。
3. **FHD 缓冲溢出已被排除。** patched 配置把 JPEG 缓冲固定为 `1,048,576 B`，FHD
   不再触发 `FB-OVF`；二进制里 `FB-OVF` 字符串存在（该输出是无条件 `ets_printf`），
   但日志中一次都没有出现。因此本次是“模组没有交出有效 JPEG”，不是“帧到了但装不下”。
4. **补丁的旧硬件处理只是 SCCB 写过滤，不足以替代厂商初始化。** 补丁在
   `SCCB_Write16` 外层丢弃 `0x0200`/`0x0201` 的写入，并把 `0x012A` 的质量值压到
   `0x02`。但 `mega_ccm` 的 `set_framesize` 在 QVGA/VGA/HD/UXGA/FHD 每个分支里都会写
   `SYSTEM_CLK_DIV_REG`/`SYSTEM_PLL_DIV_REG`（`mega_ccm.c:99-126`）；返回成功但不写，
   并不等于按旧批次要求配置时钟/PLL。日志证明这个过滤没有恢复出帧。
5. **M5 的旧硬件支持是另一份预编译相机库，不是 YAML 层过滤。** M5Stack 官方
   Arduino 文档明确要求旧硬件用户替换 `libespressif__esp32-camera.a`；该库的
   `mega_ccm.c.obj` 暴露 `get_reg`/`set_reg`、`set_flip`/`set_mirror` 等寄存器级接口，
   而上游 v2.1.7 的 `mega_ccm` 把 `get_reg`/`set_reg` 设为 `NULL`，且
   `mega_ccm_default_regs` 定义后从未被引用。这解释了为什么 YAML 包装层无法复现
   厂商旧批次行为：缺的是驱动初始化/寄存器处理，不是某几个写操作。
6. **可先做的最小实机实验是把启动分辨率改成 QVGA。** 当前 patched 构建以 FHD
   **启动**；运行时改分辨率只重编程 sensor，不会重新初始化模组，也不会重分配缓冲。
   厂商 `CameraWebServer` 对这块板使用 `FRAMESIZE_QVGA`，issue #91 也报告 QVGA 是
   可靠模式。把 `cam_frame_width/height` 改为 `320/240` 后冷启动，是判断“补丁的
   初始化路径是否在 QVGA 下可用”的最低成本实验；若仍无帧，则回到驱动缺口。
7. **当前日志仍无法区分 NO-SOI 与完全无数据。** `cam_hal` 的 `NO-SOI` 输出受
   `#if CONFIG_LOG_DEFAULT_LEVEL >= 2` 控制（`cam_hal.c:118`），ESPHome 的
   `esp32.framework.log_level` 默认 `ERROR`（`esp32/__init__.py:2295`）；
   `logger: level: DEBUG` 只影响运行时 ESPHome logger。patched 二进制里没有
   `NO-SOI`/`Allocating` 字符串，正与此一致。下一次构建加
   `esp32: framework: log_level: DEBUG` 才能看到这两类行。

## 后续：维护者已接手

`2026-12-11T12:04:32Z`，维护者 `parker-int64` 在同一 issue 回复（comment `7619842074`）：
日志确认是旧硬件，`esp-camera` 新库与旧硬件的寄存器布局不兼容，需要找到同款旧硬件做
兼容性测试。该回复已经覆盖作者本轮报告的核心结论，并明确了维护者侧的下一步；因此
m5agent 本轮不再追加评论，避免重复，分析记录留档。原文见
`evidence/maintainer-comment-26.txt`。

## 关键证据

- 作者第九轮原文：`evidence/author-comment-25.txt`
- 维护者接手回复：`evidence/maintainer-comment-26.txt`
- 日志脱敏摘录（`0x0200 = 0xFF`、FHD、启动后无成功帧、无 `FB-OVF`）：
  `evidence/author-log-patched-redacted.txt`
- patched YAML 的 SCCB 过滤与 1 MB 缓冲：`evidence/patched-yaml-old-hw.txt`
- patched 二进制字符串（`NO-SOI`/`Allocating` 缺失、`FB-OVF` 存在）：
  `evidence/patched-binary-strings.txt`
- 上游 `mega_ccm` 的每模式时钟/PLL 写入、`get_reg`/`set_reg = NULL`、默认表未引用：
  `evidence/mega-ccm-frame-size-clock.txt`
- M5 旧硬件要替换相机库、以及厂商示例以 QVGA 启动：
  `evidence/m5-old-hardware-library.txt`
- M5 替换库的 `mega_ccm.c.obj` 符号：`evidence/m5-library-symbols.txt`
- `NO-SOI` 的编译期门控与 ESPHome 默认 `log_level: ERROR`：
  `evidence/cam-hal-no-soi-gate.txt`
- 仓库 main 的 `unit-cams3-5mp` base 仍是上游 PY260 处理、仍以 FHD 启动：
  `evidence/published-base-still-upstream.txt`
- Device Service 无该机型 profile：`evidence/device-service-camera-profiles.txt`

## 文件

- `report.md`：逐条分析、证据边界与建议
- `run.json`：结构化记录
- `evidence/`：作者原文、脱敏日志、YAML/二进制、驱动源码、M5 库符号、服务 profile

## 未覆盖项

- 无该机型实机：没有执行 QVGA 冷启动、没有回读 PY260 寄存器、没有复现/否定补丁。
- patched zip 只有 `.factory.bin`，没有 `.elf`/map，无法确认
  `-Wl,--wrap=SCCB_Write16` 是否实际链接；若未链接，该构建等价于上游驱动。
- 无法从本次日志区分 `NO-SOI` 与完全无数据；需要 `framework: log_level: DEBUG` 重编。
- 旧批次是否支持 FHD/VGA 仍未验证；厂商示例与 issue #91 只证明 QVGA 可靠。
- virtual-device `NOT RUN`：Device Service 无 `unit-cams3-5mp` profile，模拟器不建模
  DVP/PY260 取帧；host 侧源码/二进制核对不算 virtual-device validation。
