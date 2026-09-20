# 中台 flash 自动复位核验 + 串口断言 run_hold 不终态修复 报告

## 背景

- 来源：工程师在另一个项目调试 DUT 固件时整理出两条"平台侧真问题"并提出修法，要求在本仓库自检。
  - 疑点 A：任务报告 `flash done, rebooted: true`，但认为 DUT 从未重启（仍在跑烧录前的 app）。
    给出的代码依据是 `loader_port_bridge.c` 在未设置 `bp->reset_target` 时会退回 DTR/RTS 复位，
    而固定 UART 治具没有 DTR/RTS 线。
  - 疑点 B：带 `serial_expect` 的任务在 `run_duration_ms`、`run_until_ms` 到点后仍停在
    `running_test / run_hold`，最后只能人工 cancel。
- 目标：核实两条结论，定位真实根因，修复可复现的缺陷，并给出可验证的运行方式。
- 约束：不改动他人未提交的实现（如 `main/app_cfg.c` 的中台地址迁移）；不烧录 P4 固件、不做 OTA，
  一切实机写操作都需要用户再次明确授权。

## 结论

| 疑点 | 判定 | 说明 |
| --- | --- | --- |
| A：flash 后没有自动重启 | **不成立（撤回）** | 该时间窗内没有 reset/上下电命令，DUT 就是在 flash 收尾的复位里重启的；缺 ROM banner 是采集窗口问题 |
| A 的代码依据：退回 DTR/RTS 复位 | **当前代码不可达** | UART 与 USB 两条 attach 路径都显式设置了 `uport/bport.reset_target`，`esp_loader_reset_target()` 实际走的是治具 GPIO 复位 |
| B：带串口断言的任务不终态 | **成立，但根因不同** | 不是"缺少超时判定"，而是断言重复命中不断把 `run_until_ms` 往后推；另有"时间驱动终态只在请求路径结算"的加固点 |
| 新增：flash 结果 `rebooted` 语义 | **真实缺陷，已修** | 原实现只是回显请求参数，复位失败也报 true，直接导致排查被误导 |

### 假设与证据

调试按"现象分类 → Top 3 假设 → 证据 → 最小实验"推进：

- 疑点 A 假设 1：复位根本没有发生。
  - 证据：控制面 SQL 显示该任务时间窗（10:27:43.951 flash dispatched → 10:28:15.501 flash done）
    内**没有** `reset_target`、**没有** `fixture_power_set`；
    而 flash 收尾后建立的新会话（10:28:15.621 首帧）内容从 `E (368)`（芯片复位后 368 ms）开始，
    连续增长到 683.048 s。→ 复位确实发生，假设 1 否定。
- 疑点 A 假设 2：DUT 重启了，但 ROM banner 被监视窗口漏掉。
  - 证据：三种复位（显式 reset ×2、flash 收尾 reset ×1）产生的会话都以 app uptime 0.3~0.4 s 开头；
    而"真断电上电"（监视已打开）能看到完整 `ESP-ROM:...`。
  - 进一步：`frame=2920/2952` 对应本会话内部 uptime 176.6/178.5 s（墙钟 ≈10:31:12–10:31:14），
    app 的 frame≈uptime_ms/60 自洽；若延续 10:27:23 那次启动，uptime 应约 229 s。→ 假设 2 成立。
- 疑点 A 假设 3：代码真的走了 DTR/RTS 分支。
  - 证据：`main/target_io/target_io_usb.c` 中 UART 路径设置
    `io->uport.reset_target = loader_gpio_reset_target`，USB 桥路径设置
    `io->bport.reset_target = loader_gpio_reset_target`；`loader_port_bridge.c` 的
    `serial_bridge_reset_target()` 兜底分支只在回调为 NULL 时才会走到。→ 假设 3 否定。
- 疑点 B 假设 1：超时判定根本没实现。
  - 证据：`store.fail_timed_out_serial_tasks()` 存在且有真实失败记录（同类任务
    `serial_expect_timeout` + `failed`）。→ 否定。
- 疑点 B 假设 2：截止时间被反复重置。
  - 证据：同一任务有 **12 次** `task.running_hold` 事件，每次把 `run_until_ms` 重设为
    "命中时刻 + 45 s"，相邻两次相差 ≈16.9 s（正好是 app 重复打印断言关键字的周期），
    最后一次推到 10:32:08，而任务在 10:31:34 被人工 cancel。→ 成立，就是根因。
