# Tab5 ISP 第二轮独立复核

按产品驱动的寄存器和中断契约审查 esp32sim 模型，使用固定 ESP-IDF v5.5.5、
esp_video 2.0.1 和 M5TabOS 0.9.2 P4v1 复跑。首轮统计门禁失败保留在
[首次独立复核](../2026-12-11-independent-isp-review/report.md)，后续修复见
[统计修订](../2026-12-11-isp-statistics-review-fix/report.md)。

## 寄存器与来宾驱动复核

- AF 的取样点位于 gamma、RGB2YUV 和锐化之后。锐化旁路用 gamma 后亮度近似该信号，2×2 Bayer 样本之间的横向差分近似锐度。夹具窗口 A 的闭区间为 x=288..1311、y=88..1111。开启锐化会继续产生完成中断，AF 寄存器保留上次值。锐化图像、梯度最大值、滤波 AF 和 AF 场景监测均保留缺口。[模型 AF 取样](https://github.com/m5agent/esp32sim/blob/4857c1361cd48bc3a4abb4e94a3c8592b4b3172e/esp32p4/src/isp_stats.rs#L203-L255) · [ESP32-P4 TRM §34.5.2.11](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1568)
- TRM 要求各 AF 窗口最大 1024×1024。ESP-IDF v5.5.5 校验端点的坐标范围和顺序，HAL 仍会写入坐标有效的超限窗口。旁路模式为超限及反序窗口返回零，这是模型明示的行为。硅片的超限结果缺少依据。[模型窗口](https://github.com/m5agent/esp32sim/blob/4857c1361cd48bc3a4abb4e94a3c8592b4b3172e/esp32p4/src/isp_stats.rs#L151-L171) · [TRM §34.7.10](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1576) · [IDF AF 参数校验](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_isp/src/isp_af.c#L89-L124)
- AWB 一次 0→1 边沿产生一份结果。定向测试更改输入、清中断、保持高位并再次写 1，检查旧值和未置位的完成状态；随后验证撤销与重新武装。esp_video 2.0.1 的元数据每次完成都需要已启用的 AWB 标志，IDF 连续统计 ISR 明确切换 0→1。[模型边沿](https://github.com/m5agent/esp32sim/blob/4857c1361cd48bc3a4abb4e94a3c8592b4b3172e/esp32p4/src/isp_stats.rs#L49-L71) · [负向测试](https://github.com/m5agent/esp32sim/blob/4857c1361cd48bc3a4abb4e94a3c8592b4b3172e/esp32p4/src/isp.rs#L307-L335) · [TRM §34.7.11](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1578) · [IDF AWB ISR](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_isp/src/isp_awb.c#L318-L322)
- 参考程序从四块输入色生成完整光栅和 RGB565 字节，利用独立的图像裁剪、像素计数、半幅 gamma 和横向像素差计算统计。它复算声明的数字近似，物理相机与锐化输出仍需要专门验证。

## 独立虚拟设备验证

本轮执行平台为 `fcd9080176d6dac0db497d2bd64912348867c6c4`，运行时源码为
`4857c1361cd48bc3a4abb4e94a3c8592b4b3172e`。独立编译的 P4 二进制 SHA-256 为
`a84c23339bbe73635995ed9bc084956edd5d3c8aab0c9506bb5b67b1deb0ba3e`。
两组来宾均完成三次 `esp_isp_gamma_configure` 调用，返回码为 0，最后输出 `TAB5_ISP_DONE`。
服务补丁、ROM、输入图案、固件、观察结果和证据 ZIP 哈希见[会话摘要](evidence/session-summary.json)。

| 用例 | 本轮观察 |
| --- | --- |
| esp_video 2.0.1 | 两种输入各三帧 3,840,000 字节 RGB565，CRC32 `b54da758` 与 `31ca0836`，整帧 SHA-256 和各两份元数据与[独立参考](evidence/reference-summary.json)一致。AF A 分别为 `60416,61603840` 与 `55296,71827456`。 |
| 原版 M5TabOS 0.9.2 Camera | 两份独立会话的触摸打开应用后收到 SCCB `0x0100=1`，CSI DMA 完成 142 和 141 帧，串口均报告 `camera no ar (1600x1200, rotacao 3)`。对每张预览的四块区域抽检，每块 37,152 个像素，方向与注入亮度排序一致。 |
| SC2356 RAW8 旁路 | 两种图案 CRC32 `6ef5091c`、`7c9f530f`，逐帧 SHA-256 匹配。 |
| UIFlow2 2.5.5 默认启动 | `cloud_egress=granted`，面板扫描从 5 增至 416。 |
| Tab5 官方 ESP-Hosted 2.12.6 | P4 NimBLE 探针与启用 BLE modem sleep 的官方 C6 镜像。同一连接两次读回 `00`，间隔 60.300 来宾秒。 |

八个会话均在停止前获取证据 ZIP，逐成员核对大小与 SHA-256，
并交叉核对 ZIP 与会话的固件、板型、源码、二进制及 ROM 身份。零 panic，
随后以 `purge=0` 停止并确认租约和可变 Flash 释放。独立服务已退出。

S3、C3、C6 和 P4 的 Hello 对照各做七组成对交替运行，均保持指令计数和串口输出一致。
用户态 CPU 时间中位数变化分别为 −1.77%、+0.15%、+0.66%、+0.69%。
这些数字覆盖未开启相机的对照负载。[对照数据](evidence/hello-summary.json)

## 复现

独立 Device Service 使用平台锁文件中的控制补丁构建，固件、图案与服务入口见
[ISP 固件及原版 Camera](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_isp)、
[RAW8](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_csi)
和 [Hosted BLE](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_hosted_ble)。
[独立参考程序](code/independent-reference.py)使用 Pillow 13.0.0 读取两组来宾串口和预览图，比对逐帧与统计结果。

```sh
CARGO_BUILD_JOBS=4 cargo build --locked --release -p esp32sim --bin esp32sim --bin esp32sim-p4
CARGO_BUILD_JOBS=4 cargo test --release -p esp32p4 --lib isp::
CARGO_BUILD_JOBS=4 cargo clippy --workspace --all-targets -- -D warnings
CARGO_BUILD_JOBS=4 cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" CARGO_BUILD_JOBS=4 cargo test --release --workspace -- --include-ignored --skip external_
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
    python3 "platform/tools/$validator.py" --check
done
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
gh pr checks 469 -R m5agent/m5stack-esp-emulator
```

实体相机及光学、WASM 相机来宾、JPEG、滤波 AF 和长时采集为 NOT RUN。
生产服务未部署。需要回退时，以平台运行时锁的基线 `bba5fab3` 和 fork
基线 `0a4a25b7` 为引用。

## 测试及交付

- Rust release 工作区 2,355 项通过，38 项按命令过滤。ISP MMIO 定向 4 项、原生及 WASM Clippy、diff 和证据隐私扫描通过。
- 平台 Python 3.12.14 在 `fcd90801` 上运行 2,699 项，2,688 项通过、11 项跳过。Node 22.23.5 的 38 个契约脚本、四个校验器、diff 和 PR scope 通过。11 个跳过项包括 7 个需要固定 UIFlow 源码的用例、1 个可选 Bumble、1 个可选本地编译器和 2 个 LittleFS 资产定位用例。补上 `M5_PYTHON_DEPS` 后单独复跑，两项 LittleFS 用例均通过。
- Fork 合并提交 `08dfde83912fecea66782a6cb23f8d7fa31d9e88` 的树与独立复跑的 fork head 完全一致。标签 `m5-milestone-tab5-isp-20261211` 从远端回读指向该提交。[Fork #69](https://github.com/m5agent/esp32sim/pull/69)
- 平台提交 `81ce21115cc72a774dd877cc86d820c9f6266c88` 固定该合并提交，并在缺口登记中明确超限旁路和锐化后旧计数的边界。默认从机、官方 BLE 从机和原版 98TAB5 从机三组资产通过正常安装身份校验，67 项定向平台测试、四个校验器、diff 和 PR scope 通过。[平台 #469](https://github.com/m5agent/m5stack-esp-emulator/pull/469)
- 平台最终 CI 的两个 platform-contracts 与两个 network-namespace-policy 作业均通过。平台合并提交为 `2ad258b07444b240e10d5cc9b3f91e3d0ba5ac19`，主线重读的锁指向 fork 合并提交。[分支 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48784018662/job/149979530425) · [PR CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48784025250/job/149979552724) · [平台合并提交](https://github.com/m5agent/m5stack-esp-emulator/commit/2ad258b07444b240e10d5cc9b3f91e3d0ba5ac19)
- 六个指定源码工作树均已清理，已并入主线的两个本地 PR 分支已删除。保留两个未并入主线的历史复核分支。
