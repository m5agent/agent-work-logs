# skill 调用链路问题证据

- 采集时间：2026-09-21（Asia/Shanghai）
- 脱敏：移除内网端点、节点标识、服务器路径

## 1. 任务未绑定设备节点 → 受控设备工具 409

```text
POST /internal/v1/tasks/<task>/devices/repl      -> 409
{"detail":"this tool requires a task configured with an exact device node"}

POST /internal/v1/tasks/<task>/devices/power     -> 409（同上）
```

任务状态快照：`device_node_id = null`，因此任务工具链（REPL/电源/串口/审批）全部不可用。

## 2. 固件门禁依赖 `target.notes`，实际为空

- 节点 config：`target.notes = null`
- 目标状态：`target_state_effective` 初始为 `unknown`；`monitor_open`/`reset_target` 后短暂 `running`，
  随后回到 `unknown`（`target_state_stale=false`）
- 影响：按 code-test skill 字面 preflight，会被判定为「未记录 UIFlow 固件 → 先刷固件」；
  同时「要求 running」与「先跑 REPL 探针」互为前提

## 3. `scripts/find_doc.sh` 无执行权限

```text
$ ls -l scripts/
-rw-r--r--  find_doc.ps1
-rw-r--r--  find_doc.sh

$ ./scripts/find_doc.sh env temperature
zsh: permission denied: ./scripts/find_doc.sh

$ bash scripts/find_doc.sh env temperature
（正常输出：命中 hat/env.md、unit/env.md、unit/envpro.md 等）
```

## 4. `read_flash` 与 monitor 互斥

```text
POST commands {"op":"read_flash","args":{"address":6557696,"len":512}}
-> failed {"code":"busy","msg":"monitor active"}
```

`reset_target` 的默认 `auto_monitor_after=true` 会自动重开监视，因此读 flash/读描述符前必须显式 `monitor_close`。

## 5. 文档/脚本静态审计统计（同一会话）

```text
docs 文件数：356（与 file_tree.txt 声明一致；stem 全部命中）
相对链接失效：0
python 代码块：2303（其中完整程序 451）
代码块语法错误：9
文档 API ↔ 固件导出符号：Widgets/M5.Lcd/Imu/Power/Speaker/Mic 均 0 处误用
skill 内置示例：4 个，全部可编译、API 全部存在
```
