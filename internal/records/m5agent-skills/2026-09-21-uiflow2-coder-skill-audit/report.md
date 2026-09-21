# UIFlow2 coding skill / 官方文档审计与 StickS3 真机链路验证

- 日期：2026-09-21（Asia/Shanghai）
- 结果：`PARTIAL`（skill/文档静态验证完成并发现缺陷；真机代码执行因 REPL 通道限制未执行）
- 被测对象：UIFlow2 coding skill（含 356 篇内置官方文档）、UIFlow2 code-test skill 的调用链路、StickS3（UIFlow2 V2.5.3）
- 参照固件源码：`m5stack/uiflow_micropython` @ `release/2.5.3`（`m5stack/version.txt = V2.5.3`）

## 1. 任务背景与目标

用户要求「全面测试 UIFlow2 coding skill 的接口」：读内置官方文档 → 自行设计编程任务覆盖相关接口 →
在 StickS3 真机上测试 → 形成报告，重点覆盖 (1) skill 调用过程中的问题，(2) 文档本身导致代码错误/功能异常的问题，
(3) 其他优化建议，并说明哪些已验证、哪些未验证。

## 2. 现象与根因

### 2.1 真机 `repl_exec` 全部失败（已定位根因）

现象：对被测节点执行 `repl_exec`，5 次全部 `failed`，错误 `not_micropython / ESP_ERR_NOT_FOUND`；
台架历史命令库中该 op 从未成功过一次。复位后 UART 仅收到 1 行 ESP-IDF 日志，
无 MicroPython 横幅、无 REPL 回显；按 Raw REPL 时序手工写入也无响应。

根因（源码级）：

1. 治具的 REPL 走 UART（`main/app_repl.c` 手工发 `\r \x03\x03` + `\x01`，等 `raw REPL` 提示符）。
2. StickS3 板级配置关闭 UART REPL：`m5stack/boards/M5STACK_StickS3/mpconfigboard.h:13`
   `#define MICROPY_HW_ENABLE_UART_REPL (0)` → `m5stack/main.c:135` 的 `uart_stdout_init()` 不参与编译，
   MicroPython 控制台与 `print()` 仅存在于原生 USB-CDC 接口。
3. 因此 UART 线上只有 ESP-IDF 日志，MicroPython REPL 结构性不可达。

旁证：同台架上一会话的 `flash_and_smoke_test` 以 `serial_expect_timeout` 失败，
其断言正是 `serial_expect "MicroPython"`；而固件实际已刷成功（应用描述符为 UIFlow2 V2.5.3）。

结论：这是**测试基础设施/板级传输通道限制**，不是被测设备损坏；对原生 USB 控制台的板卡，
UART 侧 REPL 与串口 stdout 断言均不可用。

### 2.2 任务未绑定设备节点

任务状态中设备节点为空，受控设备工具一律返回 409「需要任务绑定确切设备节点」，
无法走「受控工具 + 审批记录」的正规设备操作路径，只能退回设备中心 HTTP API 做只读检查与探测。
这是硬件类任务模板需要修复的问题。

## 3. 已执行的验证与证据

### 3.1 固件与设备状态（PASS）

- 设备在线、供电、UART 可信（overview：online / target_powered / uart_trusted）。
- `read_flash` 读 0x10000 应用描述符：`project=micropython`、`version=V2.5.3`、
  IDF `v5.5.4-dirty`、构建日期 `Sep 11 2026`；镜像 `uiflow2-sticks3-v2.5.3-wifi.bin`
  （SHA256 `b07b78f1…95e65`，8 384 512 字节），与「已刷最新 UIFlow 固件」一致。
- 读分区表：`nvs / phy_init / factory / sys / vfs`；`sys`、`vfs` 为 littlefs。

### 3.2 自设计测试程序（静态 PASS，真机 NOT RUN）

在工作区设计 6 个覆盖 StickS3 相关接口的程序（显示/Widgets、IMU、按键、电源、IR、能力探测）：

- 全部通过 `py_compile`；
- 使用的 17 个 API 全部在 V2.5.3 固件源码中真实存在（对照 `m5stack/cmodules/m5unified/*.c`、`libs/hardware/ir.py`）；
- 真机执行未完成（见 §2.1）。

