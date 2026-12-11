# Tab5 Camera 启流阻塞修复

## 首个阻塞点

用 esp_video 2.0.1 和 ESP-IDF v5.5.5 构建的来宾夹具，在旧运行时
`8ddc8860e7532a93eb1564809084cd59e281ca47` 上完成 `esp_cam_ctlr_start`、`esp_isp_enable`
与 AWB、AE、直方图配置。进入 `esp_isp_gamma_configure` 后 35 秒内未返回，
没有 DW-GDMA 完成，来宾零复位。ESP-IDF 写
`ISP_GAMMA_UPDATE` 后等待硬件清位。此前模型存储该位后没有清零。
[ESP-IDF v5.5.5 ISP LL](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/hal/esp32p4/include/hal/isp_ll.h#L2449) · [ESP32-P4 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf)

第一次夹具无条件提交了 S_FMT，在已是 RGB565 的情形收到 EINVAL。
新夹具遵循原版 G_FMT 判断。另一轮采集器在分配状态提前读取 reset_count，
退出后仍停止并释放了会话。独立的最终负控使用与正控相同的合并镜像重现
gamma 等待。这些失败保留在[证据摘要](evidence/summary.json)。

## 实现

P4 ISP 更新 strobe 在配置时载入各通道的曲线并清位。来宾开启 RAW8 至
RGB565 后，CSI 模型处理 Bayer 2×2 样本，应用已装载的 gamma 曲线，并从
CSI FIFO 通过现用 DW-GDMA 写入来宾缓冲区。AE、AWB、AF、直方图以及
锐度指标由输入图像计算。引擎完成时锁存中断状态，按掩码将 IRQ 100
送入 P4 中断矩阵，来宾可用 W1C 清除。AF 和锐度使用水平亮度差分。
直方图末项按寄存器低字节的复位值处理。

## 执行与读回

来宾运行时使用平台候选 `753f751595e702f6ba9598be973a369bcbd8f6cb`。交付提交 `a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea` 更新两个平台测试断言和生成快照。已核对夹具、Device Service、组件目录和运行时锁在两次提交之间没有变化。

运行时 `3f84855b0156b0f8b12d542885b71952d1b313fd`，P4 可执行文件 SHA-256 `9b562cda2a7e46618052809090de39599c5c1937fba7d3e9f78c43ddfba24c83`。
来宾夹具合并镜像 SHA-256 `b45d5a7ae8f8131357894eb883eec8abfb72208a633946b6e5acec790297cc22`。两种图案的
三帧完整 RGB565 缓冲区均匹配参考值，CRC32 分别为 `b54da758` 和
`31ca0836`。来宾 V4L2 元数据匹配输入与统计窗口的参考值，AE 中央均值
为 117 和 138。回归夹具和复现命令位于平台提交的 `tests/firmware/tab5_isp/`。

原版 M5TabOS 0.9.2 P4v1 SHA-256 `f880f4cfa22242ce5e9dcce486666c4fd458b751ad94d071151dbb32c432b99b`。
两次干净启动都通过面板输入打开 Camera，并观察到 SCCB `0x0100=1`、
串口 `camera no ar (1600x1200, rotacao 3)` 和连续 DMA。
预览四象限亮度随输入图案改变，并符合 PPA 旋转和镜像后的象限关系。

| 图案 | Frame PNG SHA-256 | RGB 裁剪 SHA-256 | CSI DMA 完成 |
| --- | --- | --- | --- |
| 0 | `dde0ea49038dd2726cd5e7af568cf5ee80acea3ac882b2cf7e57b47af97731b5` | `0cc5dbd098dea3dd92b4ab8649754fd0ebd19c2e9716bf1c9eba17bd54f303e4` | 143 |
| 1 | `567e4dc4ef132924ab821684384f1cfd894cb7bc50cd6e1aa4aba451afe40f4d` | `fd05385cc4d2115e0f660ead0e9d27275170131576267279c0c85f6a361f1f33` | 143 |

原 CSI RAW8 旁路及零 BLOCK_TS／SHA IRQ 用例各通过两张图案。原版 UIFlow2
2.5.5 默认会话显示主页并保持 `cloud_egress=granted`。所有会话均零复位，
证据 ZIP 在停机前读取，停机回执显示租约及可变 Flash 已释放。

## 门禁

- `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2,348 项，38 项按过滤规则排除。
- `cargo test --release -p esp32p4 --lib` 通过 67 项。
- `ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops` 通过 48 项。
- 原生与 WASM 构建目标的 Clippy 均通过 `-D warnings`，fork 证据隐私检查和 `git diff --check` 通过。
- 平台首次全量执行 2,697 项，3 项失败、11 项跳过。失败来自两处旧的相机覆盖断言和过期生成快照。更新断言及快照后，3 项定向复跑全部通过。
- Python 3.12 全量 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 共 2697 项，11 项跳过。
- Node 22 `npm run --prefix platform/tests test:contracts` 的 38 个合约脚本通过。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`、`git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 通过。
- 额外的 `rustfmt --check` 报告了 ISP 文件的排版差异。fork 的 CI 工作流没有 rustfmt 步骤。

四款芯片各完成 7 组交替 Hello 回放。每款芯片的指令数和来宾串口 SHA-256 全部一致。P4 Hello 未开启 Camera。下表为主机用户态 CPU 时间，单位为秒。
基线 7ce3034a 与已合入的 0117a782 源码树均为 `55e925efcb408662d61ed197028ed2b0111be151`。

| ESP32 | 来宾指令数 | 基线中位数 | 候选中位数 |
| --- | --- | --- | --- |
| S3 | 4,294,726 | 0.058222 | 0.058373 |
| C3 | 480,000,000 | 0.354921 | 0.355155 |
| C6 | 480,000,000 | 0.212269 | 0.212730 |
| P4 | 1,080,000,000 | 1.962576 | 1.966721 |

[交替回放摘要](evidence/hello-control-summary.json)

## 未执行范围

实体相机和其他板型、WASM 来宾、长时采集及 JPEG 照片保存均为
`NOT RUN`。本项验收覆盖同一板型的虚拟预览。完整 ISP 滤波、光学和
模拟曝光的硅片等价性需要另外验证。回退方式为恢复平台原运行时锁。
