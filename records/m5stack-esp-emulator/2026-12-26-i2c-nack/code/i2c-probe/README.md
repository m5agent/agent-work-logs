# CoreS3 与 Tab5 的 I²C 跨核探测对照

**virtual-device validation · 驱动对照通过，应用重建待测。** 记录针对 [#495](https://github.com/m5agent/m5stack-esp-emulator/issues/495) 和 [#490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)。以下最小固件用 ESP-IDF 驱动在 Core 0 初始化 I2C0，Core 1 通过 Port A 探测空地址 `0x08`。每个版本分别测试空 Port A 和接入 CardKB 的 Port A。

| 设备与条件 | 原驱动误报 / 100 | 修复驱动误报 / 100 | 修复后 CardKB 字节 |
| --- | ---: | ---: | --- |
| CoreS3，GPIO 2/1 | 50 | 0 | `00 41 42` |
| Tab5，GPIO 53/54，空载 | 0 | 0 | `00 41 42` |
| Tab5，GPIO 53/54，Core 0 有短临界区 | 37 | 0 | `00 41 42` |

每行两种接线的 `0x08` 结果一致，全部完成 100 次查询。修复后空总线的 `0x5f` 也正确返回 `ESP_ERR_NOT_FOUND (0x105)`。CardKB 在位时 `0x5f` 返回成功，三个读取均成功，I²C 数据和来宾串口一致。原驱动的 CoreS3 在未接 CardKB 时误报 `0x5f`，实际接入时仅第一个读取成功。Tab5 空载对照保留了未复现结果。加载版按 [ESP-IDF #19204](https://github.com/espressif/esp-idf/issues/19204) 在 Core 0 交替执行 100 µs 临界区和 20 µs 普通延时，Core 1 每次探测后等待一拍。空载版等待十拍，并另做一次无设备接收及后续探测。这两组对照分别比较同一来宾源码，仅改变驱动。

## 驱动修复

[原驱动](https://github.com/espressif/esp-idf/blob/735507283d5b2f9fb363a1901172dbd9e847945d/components/esp_driver_i2c/i2c_master.c) 在地址 NACK 后等待总线空闲，随后可在另一核中断处理完成前关闭使能。自动 STOP 的 `TRANS_COMPLETE` 仍然锁存。下次使能时若先收到旧完成事件，空地址会误报成功，残留的读状态还可能触发错误的 RX 处理。

上游 [PR #19205](https://github.com/espressif/esp-idf/pull/19205) 已合入。[5.5 分支补丁](https://github.com/espressif/esp-idf/commit/1d76676c781a3c26e8bbc5949f946dc9d3cd35a4) 在正常事务和探测两处使能中断前，复位 `contains_read` 并清除旧的原始中断。可使用 [v5.5.7 驱动](https://github.com/espressif/esp-idf/blob/v5.5.7/components/esp_driver_i2c/i2c_master.c) 重建应用，或在 5.5.4 上应用这个回移补丁并重新测试。全程使用默认调度，未修改中断模型。[既有模型测试](https://github.com/m5agent/esp32sim/commit/6a2d94478888954de54763f67c8fb6b6c6b1b1ce) 保留了屏蔽中断时的硬件锁存语义。模拟时序影响复现频率，表中次数不能推算实机概率。

## 复现

使用 ESP-IDF v5.5.5 及其 Python 环境、GCC 14.2.0（esp-14.2.0_20260121）、CMake、Ninja、esptool 4.14.0、Git、curl 和 shasum。构建脚本在临时目录复制 `esp_driver_i2c`，换成上游 v5.5.4 的 `i2c_master.c`，再构建只应用上述补丁的第二版。脚本校验源码和补丁 SHA-256，保持已安装 SDK 不变。每组的两个 16 MiB 镜像保存在指定的新目录。镜像含编译时间，独立重建时 SHA 会变化。

运行环境为 [esp32sim b41360ac](https://github.com/m5agent/esp32sim/tree/b41360ac13ca669acdfa0538fd67b892cb5d1290) 的 `cargo build --release --locked -p esp32sim`。先激活 IDF 环境，设置 `ESP32SIM` 为该可执行文件、`ESP32SIM_ROM_DIR` 为 rev0 ROM 目录。在本目录运行以下命令。

```sh
for profile in cores3 tab5 tab5-loaded; do
    bash build.sh "$profile" "out-$profile" || exit 1
    bash run.sh "$profile" "out-$profile" || exit 1
done
```

脚本每次从独立 Flash 副本开始，原生 ROM 启动 3 秒。CardKB 输入为 `--i2c-unit 2,1,cardkb,1,65,66` 或 `--i2c-unit 53,54,cardkb,1,65,66`。在位对照验证的是 CardKB；未模拟 FACES 键盘。请参阅[结果摘要](results-summary.json)中的运行时、ROM、Flash 哈希及各次来宾输出。

## 原应用边界

Missing Lover 2009 v1.0.0 的 BIN 描述符为 `v5.5.4-dirty`。在 #495 指定的原版运行时及上述 b41360ac 运行时各启动 12 秒，空 Port A 均出现两次虚假 FACES 检出及两次 `StoreProhibited`，PC `0x4037bbbf`，EXCVADDR `0x0020000f`。原运行时另用 MMIO 跟踪可见，NACK 清除后总线空闲，驱动关闭中断。重新使能以后，ISR 在地址和命令写入前已经清除 `0x80`。复现命令中的 `FLASH_COPY` 是 #495 完整 16 MiB 镜像的新副本，需分别替换为对应的发布版可执行文件。

```sh
"$ESP32SIM" --chip s3 --board m5stack-cores3 --flash-mb 16 --psram-mb 8 \
    --flash-image "$FLASH_COPY" --boot rom --rom "$ESP32SIM_ROM_DIR/esp32s3_rev0_rom.elf" \
    --max-seconds 12 --console both --no-dump --debug i2c --tft-png frame.png
```

独立 MMIO 对照使用全新副本、`--max-seconds 7 --debug mmio`。本目录只提供驱动回归工程。两款原应用使用修复 SDK 重建后的长测、实体设备及其他后端均为 **NOT RUN**。
