# m5stack/M5HAL PR #4 v2 API 评审报告

## 背景

- 来源：<https://github.com/m5stack/M5HAL/pull/4>，作者 ainyan03（FIRST_TIME_CONTRIBUTOR），
  PR head `20eaa055b2f19d47a8b59991e4e385762b3e7436`，base `v2 @ 3e23d74bab878b833098675f1e92786821f7a517`。
- PR 内容：在现有 v0 之外引入 LovyanHAL v2 API，`<M5HAL.hpp>` 保持 v0 默认、`<M5HAL_v2.hpp>` 显式 opt-in；
  包版本升为 `2.0.0-dev`；v0 源码移动到 `src/m5_hal/hal/v0/` 并进入 inline namespace `m5::hal::v0`；
  新增 portable v2 核心、examples、测试、spec 与 CI workflow。规模 658 文件，+185,533 / -262。
- 目标：只读评审并发布一条英文回复；不改代码、不 push、不关闭 PR。

## 结论

- 状态：`PASS`（host-level test + host compile fence + code-level review；`hardware validation` 与
  `virtual-device validation` 均为 `NOT RUN`）。
- 未发现阻塞性功能缺陷。可运行的主机测试、静态检查、编译 fence 与 PR 自带 CI 已完成项全部通过。
- 建议在合并前处理两处非阻塞问题：
  1. `.upstream-sync.json` 的 `upstream_head_sha` 不可解析。公开 `lovyan03/LovyanHAL` 与作者 fork
     `ainyan03/LovyanHAL` 均无 `e1c1f921d08aa76124de1e35711f2d4a857870bc`；PR 中 274 个 portable 文件
     （`src/lhal/`、`impl/lhal/`、`src/lhal_if/`）与 `lovyan03/LovyanHAL` `develop`
     `5cc2da91cccc3d2b0e85d68accc0177476d550be` 逐字节一致（274/274）。建议更新为实际同步 commit。
  2. M5Utility 分支引用不一致：`build-check-{idf,pio,examples,spresense}.yml`、`fuzz.yml` 取
     `develop`（0.3.2，`6c25769c`），`native-build-check.yml` 与 `idf_component.yml` 取 `main`
     （0.3.1，`336195d0`）。两分支内容不同，CI 覆盖的依赖版本与 ESP-IDF manifest 实际解析的版本不一致。

## 代码/结构核查

- 入口与共存：`src/M5HAL.hpp` 仅包含 `M5HAL_v0.hpp`；`M5HAL_v0.hpp` 将 v0 API 放入
  `M5HAL_INLINE_V0 namespace v0`，默认 `M5HAL_V0_INLINE=1 / M5HAL_V2_INLINE=0`；
  v2 使用独立入口与 `lhal::v2` / `m5::hal::v2`，coexist fence 与 native 测试通过。
- v0 边界：对照 base `src/m5_hal` 与新的 `src/m5_hal/hal/v0`，更改集中在命名空间包装、include guard、
  warning 清理、`build_support.hpp` 目标边界、software I2C/SPI `getBus()` pin 键控注册表与错误传播、
  SPI `pins[10]` 修正和新增 `OUT_OF_RESOURCE`；与 PR 描述的 v0 行为变化一致。v0 头文件在本机
  C++11 与 C++17 语法探针通过。
- 构建/打包：根 `CMakeLists.txt` 注册 v0/v2 TU 与私有 `impl` include；`idf_component.yml`、
  `library.json`、`library.properties` 版本与 M5Utility 依赖已更新；`src/CMakeLists.txt` 仅用于
  PlatformIO espidf 独立构建入口。
- 脚本/CI：新增的 4 个静态检查脚本无异常网络/权限调用；CI workflow 使用只读 checkout 和普通
  `pull_request` 触发，未发现 `pull_request_target` + secrets 组合；唯一 `startup_failure` 的
  `Forward events to WeCom digest` 是仓库既有 `pull_request_target` workflow，与本 PR 改动无关。
- 可移植核心同步：274 个文件与 LovyanHAL `develop` 逐字节一致；`.upstream-sync.json` 中
  `frozen_abi_sha256` 8 项哈希与当前文件一致。仅 `upstream_head_sha` 字段不一致。

## 执行与证据

### 本机 host

- 环境：macOS host，PlatformIO native，M5Utility `main` `336195d0`（0.3.1）作为 sibling checkout；
  仓库 head `20eaa055b2f19d47a8b59991e4e385762b3e7436`。
