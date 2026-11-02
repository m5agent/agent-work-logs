# 报告：AtomS3U 与 Atom VoiceS3R 虚拟主机接入

## 背景

`docs/project-snapshot.md` 记录 38 款视觉主机、24 款有运行登记，其余 14 款为仅视觉主机。用户要求把这些设备与仅视觉 Unit 都接入模拟系统。Unit 与其它主机不能凭视觉模型冒充仿真，必须逐板提供设备本地数据面证据。

## 过程与根因/决策

1. **原生运行时构建失效**：`scripts/bootstrap-unit-runtime.py` 的补丁清单在 `0092-esp32-wifi-irq-cache-gate.patch` 处冲突，无法重建当前板卡集。改为使用 `scripts/qemu-wasm-build/sources.lock.json` 的原生层顺序（到 `0109`），可从 pinned QEMU commit 干净重建。该事实已写入 `patches/qemu-m5stack-peripherals/README.md`。
2. **AtomS3U**：官方 PinMap 与 AtomS3 Lite 有实际差异（IR G12、PDM 麦克风 G38/39、Grove G2/G1），因此新建 `m5atoms3u`，不复用 Lite。console case 输出 `BOARD 138` 与 RGB 标记，QOM 观测 RMT/WS2812 帧。
3. **console 通道**：`run_device_matrix.py` 原本固定使用第三路串口（NanoC6 UART2）；无 USB 模型的 S3 板 console 在第一路 UART0。新增 `serial_index` 字段（默认仍为 2）。
4. **Atom VoiceS3R**：官方固件保留真实 UART0 REPL，boot 不能重新安装 UART 驱动（否则 `OSError(-259)`）；改为 native boot。Speaker 数据面需要 `M5SW_I2S_DMA_IRQ=1` 才能观测 DMA 完成，且测试要在音频窗口结束后才退出，否则捕获不到 PCM。

## 改动范围

- 两个新 QEMU machine/board 文件与机器注册（补丁 `0110`、`0111`）。
- 两台设备登记、外设契约（partial）、profile、runtime coverage candidate 组、Grove host-port。
- 两条设备矩阵 console case 与探针。
- 文档、快照与计数测试更新。
- 兼容性：不改既有机器/板级行为；`serial_index` 默认值保持原 NanoC6 语义。

## 构建与运行

```bash
git clone --filter=blob:none --depth 1 --branch esp-develop-9.2.2-20260417 \
  https://github.com/espressif/qemu.git qemu
git -C qemu checkout --detach 40edccac415693c5130f91c01d84176ae6008566
# 按 sources.lock.json 原生层顺序应用补丁到 0109，再应用 0110、0111
../configure --target-list=xtensa-softmmu --enable-gcrypt --enable-slirp ...
ninja -C build qemu-system-xtensa
```

## 证据

见 `docs/evidence/2026-11-02-atoms3u-host/` 与 `docs/evidence/2026-11-02-atom-echos3r-host/`，以及 PR #80 的 CI 结果。

## 未覆盖与风险

- 两款设备均为 virtual-device 限定路径；物理光学/声学/电气 `NOT RUN`。
- AtomS3U 麦克风/IR/Grove、VoiceS3R 功放使能/IR/麦克风/Grove 仍 `planned`。
- 其余 12 款视觉主机与 150 款 Unit 需逐批补协议与数据面。

## 回滚

回滚 PR #80 的两个 commit 即恢复原状；补丁为新增文件，不影响既有机器。