- 疑点 B 假设 3：时间驱动终态依赖外部轮询。
  - 证据：`refresh_time_driven_tasks()` 只挂在若干 HTTP 处理函数上；`POST /heartbeat` 不调用它。
    因此没有客户端轮询时，即使 `run_until_ms` 早已过期也不会结算。→ 成立，作为加固点。

## 改动范围

1. `center_server/center_server/store.py`：`Store.maybe_pass_serial_expect()` 在任务已处于
   `current_step='run_hold'` 时直接返回，不再改写 `run_until_ms` / `run_started_at_ms`，
   重复命中不会延长窗口。
2. `center_server/center_server/main.py`：新增后台结算循环 `time_driven_sweeper()`，
   通过 FastAPI `lifespan` 在进程存活期每 `CENTER_TIME_DRIVEN_SWEEP_INTERVAL_S`（默认 1 s）
   在独立线程执行 `refresh_time_driven_tasks()`，让 `run_hold` 到期与 `serial_expect` 超时
   不再依赖外部请求。
3. `main/app_flasher.c` / `main/app_flasher.h`：新增 `flasher_reboot_target()`，
   flash 收尾的复位改为直接调用 `target_io_reset_target()`（治具 BOOT/EN GPIO 路径），
   并保留其 `esp_err_t`；新增 `app_flasher_last_reboot_ok()`。
4. `main/app_cmd.c`：flash 结果 `rebooted` 改为 `reboot && app_flasher_last_reboot_ok()`，
   不再回显请求参数。
5. `center_server/tests/test_control_plane.py`：新增 4 个回归用例（重复命中不延长、
   到点落 passed、超时落 failed、后台循环无请求也会 tick）。

兼容性：不改动对外 API 契约；`app_flasher_session_end()` 返回值保持 `ESP_OK`（写入与校验成功即
成功），复位结果通过结果字段与日志体现，调用方可据此区分"写完但没重启"。

## 执行与验证

### 环境

- 工作站：Apple Silicon macOS；控制面以用户级 LaunchAgent 常驻（`RunAtLoad` + `KeepAlive`）。
- 编译：受控容器构建器 `manage.sh`，官方 `espressif/idf:v5.5.4`（linux/arm64）一次性容器。
- 设备：PoE P4 治具 5 台在线；本次**未**对任何 DUT 执行写操作。

### 命令

```bash
# 中台
center_server/.venv/bin/python -m py_compile center_server/run.py center_server/center_server/__init__.py \
    center_server/center_server/schemas.py center_server/center_server/store.py center_server/center_server/main.py
center_server/.venv/bin/python -B -m unittest discover -s center_server/tests -t center_server

# 固件（受控构建器，禁止绕过）
manage.sh build --project <esp-flasher-by-esp32p4> --idf v5.5.4 --target esp32p4 --format jsonl --timeout 1800

# patch 可应用性
git apply --check patches/0001-center-server-run-hold-and-sweeper.patch   # base 7966d15
git apply --check patches/0002-firmware-truthful-reboot-result.patch      # base 7966d15
```

### 结果

- 单元测试：71 个用例连续 3 次全部通过（修复前 `run_hold` 相关行为只有 1 个取消类用例）。
- 固件：构建 `status=succeeded`、`exit_code=0`、ESP-IDF v5.5.4 / esp32p4，
  `ESP32-P4-Flasher.bin` 1211168 B、SHA-256 `b2fc1229…b7a0`（两次构建产物一致）。
- 部署：重启前确认无进行中任务与命令；重启后 `/health` OK、`Application startup complete.`、
  5 台节点全部回到 online / idle / allocatable。
- 原始证据见 `evidence/`（时间线、事件表、测试输出、构建结果、部署自检）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 容器编译成功，产物 SHA-256 可复现（证据 4） |
| flash | NOT RUN | 未烧录任何固件（需用户再次授权） |
| transport | PASS（历史数据） | 复位后新会话连续收到 2382 帧 / 683 s app 日志（证据 1） |
| device_response | NOT RUN | 未做设备交互式验证 |
| data_behavior | PASS | 中台状态机行为由单元测试覆盖：重复命中不延长、到点落 `passed`、超时落 `failed`（证据 3） |
| visual_or_physical | NOT RUN | 本记录不涉及显示/物理行为 |
| review | PASS | 逐条核对两条结论与代码路径，更正不成立的判断 |

