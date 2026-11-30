# PR 候选精确版本浏览器复验

[PR #298](https://github.com/m5agent/m5stack-esp-emulator/pull/298) 的 `8f28317b2ec67e7ea08f04ed1837ceed689e6b84` 通过 CoreS3、Cardputer-ADV 两款跨站 iframe 编程启动、原默认程序各两次、UTF-8、实际中断、同来宾重跑、独立打开及 Worker 清理。Chrome 本地单次 ready 样本约为 5.49 秒和 4.41 秒。

同一导出重新执行原版 CoreS3 Speaker。准确源摘要 `ec7f07036410d52e87ad801dc36b861802d28daa2d05bb320326a399fc1f7273`。Setup 在实际来宾报告 `OSError: [Errno 2] ENOENT`。49 个 I²S PCM 包进入串流，WebAudio 非零采样为 0。停止后 DedicatedWorker 从 1 到 0。此为预期缺素材的负对照，Speaker 功能仍失败。

正式站点清单摘要与本地候选不相同。仅线上读取清单，候选发布与线上来宾复验仍开放。以上为浏览器 WASM 虚拟设备验证。

[结构化摘要](replay.summary.json)

## 同一跨站预设的原例程输入与工具回归

CoreS3 原 Touch Python 接收实际虚拟触摸，界面从初始坐标更新并回收 Worker。ADV 原轮询 Python 的首次早按未收到预期 stdout。使用同一镜像、同一导出，等待程序进入运行后再等待 700 ms，真实 A 键按下和释放到达矩阵，来宾输出 `a`，停止回收 Worker。保留首次失败记录。[输入、画面及回收摘要](iframe-inputs.summary.json)

Python 3.12 与 Node 22 全平台套件执行 2,596 项，11 项按套件配置跳过，零失败。浏览器 Node contracts、四项生成数据校验、PR 范围及 diff 空白校验通过。首次误用 Node 26 的 Python 调用因该版本不识别旧参数，有四项工具失败。最终复跑使用仓库 CI 的 Node 22。
