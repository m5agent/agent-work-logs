# m5stack/m5stack-linux-dtoverlays #24：Cardputer.Q（M5IO-HUB v2 / 音频 / 外设）大型 PR 复核

- 日期：`2026-12-17`
- 结果：`REVIEW`（代码级复核与 DTB 编译检查完成；发现 4 项应修复问题；硬件、虚拟机、内核模块构建均未执行）
- 工作类型：`pr_review`
- 条目：[m5stack/m5stack-linux-dtoverlays#24](https://github.com/m5stack/m5stack-linux-dtoverlays/pull/24)
  「Cardputer.q」，作者 dianjixz（组织成员），英文/无正文，OPEN，无历史评论与 review
- 源码：PR head `a89f58f3f0cea4b1ad70d1339464bc971204ad1f`，base `main`
  `45e93790b16ebe7b48191903315b05f025675b82`；3 个提交，69 文件，`+21223/-182`
- 环境：macOS arm64；本机无 Cardputer.Q 硬件；本地 Device Service 只有
  `cardputer` / `cardputer-adv`（esp32sim）和不可创建的 `cardputer-zero`
  （`backend_ready=false`、`creatable=false`），没有 `cardputer-q` profile；
  本机无 Linux 内核树/头文件，无法编译或加载内核模块
- 已发布回复：<https://github.com/m5stack/m5stack-linux-dtoverlays/pull/24#issuecomment-7801713750>
  （1 条，英文；PR 仍 OPEN，未 close、未 push 上游）
- 证据等级：**code-level verification**（含 DTB 编译与 Python/shell 语法检查；不冒充
  host harness、virtual-device 或 hardware validation）

## 结论

PR 规模很大（Cardputer.Q 板级支持、M5IO-HUB v2 驱动栈、音频、面板、PMIC、IMU、
BQ27220 共存改造与工具），当前 head 存在代码级应修复问题，未达到可合并状态：

1. `wcd-mbhc-v2.c:292-301` 对 jack 状态位整体取反，拔出时会把
   HEADPHONE|MICROPHONE|LINEOUT|MECHANICAL 全部报为存在，插入耳机时类型位也错位，
   会破坏 UCM/桌面自动切换。
2. `m5io-hub-core.c` 的 OTA 独占保护有两个缺口：DATA API 不经过
   `m5io_hub_api_enter()` / `active_apis` 计数（`:823-836` 等），且
   `m5io_hub_ota_bus_lock()` 在 phase 1 前清掉 `ota_active`（`:4866-4867`），
   其他线程可在 OTA 期间并发提交 TOKEN/DATA 请求。
3. 批量接收越界帧仍会被继续分发并 ACK：`m5io_hub_batch_account()` 返回 void，
   `m5io_hub_rx_frame_handle()` 在它设置 `rx_discard=true` 后仍继续处理当前帧
   （`:2001-2031`、`:2064-2068`）。
4. PM4125 MBHC micbias 编码混用 1.6 V 与 1.0 V 两种换算，且
   `pm4125_set_micbias_data()` 把未移位的字段值直接传给 `regmap_update_bits()`
   （`:1554-1555`，字段为 `GENMASK(7,3)`）。

非阻塞问题包括：Linux 6.17–6.19 下 `gpio_chip.set` 版本判断写成了 7.0；
`m5io-hub-i2c` probe 在非法子节点路径上 `ret=0` 返回成功；CardputerQ Makefile
单独 `install-tca8418` 装错 udev 规则且 `KERNEL_OUT` 传参错误；
`m5hub_main_probe.py` 仍使用已废弃的 FUNC0/CRC-16 帧格式；`m5pmic` README
残留开发者绝对路径；`spidev-hotload-overlay.dts` 引用的构建脚本缺失。

## 关键证据

- `evidence/dtbo-build.txt`：用 upstream dt-bindings 头 + clang 预处理 + `dtc 1.8.1`
  编译 `cardputerq-overlay.dts`、`spidev-hotload-overlay.dts`、`jd9852a.dts`、
  `bq27220_v3/v5.dts` 全部 `exit=0`；`cardputerq-overlay` 有 serial/reg 与
  sensor@10 的 address-cells 警告。
- `evidence/host-checks.txt`：5 个 Python 工具及 bq 工具 `py_compile` 通过；
  `sh -n` / `bash -n` 通过；内核模块构建 `NOT RUN`。
- `evidence/device-service-summary.txt`：本地 Device Service 实时 profile 摘要，
  无 `cardputer-q`，`cardputer-zero` 不可创建/未就绪。
- `evidence/pr-metadata.json.txt`、`evidence/pr-scope.txt`：PR 状态、空正文、提交与
  diffstat。
- `report.md`：逐条 file:line 依据与影响分析。

## 未覆盖项

- hardware validation：`NOT RUN`。无 Cardputer.Q / Arduino UNO Q 硬件。
- virtual-device validation：`NOT RUN`。无 Cardputer.Q profile；`cardputer-zero`
  不可创建且为 Linux ARM64 后端，不是 ESP32 仿真路径。
- 内核模块构建、modpost、insmod：`NOT RUN`。本机无 Linux 内核树/头文件。
- 真实 OTA、音频 jack 检测、M5IO-HUB 协议时序、面板/摄像头输出：`NOT RUN`。