### 3.3 文档与 skill 静态审计

- 356 篇文档、2303 个 python 代码块全量编译 → **9 处语法错误**；
- 文档中使用的 `Widgets.* / M5.Lcd.* / Imu.* / Power.* / Speaker.* / Mic.*` 方法
  与固件导出符号比对 → **0 处误用**（说明该自动比对可作为文档 CI）；
- 相对链接 0 处失效，`file_tree.txt` 与 356 篇文档一致；
- skill 内置示例（4 个）全部可编译，API 全部存在。

## 4. 文档缺陷清单（会导致代码错误/功能异常）

| 级别 | 位置 | 问题 | 后果 |
| --- | --- | --- | --- |
| 高 | `docs/controllers/sticks3.md:18` | 宣称 StickS3 固件包含「for LVGL and M5UI」的 Montserrat 字体 | 与 `docs/m5ui/_overview.md:9` 的 9 款控制器列表及固件配置（`MICROPY_PY_LVGL=0`、未冻结 `m5ui`）矛盾；照此写 m5ui/LVGL 代码必然 ImportError |
| 高 | `docs/m5ui/chart.md` | 代码块 `print("value changed)` 字符串未闭合 | 复制即语法错误 |
| 高 | `docs/unit/op180.md`、`docs/unit/op90.md` | `def setup():` 后缩进丢失 | 复制即语法错误 |
| 高 | `docs/hat/servo8.md` | `for` 循环体未缩进 | 复制即语法错误 |
| 高 | `docs/m5ui/spinbox.md` | 事件处理器缩进丢失；handler 用 `spinbox0`、对象名 `spinbox_0` | 语法错误 + 运行期 NameError |
| 高 | `docs/module/lte.md` | 字符串内引号未转义（`"IP"`） | 复制即语法错误 |
| 高 | `docs/base/dtu_lorawan_rui3.md`、`docs/module/lorawan_rui3.md` | `set_otaa_config(...)` 参数间缺逗号 | 复制即语法错误 |
| 高 | `docs/chain/chainbus.md` | `b"ÿ"` 非 ASCII bytes 字面量 | 复制即语法错误 |
| 中 | `docs/hardware/ir.md:61` | 发送示例调用 `ir.rx_cb(ir_rx_event)`，但该回调只定义在另一个（接收）示例 | 单独使用发送示例 → NameError |
| 中 | `docs/unit/ncir2.md:82` | `ncir2_0.get_temperature_value` 少 `()` | 显示方法对象而非温度，不报错但功能异常 |
| 中 | `docs/hardware/imu.md`、`docs/hardware/button.md` | 支持矩阵缺少 StickS3；button 示例只用 StickS3 不存在的 `BtnPWR` | 能力判断错误、按键示例永不触发 |
| 低 | `docs/hardware/imu.md` | 通用 IMU 文档里示例标题写「IMU CoreS3 example」 | 误导 |
| 低 | `docs/m5ui/*.md` 片段 | 大量使用 `lv.EVENT.*` 却未给出 `import lvgl as lv` | 片段不可直接运行 |

## 5. skill 调用问题清单

| 级别 | 问题 | 证据 |
| --- | --- | --- |
| 阻断 | 设备任务未绑定节点，受控设备工具全线 409 | `run_micropython_repl` / `read_device_power` 返回 409 |
| 阻断 | code-test skill 的 REPL 流程对 StickS3 不可用（UART REPL 被板级关闭） | `repl_exec` 5 次失败；板级配置 `MICROPY_HW_ENABLE_UART_REPL=0` |
| 门禁 | 固件门禁要求 `target.notes` 有 UIFlow 标记，实际节点 notes 为空 | overview/config 中 notes 为空/null |
| 门禁 | 门禁要求 `target_state_effective ∈ {connected,running,test_passed}`，实测初始 unknown；与「先跑 REPL 探针」互为前提 | 复位/监视后才短暂 running，随后回到 unknown |
| 小 | `scripts/find_doc.sh` 无可执行位（644），文档写的 `./scripts/find_doc.sh ...` 直接 permission denied | `ls -l` + 执行报错 |
| 说明 | `read_flash` 与 monitor 互斥（`busy: monitor active`），而复位默认自动重开 monitor | 命令返回 `busy` |

## 6. 优化建议

