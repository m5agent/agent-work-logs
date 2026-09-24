# 中台「节点一直显示被占用」：清掉卡死的 taskless 命令并补上自愈

- 日期：`2026-09-24`
- 结果：`PASS`（现场解封 + 根因定位 + 代码修复 + 单测/实机自测 + 服务已重启生效 + 已推送）
- 工作类型：`service_debug` + `code_change`
- 问题来源：用户问“硬件区那个 stopwatch 一直显示被占用”
- 环境：Apple Silicon macOS；内部设备中台（launchd 托管，端点与节点标识已脱敏）
- 涉及对象：中台节点 `stopwatch`；中台仓库 commit `35a2efd`（base `90c3add`）

## 结论

1. **不是真被占用**：节点 idle/online、无租约、无任务；是服务端把它判成 `allocatable=false`，
   原因字段 `availability_reason="command_active"`，而控制台前端直接把这个字段当标签渲染。
2. **元凶是一条卡死的 taskless 命令** `cmd-be1a5a9cac7c4d48`（`repl_exec`，状态 `acked`，
   2026-09-22 11:25:56 acked 后 46.7 小时没有任何更新）。它是分块上传 UIFlow 脚本时留下的，
   P4 接收后从未回报结果。
3. **既有兜底缺口**：节点重启有 boot_id 对账，但“节点一直活着、结果丢了”的情况没有任何超时回收；
   `admin cleanup` 只删终态命令，也清不掉 `acked`。所以这条命令会永久堵住节点。
4. **立即解封**：给该命令补一条 failed 结果 → 节点立刻恢复可分配（已在线确认）。
5. **代码修复（已上线）**：中台后台 sweeper 增加 taskless 命令超时回收 ——
   声明了 `timeout_ms` 的命令按“声明值 + 120s 宽限”回收，未声明的走 60 分钟兜底；
   与阻塞判定完全同一集合（只碰 `task_id IS NULL` 且在途的命令，不动 task 命令、不动 monitor 开关）。
6. **验证**：新增 4 个单测（88 tests 全绿）+ py_compile + patch 对 base 可 `git apply --check`；
   重启服务后用合成数据做了一次实机自测：超预算命令数秒内被回收、未超预算的在途命令保持阻塞（无误杀）。
7. 服务已通过 launchd 重启生效，5/5 节点恢复 online/idle/allocatable；改动已推送到内部中台仓库。

## 关键证据

- `evidence/stale-command-diagnosis.txt`：现场判定链、卡死命令、旁证与缺失兜底
- `evidence/sweeper-selftest.txt`：服务重启后的实机自测（超预算被回收 / 在途不误杀 / 自测数据已清理）
- `evidence/test-and-deploy.txt`：代码改动清单、单测与 py_compile 结果、launchd 重启与重启后状态
- `patches/0001-retire-stale-taskless-commands.patch`：修复补丁（base `90c3add`，已校验可应用）

## 未覆盖项

- task 命令（`task_id` 非空）若同样卡在 `acked`，本修复不处理——那属于 task 生命周期问题，需要单独设计（本次刻意收窄范围）。
- 中台 UI 未改动：`command_active` 目前只显示原因字符串，不显示命令 ID/卡住时长（那需要新增接口字段，按“不改接口”的约束未做）。
- 未做压力/多节点并发下的回收行为验证（逻辑只按时间与状态判断，不涉及并发写竞争）。

## 说明

- 本记录不含中台地址、节点 ID、设备标识等内网信息；命令 ID、任务 ID 作为内部可追溯标识保留。
- 直接给卡死命令补 result 属于运维处置动作：`uiflow-code-test` skill 允许“确认不是活跃任务即可记为 failed”，
  但 `device-test-center` skill 有“不要调用 ack/result”的通用约束，本次是**用户明确批准后**执行的。
