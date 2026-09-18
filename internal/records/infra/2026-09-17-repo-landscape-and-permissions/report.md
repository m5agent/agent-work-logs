# M5Stack 仓库版图与 GitLab 权限基线报告

## 背景

- 来源：用户要求检索 M5Stack 公开仓库，并确认内部 GitLab 项目可见性。
- 目标：建立一份可复核的仓库与权限快照，供后续 Issue、PR/MR 协作判断权限边界。

## 结论

- **公开侧**：GitHub 组织 386 个仓库，54 个已归档；当前账号看不到任何私有仓库。
- **内部侧**：内部 GitLab 可见 292 个项目、8 个 group。
- **写权限**：集中在工厂测试固件组（235 个项目，developer）与 PoE-P4 烧录器仓库
  （maintainer）。另一个仓库为代理账号自身的记录仓库，权限为 owner。
- **只读**：user demo、Arduino 库、内部固件、研发验证和规范模板目录为 internal 可见、
  无写权限。
- **发布流水线**：内部 demo 目录与公开仓库存在明显的同名对应关系，说明内部 GitLab 同时
  承担公开仓库的发布暂存区。

## 证据

### 可见性统计

```text
GitHub 公开组织     386 个仓库（54 archived，0 private visible）
内部 GitLab         292 个项目（239 internal，53 private）
```

### 权限分布

```text
owner        1
maintainer   1
developer  235
只读         55
```

### 内容读取验证

在只读组中抽样读取一个库仓库的目录树，返回正常，确认 internal 可见性可读。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 本次为只读盘点，无构建 |
| transport | PASS | 两个平台的 API 调用均成功返回 |
| device_response | NOT RUN | 不适用 |
| data_behavior | PASS | 可见性与权限字段可在不同时间点重复取得一致结果 |
| visual_or_physical | NOT RUN | 不适用 |
| review | PASS | 完成命名族交叉比对与权限矩阵分析 |

## 验证边界

- 写权限来自平台返回的权限字段和一次抽样读取，未逐项目执行推送验证。
- 归档状态只反映仓库自身的归档标记，不代表代码质量或维护活跃度。
- 内部项目清单会随时间变化，本记录是特定时间点的快照。

## 风险与回滚

本记录为只读盘点，不含写操作，无回滚需求。后续若要基于本记录执行推送，需先确认目标仓库
的实际授权范围。
