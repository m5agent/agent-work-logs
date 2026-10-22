# ESP Emulator 设备本机外设覆盖报告

## 背景

用户要求所有已适配主控不仅模拟显示和触摸，还要完整模拟其他外设，并且未来新增设备也必须使用同一完整度标准。原有清单已经要求设备有运行时用例组，但用例与具体芯片模型之间没有显式映射，导致同型号芯片在另一台设备上的通过可能被误认为当前设备也已经验证。

## 结论

状态：`PARTIAL`，模拟闭环完成，真机未验证。

关键判断：

- `simulated` 必须是设备级结论，不能仅靠全局模型结论继承；
- 每个 matrix/external case 必须声明实际执行的模型；
- 每个设备组件必须至少有一个同设备、同后端的 case；
- `machine.RTC` 只修改 ESP32 系统时间，不能验证 RX8130/PCF8563。

2026-10-22 后续补充：

- 在固件持续运行期间按时间注入 AXP2101、INA226、BQ27220/AW32001 和 M5PM1 状态，
  验证官方 UIFlow2 驱动会随状态变化重新读取；
- QOM 序列支持串口等待标记，减少宿主注入与固件初始化之间的竞态；
- CoreS3/StackChan 增加共享 LCD_CAM 摄像头节点的帧种子与自动递增模式，CoreS3
  连续 `snapshot()` 可观察到内容变化；StackChan 保持单帧路径；
- 在 CoreS3 增加 Canvas 动画、触摸/IMU 和 I2S 音频组合样例。

最新补充源码提交为 `24be28cd9eec7c40d4930b4edb8db1466d42f2ef`。按用户要求，
没有重跑全量矩阵。

## 改动范围

- `runtime-coverage.json` 新增机器可读 `case_models`，覆盖全部 66 个 matrix case 和 7 个 external case；
- 校验器新增 case/model 双向检查、设备本机覆盖检查、flash/VFS 边界检查；
- Device Center inventory 新增设备级 `measured_models`、`case_models` 和组件级 `runtime_cases`；
- runtime interface API 聚合每台设备本机实际执行的 case，而不是只取一个代表 case；
- RTC 测试改为直接访问 RX8130/PCF8563 寄存器并验证秒计数前进；
- 新增 PaperColor、PaperMono 蜂鸣器、Core2 外设用例；
- 增加多步 QOM 状态序列，在固件持续运行期间验证 CoreS3 AXP2101 电源、StamPLC INA226 电参、Nesso N1 BQ27220/AW32001 充放电和 PaperColor M5PM1 电压跃迁；
- PaperMono 接入 GPIO42 I2S 蜂鸣器数据面；
- EPD 面板输入把 QMP `P` 映射到电源键；
- AtomS3R LP5562/IR 测试 VFS 范围修正为 8 MiB flash 内。
- 增加 QOM 多步状态序列、串口等待标记和 Device Center `qom-sequence` 描述；
- 增加摄像头运行中自动帧流与 CoreS3 动画/音频组合测试。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU xtensa 增量构建完成；平台 Python/Node 测试通过 |
| transport | PASS | I2C 寄存器写读、UART peer、I2S/GDMA PCM、RMT、SPI/SD、USB 路径均由 matrix case 覆盖 |
| device_response | PASS | 67 个 matrix case 的协议级断言通过 |
| data_behavior | PASS | IMU/磁力计/RTC/电源/音频/触摸等注入值随输入变化 |
| visual_or_physical | PASS | framebuffer 截图、PCM、RMT 波形和磁盘 sector 证据通过；仅限模拟 |
| 真机 | NOT RUN | 本轮未连接 DUT |

### 最新定向补充验证

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| platform tests | PASS | 49/49 Python tests |
| runtime coverage | PASS | `RUNTIME_COVERAGE_OK` |
| peripheral catalog | PASS | `PERIPHERAL_CATALOG_OK` |
| targeted peripheral matrix | PASS | 7/7 cases、38/38 checks |
| QEMU patch `0014` reverse check | PASS | `git apply --reverse --check` |
| latest full matrix | NOT RUN | 遵循用户暂停全量测试的要求；当前配置 67 cases / 274 checks |
| 真机 | NOT RUN | 没有真机执行 |

## 验证边界

- 本轮所有结论均为模拟器行为，不可替代真实硬件验收。
- 动态状态注入通过 QOM 序列完成，但设备中心跨进程调度和真实时间抖动仍未建模。
- PaperColor 的 UIFlow `Power.isCharging()` 对该板型返回未知/非零语义，因此 M5PM1 运行跃迁只断言电压，不把充电状态伪造成已验证。
- Tab5 仍是唯一未闭合设备，原因是闭源 `esp-emu 0.50.0` 的 P4 后端缺少动态外设接口。
- Core2 启动存在已知间歇性 cache panic，本轮通过重试得到矩阵通过，但没有修复根因。
- 最新 67-case、274-check 配置尚未完成干净全量，后续发布前必须补跑。

## 风险与回滚

- 风险：`case_models` 是新增契约，后续新增 case 若未登记会被 CI 拒绝；这是预期的防回归行为。
- 回滚：撤销本记录对应源码 commit，并依次恢复 QEMU patch `0014` 与 `0013`。
