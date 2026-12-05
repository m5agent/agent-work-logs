# Pages 发布：Core P4X 浏览器多点触控、Port A Units 与 Pages 门禁修复

## 背景

本次发布把已合并的 `main` 推到正式 GitHub Pages 静态站点，内容包括：

- M5Stack Core P4X 的浏览器（esp32sim）运行、方形 480 × 480 屏幕与多点触控；
- Port A Unit 支持栈；
- Pages 门禁修复（PR #421 / #416 / #417 合并后的 50 例必需门禁）。

当前线上此前为 `pages-20261202-e4ad5e2b`。发布前确认 `main` 为
`59ffcde98d428c0fa2ed1d2a9b17aa04769b1f6e`，没有更新的 Pages 发布，也没有正在执行的
Pages 工作流。仓库所有者对该项目的发布已有长期授权，协调者据此决定发布。

## 发布执行

工作流 `Prepare public simulator site`（`.github/workflows/public-site.yml`）以
`publish=true`、`base_path=/m5stack-esp-emulator/`、空 `service_url`、
`reuse_verified_runtimes=false` 在 `main` 上手动触发：

- Run：<https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47436091692>
- 结果：`success`；`build_runtimes` 两个内核从锁定源码完整构建，`build` 导出并执行全量门禁，
  `deploy` 完成 Pages 部署。

| Job | 开始（UTC） | 结束（UTC） | 结果 |
| --- | --- | --- | --- |
| `build_runtimes (xtensa-softmmu)` | 22:13:28 | 22:31:59 | success |
| `build_runtimes (riscv32-softmmu)` | 22:13:18 | 22:31:00 | success |
| `build` | 22:32:13 | 01:13:52 | success |
| `deploy` | 01:13:57 | 01:14:16 | success |

`build` 的 240 分钟预算覆盖了导出、全部 guest 门禁与 C61 诊断；实际耗时约 2 小时 42 分，
主要由串行浏览器门禁（`M5_QEMU_GATE_WORKERS=1`）占用。

## 门禁结果

聚合报告 `public-qemu-admitted/report.json`：

| 通道 | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| 必需（blocking） | 50 | 0 | 0 |
| 冻结 QEMU-WASM 诊断 | 65 | 7 | 0 |

`expected_cases=122`、`completed_cases=122`、`not_run_cases=0`、`first_failure=null`，
`publication_eligible=true`。7 个诊断失败都是同一种形态：子进程 `guest runner failed`
并以非零码退出（`1 !== 0`），没有断言细节，因此不能据此判断具体客体行为：

- `cardputer-keyboard/cardputer-adv/default`
- `uiflow-editor/stackchan/default`
- `uiflow-editor/atom-lite/default`
- `uiflow-buttons/atom-lite/default`
- `uiflow-buttons/atom-matrix-v11/default`
- `uiflow-buttons/papers3/default`
- `uiflow-editor/paperdiy/default`

这些属于冻结的 QEMU-WASM 兼容内核诊断；对应设备的必需 esp32sim 用例均已通过。
按仓库规则，诊断失败不阻断发布，也不能用本机单例结果替代或关闭。

工作流摘要行记录 `122 independent browser guest cases: PASS`（按聚合器语义，必需通道全部通过）。

## 部署身份

- 源码：`59ffcde98d428c0fa2ed1d2a9b17aa04769b1f6e`
- esp32sim pin：`e603ab27e56cf1d073d8498ef84672d172f6eea6`
- 导出：2,281 个资产，326,846,239 字节，`base_path=/m5stack-esp-emulator/`，`service_url` 为空，
  `publication_eligible=true`
- manifest SHA-256（Actions 导出与线上一致）：
  `38dc897b93eb249ab2abaea10b7cd50a3c0f04e1ee10893c102710a5fd450f92`
- WASM：
  - esp32sim `8db166c9c3a9ac7baf7ee215c0246914bd99781e2fd5b8f7801ae513f9630644`
  - 冻结 QEMU-WASM `8067a6b8d599f81bfe454da0318377fcb783c8ee4198fc69d3a042c1311d2c1e`
  - C61 QEMU-WASM `293ea783163d18edd52f86b451bd32ab6ef15d2498c85f6be42e3ce2df97f19b`
