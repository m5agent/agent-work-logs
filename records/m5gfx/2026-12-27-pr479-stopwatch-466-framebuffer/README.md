# M5GFX #479：M5StopWatch CO5300 466x466、触摸范围 465 与 Panel_AMOLED_Framebuffer 修复

- 日期：`2026-12-27`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；
  实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#479](https://github.com/m5stack/M5GFX/pull/479)
  「M5StopWatch: set CO5300 panel size to 466x466, touch range to 465, and fix
  Panel_AMOLED_Framebuffer」，作者 `ainyan03`，英文，OPEN；处理前 comments / reviews 为 0/0
- 源码：PR head `c54b82212dfe4ac0fd90d99d187816e9d411e426`
  （base `96100cf6d4af2399fb9ed56b1429ef7822b6571d`；中间提交
  `4532b7e68b29cc4eb81e354fa10b11edd39c4804`）；2 提交，4 文件，+27/-20
- 环境：macOS arm64；ESP-IDF v6.1（esp32s3，16 MiB flash / 8 MiB OPI PSRAM）；
  Node v22.23.5（host 检查）；Device Service `stopwatch` profile（`esp32sim`，466x466，CST820 0x15）

## 结论

改动正确，未发现阻塞合并的问题。

在 StopWatch 虚拟设备上对 base、仅第一个提交（466x466 面板 + 触摸 465，但未修 framebuffer）、
PR head 做 A/B/C 对照：

- base：识别为 M5StopWatch，`width=468 height=468`；触摸 `raw=100,150` 映射到 `102,153`，
  `raw=465,0` 映射到 `476,0`（使用默认 240x240 配置校准，范围 233 与实际面板不匹配）。
- 第一个提交：`width=466 height=466`；帧缓冲显示明显错位（行首红色块在各采样行出现在
  x=10/100/300/132/454，而非固定的 x=2；采样 1788/2330 像素不符），触摸 `raw=100,150`
  被半缩放到 `51,77`（默认 240x240 校准尚未修复，范围已改为 465）。
- PR head：`width=466 height=466`；全宽条纹/边框画面逐像素符合预期（0/2330 不符），
  rotation=1 四个矩形全部 0 不符（非黑像素 3800/3800）；触摸映射
  `100,150→100,150`、`233,348→232,348`、`400,420→399,419`、`0,465→0,465`、
  `465,0→465,0`（误差 ≤1 px，与作者实机 `scr_max=464,465` 的量级一致）。

host 检查通过：`test/board_detect/run.sh` 含 34 个 C++ 测试通过；`extras/board_spec`
`npm test` 233 pass / 5 skipped / 0 fail、`npm run check` 通过、`npm run generate` 无工作区漂移。
上游 CI 39/40 通过；唯一失败任务在 `Configure arduino-cli` 阶段因
`arduino-cli: command not found` 提前退出，发生在编译之前，与本改动无关。

证据等级：`virtual-device validation`（esp32sim StopWatch）＋ `host-level test` ＋
`code-level verification`。`hardware validation`：`NOT RUN`。

## 关键证据

- 三版本同程序构建产物与构建命令：`evidence/build-summary.txt`
- 虚拟设备标记、触摸映射与帧 SHA256：`evidence/virtual-device-summary.json`
- 帧像素分析：`evidence/frame-analysis.txt`；截图在 `evidence/frames/`
  （`head` / `mid` / `base` 各 rotation 0 与 1 帧）
- 串口关键行摘要：`evidence/serial-head-summary.txt`、`serial-mid-summary.txt`、
  `serial-base-summary.txt`
- host 检查完整输出：`evidence/host-verify.log`
- CI 结果摘要与失败任务：`evidence/ci-status-summary.txt`
- PR 元数据与 diff：`evidence/pr-metadata.json`、`evidence/pr479.diff`

## 文件

- `report.md`：完整评审报告、代码位置与复现步骤
- `run.json`：结构化记录
- `evidence/`：PR 元数据、diff、CI、构建与帧分析、串口摘要、截图
- `code/`：ESP-IDF 测试工程、运行脚本与帧分析脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`；没有实体 M5StopWatch，作者自述的实机 `466x466`
  与 `raw_max=465` 数据未独立复跑。
- CST9217（I2C `0x5A`）路径：StopWatch 虚拟 profile 只建模 CST820（`0x15`），
  该分支仅做代码级核对（`esp32s3_construct.inl` 中 range 改为 465），未做运行时验证。
- `Panel_AMOLED_Framebuffer::display(x,y,w,h)` 的显式子区域 rotation 变换和越界
  `ye` 裁剪：通过代码与 `Panel_FrameBufferBase::display` 对照确认；运行时只验证了
  rotation=1 绘制、全帧刷新与触摸映射，未直接观测显式子区域的 raw 写入路径。
- Arduino-ESP32 本地构建：`NOT RUN`；由 PR CI 矩阵覆盖（除上述 CI 环境失败任务）。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/479#issuecomment-8123990289>（1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）
