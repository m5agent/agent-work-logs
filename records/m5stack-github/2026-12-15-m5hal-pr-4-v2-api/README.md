# m5stack/M5HAL #4: v2 API on LovyanHAL core, v0 default review

- 日期：`2026-12-15`
- 结果：`PASS`（host-level tests + host compile fences + review；hardware / virtual-device validation `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5HAL/pull/4>（作者 ainyan03，OPEN，无既有评论）
- 源码版本：PR head `20eaa055b2f19d47a8b59991e4e385762b3e7436`，base `v2 @ 3e23d74bab878b833098675f1e92786821f7a517`；658 个文件，+185,533 / -262
- 环境：本机 macOS host toolchain + PlatformIO native，M5Utility main `336195d0`（0.3.1）；PR CI 在同一 head 上运行

## 结论

未发现阻塞性功能缺陷。PR 在保留 v0 默认入口的同时增加 v2 API，入口/命名空间分离、
v0 兼容路径、Host 原生测试、编译 fence 和 PR 自带 CI 均通过。有两处非阻塞的元数据/维护性
问题建议修正：

1. `.upstream-sync.json` 记录的 `upstream_head_sha` 在公开的 `lovyan03/LovyanHAL` 和作者 fork 中均不可解析；
   274 个 portable 文件与 `lovyan03/LovyanHAL` `develop` 的 `5cc2da91cccc3d2b0e85d68accc0177476d550be` 逐字节一致，
   建议把清单更新为实际同步的 commit。
2. 新增 CI workflow 使用 `M5Utility@develop`（0.3.2），而 `idf_component.yml` 与 `native-build-check.yml`
   仍使用 `main`（0.3.1）；两分支并非同一内容，CI 未验证 manifest 实际解析的依赖版本，建议统一或明确说明。

## 关键证据

- Host 原生测试：`pio test -e test_native` → 1761 test cases，1 skipped，1760 succeeded；
  `pio test -e test_native_ndebug` → 163/163 通过。
- Host 编译 fence：`v0_check_native`、`v2_check_native`、`v2_check_native_inline`、
  `BuildTest_host`、`HowToUse_I2C_host` 全部 SUCCESS；v0 头文件在 C++11 / C++17 下语法探针均 OK。
- 静态/契约检查：4 个 `.github/scripts/check-*.py` 全部 exit 0；variant selection 与
  resource-domain global 两个 stub 检查 PASS。
- Fuzz：`FUZZ_RUNS=100 bash scripts/fuzz-test.sh` 两个目标完成，无 sanitizer 报告（作者完整预算与
  PR CI fuzz job 已通过，仅作为外部证据引用）。
- PR CI（同一 head 观察到的已完成项）：`Build(native)` 全平台 C++11/C++17、`Config Macro Catalog Check`、
  `clang-format Check`、`Arduino Lint Check`、`Check(platform)`、`M5UnitUnified v0 Consumer Check`、
  `build-check-spresense`、`fuzz`、`native checks`、`arduino checks`、`build test (API surface verification)`、
  `build-check-idf` 全部 success；`coexistence checks`、`multi-platform arduino checks`、`ESP-IDF 5 checks`、
  `remote harness build` 及 `build-check-pio` 汇总 job 在记录生成时仍在运行。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：PR 元数据、CI 状态、本机测试/构建日志、上游同步对照、依赖分支对照

## 未覆盖项

- `hardware validation`：`NOT RUN`，本机无 ESP32 实机运行该 PR 的固件或外设路径。
- `virtual-device validation`：`NOT RUN`。本 PR 为库 API 新增，不提供可导入的独立固件镜像；本机 Device Service
  的设备 profile 面向固件运行时，没有 M5HAL 库级 harness，无法在虚拟设备上执行这些 API 测试。
- 本机未安装 ESP-IDF / Arduino / PlatformIO ESP32 工具链，跨工具链构建仅引用 PR CI 结果，未在本机复跑。
- 未逐行审查 185k 行可移植核心；重点核查了入口与共存设计、v0 冻结边界、构建/打包配置、CI/脚本、
  上游同步清单与本地可执行测试。作者报告的实机/全量环境结果仅作为作者声明引用。
