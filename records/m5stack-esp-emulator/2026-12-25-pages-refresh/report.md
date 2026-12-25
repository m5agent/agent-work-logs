# 模拟器 Pages 更新与公开网址回读

## 上线结果

[公开站点](https://m5agent.github.io/m5stack-esp-emulator/)于 2026-12-25 12:02 UTC 完成[预构建部署](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/51781787328)。上次[成功部署](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47754048607)停留在 12 月 7 日的 `80ddf627`。站点采用手动发布，合并到主线不会自动更新网页。新版本来自[之后的 241 个提交](https://github.com/m5agent/m5stack-esp-emulator/compare/80ddf62706976a8f944361e934e474062ac65422...b5d79c7f698916704e31e2d4d6735fec9430ec20)，网页变化包括桌面设备选择窗口、设备缩略图和串口面板。

这次发布限定在静态浏览器工作台。站点沿用浏览器构建器锁定的 esp32sim `e603ab27e56cf1d073d8498ef84672d172f6eea6`，服务地址为空。原生设备服务专属的变更不会随静态资源一并启用。

## 两处影响发布的测试问题

在[修复前版本](https://github.com/m5agent/m5stack-esp-emulator/tree/3bd4678312ed1f7dc3627d459fabcf4670c40bb9)的独立导出上复现后，取消[首次任务](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/51769754039)，并[调整发布用例](https://github.com/m5agent/m5stack-esp-emulator/commit/b5d79c7f698916704e31e2d4d6735fec9430ec20)。这次改动只涉及 11 个测试文件。

| 症状 | 修复与复测 |
| --- | --- |
| 桌面设备列表收进弹窗后，Cardputer 点击等待 30 秒超时，未启动来宾 | 桌面先开窗口，窄屏展开内联列表，限定在设备目录选择，避免重复的最近设备按钮。K132 分别完成 56 次键盘和 56 次指针按下及释放，串口到达 `K132_MATRIX 224 ()`。详见[键盘记录](evidence/k132-summary.json)。 |
| AtomU 与 Atom Echo 的固定探针镜像摘要不匹配 | 通用合成器默认写入了 736 字节的联网启动脚本。浏览器夹具显式保留原来的 24 字节启动脚本，维持原有摘要要求。[镜像对比](evidence/fixture-summary.json)和[客体记录](evidence/guest-summary.json)确认 GPIO39、LED 的往返变化及音频非零采样。 |

Python 3.12.14、Node 22.23.5、Playwright 1.64.1 和 Chrome 159.0.8154.113 用于本机回归。初次 Node 26 不接受测试使用的命令行参数。换用 Node 22 后定向测试 20 项通过。平台测试运行 2,734 项，其中 11 项跳过，其余通过。Node 合约、覆盖率、外设目录、QEMU 配置、项目快照、改动范围和[常规 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/51770864425)通过。

## 构建与复现

三轮托管 macOS 构建中，分别有 RISC-V、两个目标及 Xtensa 因执行器不足取消。构建与部署步骤未能在同一轮全部执行。[运行记录](evidence/delivery-summary.json)保留三次结果和 GitHub 注释。采用[仓库预构建流程](https://github.com/m5agent/m5stack-esp-emulator/blob/b5d79c7f698916704e31e2d4d6735fec9430ec20/docs/pages-deployment.md)，复用上次正式运行产物 `16040064782` 中的浏览器运行时，以当前主线重新导出页面、设备目录、SD 示例等资源。上次运行的下载包 SHA-256 为 `a2f485a55ec870c824402ac2cd0c607df6533207aa04fc81c182360e450c4630`。

从[此次发布包](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261225-b5d79c7f)复测时，在对应源码根目录新建独立测试目录。下列命令检查下载摘要并解出同一份站点。

```sh
git checkout --detach b5d79c7f698916704e31e2d4d6735fec9430ec20
gh release download pages-20261225-b5d79c7f --pattern public-site-preview-live.tar.gz
echo '7d6a348c9859ba9a0183237463b59207d7d87689501b597e6cf786ae665cd757  public-site-preview-live.tar.gz' | shasum -a 256 -c -
mkdir -p .work/public-site
tar -xzf public-site-preview-live.tar.gz -C .work/public-site
shasum -a 256 .work/public-site/public-site-manifest.json
npm ci --prefix platform/tests
```

按[相同提交的工作流](https://github.com/m5agent/m5stack-esp-emulator/blob/b5d79c7f698916704e31e2d4d6735fec9430ec20/.github/workflows/public-site.yml#L214-L347)准备固定固件和环境变量。以 `/m5stack-esp-emulator/` 为挂载目录，在自有临时端口提供解包站点。先执行七组浏览器用例、Canvas 对照、默认和诊断 CoreMatrix 测试。再用 `M5_QEMU_GATE_PHASE=all`、`M5_QEMU_GATE_REQUIRE_ALL=1` 和 `M5_QEMU_GATE_WORKERS=1` 执行 `node platform/tests/test_public_qemu_admitted_boards.mjs`。用例结果须绑定同一清单和运行时。

## 本机 virtual-device validation

- 固件检查在 Atom Matrix 下载时出现一次中断，重跑完整检查，80 个固件身份全部通过。8 个跨源来宾均通过，停止后 Worker 归零。5 项 Canvas 对照只验证观察逻辑。CoreMatrix 原版 UIFlow2 v2.5.4 在两个引擎上均出现 `CM_BOARD 152 16 16` 并响应输入。[分项结果](evidence/browser-summary.json)记录固件、引擎和矩阵显示标记。
- [聚合验收](evidence/aggregate-summary.json)完成 122 项，包括 50 项默认引擎必过用例和 72 项独立诊断。必过用例全部通过，诊断 71 项通过、1 项失败，未执行项为零。
- [PaperS3 的记录](evidence/papers3-summary.json)保留同一固件的三次观察。默认 esp32sim 输入用例通过。冻结的 QEMU-WASM 配置首次启动出现 `LoadStorePIFAddrError`。相同站点、脚本和输入单独复测时，按下 (270, 400) 后串口第 7 和 8 条事件依次为按下和释放，6 个 Worker 都已退出。首次崩溃原因未定位，诊断结果保留为 PARTIAL。

## 资源和上线验收

1. 逐文件检查导出物和压缩包，清单列出 2,341 个文件、328,115,103 字节。6 份 ROM ELF 的字节数、SHA-256、来源与许可符合引导器锁定的 Espressif 20260528 版本，随附 Apache-2.0 许可和 NOTICE。未打包来宾固件。[发布包摘要](evidence/package-summary.json)记录各项校验。
2. 上传后重新下载并逐字节比对，执行预构建部署。HTTPS 清单 SHA-256 为 `14a17e9feb963fbfce222224d209f3562cbfd1684eb9c2d63525f30a97d26d4f`。逐项核对了[47 个新增与 22 个更新的文件](evidence/https-changes-summary.json)和[9 个关键文件](evidence/https-key-files-summary.json)，两组有重叠。未对其余未改动文件逐个发起网络请求。
3. 在公开网址选择 Cardputer，从设备弹窗切换至 CoreS3，选择“屏幕与按键示例”后启动。使用原始屏幕点按 (190, 134)，串口读到 `ESP-ROM:esp32s3-20210327`，屏幕由 Touch Test 变为 `X:190 / Y:134`。停止后 Worker 从 1 降到 0，iframe 和页面错误均为 0。对照[本机](evidence/local-touch-summary.json)和[线上记录](evidence/https-touch-summary.json)，两次固件、WASM 和输入前后的帧摘要一致。浏览器实际加载的 7 个关键资源也与发布包匹配。

4. 在同一 HTTPS 站点执行 [Cardputer K132 用例](https://github.com/m5agent/m5stack-esp-emulator/blob/b5d79c7f698916704e31e2d4d6735fec9430ec20/platform/tests/test_public_cardputer_k132_keyboard_guest.mjs)。键盘和指针各完成 56 次按下与释放，串口从 `K132_MATRIX_READY` 到 `K132_MATRIX 224 ()`，停止后无残留 Worker。详见[线上键盘摘要](evidence/https-k132-summary.json)。

```sh
M5_BROWSER_SITE=https://m5agent.github.io/m5stack-esp-emulator/ \
M5_BROWSER_EVIDENCE=.work/pages-k132-live M5_BROWSER_USE_DEFAULT=1 \
node platform/tests/test_public_cardputer_k132_keyboard_guest.mjs esp32sim
```

## 边界与回退

托管 macOS 全流程未完成。线上验收覆盖上述用户操作，完整矩阵在本机相同静态导出执行。硬件与原生服务均为 NOT RUN。记录只保留摘要，已移除本机路径、调试目标和会话原值。完整日志与镜像未上传至本记录。

如需回退，可核对[上一版本的存档](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261207-80ddf627)，按仓库流程重新部署对应站点，复核清单与触摸行为。测试改动可独立回退，旧版用例会重新遇到上述选择器和夹具问题。
