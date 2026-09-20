# matrix DUT 烧录后不启动：验证报告

## 背景

- 工程师质疑此前的 `flash encryption` 判断缺少证据，并指出该板此前可正常烧录，要求验证。
- 目标：确认 DUT 是"镜像/加密起不来"，还是别的原因；给出可执行的结论。

## 结论

- 状态：`PASS`（验证），缺陷修复未包含在本记录内。
- 关键判断：
  1. **不是加密**。真断电上电后 ROM 正常加载镜像并跳转应用（ESP32-C61 + ESP-IDF v5.5.5，编译时间与本次构建一致）。
  2. **治具复位路径不可靠**：控制面 reset 后串口 0 字节；真断电上电后立刻 3118 字节启动日志。
  3. **固件板级初始化有缺陷**：缺 PMIC 初始化、IOE 引脚索引整体差 1、I2C 100 kHz（官方 400 kHz）；
     运行期表现为 IOE1 读版本 `ESP_ERR_INVALID_STATE` → display init 失败。

## 证据

### 执行

- 只读：读回 flash 0x0 的 4096 字节，与我们烧录的 merged 镜像前 4096 字节 **SHA-256 完全一致**
  （说明写入路径与镜像落地都没问题）。
- 只读：重复读取 ROM `connect` 的 `security_info`（两次一致；但 `chip=UNKNOWN`，不足以支撑加密结论）。
- 设备操作：A/B 对比控制面 reset 与真断电上电（见 `evidence/ab-reset-vs-power.txt`）。
- 对比：内部 C158-CoreMatrix 工厂固件 HAL 与我们的 `main/corematrix_display.cpp`（见 `evidence/firmware-init-vs-factory.txt`）。

### 原始输出

- 引导日志与 app 失败行：`evidence/boot-log-after-power-cycle.txt`。
- 此前工作记录：同节点存在 12.5 MB 串口会话（上一版滚动固件帧日志），支持"之前能正常烧录运行"。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 镜像可被 ROM 加载并跳转（bootloader + app 启动日志） |
| flash | PASS | 读回的 flash 内容与镜像 SHA-256 一致 |
| transport | PASS | 真断电上电后串口收到完整引导与 app 日志（`uart_trusted=true`） |
| device_response | PARTIAL | 应用启动但 IOE1 无应答，显示初始化失败 |
| data_behavior | NOT RUN | 未验证点阵实际显示内容 |
| visual_or_physical | NOT RUN | 应用未进入显示流程 |
| review | PASS | 撤回无证据结论，差异项逐条对照官方参考实现 |

## 验证边界

- 未修复代码与治具复位路径；未验证相机画面；未做功耗测量。
- 加密读数未被独立工具复核（现有工具只提供该字段，且芯片识别失败）。

## 风险与回滚

- 风险：该 DUT 当前运行的是本次构建的固件（可引导，但显示初始化失败），处于"可恢复但不完整"的状态。
- 无不可逆操作：未擦除 eFuse、未改设备配置；所有设备操作仅限复位/上下电/烧录与只读读取。

## 更正（2026-09-20 后续）

- 「治具复位路径不可靠」的判断被后续复核推翻：控制面在 flash 收尾确实执行了 GPIO 复位，
  证据是该任务时间窗内没有 reset/上下电命令，而 flash 收尾后新建的监视会话内容从
  app uptime ≈368 ms 开始并连续增长 683 s（`frame≈uptime_ms/60` 自洽）。
- 原 A/B 对比里「reset→0 字节」来自读取窗口/会话轮换，而不是复位未执行；"真断电上电才有日志"
  的原因是断电上电时监视会话已经打开，能覆盖 ROM banner 出现的 0~300 ms 窗口。
- 详见 `../2026-09-20-flash-reboot-evidence-and-run-hold-fix/README.md` 与 `report.md`。
- 本记录其余结论（撤回加密判断、固件板级初始化缺陷）保持有效。
