# 正式 Pages 跨站工作台复验

浏览器 WASM 虚拟设备验证。生产工作流 `46360148857` 成功部署主库 `ed2db6c9f12716bc15d3f9f57e869f671588e480`。复读清单 SHA-256 为 `1ebb8ce6fe5bef5372fd3ec9f06f94b9fd581291150e54fcf0d8e1aa594f1543`。实际 esp32sim fork 为 `4cbb3e94091442386cea09aa2f1287725c1b995e`，WASM SHA-256 为 `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`。站点源码和运行资产按清单验证。

在 Chrome 独立上下文中分别打开正式 CoreS3 和 Cardputer-ADV 文档。在当前 DOM 新增带 `allow="cross-origin-isolated"` 的预览 iframe，目标是实际 Pages 的固定 esp32sim URL。父页和内页均为 `crossOriginIsolated=false`，SharedArrayBuffer 为 `undefined`。所有内页运行时清单和 WASM 的网络状态均为 200。

| 设备 | 固定 UIFlow2 组合固件 SHA-256 | 冷启动 | 实际输入响应 |
| --- | --- | ---: | ---: |
| CoreS3 | `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49` | 13,492 ms | 触摸后帧变 70 ms |
| Cardputer-ADV | `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd` | 14,059 ms | 键盘输出 23 ms |

两条路径均出现 `M5_UIFLOW_WORKBENCH_READY`，运行固定编辑器例程并中断。独立打开入口实际创建新标签并启动同一固件。两款设备均在停止后回收 Worker。另一次本地预览父页嵌入同一正式 Pages 的对照也通过。

在同一正式文档父页将引擎显式改为冻结 QEMU 后，两款设备保留非隔离状态，启动按钮禁用，没有 Xtensa WASM 请求。合并的 PR #277 需进入后续 Pages 构建，才能在同一公开路由复验冻结 QEMU。物理设备未执行。

[机器可读摘要](run.summary.json) · [生产工作流](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857) · [合并 PR #277](https://github.com/m5agent/m5stack-esp-emulator/pull/277)
