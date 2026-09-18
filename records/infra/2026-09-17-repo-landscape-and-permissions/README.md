# 基础设施 M5Stack 仓库版图与 GitLab 权限基线

- 日期：`2026-09-17`
- 结果：`PASS`（可见性与权限实测）；`PARTIAL`（写权限仅抽样验证）
- 工作类型：`infra_baseline`
- 问题来源：用户要求盘点公开仓库与内部 GitLab 可见性
- 环境：内部 GitLab 实例、GitHub 公共组织、本地 Codex 工作环境

## 结论

公开 GitHub 组织共 386 个仓库（54 个已归档），对当前账号只可见公开仓库。内部 GitLab 对
代理账号可见 292 个项目、8 个 group，其中写权限集中在两个范围：工厂测试固件组（developer）
和 PoE-P4 烧录器仓库（maintainer）。仓库命名族显示内部 GitLab 同时承担公开仓库的发布暂存区。

## 关键证据

- 可见性统计：GitHub 386 / 内部 GitLab 292（internal 239、private 53）
- 权限分布：owner 1、maintainer 1、developer 235、只读 55
- 交叉比对：内部 demo 目录 10 个中 6 个已有公开对应仓库
- 结构化数据：`run.json`

## 文件

- `report.md`：完整分析
- `run.json`：结构化记录
- `evidence/`：统计摘要

## 未覆盖项

写权限只通过 API 返回的权限字段和一次抽样读取验证，未对每个项目执行真实推送测试。
公开仓库的私有可见性无法从当前账号确认。
