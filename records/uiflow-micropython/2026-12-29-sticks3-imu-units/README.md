# StickS3 加速度读数的显示单位

2026-12-29 · code_change · **PASS** · virtual-device validation

[UIFlow2 公开示例](https://github.com/m5stack/uiflow-micropython/blob/55fb6e9baf145a9a3321e6e64800c877c74af9d2/examples/controllers/sticks3/sticks3_imu_example.py#L43-L80)读取 g 后乘以 9.8，屏幕上的单位却漏了时间分母中的 s。将标签改为 `Accel(m/s^2)` 后，在原生 QEMU 的 StickS3 模型上完整显示。三组注入输入下，修订前后的读数区域逐像素相同。

| 原有标签 | 修订标签 |
| --- | --- |
| ![原版](evidence/baseline-stimulus.png) | ![修订版](evidence/changed-stimulus.png) |

[复现与限制](report.md) · [运行记录](run.json) · [逐帧数据](evidence/comparison.json)

UIFlow2 2.5.5，虚拟 BMI270 和 135×240 显示屏。仅验证 Python 示例显示。实体传感器、Web IDE 和上游发布状态未验证。修改只有标签，无需额外工程或二进制补丁。
