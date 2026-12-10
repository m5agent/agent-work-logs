# m5stack/esphome-yaml#134 — Chore: dash naming compile check

## 1. 任务背景

PR: https://github.com/m5stack/esphome-yaml/pull/134（作者 parker-int64，OPEN，head
`cd89a14df336a39189b486c86c262b09f816bf27`，base `main` `7b4c505921b5d55ab624446254abaff835c0e364`）。

PR 声明两件事：

1. 把示例与 common 配置的文件名统一为 dash 风格（`_` → `-`）；
2. 为非 factory 示例（units/modules 一类）增加 dummy CI compile check。

改动 21 个文件：新增 `.ci/compile-targets.toml`（22 条，8 条 `build = true`）、改写
`.ci/scripts/firmware_ci.py` 的 `discover`（新增 `--set firmware|examples` 与分流逻辑）、
`.github/workflows/firmware.yml` 新增 `compile-check` job，并完成 9 处重命名。

## 2. 结论

| 项 | 结果 |
| --- | --- |
| 重命名完整性 | PASS（无残留旧路径引用；旧 common 文件保留为 shim） |
| `compile-targets.toml` 完整性校验 | PASS（本地执行，22 条登记、8 条启用） |
| 目标集分流（requested / changed-files） | PASS（三种组合均符合提交说明） |
| 8 个启用示例在固定镜像上 `esphome config` | PASS（8/8） |
| 14 个禁用示例的禁用理由 | 复现（14/14 失败，理由与注释一致） |
| 新增 `compile-check` job 在本 PR 上执行 | NOT RUN（fork PR 被 `prepare` 守卫整体跳过） |
| 全量 `esphome compile` | PARTIAL（见第 6 节） |

两点需要维护者决定：

1. **本 PR 的 workflow run（#48456801665）整体 skipped（1 秒）**。`prepare` job 的
   `if: github.event_name != 'pull_request' || github.event.pull_request.head.repo.full_name == github.repository`
   使 fork PR 不进入自托管 runner，而本分支来自 `parker-int64/esphome-yaml`。因此新增的
   `compile-check` 从未真正执行过；建议先在同仓库分支用 `workflow_dispatch` 跑一轮，或合并后在
   main 上确认。
2. **14 条 `build = false` 中 12 条是同一个可修问题，而不是"暂时跑不了"**。2026.11.2 的
   `github://` 简写正则只接受 `github://owner/repo[@ref]`，不接受子路径：

   ```
   re.fullmatch(r"github://(?:([a-zA-Z0-9\-]+)/([a-zA-Z0-9\-\._]+)(?:@(ref))?|pr#([0-9]+))", value)
   ```
   （`/esphome/esphome/config_validation.py:3008-3022`，正则在第 3016-3017 行，镜像内路径）

   因此 `github://m5stack/esphome-yaml/components`、`.../components@main` 全部被当作"不是文件系统
   路径"拒绝。改用展开形式后，三个探针（`examples/switch/switchc6.yaml`、`examples/camera/atoms3r-cam-example.yaml`、
   `examples/kit/station-bat-example.yaml`）均得到 `INFO Configuration is valid!`：

   ```yaml
   external_components:
     - source:
         type: git
         url: https://github.com/m5stack/esphome-yaml.git
         ref: main
         path: components
   ```

   另有两条例外：`examples/sensor/module-dual-kmeter.yaml` 用 `source: ../components`（相对
   `examples/sensor/` 解析为 `examples/components`，不存在，应为 `../../components`）；
   `examples/sensor/unit-ac-measure.yaml` 指向不存在的第三方仓库 `Jasionf/echo-pyramid-components`。
   换句话说，这张表 22 条里只有 8 条真正被检查，而多数未启用项可以在一个 follow-up 里变成可检查。

## 3. 重命名核对

- `git diff -M` 显示 14 处为改名（11×R100、R098、R094、R065）：
  `examples/voice_assistant/` → `examples/voice-assistant/`（5 个 factory + `.gitignore`）、
  `unit_ac_measure.yaml`→`unit-ac-measure.yaml`、`m5unit_encoder.yaml`→`unit-encoder.yaml`、
  `unit_fader.yaml`→`unit-fader.yaml`、`unit_tmos.yaml`→`unit-tmos.yaml`、
  `m5stack_chain_series.yaml`→`chain-series.yaml`、`atomic-audio3.5-base.yaml`→`atomic-audio35.yaml`、
  `station-bat.example.yaml`→`station-bat-example.yaml`、
  `pm2_5-air-quality-sht30-kit.factory.yaml`→`pm25-air-quality-sht30-kit.factory.yaml`。
