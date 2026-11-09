# 2048 Game 1.0 独立应用镜像虚拟审核复验

## 旧失败与实际输入

原审核保存的 505,760 字节 BIN 的 SHA-256 为 `41db3680f167565dc3ba06e30493e5bb9d6985ee2c5c9e7706940d003a1fdcaa`。偏移 `0x20` 为应用描述符，IDF 标识为 `v5.5.2-729-g87912cd291`。旧审核把该应用置于 Flash 偏移 0，在 `0x8000` 得到无效分区项魔数 `0x6970` 而停止。诊断位于分区表错误列表，顶层为空，原页面仅显示错误标题。旧尝试没有创建固件来宾。

## 厂商配方

待审版本提供文件名、字节数和校验值。应用内嵌的构建选项显示 `m5stack:esp32` 3.3.7 和 `m5stack_core2`，选择 16 MiB、80 MHz、QIO、默认分区和启用 PSRAM。官方板包索引验证了平台包及 SDK 包。`boards.txt` 将 `PartitionScheme=default` 映射到 `default_16MB.csv`，两个 OTA 槽各为 `0x640000`。QIO 菜单选择 `bootloader_qio_80m.elf`，转换参数为 DIO、80 MHz、16 MiB。使用板包的 esptool 5.1.0、`gen_esp32part.py` 及 `boot_app0.bin` 重建启动段。原作者是否另有自定义覆盖仍待确认。[M5Stack 官方板管理器](https://docs.m5stack.com/en/arduino/arduino_board) · [官方板包索引](https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json)

按 `0x1000 / 0x8000 / 0xE000 / 0x10000` 放置引导、分区表、OTA 选择区和原应用，未写范围填充 `0xff`。校验分区 MD5、Flash 容量和应用图像均通过，OTA0 应用字节保持完整，另一槽为空。UIFlow2 参考镜像包含不同的 NVS、PHY、factory、sys 和 vfs 布局，本轮使用厂商 Arduino 配方中的 OTA、SPIFFS 与 coredump 布局。[逐段证据](evidence/execution-summary.redacted.json)

将原应用另存为 `application.bin`。以下命令重新生成的引导、分区表和整盘文件均与记录的 SHA-256 一致。

```sh
uv run --no-project --with 'esptool==5.1.0' python -m esptool --chip esp32 \
  elf2image --flash-mode dio --flash-freq 80m --flash-size 16MB \
  -o bootloader.bin bootloader_qio_80m.elf
python3 gen_esp32part.py -q --flash-size 16MB default_16MB.csv partitions.bin
uv run --no-project --with 'esptool==5.1.0' python -m esptool --chip esp32 \
  merge-bin --pad-to-size 16MB -o composed.bin \
  0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 application.bin
shasum -a 256 application.bin composed.bin
```

## 审核改动与实测

审核器先识别 ESP 应用描述符，并按原 BIN 的 SHA-256 选择已验证的启动上下文。它验证芯片、Flash 容量、分区边界和可选中的应用槽，再向 Device Service 分段提交、静态检查和虚拟烧录。原来已合并的镜像继续使用原入口。缺少兼容启动资料时转人工复核。上线检查读取了旧任务的完整分区错误，原 `E_STATIC` 结果仍有记录。审核服务本地部署后的 42 项 Python 3.9 测试及页面 JavaScript 语法检查均通过。

用已保存描述和原哈希 BIN 执行常驻服务 dry-run。结果为 `done / SIM_VERIFIED / NOT SUBMITTED`。执行使用 Device Service 的原生 QEMU 配置 `core2`，QEMU SHA-256 为 `d150c645291e66202d73eb6bdc98900980c2dcb4e851b41d9386dfa6a1ae4b7d`。证据 ZIP 读取的虚拟 Flash 在 `0x10000` 的应用字节与原 BIN 完全相同，逐段回读哈希也与启动段清单一致。串口记录 `rst:0x1 (POWERON_RESET),boot:0x12 (SPI_FAST_FLASH_BOOT)` 和 `entry 0x400805b4`。取证后停止会话，保留画面，释放可写 Flash。[运行证据](evidence/execution-summary.redacted.json)

审核服务已合入内部 `main` 的 `28809fd8b7550388f49a0102bde0cd25a8d101eb`，与本地测试及安装的 `7b4290c404e5071b6825b6c1e6fa6717ed4b0489` 文件树一致。部署的 `app.py` SHA-256 为 `8b089cdfb49a2c1f0539ee7ca1e561845597ea8ef45ceee3ea6ed3acc975fa7a`。Device Service 二进制沿用此前版本。

审核会话接受中心触摸和向左拖动，均捕获到画面变化。另开同一组合镜像的 Device Service 会话，比较棋盘区域像素。先向上再向下拖动后，稳定帧的格子从第 2 行第 1 列及第 4 行第 1 列的两个 `2`，变为第 2 行第 4 列的 `2` 和第 4 行第 3、4 列的 `4`、`2`。向上拖动的中间帧仍在刷新。两次水平拖动在该棋盘状态下未观察到稳定的格子变化。两条会话各自的证据与清理状态单独记录。

## 范围与回滚

这是 `virtual-device validation`。任务及会话标识、运行路径和其他本机细节留在本地，归档保留身份哈希和可复查观察。实物硬件和浏览器路径均为 `NOT RUN`。如需回滚，可恢复前一审核服务版本和配方配置，保留原有审核历史。
