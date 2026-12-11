# NET-08 Core P4X A172 与经典 STA

## 源码与输入

平台基线为 `c3e3587f08ea794251cddf5aba9377279596ebd9`，fork 基线为 `34b906aac13746f58440e2ad27d3a2b67a12da5c`。运行时为 `81ab63e20e31796d953cf60138ef5c5650cf5802` 加平台固定 service 控制补丁。A172 的 4 MiB C6 镜像使用 ESP-Hosted 2.12.9 的公开 SDIO 从机、ESP-IDF v5.5.5 和 RISC-V GCC 14.2.0 构建。SHA-256 为 `4f480808ff63260cb2c9c29be98cbdd4877057ef24c8831628ca923f69df3e00`，来源记为 `esp-hosted-rebuild`。A172 厂配镜像未取得可复核摘要。[从机源码包](https://components.espressif.com/components/espressif/esp_hosted/versions/2.12.9/examples/slave)

Core P4X 走 SDMMC 槽位 1 和其自身的 GPIO 矩阵。CLK/CMD 用 G43/G44，D0–D3 用 G45–G48，C6 EN 用 G42。Device Service 的 `runtime_variant="a172"` 需要固定 C6 ROM 和 A172 资产。创建会话时可通过 `network: null` 关闭虚拟 AP。[原版 SDIO 配置](https://github.com/m5stack/M5CoreP4X-UserDemo/blob/2bd4c4435ccb2d9deebe5783bf3b4fb3aed80923/sdkconfig.defaults)

## 虚拟设备验证

| 板型 | 结果 | 同会话观察 |
| --- | --- | --- |
| Core P4X | PASS，官方 Arduino STA 示例；PARTIAL，原厂 UserDemo | 原版两次通过 EN 复位、CMD52/53 和 ESP-Hosted `Received INIT event`，扫描发现一个 AP。配网列表没有连接动作。Arduino STA 示例实际获得 DHCP、解析测试域名并校验 SNTP 响应的 nonce。关闭网络后原版扫描报告零 AP，未装模块的会话离线启动。 |
| Tab5 | PASS | 同一运行时复验官方 v2.5.5 的 2.0.13 SDIO 从机，PCAP 记录完整 DHCP 和虚拟 DNS。 |
| TimerCamera | PASS，官方 Arduino STA 示例；FAIL，两个原版候选 | 默认连接和保存 Flash 冷重启完成 DHCP/DNS/SNTP，显式关网无关联。两个复验的 NVS SHA-256 始终为 `274da18cfee864e3b8c551b886e4c7bfff37d57b3ec1cd3e4808314762b944c2`。TimerCam v1.2 在相机探测报 `0x20004` 并复位，TimerCamRTSP v1.0 在 STA 前触发 `LoadProhibited`。 |
| M5Stick | STA NOT RUN | EasyLoader FactoryTest 在自身板型读出 MPU `0x71`。缺原板型的公开 STA 样本。 |
| StickT2 | STA NOT RUN | 官方 v1.0 原版启动输出 `M5StickC initializing...OK`。缺原板型的公开 STA 样本。 |

每个完成会话先保存证据 ZIP，再用 `purge=0` 停机。全部租约和可变 Flash 已释放。记录保留原版 TimerCamera 失败和随后示例成功的独立执行。原始串口、PCAP、帧及 Flash 只保留在私有档案，公开摘要省略地址和设备标识。[精确摘要](evidence/native-session-summary.json)

## 复验及回滚

使用隔离 Device Service、固定镜像与验证文档中的诊断补丁。拼接或注入文件仅在会话副本中使用。回滚以平台和 fork 基线为准。现有常驻实例无需重启。实机、电气、RF、A172 厂配镜像、A172 BLE 和浏览器来宾为 NOT RUN。

## Fork 交付门禁

`cargo clippy --workspace --all-targets -- -D warnings` 和 wasm32 JIT Clippy 通过。`cargo test --release --workspace -- --include-ignored --skip external_` 通过 2,361 项，过滤 38 个外部样本。WASM 构建、Node 的 P4+C6 Hosted 来宾用例以及证据隐私检查通过。平台候选通过 PR scope 检查。[Fork PR #73](https://github.com/m5agent/esp32sim/pull/73)

## 平台交付门禁

平台 PR 的提交为 `4ecc16523fbc976b2b5d03970dfaf279238a4e24`。首轮全量 Python 有一项失败。A172 的 OpenAPI 说明更新后，审计清单还记录旧摘要。核对接口操作集合后更新摘要，最终全量复跑 2,702 项，2,691 项通过，11 项因可选 Bumble、LittleFS、固定编译器或 UIFlow 源码条件缺失而跳过。这次修复仅更新审计清单，来宾和 Device Service 运行路径与归档的原生会话一致。[平台 PR #476](https://github.com/m5agent/m5stack-esp-emulator/pull/476)

Node v22.23.5 接口契约、`runtime_coverage`、`peripheral_catalog`、`qemu_profiles`、`project_snapshot`、`git diff --check` 和 `check_pr_scope` 均通过。两次独立构建的 A172 镜像逐字节一致。平台 lock 当前固定到 fork PR 的已验证提交，等待 fork 合并后再按流程更新。
