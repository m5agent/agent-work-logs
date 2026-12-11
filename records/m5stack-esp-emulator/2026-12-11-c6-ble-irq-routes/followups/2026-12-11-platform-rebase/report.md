# 平台验证

在已合并 CoreS3/StickS3 BLE 路径的平台基线重跑扫描、明文及加密 ATT、
错 LTK、MeshCore 广播、coex 三种模式和官方 Tab5 2.12.6 sidecar。
保持相同固件 SHA 和运行时二进制 SHA。各租约先导出证据 ZIP，
再用 `purge=0` 停止，Flash 与运行租约已释放。

平台门禁使用 Python 3.12.14 和 Node v22.23.5。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
npm run --prefix platform/tests test:contracts
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

源 5/6/9/10 保持 OPEN。对应正向 IRQ、屏蔽对照、真机 RF 及浏览器
BLE 来宾仍为 NOT RUN。首次修订的 BLE-off ESP-Hosted 时间断言 FAIL
保留在[原始记录](../../report.md)。
