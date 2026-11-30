# 本地浏览器复现

1. 从产品仓库检出本记录所列候选提交。按 Pages 指南生成混合静态导出，端口由脚本在本机自动申请。
2. 使用 Node 22+ 与产品仓库 Playwright 依赖。将三个脚本复制到产品仓库的 `platform/tests/`，设置 `SITE_EXPORT` 指向 `--base-path /sim/` 导出，设置 `EVIDENCE_OUT` 指向独立目录。
3. 运行 `node platform/tests/guest.mjs` 复验跨站预设、编辑器、Worker 和新标签页。
4. 将原始固件放入 `FIRMWARE_ROOT`，依据脚本中的相对路径及摘要核对。为 WAV 导出提供例程 SD 素材清单。将原始官方 Mic Python 和 16 kHz PCM WAV 分别保存为结果目录的 `mic.py` 和 `mic-input.wav`。运行 `node platform/tests/fixtures.mjs`。
5. 从 UIFlow2 `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6` 的 `docs/source/controllers/cardputer-adv.rst` 提取两个 Python 正文，以 UTF-8 字节及单个结尾换行计算摘要。将源文件存为结果目录内 `examples/<sha256>.py`，运行 `node platform/tests/uiflow-inputs.mjs`。
