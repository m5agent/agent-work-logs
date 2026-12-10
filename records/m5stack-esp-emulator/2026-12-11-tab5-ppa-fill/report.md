# Tab5 PPA 填充输出格式修复报告

## 背景与根因

旧模型按目标像素宽度截取 `BLEND_FIX_PIXEL` 的低字节。对 M5TabOS 自检的
`0xFF080C18`，2D-DMA 因此收到 `0x0C18`。P4 TRM §40.13 的 RGB 系列寄存器
布局为 `0xAARRGGBB`。ESP-IDF v5.5.5 实机断言确认 RGB565 逐通道截去低位，
因此来宾应得到 `0x0863`。琥珀样本 `0xFFFFD000` 得 `0xFE80`，
与官方 golden 的 RGB(255,211,0) 边框相符。
[ESP-IDF 实机测试](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_ppa/test_apps/main/test_ppa.c#L593) ·
[琥珀色 golden](https://github.com/espressif/esp-idf/blob/d59e7cf1e6aae383cfccb41a9c9994a5e9abf47c/examples/peripherals/ppa/ppa_transform/golden_result.ppm)

ECO5 的 GRAY8 按字节填充，UYVY422 接受 LL 预打包的每两个像素的字，
YUV420 仍不在驱动的填充格式中。v5.5.5 的公共头文件提到填充系数，但
v6.1 LL 将填充排除在系数转换外，驱动亦直接接受灰度值和 Y/U/V 分量。
[LL 系数范围](https://github.com/espressif/esp-idf/blob/fff9895c82d744c7237be8847347bdd1b07c6643/components/esp_hal_ppa/esp32p4/include/hal/ppa_ll.h#L131)

## 执行结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| device_response | PASS | M5TabOS 候选串口 `limpeza de tela por hardware (PPA) testada e funcionando` |
| data_behavior | PASS | P4 总线与 2D-DMA 写回 `0x0863`；官方 driver 探针覆盖七组填充 |
| visual_or_physical | PASS（虚拟设备） | 候选 15.904 秒到 `Início`，设置往返后同一主页像素；UIFlow2 菜单与基线逐像素相同 |
| physical_hardware | NOT RUN | 本任务使用隔离的虚拟 Tab5 |

两个原版均有同运行时对照、0 次后续复位、0 次 panic。先下载同会话证据 ZIP，
后停机并回读历史。第一次采集脚本在异步会话写入运行时身份前退出，属于
`INFRA_ERROR`；修正时序后从新 Flash 重跑。保留旧运行时 PPA 自检失败。
[哈希、串口、面板扫描及停机摘要](evidence/summary.json)

## 复现

- 使用同一平台源码分别绑定基线和候选运行时。按锁文件校验 P4 rev0/ECO5 ROM、C6 ROM、ESP-Hosted 2.0.13 sidecar 和 Service patch。两次构建使用各自的 Cargo 目标目录。运行时身份来自各会话的 `runtime_identity`。
- 用公开发布的原版 [M5TabOS 0.9.2](https://m5burner.oss-cn-shenzhen.aliyuncs.com/community/2108691574435377154/2108694717575491586/2129156007366799361/bin/2129156007366799362.bin) 与 [Tab5 UIFlow2 v2.5.5](https://m5burner-cdn.m5stack.com/community/1/1897200000000002379/2122950087187316737/bin/2122950087187316738.bin)，通过 Device Service 逐个上传、导入为 Tab5 并核对规范化 Flash 哈希。
- 从新 Flash 启动各来宾，指定 `runtime:"esp32sim"`、`runtime_variant:"auto"`、`network:null` 和 `storage:null`。M5TabOS 进入欢迎页后点两次 `(530,1140)`，再点 `(360,580)` 关闭互联网，点两次 `(530,1140)` 完成。主页点 `(450,313)` 进入设置，再点 `(360,1245)` 返回。UIFlow2 保持原版启动，不发送输入。
- 读取新 DSI 画面、USB Serial/JTAG、运行时复位计数及面板扫描。先下载包含 serial、frame 和 QOM 的同会话 ZIP，再以 `purge=0&retain_flash=0` 停机。回读历史并核对租约释放。

ECO5 探针使用 ESP-IDF v5.5.5。进入 [code](code/) 后执行
`IDF_PY_BUILD_JOBS=4 idf.py -DIDF_TARGET=esp32p4 build` 及
`idf.py merge-bin -o build/ppa-probe-merged.bin`。用同一 Tab5 导入路径上传，核对
P4 ECO5 ROM 身份和串口的 `PPA_PROBE_OK`、`PPA_PROBE_PASS`。缓冲区通过
`ppa_do_fill` 写入，逐字节核对输出和未写越界的哨兵。

## 范围与回滚

平台锁在交付分支指向候选运行时提交。回滚时将锁的 `ref` 和 `commit` 恢复到
`505246cfd0cc42090f537bedc526004b29769efb`，重建并校验运行时。仓库记录只含
摘要及哈希，原始日志和帧含设备标识或附带宿主信息，保存在受控本地归档。

## 构建与契约

- `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2,339 项，0 失败。原生与 wasm32 Clippy 的 `-D warnings` 门槛均通过。
- WASM 构建、段检查和 16 个 CI 演示冒烟通过。原版 Tab5 浏览器启动是独立未运行项。
- 平台 Python 全量执行 2,694 项，跳过 11 项，0 失败。四个验证器、Node 22.23.5 契约、`git diff --check` 及 `check_pr_scope.py` 通过。补充探针证据后重跑文档契约 51 项和生成快照检查。
- ECO5 探针的首份合并串口把 UART 与 USB Serial/JTAG 重复计数。保留初始判据错误，按同会话独立 USB 记录及运行时复位计数复核为一次启动、七组通过。探针使用 Ninja `-j 4` 冷重建的镜像。

另开新 Flash 会话使用独立 USB Serial/JTAG 复跑。七组字节全通过，
一次加载应用、0 次后续复位、0 次 panic，停机后租约清零。
[独立复跑摘要](evidence/eco5-replay-summary.json)
