# matrix DUT 烧录后不启动的验证：撤回"加密"判断，定位两个真实缺陷

- 日期：`2026-09-20`
- 结果：`PASS`（验证完成，根因分层清楚）
- 工作类型：`service_debug` + `hardware_test`
- 问题来源：工程师质疑"flash encryption 只是怀疑还是有证据"，并要求验证；其前提是"这块板子以前能正常烧录"
- 环境：Apple Silicon macOS 工作站 + 设备控制面（P4 治具）；DUT 为 ESP32-C61 matrix 节点
- 涉及任务：`85e5691d-d370-455f-90f5-566f585904c9`

## 结论

1. **撤回"flash encryption"判断**：真断电上电后 DUT 正常引导我们烧录的镜像
   （`ESP-ROM:esp32c61-eco3-20250228`、`ESP-IDF v5.5.5 2nd stage bootloader`、app 编译时间与我们的构建一致）。
   此前依据的 `security_info.flash_enc=true` 来自一次连芯片型号都识别为 `UNKNOWN` 的 ROM 读数，不构成证据。
2. **平台缺陷**：控制面 `reset` 命令返回 done，但 DUT 静默 0 字节；只有真断电上电才会启动
   （A/B 对比：reset→0 字节，power cycle→3118 字节）。所以"烧录→重启→等串口断言"必然超时，需要修治具/控制面的复位路径。
3. **固件缺陷**：DUT 跑起来后 app 报 `IOE1 revision read failed: ESP_ERR_INVALID_STATE` →
   `display init failed`。与同板官方工厂固件 HAL 对比，我们的初始化缺 PMIC、IOE 引脚索引错位、I2C 速率偏低。
4. 该 DUT 之前确实可正常烧录运行（此前 12.5 MB 串口会话为上一版滚动固件的帧日志），与工程师判断一致。

## 关键证据

- `evidence/boot-log-after-power-cycle.txt`：真断电上电后的完整引导日志（含 app 自己的 IOE/display 错误）。
- `evidence/ab-reset-vs-power.txt`：控制面 reset 与真断电上电的 A/B 对比，以及此前 12.5 MB 会话的存在。
- `evidence/firmware-init-vs-factory.txt`：我们固件与官方工厂固件的板级初始化逐项对比（差异即缺陷）。

## 未覆盖项

- 尚未修复固件（PMIC/IOE 初始化）与平台复位路径；本记录只覆盖验证与根因。
- 未验证相机画面（app 在 display init 失败后即退出，屏幕本就无内容）。
- 未测量功耗等其他层面。

## 说明

- 本记录不包含节点 ID、MAC、内网地址与仓库 URL。
- 上一次基于单条 ROM 读数的"加密"判断已在此撤回。

## 更正（2026-09-20 后续，由后续记录收敛）

- 上文结论 2「控制面 `reset` 返回 done 但 DUT 静默 0 字节；只有真断电上电才会启动」**已撤回**。
- 复核方式与证据见 `../2026-09-20-flash-reboot-evidence-and-run-hold-fix/`：
  该任务时间窗内没有 `reset_target` / 上下电命令，而 flash 收尾后新建的串口会话内容从
  app uptime ≈368 ms 开始并连续增长 683 s——DUT 确实在 flash 收尾的复位里重启了。
- 「新会话 0 字节 / 缺 ROM banner」是采集窗口现象：复位后新建的监视会话最早只能拿到
  app 启动约 0.3~0.4 s 之后的字节；要拿完整 banner，必须先把监视会话打开再复位/上下电。
- 结论 1（撤回"加密"判断）、结论 3（固件板级初始化缺陷）、结论 4 不受影响。
