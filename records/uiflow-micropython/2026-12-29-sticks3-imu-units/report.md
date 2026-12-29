# 同一脚本的显示回归

2026-12-29 · PASS · virtual-device validation

从[固定版本](https://github.com/m5stack/uiflow-micropython/blob/55fb6e9baf145a9a3321e6e64800c877c74af9d2/examples/controllers/sticks3/sticks3_imu_example.py#L43-L80)取得 Python 示例，原文件 SHA-256 为 `7c02fba910a92a05507d9fd704395bd91f37a27aa1f4717cde73906e39c138e5`。在副本中仅把 `Accel(m/^2)` 改为 `Accel(m/s^2)`，保留换行与三个乘以 9.8 的表达式。修订脚本 SHA-256 为 `fb588112eecc065ea5520d38ccc00aaef45b4683b89ff9a8cd1ae33a312658fc`。

分别将两个脚本以 main.py 置入同一 UIFlow2 2.5.5 基础镜像。使用原生 QEMU m5sticks3 启动两次，给 BMI270 模型依次注入下表三组数据。通过 QMP screendump 取回每组 135×240 画面，逐像素比较前后 RGB，记录镜像、帧和运行时摘要。

| 输入 Z 轴（g） | 屏幕显示（约 m/s²） | 对照 | 修订 |
| --- | --- | --- | --- |
| 1 | 9.8 | [原始](evidence/baseline-at-rest.png) | [修订](evidence/changed-at-rest.png) |
| 0.75 | 7.3500003 | [原始](evidence/baseline-stimulus.png) | [修订](evidence/changed-stimulus.png) |
| −1 | −9.8 | [原始](evidence/baseline-flipped.png) | [修订](evidence/changed-flipped.png) |

三组各有 313 个像素改变，均位于 x=86–120、y=38–55。右侧保留 14 像素。两版启动均出现相同的 I²C 初始化警告，三次刺激后可见读数都更新，退出码均为 0。恢复原脚本可回退。未更改固件源代码，未在实物上测量。

[运行环境与证据清单](run.json) · [输入、读数与逐帧校验](evidence/comparison.json)
