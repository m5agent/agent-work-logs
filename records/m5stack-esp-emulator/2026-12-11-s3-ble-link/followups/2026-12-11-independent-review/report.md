# S3 原生 BLE 双 PR 复核

## 控制器与协议

ESP-IDF v5.5.4 的 C3、S3 库及 v4.4.7 的 S3 库共用 `0x60031000` 控制器基址。
S3 的两个 `r_lld_core_init` 都以 `0x09001b00` 核对版本寄存器
`0x60031004`。C3 rev3 与 S3 rev0 的 `em_base_reg_lut` 51 个条目逐字节一致，
覆盖 39 个区域，表 SHA-256 为 `530d44a504f26e84385abb658d4523efc337e369ed0eac8ef4f9ec682a1f45df`。
`r_emi_get_mem_addr_by_offset` 在两套 ROM 都从 `0x60031204` 起读映射。
两颗 ROM 的 `r_lld_rxdesc_free` 都按 20 字节索引 RX 描述符，从 +18 取缓冲区地址，
`r_lld_con_tx_prog` 都从 TX 描述符 +4 取数据指针。
S3 使用自己的 SRAM 窗口 `0x3fc88000`、直接或 FIFO 中断分支和矩阵源 8。
`r_rwip_aes_encrypt` 的 ECB 密钥寄存器起点为 `0x600310b4`，EM 指针寄存器为
`0x600310c4`，通过 `0x600310b0` bit 0 启动。
共享链路层的适用范围以已执行的控制器路径为界，未测量模拟射频或硬件时序。
[ESP32-S3 TRM，表 9.3-1](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=541)
· [ESP-IDF v5.5.4 控制器库](https://github.com/espressif/esp32c3-bt-lib/tree/ebd6043a8e3c3bbde45ee483895303b9c1229ab5)
· [ESP-IDF v4.4.7 控制器库](https://github.com/espressif/esp32c3-bt-lib/tree/e5c0f7256ecf5b5f8eb28c1793051a6b88f95124)

CoreS3 收到全零的 `LL_FEATURE_RSP`。虚拟 central 未声明 DLE，来宾本地控制器以
`0x1A` 完成 HCI LE Set Data Length（`0x2022`），NimBLE 加上 `0x200` 后记为 `0x21A`。
v5.5.4 S3 控制器库的 `hci_le_set_data_len_cmd_handler+0x65` 检查 bit 5；
未设置时进入 `+0x125`，将完成状态置为 `0x1A`。随后的默认 MTU 明文 ATT 读取通过。
复核移除了会对未声明的 `LL_LENGTH_REQ`
回复 `LL_LENGTH_RSP` 的分支，使用现有 `LL_UNKNOWN_RSP`，并加了控制器单元回归。
另修正 S3 全 BLE 模式下校时完成时传给 CPU 调度器的 IRQ 变化，有独立的中断回归。
[Bluetooth Core 5.4，Vol 6 Part B](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-54/out/en/low-energy-controller/link-layer-specification.html)
· [NimBLE 错误码](https://github.com/apache/mynewt-nimble/blob/master/docs/ble_hs/ble_hs_return_codes.rst)

StickS3 的报告出现在来宾方向 PDU。虚拟主机发现支持 Notify 的 Report `0x2A4D`，
对其 `0x2902` 写入两字节小端 `0x0001`，在来宾的 Write Response `13` 后
开始按键验证。两条 `0x1b` 通知的句柄为 `0x001d`。
[Bluetooth Core 5.4，Vol 3 Part G §3.3.3.3](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-54/out/en/host/generic-attribute-profile--gatt-.html)

## 执行与复现

使用平台的锁文件和 Device Service 补丁构建运行时。使用项目的
`tests/firmware/s3_ble_link/run_service.py`、`tests/firmware/nanoc6_ble_link/run_service.py`、
`tests/firmware/c6_coex/run_service.py` 及 `tests/firmware/tab5_hosted_ble/run_service.py --hold-seconds 60`。
从原始链路 PDU 独立校验方向、长度、CCCD 写透与按键报告顺序。证据 ZIP 在
停止会话前获取，并逐项核对校验和。公开摘要移除了广播地址、会话标识及共存捕获中的地址。

首次 Rust 全量运行使用部署 ROM 目录，因缺少 S31 ROM 在 `hello_golden.rs:58` 停止。
同时，使用缺少 Pillow 的系统 Python 首次运行快照校验失败。分别换用固定的完整
CI ROM 集及带 CI 依赖的 Python 3.12 环境。平台首轮全量发现 `docs/workstreams.md`
还有旧的 RUNTIME-10 状态。同步待办与工作流文档后，原合同断言通过。
检查结果及提交身份见 [运行记录](run.json)。

## 边界

本次交付层级为代码合并，无线上部署。完整 HOGP、S3 的 DLE、SMP 配对、
加密 ATT 和 IMU 行为仍需专用验收。浏览器 S3 BLE、物理硬件和 RF 为 NOT RUN。
