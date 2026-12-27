# M5GFX PR #479 评审报告

## 1. 条目与源码状态

- 仓库：`m5stack/M5GFX`
- PR：[#479](https://github.com/m5stack/M5GFX/pull/479)
  「M5StopWatch: set CO5300 panel size to 466x466, touch range to 465, and fix
  Panel_AMOLED_Framebuffer」
- 作者：`ainyan03`；语言：英文；处理前状态：OPEN、MERGEABLE、comments 0、reviews 0；
  m5agent 此前未回复
- base：`96100cf6d4af2399fb9ed56b1429ef7822b6571d`
- head：`c54b82212dfe4ac0fd90d99d187816e9d411e426`
- 提交：
  1. `4532b7e68b29cc4eb81e354fa10b11edd39c4804` — StopWatch 面板 466x466、触摸范围 465
  2. `c54b82212dfe4ac0fd90d99d187816e9d411e426` — Panel_AMOLED_Framebuffer stride/rotation/clamp
     与触摸在 config 后校准

## 2. 改动范围与代码核对

1. `extras/board_spec/boards/m5stopwatch.json`
   - `display.resolution` 从 468x468 改为 466x466。
   - `co5300` 面板 `width/height` 改为 466（`offset_x=6`、`offset_y=0` 不变）。
   - CST816S/CST820（`0x15`）触摸 `x_max/y_max` 从 233 改为 465；CST9217（`0x5A`）
     从 466 改为 465。其它板卡（如 Dial 240x240 使用 `x_max=239`）同样是
     `resolution - 1` 约定。
2. `src/board_detect/m5/generated/esp32s3_board_data.hpp`、`esp32s3_construct.inl`
   - 生成头与构造代码同步到上述数值；`npm run generate` 后工作树无漂移。
3. `src/lgfx/v1/panel/Panel_AMOLED.inl`
   - 构造函数先 `config(_panel->config())` 再 `setTouch(_panel->getTouch())`，使
     `touchCalibrate()` 使用 466x466 而非默认 240x240 计算 affine 参数。
   - `display()` 针对显式 `(x,y,w,h)` 加入与 `Panel_FrameBufferBase::display`
     相同的 `_internal_rotation` 变换；`ye` 裁剪到 `_cfg.panel_height - 1`，
     `ys > ye` 时提前返回。
   - 发送每行数据改用 `_lines_buffer[ys + i] + x_ofs`，而不是按
     `_cfg.panel_width * bpp` 计算 stride。`initFramebuffer()` 把行宽向上对齐到
     4 像素，466 宽会分配 468 像素的行跨度；旧 stride 会在 466 宽面板上产生
     每行 2 像素偏移。
4. 归一化说明：`xe` 未加与 `ye` 对称的裁剪；但正常调用经 `LGFXBase::display`
   按 `width()/height()` 裁剪，绘制路径也经 clip，当前未发现可达的越界路径，
   不作为阻塞项。

## 3. 验证

### 3.1 构建

- 环境：macOS arm64，ESP-IDF v6.1，xtensa-esp-elf 15.2.0，esp32s3 目标，
  16 MiB flash，8 MiB OPI PSRAM 80 MHz。
- 同一 harness 分别链接三个 M5GFX 版本（库源码未修改）：
  base `96100cf`、commit 1 `4532b7e`、PR head `c54b822`。
- 合并镜像 SHA256 与大小见 `evidence/build-summary.txt`。

### 3.2 host-level test（PR head）

- `sh test/board_detect/run.sh`：全部通过，其中 `C++ test programs: 34 passed`。
- `extras/board_spec`：
  - `npm test`：238 tests，233 pass，5 skipped，0 fail。
  - `npm run check`：`check passed: 66 board(s), 93 resolved combination(s)`。
  - `npm run generate`：66 boards / 60 M5GFX / 58 M5Unified 生成完成，`git status` 无改动。
- 完整输出：`evidence/host-verify.log`（Node v22.23.5）。

### 3.3 virtual-device validation（StopWatch / esp32sim）

Device Service `stopwatch` profile（`esp32sim`，虚拟 466x466 CO5300 与 CST820 0x15）。
每轮固件执行：`M5GFX::init()` → 打印 init/board/width/height → rotation 0 全宽垂直条纹
与边框/水平线 → 抓帧 → rotation 1 四个矩形 → 抓帧 → rotation 0 轮询触摸并打印
raw/mapped。触摸通过 Device Service input 注入 5 个点。

| 构建 | 串口 width/height | 触摸映射（raw → mapped） | 画面 |
| --- | --- | --- | --- |
| base `96100cf` | 468x468 | `100,150→102,153`；`400,420→410,430`；`465,0→476,0` | 条纹/rotation 对 468 几何正确 |
| commit 1 `4532b7e` | 466x466 | `100,150→51,77`；`233,348→119,178`；`400,420→205,215` | 逐行错位；采样 1788/2330 不符 |
| PR head `c54b822` | 466x466 | `100,150→100,150`；`233,348→232,348`；`400,420→399,419`；`0,465→0,465`；`465,0→465,0` | 条纹/边框 0/2330 不符；rotation 1 四矩形 0 不符，非黑像素 3800/3800 |

- 帧缓冲修复的直接证据是 commit 1 与 PR head 的对照：两者都是 466x466，commit 1 的
  `display()` 仍用 `panel_width*bpp` stride，帧中首红色列随行漂移（5 行分别为
  10/100/300/132/454），PR head 改用 `_lines_buffer` 后 5 行均为 x=2。
- 触摸映射在 PR head 上最大误差 1 px（`raw=233→232`、`400→399`、`420→419`），与作者
  实机报告的 `scr_max=464,465` 一致；相比 commit 1 的半缩放和 base 的越界映射（476）
  是明确修复。
- 截图与逐像素分析：`evidence/frames/*.png`、`evidence/frame-analysis.txt`。
- 标记与触摸原始/映射表：`evidence/virtual-device-summary.json`、
  `evidence/serial-*-summary.txt`。

### 3.4 上游 CI

- head `c54b822` 共 40 项检查，39 项 `SUCCESS`。
- 失败项 `esp32:esp32:esp32p4 (3.1.3)` 在 `Configure arduino-cli` 步骤因
  `arduino-cli: command not found`（exit 127）退出，尚未进入编译，属于 CI 环境问题，
  与本改动无关。摘要见 `evidence/ci-status-summary.txt`。

## 4. 结论

- 面板尺寸、触摸范围、生成数据与构造代码一致；`Panel_AMOLED_Framebuffer` 的 stride、
  显式区域 rotation 变换和 `ye` 裁剪修正正确。
- 虚拟 StopWatch 上 base → commit 1 → head 对照逐项证明两个提交都解决了对应问题，
  未发现回归或阻塞项。
- 建议合并。

## 5. 未覆盖项与风险

- 实机 `NOT RUN`；没有实体 M5StopWatch，作者自述的实机 `466x466` 与
  `raw_max=465` 数据未独立复跑。
- CST9217（`0x5A`）路径 `NOT RUN`：虚拟 stopwatch profile 只建模 CST820（`0x15`），
  CST9217 range 改动仅做代码核对。
- `display(x,y,w,h)` 显式子区域 rotation 变换与越界 `ye` 裁剪未通过运行时直接观测；
  运行时验证了 rotation=1 绘制、全帧刷新和触摸映射。
- Arduino-ESP32 本地构建 `NOT RUN`；CI 中除环境失败的 P4 3.1.3 任务外构建项全绿。
- 回滚：本记录仅只读评审；未关闭 PR、未 push 代码、未修改上游仓库。
