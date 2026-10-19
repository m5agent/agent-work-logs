# m5agent 统一看板 DOM 增量刷新报告

- 日期：2026-10-19（Asia/Shanghai）
- 目标仓库：`m5agent-dashboard`
- Base commit：`f4bb0a86196695cf6de105f078d02a576fc30b3e`
- 修复 commit：`bd7a6f5`

## 1. 背景与现象

看板每 5 秒拉取一次 `/api/snapshot`。原实现虽然只更新数据快照，但渲染层会反复执行：

```text
panel.innerHTML = 新 HTML
```

这会使所有卡片和列表节点被销毁并重建，导致入场动画重新播放、持续动画重新起跑，并造成明显闪动。
机器人 SVG 也在每次刷新时重新写入。

## 2. 根因

数据轮询本身没有问题，问题在于 DOM 更新粒度。即使内容完全不变，字符串赋值也会替换整棵子树。
对于 Agent 的呼吸/打字动画、设备的旋转光环、ticker 扫光和机器人状态动画，这会形成周期性视觉重置。

## 3. 实现

1. 新增 `patchHTML()`，把目标 HTML 解析到 detached template。
2. 按 `data-key` 匹配同类型节点，保留原设备和 Agent DOM。
3. 递归只同步变化的 attribute、class、style 和文本。
4. 动态列表补齐稳定 key：设备、Agent、服务、任务、事件、指标、脉冲条与分区。
5. 机器人 SVG 只在容器为空时挂载，后续只更新 class 与文案。
6. 数值指标使用 `WeakMap` 状态做连续数值动画，不再依赖会被替换的 DOM dataset。
7. 静态资源缓存版本统一更新为 `20261019c`。

## 4. 验证

```bash
node --check backend/static/app.js
./.venv/bin/python -m pytest tests -q
```

结果：JavaScript 语法通过，`12 passed`。

真实浏览器通过 CDP 在刷新前后比较节点引用：

```text
Overview  sameAgent=true
          sameDevice=true
          sameService=true
          sameStat=true
          sameTicker=true
          sameRobot=true
          sameScroll=true
          syncedChanged=true
```

Agents 页在展开 `Recently idle` 后等待一个刷新周期：最近会话容器引用不变，`details` 仍为展开状态，
滚动位置不变。Hardware、Tasks、Services 页的采样节点和滚动位置也保持不变，控制台无错误。

另验证了 keyed 列表重排、列表转空态、空态恢复列表三条 reconciliation 路径，均通过。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 静态前端无独立构建步骤 |
| data_behavior | PASS | 快照同步时间更新，采样节点引用不变 |
| visual_or_physical | PASS | 实际 Chrome 页面无控制台错误，滚动与展开状态保持 |
| delivery | PASS | 修复提交、浏览器验证和截图完成 |

## 6. 边界与回滚

- 未操作任何 M5Stack 硬件节点。
- 动画本身仍持续运行；改变的是刷新时不再重建承载动画的节点。
- 回退 `bd7a6f5` 后页面会恢复整块重绘行为。
