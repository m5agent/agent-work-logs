# M5GFX #487 Touch_ST7123 轮询保护与单事务读取评审

- 日期：`2026-12-31`
- 结果：`PARTIAL`（`code-level verification` + `build` + 虚拟 Tab5 尝试；虚拟设备因模拟器模型限制未能验证单事务读取；实机与 #486 鬼点抑制 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#487](https://github.com/m5stack/M5GFX/pull/487)
  「Touch_ST7123: gate idle reads on INT, rate-limit polling, and read in one transaction」，
  作者 `ainyan03`，英文，OPEN；评审时 comments / reviews 为 0 / 0
- 源码：PR head `7e0ca26ffbc35161d9fd4aee8108b020cffe243c`
  （base `develop` `376520f80092234328d69692982a8bb42d29b811`；2 文件，+109/-34）
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13；
  FQBN `esp32:esp32:m5stack_tab5`；本机 Device Service `tab5` profile
  （`esp32sim`，runtime commit `ae609f38`，720x1280，ST7123 模型）；无实机

## 结论

PR 描述的三项改动与 diff 一致，代码级逻辑未发现阻塞问题：

1. `init()` 将 `pin_int` 设为输入；`_last_count == 0` 且 `pin_int >= 0` 且 INT 为高时
   `getTouchRaw()` 直接返回 0；按下期间（`_last_count > 0`）忽略 INT 电平，仍按 10 ms
   最小间隔轮询。
2. 用 `millis()` 限制两次 I2C 读取间隔至少 10 ms，窗口内返回 `_last_points` 中缓存的最多
   `count` 个触点，同时缓存全部活动触点。
3. `_read_fw_info()` 缓存 `max_touches`（1..10 之外回退到 10）；`getTouchRaw()` 从 `0x0010`
   一次读取 `4 + 7 * max_touches` 字节（10 点时 74 字节），解析 `adv_info.with_coord` 与
   坐标表；缺失时只回退查询一次 `0x0009`。

虚拟 Tab5 尝试结果：base develop 构建在虚拟设备上可正常读取注入的 tap/hold；PR head 构建在
同一探针上返回 0 点、控制器报告 acknowledged 0/2。根因在模拟器的 ST7123 模型：它只在 I2C
读事务起始寄存器为 `0x0014` 时才刷新坐标报告，而 PR 的单事务从 `0x0010` 开始，因此取到的是
`adv_info=0x08` 加零坐标。该结果不能外推为实机结论（作者已在两台 Tab5 上实测 `0x0010` 起始的
单事务读取）；它说明本机模拟器模型尚不支持此读取形状，需要模型更新后才能做虚拟设备回归。

主要风险/未覆盖项：

- 仅 Tab5 实机测过（ST7121 FW 01、ST7123 FW 03）；同样实例化 `Touch_ST7123` 的 `stampp4xhub`
  配置（`int_pin = 2`）未验证，INT 门控假定 INT 低有效且空闲为高，适用于所有 `pin_int >= 0` 的配置。
- 10 ms 下限对调用者无条件生效（`pin_int = -1` 也生效）；小于约 10 ms 的状态变化可能被缓存
  掩盖，这是标题注释里已说明的取舍。
- 若 #486 的 10 ms 无鬼点阈值是严格下限，需注意 `millis()` 为 1 ms 粒度且 `_last_update`
  在读事务前记录，实际读起始间隔在特定相位下可能略小于 10 ms（约 9 ms）；另外读取失败时
  `_last_count` 被清 0，会立即表现为一次释放并重新武装空闲 INT 门控。
- #486 条件下的鬼点抑制只是推断：作者未在本机复现空闲鬼点，本记录也未做硬件验证。

## 关键证据

- 构建与镜像：base develop merged SHA256
  `818d64d2bf2482d7388b5637f2cc239589d13b8c0e095e6f5d39bb8afe7527cf`；
  PR head merged SHA256 `30d30372c554345fb96c231107326ee43e0952172202b6e12950f435f010e539`；
  均为 16 MiB，Arduino-ESP32 3.3.13 构建通过。
- 虚拟 Tab5 profile：`supported=true`、`creatable=true`、`backend_ready=true`、
  `runtime=esp32sim`、`peripheral_status=partial`、`display.touch=true`。
- base：空闲 4/11 ms 每次调用均约 2.2 ms（三次读）；注入 tap `(310,608)` 11 帧、
  `(0,650)` 4 ms 轮询 30 帧、1 s hold `(0,650)` 91 帧，tap 报告 acknowledged 2/2。
- PR head：空闲 4/11 ms 调用 0-1 us（INT 门控跳过 I2C，0 帧）；注入 tap/hold 全部 0 点，
  tap 报告 acknowledged 0/2。
- 诊断构建（本地驱动副本在首读为空时额外读一次 `0x0014`）：首读 `0x0010` 39 字节得到
  `adv=0x08`、坐标全 0；随后 `0x0009=5`、`0x0014` 7 字节返回
  `81 36 02 60 14 14 00`（x=310, y=608, area=20, intensity=20），之后 `0x0010` 单读才返回坐标。

## 文件

- `report.md`：完整评审报告、代码位置、构建/运行过程与边界
- `run.json`：结构化记录
- `evidence/`：构建信息、base/PR 串口日志、诊断串口日志、注入响应摘要与窗口摘要
- `code/`：可重建的 Tab5 探针 sketch 与 Device Service 运行脚本
- `patches/`：不适用（评审未修改上游代码）

## 未覆盖项

- `hardware validation`：`NOT RUN`；无实体 Tab5，未复核作者的实机测量。
- `stampp4xhub`（另一处 `Touch_ST7123` 使用点，`int_pin = 2`）运行时验证：`NOT RUN`。
- #486 条件下空闲鬼点抑制的运行时复现：`NOT RUN`（模拟器无空闲扫描/鬼点模型）。
- ESP-IDF / 其他 Arduino 版本构建矩阵：`NOT RUN`（仅本地 Arduino-ESP32 3.3.13 构建；作者报告本地矩阵通过）。
- 虚拟设备对单事务从 `0x0010` 起始读取的验证：模拟器模型限制，`NOT RUN`。
