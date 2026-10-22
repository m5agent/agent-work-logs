# StickS3 three.js 外壳复用与接入

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户提供公开项目
  [MarsTechHAN/sticks3.js](https://github.com/MarsTechHAN/sticks3.js)，要求评估并复用其
  StickS3 建模
- 源码版本：`m5agent/m5stack-esp-emulator @ 2368007` + 本次工作区 patch
- 环境：本地静态 Web 服务、Chrome headless、WebGL；无真机操作

## 结论

可以复用，但应复用为“仿真前端外壳”，不能替代 QEMU 或真机验证。已在项目中接入
StickS3 专用的 three.js 外壳：

- 机身按 `48 × 24 × 15 mm` 建模；
- LCD 有效区按 `14.86 × 26.42 mm`、`135 × 240` 建模；
- 物理 `BtnA/BtnPWR` 的命中和按压动画复用上游组件；
- 现有 RGB565 framebuffer 可写入模型 LCD；
- 按键事件可映射回项目逻辑 ID `a/b/power`；
- 仅 StickS3 使用新渲染器，其余 13 台设备保持原渲染器；
- WebGL 或依赖加载失败时回退到原通用外壳。

浏览器 UI、显示桥、输入桥、平台测试和 patch 可应用性均通过。未执行本页面到真实
QEMU framebuffer 的实时串接，也未进行真机外观验收，因此总结果为 `PARTIAL`。

## 关键证据

- `evidence/sticks3-desktop-front.png`：项目页面中的正视结构图
- `evidence/sticks3-desktop-back-iso.png`：拖拽旋转后的背面 3/4 视图
- `evidence/sticks3-tablet-front.png`、`evidence/sticks3-mobile-front.png`：
  响应式检查
- `evidence/bridge-check.json`：RGB565 像素和按键映射检查
- `evidence/ui-test.txt`：浏览器 UI 回归通过
- `evidence/platform-tests-summary.txt`：平台 Python 测试 72/72 通过
- `patches/0001-sticks3-three-renderer.patch`：以
  `2368007` 为 base 的完整工作区 patch，已通过 `git apply --check`

## 文件

- `report.md`：接入判断、实现、风险和验证边界
- `run.json`：结构化记录
- `evidence/`：视觉截图、测试摘要和桥接检查
- `patches/`：可应用到 base commit 的工作区 patch

## 未覆盖项

- 本页面直接读取真实 QEMU 运行实例 framebuffer：`NOT RUN`
- StickS3 真机外观、按键和屏幕同步验收：`NOT RUN`
- 全量 67 项矩阵：`NOT RUN`，本次未修改 SoC、QEMU 控制器或外设模型
- 上游仓库当前未附独立 `LICENSE` 文件：已记录代码中的 MIT 声明，正式再分发前仍需
  补齐许可文件