## 验证边界

- 未实机烧录 `patches/0002` 版本的新固件，`rebooted` 新语义只有编译期证据。
- 中台修复已部署到常驻服务，但"断言命中 + run_duration 到点"没有在真实硬件任务上端到端复测；
  该路径由单元测试覆盖（含"无请求也会 tick"）。
- 未解释复位后最早 0.3~0.4 s 串口字节为何不在采集窗口内；本记录只陈述"缺 ROM banner ≠ 未复位"。

## 风险与回滚

- 不可逆操作：无。本次没有烧录、OTA、擦除或改设备配置；对 DUT 只做了只读的会话/数据库查询。
- 中台改动回滚：`git revert` 对应提交，或对 `patches/0001` 反向应用后重启常驻服务。
- 固件改动回滚：不烧录即无影响；如需回退，忽略 `patches/0002` 即可。
- 后续若做实机复测：先读取 `device-test-center` skill、确认目标节点 online/allocatable，
  烧录前必须再次取得用户明确授权。

## 追加（follow-up，同日）：版本号与交付产物

- 遗漏项：首轮只改了行为（`rebooted` 语义）与默认中台地址，没有递增 `PROJECT_VER`。
  由于 `fw` 来自 `esp_app_desc.version`、OTA 以 `fw == target_version` 判定成功、
  且设备侧拒绝安装与当前版本相同的镜像，未升版本会让两个不同的构建无法区分。
- 处理：
  - P4 固件 `0.2.0 → 0.2.1`（`CMakeLists.txt`），并同步 `docs/P4_OTA_WIRED_MIGRATION.md` 的基线说明；
  - 中台服务 `0.1.0 → 0.1.1`（`center_server/center_server/__init__.py`；节点不消费该字段）。
- 重新构建并**核对产物内部字段**（不只是改一行文本）：受控构建器 v5.5.4 / esp32p4 成功，
  `ESP32-P4-Flasher.bin` 1211168 B、
  SHA-256 `42be5241ab1b6486ecf0ea53efdda6ab4901d227ec87195ac9d33ab237802910`，
  解析 `esp_app_desc_t`（magic 0xabcd5432）得到 `version=0.2.1`、`idf_ver=v5.5.4`。
- 中台侧：`py_compile` 通过、71 个用例 OK，重启后 `/health` 返回 `version=0.1.1`；
  节点仍报 `fw=0.2.0`（未烧录新固件，符合预期）。
- 构建环境顺带修复：改 `CMakeLists.txt` 会触发 CMake 重新配置 → 容器内组件管理器 `git fetch`。
  构建器 `.env.local` 里的容器回环代理（`127.0.0.1:7890`）会覆盖 Docker Desktop 注入的可用代理导致失败；
  已改为宿主可达的局域网代理地址并从宿主机验证可用。
- 交付以 patch `0003-version-bumps.patch` + `evidence/firmware-version-bump-and-rebuild.txt` 为准；
  首轮 `evidence/firmware-build.txt` 的 0.2.0 产物保留为历史状态。

## 追加（follow-up，同日）：交付与部署

- 交付（delivery）：代码直推内部 GitLab `main`，未走 PR/MR（用户明确要求）：
  `7966d15..f210ef9`；四个提交分别覆盖中台 run_hold 修复、固件复位结果与版本号、
  skill 地址、构建产物忽略与启动脚本可移植化。
- 部署（deployment）：重启常驻服务后 `pid=48461`，`/health` 返回 `version=0.1.1`，
  启动日志出现 `Application startup complete.`（说明 lifespan 生效、后台结算循环随进程启动），
  5 台节点重新注册为 online / idle。
- 交付前的本地检查：`py_compile`、71 个单元测试、`node --check`、`git diff --check` 全部通过。
- 仍未执行：烧录 0.2.1 固件（需授权）、真实硬件任务的到点终态端到端复测。
