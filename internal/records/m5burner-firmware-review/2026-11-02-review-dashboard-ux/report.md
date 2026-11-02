# 固件审查工作台 UI 优化报告

## 背景

用户指出批次区域直接展示机器字段，不易理解；同时待审固件只显示名称、设备、文件大小和状态，
信息不足。

## 改动

### 待审固件

后端 `/api/pending` 增加：

- `categories`
- `firmwareSummary`
- `versionSummary`
- `sourceUrl`
- `coverUrl`
- `latestReview`

前端改为卡片布局，展示封面、设备、分类、摘要、文件元数据、最近审查和源码入口。
`versionId`、`firmwareId`、完整 SHA 和版本摘要放入默认收起的“技术信息”。

### 批次

- 增加 `/api/batches?limit=`；
- 默认过滤 `total=0` 的历史噪声；
- 默认只显示最近 8 个有效批次；
- 用固件名生成“单条审查 · xxx”标题；
- 状态转中文；
- 显示进度和通过/待复核/失败结果；
- 本地时间替代原始 UTC；
- `batch-*` 放入默认收起的“技术编号”；
- “查看任务”支持按 batch 筛选；
- “显示全部”仍可查看零任务批次。

### 详情

- 中文结论置顶；
- 模拟器失败单独显示为基础设施问题；
- 分层状态卡替代整段 JSON；
- 固件说明、版本说明、证据和事件分区展示。

## 验证

```text
python3 -m py_compile service/app.py                  PASS
node --check <dashboard script>                       PASS
git diff --check                                      PASS
m5stack-web-design audit_tokens.py index.html         PASS, 0 findings
```

浏览器实测：

- 待审卡片 7 个；
- 默认批次摘要 8 个；
- 技术编号默认折叠；
- 批次筛选只保留对应任务；
- 详情弹窗正常打开；
- 页面 1920px 宽度无横向滚动。

## 边界

- 未修改任何 Burner 审核状态；
- 未执行新的固件审查；
- 未做多浏览器像素对比；
- 页面仍在本地控制面运行。

## 回滚

回退到 `bc96422` 前一个提交即可恢复旧页面；数据库结构未改变。