- page_url：<https://m5agent.github.io/m5stack-esp-emulator/>

## 线上回读与浏览器复验

### 资产一致性

下载本次 run 的 `public-simulator-site-preview` artifact，与线上
`https://m5agent.github.io/m5stack-esp-emulator/` 逐项比对：

- manifest 字节完全一致（同一 SHA-256）；
- 2,281 个资产全部返回 200，长度和 SHA-256 与 manifest 及 artifact 文件一致；
- 比对字节数 326,846,239，0 不一致，0 请求失败。

来宾检查完成后再次读取 HTTPS manifest，SHA-256 未变化。

### 虚拟设备来宾

使用本机 Playwright Chromium 156（headless，SwiftShader ANGLE）直接访问正式 HTTPS 站点，
串行执行；固件取自 `github.com/m5agent/m5stack-firmware-archive` main `31f7d1db`（git LFS），
运行前核对完整合并镜像 SHA-256。

| 设备 / 用例 | 固件 SHA-256 | 结果 | 关键断言 | 帧证据 |
| --- | --- | --- | --- | --- |
| Core P4X Arduino display | `37de37e3…a6657ac9` | PASS | `board:31`、`display: 480 x 480`、6 条色条 RGB 精确匹配、画布 480 × 480 且 CSS 正方形 | `evidence/corep4x-display-bars.png` |
| Core P4X Arduino multi-touch | `bf74435f…5da3ab77` | PASS | CDP `Input.dispatchTouchEvent` 3 点：串口 `1 → 2 → 3 → 2 → 1 → 0`；触点释放顺序 slot 2、1、0；3 个独立 pointerId | `evidence/corep4x-multitouch-three-points.png`、`…-released.png` |
| Core P4X 出厂 UserDemo | `858b1c21…b278970` | PASS | 画布滑动命中 `rawFrameCanvas`；切到 Function 界面，标记像素 `[230,223,230]`、`[99,93,99]`（±1 内） | `evidence/corep4x-userdemo-function.png` |
| CoreS3 冻结 QEMU-WASM 存量参考 | `78961297…d59fbd3f` | PASS | 49/49 检查：原 Arduino 显示、屏幕触摸、PIR、Stop/重开生命周期 | — |

CoreS3 用仓库固定的线上验收器，以 `M5_PUBLIC_URL` 指向正式站点；该路径会按需注册
Service Worker 并重载一次，测试自带的 `qemu-wasm` 入口负责隔离。Core P4X 走默认 esp32sim
路径，不需要共享内存隔离，首访也不触发重载。

每次会话 Stop 后按 CDP `Target.getTargets` 统计：运行中 1 个 esp32sim Worker（CoreS3 为
engine + 5 个 pthread），停止后 0 个 Worker、0 个 iframe。

## 发布产物

- 标签：`pages-20261205-59ffcde9`，指向 `59ffcde98d428c0fa2ed1d2a9b17aa04769b1f6e`
- Release：<https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261205-59ffcde9>
- 附件：`public-site-preview-live.tar.gz`，194,476,719 字节，
  SHA-256 `c5858318d32fc88c50774f0b098c70db6331b87a551a107660cc6fd5a0d3c6b8`
  （由本次导出目录打包，与线上资产同源）

## 边界与回滚

- 浏览器复验只覆盖 Core P4X 与 CoreS3；其余板型由同一 run 的托管门禁覆盖，未在线上逐板复跑。
- 本机复验使用软件渲染，不断言硬件 ANGLE 渲染。
- 7 个冻结诊断失败保留原样，未在本轮重跑或定位。
- 无实体硬件、RF、功耗、光学或机械结论；未运行 native Device Service。
- 回滚：将 Pages 部署切换到上一版本（`pages-20261202-e4ad5e2b` 对应 run 46741792265 的
  artifact）重新部署即可；标签与 Release 为只读历史，不修改。
