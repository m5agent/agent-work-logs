# 网络里程碑全量外设/UI 回归报告

## 背景

网络 rollout 最终把 11 台已建模 S3/C6 设备标记为 `validated`。由于本次
变更跨多个设备类别，按仓库规则执行全量 67 用例 milestone gate。

## 结论

```text
{"PASS": 67}
```

所有用例通过，无失败、无超时。该结果用于确认网络能力声明和矩阵更新没有
破坏现有 UIFlow2 外设、显示和输入路径。

## 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-20261022-network-complete
```

结果文件：

```text
/tmp/m5-uiflow2-peripheral-matrix-20261022-network-complete/summary.json
```

关键统计：

| 项目 | 值 |
| --- | --- |
| case_count | 67 |
| PASS | 67 |
| non-PASS | 0 |
| generated_at | 2026-10-22T22:47:53.395327+08:00 |

## Device Service 能力目录

```text
network_enabled = true
validated = atoms3r, cardputer-adv, cores3, nanoc6, nesso-n1,
            papercolor, papermono, stackchan, stamplc, sticks3, stopwatch
not-supported = cardputer-zero, core2, tab5
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 矩阵用例镜像和 QEMU 运行成功 |
| transport | `PASS` | 67 个用例的串口/QOM/PCM/framebuffer 证据满足断言 |
| device_response | `PASS` | 无用例返回非 PASS |
| data_behavior | `PASS` | 矩阵内数值、输入、音频、摄像头等数据面断言通过 |
| visual_or_physical | `PASS` | QEMU 屏幕/帧断言通过 |
| real hardware | `NOT RUN` | 无真机操作 |

## 验证边界

全量矩阵验证 QEMU 板级外设和 UIFlow2 API，不等于真实 WiFi/BLE 射频验证；
网络 `validated` 来自单独的同实例 esp-emu probe。两类仿真证据均不能替代
真机。

## 风险与回滚

无不可逆操作。若回滚网络 rollout，可撤销 `741a22e`，但会恢复设备级网络
能力声明缺失。
