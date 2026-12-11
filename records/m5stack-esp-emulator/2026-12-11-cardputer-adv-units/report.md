# Cardputer-ADV 首批 Unit 验证报告

## 背景与目标

任务是让官方 UIFlow2 v2.5.5 Cardputer-ADV 固件在 esp32sim 上通过
官方 Unit 驱动访问外接 Unit，并明确分区：外置 HY2.0-4P 是
PORT.CUSTOM（黄 G2、白 G1），EXT 的 SDA/SCL（G8/G9）与板载键盘、
IMU、音频 codec 共线。首批选已有模型且有官方驱动/示例的四种 Unit，
先用 Joystick2（`0x63`）作连通对照，再验 ENV III、ToF4M 和
CardKB v1.1。验收含真实控制器读写、注入状态变化在串口与帧上可见、
错地址或无 Unit 时 NACK、总线事务证据，以及设备本地用例。

固定输入：固件下载 SHA-256
`4aec480e7253d11447dec99df56e60e1d79133cf7fc5ca3424357a67e738a0e7`
（镜像描述符 `v5.5.5-dirty`，官方驱动源码提交 `bc51a63d`）；运行时
fork `ec58826c8330997f28b0d880a8f8d42f4a928659`（重排到 `m5/main` `b34c768a`），
二进制 `77778eb238364956bdc700a7c9e55c9bb7218ba7248bb99570ea6df1971765eb`；
S3 ROM `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。

## 接线与驱动路径

`mpconfigboard.h` 把硬件 I2C0 映射到 SDA G2 / SCL G1，HY2.0-4P 即
PORT.CUSTOM。探针在来宾内直接 `I2C(0, sda=Pin(2), scl=Pin(1), freq=100000)`，
再由官方 `unit/*` 驱动发起事务。固件只替换了文件系统启动脚本，
固件本体、ROM 与运行时身份逐会话核对。

| Unit | 地址 | 官方驱动 | 写入 | 读回 |
| --- | --- | --- | --- | --- |
| Joystick2 | `0x63` | `unit/joystick2.py` | `50`、`20`、`30563412`、`30` | `d204d7f6`（第 2 组 `00000008`）、`00`/`01`、`563412` |
| ENV III | `0x44`/`0x70` | `unit/env.py`、`driver/sht30.py`、`driver/qmp6988.py` | SHT30 `2c10`；QMP6988 `d1`、`a0`、`f500`、`f433`、`f102`、`f4`、`f3`、`f7` | SHT30 `69b199a24dd6`（第 2 组 `5e5aae6b8541`）、`5c`、16 字节压力块、CRC `acb4467e9ac3`/`ae963e83686e` |
| ToF4M | `0x29`→`0x2a` | `unit/tof4m.py`、`driver/vl53l1x.py` | `010f`、配置块、`008740`、`0031`、`0030`、`008601`、`008700`、`000809`、`000b00`、`004b`、`005e00ad`、`006100c6`、`0089`、`0096`、`00012a` | `eacc10`、`00`、`01`、`0a`、`09`、距离 `0352`(850)/`0af0`(2800) |
| CardKB v1.1 | `0x5f` | `unit/cardkb.py` | `02`、`f1` 版本查询 | `00`、键码 `41`/`7a`、`01`，FIFO 清空 |

错地址探针使用官方零字节写（`writeto(addr, b"")` → `i2c_master_probe`），
返回 `ESP_ERR_NOT_FOUND`（`0x105`）并在控制器上产生真实 NACK
（`0x64`、`0x45`/`0x71`、`0x2a`、`0x60`）。无 Unit 会话在
`0x29/0x44/0x5f/0x63/0x70` 五个地址上全部 NACK。

## 结果

九个隔离 Device Service 会话全部 PASS：四个 Unit 各两组注入状态，
帧像素摘要随输入变化（同一 Unit 两组不同），串口输出驱动读值，ZIP
在 `purge=0` 前取得，可变 Flash 已释放，运行时和固件身份逐会话一致。

## 首轮 FAIL 与根因

首轮负控用 `readfrom(0x60, 1)`。读事务在地址阶段 NACK 后，
`i2c_isr_receive_handler()` 未运行，`contains_read`、`read_buf_pos`、
`read_len_static` 残留。随后 CardKB 驱动扫描，`0x5f` 的写探测 ACK，
其 STOP 产生 TRANS_COMPLETE，ISR 的 `else` 分支按残留下标 2 访问
`i2c_master_probe()` 栈上只有两项的 `i2c_ops`，越界取到垃圾 `data`
指针后用 `i2c_ll_read_rxfifo()` 写一个字节，触发 `StoreProhibited`：
PC `0x4214edeb`（`s8i a10, a8, 0`），EXCVADDR `0x00200002`，
A11 为 I2C0 基址 `0x60013000`。反汇编（`--disasm`，同一镜像）
显示崩溃点位于内联的 FIFO 拷贝循环，循环前段以 16 字节步长取
`ops[read_buf_pos + 1]`，与 `i2c_operation_t` 大小和接收 ISR 的
`else` 分支一致。

评审复核把它拆成两层：

- 原版 ESP-IDF v5.5.5 `i2c_master` 缺陷。上游
  `83b6b87669e4caf54dde9f641d64f9afebc563c2`
  （`fix(i2c_master): clear stale raw interrupts before starting a transaction`，
  2026-10-09）在事务开始清 `contains_read` 与残留 raw 中断位，提交说明
  描述了同一 store access fault。v5.5.5 标签不含该修复，`release/v5.5`
  分支已含。
- esp32sim 模型缺口。ESP32-S3 TRM §27.4.9 的 `ack_check_en` 规定
  ACK 不匹配时“产生 I2C_NACK_INT 中断和一次 STOP”，§27.6 规定
  `TRANS_COMPLETE` 在检测到 STOP 时置位；首轮运行时只置 NACK 并中止
  命令队列，没有该 STOP 与完成事件，残留读状态才会留到下一次探测。

修正（fork `1f556777`）：NACK 后按 `SCL_STOP_SETUP`/`SCL_STOP_HOLD`
时延完成控制器自发的 STOP，期间 `BUS_BUSY` 保持，完成时释放已寻址
设备并置 `TRANS_COMPLETE`，错误之后的数据命令不再执行；新增
`esp-periph` 单测 `checked_ack_mismatch_ends_the_sequence_with_a_stop`。
同一原版固件在新运行时重放“错地址读 → `CardKBUnit` 扫描”通过
（键码 65、版本 1，无 panic、无复位）。因此首轮 FAIL 记为已关闭的
运行时模型缺口，不再作为原版固件必然失败的证据；带上游修复的固件
和真机竞态复现仍为 `NOT RUN`。

## 合并与发布

- 运行时 PR #72 以 merge commit `34b906aac13746f58440e2ad27d3a2b67a12da5c`
  合并到 `m5/main`，并打标签 `m5-milestone-adv-units-20261211`。
- 平台 PR #475 以 merge commit `c3e3587f08ea794251cddf5aba9377279596ebd9`
  合并到 `main`；运行时 lock 指向运行时合并提交，CI 两项检查通过。
- 不做线上部署。

## 改动范围

- fork：`--port-a-unit` 接受 Cardputer-ADV 并接到 PORT.CUSTOM 引脚，
  新增 `CardputerAdv::GROVE_I2C_PINS`、CLI 文档与寄存器级回归测试
  （PORT.CUSTOM ACK / EXT NACK / 板载键盘 0x34 仍在 EXT 上 ACK）。
- 平台：Cardputer-ADV `units` 的 `port_id: custom` 准入、catalog 组件与
  `tested_devices`、runtime coverage、Device Service API 文档与 OpenAPI
  描述、`tests/units/cardputer_adv/` 回放与 `tests/uiflow2/cardputer_adv_units/`
  探针、证据与台账/backlog/status/snapshot。

## 检查

- fork（`0a646ed2`）：`cargo test --release --workspace --no-fail-fast --
  --include-ignored --skip external_` 2334 passed；4 个测试二进制共 27 项因
  缺少 `tools/fetch-p4-firmware.sh` 取的 P4/C6 镜像与 S31 ROM 而
  `NOT RUN`（`No such file`），与本改动无关。`cargo clippy --workspace
  --all-targets -- -D warnings` 与 wasm clippy 通过。
- 平台（head `04386b75`）：`python3 -m unittest discover -s platform/tests
  -p 'test_*.py'` 2701 tests OK；四份 validator 通过；`npm run
  platform/tests test:contracts` 通过（首轮 browser audio graph 在整批
  负载下有一次 flake，单跑与复跑均 PASS）；`git diff --check` 与
  `check_pr_scope.py` PASS。

## 未覆盖项与风险

- 真机、电气/光学、实时输入、物理热插拔：`NOT RUN`。
- 浏览器 WASM 来宾：`NOT RUN`。
- 带上游 `83b6b876` 的正式固件复跑：`NOT RUN`。
- ESP32-S3 实机上“迟到的 TRANS_COMPLETE 落在禁用中断之后”的跨核竞态：
  `NOT RUN`；模拟器单核、中断即时服务，不能覆盖该窗口。
- Unit 状态来自会话创建时的 `initial`，不含运行中实时变化。
- 回滚：平台回退本 PR，fork 回退该 commit；不涉及 Flash 或持久状态。
