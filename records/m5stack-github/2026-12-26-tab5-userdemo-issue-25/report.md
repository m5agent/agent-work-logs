# M5Tab5-UserDemo #25 Tab5 构建配置复现报告

## 背景

- 来源：https://github.com/m5stack/M5Tab5-UserDemo/issues/25（作者 AndrewCapon）
- 现象：按 README 在 `platforms/tab5` 执行 `idf.py menuconfig`，选择
  `Enabled, minimum revision v1.0`，再执行 `idf.py build`，在 configure 阶段报错：

```text
CMake Error at main/CMakeLists.txt:74 (message):
  Tab5 (ESP32-P4 revision < 3.0) has too little internal RAM for the
  ESP-Hosted buffers.  In menuconfig enable 'Prefer SPIRAM for transport
  buffer allocations' and set 'L2 cache line size' to 64 Bytes.
```

- 目标：确认问题是否可复现、区分工具链/代码缺陷与配置流程问题，并验证修复路径。

## 结论

- 状态：`PASS`（host-level test；复现成功且给出可构建的配置路径）
- 根因：`platforms/tab5/main/Kconfig.projbuild:24-32` 中两个配置项的
  `default ... if ESP32P4_SELECTS_REV_LESS_V3` 只对新生成的 `sdkconfig` 生效。
  `README.md:24-35` 要求用 fresh `sdkconfig`，但 `idf.py menuconfig` 目标本身会先执行
  Kconfig 生成，以 Tab5X 默认值写出 `sdkconfig`，其中把这两个可见选项明确保存为
  Tab5X 值。之后在 menuconfig 切换 chip revision 时，它们作为已有值保留，触发
  `platforms/tab5/main/CMakeLists.txt:73-78` 的显式保护检查。
- 改动范围：无上游改动；只读复现。建议上游在 README 的 Tab5 流程中补上这两个
  选项，或提供 Tab5 专用 defaults 文件。

## 证据

### 代码或配置

- `README.md:24-30` 指示 fresh `sdkconfig` 并只要求选择 chip revision。
- `platforms/tab5/main/Kconfig.projbuild:26-32`：

```kconfig
config ESP_HOSTED_MEMPOOL_PREFER_SPIRAM
    bool
    default y if ESP32P4_SELECTS_REV_LESS_V3

choice CACHE_L2_CACHE_LINE_SIZE
    default CACHE_L2_CACHE_LINE_64B if ESP32P4_SELECTS_REV_LESS_V3
    default CACHE_L2_CACHE_LINE_128B
endchoice
```

- `platforms/tab5/main/CMakeLists.txt:63-78` 注释已说明“An existing sdkconfig keeps
  these values when the chip revision range is switched”，并拒绝
  `ESP32P4_SELECTS_REV_LESS_V3` 且未开启 PREFER_SPIRAM 的组合。

### 执行

- 环境：macOS 主机；ESP-IDF `v5.5.7`（`riscv32-esp-elf-gcc 14.2.0`）；
  `m5stack/M5Tab5-UserDemo @ 5bff566f0166032a9c1c5a23644a7ae075028091`；
  依赖通过 `python3 fetch_repos.py` 固定到 `mooncake-ui 38d4fe32c476`。
- 复现命令与结果：

```bash
cd platforms/tab5
idf.py reconfigure      # 无 sdkconfig 时生成 Tab5X 默认值，退出 0
# 将 Chip revision 改为 revisions < 3.0 / minimum v1.0（等价于 menuconfig 选择）
idf.py reconfigure      # CMake Error at main/CMakeLists.txt:74，退出 2
# 启用 CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM=y 与
# CONFIG_CACHE_L2_CACHE_LINE_64B=y
idf.py reconfigure      # 配置完成，退出 0
idf.py build            # Project build complete，退出 0
```

- 失败阶段：`CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM` 保持未设置，
  `CONFIG_CACHE_L2_CACHE_LINE_SIZE=128`；同时 CPU 已自动切到 360 MHz、PSRAM 自动切到
  200 MHz。
- 修复后：`CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM=y`、
  `CONFIG_CACHE_L2_CACHE_LINE_SIZE=64`、`CONFIG_ESP32P4_REV_MIN_FULL=100`；
  完整构建产出 `m5stack_tab5.bin` 0x521f00 bytes，app 分区剩余 49%。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build（复现失败） | PASS | ESP-IDF v5.5.7 下 `idf.py reconfigure` 复现 issue 原文报错 |
| build（按提示配置后） | PASS | `idf.py build` exit 0，生成 `m5stack_tab5.bin` |
| flash | NOT RUN | 配置阶段问题，未烧录 |
| transport / device_response / data_behavior / visual_or_physical | NOT RUN | 未运行固件；不适用于本次构建配置结论 |

## 验证边界

- 未在物理 Tab5 或虚拟设备上运行固件；失败发生在 CMake configure 阶段，固件尚未生成。
- 未通过 curses 界面实际按键操作 menuconfig；依据 CMake 生成目标的行为和等价的
  `sdkconfig` 改动复现。`idf.py menuconfig` 目标在启动界面前执行 `kconfgen --output
  config sdkconfig`，因此同样会先写入 Tab5X 默认配置。
- 未测试其他分支/版本；结论基于 main `5bff566f` 与 ESP-IDF v5.5.7。

## 风险与回滚

无上游修改、无烧录、无不可逆操作；本地临时构建目录可删除。回复为只读 issue 评论。