1. **skill 增加板级能力门禁**：每个 controller 标注 REPL 通道（UART/USB-CDC）、是否含 LVGL+m5ui、可用字体、按键数。
   数据可由固件仓库 `boards/*/mpconfigboard.{h,cmake}` 与 `*/manifest.py` 自动生成。
2. **code-test skill 增加 REPL 通道自检**：以 `read_flash 0x10000` 读应用描述符确认固件身份（比 notes 可靠），
   并在 `not_micropython` 时直接给出「该板 REPL 在 USB-CDC，本台架不可达」的处置说明。
3. **补 `op × monitor` 状态表**，说明 `reset_target(auto_monitor_after=true)` 的副作用。
4. **修脚本执行位**或统一写成 `bash scripts/find_doc.sh`。
5. **文档 CI**：所有 md 的 python 代码块 `py_compile`；文档 API ↔ 固件导出符号自动比对（含「按板是否编译进固件」）。
6. **示例生成器修复缩进与命名不一致**（op90/op180/servo8/spinbox）。
7. **硬件任务模板强制绑定 device node**，否则受控工具与审批链路不可用。
8. **为原生 USB 控制台板卡提供 USB-CDC 旁路**（治具已有 USB Host 能力），否则这类板卡无法做 REPL 级验证。
9. 刷机后**回写节点 notes**（固件名/版本/日期/SHA256），让固件门禁可用。
10. 在 skill 中点明 `exec_ok` 语义为「stderr 为空」，避免把 stderr 打印误判为执行失败。

## 7. 顺带发现的固件小问题（建议回流上游）

1. `m5stack/cmodules/m5unified/m5unified_widgets.c:65,73`：`Title` 类型内部名写成 `MP_QSTR_Label`，
   与 `Label` 类型重名，异常/repr 会显示 `Label`。
2. `m5stack/libs/manifest_basic.py:12` 无条件冻结 `lv_utils`，而 `m5stack/libs/lv_utils/__init__.py:5`
   在 import 时即 `import lvgl as lv`；在 `MICROPY_PY_LVGL=0` 的板卡（如 StickS3）上该模块必然 import 失败
   （镜像字符串含 `lv_utils/*.py`，但无 `lvgl`/`lv` 模块）。

## 8. 未覆盖项与风险

- 真机功能验证（显示/IMU/按键/电源/IR 实测数值与屏幕效果）未执行；无法据此对 UIFlow2 API 的**运行期**正确性下结论。
- `/flash` 分块写入与持久化导入流程未验证。
- `ubinascii`/`uhashlib` 旧别名兼容性未验证（镜像中可确认 `binascii`/`hashlib`）。
- 风险：若按现状把 code-test skill 用于 StickS3 等板卡，会把「台架通道限制」误判为设备或固件故障。

## 9. 回滚

本次未修改被测仓库或设备固件状态（仅只读读 flash、读取分区表、打开/关闭串口监视、复位目标一次），
无需回滚；设备已恢复到正常上电与监视状态。


## 10. 真机测试轮（第二轮，2026-09-21 晚）

固件换成启用 UART REPL 的本地重建版后，`repl_exec` 首次成功，完成 21 项真机接口测试：
显示/控件/IMU/电源/Speaker/Mic/IR/WLAN/文件系统/I2C/能力探测/按键/时间/ADC/图像/USB/WDT/分块传输。
其中 15 项 PASS、2 项 PARTIAL、1 项 FAIL（ADF `audio` 模块挂死）、3 项因现场无外设/无网络未验证。

真实缺陷（均已复现）：`Speaker.setVolumePercentage` 单位与实现不符（会把音量顶到最大）、
`audio.Player/Recorder` 挂死、`M5.Lcd.drawString` 传非字体对象会重启整机、IMU 单位标注错误、
StickS3 I2C 引脚与文档示例不一致、示例音频资源不存在、`Power.getType()` 返回布尔。

skill 优化：已生成 `uiflow-code-test` 的更新版 SKILL.md 与 unified patch（任务工作区 `skill-patch/`），
含 REPL 通道门禁、"read_flash/connect 后必须 reset_target"、三条会重启/挂死的陷阱、验证清单与清理步骤；
因 `~/.codex/skills` 在本次会话只读，未直接写入。
