# 火山知识库 Basic 传感器检索诊断报告

## 背景

用户在线上 chatbot 询问 M5Stack Basic 的传感器，得到的反馈是资料没有找到。目标不是直接改生产知识库，而是确认：

1. Basic 资料是否实际存在于火山知识库输入和检索路径中；
2. 线上回答失败是因为没有召回、SKU 理解错误，还是回答器使用了冲突资料；
3. 是否能稳定复现错误并形成可追踪的知识反馈。

## 结论

状态：`PARTIAL`。问题已定位并复现，已有知识反馈进入人工评估，但生产知识库和回答逻辑尚未修复。

火山知识库只读列表查询成功，返回 4355 个文档；其中 15 个文档名含 `Basic`，并包含：

- `./output_csv/core/Basic (EOL-停产).csv`
- `./output_csv/core/Basic_v2.6 (EOL-停产).csv`
- `./output_csv/core/Basic_v2.7.csv`

因此不是 Basic 文档没有入库。

根因由两层组成：

1. **资料口径冲突**：Basic 产品页与 SKU 选型/I2C 映射没有板载 IMU；GitHub DeepWiki 摘要把 Basic/Gray/GO/Fire 合并后写成 `MPU6886/SH200Q`。Basic v2.7 的相关视频标题还单独提到“加速计”，进一步增加误召回风险。
2. **回答器查询扩展失真**：追问“M5Stack Basic 的传感器型号是什么？”时，回答器在检索前已把查询改写成 `M5Stack BASIC MPU6886 IMU 传感器 规格`，把未确认的芯片型号带入检索，随后给出 Basic 各版本板载 IMU 的错误答案。

同类问题的回答口径不稳定：

- `M5Stack Basic 的传感器有哪些？` 返回“没有板载传感器芯片”；
- `basic的传感器` 返回“Basic 可以连接哪些传感器”，并把它解释成外接传感器；
- `M5Stack Basic 的传感器型号是什么？` 返回 Basic v1.0 `MPU9250`、v2.6 `MPU6886`、v2.7 `MPU6886/SH200Q`。

随后用同一问题重跑复现脚本，回答又变成“Basic 板载没有 IMU／传感器”，并明确把 `MPU6886+BMM150` 归到 Gray。这说明知识源并非完全缺失，回答链存在上下文或生成路径相关的非确定性漂移。

SKU 级数据明确支持第一种结论：

- `static/comparison/m5core_compare.json` 中 `K001`、`K001-V26`、`K001-V27` 均无 `IMU` 字段；
- `static/connection/controller_i2c.json` 对三个 Basic SKU 的 I2C 设备只列 `IP5306 @ 0x75`；
- 同文件中的 `K002 Gray` 才列 `MPU6886 @ 0x68`，产品页还列有 `BMM150`。

## 证据

### 代码或配置

Basic 产品页的规格表只列 SoC、屏幕、扬声器、按键、电池、IP5306 等，没有板载 IMU：

```text
static/zh_CN/core/Basic.md
static/zh_CN/core/Basic_v2.6.md
static/zh_CN/core/Basic_v2.7.md
```

SKU 选型数据中 Basic 没有 `IMU` 键：

```json
"K001": {
  "SoC": "ESP32-D0WDQ6-V3",
  "Flash": "16MB",
  "Grove Port": "HY2.0-4P x1",
  "PMIC": "IP5306"
}
```

冲突来源使用 board family 粒度，把多个型号合并：

```text
static/zh_CN/github/arduino/M5Unified/Supported Hardware.md
| M5Stack Basic/Gray/GO/Fire | ... | MPU6886/SH200Q | ... |

static/zh_CN/github/arduino/M5Unified/I2C Device Mapping.md
| M5Stack Basic/Gray/GO/Fire | IP5306 | ... | MPU6886 or SH200Q | ... |
```

这些文档是 GitHub DeepWiki 摘要，不是 SKU 级产品页；合并描述不能直接当作 Basic 的硬件配置。

### 执行

- 环境：Node.js 18+；公开 M5Stack chatbot 接口和 M5Stack 官方 MCP 检索。
- 命令：

```bash
node code/reproduce-basic-sensor.mjs "M5Stack Basic 的传感器型号是什么？"
node code/reproduce-basic-sensor.mjs "basic的传感器"
node code/reproduce-basic-sensor.mjs "M5Stack Basic 的传感器有哪些？"
```

- 结果：三组查询均成功收到流式回答，但回答结论不一致；错误型号分支的检索工具参数已经包含未经官方 SKU 页确认的 `MPU6886`。
- 复测：`2026-10-27T15:10:13+08:00` 再次运行同一型号查询，返回正确结论；复测证据单独保存在 `evidence/query-followup-20261027.md`。
- 火山库核对：只读文档列表成功返回 4355 个文档，15 个名称含 `Basic`；统计保存在 `evidence/volcengine-document-list-summary.txt`。
- 知识反馈：`knowledge_feedback` 返回 accepted，已进入人工评估。
- 文档工单：已在 `shaoxiang/nuxt-m5-docs` 创建 [#1](http://gitlab.m5stack.com/shaoxiang/nuxt-m5-docs/-/issues/1)，请文档组确认 SKU 级权威口径并安排修复。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| review | PASS | 已将 SKU 产品页、选型 JSON、I2C 映射和 DeepWiki 摘要逐项对照 |
| transport | PASS | 火山知识库只读列表、公开 chatbot SSE 和 M5Stack MCP 均返回完整结果 |
| data_behavior | FAIL | 相近问题返回互相矛盾或错误型号，且检索改写把错误型号提前注入；同题复测又恢复正确，证明回答非确定性 |
| visual_or_physical | NOT RUN | 本次不涉及屏幕、电气测量或实机 I2C 扫描 |
| delivery | PASS | 知识反馈已接收，文档 issue #1 已创建并回读确认；生产知识未修改 |

## 验证边界

本记录证明的是知识内容和线上问答行为，不证明具体量产批次的实际 I2C 设备。若要把“Basic 所有版本都没有板载 IMU”扩展为硬件适用结论，仍应对目标 SKU 使用实机 I2C 扫描或官方 BOM/原理图核验。

## 风险与回滚

本次没有修改生产知识、仓库文档、CSV、注册表或 OSS 对象，因此没有生产回滚动作。若后续修正，应优先：

1. 在产品页明确写出 Basic 各 SKU 的传感器配置，包括“无板载 IMU”；
2. 把 board family 文档拆成 SKU 级能力矩阵；
3. 回答器禁止在检索前把用户未给出的芯片型号加入 query；
4. 修正后重跑结构化增量同步，并用上述三条查询复测回答一致性。