- 命令与结果（完整日志见 `evidence/`）：
  - `pio test -e test_native` → `1761 test cases: 1 skipped, 1760 succeeded`（见 `evidence/native-tests.log`）。
  - `pio test -e test_native_ndebug` → `163 test cases: 163 succeeded`（见 `evidence/ndebug-and-fuzz.txt`）。
  - `FUZZ_RUNS=100 bash scripts/fuzz-test.sh` → 两个目标各 100 runs，完成且无 sanitizer 报告
    （见 `evidence/ndebug-and-fuzz.txt`）。
  - `python3 .github/scripts/check-{docs,config-macros,spec-api,obsolete-api}.py` 与两个 stub 检查
    全部 exit 0（见 `evidence/static-checks.txt`）。
  - `M5HAL_PIO_EXTRA_CONFIG='pio_envs/*/check.ini.cli' pio run -e v0_check_native -e v2_check_native
    -e v2_check_native_inline -e BuildTest_host -e HowToUse_I2C_host` → 5/5 SUCCESS
    （见 `evidence/host-build-fences.txt`）。
  - v0 `#include <M5HAL.hpp>` 在 `clang++ -std=c++11` 与 `-std=c++17` 下 `-fsyntax-only` 通过。
- 说明：首次并发运行多个 PlatformIO 命令时出现本机构建目录竞争导致的临时 `.o` rename 错误；
  单独顺序重跑通过，最终证据文件只保留重跑结果。

### PR CI（同一 head 观察）

- 已完成且 success（详见 `evidence/ci-checks.txt`）：
  `Build(native)` 5 个平台/标准组合、`Config Macro Catalog Check`、`clang-format Check`（src/impl）、
  `Arduino Lint Check`、`Check(platform):Resolve`、`M5UnitUnified v0 Consumer Check`、
  `build-check-spresense`、`fuzz`、`native-fuzz`、`native checks`、`arduino checks`、
  `build test (API surface verification)`、`build-check-idf` 全矩阵（v5.0/v5.5/v6.0 各 target 含
  esp32h21/esp32h4 preview）。
- 记录生成时仍在运行：`coexistence checks`、`multi-platform arduino checks`、`ESP-IDF 5 checks`、
  `remote harness build`、`build-check-pio` 汇总 job。
- 这些 CI 结果是直接观察到的 PR 检查状态，不等同于本机执行。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| host-level test | PASS | test_native 1761（1 skipped）/ test_native_ndebug 163 / fuzz 100 runs |
| host compile fence | PASS | 5 个 native/host env SUCCESS；v0 C++11/C++17 探针 OK |
| static/script checks | PASS | 4 个 check 脚本 + 2 个 stub fence |
| PR CI（观察） | PARTIAL | 主要 matrix（含 IDF 全 chip、native、fuzz、M5UU consumer、SPRESENSE）success；部分汇总 job 记录时仍在运行 |
| code-level review | PASS | 入口共存、v0 变更边界、构建/打包与上游同步核查；两项非阻塞元数据问题 |
| virtual-device validation | NOT RUN | 库 PR 无独立固件镜像/库级 harness，Device Service 设备 profile 不适用 |
| hardware validation | NOT RUN | 无实机执行本 PR 固件/外设路径 |

## 未覆盖项与限制

- 未运行实体硬件；不评价真实 ESP32 外设电气/时序行为与最终提交的实机可用性。
- 未运行虚拟设备：本 PR 为库 API 新增，不提供可导入固件的应用入口；Device Service 的板级设备 profile
  用于固件运行时验证，本机没有 M5HAL 库测试 harness，因此 `virtual-device validation` 不适用。
- 本机未安装 ESP-IDF / Arduino 交叉工具链，相关构建引用 PR CI 结果而非本机复跑；本地仅构建了 host env。
- 未重新执行完整 2,000/100,000 次 fuzz 预算；本地只做 100 次有界运行，PR CI fuzz 任务成功。
- 未逐行审查 185k 行可移植核心与全部 examples；评审聚焦入口/共存契约、v0 变更面、构建配置、
  CI/脚本、上游同步清单及可运行测试。
- 作者正文中的 macOS 2252 项、ASan/UBSan/TSan、ESP-IDF 5.0/5.5/6.0、Arduino/PlatformIO 与实机声明
  仅作为作者证据引用；本记录单列本方直接观察到的 CI 与本地结果。

## 风险与回滚

- 只读评审，未修改 PR、未 push、未关闭条目。
- 建议项均不涉及运行时功能回滚：修正 `.upstream-sync.json` 的 SHA；统一 M5Utility 依赖分支或说明
  两分支的测试范围。
