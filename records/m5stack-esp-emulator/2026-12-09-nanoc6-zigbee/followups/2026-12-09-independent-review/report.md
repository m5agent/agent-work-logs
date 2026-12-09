# NanoC6 原版 Zigbee 离网重入独立复核

## 源码与合并

ESP-IDF v5.5.4 的 HAL 和寄存器定义确立四组 multipan 地址银行。ESP32-C6 的两字 EUI-64 以小端序读写，同一 MMIO 状态进入 RX 地址过滤和 DMA。回归覆盖四组地址、禁用银行和重写高字后的数据包接收。Cooja 的 eFuse 使用按节点生成的本地管理地址，摘要省略所有帧中的地址与 payload。[ESP-IDF HAL](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_hal_ieee802154/include/hal/ieee802154_common_ll.h)

先确认 Tab5 [fork #48](https://github.com/m5agent/esp32sim/pull/48) 和 [平台 #441](https://github.com/m5agent/m5stack-esp-emulator/pull/441) 已合并，再更新两条审查分支。平台保留两条验收记录，重新生成项目快照，并将 runtime lock 的 `ref` 与 `commit` 固定到同一个 fork merge。

| 仓库 | 验证 head | Merge commit |
| --- | --- | --- |
| esp32sim | `a419d34e597140a169cb5f79e691909b7d714df5` | `99908ab011ba83f4f18d78b95440dd5b31397437` |
| 平台 | `fb13e57479117597b7ab6c6db2ba77f962f83eae` | `739d85c02f89dbee3ccd302e69eeb4e394b45709` |

## 执行

按平台复现说明，从 M5Burner 获取原版 light，用 M5Stack Arduino-ESP32 3.3.10-a 独立构建协调器。用锁定 ROM 和独立 state 启动 Device Service，调用 `run.py run-service`。再以 `run-nanoc6-peers.py` 做直连 trace 和 `--isolated` 对照，均执行 `run.py check-direct`。先在原审查 head 执行，再在实际合并后的 runtime 执行。[复现命令](https://github.com/m5agent/m5stack-esp-emulator/blob/739d85c02f89dbee3ccd302e69eeb4e394b45709/tests/firmware/nanoc6_zigbee/README.md)

- 原版 light SHA-256 `a736daf26ca51983bf6a9bd30dd79c3148631291edf50acea1b8f29600183504`
- 独立构建协调器 SHA-256 `cded4bee134d807ae2a26223d11187db83ee362b930a8068ebce746e4924719a`
- C6 ROM SHA-256 `788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551`
- 固定 runtime 的 Device Service 二进制 SHA-256 `ec778444172ff92583f31318393481c1a044ef51a75e4f201aaf7e251372a922`
- 固定 runtime 的独立双租约 ZIP SHA-256 `997a22ee3621ca72fdc9f80ec60aed3abbd9fc3e3ae052edfc50636484d81f35`

## 观察

合并 pin 上，来宾在 2.898 s 入网，7.114 s 报告 `ZDO Leave (0x3), status: ESP_OK`，9.476 s 重新宣布，18.635 s 执行最后一次 Off。GPIO20 WS2812 输出按熄灭、蓝、熄灭、蓝、熄灭变化。直连记录确认 3 组 EUI-64 写入，并关联 69 字节离网发送与 3 字节 MAC ACK。断开转发后，原版只扫描。双租约以 `purge=0` 语义结束，Flash 释放，服务及两个来宾均退出。

## 门禁与限制

- Fork 的 native/WASM Clippy 均通过。release workspace 原 head 2282 项，集成 head 2283 项，native scheduler 集成后 45 项通过。
- 全仓 rustfmt 检查在基线和审查 head 上均报告格式差异。Fork 采用文件现有风格。
- 平台首跑使用本机 Node 26，四项契约因废弃参数失败。切到 CI 的 Node 20 后，原 head 本地全量通过，合并候选通过四个本地验证器和 GitHub 全量检查。平台 PR 的 `platform-contracts` 与 `network-namespace-policy` 均通过。
- Device Service ZIP 的无线事件省略 MAC payload。直连控制器 trace 用于核对实际帧地址与寄存器写入。两份原始捕获留在本地。
- 物理硬件、RF、Wi-Fi/BLE 并发与浏览器 WASM 来宾均为 `NOT RUN`。需要回退时，以源 PR 的 merge commit 为边界同步处理平台 pin 和 fork 变更。
