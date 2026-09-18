# 工作记录自动发布链路自检 报告

## 背景

- 来源：agent 中心的自检任务（Task ID `5efafd4b-ecec-4631-981a-4a5988cd15b2`），非外部 issue/PR。
- 需求：确认「任务在工作区写出工作记录 → 宿主机采集 → 装入记录仓库 → 按分层规则发布」这条
  链路能被一次普通任务走通，并把本次执行本身写成一条符合规范的工作记录。
- 目标：在任务工作区按工作记录规范落一条待发布记录，只验证记录结构与分层判定，不夸大未被
  执行的部分。
- 约束：任务未指定代码仓库、IDF 版本、目标芯片与设备；工作区在任务开始时为空，除本记录外
  不得改动其他文件。

## 结论

- 状态：**PASS**（覆盖范围 = 记录结构 + 分层判定；发布动作未在本会话执行）。
- 关键判断：本记录满足发布链路的输入契约，可以被采集器识别为一条待发布记录，并会落到内网层。
- 改动范围：只在任务工作区新建
  `worklog-record-pending/records/agent-center/2026-09-18-worklog-publish-selftest/`，
  含 `README.md`、`report.md`、`run.json` 三个文件；未修改其他文件。

链路分工（本次自检的边界）：

| 环节 | 执行方 | 本会话是否执行 |
| --- | --- | --- |
| 在任务工作区写出待发布记录 | 任务内的 agent（本次） | 是 |
| 识别待发布记录、结构校验、装入记录仓库、提交、推送 | 宿主机侧采集器（工作记录仓库） | 否 |

## 证据

### 记录结构

```text
worklog-record-pending/records/agent-center/2026-09-18-worklog-publish-selftest/
|-- README.md
|-- report.md
`-- run.json
```

`run.json` 关键字段：

```json
{
  "kind": "agent_center_task",
  "overall_status": "PASS",
  "publish": "internal",
  "source": { "base_commit": "main", "agent_center_task_id": "5efafd4b-..." }
}
```

`publish` 显式声明为 `internal`：本次是 agent 中心内部链路自检，对外部读者没有价值，按
「拿不准就进内网层」的规则留在内网层，不进入公开层。

文件校验值（SHA-256，写入本报告时的取值）：

```text
9ed47d18bd6f9a9ae86c671f609d35d2a29bc5e921d0431cfd2b769a77c9dfc1  README.md
eeb6ec53354d6b38af37ba16945f59717752c61e5e70d99932c562438947e278  run.json
```

### 执行

- 环境：Apple Silicon macOS 上的 agent 中心任务工作区；未记录内网端点、主机名与设备标识。
- 命令 1（目录与文件清点）：

  ```bash
  find . -type f | sort
  ```

- 命令 2（只读调用控制面的工作记录模块，校验本记录）：

  ```python
  # 以文件方式加载 backend/app/worklog.py 后：
  find_pending_records(workspace)   # 定位待发布记录
  validate_record(record_dir)       # 校验 README.md / report.md / run.json 与 JSON 可解析
  record_tier(record_dir)           # 判定发布层
  ```

- 结果：

  ```text
  PENDING_DIRNAME   -> worklog-record-pending
  REQUIRED_FILES    -> ('README.md', 'report.md', 'run.json')
  find_pending_records -> ['worklog-record-pending/records/agent-center/2026-09-18-worklog-publish-selftest']
  validate_record   -> []
  record_tier       -> internal
  kind / status / publish -> agent_center_task / PASS / internal
  ```

  说明：校验过程中先出现一次 `validate_record -> ['missing report.md']`，那是本报告尚未写入时的
  中间状态，不是缺陷；补齐 `report.md` 后重跑得到空问题列表。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 任务未指定 IDF 版本与目标芯片，没有需要构建的工程 |
| flash | NOT RUN | 无固件、无设备，未做烧录 |
| transport | NOT RUN | 不涉及 UART/I2C/SPI/USB/HTTP 链路的真实收发 |
| device_response | NOT RUN | 无外设或服务协议交互 |
| data_behavior | NOT RUN | 没有被测数据需要随输入变化验证 |
| visual_or_physical | NOT RUN | 无屏幕、LED、继电器或机械行为 |
| review | PASS | 已比对工作记录仓库的记录规范、模板与控制面采集/分层判定代码，本记录结构一致 |
| delivery | NOT RUN | 装入、提交与推送由宿主机侧采集器在任务工作区被采集后执行，本会话未执行 git 操作 |

结构自检项（本记录自身是否满足发布链路输入契约）：

| 检查项 | 状态 | 依据 |
| --- | --- | --- |
| 路径布局与采集器约定一致 | PASS | 位于 `worklog-record-pending/` 下，每目录一条 `run.json` |
| 三个必需文件齐全 | PASS | `README.md` / `report.md` / `run.json` |
| `run.json` 可解析 | PASS | `json.loads` 成功，UTF-8 无 BOM |
| 结构校验无问题 | PASS | `validate_record()` 返回空列表 |
| 分层判定为内网层 | PASS | `record_tier()` 返回 `internal` |
| 工作区未被额外改动 | PASS | 任务起始工作区为空，仅新建本记录目录 |

## 验证边界

本次自检证明的是「记录结构与分层判定正确」，不证明发布动作已发生：

- **未验证**：采集器是否已实际读取本记录、是否成功装入记录仓库、是否提交并推送到内部 GitLab
  与公开 GitHub。这些步骤在宿主机侧按轮询周期执行，本会话没有触发也没有观察完整周期。
- **未验证**：公开层的重建与推送（本记录不进入公开层，因此该分支本次不适用）。
- **未验证**：采集器轮询的最长时延（约一个采集周期）在本次是否按预期。
- **补测条件**：任务结束后由宿主侧采集器完成一轮采集，可在工作记录仓库内核对记录是否出现在
  内网层、是否有对应提交，以此闭环确认发布动作。

另外，任务工作区不稳定（历史任务中已出现过空工作区），因此记录不能只停留在工作区；必须依赖
发布链路落入记录仓库才算真正归档。

## 风险与回滚

- 不可逆操作：本次只有文件新建，没有硬件写入、没有 Git 推送、没有服务配置变更，无需授权范围
  外的动作。
- 授权情况：任务指令本身即授权创建工作区内的记录文件；未触发任何受保护动作。
- 脱敏：记录全文不含凭据、内网地址、主机名、设备 MAC/序列号或测试槽 ID；正文与 JSON 均按可
  公开标准撰写，但仍按规则留在内网层。
- 回滚：直接删除
  `worklog-record-pending/records/agent-center/2026-09-18-worklog-publish-selftest/` 即可；
  若已被采集器发布，则需要按记录仓库的追加式规范补充 follow-up，而不是改写已发布记录。