- 对全部 tracked 文件做路径引用扫描（`examples|common|configs|components/**`）：旧路径残留 0 条。
- 所有字面 `!include` 目标均存在；3 条含 `${...}` 替换的 include 保持原样（本 PR 未改动）。
- `common/pm2_5-air-quality-kit-base.yaml` 被保留成三行 shim（`packages: base: !include
  pm25-air-quality-kit-base.yaml`），新文件与旧文件逐字节相同，已通过 `dashboard_import` 采用旧
  URL 的设备不会断；`.agents/skills/m5-ui-ha-binding/SKILL.md` 的示例路径同步更新。

## 4. 分流逻辑核对

本地执行（宿主机 CPython 3.13.15 跑 `.ci/scripts/firmware_ci.py`；ESPHome 只出现在容器里）：

| 命令 | 结果 |
| --- | --- |
| `discover --set examples` | 8 条（enabled） |
| `discover --set firmware` | 10 条（enabled，与 main 一致） |
| `--set examples --changed-from origin/main --changed-to pr134` | 8 条（`.ci/` 与 `examples/` 命中 `COMPILE_INFRA_PATHS`，整集重跑） |
| `--set firmware --changed-from ... --changed-to ...` | 10 条（`.ci/` 命中 `RELEVANT_PREFIXES`） |
| `--set examples --requested <factory>` | 0 条（factory 只走 firmware 集） |
| `--set firmware --requested <example>` | 0 条 |
| `--set examples --requested <example>` | 1 条 |

提交 `cd89a14`（"route requested configs to one job set"）的三段式分流确实生效；`examples_count`、
`examples_matrix` 输出、`fromJSON` 矩阵与 `if: ... != '0'` 的占位矩阵写法与既有 `build` job 一致。

细节：`COMPILE_INFRA_PATHS` 未包含 `common/`、`components/`。当前 8 个启用示例都不 `!include`
本地 common（它们是自包含文件 + 远端 `github://` 组件），所以目前无影响；但若以后示例改为
`!include common/...`，改动公共文件不会触发示例检查。

## 5. 环境与执行

- 主机：macOS 26.5.1 / arm64；Docker 引擎 arm64。
- 镜像：`ghcr.io/esphome/esphome:2026.11.2@sha256:1898bdecfa289519a5a345178f33a10b9d90fee0600d85349660733098bd1e70`
  （与 `.ci/docker/Dockerfile` 的固定 pin 一致）。
- 执行路径完全复用仓库脚本：`.ci/scripts/firmware_ci.py prepare-secrets` 生成占位
  `secrets.yaml` → `.ci/scripts/esphome_docker.sh <image> <cache> <data> config <cfg>`，
  即 `compile-check` job 的 "Create placeholder secrets" + "Validate configuration" 两步。
- 每条示例单独 `DATA_DIR`，跑完删除临时 build 树与占位 secrets；仓库工作树恢复干净。

## 6. 未覆盖项

- 未对 8 个示例全部执行 `esphome compile`。为保证 job 语义真实，单独跑了
  `examples/kit/atoms3u.yaml` 的 `compile`：`INFO Successfully compiled program.`，
  `atoms3u.bin` = `0x1364a0` (1270944 B)，`firmware.factory.bin` 1336480 B，RAM 40.2% / Flash 32.3%
  （见 `evidence/compile-atoms3u.txt`）；其余 7 个示例只做了 `config` 校验，C++ 编译路径不是每个
  示例都验证过。
- runner 侧行为未验证：自托管 runner 的 `docker image inspect`/`docker pull`、`upload-artifact@v7.0.2`、
  `$RUNNER_TEMP` 与 `ESPHOME_CI_CACHE_ROOT` 的路径约定都没有在本机复现。
- `release` job 的 `needs` 只有 `prepare`/`build`，`compile-check` 失败不会阻止 draft release。
  需确认是否有意。
- 未合并、未 push、未关闭任何条目；只在 PR 下留一条英文评论。

## 7. 回滚方式

本记录只做只读评审，未改动 PR 分支，无回滚动作。
