# M5Tab5-UserDemo #25 Tab5 构建配置复现

- 日期：`2026-12-26`
- 结果：`PASS`（host-level test：在 ESP-IDF v5.5.7 上精确复现 configure 失败，并按提示补齐两个选项后完成完整构建）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5Tab5-UserDemo/issues/25
- 源码版本：`m5stack/M5Tab5-UserDemo @ 5bff566f0166032a9c1c5a23644a7ae075028091`
- 环境：macOS 主机；ESP-IDF `v5.5.7`；`riscv32-esp-elf-gcc 14.2.0`

## 结论

问题可复现，原因是 README 的“fresh `sdkconfig` + menuconfig 选择 Chip revision”
流程存在配置粘滞：无 `sdkconfig` 时 `idf.py menuconfig` 目标会先用 Tab5X 默认值生成
`platforms/tab5/sdkconfig`，其中写入 `# CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM is not set`
和 `CONFIG_CACHE_L2_CACHE_LINE_128B=y`。随后在 menuconfig 里选择 `revisions < 3.0` /
最低 revision v1.0 只会打开 `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y`，这两个已保存的
可见选项不会自动切回 Tab5 默认值，于是 `platforms/tab5/main/CMakeLists.txt:73-78`
按设计报错。按报错提示同时在 menuconfig 打开 `Prefer SPIRAM for transport buffer
allocations` 并将 `L2 cache line size` 设为 64 Bytes 后，configure 与完整固件构建均通过。

## 关键证据

- 构建：ESP-IDF v5.5.7 下复现 `CMake Error at main/CMakeLists.txt:74`；补齐两个选项后
  `idf.py build` exit 0，`m5stack_tab5.bin` 0x521f00 bytes，app 分区剩余 49%。
- 配置：`sdkconfig-failure.txt` 与 `sdkconfig-workaround.txt` 显示 L2 行大小和 ESP-Hosted
  缓冲位置是报错差异所在；CPU 360 MHz / PSRAM 200 MHz 会自动切换。
- 产物：`m5stack_tab5.bin` SHA-256 `0f8b962b5cc56b0c35f00a134a2023fece2397147a8c55380327de23a19f6f3b`；
  `m5stack_tab5.elf` SHA-256 `e0849ccee98271e360699127a3fd70a483891d88012109d02d0de79f7ebf4b47`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/repro-summary.md`：命令与复现步骤摘要
- `evidence/configure-failure.log`：失败与修复后的 configure/build 摘要
- `evidence/sdkconfig-before-revision.txt`、`evidence/sdkconfig-failure.txt`、
  `evidence/sdkconfig-workaround.txt`：三个阶段的配置摘录

## 未覆盖项

- 未在物理 Tab5 或虚拟设备上烧录运行；失败发生在 CMake configure 阶段，尚未生成固件，
  本次结论只覆盖构建配置链路。
- 未测试交互式 curses menuconfig 的按键操作细节；使用与 menuconfig 目标相同的
  Kconfig 生成结果和等价 sdkconfig 选择复现。
- 未修改上游仓库或提交 PR。
